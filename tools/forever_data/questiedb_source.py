"""Group `qdb`: QuestieDB's Forever data (github.com/Questie/QuestieDB), a LOOKUP source only.

Values from here are used to look things up and to cross-check our data and the other sources; they are never
copied into SQL (the repository's licence is mixed, see LICENCE_NOTE). `qdb update` downloads a fixed list of files
of one pinned commit from raw.githubusercontent.com into $FOREVER_DATA_DIR/questiedb/<commit>/; everything else reads
that folder (parsed once, cached in <cache>/qdb/<commit>/).

Layers (each value keeps its layer):
  trace      src/corrections/Forever/traces/forever{Quest,Npc,Object}Traces.lua: aggregated player traces in Forever.
             source questie_trace, forever_evidence true.
  relations  src/corrections/Forever/traces/foreverQuestRelationTraces.lua (only its code lines; the commented-out
             relations are not applied by Questie either): quest relations inferred from the same traces.
             source questie_trace, forever_evidence true.
  generated  src/corrections/Forever/generated/foreverBase{Quest,Npc,Object}.lua: the delta-base generated from
             Wowhead Forever. source questie_generated, forever_evidence false, derived_from wowhead (it is never a
             second source next to Wowhead).
  de         l10n/Forever/traces/lookup{Quests,Npcs,Objects}/deDE.lua: German names / objective texts seen in traces.
  legacy     src/corrections/Forever/legacy/ and data/Forever/: the converted Classic baseline. Not downloaded, not
             evidence.

Files are Lua modules; they are parsed as data (lualite's literal parser plus field keys like [questKeys.name], enum
symbols like zoneIDs.ELWYNN_FOREST / raceIDs.HUMAN + raceIDs.GNOME, resolved from the parsed enum files). Nothing is
executed.

Python API (used by `check`):

    import questiedb_source
    q = questiedb_source.load(root=None, commit=None, cache_dir=None)   # None when `qdb update` never ran
    q.record(kind, id) -> dict | None      # merged record with per-field layer / provenance
    q.layer(kind, id, layer) -> dict       # normalised fields of one layer ({} when absent)
    q.de(kind, id) -> dict | None          # {name[, subname | objectives]}
    q.ids(kind, layer=None) -> [int]
    q.sources() -> {'questiedb': {...}}
"""
import gzip
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

import common
import lualite

GROUP = 'qdb'
HELP = 'QuestieDB Forever data (lookup only): update from a pinned commit, status, quest/npc/object records, ids'

REPO = 'Questie/QuestieDB'
PINNED = '593e1d512314bfd368db4b9d8e33a94c725a4b89'   # master 2026-11-28 "Add objectives for the 100% mount quests"
RAW_URL = 'https://raw.githubusercontent.com/%s/%s/%s'
API_HEAD = 'https://api.github.com/repos/%s/commits/master' % REPO
USER_AGENT = 'ForeverCore-forever_data/1'
PARSER_VERSION = 2
USE = 'lookup'
LICENCE_NOTE = ('mixed: LICENSE.md says the Questie team accepts copies under GPL-3.0 terms but not every '
                'contributor agreed, otherwise all rights reserved (GitHub: NOASSERTION); lookup / comparison only, '
                'never copied into SQL')
KINDS = ('quest', 'npc', 'object')
TR = 'src/corrections/Forever/traces/'
GEN = 'src/corrections/Forever/generated/'
L10N = 'l10n/Forever/traces/'
LAYER_FILES = {
    ('quest', 'trace'): TR + 'foreverQuestTraces.lua',
    ('npc', 'trace'): TR + 'foreverNpcTraces.lua',
    ('object', 'trace'): TR + 'foreverObjectTraces.lua',
    ('quest', 'relations'): TR + 'foreverQuestRelationTraces.lua',
    ('quest', 'generated'): GEN + 'foreverBaseQuest.lua',
    ('npc', 'generated'): GEN + 'foreverBaseNpc.lua',
    ('object', 'generated'): GEN + 'foreverBaseObject.lua',
}
DE_FILES = {'quest': L10N + 'lookupQuests/deDE.lua', 'npc': L10N + 'lookupNpcs/deDE.lua',
            'object': L10N + 'lookupObjects/deDE.lua'}
META_FILES = {'quest': 'src/meta/questMeta.lua', 'npc': 'src/meta/npcMeta.lua', 'object': 'src/meta/objectMeta.lua'}
ENUM_FILES = ['src/corrections/enum/expansions.lua', 'src/corrections/enum/zones.lua',
              'src/corrections/enum/quests.lua', 'src/corrections/enum/npcs.lua']
FILES = sorted(set(LAYER_FILES.values()) | set(DE_FILES.values()) | set(META_FILES.values()) | set(ENUM_FILES)
               | {'LICENSE.md', 'PROVENANCE.md'})
LAYERS = {
    'trace': {'source': 'questie_trace', 'forever_evidence': True,
              'note': 'aggregated player traces in WoW Forever (QuestieTrace)'},
    'relations': {'source': 'questie_trace', 'forever_evidence': True,
                  'note': 'quest relations inferred from the traces (only the applied, uncommented lines)'},
    'generated': {'source': 'questie_generated', 'forever_evidence': False, 'derived_from': 'wowhead',
                  'note': 'delta-base generated from Wowhead Forever: not a source of its own next to Wowhead'},
}
PRECEDENCE = ('relations', 'trace', 'generated')     # Questie's own order: later layers override earlier ones
KEY_NS = {'questKeys': 'quest', 'npcKeys': 'npc', 'objectKeys': 'object', 'itemKeys': 'item'}
# Questie field -> our name (others keep their Questie name)
CANON = {
    'quest': {'name': 'name', 'questLevel': 'level', 'requiredLevel': 'min_level', 'requiredRaces': 'races_mask',
              'requiredClasses': 'classes_mask', 'startedBy': 'starts', 'finishedBy': 'ends',
              'objectives': 'objectives', 'objectivesText': 'objectives_text', 'preQuestSingle': 'pre_single',
              'preQuestGroup': 'pre_group', 'nextQuestInChain': 'next', 'exclusiveTo': 'exclusive_to',
              'breadcrumbs': 'breadcrumbs', 'breadcrumbForQuestId': 'breadcrumb_for', 'zoneOrSort': 'zone',
              'reputationReward': 'reputation', 'triggerEnd': 'trigger_end', 'sourceItemId': 'source_item',
              'specialFlags': 'special_flags', 'questFlags': 'quest_flags'},
    'npc': {'name': 'name', 'subName': 'subname', 'minLevel': 'level_min', 'maxLevel': 'level_max', 'rank': 'rank',
            'spawns': 'spawns', 'zoneID': 'zone', 'questStarts': 'starts_quests', 'questEnds': 'ends_quests',
            'friendlyToFaction': 'friendly_to', 'factionID': 'faction', 'npcFlags': 'npc_flags',
            'waypoints': None},
    'object': {'name': 'name', 'spawns': 'spawns', 'zoneID': 'zone', 'questStarts': 'starts_quests',
               'questEnds': 'ends_quests', 'factionID': 'faction', 'waypoints': None},
}
HEADER = re.compile(r'^--\s*(Source trace files|Sessions aggregated|Generated at|Candidate files):\s*(.+?)\s*$', re.M)


# ---------------------------------------------------------------------------------------------------- parser
class Symbol(str):
    """An enum symbol that could not be resolved (kept as its name)."""


class _QParser(lualite._Parser):
    """lualite's literal parser plus names: field keys (questKeys.x -> 'x'), enum symbols resolved through env
    (dotted names and [literal] indexing) and '+' sums of numbers. Anything else is still an error."""

    def __init__(self, text, env, unresolved, tables=False):
        super().__init__(text)
        self.env = env
        self.unresolved = unresolved
        self.tables = tables      # a name may stand for a table (enum files: local x = constants.x)

    def value(self):
        v = self.atom()
        while True:
            self.ws()
            if self.peek() == '+':
                self.i += 1
                w = self.atom()
                if isinstance(v, (int, float)) and isinstance(w, (int, float)) and not isinstance(v, bool):
                    v = v + w
                else:
                    v = Symbol('%s+%s' % (v, w))
            else:
                return v

    def atom(self):
        self.ws()
        m = lualite._NAME.match(self.s, self.i)
        if not m or m.group(0) in ('true', 'false', 'nil'):
            return super().value()
        start = self.i
        path = [m.group(0)]
        self.i = m.end()
        while True:
            j = lualite._WS.match(self.s, self.i).end()
            c = self.s[j:j + 1]
            if c == '.' and self.s[j + 1:j + 2] != '.':
                m = lualite._NAME.match(self.s, lualite._WS.match(self.s, j + 1).end())
                if not m:
                    raise self.err('name expected after "."')
                path.append(m.group(0))
                self.i = m.end()
            elif c == '[' and not lualite._LONG_OPEN.match(self.s, j):
                self.i = j + 1
                k = super().value()
                self.ws()
                if self.peek() != ']':
                    raise self.err("']' expected")
                self.i += 1
                path.append(k)
            else:
                break
        if path[0] in KEY_NS and len(path) == 2:
            return path[1]
        cur = self.env
        for p in path:
            if isinstance(cur, dict) and p in cur:
                cur = cur[p]
            else:
                name = '.'.join(map(str, path))
                self.unresolved[name] = self.unresolved.get(name, 0) + 1
                return Symbol(name)
        if isinstance(cur, (dict, list)) and not self.tables:
            raise self.err('a table reference is not a value', start)
        return cur


_ASSIGN = re.compile(r'^(?:local\s+)?([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)\s*=(?!=)', re.M)


def eval_assignments(text, env, unresolved):
    """Top-level (column 0) `[local] a.b = <literal expression>` statements into env; others are skipped."""
    for m in _ASSIGN.finditer(text):
        p = _QParser(text, env, unresolved, tables=True)
        p.i = m.end()
        try:
            v = p.value()
        except lualite.LuaDataError:
            continue
        path = m.group(1).split('.')
        cur = env
        for k in path[:-1]:
            cur = cur.setdefault(k, {})
            if not isinstance(cur, dict):
                break
        else:
            cur[path[-1]] = v
    return env


_RETURN = re.compile(r':Load\s*\(\s*\)(.*?)\breturn\s*(?=\{)', re.S)


def parse_module(text, env, unresolved):
    """The table a `function X:Load() ... return { ... } end` module returns."""
    m = _RETURN.search(text)
    if not m:
        raise lualite.LuaDataError('no "return {" in a :Load() function')
    p = _QParser(text, env, unresolved)
    p.i = m.end()
    v = p.value()
    return v if isinstance(v, dict) else {}


_LOADSTRING = re.compile(r'loadstring\(\s*(?=\[=*\[)')


def parse_l10n(text):
    """l10n.<x>Lookup["deDE"] = loadstring([[return { ... }]]): the returned literal table."""
    m = _LOADSTRING.search(text)
    if not m:
        return {}
    p = lualite._Parser(text)
    p.i = m.end()
    body = p.long_bracket().strip()
    if body.startswith('return'):
        body = body[6:]
    v = lualite.parse_value(body)
    return v if isinstance(v, dict) else {}


def enum_env(texts):
    """Environment for the generated files' symbols from the enum sources (no flavor runtime: Forever race keys,
    Classic class keys, which Forever does not override)."""
    constants = {}
    env = {'constants': constants, 'LibQuestieDB': {'Enum': constants}}
    unresolved = {}
    for t in texts:
        eval_assignments(t, env, unresolved)
    be = constants.get('byExpansion') or {}
    fv = be.get('Forever') or {}
    return {'raceIDs': fv.get('raceKeys') or {}, 'classIDs': fv.get('classKeys') or (be.get('Classic') or {})
            .get('classKeys') or {}, 'zoneIDs': constants.get('zoneIDs') or {},
            'sortKeys': constants.get('sortKeys') or {}, 'npcRanks': constants.get('npcRanks') or {},
            'npcFlags': fv.get('npcFlags') or {}}


def meta_keys(text):
    env = {}
    eval_assignments(text, env, {})
    keys = (env.get('meta') or {}).get('keys')
    return dict(keys) if isinstance(keys, dict) else {}


# ---------------------------------------------------------------------------------------------------- normalise
def _pos(v, i):
    """Element i (0-based) of a Lua sequence parsed as list or {n = ...} dict."""
    if isinstance(v, list):
        return v[i] if i < len(v) else None
    if isinstance(v, dict):
        return v.get(i + 1)
    return None


def _seq(v):
    if isinstance(v, list):
        return [x for x in v if x is not None]
    if isinstance(v, dict):
        return [v[k] for k in sorted(k for k in v if isinstance(k, int))]
    return [v] if v is not None else []


def _ints(v):
    return sorted({int(x) for x in _seq(v) if isinstance(x, (int, float)) and not isinstance(x, bool)})


def _first_id(x):
    if isinstance(x, (list, dict)):
        x = _pos(x, 0)
    return int(x) if isinstance(x, (int, float)) and not isinstance(x, bool) else None


def _spawns(v):
    out = []
    if isinstance(v, dict):
        for z in sorted(k for k in v if isinstance(k, int)):
            pts = [[p[0], p[1]] for p in _seq(v[z]) if isinstance(p, list) and len(p) >= 2]
            out.append({'zone': z, 'coords': pts})
    return out


def jsonable(v):
    if isinstance(v, dict):
        return {str(k): jsonable(x) for k, x in v.items()}
    if isinstance(v, list):
        return [jsonable(x) for x in v]
    return v


def norm_field(kind, field, v):
    """(canonical name, value) of one Questie field value; name None = dropped."""
    canon = CANON.get(kind, {}).get(field, field)
    if canon is None:
        return None, None
    if kind == 'quest':
        if field in ('startedBy', 'finishedBy'):
            refs = ['n%d' % i for i in _ints(_pos(v, 0))] + ['o%d' % i for i in _ints(_pos(v, 1))]
            if field == 'startedBy':
                refs += ['i%d' % i for i in _ints(_pos(v, 2))]
            return canon, sorted(refs)
        if field == 'objectives':
            refs = []
            for pfx, idx in (('n', 0), ('o', 1), ('i', 2)):
                refs += ['%s%d' % (pfx, i) for i in (_first_id(x) for x in _seq(_pos(v, idx))) if i is not None]
            for kc in _seq(_pos(v, 4)):          # killcredit: {{ids}, rootId, text}
                r = _first_id(_pos(kc, 1))
                if r is not None:
                    refs.append('n%d' % r)
            rep = _pos(v, 3)
            out = {'refs': sorted(set(refs))}
            if rep is not None:
                out['reputation'] = jsonable(rep)
            sp = [_first_id(x) for x in _seq(_pos(v, 5))]
            if any(x is not None for x in sp):
                out['spells'] = [x for x in sp if x is not None]
            return canon, out
        if field in ('preQuestSingle', 'preQuestGroup', 'exclusiveTo', 'breadcrumbs', 'childQuests', 'inGroupWith'):
            return canon, _ints(v)
        if field == 'nextQuestInChain':
            return canon, _ints(v)
        if field == 'objectivesText':
            return canon, [x for x in _seq(v) if isinstance(x, str)]
        if field == 'reputationReward':
            return canon, [{'faction': _pos(p, 0), 'value': _pos(p, 1)} for p in _seq(v) if isinstance(p, list)]
        if field == 'triggerEnd':
            return canon, {'text': _pos(v, 0), 'spawns': _spawns(_pos(v, 1))}
    else:
        if field == 'spawns':
            return canon, _spawns(v)
        if field in ('questStarts', 'questEnds'):
            return canon, _ints(v)
    return canon, jsonable(v)


def norm_entry(kind, entry, keys, warn):
    """{field: value} of one entity in one layer; ops records _add / _remove fields."""
    out, ops = {}, {}
    names = {i: n for n, i in keys.items()}
    for k, v in entry.items() if isinstance(entry, dict) else ():
        if isinstance(k, int):
            k = names.get(k, str(k))
        if not isinstance(k, str):
            continue
        op = 'set'
        base = k
        for suf, o in (('_add', 'add'), ('_remove', 'remove')):
            if k.endswith(suf):
                base, op = k[:-len(suf)], o
        if keys and base not in keys:
            warn.add('%s field %r not in the %s meta keys' % (kind, base, kind))
        canon, val = norm_field(kind, base, v)
        if canon is None:
            continue
        if op == 'remove':
            out.setdefault('_removed', {})[canon] = val
            continue
        out[canon] = val
        if op != 'set':
            ops[canon] = op
    if ops:
        out['_ops'] = ops
    return out


# ---------------------------------------------------------------------------------------------------- store
def root_default():
    return os.environ.get('QDB_DIR') or os.path.join(common.default_paths()['base'], 'questiedb')


def current_commit(root):
    try:
        with open(os.path.join(root, 'current'), encoding='utf-8') as fh:
            c = fh.read().strip()
        return c if re.fullmatch(r'[0-9a-f]{40}', c) else None
    except OSError:
        return None


class QDB:
    def __init__(self, root=None, commit=None, cache_dir=None, use_cache=True):
        self.root = os.path.abspath(os.path.expanduser(root or root_default()))
        self.commit = commit or current_commit(self.root)
        if not self.commit:
            raise common.ToolError('qdb_missing', 'no QuestieDB download in %s (run: qdb update)' % self.root)
        self.dir = os.path.join(self.root, self.commit)
        if not os.path.exists(os.path.join(self.dir, '.complete')):
            raise common.ToolError('qdb_missing', 'QuestieDB download %s is incomplete (run: qdb update)' % self.dir)
        self.cache_dir = cache_dir or common.default_paths()['cache']
        self.use_cache = use_cache
        self._data = None

    def text(self, rel):
        with open(os.path.join(self.dir, rel), encoding='utf-8', errors='replace') as fh:
            return fh.read()

    def info(self):
        with open(os.path.join(self.dir, '.complete'), encoding='utf-8') as fh:
            return json.load(fh)

    # ------------------------------------------------------------------ parse / cache
    def cache_path(self):
        return os.path.join(self.cache_dir, 'qdb', self.commit, 'parsed-v%d.json.gz' % PARSER_VERSION)

    def data(self):
        if self._data is not None:
            return self._data
        path = self.cache_path()
        if self.use_cache and os.path.exists(path):
            try:
                with gzip.open(path, 'rt', encoding='utf-8') as fh:
                    d = json.load(fh)
                if d.get('parser') == PARSER_VERSION and d.get('commit') == self.commit:
                    self._data = self._index(d)
                    return self._data
            except (OSError, ValueError):
                pass
        d = self.parse()
        os.makedirs(os.path.dirname(path), exist_ok=True)
        tmp = path + '.tmp'
        with gzip.open(tmp, 'wt', encoding='utf-8') as fh:
            json.dump(d, fh, ensure_ascii=False)
        os.replace(tmp, path)
        self._data = self._index(d)
        return self._data

    @staticmethod
    def _index(d):
        d['by'] = {}
        for key, rows in d['layers'].items():
            d['by'][key] = {int(i): e for i, e in rows}
        d['de_by'] = {k: {int(i): e for i, e in rows} for k, rows in d['de'].items()}
        return d

    def parse(self):
        t0 = time.time()
        env = enum_env([self.text(f) for f in ENUM_FILES])
        keys = {k: meta_keys(self.text(f)) for k, f in META_FILES.items()}
        unresolved, warn, layers, headers = {}, set(), {}, {}
        for (kind, layer), rel in sorted(LAYER_FILES.items()):
            text = self.text(rel)
            headers[rel] = {m.group(1): m.group(2) for m in HEADER.finditer(text[:3000])}
            try:
                tab = parse_module(text, env, unresolved)
            except lualite.LuaDataError as e:
                warn.add('%s: not parsed (%s)' % (rel, e))
                tab = {}
            rows = []
            for i in sorted(k for k in tab if isinstance(k, int)):
                rows.append([i, norm_entry(kind, tab[i], keys.get(kind) or {}, warn)])
            layers['%s/%s' % (kind, layer)] = rows
        de = {}
        for kind, rel in DE_FILES.items():
            try:
                tab = parse_l10n(self.text(rel))
            except (lualite.LuaDataError, OSError) as e:
                warn.add('%s: not parsed (%s)' % (rel, e))
                tab = {}
            rows = []
            for i in sorted(k for k in tab if isinstance(k, int)):
                v = tab[i]
                if kind == 'quest':
                    rows.append([i, {'name': _pos(v, 0), 'objectives': [x for x in _seq(_pos(v, 1))
                                                                        if isinstance(x, str)]}])
                elif kind == 'npc':
                    rows.append([i, {'name': _pos(v, 0), 'subname': _pos(v, 1)}])
                else:
                    rows.append([i, {'name': v if isinstance(v, str) else _pos(v, 0)}])
            de[kind] = rows
        if unresolved:
            warn.add('unresolved enum symbols kept as names: %s' % ', '.join(sorted(unresolved)[:20]))
        return {'parser': PARSER_VERSION, 'commit': self.commit, 'layers': layers, 'de': de, 'headers': headers,
                'meta_keys': {k: sorted(v, key=v.get) for k, v in keys.items()}, 'warnings': sorted(warn),
                'parse_s': round(time.time() - t0, 2)}

    # ------------------------------------------------------------------ queries
    def layer(self, kind, i, layer):
        return (self.data()['by'].get('%s/%s' % (kind, layer)) or {}).get(i) or {}

    def de(self, kind, i):
        return self.data()['de_by'].get(kind, {}).get(i)

    def ids(self, kind, layer=None):
        d = self.data()
        if layer == 'de':
            return sorted(d['de_by'].get(kind, {}))
        out = set()
        for key, rows in d['by'].items():
            k, lay = key.split('/')
            if k == kind and (layer is None or lay == layer):
                out |= set(rows)
        return sorted(out)

    def record(self, kind, i):
        layers = {lay: self.layer(kind, i, lay) for lay in PRECEDENCE}
        layers = {k: v for k, v in layers.items() if v}
        de = self.de(kind, i)
        base = {'kind': kind, 'id': i, 'source': 'questiedb', 'use': USE, 'commit': self.commit}
        if not layers and not de:
            return dict(base, found=False)
        fields = {}
        for lay in PRECEDENCE:
            ent = layers.get(lay) or {}
            for f, v in ent.items():
                if f.startswith('_'):
                    continue
                item = dict(LAYERS[lay], value=v, layer=lay)
                item.pop('note', None)
                if (ent.get('_ops') or {}).get(f):
                    item['op'] = ent['_ops'][f]
                if f not in fields:
                    fields[f] = dict(item, all=[item])
                else:
                    fields[f]['all'].append(item)
        for f in fields.values():
            if len(f['all']) == 1:
                del f['all']
        rec = dict(base, found=True, layers=sorted(layers), forever_evidence=any(LAYERS[x]['forever_evidence']
                                                                                 for x in layers),
                   fields=fields)
        removed = {lay: ent['_removed'] for lay, ent in layers.items() if ent.get('_removed')}
        if removed:
            rec['removed'] = removed
        if de:
            rec['de'] = de
        if not layers:
            rec['note'] = 'only a German name from the trace l10n (no field layer)'
        return rec

    def value(self, kind, i, field, layer):
        """Value of one canonical field in one layer, or None."""
        return self.layer(kind, i, layer).get(field)

    def sources(self):
        info = self.info()
        d = self._data
        return {'questiedb': {'name': 'QuestieDB (Questie) Forever data', 'repo': 'https://github.com/' + REPO,
                              'commit': self.commit, 'commit_date': info.get('commit_date'),
                              'downloaded': info.get('downloaded'), 'licence': LICENCE_NOTE, 'use': USE,
                              'layers': {k: {x: y for x, y in v.items() if x != 'note'} for k, v in LAYERS.items()},
                              'trace_header': (d or {}).get('headers', {}).get(LAYER_FILES[('quest', 'trace')]),
                              'note': 'lookup / comparison only, never copied into SQL; legacy (converted Classic) '
                                      'layer not used'}}


def load(root=None, commit=None, cache_dir=None, use_cache=True):
    return QDB(root, commit, cache_dir, use_cache)


def try_load(root=None, cache_dir=None):
    """(QDB or None, warning or None) for check: a missing download is a warning, not an error."""
    try:
        q = load(root, None, cache_dir)
        q.data()
        return q, None
    except common.ToolError as e:
        return None, 'QuestieDB not available: %s' % e.message


# ---------------------------------------------------------------------------------------------------- update
def _http(url, accept=None, limit=20_000_000):
    h = {'User-Agent': USER_AGENT}
    if accept:
        h['Accept'] = accept
    req = urllib.request.Request(url, headers=h)
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read(limit)


def update(root, commit=None, latest=False, force=False, log=None):
    root = os.path.abspath(os.path.expanduser(root))
    commit_date = None
    if latest:
        try:
            d = json.loads(_http(API_HEAD, 'application/vnd.github+json').decode('utf-8'))
        except (urllib.error.URLError, OSError, ValueError) as e:
            raise common.ToolError('network', 'cannot resolve the newest commit: %s' % e)
        commit = d.get('sha')
        commit_date = ((d.get('commit') or {}).get('committer') or {}).get('date')
    commit = commit or PINNED
    if not re.fullmatch(r'[0-9a-f]{40}', commit or ''):
        raise common.ToolError('bad_commit', 'commit must be a full 40-digit sha: %r' % commit, 2)
    d = os.path.join(root, commit)
    done = os.path.join(d, '.complete')
    if os.path.exists(done) and not force:
        with open(done, encoding='utf-8') as fh:
            info = json.load(fh)
        _set_current(root, commit)
        return dict(info, already=True)
    files = []
    for rel in FILES:
        url = RAW_URL % (REPO, commit, rel)
        try:
            data = _http(url)
        except (urllib.error.URLError, OSError) as e:
            raise common.ToolError('network', 'download failed: %s: %s' % (url, e))
        if not data:
            raise common.ToolError('empty', 'empty file: %s' % url)
        try:
            data.decode('utf-8')
        except UnicodeDecodeError:
            raise common.ToolError('not_text', 'not UTF-8 text: %s' % url)
        p = os.path.join(d, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p + '.tmp', 'wb') as fh:
            fh.write(data)
        os.replace(p + '.tmp', p)
        files.append({'path': rel, 'bytes': len(data)})
        if log:
            log('%s (%d bytes)' % (rel, len(data)))
    info = {'repo': REPO, 'commit': commit, 'commit_date': commit_date, 'downloaded': common.now(), 'files': files,
            'licence': LICENCE_NOTE}
    with open(done, 'w', encoding='utf-8') as fh:
        json.dump(info, fh, indent=1)
    _set_current(root, commit)
    return info


def _set_current(root, commit):
    with open(os.path.join(root, 'current.tmp'), 'w', encoding='utf-8') as fh:
        fh.write(commit + '\n')
    os.replace(os.path.join(root, 'current.tmp'), os.path.join(root, 'current'))


# ---------------------------------------------------------------------------------------------------- commands
def _q(args):
    return load(args.qdb_dir, args.commit, args.cache, not getattr(args, 'no_cache', False))


def _add(sub, name, help_, doc, func):
    p = sub.add_parser(name, help=help_, description=help_)
    common.add_common_args(p)
    p.add_argument('--qdb-dir', default=root_default(), help='download folder (env QDB_DIR, default %(default)s)')
    p.add_argument('--commit', help='use this downloaded commit instead of the current one')
    p.output_doc = doc
    p.set_defaults(func=func, command_name='qdb ' + name)
    return p


def cmd_update(args):
    info = update(args.qdb_dir, args.commit, args.latest, args.force,
                  log=(lambda s: sys.stderr.write(s + '\n')) if args.text else None)
    q = load(args.qdb_dir, info['commit'], args.cache)
    d = q.data()
    info = dict(info, records={k: len(v) for k, v in d['layers'].items()},
                de={k: len(v) for k, v in d['de'].items()})
    common.emit(args, 'qdb update', info, q.sources(), d['warnings'],
                lambda x: 'QuestieDB %s %s in %s; records %s; de %s' % (
                    x['commit'][:12], 'already downloaded' if x.get('already') else 'downloaded', q.dir,
                    x['records'], x['de']))


def cmd_status(args):
    q = _q(args)
    d = q.data()
    out = {'root': q.root, 'dir': q.dir, 'commit': q.commit, 'current': current_commit(q.root),
           'downloaded': q.info().get('downloaded'), 'licence': LICENCE_NOTE, 'use': USE,
           'records': {k: len(v) for k, v in d['layers'].items()}, 'de': {k: len(v) for k, v in d['de'].items()},
           'headers': d['headers'], 'meta_keys': d['meta_keys'], 'cache': q.cache_path(),
           'layers': LAYERS, 'parse_s': d.get('parse_s')}
    common.emit(args, 'qdb status', out, q.sources(), d['warnings'],
                lambda x: 'QuestieDB %s (%s)\nrecords %s\nde %s\nlicence: %s' % (
                    x['commit'], x['dir'], x['records'], x['de'], x['licence']))


def _rec_text(r):
    if not r.get('found'):
        return '%s %s: not in QuestieDB Forever layers' % (r['kind'], r['id'])
    lines = ['%s %s (questiedb %s, lookup only) layers %s' % (r['kind'], r['id'], r['commit'][:12],
                                                              ','.join(r['layers']) or '-')]
    for f, v in sorted(r['fields'].items()):
        lines.append('  %-15s %-9s %s%s' % (f, v['layer'], json.dumps(v['value'], ensure_ascii=False)[:120],
                                            ' (%s)' % v['op'] if v.get('op') else ''))
    if r.get('de'):
        lines.append('  %-15s %-9s %s' % ('de', 'trace', json.dumps(r['de'], ensure_ascii=False)[:160]))
    return '\n'.join(lines)


def cmd_record(args):
    import wowhead_source
    q = _q(args)
    out = [q.record(args.cmd, i) for i in wowhead_source.parse_ids(args.ids)]
    common.emit(args, 'qdb ' + args.cmd, out, q.sources(), q.data()['warnings'],
                lambda d: '\n'.join(_rec_text(r) for r in d))


def cmd_ids(args):
    q = _q(args)
    ids = q.ids(args.kind, None if args.layer == 'any' else args.layer)
    common.emit(args, 'qdb ids', ids, q.sources(), [], lambda d: ' '.join(map(str, d)))


REC_DOC = ('[{kind, id, found, source: questiedb, use: lookup, commit, layers: [trace|relations|generated], '
           'forever_evidence, fields: {<field>: {value, layer, source: questie_trace|questie_generated, '
           'forever_evidence, derived_from?, op?: add, all?: [per layer]}}, removed?, '
           'de?: {name, subname|objectives}}]')


def register(sub):
    p = _add(sub, 'update', 'download the QuestieDB Forever files of a pinned commit (default %s)' % PINNED[:12],
             '{repo, commit, commit_date, downloaded, files: [{path, bytes}], licence, records, de, already?}',
             cmd_update)
    p.add_argument('--latest', action='store_true', help='resolve the newest master commit via api.github.com')
    p.add_argument('--force', action='store_true', help='download again even when the commit is complete')
    _add(sub, 'status', 'downloaded commit, files, record counts per layer, trace headers, licence',
         '{root, dir, commit, current, downloaded, licence, use, records, de, headers, meta_keys, cache, layers}',
         cmd_status)
    for kind in KINDS:
        p = _add(sub, kind, '%s records: fields per layer with provenance, German names (lookup only)' % kind,
                 REC_DOC, cmd_record)
        p.add_argument('ids', nargs='+', help='ids (numbers, comma lists, a file or -)')
    p = _add(sub, 'ids', 'ids of one kind (default: any layer)', '[id, ...]', cmd_ids)
    p.add_argument('kind', choices=KINDS)
    p.add_argument('--layer', choices=('any', 'trace', 'relations', 'generated', 'de'), default='any')
