"""`fdb`: the ForeverDB.net addon data (manifest.json + data/*.lua) as normalised, provenance-tagged records.

Data from ForeverDB.net (GPL-3.0); every output names the data version and build and carries the credit
"Data from ForeverDB.net, build <build>". The Lua files are untrusted data: lualite parses literals only and never
executes anything. QuestCompletist.lua is not GPL-3.0 (its header forbids reuse outside the addon): it is never used
for records; `fdb get` on it warns.

Python API (used by the `check` group; see README.md "## fdb"):

    import fdb_source
    db = fdb_source.load(fdb_dir=None, cache_dir=None, use_cache=True)   # defaults as on the command line
    db.meta()                    -> {version, build, built, addon_version, level_cap, site, layout, root, dir, credit}
    db.quest(id)                 -> record or None
    db.npc(id) / db.item(id) / db.object(id) -> record or None
    db.loot(id, by='npc'|'item') -> [loot row]
    db.rates(quest_id)           -> {quest, title, objective_kinds, items: [{item, name, count, objective_from,
                                    measured: [loot row with samples], other: [loot row]}]} or None
    db.vendor(npc_id)            -> {npc, name, record, items: [vendor row]} or None
    db.rares(zone=None)          -> [rare]
    db.ids(kind, forever_only=False) -> sorted [id]      kind: quest | npc | item | object
    db.search(text, kind=None, limit=50) -> [{kind, id, name, source, forever_evidence}]
    db.table(file, name=None)    -> the parsed Lua table(s) of one data file

A record: {id, kind, known_in: [files], forever_evidence: bool (any value has it), new_in_forever: bool|None,
fields: {name: {value, source, forever_evidence, conflict, all?: [{value, source, forever_evidence, file}]}}}.
`value` is the value of the best source (Forever evidence first, then forever > questie > att > foreverdb >
droptables > cmangos, ForeverDB's own rule "QuestieDB wins over Classic data, never over Forever's data or players'
records"); `all` lists every source's value when more than one source has the field; `conflict` is true when they
disagree.
"""
import hashlib
import json
import os
import re

import common
import fdb_store
import lualite

GROUP = 'fdb'
HELP = 'ForeverDB.net addon data: status/update, raw tables, quest/npc/item/loot/vendor records with provenance'

# source key -> description and whether its values are evidence of what Forever does
SOURCES = {
    'forever': {'name': "WoW Forever: the client, the game cache and players' Companion recordings (ForeverDB)",
                'forever_evidence': True},
    'questie': {'name': "QuestieDB's Forever data (GPL-3.0); evidence unless only its legacy layer has the quest",
                'forever_evidence': True},
    'att': {'name': "AllTheThings' hand-made Forever database (MIT)", 'forever_evidence': True},
    'foreverdb': {'name': 'ForeverDB, origin not stated or mixed Forever/Classic (e.g. "Forever\'s chance first")',
                  'forever_evidence': False},
    'droptables': {'name': 'Drop Tables contributors\' counts (CC BY-SA 4.0), kept apart by ForeverDB as a fallback',
                   'forever_evidence': False},
    'cmangos': {'name': 'Classic data (CMaNGOS classic-db, GPL-3.0): NOT Forever evidence', 'forever_evidence': False},
}
RANK = {'forever': 0, 'questie': 1, 'att': 2, 'foreverdb': 3, 'droptables': 4, 'cmangos': 5}
KINDS = ('quest', 'npc', 'item', 'object')
EXCLUDED_FILES = {'QuestCompletist.lua': 'not GPL-3.0: "do not copy this file out of the addon or reuse it elsewhere"'}


# ---------------------------------------------------------------------------------------------- small parsers
def num(s):
    """'12' -> 12, '1.5' -> 1.5, '' / None -> None, anything else unchanged."""
    if s is None:
        return None
    if isinstance(s, (int, float)):
        return s
    s = s.strip()
    if s == '':
        return None
    try:
        return int(s)
    except ValueError:
        try:
            return float(s)
        except ValueError:
            return s


def nz(v):
    """0 means unknown in several ForeverDB columns."""
    v = num(v)
    return None if v == 0 else v


def tokens(s):
    return [t for t in re.split(r'[\s;,]+', s or '') if t]


def spot(code):
    """base-36 spot 'nos1qy' -> {'map': 1432, 'x': 34.1, 'y': 46.6} (map*1e6 + x*10*1e3 + y*10)."""
    try:
        v = int(code, 36)
    except (TypeError, ValueError):
        return None
    return {'map': v // 1000000, 'x': (v % 1000000) // 1000 / 10.0, 'y': v % 1000 / 10.0}


def spots(s):
    if not s:
        return []
    return [p for p in (spot(t) for t in str(s).split()) if p]


def map_spots(s):
    """Rares.lua 'map:x,y;x,y map2:x,y' -> [{'map','x','y'}]."""
    out = []
    for grp in (s or '').split():
        if ':' not in grp:
            continue
        m, rest = grp.split(':', 1)
        for xy in rest.split(';'):
            if ',' in xy:
                x, y = xy.split(',', 1)
                out.append({'map': num(m), 'x': num(x), 'y': num(y)})
    return out


def refs(s):
    """'n197 o45 i12' -> ['n197', 'o45', 'i12'] (n creature, o object, i item), sorted for comparison."""
    return sorted(tokens(s))


def objectives(s):
    """'c6:10;i5:1' -> [{'type': 'c', 'id': 6, 'count': 10, 'extra': ...}] (c creature, o object, i item, a area trigger)."""
    out = []
    for t in tokens(s):
        m = re.match(r'^([a-z])(\d+)(?::(\d+))?(?::(.*))?$', t)
        if m:
            o = {'type': m.group(1), 'id': int(m.group(2))}
            if m.group(3) is not None:
                o['count'] = int(m.group(3))
            if m.group(4):
                o['extra'] = m.group(4)
            out.append(o)
        else:
            out.append({'raw': t})
    return out


def jsonable(v):
    """Make keys JSON-sortable strings (Lua tables may mix integer and string keys)."""
    if isinstance(v, dict):
        return {str(k): jsonable(x) for k, x in v.items()}
    if isinstance(v, list):
        return [jsonable(x) for x in v]
    return v


def _canon(v):
    return json.dumps(jsonable(v), sort_keys=True, ensure_ascii=False)


# ---------------------------------------------------------------------------------------------- records
class Rec:
    def __init__(self, kind, id_):
        self.kind, self.id = kind, id_
        self.f = {}
        self.files = set()

    def add(self, field, value, source, file, evidence=None):
        if value is None or value == '' or value == [] or value == {}:
            return
        ev = SOURCES[source]['forever_evidence'] if evidence is None else bool(evidence)
        self.f.setdefault(field, []).append({'value': value, 'source': source, 'forever_evidence': ev, 'file': file})
        self.files.add(file)

    def known(self, file):
        self.files.add(file)

    def __bool__(self):
        return bool(self.files)

    def out(self):
        fields = {}
        for name, vals in self.f.items():
            best = min(vals, key=lambda v: (not v['forever_evidence'], RANK[v['source']]))
            e = {'value': best['value'], 'source': best['source'], 'forever_evidence': best['forever_evidence'],
                 'conflict': len({_canon(v['value']) for v in vals}) > 1}
            if len(vals) > 1:
                e['all'] = vals
            fields[name] = e
        nif = fields.get('new_in_forever')
        return {'id': self.id, 'kind': self.kind, 'known_in': sorted(self.files),
                'forever_evidence': any(v['forever_evidence'] for vals in self.f.values() for v in vals),
                'new_in_forever': nif['value'] if nif else None, 'fields': fields}


def flat(rec):
    """{field: value} of a record's best values (for diffs and quick looks)."""
    return {k: v['value'] for k, v in rec['fields'].items()}


# ---------------------------------------------------------------------------------------------- the database
class FDB:
    def __init__(self, fdb_dir=None, cache_dir=None, use_cache=True):
        p = common.default_paths()
        self.inst = fdb_store.resolve(fdb_dir or p['fdb_dir'])
        self.cache = fdb_store.ParseCache(cache_dir if cache_dir is not None else p['cache'], self.inst.version,
                                          use_cache)
        self._files = {}
        self._idx = {}
        self.warnings = []
        self.skipped = {}

    # ------------------------------------------------------------ raw tables
    def file(self, name):
        if not name.endswith('.lua'):
            name += '.lua'
        if name not in self._files:
            path = self.inst.local_files().get(name)
            if not path:
                self._files[name] = {}
                return self._files[name]
            with open(path, 'rb') as f:
                raw = f.read()
            sha = hashlib.sha256(raw).hexdigest()
            parsed = self.cache.get(name, sha)
            if parsed is None:
                try:
                    parsed = lualite.parse(raw.decode('utf-8', 'replace'))
                except lualite.LuaDataError as e:
                    raise common.ToolError('lua_parse_error', '%s: %s' % (name, e))
                self.cache.put(name, sha, parsed)
            self.skipped[name] = parsed.get('skipped') or []
            self._files[name] = parsed['values']
        return self._files[name]

    def table(self, file, name=None, default=None):
        v = self.file(file)
        if name is None:
            return v
        t = v.get(name)
        if t is None or t == []:  # '{}' parses as an empty list; callers then get their default (a dict unless given)
            return default if default is not None else {}
        return t

    def meta(self):
        return dict(self.inst.info(), credit=self.inst.source_info()['credit'])

    def source_info(self):
        return {'foreverdb': self.inst.source_info()}

    # ------------------------------------------------------------ helpers over several files
    def _qg_text(self, idx):
        S = self.table('QuestGuide', 'qgS', [])
        i = num(idx)
        if isinstance(i, int) and 1 <= i <= len(S):
            return S[i - 1]
        return None

    def npc_levels(self):
        """QuestXP.lua's packed creature levels unpacked: {creature: (min, max)} (Forever's observed, else Classic's)."""
        if 'npclv' not in self._idx:
            v = self.file('QuestXP')
            packed = v.get('packed') or v.get('local:packed') or {}
            out = {}
            for key, s in packed.items():
                cur = 0
                for d in str(s).split():
                    try:
                        cur += int(d, 36)
                    except ValueError:
                        continue
                    out[cur] = (key // 100, key % 100)
            for k, lv in (v.get('npcLv') or {}).items() if isinstance(v.get('npcLv'), dict) else []:
                out[k] = (lv // 100, lv % 100)
            self._idx['npclv'] = out
        return self._idx['npclv']

    def npc_seen(self):
        """Creatures ForeverDB says players saw: NPCs.lua / Supplies.lua seen flags, qfNpcSpots, rares seen spots."""
        if 'seen' not in self._idx:
            s = set(self.table('QuestForever', 'qfNpcSpots'))
            for k, r in self.table('NPCs', 'npcs').items():
                if len(r) > 6 and r[6] in (1, True):
                    s.add(k)
            for k, r in (self.table('Supplies', 'supplies').get('vendors') or {}).items():
                if len(r) > 6 and r[6] in (1, True):
                    s.add(k)
            self._idx['seen'] = s
        return self._idx['seen']

    def names(self, kind):
        """{id: [(name, source, file)]} of every name source of a kind."""
        key = 'names_' + kind
        if key in self._idx:
            return self._idx[key]
        out = {}

        def put(i, n, src, f, ev=None):
            if isinstance(n, str) and n:
                out.setdefault(i, []).append((n, src, f, SOURCES[src]['forever_evidence'] if ev is None else ev))
        if kind == 'quest':
            for i, r in self.table('QuestForever', 'qfQuests').items():
                put(i, r.split('|')[0], 'forever', 'QuestForever.lua')
            for i, r in self.table('QuestQuestie', 'qqQuests').items():
                f = r.split('|')
                put(i, f[0], 'questie', 'QuestQuestie.lua', self._questie_ev(f))
            for i, r in self.table('QuestAtt', 'qaQuests').items():
                put(i, r.split('|')[0], 'att', 'QuestAtt.lua')
            for i, r in self.table('QuestClassic', 'qcQuests').items():
                put(i, r.split('|')[0], 'cmangos', 'QuestClassic.lua')
            for r in self.table('Quests', 'newQuests', []):
                if isinstance(r, list) and len(r) > 1:
                    put(r[0], r[1], 'forever', 'Quests.lua')
            for i, n in self.table('QuestGuide', 'qgTitles').items():
                put(i, n, 'foreverdb', 'QuestGuide.lua')
        elif kind == 'npc':
            seen = self.npc_seen()
            for i, n in self.table('QuestForever', 'qfNpcNames').items():
                put(i, n, 'forever', 'QuestForever.lua')
            for i, r in self.table('QuestQuestie', 'qqNpc').items():
                put(i, r.split('|')[0], 'questie', 'QuestQuestie.lua')
            for i, r in self.table('QuestAtt', 'qaNpc').items():
                put(i, r.split('|')[0], 'att', 'QuestAtt.lua')
            for i, r in self.table('QuestClassic', 'qcNpc').items():
                put(i, r.split('|')[0], 'cmangos', 'QuestClassic.lua')
            for i, r in self.table('NPCs', 'npcs').items():
                put(i, r[0], 'foreverdb', 'NPCs.lua', i in seen)
            for i, r in (self.table('Supplies', 'supplies').get('vendors') or {}).items():
                put(i, r[0], 'foreverdb', 'Supplies.lua', i in seen)
            for i, r in self.table('Rares', 'rareRows').items():
                put(i, r.split('|')[0], 'foreverdb', 'Rares.lua')
            for i, r in self.table('Pets', 'petBeasts').items():
                put(i, r.get('n'), 'foreverdb', 'Pets.lua', bool(r.get('fv')))
            for inst in self.table('Loot', 'lootDB').get('inst') or []:
                for b in inst.get('bosses') or []:
                    if b.get('npc'):
                        put(b['npc'], b.get('name'), 'forever', 'Loot.lua')
        elif kind == 'item':
            for i, n in self.table('QuestForever', 'qfItems').items():
                put(i, n, 'forever', 'QuestForever.lua')
            for i, r in self.table('Dungeons', 'dgItems').items():
                put(i, r.split('|')[0], 'forever', 'Dungeons.lua')
            for i, r in self.table('QuestGuide', 'qgItems').items():
                put(i, r.split('|')[0], 'foreverdb', 'QuestGuide.lua')
            for i, n in self.table('NPCs', 'soldNames').items():
                put(i, n, 'foreverdb', 'NPCs.lua')
            for i, n in self.table('SearchNames', 'searchItemNames').items():
                put(i, n, 'foreverdb', 'SearchNames.lua')
        elif kind == 'object':
            for i, r in self.table('QuestQuestie', 'qqObj').items():
                put(i, r.split('|')[0], 'questie', 'QuestQuestie.lua')
            for i, r in self.table('QuestClassic', 'qcObj').items():
                put(i, r.split('|')[0], 'cmangos', 'QuestClassic.lua')
        self._idx[key] = out
        return out

    def name(self, kind, i):
        ns = self.names(kind).get(i)
        if not ns:
            return None
        return min(ns, key=lambda n: (not n[3], RANK[n[1]]))[0]

    @staticmethod
    def _questie_ev(f):
        layer = f[7] if len(f) > 7 else ''
        return any(c in layer for c in 'ncta')

    # ------------------------------------------------------------ quests
    def quest_refs(self):
        """{('n'|'o'|'i', id): {'starts': set(quest), 'ends': set(quest)}} over every quest source."""
        if 'qrefs' in self._idx:
            return self._idx['qrefs']
        out = {}
        for file, tname, si, ei in (('QuestForever', 'qfQuests', 4, 5), ('QuestQuestie', 'qqQuests', 4, 5),
                                    ('QuestAtt', 'qaQuests', 4, 5), ('QuestClassic', 'qcQuests', 9, 10)):
            src = {'QuestForever': 'forever', 'QuestQuestie': 'questie', 'QuestAtt': 'att',
                   'QuestClassic': 'cmangos'}[file]
            for q, r in self.table(file, tname).items():
                f = r.split('|')
                for col, what in ((si, 'starts'), (ei, 'ends')):
                    for t in refs(f[col] if col < len(f) else ''):
                        m = re.match(r'^([noi])(\d+)$', t)
                        if m:
                            out.setdefault((m.group(1), int(m.group(2))), {}).setdefault(what, {}) \
                                .setdefault(q, set()).add(src)
        self._idx['qrefs'] = out
        return out

    def quest(self, q):
        q = int(q)
        R = Rec('quest', q)
        # QuestForever.lua: the Forever client, game cache and players
        r = self.table('QuestForever', 'qfQuests').get(q)
        F = 'QuestForever.lua'
        if r is not None:
            R.known(F)
            f = (r.split('|') + [''] * 13)[:13]
            R.add('title', f[0], 'forever', F)
            R.add('level', num(f[1]), 'forever', F)
            R.add('min_level', nz(f[2]), 'forever', F)
            R.add('objective_text', f[3], 'forever', F)
            R.add('starts', refs(f[4]), 'forever', F)
            R.add('ends', refs(f[5]), 'forever', F)
            R.add('players_seen', num(f[6]), 'forever', F)
            R.add('new_in_forever', f[7] == '1', 'forever', F)
            R.add('prev_quest_confirmed', nz(f[8]), 'forever', F)
            R.add('lowest_level_completed', nz(f[9]), 'forever', F)
            R.add('side', f[10] or None, 'forever', F)
            R.add('lowest_offer_level', nz(f[11]), 'forever', F)
            R.add('classes_mask', nz(f[12]), 'forever', F)
        poi = self.table('QuestForever', 'qfPoi').get(q)
        if poi:
            R.add('client_poi', {'start': spots(poi.get('s')), 'end': spots(poi.get('e')),
                                 'objectives': {str(k): spots(v) for k, v in (poi.get('o') or {}).items()}},
                  'forever', F)
        seen = self.table('QuestForever', 'qfSeen').get(q)
        if seen:
            R.add('seen_spots', {'offered': spots(seen.get('s')), 'handed_in': spots(seen.get('e')),
                                 'objectives': {str(k): spots(v) for k, v in (seen.get('o') or {}).items()}},
                  'forever', F)
        removed = self.table('QuestForever', 'qfRemoved', [])
        if (isinstance(removed, dict) and removed.get(q)) or (isinstance(removed, list) and q in removed):
            R.add('unavailable', True, 'forever', F)
        tw = self.table('QuestForever', 'qfTwin').get(q)
        if tw:
            R.add('twins', [num(t) for t in tokens(str(tw))], 'forever', F)
        # QuestQuestie.lua / QuestAtt.lua: same layout
        for file, tname, src in (('QuestQuestie', 'qqQuests', 'questie'), ('QuestAtt', 'qaQuests', 'att')):
            r = self.table(file, tname).get(q)
            if r is None:
                continue
            F = file + '.lua'
            R.known(F)
            f = (r.split('|') + [''] * 11)[:11]
            ev = self._questie_ev(f) if src == 'questie' else None
            R.add('title', f[0], src, F, ev)
            R.add('level', num(f[1]), src, F, ev)
            R.add('min_level', nz(f[2]), src, F, ev)
            R.add('races_mask', nz(f[3]), src, F, ev)
            R.add('starts', refs(f[4]), src, F, ev)
            R.add('ends', refs(f[5]), src, F, ev)
            R.add('objectives', objectives(f[6]), src, F, ev)
            R.add('%s_layer' % src, f[7], src, F, ev)
            R.add('classes_mask', nz(f[8]), src, F, ev)
            R.add('%s_overrides' % src, f[9], src, F, ev)
            R.add('side', f[10] or None, src, F, ev)
            if src == 'questie' and 'n' in f[7]:
                R.add('new_in_forever', True, src, F, ev)
        # QuestClassic.lua: CMaNGOS
        r = self.table('QuestClassic', 'qcQuests').get(q)
        F = 'QuestClassic.lua'
        if r is not None:
            R.known(F)
            f = (r.split('|') + [''] * 16)[:16]
            for i, name, conv in ((0, 'title', str), (1, 'level', num), (2, 'min_level', nz), (3, 'side', str),
                                  (4, 'classes_mask', nz), (5, 'races_mask', nz), (6, 'needs_all', tokens),
                                  (7, 'needs_one_of', tokens), (8, 'exclusive_group', nz), (9, 'starts', refs),
                                  (10, 'ends', refs), (11, 'objectives', objectives), (12, 'skill', str),
                                  (13, 'flags', str), (14, 'reputation', str), (15, 'breadcrumb_for', nz)):
                v = conv(f[i])
                if name in ('needs_all', 'needs_one_of'):
                    v = [num(x) for x in v]
                R.add(name, v, 'cmangos', F)
        if self.table('QuestClassic', 'qcGone').get(q):
            # ForeverDB's conclusion from players' recordings (they recorded quests like it and never this one)
            R.add('likely_not_in_forever', True, 'forever', F)
        dur = self.table('QuestClassic', 'qcDuring').get(q)
        if dur:
            R.add('only_while_in_log_of', tokens(dur), 'cmangos', F)
        # Quests.lua: new Forever quests players found
        for row in self.table('Quests', 'newQuests', []):
            if isinstance(row, list) and row and row[0] == q:
                F = 'Quests.lua'
                row = (row + [None] * 8)[:8]
                R.add('title', row[1], 'forever', F)
                R.add('level', row[2], 'forever', F)
                R.add('zone', row[3], 'forever', F)
                R.add('giver_name', row[7], 'forever', F)
                if row[4]:
                    R.add('giver_spot', {'map': row[4], 'x': row[5], 'y': row[6]}, 'forever', F)
                R.add('new_in_forever', True, 'forever', F)
        # QuestXP.lua
        F = 'QuestXP.lua'
        xp = (self.table('QuestXP', 'qxp').get('q') or {}).get(q)
        R.add('xp', xp, 'forever', F)
        R.add('objective_kinds', self.table('QuestXP', 'qobj').get(q), 'forever', F)
        # QuestGuide.lua: the site's quest guide
        g = self.table('QuestGuide', 'qgQuests').get(q)
        if g is not None:
            F = 'QuestGuide.lua'
            R.known(F)
            f = (g.split('|') + [''] * 17)[:17]
            srcs = f[3] + '--'

            def gs(c):
                return {'f': 'forever', 'c': 'cmangos'}.get(c, 'foreverdb')
            R.add('zone', self._qg_text(f[0]), 'foreverdb', F)
            R.add('text', self._qg_text(f[1]), gs(srcs[0]), F)
            R.add('objectives_text', self._qg_text(f[2]), gs(srcs[1]), F)
            R.add('money', num(f[4]), gs(f[5][:1]), F)
            if f[6]:
                xpl = f[6].split(':')
                R.add('xp_seen', {'xp': num(xpl[0]), 'level': num(xpl[1]) if len(xpl) > 1 else None}, 'forever', F)
            rsrc = gs(f[9][:1])
            R.add('reward_items', [_count(t) for t in tokens(f[7])], rsrc, F)
            R.add('reward_choice', [_count(t) for t in tokens(f[8])], rsrc, F)
            rep = []
            for t in tokens(f[10]):
                a, _, b = t.partition(':')
                rep.append({'faction': self._qg_text(a) or a, 'value': num(b)})
            R.add('reputation_reward', rep, 'foreverdb', F)
            for col, name in ((11, 'quests_before'), (12, 'quests_after')):
                lst = [{'id': num(t.rstrip('f')), 'forever_link': t.endswith('f')} for t in tokens(f[col])]
                R.add(name, lst, 'foreverdb', F, any(x['forever_link'] for x in lst))
            R.add('tips', [self._qg_text(t) or t for t in tokens(f[13])], 'foreverdb', F)
            R.add('item_given', nz(f[14]), 'foreverdb', F)
            R.add('group_size', nz(f[15]), 'foreverdb', F)
            if f[16]:
                cr = {}
                for part in f[16].split(';'):
                    cls, _, rest = part.partition('=')
                    get, _, choose = rest.partition('/')
                    cr[cls] = {'get': [_count(t) for t in tokens(get)], 'choose': [_count(t) for t in tokens(choose)]}
                R.add('class_rewards_seen', cr, 'forever', F)
        t = self.table('QuestGuide', 'qgTitles').get(q)
        R.add('title', t, 'foreverdb', 'QuestGuide.lua')
        return R.out() if R else None

    # ------------------------------------------------------------ npcs
    def npc(self, n):
        n = int(n)
        R = Rec('npc', n)
        seen = n in self.npc_seen()
        F = 'QuestForever.lua'
        R.add('name', self.table('QuestForever', 'qfNpcNames').get(n), 'forever', F)
        R.add('seen_spots', spots(self.table('QuestForever', 'qfNpcSpots').get(n)), 'forever', F)
        for file, tname, src in (('QuestQuestie', 'qqNpc', 'questie'), ('QuestAtt', 'qaNpc', 'att'),
                                 ('QuestClassic', 'qcNpc', 'cmangos')):
            r = self.table(file, tname).get(n)
            if r is not None:
                F = file + '.lua'
                R.known(F)
                name, _, sp = r.partition('|')
                R.add('name', name, src, F)
                R.add('spots', spots(sp), src, F)
        r = self.table('NPCs', 'npcs').get(n)
        if r:
            F = 'NPCs.lua'
            r = (list(r) + [None] * 7)[:7]
            ev = r[6] in (1, True)
            R.add('name', r[0], 'foreverdb', F, ev)
            R.add('title', r[1], 'foreverdb', F, ev)
            R.add('place', {'map': r[2], 'x': r[3], 'y': r[4]} if r[2] else None, 'forever' if ev else 'cmangos', F)
            R.add('side', r[5], 'foreverdb', F, ev)
            R.add('seen_in_forever', ev, 'foreverdb', F, ev)
        sells = self.table('NPCs', 'npcSells').get(n)
        if sells:
            R.add('sells', {'items': sells[0], 'recipes': sells[1] if len(sells) > 1 else None}, 'foreverdb',
                  'NPCs.lua', seen)
        trains = []
        for cls, lst in self.table('NPCs', 'classTrainers').items():
            if n in (lst or []):
                trains.append('class:' + cls)
        for prof, lst in self.table('NPCs', 'profTrainers').items():
            if n in (lst or []):
                trains.append('profession:' + prof)
        R.add('trainer', sorted(trains), 'foreverdb', 'NPCs.lua', seen)
        v = (self.table('Supplies', 'supplies').get('vendors') or {}).get(n)
        if v:
            F = 'Supplies.lua'
            v = (list(v) + [None] * 8)[:8]
            ev = v[6] in (1, True)
            R.add('name', v[0], 'foreverdb', F, ev)
            R.add('title', v[1], 'foreverdb', F, ev)
            R.add('place', {'map': v[2], 'x': v[3], 'y': v[4]} if v[2] else None, 'forever' if ev else 'cmangos', F)
            R.add('side', v[5] or None, 'foreverdb', F, ev)
        rr = self.table('Rares', 'rareRows').get(n)
        if rr:
            rare = self._rare(n, rr)
            F = 'Rares.lua'
            R.add('name', rare['name'], 'foreverdb', F)
            for fld in ('level', 'rank'):
                src = rare[fld + '_source']
                R.add(fld, rare[fld], src, F)
            R.add('creature_type', rare['type'], 'foreverdb', F)
            R.add('respawn_seconds', rare['respawn_seconds'], 'foreverdb', F)
            R.add('spawns', rare['spawns'], 'cmangos', F)
            R.add('seen_spots', rare['seen_spots'], 'forever', F)
            R.add('rare', True, 'foreverdb', F)
        pet = self.table('Pets', 'petBeasts').get(n)
        if pet:
            F = 'Pets.lua'
            ev = bool(pet.get('fv'))
            R.add('name', pet.get('n'), 'foreverdb', F, ev)
            R.add('pet_family', pet.get('fam'), 'foreverdb', F, ev)
            lv = pet.get('lv')
            if isinstance(lv, list) and lv:
                R.add('level', [lv[0], lv[-1]], 'foreverdb', F, ev)
            R.add('attack_speed', pet.get('spd'), 'cmangos' if pet.get('spdSrc') == 'classic' else 'foreverdb', F)
            where = pet.get('where') or []
            R.add('pet_places', [{'map': w.get('m'), 'zone': w.get('z'), 'x': w.get('x'), 'y': w.get('y'),
                                  'count': w.get('n'), 'seen_in_forever': bool(w.get('fv')),
                                  'approx': bool(w.get('approx'))} for w in where], 'foreverdb', F,
                  any(w.get('fv') for w in where))
        lv = self.npc_levels().get(n)
        if lv:
            R.add('level', list(lv), 'foreverdb', 'QuestXP.lua')
        for inst in self.table('Loot', 'lootDB').get('inst') or []:
            for b in inst.get('bosses') or []:
                if b.get('npc') == n:
                    R.add('boss_of', {'instance': inst.get('id'), 'name': inst.get('name')}, 'forever', 'Loot.lua')
                    R.add('name', b.get('name'), 'forever', 'Loot.lua')
        qr = self.quest_refs().get(('n', n)) or {}
        for what in ('starts', 'ends'):
            d = qr.get(what) or {}
            by = {}
            for q, srcs in d.items():
                for s in srcs:
                    by.setdefault(s, []).append(q)
            for s, qs in by.items():
                R.add(what + '_quests', sorted(qs), s, {'forever': 'QuestForever.lua', 'questie': 'QuestQuestie.lua',
                                                        'att': 'QuestAtt.lua', 'cmangos': 'QuestClassic.lua'}[s])
        return R.out() if R else None

    def object(self, o):
        o = int(o)
        R = Rec('object', o)
        for file, tname, src in (('QuestQuestie', 'qqObj', 'questie'), ('QuestClassic', 'qcObj', 'cmangos')):
            r = self.table(file, tname).get(o)
            if r is not None:
                F = file + '.lua'
                R.known(F)
                name, _, sp = r.partition('|')
                R.add('name', name, src, F)
                R.add('spots', spots(sp), src, F)
        qr = self.quest_refs().get(('o', o)) or {}
        for what in ('starts', 'ends'):
            for q, srcs in (qr.get(what) or {}).items():
                for s in srcs:
                    R.add(what + '_quests', [q], s, {'forever': 'QuestForever.lua', 'questie': 'QuestQuestie.lua',
                                                     'att': 'QuestAtt.lua', 'cmangos': 'QuestClassic.lua'}[s])
        return R.out() if R else None

    # ------------------------------------------------------------ rares
    def _rare(self, n, row):
        f = (row.split('|') + [''] * 17)[:17]
        loot = []
        for e in (f[15] or '').split('~'):
            p = e.split(',', 4)
            if len(p) >= 4 and p[0].isdigit():
                src = 'forever' if p[3] == 's' else 'cmangos' if p[3] == 'c' else 'foreverdb'
                loot.append({'item': int(p[0]), 'col2': num(p[1]), 'chance_pct': num(p[2]), 'source': src,
                             'forever_evidence': SOURCES[src]['forever_evidence'],
                             'name': p[4] if len(p) > 4 else None})

        def s(c):
            return 'forever' if c == 's' else 'cmangos' if c == 'c' else 'foreverdb'
        return {'npc': n, 'name': f[0], 'level': [num(f[1]), num(f[2])], 'level_source': s(f[3]),
                'rank': num(f[4]), 'rank_source': s(f[5]), 'type': f[6] or None,
                'respawn_seconds': [num(f[7]), num(f[8])], 'display': num(f[9]), 'pool_limit': num(f[10]),
                'flags': f[11] or None, 'spawns': map_spots(f[12]), 'seen_spots': map_spots(f[13]),
                'seen_info': f[14] or None, 'loot': loot, 'instance': num(f[16])}

    def zone_maps(self):
        """{lower-case zone name: uiMap} from ForeverDB rows that pair both (Quests.lua, Pets.lua)."""
        if 'zones' not in self._idx:
            z = {}
            for r in self.table('Quests', 'newQuests', []):
                if isinstance(r, list) and len(r) > 4 and isinstance(r[3], str) and r[4]:
                    z.setdefault(r[3].lower(), r[4])
            for p in self.table('Pets', 'petBeasts').values():
                for w in p.get('where') or []:
                    if w.get('z') and w.get('m'):
                        z.setdefault(w['z'].lower(), w['m'])
            self._idx['zones'] = z
        return self._idx['zones']

    def rares(self, zone=None):
        rows = self.table('Rares', 'rareRows')
        ids = sorted(rows)
        if zone is not None:
            zm = num(zone)
            if not isinstance(zm, int):
                zm = self.zone_maps().get(str(zone).lower())
                if zm is None:
                    raise common.ToolError('zone_unknown', 'zone %r: give a uiMap id or a zone name ForeverDB knows'
                                           % zone)
            by = self.table('Rares', 'rareByMap').get(zm)
            ids = sorted(num(t) for t in tokens(by)) if by else []
        return [self._rare(i, rows[i]) for i in ids if i in rows]

    # ------------------------------------------------------------ loot
    def loot_rows(self):
        """Every creature/object -> item drop row of every file, as
        {npc|object, item, chance_pct, share_pct, samples, samples_of, source, forever_evidence, file, ...}."""
        if 'loot' in self._idx:
            return self._idx['loot']
        rows = []

        def add(item, who, src, file, ev=None, **kw):
            r = {'item': item, 'source': src, 'forever_evidence': SOURCES[src]['forever_evidence'] if ev is None
                 else ev, 'file': file}
            r.update(who)
            r.update({k: v for k, v in kw.items() if v is not None})
            rows.append(r)

        def who(t):
            m = re.match(r'^([no])(\d+)$', t)
            if not m:
                return None
            return {'npc' if m.group(1) == 'n' else 'object': int(m.group(2))}
        for item, s in self.table('QuestRates', 'qrItem').items():
            for part in str(s).split(';'):
                p = part.split(':')
                w = who(p[0]) if p else None
                if w and len(p) >= 3:
                    add(item, w, 'forever', 'QuestRates.lua', chance_pct=num(p[1]) / 100.0 if num(p[1]) is not None
                        else None, samples=num(p[2]), samples_of='looted corpses')
        names = None
        for item, s in self.table('LootCommunity', 'lcItem').items():
            for part in str(s).split(';'):
                p = part.split('~')
                if len(p) >= 3:
                    if names is None:
                        names = {}
                        for i, ns in self.names('npc').items():
                            for nm in ns:
                                names.setdefault(nm[0].lower(), set()).add(i)
                    ids = sorted(names.get(p[0].lower(), ()))
                    w = {'npc': ids[0]} if len(ids) == 1 else {'npc_candidates': ids} if ids else {}
                    add(item, dict(w, npc_name=p[0]), 'droptables', 'LootCommunity.lua',
                        chance_pct=num(p[1]) / 100.0 if isinstance(num(p[1]), (int, float)) else None,
                        samples=num(p[2]), samples_of='corpses opened')
        for inst in self.table('Loot', 'lootDB').get('inst') or []:
            groups = [(b.get('npc'), b.get('name'), b.get('loot')) for b in inst.get('bosses') or []]
            if inst.get('trash'):
                groups.append((None, 'trash', inst.get('trash')))
            for npc, bname, s in groups:
                for e in str(s or '').split(';'):
                    p = (e.split(':') + [''] * 6)[:6]
                    if not p[0].isdigit():
                        continue
                    src = 'forever' if p[2] == 'f' else 'cmangos' if p[2] == 'c' else 'foreverdb'
                    w = {'npc': npc} if npc else {}
                    add(int(p[0]), dict(w, npc_name=bname, instance=inst.get('id')), src, 'Loot.lua',
                        chance_pct=nz(p[1]), samples=num(p[4]), samples_of='looted kills' if p[4] else None,
                        drops_seen=num(p[5]), hidden={'1': 'hidden by Blizzard', '2': 'revealed by players'}.get(p[3]))
        for n, row in self.table('Rares', 'rareRows').items():
            for l in self._rare(n, row)['loot']:
                add(l['item'], {'npc': n}, l['source'], 'Rares.lua', chance_pct=l['chance_pct'], col2=l['col2'])
        for item, d in self.table('QuestXP', 'qdrop').items():
            for npc, pct in (d or {}).items():
                add(item, {'npc': npc}, 'foreverdb', 'QuestXP.lua', chance_pct=pct)
        for item, s in self.table('QuestClassic', 'qcItem').items():
            for t in tokens(s):
                a, _, pct = t.partition(':')
                w = who(a)
                if w:
                    add(item, w, 'cmangos', 'QuestClassic.lua', chance_pct=num(pct))
        for mp, d in self.table('QuestClassic', 'dgClassic').items():
            order = {}
            for t in tokens(d.get('npc')):
                o, _, c = t.partition(':')
                order[o] = num(c)
            for t in tokens(d.get('loot')):
                p = t.split(':')
                if len(p) >= 3 and p[0].isdigit():
                    w = {'npc': order[p[1]]} if order.get(p[1]) else {}
                    add(int(p[0]), dict(w, instance=mp), 'cmangos', 'QuestClassic.lua', chance_pct=num(p[2]))
        for item, s in self.table('QuestForever', 'qfItemSrc').items():
            for t in tokens(s):
                a, _, share = t.partition(':')
                w = who(a)
                if w:
                    add(item, w, 'forever', 'QuestForever.lua', share_pct=num(share))
        for item, s in self.table('QuestQuestie', 'qqItem').items():
            for t in tokens(s):
                w = who(t)
                if w:
                    add(item, w, 'questie', 'QuestQuestie.lua')
        self._idx['loot'] = rows
        return rows

    def loot(self, i, by='npc'):
        i = int(i)
        if by not in ('npc', 'item', 'object'):
            raise common.ToolError('bad_argument', '--by must be npc, item or object')
        out = []
        for r in self.loot_rows():
            if (by == 'item' and r['item'] == i) or (by != 'item' and r.get(by) == i) or \
                    (by == 'npc' and i in r.get('npc_candidates', ())):
                out.append(r)
        out.sort(key=lambda r: (not r['forever_evidence'], RANK[r['source']], -(r.get('samples') or 0),
                                -(r.get('chance_pct') or 0), r['item']))
        return out

    def rates(self, q):
        q = int(q)
        rec = self.quest(q)
        if not rec:
            return None
        items = {}
        for v in (rec['fields'].get('objectives') or {}).get('all') or \
                ([rec['fields']['objectives']] if 'objectives' in rec['fields'] else []):
            for o in v['value']:
                if o.get('type') == 'i':
                    items.setdefault(o['id'], {'count': o.get('count'), 'from': set()})['from'].add(v['source'])
        out = []
        for item, info in sorted(items.items()):
            rows = self.loot(item, by='item')
            out.append({'item': item, 'name': self.name('item', item), 'count': info['count'],
                        'objective_from': sorted(info['from']),
                        'measured': [r for r in rows if r.get('samples')],
                        'other': [r for r in rows if not r.get('samples')]})
        return {'quest': q, 'title': (rec['fields'].get('title') or {}).get('value'), 'items': out,
                'objective_kinds': (rec['fields'].get('objective_kinds') or {}).get('value')}

    # ------------------------------------------------------------ items
    def item(self, i):
        i = int(i)
        R = Rec('item', i)
        for n, src, f, ev in self.names('item').get(i, []):
            R.add('name', n, src, f, ev)
        for file, tname in (('Dungeons', 'dgItems'), ('QuestGuide', 'qgItems')):
            r = self.table(file, tname).get(i)
            if r and '|' in r:
                R.add('quality', num(r.split('|')[1]), 'forever' if file == 'Dungeons' else 'foreverdb', file + '.lua')
        facts = self.table('Items', 'items').get(i)
        if facts:
            F = 'Items.lua'
            R.known(F)
            prof = self.table('Items', 'professions', [])
            ranks = self.table('Items', 'repRanks', [])

            def lname(lst, k):
                k = num(k)
                return lst[k - 1] if isinstance(k, int) and 1 <= k <= len(lst) else k
            for fact in facts.split('|'):
                if not fact:
                    continue
                c, body = fact[0], fact[1:]
                p = body.split('~')
                if c == 'n':
                    R.add('new_in_forever', True, 'forever', F)
                elif c == 'c':
                    R.add('changed_in_forever', True, 'forever', F)
                elif c == 'r':
                    R.add('reputation_required', {'faction': p[0], 'rank': lname(ranks, p[1]) if len(p) > 1 else None},
                          'forever', F)
                elif c == 'm':
                    R.add('made_by', {'profession': lname(prof, p[0]), 'skill': num(p[1]) if len(p) > 1 else None},
                          'foreverdb', F)
                elif c == 'u':
                    R.add('used_in', {'recipes': num(p[0]), 'professions': [lname(prof, x) for x in
                                                                            tokens(p[1] if len(p) > 1 else '')]},
                          'foreverdb', F)
                elif c == 'v':
                    p += [''] * 4
                    ev = p[3] == '1'
                    R.add('vendors_summary', {'vendors': num(p[0]), 'first_vendor': p[1], 'zone': p[2],
                                              'seen_in_forever': ev}, 'foreverdb', F, ev)
                elif c == 'd':
                    p += [''] * 5
                    classic = p[2] == '1'
                    R.add('drop_summary', {'best_source': p[0], 'chance_x10': num(p[1]), 'classic': classic,
                                           'sources': num(p[3]), 'chance_x100': num(p[4])},
                          'cmangos' if classic else 'forever', F)
                elif c == 'q':
                    p += ['']
                    classic = p[1] == '1'
                    R.add('quest_summary', {'quest_title': p[0], 'classic': classic},
                          'cmangos' if classic else 'forever', F)
                elif c == 's':
                    p += ['']
                    R.add('drops_seen', {'drops': num(p[0]), 'players': num(p[1])}, 'forever', F)
                else:
                    R.add('fact_' + c, body, 'foreverdb', F)
        vend = self.vendor_rows_by_item().get(i)
        if vend:
            for r in vend:
                R.add('sold_by', [r['npc']], r['source'], r['file'], r['forever_evidence'])
        sc = self.table('NPCs', 'soldCount').get(i)
        R.add('vendor_count', sc, 'foreverdb', 'NPCs.lua')
        drops = self.loot(i, by='item')
        if drops:
            by = {}
            for r in drops:
                k = (r['source'], r['file'], r['forever_evidence'])
                by.setdefault(k, []).append({k2: v for k2, v in r.items()
                                             if k2 not in ('item', 'source', 'file', 'forever_evidence')})
            for (src, f, ev), lst in by.items():
                R.add('drops_from', lst, src, f, ev)
        qr = self.quest_refs().get(('i', i)) or {}
        for q, srcs in (qr.get('starts') or {}).items():
            for s in srcs:
                R.add('starts_quests', [q], s, {'forever': 'QuestForever.lua', 'questie': 'QuestQuestie.lua',
                                                'att': 'QuestAtt.lua', 'cmangos': 'QuestClassic.lua'}[s])
        return R.out() if R else None

    # ------------------------------------------------------------ vendors
    def vendor_rows(self):
        if 'vend' in self._idx:
            return self._idx['vend']
        seen = self.npc_seen()
        rows = []
        for item, lst in self.table('NPCs', 'sold').items():
            lst = list(lst or [])
            for k in range(0, len(lst) - 3, 4):
                npc = lst[k]
                rows.append({'npc': npc, 'item': item, 'price_copper': lst[k + 1], 'stack': lst[k + 2],
                             'limited': bool(lst[k + 3]), 'source': 'foreverdb', 'forever_evidence': npc in seen,
                             'file': 'NPCs.lua'})
        for npc, v in ((self.table('Supplies', 'supplies').get('vendors')) or {}).items():
            v = list(v)
            ev = len(v) > 6 and v[6] in (1, True)
            for item in (v[7] if len(v) > 7 and isinstance(v[7], list) else []):
                rows.append({'npc': npc, 'item': item, 'source': 'foreverdb', 'forever_evidence': ev,
                             'file': 'Supplies.lua'})
        for v in self.table('Loot', 'lootDB').get('vend') or []:
            if not v.get('npc'):
                continue
            for t in str(v.get('items') or '').split(';'):
                p = t.split(':')
                if p and p[0].isdigit():
                    st = p[1] if len(p) > 1 else ''
                    rows.append({'npc': v['npc'], 'item': int(p[0]),
                                 'standing': ('pvp rank ' + st[1:]) if st.startswith('r') else num(st),
                                 'price_copper': nz(p[2]) if len(p) > 2 else None,
                                 'hidden': {'1': 'hidden by Blizzard', '2': 'revealed by players'}.get(
                                     p[3] if len(p) > 3 else ''), 'faction': v.get('faction'), 'kind': v.get('kind'),
                                 'source': 'forever' if v.get('fv') else 'foreverdb',
                                 'forever_evidence': bool(v.get('fv')), 'file': 'Loot.lua'})
        self._idx['vend'] = rows
        return rows

    def vendor_rows_by_item(self):
        if 'vend_item' not in self._idx:
            d = {}
            for r in self.vendor_rows():
                d.setdefault(r['item'], []).append(r)
            self._idx['vend_item'] = d
        return self._idx['vend_item']

    def vendor(self, n):
        n = int(n)
        items = [dict(r, name=self.name('item', r['item'])) for r in self.vendor_rows() if r['npc'] == n]
        rec = self.npc(n)
        if not items and not rec:
            return None
        items.sort(key=lambda r: (r['item'], RANK[r['source']]))
        return {'npc': n, 'name': (rec or {}).get('fields', {}).get('name', {}).get('value'),
                'record': rec, 'items': items}

    # ------------------------------------------------------------ ids / search
    def ids(self, kind, forever_only=False):
        if kind not in KINDS:
            raise common.ToolError('bad_argument', 'kind must be one of %s' % ', '.join(KINDS))
        key = 'ids_%s_%s' % (kind, forever_only)
        if key in self._idx:
            return self._idx[key]
        ev = {}  # id -> any forever evidence

        def put(i, e):
            if isinstance(i, int):
                ev[i] = ev.get(i, False) or bool(e)
        for i, ns in self.names(kind).items():
            for n in ns:
                put(i, n[3])
        if kind == 'quest':
            for i in self.table('QuestForever', 'qfQuests'):
                put(i, True)
            for i, r in self.table('QuestQuestie', 'qqQuests').items():
                put(i, self._questie_ev(r.split('|')))
            for i in self.table('QuestAtt', 'qaQuests'):
                put(i, True)
            for i in self.table('QuestClassic', 'qcQuests'):
                put(i, False)
            for i in self.table('QuestGuide', 'qgQuests'):
                put(i, False)
            for i in (self.table('QuestXP', 'qxp').get('q') or {}):
                put(i, True)
            for i in self.table('QuestXP', 'qobj'):
                put(i, True)
        elif kind == 'npc':
            for i in self.table('QuestForever', 'qfNpcSpots'):
                put(i, True)
            for (t, i) in self.quest_refs():
                if t == 'n':
                    put(i, False)
            for r in self.loot_rows():
                if r.get('npc'):
                    put(r['npc'], r['forever_evidence'] and r['source'] == 'forever')
            for i in self.npc_levels():
                put(i, False)
        elif kind == 'item':
            for i, facts in self.table('Items', 'items').items():
                put(i, any(f[:1] in 'ncs' and f[:1] for f in facts.split('|')))
            for r in self.loot_rows():
                put(r['item'], r['forever_evidence'])
            for r in self.vendor_rows():
                put(r['item'], r['forever_evidence'])
        elif kind == 'object':
            for (t, i), d in self.quest_refs().items():
                if t == 'o':
                    put(i, any('forever' in s or 'att' in s for w in d.values() for s in w.values()))
            for r in self.loot_rows():
                if r.get('object'):
                    put(r['object'], r['forever_evidence'])
        out = sorted(i for i, e in ev.items() if e or not forever_only)
        self._idx[key] = out
        return out

    def search(self, text, kind=None, limit=50):
        t = text.lower()
        out = []
        for k in ([kind] if kind else KINDS):
            hits = {}
            for i, ns in self.names(k).items():
                for n, src, f, ev in ns:
                    if t in n.lower():
                        h = hits.setdefault((i, n), {'kind': k, 'id': i, 'name': n, 'sources': set(),
                                                     'forever_evidence': False})
                        h['sources'].add(src)
                        h['forever_evidence'] = h['forever_evidence'] or ev
            for h in hits.values():
                h['sources'] = sorted(h['sources'], key=RANK.get)
                out.append(h)
        out.sort(key=lambda h: (h['name'].lower() != t, not h['forever_evidence'], h['kind'], h['id']))
        return out[:limit] if limit else out

    # ------------------------------------------------------------ files
    def files(self):
        man = self.inst.manifest_files()
        out = []
        for name, path in self.inst.local_files().items():
            v = self.file(name)
            tables = {}
            for k, t in v.items():
                tables[str(k)] = _shape(t)
            m = man.get(name)
            sha = fdb_store.sha256_file(path)
            out.append({'file': name, 'bytes': os.path.getsize(path), 'sha256': sha,
                        'manifest_ok': (m.get('sha256') == sha) if m else None, 'tables': tables,
                        'skipped_statements': len(self.skipped.get(name, [])),
                        'excluded': EXCLUDED_FILES.get(name)})
        return out


def _count(t):
    a, _, b = t.partition(':')
    return {'item': num(a), 'count': num(b) if b else 1}


def _shape(t):
    if isinstance(t, dict):
        return {'type': 'map', 'records': len(t)}
    if isinstance(t, list):
        return {'type': 'list', 'records': len(t)}
    return {'type': type(t).__name__}


def load(fdb_dir=None, cache_dir=None, use_cache=True):
    """The Python API: an FDB over the data in fdb_dir (default: env FDB_DIR or ~/forever-data/foreverdb)."""
    return FDB(fdb_dir, cache_dir, use_cache)


# ---------------------------------------------------------------------------------------------- commands
def _db(args):
    return load(args.fdb_dir, args.cache, not getattr(args, 'no_cache', False))


def _emit(args, db, data, warnings=None, text=None):
    w = list(warnings or []) + db.warnings
    common.emit(args, args.command_name, data, sources=db.source_info(), warnings=w, text=text)


def _ids(values):
    out = []
    for v in values:
        try:
            out.append(int(v))
        except ValueError:
            raise common.ToolError('bad_argument', 'not an id: %r' % v, 2)
    return out


def _rec_text(r):
    if not r:
        return '(not found)'
    lines = ['%s %s  known in %s  forever_evidence=%s' % (r['kind'], r['id'], ', '.join(r['known_in']),
                                                           r['forever_evidence'])]
    for k, v in r['fields'].items():
        val = json.dumps(jsonable(v['value']), ensure_ascii=False)
        if len(val) > 110:
            val = val[:107] + '...'
        lines.append('  %-24s %-10s %s%s %s' % (k, v['source'], 'E' if v['forever_evidence'] else '-',
                                               '!' if v['conflict'] else ' ', val))
    return '\n'.join(lines)


def cmd_status(args):
    inst = fdb_store.resolve(args.fdb_dir)
    st = fdb_store.status(inst)
    w = []
    if st['counts']['mismatch'] or st['counts']['missing']:
        w.append('%d files differ from the manifest, %d are missing' % (st['counts']['mismatch'],
                                                                         st['counts']['missing']))
    if st['ignored_files']:
        w.append('ignored non-data files in data/: %s' % ', '.join(repr(n) for n in st['ignored_files']))
    if not st['has_manifest']:
        w.append('no manifest.json: sha256 not checked')

    def text(d):
        return ('ForeverDB %s, build %s, addon %s (%s layout, %s)\n%d files: %s; built %s, %s days old'
                % (d['version'], d['build'], d['addon_version'], d['layout'], d['dir'], d['file_count'],
                   ', '.join('%s %d' % kv for kv in d['counts'].items() if kv[1]), d['built'], d['age_days']))
    common.emit(args, 'fdb status', st, sources={'foreverdb': inst.source_info()}, warnings=w, text=text)


def cmd_update(args):
    res = fdb_store.update(args.fdb_dir, args.base_url, dry_run=args.dry_run, seed=args.seed,
                           manifest_url=args.manifest_url)
    inst = fdb_store.resolve(args.fdb_dir, must_exist=False)

    def text(d):
        if d.get('up_to_date'):
            return 'up to date: %s' % d['new_version']
        return '%s -> %s%s: %d added, %d changed, %d removed, %d unchanged (%d bytes to download)' % (
            d['old_version'], d['new_version'], ' (dry run)' if d['dry_run'] else '', len(d['added']),
            len(d['changed']), len(d['removed']), d['unchanged'], d['download_bytes'])
    common.emit(args, 'fdb update', res, sources={'foreverdb': inst.source_info()} if inst else {}, text=text)


def cmd_files(args):
    db = _db(args)
    data = db.files()
    _emit(args, db, data, text=lambda d: '\n'.join('%-22s %9d %s %s' % (
        f['file'], f['bytes'], f['sha256'][:12], ', '.join('%s=%s' % (k, v.get('records', '')) for k, v in
                                                            f['tables'].items())) for f in d))


def _walk(v, path):
    for p in path:
        if isinstance(v, list):
            try:
                i = int(p)
            except ValueError:
                raise common.ToolError('path_not_found', 'list index must be a number (1-based): %r' % p)
            if not 1 <= i <= len(v):
                raise common.ToolError('path_not_found', 'index %d outside 1..%d' % (i, len(v)))
            v = v[i - 1]
        elif isinstance(v, dict):
            k = num(p)
            if k in v:
                v = v[k]
            elif p in v:
                v = v[p]
            else:
                raise common.ToolError('path_not_found', 'no key %r' % p)
        else:
            raise common.ToolError('path_not_found', 'cannot descend into a %s at %r' % (type(v).__name__, p))
    return v


def cmd_get(args):
    db = _db(args)
    name = args.file if args.file.endswith('.lua') else args.file + '.lua'
    db.inst.path(name)
    w = []
    if name in EXCLUDED_FILES:
        w.append('%s is %s; it is not used for records' % (name, EXCLUDED_FILES[name]))
    v = _walk(db.file(name), args.path)
    total = len(v) if isinstance(v, (list, dict)) else None
    if args.limit and isinstance(v, dict) and len(v) > args.limit:
        v = dict(list(v.items())[:args.limit])
        w.append('showing %d of %d entries (--limit)' % (args.limit, total))
    elif args.limit and isinstance(v, list) and len(v) > args.limit:
        v = v[:args.limit]
        w.append('showing %d of %d entries (--limit)' % (args.limit, total))
    if db.skipped.get(name):
        w.append('%d statements of %s are not literals and were skipped' % (len(db.skipped[name]), name))
    _emit(args, db, {'file': name, 'path': args.path, 'entries': total, 'value': jsonable(v)}, w)


def _records(args, fn, kind):
    db = _db(args)
    recs, w = [], []
    for i in _ids(args.ids):
        r = getattr(db, fn)(i)
        if r is None:
            w.append('%s %d: not in the ForeverDB data' % (kind, i))
            recs.append({'id': i, 'kind': kind, 'found': False})
        else:
            recs.append(jsonable(dict(r, found=True)))
    _emit(args, db, recs, w, text=lambda d: '\n\n'.join(_rec_text(r) if r.get('found') else '%s %s: not found'
                                                         % (kind, r['id']) for r in d))


def cmd_quest(args):
    _records(args, 'quest', 'quest')


def cmd_npc(args):
    _records(args, 'npc', 'npc')


def cmd_item(args):
    _records(args, 'item', 'item')


def cmd_object(args):
    _records(args, 'object', 'object')


def _loot_text(rows, db):
    out = []
    for r in rows:
        who = r.get('npc') or r.get('object') or r.get('npc_candidates') or r.get('npc_name') or '-'
        out.append('%-8s %-8s %-10s %s %7s %6s  %s' % (r['item'], who, r['source'], 'E' if r['forever_evidence'] else '-',
                                                      r.get('chance_pct', r.get('share_pct', '')), r.get('samples', ''),
                                                      r['file']))
    return '\n'.join(out) or '(none)'


def cmd_loot(args):
    db = _db(args)
    rows = db.loot(args.id, args.by)
    for r in rows:
        r['item_name'] = db.name('item', r['item'])
        if r.get('npc') and 'npc_name' not in r:
            r['npc_name'] = db.name('npc', r['npc'])
    w = [] if rows else ['no loot rows for %s %s' % (args.by, args.id)]
    _emit(args, db, rows, w, text=lambda d: _loot_text(d, db))


def cmd_rates(args):
    db = _db(args)
    out, w = [], []
    for q in _ids(args.ids):
        r = db.rates(q)
        if r is None:
            w.append('quest %d: not in the ForeverDB data' % q)
            continue
        if not r['items']:
            w.append('quest %d: no item objectives known (objective kinds: %s)' % (q, r['objective_kinds']))
        out.append(r)

    def text(d):
        lines = []
        for r in d:
            lines.append('quest %s %s' % (r['quest'], r['title']))
            for it in r['items']:
                lines.append('  item %s %s x%s' % (it['item'], it['name'], it['count']))
                for m in it['measured']:
                    lines.append('    %-8s %6.2f%% of %5s %-12s %s' % (m.get('npc') or m.get('npc_name'),
                                                                     m.get('chance_pct') or 0, m['samples'],
                                                                     m['source'], m['file']))
        return '\n'.join(lines)
    _emit(args, db, out, w, text=text)


def cmd_rares(args):
    db = _db(args)
    rows = db.rares(args.zone)
    _emit(args, db, rows, text=lambda d: '\n'.join('%-7s %-30s %s-%s rank %s %s' % (
        r['npc'], r['name'], r['level'][0], r['level'][1], r['rank'], r['level_source']) for r in d))


def cmd_vendor(args):
    db = _db(args)
    out, w = [], []
    for n in _ids(args.ids):
        v = db.vendor(n)
        if v is None:
            w.append('npc %d: not in the ForeverDB data' % n)
            continue
        if not v['items']:
            w.append('npc %d: no items sold in the ForeverDB data' % n)
        if not args.with_record:
            v.pop('record', None)
        out.append(jsonable(v))
    _emit(args, db, out, w, text=lambda d: '\n'.join('%s %s\n' % (v['npc'], v['name']) + '\n'.join(
        '  %-7s %-36s %8s %-9s %s' % (i['item'], i['name'], i.get('price_copper', ''), i['source'], i['file'])
        for i in v['items']) for v in d))


def cmd_ids(args):
    db = _db(args)
    ids = db.ids(args.kind, args.forever_only)
    _emit(args, db, ids, text=lambda d: ' '.join(map(str, d)))


def cmd_search(args):
    db = _db(args)
    hits = db.search(args.query, args.kind, args.limit)
    _emit(args, db, hits, text=lambda d: '\n'.join('%-6s %-8s %s  (%s)' % (h['kind'], h['id'], h['name'],
                                                                           ','.join(h['sources'])) for h in d))


def _snapshot(db, kind):
    out = {}
    for i in db.ids(kind):
        r = getattr(db, kind)(i)
        if r:
            out[i] = {k: _canon(v['value']) for k, v in r['fields'].items()}
    return out


def cmd_diff(args):
    a = load(args.dir_a, args.cache, not args.no_cache)
    b = load(args.dir_b, args.cache, not args.no_cache)
    kinds = [args.kind] if args.kind else list(KINDS)
    data = {'a': a.meta(), 'b': b.meta(), 'kinds': {}}
    for k in kinds:
        sa, sb = _snapshot(a, k), _snapshot(b, k)
        added = sorted(set(sb) - set(sa))
        removed = sorted(set(sa) - set(sb))
        changed = []
        for i in sorted(set(sa) & set(sb)):
            fa, fb = sa[i], sb[i]
            ch = sorted(f for f in set(fa) | set(fb) if fa.get(f) != fb.get(f))
            if ch:
                changed.append({'id': i, 'fields': ch})
        lim = args.limit
        data['kinds'][k] = {'added': len(added), 'removed': len(removed), 'changed': len(changed),
                            'added_ids': added[:lim] if lim else added, 'removed_ids': removed[:lim] if lim else removed,
                            'changed_ids': changed[:lim] if lim else changed}
    sources = {'foreverdb': b.inst.source_info(), 'foreverdb_a': a.inst.source_info()}

    def text(d):
        return '%s -> %s\n' % (d['a']['version'], d['b']['version']) + '\n'.join(
            '%-7s +%d -%d ~%d' % (k, v['added'], v['removed'], v['changed']) for k, v in d['kinds'].items())
    common.emit(args, 'fdb diff', data, sources=sources, warnings=a.warnings + b.warnings, text=text)


def register(sub):
    def add(name, func, desc, doc, ids=None):
        p = sub.add_parser(name, help=desc, description=desc)
        common.add_common_args(p)
        p.add_argument('--no-cache', action='store_true', help='parse the Lua files again, ignore the parse cache')
        if ids:
            p.add_argument('ids', nargs='+', metavar=ids)
        p.output_doc = doc
        p.set_defaults(func=func, command_name='fdb ' + name)
        return p

    p = add('status', cmd_status, 'installed data version, build, addon version, sha256 of every file against the '
            'manifest (ok/mismatch/missing/extra) and age',
            '{version, build, built, addon_version, layout, dir, file_count, counts{ok,mismatch,missing,extra,'
            'unchecked}, age_days, versions, ignored_files, files:[{file, bytes, sha256, status}]}')
    p = add('update', cmd_update, 'fetch the manifest (downloads/addon-manifest.json), download the changed and new files into a new version '
            'folder (unchanged ones are copied), verify sha256, switch `current`, keep the old version',
            '{old_version, new_version, up_to_date, dry_run, added[], changed[], removed[], unchanged, '
            'download_bytes, switched, version_dir?, downloaded[]?, kept_versions[]?}')
    p.add_argument('--dry-run', action='store_true', help='only fetch the manifest and show what would change')
    p.add_argument('--base-url', default=fdb_store.DEFAULT_BASE_URL, help='site to fetch from (default %(default)s)')
    p.add_argument('--manifest-url', help='manifest location if it is not <base-url>' + fdb_store.DEFAULT_MANIFEST_PATH + '; file urls in it '
                   'stay relative to --base-url')
    p.add_argument('--seed', help='flat data folder to copy unchanged files from when --fdb-dir is new')
    add('files', cmd_files, 'every data file: size, sha256, its tables and their record counts',
        '[{file, bytes, sha256, manifest_ok, tables{name: {type map|list, records}}, skipped_statements, excluded}]')
    p = add('get', cmd_get, 'a raw parsed Lua table of one file (path: table names / keys; list indexes are 1-based)',
            '{file, path[], entries, value}')
    p.add_argument('file', help='data file, e.g. QuestForever or QuestForever.lua')
    p.add_argument('path', nargs='*', help='table name, then keys (e.g. qfQuests 88807)')
    p.add_argument('--limit', type=int, default=50, help='entries of a list/map to show (0 = all, default %(default)s)')
    rec_doc = ('[{id, kind, found, known_in[], forever_evidence, new_in_forever, fields{name: {value, source, '
               'forever_evidence, conflict, all?[{value, source, forever_evidence, file}]}}}]')
    add('quest', cmd_quest, 'quest records joined from every quest file, each value with its source', rec_doc, 'quest')
    add('npc', cmd_npc, 'creature records (names, places, vendor/trainer/rare/pet facts, quests) with sources',
        rec_doc, 'npc')
    add('item', cmd_item, 'item records (names, Items.lua facts, vendors, drop sources) with sources', rec_doc, 'item')
    add('object', cmd_object, 'game object records (names, spots, quests) with sources', rec_doc, 'object')
    p = add('loot', cmd_loot, 'drop rows of a creature (or object) or of an item from every loot source',
            '[{item, item_name, npc|object|npc_candidates?, npc_name?, chance_pct?, share_pct?, samples?, samples_of?, '
            'source, forever_evidence, file, instance?, drops_seen?, hidden?}]')
    p.add_argument('id', type=int)
    p.add_argument('--by', choices=('npc', 'item', 'object'), default='npc', help='what the id is (default npc)')
    add('rates', cmd_rates, 'drop rates and sample sizes of the items a quest asks for',
        '[{quest, title, objective_kinds, items:[{item, name, count, objective_from[], measured:[loot row], '
        'other:[loot row]}]}]', 'quest')
    p = add('rares', cmd_rares, 'rare creatures (Rares.lua), optionally of one zone',
            '[{npc, name, level[2], level_source, rank, rank_source, type, respawn_seconds[2], spawns[], '
            'seen_spots[], loot[], instance, ...}]')
    p.add_argument('--zone', help='uiMap id or zone name')
    p = add('vendor', cmd_vendor, 'what a vendor sells (NPCs.lua, Supplies.lua, Loot.lua reputation/PvP vendors)',
            '[{npc, name, items:[{item, name, price_copper?, stack?, limited?, standing?, source, forever_evidence, '
            'file}], record?}]', 'npc')
    p.add_argument('--with-record', action='store_true', help='include the npc record')
    p = add('ids', cmd_ids, 'every id of a kind the data knows', '[id]')
    p.add_argument('kind', choices=KINDS)
    p.add_argument('--forever-only', action='store_true', help='only ids with at least one value that is Forever evidence')
    p = add('search', cmd_search, 'find quests, creatures, items, objects by name (substring, any case)',
            '[{kind, id, name, sources[], forever_evidence}]')
    p.add_argument('query', help='text to look for')
    p.add_argument('--kind', choices=KINDS)
    p.add_argument('--limit', type=int, default=50, help='0 = all (default %(default)s)')
    p = add('diff', cmd_diff, 'ids added/removed/changed (with the changed fields) per kind between two data folders',
            '{a: meta, b: meta, kinds{kind: {added, removed, changed, added_ids[], removed_ids[], '
            'changed_ids[{id, fields[]}]}}}')
    p.add_argument('dir_a')
    p.add_argument('dir_b')
    p.add_argument('--kind', choices=KINDS)
    p.add_argument('--limit', type=int, default=200, help='ids listed per category (0 = all, default %(default)s)')
