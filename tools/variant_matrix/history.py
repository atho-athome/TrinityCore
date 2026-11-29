"""Run history of the variant matrix: one compact snapshot per run, the trend of the progress KPI and the changes
against the previous run. Works over whatever areas, rows and variants the matrix has.

A snapshot (<history>/<UTC timestamp>-<short sha>.json) holds
    meta     branch, commit, dirty, generated (local), utc, mode (which collectors ran: full / no-db / no-dbcache / no-classify / no-quests)
    summary  {variant: {area: {status: n}}}           (as matrix.json)
    fd       {kind: [actionable, entities]}           (area Forever-Daten, saved forever_data checks; optional)
    rows     {area: {row id: {variant: status}}}
    vals     {row id: {variant: short value}}          (only cells with a value or per-instance state)
The file is one JSON object written on two lines: v, meta, summary (and fd) on the first, so the trend reads only that
line of each snapshot. Snapshots of a different mode are not compared (a --no-db run lacks the config and table rows
of a full run).
"""
import datetime
import json
import os
import re

VERSION = 1
NAME_RE = re.compile(r'^\d{8}T\d{6}Z(?:-[0-9a-f]+)?(?:-\d+)?\.json$')
PROGRESS = ('confirmed', 'determined', 'partial', 'reference', 'assumed', 'upstream', 'missing', 'unknown')
VAL_MAX = 120
MAX_CHANGES = 5000


def _short_value(c):
    """Value of a cell as one short string: its value, else its per-instance states (SQL applied/pending, ...)."""
    v = c.get('value')
    inst = c.get('instances')
    if inst:
        s = '; '.join('%s: %s' % (k, x) for k, x in sorted(inst.items()))
        v = '%s | %s' % (v, s) if v not in (None, '') else s
    if v in (None, ''):
        return None
    v = str(v)
    return v if len(v) <= VAL_MAX else v[:VAL_MAX - 1] + '…'


def kpi(summary):
    """{variant: [confirmed+upstream, assessable]} from a summary {variant: {area: {status: n}}}."""
    res = {}
    for vk, areas in (summary or {}).items():
        done = assess = 0
        for cnt in areas.values():
            assess += sum(cnt.get(k, 0) for k in PROGRESS)
            done += cnt.get('confirmed', 0) + cnt.get('upstream', 0)
        res[vk] = [done, assess]
    return res


def snapshot(out, mode):
    g = out.get('git') or {}
    rows, vals = {}, {}
    for r in out['rows']:
        rows.setdefault(r['area'], {})[r['id']] = {vk: c.get('status') for vk, c in r['cells'].items()}
        vv = {vk: _short_value(c) for vk, c in r['cells'].items()}
        vv = {k: x for k, x in vv.items() if x is not None}
        if vv:
            vals[r['id']] = vv
    now = datetime.datetime.now(datetime.timezone.utc)
    fd = {k: [x.get('actionable'), x.get('entities')] for k, x in
          ((out.get('forever_data') or {}).get('kinds') or {}).items() if not x.get('error')}
    return dict(v=VERSION,
                meta=dict(branch=g.get('branch', ''), commit=g.get('commit', ''), dirty=bool(g.get('dirty')),
                          generated=out.get('generated'), utc=now.strftime('%Y-%m-%dT%H:%M:%SZ'), mode=mode),
                summary=out.get('summary') or {}, fd=fd, rows=rows, vals=vals)


def _files(hdir):
    try:
        return sorted(f for f in os.listdir(hdir) if NAME_RE.match(f))
    except OSError:
        return []


def _load(path, head_only=False):
    """A snapshot; with head_only just v, meta, summary and fd (its first line)."""
    try:
        with open(path, encoding='utf8') as f:
            if head_only:
                line = f.readline().rstrip()
                try:
                    s = json.loads(line[:-1] + '}' if line.endswith(',') else line)
                except ValueError:
                    f.seek(0)
                    s = json.load(f)
            else:
                s = json.load(f)
        return s if isinstance(s, dict) and s.get('v') == VERSION and isinstance(s.get('meta'), dict) else None
    except (OSError, ValueError):
        return None


def load(hdir, mode):
    """Heads (v, meta, summary, fd) of all readable snapshots of this mode, oldest first; meta.file = file name."""
    res = []
    for f in _files(hdir):
        s = _load(os.path.join(hdir, f), head_only=True)
        if s and s['meta'].get('mode') == mode:
            s['meta']['file'] = f
            res.append(s)
    return res


def write(hdir, snap, keep):
    """Write the snapshot, then remove the oldest snapshots beyond `keep`. Returns the file name."""
    os.makedirs(hdir, exist_ok=True)
    ts = snap['meta']['utc'].replace('-', '').replace(':', '')
    sha = (snap['meta'].get('commit') or '').split(' ')[0]
    base = ts + ('-' + sha if re.fullmatch(r'[0-9a-f]+', sha or '') else '')
    name, n = base + '.json', 1
    while os.path.exists(os.path.join(hdir, name)):
        n += 1
        name = '%s-%d.json' % (base, n)
    tmp = os.path.join(hdir, '.' + name + '.tmp')
    with open(tmp, 'w', encoding='utf8') as f:
        head = {k: snap[k] for k in ('v', 'meta', 'summary', 'fd') if k in snap}
        body = {k: v for k, v in snap.items() if k not in head}
        f.write(json.dumps(head, ensure_ascii=False, separators=(',', ':'))[:-1] + ',\n')
        f.write(json.dumps(body, ensure_ascii=False, separators=(',', ':'))[1:] + '\n')
    os.replace(tmp, os.path.join(hdir, name))
    files = _files(hdir)
    for old in files[:max(0, len(files) - keep)] if keep > 0 else []:
        try:
            os.remove(os.path.join(hdir, old))
        except OSError:
            pass
    return name


def diff(prev, cur):
    """Changes from snapshot prev to snapshot cur: a list of
    {id, area, kind: new|removed|status|value, variant, old, new}, sorted by area, kind, id."""
    def flat(s):
        return {rid: (area, cells) for area, rows in (s.get('rows') or {}).items() for rid, cells in rows.items()}
    ch = []
    pr, cr = flat(prev), flat(cur)
    pv, cv = prev.get('vals') or {}, cur.get('vals') or {}
    for rid, (area, cells) in cr.items():
        if rid not in pr:
            ch.append(dict(id=rid, area=area, kind='new', new=cells))
            continue
        old = pr[rid][1]
        for vk in sorted(set(cells) | set(old)):
            a, b = old.get(vk), cells.get(vk)
            if a != b:
                ch.append(dict(id=rid, area=area, kind='status', variant=vk, old=a, new=b))
            else:
                x, y = (pv.get(rid) or {}).get(vk), (cv.get(rid) or {}).get(vk)
                if x != y:
                    ch.append(dict(id=rid, area=area, kind='value', variant=vk, old=x, new=y))
    for rid, (area, cells) in pr.items():
        if rid not in cr:
            ch.append(dict(id=rid, area=area, kind='removed', old=cells))
    order = {'status': 0, 'new': 1, 'removed': 2, 'value': 3}
    ch.sort(key=lambda c: (c['area'], order[c['kind']], c['id'], c.get('variant') or ''))
    return ch


def build(hdir, mode, out, enabled=True):
    """History block for the page and matrix.json, plus the snapshot of this run (None when disabled)."""
    if not enabled:
        return dict(enabled=False, mode=mode, trend=[], previous=None, changes=[], truncated=0), None
    snaps = load(hdir, mode)
    cur = snapshot(out, mode)
    prev = None
    if snaps:  # the newest readable full snapshot of this mode
        for s in reversed(snaps):
            prev = _load(os.path.join(hdir, s['meta']['file']))
            if prev:
                prev['meta']['file'] = s['meta']['file']
                break
    trend = [dict(utc=s['meta'].get('utc'), commit=s['meta'].get('commit'), dirty=s['meta'].get('dirty'),
                  kpi=kpi(s.get('summary')), fd=s.get('fd') or {}) for s in snaps + [cur]]
    changes = diff(prev, cur) if prev else []
    truncated = max(0, len(changes) - MAX_CHANGES)
    hist = dict(enabled=True, mode=mode, dir=hdir, trend=trend, changes=changes[:MAX_CHANGES], truncated=truncated,
                previous=dict(prev['meta'], file=prev['meta'].get('file')) if prev else None,
                total_changes=len(changes))
    return hist, cur
