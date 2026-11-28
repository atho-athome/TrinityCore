"""Group `wcdb`: WarcraftDB Forever (forever.warcraftdb.com), a LOOKUP source only.

The site states no licence for its data, so it is used to look values up and to cross-check them, never copied into
SQL and never bulk-imported. `wcdb fetch` downloads single records on request (one request every 3 seconds, a generic
User-Agent, at most MAX_FETCH ids per run) into the raw store; every other command reads that store only and never
goes online. A reply that is not JSON (bot check, CAPTCHA, error page) stops the whole run: it is never bypassed.

Raw store: $FOREVER_DATA_DIR/warcraftdb/raw/<kind>/<id>.json and <kind>/<id>.<tab>.json
({"url", "status", "fetched", "body": <the JSON reply>}).

Python API (used by `check`):

    import warcraftdb_source
    w = warcraftdb_source.load(raw_dir=None)
    w.record(kind, id) -> dict | None   # normalised record (see README, section `wcdb`) or None when not fetched
    w.ids(kind) -> [int]                # fetched ids
    w.sources() -> {'warcraftdb': {...}}
"""
import json
import os
import re
import time
import urllib.error
import urllib.request

import common

GROUP = 'wcdb'
HELP = ('WarcraftDB Forever (lookup only, no licence stated): fetch single records slowly into the raw store, '
        'read them')

SITE = 'https://forever.warcraftdb.com'
API = SITE + '/api/data/node/%s/%d'
TAB_API = SITE + '/api/data/node/%s/%d/tab/%s?page=1'
KINDS = ('quest', 'npc', 'object')
TABS = {'npc': ('starts', 'ends', 'objective-of'), 'object': ('starts', 'ends', 'objective-of'), 'quest': ()}
USER_AGENT = 'ForeverCore-forever_data/1'
DELAY = 3.0
MAX_FETCH = 25
LICENCE = 'none stated – cross-check only'
USE = 'lookup'
SOURCE_INFO = {'name': 'WarcraftDB Forever', 'site': SITE, 'licence': LICENCE, 'use': USE,
               'forever_evidence': True,
               'note': 'lookup / comparison only: never copied into SQL, never bulk-imported; fetched one record at a '
                       'time on request'}


def raw_default():
    return os.environ.get('WCDB_RAW') or os.path.join(common.default_paths()['base'], 'warcraftdb', 'raw')


def _num(v):
    if isinstance(v, bool):
        return None
    if isinstance(v, (int, float)):
        return v
    if isinstance(v, str) and re.fullmatch(r'-?\d+(?:\.\d+)?', v.strip()):
        return float(v) if '.' in v else int(v)
    return None


def _first(d, *keys):
    """First present, non-empty value of several candidate keys (the API's field names are not documented)."""
    if not isinstance(d, dict):
        return None
    for k in keys:
        v = d.get(k)
        if v not in (None, '', [], {}):
            return v
    return None


def _ids_of(lst, kind_hint=None):
    """Ids of a list of entity references ({id, type?} dicts or plain ids)."""
    out = []
    for x in lst or ():
        if isinstance(x, dict):
            i = _num(_first(x, 'id', 'entry', 'ID'))
            t = str(_first(x, 'type', 'kind', 'entity', 'nodeType') or kind_hint or '')
            if isinstance(i, int):
                out.append((t, i))
        elif _num(x) is not None:
            out.append((kind_hint or '', int(_num(x))))
    return out


class WCDB:
    def __init__(self, raw_dir=None):
        self.raw = os.path.abspath(os.path.expanduser(raw_dir or raw_default()))

    # ------------------------------------------------------------------ store
    def path(self, kind, i, tab=None):
        return os.path.join(self.raw, kind, '%d%s.json' % (i, '.' + tab if tab else ''))

    def raw_record(self, kind, i, tab=None):
        p = self.path(kind, i, tab)
        if not os.path.exists(p):
            return None
        try:
            with open(p, encoding='utf-8') as fh:
                d = json.load(fh)
        except (OSError, ValueError):
            return None
        return d if isinstance(d, dict) else None

    def ids(self, kind):
        d = os.path.join(self.raw, kind)
        if not os.path.isdir(d):
            return []
        return sorted(int(m.group(1)) for m in (re.fullmatch(r'(\d+)\.json', f) for f in os.listdir(d)) if m)

    def sources(self):
        s = dict(SOURCE_INFO)
        s['raw'] = self.raw
        s['records'] = {k: len(self.ids(k)) for k in KINDS}
        return {'warcraftdb': s}

    # ------------------------------------------------------------------ records
    def record(self, kind, i):
        r = self.raw_record(kind, i)
        if r is None:
            return None
        out = {'kind': kind, 'id': i, 'found': r.get('status') == 200 and r.get('body') is not None,
               'fetched': r.get('fetched'), 'url': r.get('url'), 'source': 'warcraftdb', 'use': USE,
               'licence': LICENCE, 'forever_evidence': True}
        if not out['found']:
            out['status'] = r.get('status')
            return out
        body = r['body']
        out.update(normalise(kind, body.get('data') if isinstance(body, dict) else None))
        listed = {t.get('slug'): t.get('count') for t in (body or {}).get('tabs') or () if isinstance(t, dict)}
        tabs = {}
        for tab in TABS.get(kind, ()):
            t = self.raw_record(kind, i, tab)
            if t and t.get('status') == 200:
                tabs[tab] = tab_ids(t.get('body'))
            elif tab in listed and not listed[tab]:
                tabs[tab] = []          # the node lists the tab with count 0
        if tabs:
            out['tabs'] = tabs
            if 'starts' in tabs:
                out['starts_quests'] = sorted(tabs['starts'])
            if 'ends' in tabs:
                out['ends_quests'] = sorted(tabs['ends'])
        return out


def tab_ids(body):
    """Quest ids of a tab reply ({columns, rows: [{id, name, ...}], link_node: quest, page, pages, total})."""
    rows = body.get('rows') if isinstance(body, dict) else None
    return sorted({i for _, i in _ids_of(rows if isinstance(rows, list) else ())})


NODE_REF = {'npc': 'n', 'creature': 'n', 'object': 'o', 'gameobject': 'o', 'item': 'i'}
SIDE = {'alliance': 'alliance', 'horde': 'horde', 'both': 'both', 'neutral': 'both'}
_TAG = re.compile(r'<[^>]+>')


def _text(v):
    import html
    return html.unescape(_TAG.sub('', v)).strip() if isinstance(v, str) else None


def _items(lst):
    out = []
    for x in lst or ():
        if isinstance(x, dict) and isinstance(_num(x.get('id')), int):
            out.append({'item': int(_num(x['id'])), 'count': _num(_first(x, 'quantity', 'amount', 'count')) or 1})
    return sorted(out, key=lambda r: r['item']) or None


def normalise(kind, n):
    """The fields check / sources compare, from the reply's `data` block. 'raw_keys' lists that block's keys so a
    reader sees what the API returned; fields the reply lacks stay out."""
    if not isinstance(n, dict):
        return {'raw_keys': None}
    out = {'raw_keys': sorted(n)}
    if isinstance(n.get('name'), str):
        out['name'] = _text(n['name'])
    if kind == 'quest':
        for k in ('level', 'min_level'):
            if _num(n.get(k)) is not None:
                out[k] = _num(n[k])
        if isinstance(n.get('side'), str):
            out['side'] = SIDE.get(n['side'].lower())
        obj = []
        for x in n.get('objectives') or ():
            if isinstance(x, dict) and NODE_REF.get(x.get('link_node')) and isinstance(_num(x.get('link_id')), int):
                obj.append({'ref': NODE_REF[x['link_node']] + str(_num(x['link_id'])), 'count': _num(x.get('amount'))})
        if obj:
            out['objectives'] = sorted({o['ref'] for o in obj})
            out['objective_counts'] = {o['ref']: o['count'] for o in obj if o['count'] is not None}
        r = n.get('rewards')
        if isinstance(r, dict):
            for k, f in (('xp', 'xp'), ('money', 'money')):
                if _num(r.get(k)):
                    out[f] = _num(r[k])
            if _items(r.get('items')):
                out['reward_items'] = _items(r.get('items'))
            if _items(r.get('choice_items')):
                out['reward_choice'] = _items(r.get('choice_items'))
            rep = [{'faction': int(_num(x['id'])), 'value': _num(x.get('value'))} for x in r.get('reputation') or ()
                   if isinstance(x, dict) and isinstance(_num(x.get('id')), int)]
            if rep:
                out['reputation'] = rep
        if isinstance(n.get('zone'), str):
            out['zone'] = n['zone']
    else:
        lv = n.get('level')
        if isinstance(lv, (int, str)):
            m = re.findall(r'\d+', str(lv))
            if m and kind == 'npc':
                out['level'] = [int(m[0]), int(m[-1])]
        if kind == 'npc' and isinstance(n.get('title'), str) and n['title']:
            out['subname'] = _text(n['title'])
        rc = n.get('reaction')
        if kind == 'npc' and isinstance(rc, str):
            fr = set()
            for side, label in re.findall(r'faction-(alliance|horde)[^>]*>\s*([A-Za-z]+)', rc):
                if label.lower() == 'friendly':
                    fr.add(side)
            out['friendly_to'] = 'both' if fr == {'alliance', 'horde'} else (fr.pop() if fr else None)
        if isinstance(n.get('creature_type'), str):
            out['creature_type'] = n['creature_type']
    return out


def load(raw_dir=None):
    return WCDB(raw_dir)


# ---------------------------------------------------------------------------------------------------- fetch
class _NotJson(Exception):
    pass


def _get(url, timeout=30):
    req = urllib.request.Request(url, headers={'User-Agent': USER_AGENT, 'Accept': 'application/json'})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            status, ctype, data = r.status, r.headers.get('Content-Type') or '', r.read(4_000_000)
    except urllib.error.HTTPError as e:
        status, ctype, data = e.code, e.headers.get('Content-Type') or '', e.read(200_000)
    if status == 404:
        return status, None
    if 'json' not in ctype.lower():
        raise _NotJson('HTTP %s, Content-Type %r' % (status, ctype))
    try:
        body = json.loads(data.decode('utf-8'))
    except ValueError:
        raise _NotJson('HTTP %s, reply is not valid JSON' % status)
    return status, body


def _save(path, rec):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + '.tmp'
    with open(tmp, 'w', encoding='utf-8') as fh:
        json.dump(rec, fh, ensure_ascii=False, sort_keys=True)
    os.replace(tmp, path)


def fetch(w, kind, ids, tabs=True, force=False, delay=DELAY, log=None):
    """Fetch node records one by one, then the quest tabs (starts / ends) the node reply lists with a count > 0.
    Returns (done, skipped)."""
    done, skipped = [], []
    state = {'first': True}

    def one(i, tab):
        path = w.path(kind, i, tab)
        if os.path.exists(path) and not force:
            skipped.append({'id': i, 'tab': tab, 'reason': 'already fetched (--force to refetch)'})
            return
        if not state['first']:
            time.sleep(delay)
        state['first'] = False
        url = (TAB_API % (kind, i, tab)) if tab else (API % (kind, i))
        try:
            status, body = _get(url)
        except _NotJson as e:
            raise common.ToolError('not_json', 'stopped: %s for %s is not JSON (bot check / CAPTCHA / error page?). '
                                               'Nothing is bypassed; try again later or look it up in a browser.'
                                   % (e, url))
        except (urllib.error.URLError, OSError) as e:
            raise common.ToolError('network', 'stopped: %s: %s' % (url, e))
        _save(path, {'url': url, 'status': status, 'fetched': common.now(), 'body': body})
        done.append({'id': i, 'tab': tab, 'status': status})
        if log:
            log('%s %s%s: HTTP %s' % (kind, i, ' ' + tab if tab else '', status))

    for i in ids:
        one(i, None)
        if not tabs or not TABS.get(kind):
            continue
        node = (w.raw_record(kind, i) or {}).get('body')
        listed = {t.get('slug'): t.get('count') for t in (node or {}).get('tabs') or () if isinstance(t, dict)}
        for tab in TABS[kind]:
            if tab in ('starts', 'ends') and listed.get(tab):
                one(i, tab)
    return done, skipped


# ---------------------------------------------------------------------------------------------------- commands
def _w(args):
    return load(getattr(args, 'wcdb_raw', None))


def _add(sub, name, help_, doc, func):
    p = sub.add_parser(name, help=help_, description=help_)
    common.add_common_args(p)
    p.add_argument('--wcdb-raw', default=raw_default(), help='raw store (env WCDB_RAW, default %(default)s)')
    p.output_doc = doc
    p.set_defaults(func=func, command_name='wcdb ' + name)
    return p


def _ids(values):
    import wowhead_source
    return wowhead_source.parse_ids(values)


def cmd_fetch(args):
    import sys
    ids = _ids(args.ids)
    if len(ids) > MAX_FETCH:
        raise common.ToolError('too_many', 'at most %d ids per run (no bulk fetching: the site states no licence)'
                               % MAX_FETCH, 2)
    w = _w(args)
    done, skipped = fetch(w, args.kind, ids, tabs=not args.no_tabs, force=args.force,
                          log=lambda s: sys.stderr.write(s + '\n') if args.text else None)
    common.emit(args, 'wcdb fetch', {'kind': args.kind, 'fetched': done, 'skipped': skipped, 'raw': w.raw},
                w.sources(), [], lambda d: '\n'.join(['fetched %d, skipped %d (%s)' % (len(d['fetched']),
                                                                                         len(d['skipped']), d['raw'])]))


def _rec_text(r):
    if not r.get('found'):
        return '%s %s: not found (%s)' % (r['kind'], r['id'], r.get('status') or 'not fetched')
    keys = [k for k in ('name', 'subname', 'level', 'min_level', 'side', 'friendly_to', 'objectives', 'xp', 'money',
                        'reward_items', 'starts', 'ends', 'starts_quests', 'ends_quests') if k in r]
    return '%s %s (warcraftdb, lookup only)\n' % (r['kind'], r['id']) + '\n'.join(
        '  %-13s %s' % (k, json.dumps(r[k], ensure_ascii=False)) for k in keys)


def cmd_record(args):
    w = _w(args)
    out = []
    for i in _ids(args.ids):
        r = w.record(args.cmd, i)
        out.append(r if r is not None else {'kind': args.cmd, 'id': i, 'found': False,
                                            'status': 'not fetched (wcdb fetch %s %d)' % (args.cmd, i)})
    if args.raw:
        out = [dict(r, raw=w.raw_record(args.cmd, r['id'])) for r in out]
    common.emit(args, 'wcdb ' + args.cmd, out, w.sources(), [], lambda d: '\n'.join(_rec_text(r) for r in d))


def cmd_status(args):
    w = _w(args)
    common.emit(args, 'wcdb status', w.sources()['warcraftdb'], w.sources(), [],
                lambda d: 'warcraftdb raw store %s: %s (lookup only, licence: %s)' % (d['raw'], d['records'],
                                                                                    d['licence']))


def register(sub):
    p = _add(sub, 'fetch', 'download single records (1 request / 3 s, at most %d ids, stops on a non-JSON reply)'
             % MAX_FETCH, '{kind, fetched: [{id, tab, status}], skipped: [{id, tab, reason}], raw}', cmd_fetch)
    p.add_argument('kind', choices=KINDS)
    p.add_argument('ids', nargs='+', help='ids (numbers, comma lists, a file or -)')
    p.add_argument('--no-tabs', action='store_true', help='npc/object: do not fetch the starts / ends quest tabs')
    p.add_argument('--force', action='store_true', help='fetch again even when the record is in the store')
    for kind in KINDS:
        p = _add(sub, kind, '%s records from the raw store (never goes online)' % kind,
                 '[{kind, id, found, fetched, url, source, use: lookup, licence, forever_evidence, raw_keys, name, '
                 '...fields}]', cmd_record)
        p.add_argument('ids', nargs='+', help='ids')
        p.add_argument('--raw', action='store_true', help='include the stored reply')
    _add(sub, 'status', 'raw store and record counts', '{name, site, licence, use, raw, records: {kind: n}}',
         cmd_status)
