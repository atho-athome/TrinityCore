"""Forever-Daten: the results of `./trinity-cli data check ... --save` (tools/forever_data/check.py), read from
<FOREVER_DATA_CACHE or ~/.cache/forever_data>/check/<kind>.json.

Read only: the saved files are parsed as JSON data. The checks are never run from here, no database and no network is
touched. A missing or unreadable file is a warning and an "n/a" row, never a failure of the matrix run.

One row per kind (id fdata.<kind>): entities and findings per verdict, actionable findings (the AGENTS.md evidence
bar of check.py) per field, the age of the file. These are "info" rows (values only, not counted in the progress KPI:
an actionable finding is a lead to check, not a verified gap). matrix.json gets the block `forever_data` with the same
counts and the top actionable findings per kind; the page shows them in the section "Forever-Daten".

Per-source confirmation (which source confirmed what): every carried finding has `sources`, a list of
{src, value, state} (see source_states), and every kind has `source_support` / `source_support_all`
({src: {confirms, contradicts, no_data}} over the actionable / all findings), `evidence_combos` ({"foreverdb+wowhead": n}
over the actionable findings) and `actionable_by_field_detail` ({field group: {n, ids}}).

Ids of verification entries for a finding (as `check --verification-stub` prints them): fdata.<kind>.<id>, for gaps
fdata.gaps.<entity kind>.<id>; keep in sync with check.stub_id.
"""
import collections
import datetime
import json
import os
import re

AREA = 'Forever-Daten'
KINDS = ('quest', 'npc', 'loot', 'texts-de', 'gaps')
LABEL = {'quest': 'Quests', 'npc': 'NPCs', 'loot': 'Loot (Dropchancen)', 'texts-de': 'Deutsche Questtexte',
         'gaps': 'Lücken (IDs, die uns fehlen)'}
# entity verdict order of check.py (PRIORITY): change verdicts first
PRIORITY = ['missing_in_ours', 'ours_outside_interval', 'ours_differs', 'de_missing_in_ours', 'de_differs',
            'de_objective_missing_in_ours', 'de_objective_differs', 'sources_disagree', 'only_in_ours',
            'de_objective_no_source', 'single_source', 'low_samples', 'de_no_source', 'agree', 'no_data']
VAL_MAX = 140
NOTE_MAX = 300
# actionable findings carried per kind by default: all of them while a kind has at most this many
TOP_DEFAULT = 1000
# non-actionable gaps carried per kind (no usable source, e.g. a German quest objective text nobody has): shown so the
# gap is visible, never as work to do from the data alone
NO_SOURCE_GAPS = ('de_objective_no_source',)
DETAIL_LINES = 100   # lines of the 'Umsetzbar' detail text of a matrix row (the page lists all carried findings)
BY_FIELD_IDS = 3
# per-source states of a finding (sources / source_support); ours and the lookup sources are never evidence
PRIMARY = ('foreverdb', 'wowhead', 'client')
LOOKUP = ('questiedb', 'warcraftdb')
SUPPORT_SRCS = PRIMARY + LOOKUP
# verdicts of check.py whose expected value is the sources' value (check.TARGET_FROM_SOURCES)
TARGET_FROM_SOURCES = ('ours_differs', 'missing_in_ours', 'de_missing_in_ours', 'de_differs',
                       'de_objective_missing_in_ours', 'de_objective_differs')
# list fields that are partial observations (check.PARTIAL_FIELDS): a subset is no contradiction
PARTIAL_FIELDS = {'starts', 'ends', 'objectives', 'starts_quests', 'ends_quests', 'vendor_items', 'zones'}


def default_dir():
    """The forever_data cache folder (the one that holds check/), as tools/forever_data/common.default_paths."""
    return os.environ.get('FOREVER_DATA_CACHE') or os.path.join(
        os.environ.get('XDG_CACHE_HOME') or os.path.join(os.path.expanduser('~'), '.cache'), 'forever_data')


def stub_id(kind, ekind, eid):
    """Verification id of a finding's entity (same rule as tools/forever_data/check.py stub_id)."""
    return 'fdata.gaps.%s.%s' % (ekind, eid) if kind == 'gaps' else 'fdata.%s.%s' % (kind, eid)


def command(kind, ekind, eid, options):
    """`./trinity-cli data check ...` that shows this entity again (live, with the current core)."""
    if kind == 'gaps':
        if ekind in ('quest', 'npc'):
            return './trinity-cli data check %s %s --text' % (ekind, eid)
        return './trinity-cli data check show gaps %s --text' % eid
    return './trinity-cli data check %s %s --text' % (kind, eid)   # loot entities are NPCs, also with --by item


def rerun(kind):
    return './trinity-cli data check %s%s --save' % (kind, '' if kind == 'gaps' else ' --all')


def _short(v, n=VAL_MAX):
    if v is None:
        return None
    s = v if isinstance(v, str) else json.dumps(v, ensure_ascii=False, sort_keys=True)
    s = ' '.join(s.split())
    return s if len(s) <= n else s[:n - 1] + '…'


def _age_hours(generated, path, now):
    try:
        t = datetime.datetime.fromisoformat(str(generated).replace('Z', '+00:00'))
        if t.tzinfo is None:
            t = t.replace(tzinfo=datetime.timezone.utc)
        return (now - t).total_seconds() / 3600.0
    except (TypeError, ValueError):
        try:
            return (now.timestamp() - os.path.getmtime(path)) / 3600.0
        except OSError:
            return None


def _field_group(field):
    """item:<id> -> item, de:objectives:<StorageIndex> -> de:objectives, else the field."""
    if field.startswith('item:'):
        return 'item'
    return 'de:objectives' if field.startswith('de:objectives:') else field


def _sort_key(f):
    v = f.get('verdict')
    i = f.get('id')
    return (PRIORITY.index(v) if v in PRIORITY else len(PRIORITY), f.get('field') != 'exists',
            i if isinstance(i, (int, float)) else 1e12, str(i), f.get('field') or '')


def _norm(v):
    if isinstance(v, str):
        v = re.sub(r'\s*\(PTR\)\s*$', '', ' '.join(v.split()), flags=re.I)
        return v.casefold()
    return v


def _same(field, a, b):
    """Loose equality in the spirit of check.py's comparators (the exact semantics stay in check.py)."""
    if isinstance(a, bool) or isinstance(b, bool):
        return isinstance(a, bool) and isinstance(b, bool) and a is b
    if isinstance(a, (int, float)) and isinstance(b, (int, float)):
        if field == 'xp':
            return abs(a - b) <= max(10, 0.02 * max(abs(a), abs(b)))
        return abs(a - b) < 1e-9
    if isinstance(a, (list, tuple)) and isinstance(b, (list, tuple)):
        sa = {json.dumps(_norm(x), sort_keys=True) for x in a}
        sb = {json.dumps(_norm(x), sort_keys=True) for x in b}
        return (sa <= sb or sb <= sa) if field in PARTIAL_FIELDS else sa == sb
    if isinstance(a, str) and isinstance(b, str):
        return _norm(a) == _norm(b)
    return a == b


def _strict(a, b):
    """Exact equality after normalisation (lists as sets, no subset rule)."""
    if isinstance(a, (list, tuple)) and isinstance(b, (list, tuple)):
        return {json.dumps(_norm(x), sort_keys=True) for x in a} == {json.dumps(_norm(x), sort_keys=True) for x in b}
    if isinstance(a, bool) or isinstance(b, bool):
        return a is b
    return _norm(a) == _norm(b)


def _in_interval(meas, ours):
    """Loot: whether ours lies in the measurement's 99 % interval; None without interval or ours."""
    iv = meas.get('interval') if isinstance(meas, dict) else None
    if not (isinstance(iv, (list, tuple)) and len(iv) == 2) or isinstance(ours, bool) or \
            not isinstance(ours, (int, float)):
        return None
    try:
        return float(iv[0]) <= float(ours) <= float(iv[1])
    except (TypeError, ValueError):
        return None


def source_states(f, lookups_loaded=()):
    """[{src, value, state}] of one raw check finding (tools/forever_data/check.py finding()).

    state: confirms / contradicts the finding's expected value, no_data (the source has no value, or a loot
    measurement below the sample bar), ours (our value), lookup (QuestieDB / WarcraftDB: lookup only, never evidence;
    `agrees` true/false tells whether it matches the expected value, from check.py's lookup_differs).
    Expected value: the sources' value for ours_differs / missing_in_ours / de_*; ours for agree / single_source and
    for sources_disagree (the sources split there; confirms = matches ours, like check.py's confirmed_by);
    ours_outside_interval (loot): confirms = the measurement's interval excludes ours.
    `evidence: false` marks a value check.py does not count as evidence (e.g. the client's QuestV2 record);
    `matches_ours: true` a source of a change finding whose value equals ours (state contradicts: it does not back
    the change, even where check.py counts it as compatible evidence)."""
    field = str(f.get('field') or '')
    verdict = f.get('verdict')
    ev = set(f.get('evidence') or ())
    ours = f.get('ours')
    out = []
    ev_vals = [f.get(k) for k in PRIMARY if k in ev and f.get(k) is not None]
    if verdict in TARGET_FROM_SOURCES:
        expected, basis = (ev_vals[0] if ev_vals else None), ('sources' if ev_vals else None)
    elif ours is not None and verdict != 'no_data':
        expected, basis = ours, 'ours'
    else:
        expected, basis = None, None
    for k in PRIMARY:
        v = f.get(k)
        if v is None:
            # the client is named only where it has a value; ForeverDB is no source of German texts
            if (k == 'client' and k not in ev) or (k == 'foreverdb' and field.startswith('de:')):
                continue
            out.append(dict(src=k, value=None, state='no_data'))
            continue
        matches_ours = False
        if isinstance(v, dict) and ('rate' in v or 'n' in v):   # loot measurement {k, n, rate, interval}
            inside = _in_interval(v, ours)
            if verdict == 'ours_outside_interval':
                st = 'contradicts' if inside is True else 'confirms' if k in ev else 'no_data'
            elif verdict in TARGET_FROM_SOURCES:
                st = 'confirms' if k in ev else 'no_data'
            elif inside is None:
                st = 'confirms' if k in ev and verdict in ('agree', 'single_source') else 'no_data'
            else:
                st = 'confirms' if inside else 'contradicts'
        elif verdict == 'sources_disagree':
            st = 'confirms' if ours is not None and _same(field, v, ours) else 'contradicts'
        elif verdict in TARGET_FROM_SOURCES and ours is not None and _strict(v, ours):
            # e.g. a partial ForeverDB list that equals ours while Wowhead lists more: check.py counts it as
            # evidence (compatible with Wowhead), but it supports our value, not the change
            st = 'contradicts'
            matches_ours = True
        elif k in ev and verdict in TARGET_FROM_SOURCES + ('agree', 'single_source'):
            st = 'confirms'   # check.judge: all evidence sources agree for these verdicts
        elif basis is not None:
            st = 'confirms' if _same(field, v, expected) else 'contradicts'
        else:
            st = 'confirms' if k in ev else 'no_data'
        e = dict(src=k, value=_short(v), state=st)
        if k not in ev:
            e['evidence'] = False
        if matches_ours:
            e['matches_ours'] = True
        out.append(e)
    out.append(dict(src='ours', value=_short(ours), state='ours'))
    differs = set(f.get('lookup_differs') or ())
    for k in LOOKUP:
        v = f.get(k)
        if v is None:
            if k in lookups_loaded:
                out.append(dict(src=k, value=None, state='no_data'))
            continue
        e = dict(src=k, value=_short(v), state='lookup')
        label = k
        if k == 'questiedb':
            label = 'questiedb:%s' % (f.get('questiedb_layer') or 'trace')
            if f.get('questiedb_layer'):
                e['layer'] = f['questiedb_layer']
        if f.get('confirmed_value'):   # check.annotate compared the lookups with a target value
            e['agrees'] = label not in differs
        out.append(e)
    return out


def _support_add(acc, states):
    for s in states:
        if s['src'] not in SUPPORT_SRCS:
            continue
        st = s['state']
        if st == 'lookup':
            st = {True: 'confirms', False: 'contradicts'}.get(s.get('agrees'))
            if st is None:
                continue
        acc.setdefault(s['src'], {'confirms': 0, 'contradicts': 0, 'no_data': 0})[st] += 1


def _support_sorted(acc):
    return {k: acc[k] for k in SUPPORT_SRCS if k in acc}


def _compact(kind, f, options, lookups_loaded=()):
    ek = f.get('kind') or kind
    c = dict(kind=kind, ekind=ek, id=f.get('id'), name=_short(f.get('name'), 80), field=f.get('field'),
             verdict=f.get('verdict'), ours=_short(f.get('ours')), foreverdb=_short(f.get('foreverdb')),
             wowhead=_short(f.get('wowhead')), client=_short(f.get('client')), evidence=f.get('evidence') or [],
             note=_short(f.get('note'), NOTE_MAX), cmd=command(kind, ek, f.get('id'), options),
             vid=stub_id(kind, ek, f.get('id')), sources=source_states(f, lookups_loaded))
    if f.get('suggested_chance') is not None:
        c['suggested_chance'] = f['suggested_chance']
    if f.get('suggested_de'):
        c['suggested_de'] = _short(f['suggested_de'])
    if f.get('en'):
        c['en'] = _short(f['en'])
    return {k: v for k, v in c.items() if v not in (None, '', [])}


def read_kind(base, kind, now, max_age_h, top_n):
    path = os.path.join(base, 'check', '%s.json' % kind)
    res = dict(kind=kind, label=LABEL[kind], file=path, exists=os.path.exists(path), rerun=rerun(kind))
    if not res['exists']:
        res['error'] = 'nicht gespeichert'
        return res
    try:
        with open(path, encoding='utf-8') as fh:
            env = json.load(fh)
        data = env['data']
        ents = data['entities']
        if not isinstance(ents, list):
            raise ValueError('data.entities is not a list')
    except (OSError, ValueError, KeyError, TypeError) as e:
        res['error'] = 'nicht lesbar: %s' % _short(str(e), 200)
        return res
    src = env.get('sources') or {}
    fdb, wh, core = src.get('foreverdb') or {}, src.get('wowhead') or {}, src.get('core') or {}
    res.update(command=env.get('command'), generated=env.get('generated'),
               age_hours=_age_hours(env.get('generated'), path, now), options=data.get('options') or {},
               warnings=[_short(w, 300) for w in (env.get('warnings') or [])[:20]],
               foreverdb=_short(' '.join(str(x) for x in (fdb.get('version'), fdb.get('build') and
                                                         'build %s' % fdb['build']) if x), 120),
               wowhead=_short('; '.join(x for x in (
                   'Seiten ' + ', '.join('%s %s' % kv for kv in sorted(wh['pages'].items()))
                   if isinstance(wh.get('pages'), dict) else '',
                   'neueste Seite %s' % wh['newest_page'] if wh.get('newest_page') else '') if x), 200),
               core=dict(conf=core.get('conf'), world_db=core.get('world_db'), hotfixes_db=core.get('hotfixes_db'),
                         commit=core.get('commit'), branch=core.get('branch')))
    if res['age_hours'] is not None:
        res['age_hours'] = round(res['age_hours'], 1)
        res['stale'] = res['age_hours'] > max_age_h
    ev, fv = collections.Counter(), collections.Counter()
    for k in (data.get('summary') or {}).values():
        ev.update((k or {}).get('entities') or {})
        fv.update((k or {}).get('findings') or {})
    loaded = tuple(k for k in LOOKUP if isinstance(src.get(k), dict))   # lookup sources the check had
    act, by_field, by_verdict, act_ents, counts = [], collections.Counter(), collections.Counter(), 0, {}
    support, support_all, combos, field_ids = {}, {}, collections.Counter(), {}
    n_ent, nosrc = 0, []
    for e in ents:
        if not isinstance(e, dict):
            continue
        if e.get('verdict') == 'info':
            if isinstance(e.get('counts'), dict):
                counts[e.get('kind') or '?'] = e['counts']
            continue
        n_ent += 1
        has_act = False
        for f in e.get('findings') or []:
            if not isinstance(f, dict):
                continue
            states = source_states(f, loaded)
            _support_add(support_all, states)
            if not f.get('actionable'):
                if f.get('verdict') in NO_SOURCE_GAPS:
                    nosrc.append(f)
                continue
            has_act = True
            act.append(f)
            _support_add(support, states)
            combos['+'.join(sorted(str(x) for x in f.get('evidence') or ())) or '(keine)'] += 1
            g = _field_group(str(f.get('field')))
            by_field[g] += 1
            by_verdict[f.get('verdict')] += 1
            ids = field_ids.setdefault(g, [])
            if len(ids) < BY_FIELD_IDS and f.get('id') not in ids:
                ids.append(f.get('id'))
        if has_act:
            act_ents += 1
    act.sort(key=_sort_key)
    top_n = TOP_DEFAULT if top_n is None else max(0, top_n)
    res.update(entities=n_ent, entity_verdicts=dict(ev.most_common()), finding_verdicts=dict(fv.most_common()),
               actionable=len(act), actionable_entities=act_ents, actionable_by_field=dict(by_field.most_common()),
               actionable_by_field_detail={g: dict(n=n, ids=field_ids.get(g, [])) for g, n in by_field.most_common()},
               actionable_by_verdict=dict(by_verdict.most_common()), counts=counts,
               source_support=_support_sorted(support), source_support_all=_support_sorted(support_all),
               evidence_combos=dict(combos.most_common()), lookups_loaded=list(loaded),
               top=[_compact(kind, f, res['options'], loaded) for f in act[:top_n]],
               nosource=len(nosrc), nosource_top=[_compact(kind, f, res['options'], loaded) for f in nosrc[:top_n]])
    return res


def collect(base, max_age_days=7.0, top_n=TOP_DEFAULT, now=None):
    """{dir, max_age_days, kinds: {kind: {...}}, warnings: [...]}; never raises for a missing or broken file."""
    now = now or datetime.datetime.now(datetime.timezone.utc)
    out = dict(enabled=True, dir=base, max_age_days=max_age_days, top_n=top_n, kinds={}, warnings=[])
    if not os.path.isdir(os.path.join(base, 'check')):
        out['warnings'].append('Forever-Daten: kein Ordner %s (gespeicherte Prüfungen: ./trinity-cli data check '
                               '<kind> --all --save)' % os.path.join(base, 'check'))
    for kind in KINDS:
        k = read_kind(base, kind, now, max_age_days * 24.0, top_n)
        out['kinds'][kind] = k
        if k.get('error') and os.path.isdir(os.path.join(base, 'check')):
            out['warnings'].append('Forever-Daten %s: %s (%s) — %s' % (kind, k['error'], k['file'], k['rerun']))
        elif k.get('stale'):
            out['warnings'].append('Forever-Daten %s: %s (Grenze %g Tage), neu prüfen: %s' % (
                kind, _age_text(k['age_hours']), max_age_days, k['rerun']))
    return out


def _age_text(h):
    if h is None:
        return 'Alter unbekannt'
    return '%.1f h alt' % h if h < 48 else '%.1f Tage alt' % (h / 24.0)


def _counter_text(c):
    # info entities may carry lists (e.g. ids per reason) next to plain counts: show their length
    def val(v):
        if isinstance(v, (list, tuple, set)):
            return '%d' % len(v)
        return '%d' % v if isinstance(v, (int, float)) else str(v)
    return ', '.join('%s %s' % (k, val(v)) for k, v in c.items()) if c else '–'


def _support_text(sup):
    if not sup:
        return '–'
    return ', '.join('%s %d/%d/%d' % (k, v.get('confirms', 0), v.get('contradicts', 0), v.get('no_data', 0))
                     for k, v in sup.items())


def finding_line(f):
    src = ' | '.join('%s %s' % (k, f[k]) for k in ('foreverdb', 'wowhead', 'client') if k in f)
    return '%s %s %s · %s %s: ours %s | %s%s  -> %s' % (
        f['ekind'], f.get('id'), f.get('name') or '?', f.get('field'), f.get('verdict'), f.get('ours', '–'), src,
        ' | Vorschlag %s %%' % f['suggested_chance'] if 'suggested_chance' in f else '', f['cmd'])


def add_rows(m, cell, fd, instances, variants):
    """One row per kind in the area Forever-Daten (info cells on the Forever variants, n/a elsewhere)."""
    fv_keys = [v['key'] for v in variants if v.get('ruleset') == 'forever']
    other = [v['key'] for v in variants if v['key'] not in fv_keys and not v.get('planned')]
    for kind, k in fd['kinds'].items():
        if k.get('error'):
            c = cell('na', '%s: %s' % (k['error'], k['rerun']))
            sub = k['file']
            details = {'Datei': k['file'], 'Neu prüfen': k['rerun']}
        else:
            core = k.get('core') or {}
            flags = (['veraltet'] if k.get('stale') else []) + (['%d umsetzbar' % k['actionable']]
                                                               if k['actionable'] else [])
            inst = {}
            for i in instances:
                if core.get('conf') and os.path.abspath(os.path.expanduser(i.get('worldserver') or '')) == \
                        os.path.abspath(core['conf']):
                    inst[i['name']] = 'geprüft gegen %s, Commit %s' % (core.get('world_db') or '?',
                                                                        (core.get('commit') or '?').split(' ')[0])
            c = cell('info', '%d Entitäten, %d mit umsetzbarem Befund; %s, erzeugt %s' % (
                k['entities'], k['actionable_entities'], _age_text(k.get('age_hours')), k.get('generated')),
                value='%d umsetzbar · %d Entitäten' % (k['actionable'], k['entities']), flags=flags, instances=inst)
            sub = '%s · %s · ForeverDB %s · Kern %s (%s)' % (
                k['file'], _age_text(k.get('age_hours')), k.get('foreverdb') or '?',
                (core.get('commit') or '?').split(' ')[0], core.get('world_db') or '?')
            details = {
                'Datei': k['file'], 'Befehl der Prüfung': k.get('command'), 'Erzeugt (UTC)': k.get('generated'),
                'Alter': _age_text(k.get('age_hours')) + (' — älter als %g Tage, neu prüfen' % fd['max_age_days']
                                                          if k.get('stale') else ''),
                'Neu prüfen': k['rerun'],
                'Entitäten je Verdict': _counter_text(k['entity_verdicts']),
                'Befunde je Verdict': _counter_text(k['finding_verdicts']),
                'Umsetzbar je Feld': _counter_text(k['actionable_by_field']),
                'Umsetzbar je Verdict': _counter_text(k['actionable_by_verdict']),
                'Zähler': '\n'.join('%s: %s' % (ek, _counter_text(v)) for ek, v in k['counts'].items()),
                'ForeverDB': k.get('foreverdb'), 'Wowhead': k.get('wowhead'),
                'Kern (bei der Prüfung)': ', '.join('%s %s' % (a, b) for a, b in core.items() if b),
                'Optionen': json.dumps(k.get('options'), ensure_ascii=False, sort_keys=True),
                'Warnungen der Prüfung': '\n'.join(k.get('warnings') or []),
                'Umsetzbar je Quelle (bestätigt/widerspricht/keine Daten)': _support_text(k.get('source_support')),
                'Belegt durch (Quellen-Kombination)': _counter_text(k.get('evidence_combos') or {}),
                'Umsetzbar (die ersten %d)' % min(len(k['top']), DETAIL_LINES):
                    '\n'.join(finding_line(f) for f in k['top'][:DETAIL_LINES]),
                'Ohne Quelle, nicht umsetzbar (die ersten %d von %d)' % (
                    min(len(k.get('nosource_top') or []), DETAIL_LINES), k.get('nosource') or 0):
                    '\n'.join(finding_line(f) for f in (k.get('nosource_top') or [])[:DETAIL_LINES]),
                'Vorschläge für verification.yaml': './trinity-cli data check show %s --actionable '
                                                    '--verification-stub --text' % kind,
            }
        cells = {vk: dict(c) for vk in fv_keys}
        cells.update({vk: cell('na', 'Forever-Community-Daten, nur gegen die Forever-Welt-DB geprüft') for vk in other})
        m.add('fdata.%s' % kind, AREA, k['label'], cells, sub=sub, details=details,
              tags=['forever_data', kind] + (['veraltet'] if k.get('stale') else []))


def mark_verified(fd, rows_by_id, variant='forever'):
    """After doc/matrix/verification.yaml was applied: name the status of a top finding's verification entry."""
    for k in fd['kinds'].values():
        for f in k.get('top') or []:
            r = rows_by_id.get(f['vid'])
            c = (r or {}).get('cells', {}).get(variant)
            if c and c.get('auto') is False:
                f['verified'] = c.get('status')
                if c.get('ingame'):
                    f['ingame'] = c['ingame']

