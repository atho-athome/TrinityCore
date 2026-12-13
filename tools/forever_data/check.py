"""check group: compare the Forever community data (ForeverDB, Wowhead Forever) and the client DB2 with the core's
world database. Read-only: the world/hotfixes databases are read through variant_matrix's ReadOnlyMySQL (SELECT only,
READ ONLY session), the client DB2 files through client_diff's wdc5 reader. Nothing is written anywhere except the
optional result file of --save (<cache>/check/<kind>.json).

Every result is a list of entities, each with findings in one stable shape (see FINDING_DOC and README.md "check"):
the verdict says how ours relates to the sources, status_suggestion maps it to the variant matrix statuses, and
`actionable` says whether AGENTS.md's evidence bar is met (two independent Forever sources, the client, or for deDE
texts de.wowhead / the client).
"""
import datetime
import math
import os
import re
import struct
import sys
import time

import common

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
GROUP = 'check'
HELP = 'compare ForeverDB / Wowhead Forever / client data with the core (world DB, client DB2): findings per field'

# ------------------------------------------------------------------------------------------------ verdicts / statuses
VERDICTS = {
    'agree': 'ours matches two or more sources (or the client)',
    'single_source': 'ours matches the only source that has a value',
    'ours_differs': 'the sources agree, ours has another value',
    'sources_disagree': 'the sources disagree with each other (ours may match one of them, see note)',
    'missing_in_ours': 'the sources have it, ours does not',
    'only_in_ours': 'ours has it, no source knows it',
    'no_data': 'no source value (or the value cannot be mapped, see note)',
    'ours_outside_interval': 'loot: our chance lies outside the 99% Wilson interval of a measurement with n >= 50',
    'low_samples': 'loot: only measurements with fewer than 50 samples',
    'de_missing_in_ours': 'texts-de: de.wowhead has a German text, ours has none',
    'de_differs': 'texts-de: our German text differs from de.wowhead (after normalisation)',
    'de_no_source': 'texts-de: no German source text (no de.wowhead page or empty field)',
    'de_objective_missing_in_ours': 'texts-de: de.wowhead has a German text for this quest objective, ours has none',
    'de_objective_differs': 'texts-de: our German quest objective text differs from de.wowhead (after normalisation)',
    'de_objective_no_source': 'texts-de: ours has no German text for this quest objective and there is no usable '
                              'source (no de.wowhead page, or its objective rows cannot be mapped; see note)',
}
STATUS = {'agree': 'confirmed', 'single_source': 'determined', 'ours_differs': 'missing', 'missing_in_ours': 'missing',
          'ours_outside_interval': 'missing', 'de_missing_in_ours': 'missing', 'de_differs': 'missing',
          'de_objective_missing_in_ours': 'missing', 'de_objective_differs': 'missing',
          'de_objective_no_source': 'missing',
          'sources_disagree': 'unknown', 'only_in_ours': 'unknown', 'no_data': 'na', 'low_samples': 'na',
          'de_no_source': 'na'}
# entity verdict = the first of these that one of its findings has
PRIORITY = ['missing_in_ours', 'ours_outside_interval', 'ours_differs', 'de_missing_in_ours', 'de_differs',
            'de_objective_missing_in_ours', 'de_objective_differs', 'sources_disagree', 'only_in_ours',
            'de_objective_no_source', 'single_source', 'low_samples', 'de_no_source', 'agree', 'no_data']
CHANGE_VERDICTS = ('missing_in_ours', 'ours_differs', 'ours_outside_interval', 'de_missing_in_ours', 'de_differs',
                   'de_objective_missing_in_ours', 'de_objective_differs')
SOURCES = ('foreverdb', 'wowhead', 'client')
MIN_SAMPLES = 50
Z99 = 2.5758293035489    # two-sided 99%

FINDING_DOC = ('{kind, id, name, field, verdict, ours, foreverdb, wowhead, client:[the client after the hotfixes], '
               'client_db2:[the client DB2 alone], client_hotfix:[the hotfixes database alone], evidence:[source labels '
               'with a value], status_suggestion, actionable, note, questiedb, questiedb_layer:[trace|generated|null], '
               'warcraftdb, confirmed_by:[independent groups agreeing with confirmed_value: foreverdb|questie|wowhead|'
               'warcraftdb|client], confirmed_value:[sources|ours|null], lookup_confirmed:[n groups only the lookup '
               'sources add], lookup_differs:[lookup labels that disagree with confirmed_value], '
               'lookup_match_ours:[lookup labels that match ours when confirmed_value is sources]}')
LOOKUP_DOC = ('; questiedb / warcraftdb are lookup values (use: lookup): verdict, evidence and actionable never use '
              'them; questie (ForeverDB questie/att + QuestieDB trace) and wowhead (Wowhead + QuestieDB generated) '
              'count as one group each')
ENTITY_DOC = ('{summary: {<kind>: {entities: {<verdict>: n}, findings: {<verdict>: n}, lookup: {missing_entities, '
              'missing_lookup_confirmed, findings_lookup_confirmed, change_findings_lookup_confirmed, '
              'findings_lookup_differs}}}, '
              'entities: [{kind, id, name, verdict, status_suggestion, '
              'findings: [' + FINDING_DOC + ']}], options{...}}; --jsonl: one finding per line' + LOOKUP_DOC)
STUB_DOC = ('; --verification-stub: {yaml, entries, findings, target, kind, checked} (--text: the YAML only, '
            '--jsonl: {id, kind, entity, findings} per entry)')
STUB_HELP = ('print suggested doc/matrix/verification.yaml entries (status unknown, sources cited) for the actionable '
             'findings shown; never writes the file')


# ------------------------------------------------------------------------------------------------ pure helpers
def wilson(k, n, z=Z99):
    """Wilson score interval of k successes in n trials, in percent (lo, hi). n = 0 -> (0, 100)."""
    if n <= 0:
        return 0.0, 100.0
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return max(0.0, c - h) * 100, min(1.0, c + h) * 100


# Human, Dwarf, Night Elf, Gnome (race id - 1 = bit) + bit 32; Orc, Undead, Tauren, Troll + bit 33. Bits 32 / 33 are
# the side marker bits of the Forever quest data: ours uses 2^32 + 77 / 2^33 + 178, and quests with only that bit are
# one-side quests (93963 "Exploring the Alliance" = 2^32, 92598 "The Gift of Skysight" = 2^33, ForeverDB and Wowhead
# agree on the side).
CLASSIC_ALLIANCE = 1 | 4 | 8 | 64 | (1 << 32)
CLASSIC_HORDE = 2 | 16 | 32 | 128 | (1 << 33)
# Warrior Paladin Hunter Rogue Priest Shaman Mage Warlock Druid
CLASSIC_CLASSES = 1 | 2 | 4 | 8 | 16 | 64 | 128 | 256 | 1024


def side_of_mask(mask):
    """Race mask -> alliance / horde / both. Only the 8 Classic races (bits 0-7) and the side bits 32 / 33 count:
    Forever has no other races and the sources fill the other bits differently (Questie 333 = 77 + 256).
    0, -1 and masks with races of both sides are 'both'; a mask without a Classic race is None (unmappable)."""
    if mask is None:
        return None
    mask = int(mask)
    if mask in (0, -1) or mask >= 2 ** 64 - 1:
        return 'both'
    a, h = bool(mask & CLASSIC_ALLIANCE), bool(mask & CLASSIC_HORDE)
    return 'both' if a and h else 'alliance' if a else 'horde' if h else None


def classes_of_mask(mask):
    """Class mask -> its Classic class bits (int, CLASSIC_CLASSES = 1503), 'all' for 0 / -1 / every Classic class,
    None when no Classic class bit is set (unmappable)."""
    if mask is None:
        return None
    mask = int(mask)
    if mask <= 0:
        return 'all'
    m = mask & CLASSIC_CLASSES
    if m in (0, CLASSIC_CLASSES):
        return 'all' if m == CLASSIC_CLASSES or mask >= 2 ** 31 - 1 else None
    return m


FDB_SIDE = {'a': 'alliance', 'h': 'horde', 'ah': 'both', 'ha': 'both', 'b': 'both'}
WH_SIDE = {'alliance': 'alliance', 'horde': 'horde', 'both': 'both'}   # 'none' / missing -> None


def norm_text(s):
    return re.sub(r'\s+', ' ', s or '').strip()


def eq_default(a, b):
    if isinstance(a, str) and isinstance(b, str):
        return norm_text(a).casefold() == norm_text(b).casefold()
    if isinstance(a, (list, tuple, set)) and isinstance(b, (list, tuple, set)):
        return sorted(map(str, a)) == sorted(map(str, b))
    if isinstance(a, (int, float)) and isinstance(b, (int, float)) and not isinstance(a, bool):
        return float(a) == float(b)
    return a == b


def eq_compatible(a, b):
    """Lists match when one contains the other: ForeverDB records what players saw (one of several givers, the
    objectives Questie knows), so a partial list is no contradiction."""
    if isinstance(a, (list, tuple, set)) and isinstance(b, (list, tuple, set)):
        a, b = set(map(str, a)), set(map(str, b))
        return a <= b or b <= a
    return eq_default(a, b)


def eq_tolerance(rel, absolute):
    def eq(a, b):
        if isinstance(a, (int, float)) and isinstance(b, (int, float)):
            return abs(a - b) <= max(absolute, rel * max(abs(a), abs(b)))
        return a == b
    return eq


def judge(ours, srcs, eq=eq_default, partial=()):
    """(verdict, evidence, note) for one field. srcs: {label: value or None}; None = the source has no value.
    partial: labels whose lists are partial observations (compared with eq_compatible: a subset is no contradiction)."""
    have = {k: v for k, v in srcs.items() if v is not None}
    ev = sorted(have)
    if not have:
        return ('only_in_ours' if ours is True else 'no_data'), ev, None

    def same(a, la, b, lb=None):
        return (eq_compatible if la in partial or lb in partial else eq)(a, b)
    vals = list(have.items())
    together = all(same(vals[0][1], vals[0][0], v, k) for k, v in vals[1:])
    if not together:
        match = [k for k, v in vals if ours is not None and same(v, k, ours)]
        return 'sources_disagree', ev, ('ours matches ' + ', '.join(match)) if match else 'ours matches no source'
    if ours is None:
        return 'missing_in_ours', ev, None
    if all(same(v, k, ours) for k, v in vals):
        return ('agree' if len(have) >= 2 or 'client' in have else 'single_source'), ev, None
    # only sources whose value differs from ours back a change: a partial list (e.g. ForeverDB's observed quest givers)
    # that equals ours is compatible with both and is no evidence for the change
    back = sorted(k for k, v in vals if not same(v, k, ours))
    keep = sorted(k for k in have if k not in back)
    return 'ours_differs', back, ('ours matches ' + ', '.join(keep) + ' (compatible partial list)') if keep else None


def actionable(verdict, evidence, de_text=False):
    if verdict not in CHANGE_VERDICTS:
        return False
    if de_text:   # AGENTS.md: German texts from de.wowhead.com/forever or the deDE client/DBCache
        return 'wowhead' in evidence or 'client' in evidence
    return len(evidence) >= 2 or 'client' in evidence


def finding(kind, eid, name, field, verdict, ours=None, srcs=None, evidence=(), note=None, de_text=False):
    srcs = srcs or {}
    f = {'kind': kind, 'id': eid, 'name': name, 'field': field, 'verdict': verdict, 'ours': ours,
         'foreverdb': srcs.get('foreverdb'), 'wowhead': srcs.get('wowhead'), 'client': srcs.get('client'),
         'client_db2': srcs.get('client_db2'), 'client_hotfix': srcs.get('client_hotfix'),
         'evidence': list(evidence), 'status_suggestion': STATUS[verdict],
         'actionable': actionable(verdict, evidence, de_text), 'note': note,
         'questiedb': None, 'questiedb_layer': None, 'warcraftdb': None, 'confirmed_by': [], 'confirmed_value': None,
         'lookup_confirmed': 0, 'lookup_differs': [], 'lookup_match_ours': []}   # lookup keys: set by annotate()
    if verdict in CHANGE_VERDICTS and not f['actionable'] and verdict != 'ours_outside_interval':
        f['note'] = '; '.join(x for x in (note, 'one source only: below the AGENTS.md bar') if x)
    return f


def compare(kind, eid, name, field, ours, srcs, eq=eq_default, note=None, partial=()):
    v, ev, n = judge(ours, srcs, eq, partial)
    return finding(kind, eid, name, field, v, ours, srcs, ev, '; '.join(x for x in (note, n) if x) or None)


PTR_MARK = re.compile(r'\s*\(PTR\)\s*$', re.I)


def compare_name(kind, eid, name, field, ours, srcs, note=None):
    """Name/title comparison. AGENTS.md: PTR-only content is marked "(PTR)" in ours on purpose, so a name that
    matches once that marking is removed is compared without it (and the note says so)."""
    if isinstance(ours, str) and PTR_MARK.search(ours) and not any(
            isinstance(v, str) and PTR_MARK.search(v) for v in srcs.values()):
        stripped = PTR_MARK.sub('', ours)
        v, ev, n = judge(stripped, srcs)
        if v in ('agree', 'single_source'):
            return finding(kind, eid, name, field, v, ours, srcs, ev,
                           '; '.join(x for x in (note, n, 'PTR marking in ours (AGENTS.md), compared without it') if x))
    return compare(kind, eid, name, field, ours, srcs, note=note)


def entity(kind, eid, name, findings):
    vs = {f['verdict'] for f in findings}
    v = next((p for p in PRIORITY if p in vs), 'no_data')
    return {'kind': kind, 'id': eid, 'name': name, 'verdict': v, 'status_suggestion': STATUS[v], 'findings': findings}


def summarize(entities):
    s = {}
    for e in entities:
        k = s.setdefault(e['kind'], {'entities': {}, 'findings': {}})
        k['entities'][e['verdict']] = k['entities'].get(e['verdict'], 0) + 1
        for f in e['findings']:
            k['findings'][f['verdict']] = k['findings'].get(f['verdict'], 0) + 1
    return s


def ref(kind, i):
    return {'npc': 'n', 'creature': 'n', 'object': 'o', 'gameobject': 'o', 'item': 'i'}.get(kind, '?') + str(i)


# ------------------------------------------------------------------------------------------------ German placeholders
_DE_TOKENS = [
    (r'\$[nN]', '<N>'), (r'\$[cC]', '<C>'), (r'\$[rR]', '<R>'), (r'\$[bB]', ' '),
    (r'<(?:name|Name|NAME)>', '<N>'), (r'<(?:Klasse|klasse|class|Class)>', '<C>'),
    (r'<(?:Volk|volk|race|Race)>', '<R>'),
]


def norm_de(s):
    """German text for comparison: our $N/$C/$R/$B/$Gm:f; and Wowhead's <Name>/<Klasse>/<Volk>/<m/f> become the same
    tokens; whitespace is collapsed. Case and punctuation are kept (a typo is a real difference)."""
    if s is None:
        return None
    # \x01 / \x02 mark converted gender pairs so the Wowhead <m/f> pass does not convert them a second time
    s = re.sub(r'\$[gG]\s*([^:;]*?)\s*:\s*([^;]*?)\s*;', lambda m: '\x01%s/%s\x02' % (m.group(1), m.group(2)), s)
    s = re.sub(r'<([^<>/]{1,40})/([^<>/]{1,40})>', lambda m: '\x01%s/%s\x02' % (m.group(1).strip(), m.group(2).strip()),
               s)
    s = s.replace('\x01', '<G ').replace('\x02', '>')
    for a, b in _DE_TOKENS:
        s = re.sub(a, b, s)
    s = norm_text(s)
    return s or None


# ------------------------------------------------------------------------------------------------ the core
def _collectors():
    p = os.path.join(REPO, 'tools', 'variant_matrix')
    if p not in sys.path:
        sys.path.insert(0, p)
    import collectors
    return collectors


def default_conf():
    if os.environ.get('WORLDSERVER_CONF'):
        return os.environ['WORLDSERVER_CONF']
    if os.environ.get('INSTALL_DIR'):
        return os.path.join(os.environ['INSTALL_DIR'], 'etc', 'worldserver.conf')
    return os.path.join(common.HOME, 'forever-test', 'etc', 'worldserver.conf')


def _unhex(v):
    if v is None or v == 'NULL':
        return None
    try:
        return bytes.fromhex(v).decode('utf-8', 'replace')
    except ValueError:
        return v


def _int(v):
    if v is None or v == 'NULL' or v == '':
        return None
    try:
        return int(v)
    except ValueError:
        return int(float(v))


def _float(v):
    return None if v in (None, 'NULL', '') else float(v)


class Core:
    """Read-only view of the core: world/hotfixes DB through ReadOnlyMySQL, client DB2 through wdc5."""

    def __init__(self, conf, no_db=False, no_client=False):
        self.conf = conf
        self.warnings = []
        self.db = self.hotfix = None
        self.world_db = self.data_dir = None
        self._db2 = {}
        col = _collectors()
        vals, _ = col.parse_conf(conf)
        if vals is None:
            if not no_db or not no_client:
                raise common.ToolError('no_conf', 'worldserver.conf not found: %s (use --conf, WORLDSERVER_CONF or '
                                                  'INSTALL_DIR; --no-db --no-client to check without the core)' % conf)
            vals = {}
        if not no_db:
            info = col.db_info(vals, 'WorldDatabaseInfo')
            if not info:
                raise common.ToolError('no_db', 'no WorldDatabaseInfo in %s' % conf)
            self.world_db = info['db']
            self.db = col.ReadOnlyMySQL(info)
            hinfo = col.db_info(vals, 'HotfixDatabaseInfo')
            self.hotfix = col.ReadOnlyMySQL(hinfo) if hinfo else None
            self.hotfix_db = hinfo['db'] if hinfo else None
        if not no_client:
            dd = vals.get('DataDir') or ''
            self.data_dir = dd if dd and dd != '.' else None
            if not self.data_dir or not os.path.isdir(os.path.join(self.data_dir, 'dbc')):
                self.warnings.append('no client data (DataDir %r has no dbc folder): client checks skipped' % dd)
                self.data_dir = None

    def close(self):
        for d in (self.db, self.hotfix):
            if d:
                d.close()

    def info(self):
        head = _collectors().git_head(REPO)
        return {'conf': self.conf, 'world_db': self.world_db, 'hotfixes_db': self.hotfix_db, 'data_dir': self.data_dir,
                'commit': head.get('commit'), 'branch': head.get('branch')}

    # -------------------------------------------------- SQL
    def q(self, sql, hotfix=False):
        d = self.hotfix if hotfix else self.db
        if d is None:
            return []
        try:
            return d.query(sql, self.hotfix_db if hotfix else self.world_db)
        except RuntimeError as e:
            raise common.ToolError('db_error', '%s (query: %s)' % (e, sql[:200]))

    def q_in(self, sql, ids, chunk=5000, hotfix=False):
        """sql has one {ids} placeholder; ids are ints; [] -> no query. ids=None -> the whole table ('1=1')."""
        if ids is None:
            return self.q(sql.replace('IN ({ids})', 'IS NOT NULL'), hotfix)
        ids = sorted({int(i) for i in ids})
        out = []
        for i in range(0, len(ids), chunk):
            out += self.q(sql.format(ids=','.join(map(str, ids[i:i + chunk]))), hotfix)
        return out

    # -------------------------------------------------- client DB2
    def db2(self, table, locale='enUS'):
        key = (table, locale)
        if key in self._db2:
            return self._db2[key]
        rows = None
        if self.data_dir:
            path = os.path.join(self.data_dir, 'dbc', locale, table + '.db2')
            if os.path.exists(path):
                p = os.path.join(REPO, 'tools', 'client_diff')
                if p not in sys.path:
                    sys.path.insert(0, p)
                from wdc5 import Schemas, read_db2
                if not hasattr(self, '_schemas'):
                    self._schemas = Schemas(REPO)
                rows, info = read_db2(path, self._schemas)
                enc = (info or {}).get('encrypted_records') if isinstance(info, dict) else None
                if enc:
                    self.warnings.append('%s.db2: %s encrypted records (absence is not proof)' % (table, enc))
            else:
                self.warnings.append('client %s.db2 not found in %s' % (table, os.path.dirname(path)))
        self._db2[key] = rows
        return rows

    # -------------------------------------------------- map positions (DB2Manager::GetUiMapPosition)
    def ui_maps(self):
        if hasattr(self, '_uimap'):
            return self._uimap
        ua, um = self.db2('UiMapAssignment'), self.db2('UiMap')
        self._uimap = None
        if ua and um:
            by_map = {}
            for a in ua.values():
                m = um.get(a.get('UiMapID'))
                if not m or m.get('System') != 0 or m.get('Type') not in (3, 4):
                    continue
                by_map.setdefault(a['MapID'], []).append(a)
            for lst in by_map.values():   # smallest region first: a dungeon level or zone before a bigger one
                lst.sort(key=lambda a: abs((a['Region2X'] - a['Region1X']) * (a['Region2Y'] - a['Region1Y'])))
            self._uimap = (by_map, {i: (m.get('Name') or '') for i, m in um.items()})
        return self._uimap

    def area_at(self, map_id, x, y):
        """AreaTable id of the terrain at a world position from the extracted maps/<map>_<gx>_<gy>.map file (like
        GridMap::getArea; WMO areas from vmaps are not read); None when the grid file is missing."""
        if not self.data_dir:
            return None
        gx, gy = int(32 - x / 533.3333), int(32 - y / 533.3333)
        if not (0 <= gx < 64 and 0 <= gy < 64):
            return None
        key = (map_id, gx, gy)
        cache = self.__dict__.setdefault('_area_grids', {})
        if key not in cache:
            cache[key] = None
            path = os.path.join(self.data_dir, 'maps', '%04d_%02d_%02d.map' % key)
            try:
                with open(path, 'rb') as fh:
                    head = fh.read(44)
                    if len(head) == 44 and head[:4] == b'MAPS':
                        off = struct.unpack_from('<I', head, 12)[0]
                        if off:
                            fh.seek(off)
                            ah = fh.read(8)
                            if len(ah) == 8 and ah[:4] == b'AREA':
                                flags, grid_area = struct.unpack_from('<HH', ah, 4)
                                if flags & 1:     # map_areaHeaderFlags::NoArea
                                    cache[key] = grid_area
                                else:
                                    data = fh.read(512)
                                    if len(data) == 512:
                                        cache[key] = struct.unpack('<256H', data)
            except OSError:
                pass
        g = cache[key]
        if g is None or isinstance(g, int):
            return g
        lx = int(16 * (32 - x / 533.3333)) & 15
        ly = int(16 * (32 - y / 533.3333)) & 15
        return g[lx * 16 + ly]

    def _area_chain(self, area_id):
        at = self.db2('AreaTable') or {}
        chain, seen = [], set()
        while area_id and area_id not in seen:
            seen.add(area_id)
            chain.append(area_id)
            area_id = (at.get(area_id) or {}).get('ParentAreaID')
        return chain

    def ui_pos(self, map_id, x, y):
        """World position -> (uiMapId, x%, y%) of the zone / dungeon UiMap (Type 3/4, System 0) that holds it, like
        DB2Manager::GetUiMapPosition: an assignment of the position's area (or its parent zone, from the .map files)
        comes first (AreaPriority), then the smallest map-wide region that holds it; None when nothing holds it.
        Without the area, overlapping zone rectangles (e.g. Duskwood inside Deadwind Pass's) would pick the wrong
        zone."""
        u = self.ui_maps()
        if not u:
            return None
        lst = u[0].get(map_id, ())
        chain = self._area_chain(self.area_at(map_id, x, y))

        def inside(a):
            return a['Region1X'] <= x <= a['Region2X'] and a['Region1Y'] <= y <= a['Region2Y']

        best = None
        if chain:
            prio = {aid: i for i, aid in enumerate(chain)}
            cand = [a for a in lst if a.get('AreaID') in prio]
            cand.sort(key=lambda a: (not inside(a), prio[a['AreaID']]))   # stable: smallest region first
            best = cand[0] if cand else None
        if best is None:
            best = next((a for a in lst if inside(a)), None)
        if best is None:
            return None
        a = best
        dx, dy = a['Region2X'] - a['Region1X'], a['Region2Y'] - a['Region1Y']
        if not dx or not dy:
            return a['UiMapID'], 50.0, 50.0
        rx, ry = (x - a['Region1X']) / dx, (y - a['Region1Y']) / dy
        ux = (ry * a['UiMinX'] + (1 - ry) * a['UiMaxX']) * 100
        uy = (rx * a['UiMinY'] + (1 - rx) * a['UiMaxY']) * 100
        return a['UiMapID'], round(ux, 1), round(uy, 1)


# ------------------------------------------------------------------------------------------------ sources
def load_sources(args):
    import fdb_source
    import wowhead_source
    warn = []
    try:
        db = fdb_source.load(args.fdb_dir, args.cache)
        db.meta()
    except common.ToolError as e:
        db = None
        warn.append('ForeverDB not available: %s' % e.message)
    wh = wowhead_source.load(args.wh_raw, args.cache)
    if not os.path.isdir(wh.raw):
        warn.append('Wowhead crawl store not found: %s' % wh.raw)
        wh = None
    return db, wh, warn


def source_info(db, wh, core, lk=None):
    s = {}
    if db:
        s.update(db.source_info())
    if wh:
        s.update(wh.sources())
    if lk:
        s.update(lk.sources())
    s['core'] = core.info() if core else None
    return s


def fval(rec, field):
    """ForeverDB value of a field when its best value is Forever evidence (Classic / CMaNGOS values are not)."""
    if not rec:
        return None
    e = (rec.get('fields') or {}).get(field)
    if not e:
        return None
    if e.get('forever_evidence'):
        return e['value']
    for v in e.get('all') or ():
        if v.get('forever_evidence'):
            return v['value']
    return None


# ------------------------------------------------------------------------------------------------ lookup sources
# QuestieDB (qdb) and WarcraftDB Forever (wcdb) are LOOKUP sources ("use": "lookup"): their values are shown next to
# the others and tell which independent sources agree (confirmed_by, lookup_confirmed). They never change a verdict
# or `actionable` (those stay on ForeverDB / Wowhead / client), and nothing from them is copied into SQL.
# Sources that copy each other count as ONE independence group:
#   questie    = ForeverDB values tagged questie / att  +  QuestieDB trace / relation layers (the same Questie data)
#   wowhead    = Wowhead Forever                         +  QuestieDB generated delta-base (made from Wowhead)
#   foreverdb  = ForeverDB's own Forever data (player recordings, client, game cache)
#   warcraftdb, client = one group each
LOOKUP_KEYS = ('questiedb', 'questiedb_layer', 'warcraftdb', 'confirmed_by', 'confirmed_value', 'lookup_confirmed',
               'lookup_differs', 'lookup_match_ours')
FDB_QUESTIE_TAGS = ('questie', 'att')
FDB_QUESTIE_FILES = {'QuestQuestie.lua', 'QuestAtt.lua'}
FDB_NO_EVIDENCE_FILES = {'QuestClassic.lua', 'QuestGuide.lua'}
PARTIAL_FIELDS = {'starts', 'ends', 'objectives', 'starts_quests', 'ends_quests', 'vendor_items', 'zones'}
FIELD_EQ = {'xp': eq_tolerance(0.02, 10), 'money': eq_tolerance(0, 0)}
TARGET_FROM_SOURCES = ('ours_differs', 'missing_in_ours', 'de_missing_in_ours', 'de_differs',
                       'de_objective_missing_in_ours', 'de_objective_differs')
# check field -> ForeverDB field(s) whose provenance tag decides the group of the ForeverDB value
FDB_FIELD = {'quest': {'side': ('side', 'races_mask'), 'classes': ('classes_mask',), 'prev': ('quests_before',),
                       'next': ('quests_after',)},
             'npc': {'subname': ('title',), 'classification': ('rank',), 'zones': ('seen_spots', 'spots')}}


def fsrc(rec, field):
    """Source tag (forever, questie, att, ...) of the value fval() returns."""
    e = ((rec or {}).get('fields') or {}).get(field)
    if not e:
        return None
    if e.get('forever_evidence'):
        return e.get('source')
    for v in e.get('all') or ():
        if v.get('forever_evidence'):
            return v.get('source')
    return None


def fdb_group(rec, kind, field):
    """Independence group of a finding's ForeverDB value: 'questie' when ForeverDB has it from Questie / ATT."""
    if not rec:
        return 'foreverdb'
    if field == 'exists':
        files = set(rec.get('known_in') or ())
        if files - FDB_QUESTIE_FILES - FDB_NO_EVIDENCE_FILES:
            return 'foreverdb'
        return 'questie' if files & FDB_QUESTIE_FILES else 'foreverdb'
    for ff in FDB_FIELD.get(kind, {}).get(field, (field,)):
        t = fsrc(rec, ff)
        if t:
            return 'questie' if t in FDB_QUESTIE_TAGS else 'foreverdb'
    return 'foreverdb'


def _put(vals, label, d):
    for k, v in d.items():
        if v is not None and v != []:
            vals.setdefault(k, {})[label] = v


def _nz(lst):
    return sorted(x for x in lst or () if x) or None


class Lookups:
    """QuestieDB / WarcraftDB values in the shape of check's fields. Either source may be None (not downloaded /
    nothing fetched); its values are then missing."""

    def __init__(self, qdb=None, wcdb=None):
        self.qdb, self.wcdb = qdb, wcdb

    def __bool__(self):
        return bool(self.qdb or self.wcdb)

    def _qlayers(self, kind, i):
        """{'trace': entry, 'generated': entry}; the relation layer is part of the trace group (Questie applies it
        on top of the traces)."""
        if not self.qdb:
            return {}
        out = {}
        tr = dict(self.qdb.layer(kind, i, 'trace'))
        tr.update({k: v for k, v in self.qdb.layer(kind, i, 'relations').items() if not k.startswith('_')})
        if tr:
            out['trace'] = tr
        g = self.qdb.layer(kind, i, 'generated')
        if g:
            out['generated'] = g
        return out

    def _w(self, kind, i):
        return self.wcdb.record(kind, i) if self.wcdb else None

    def quest(self, qid):
        vals = {}
        for lay, e in self._qlayers('quest', qid).items():
            races, classes = e.get('races_mask'), e.get('classes_mask')
            prev = _nz(set(e.get('pre_single') or ()) | set(e.get('pre_group') or ()))
            _put(vals, lay, {
                'exists': True, 'title': e.get('name'), 'level': e.get('level') or None,
                'min_level': e.get('min_level') or None,
                'side': side_of_mask(races) if isinstance(races, int) and races else None,
                'classes': classes_of_mask(classes) if isinstance(classes, int) else None,
                'starts': e.get('starts') or None, 'ends': e.get('ends') or None,
                'objectives': (e.get('objectives') or {}).get('refs') or None,
                'prev': prev, 'next': _nz(e.get('next'))})
        w = self._w('quest', qid)
        if w and w.get('found'):
            _put(vals, 'warcraftdb', {
                'exists': True, 'title': w.get('name'), 'level': w.get('level') or None,
                'min_level': w.get('min_level') or None, 'side': w.get('side'),
                'starts': w.get('starts') or None, 'ends': w.get('ends') or None,
                'objectives': w.get('objectives') or None, 'xp': w.get('xp') or None,
                'money': w.get('money') or None, 'reward_items': _rewards(w.get('reward_items')) or None,
                'reward_choice': _rewards(w.get('reward_choice')) or None})
        return vals

    def npc(self, nid, active=None):
        def act(lst):
            if not lst:
                return None
            return sorted(set(lst) & active) or None if active is not None else sorted(lst)
        vals = {}
        for lay, e in self._qlayers('npc', nid).items():
            lo, hi = e.get('level_min'), e.get('level_max')
            rank = e.get('rank')
            _put(vals, lay, {'exists': True, 'name': e.get('name'), 'subname': e.get('subname'),
                             'level': [lo, hi] if lo and hi else None,
                             'classification': FDB_RANK.get(rank) if isinstance(rank, int) else None,
                             'starts_quests': act(e.get('starts_quests')), 'ends_quests': act(e.get('ends_quests'))})
        w = self._w('npc', nid)
        if w and w.get('found'):
            _put(vals, 'warcraftdb', {'exists': True, 'name': w.get('name'), 'subname': w.get('subname'),
                                      'level': w.get('level'), 'starts_quests': act(w.get('starts_quests')),
                                      'ends_quests': act(w.get('ends_quests'))})
        return vals

    def exists(self, kind, i):
        vals = {}
        for lay in self._qlayers(kind, i):
            _put(vals, lay, {'exists': True})
        w = self._w(kind, i)
        if w and w.get('found'):
            _put(vals, 'warcraftdb', {'exists': True})
        return vals

    def de(self, qid):
        """German quest texts of the QuestieDB trace l10n (title, objective) in the trace group."""
        d = self.qdb.de('quest', qid) if self.qdb else None
        if not d:
            return {}
        vals = {}
        _put(vals, 'trace', {'de:title': d.get('name'), 'de:objective': '\n'.join(d.get('objectives') or ()) or None})
        return vals

    def sources(self):
        s = {}
        if self.qdb:
            s.update(self.qdb.sources())
        if self.wcdb:
            s.update(self.wcdb.sources())
        return s


def _safe_eq(eq, a, b):
    try:
        return bool(eq(a, b))
    except (TypeError, ValueError):
        return False


def annotate(f, lv, fgroup='foreverdb'):
    """Adds the LOOKUP_KEYS to a finding. lv: {'trace'|'generated'|'warcraftdb': value} for its field; fgroup: the
    independence group of its ForeverDB value. Verdict, evidence and `actionable` are not touched."""
    tv, gv, wv = lv.get('trace'), lv.get('generated'), lv.get('warcraftdb')
    f['questiedb'] = tv if tv is not None else gv
    f['questiedb_layer'] = 'trace' if tv is not None else 'generated' if gv is not None else None
    f['warcraftdb'] = wv
    field = f['field']
    if field.startswith('de:'):
        def eq(a, b):
            return norm_de(a) == norm_de(b) if isinstance(a, str) and isinstance(b, str) else a == b
    elif field in PARTIAL_FIELDS:
        eq = eq_compatible
    else:
        eq = FIELD_EQ.get(field, eq_default)
    prim = [(k, f.get(k)) for k in SOURCES if f.get(k) is not None]
    ours = f.get('ours')
    if isinstance(ours, str) and field in ('title', 'name'):
        ours = PTR_MARK.sub('', ours)
    # the value the agreeing groups are counted for: ours where the sources confirm it (ours is the fuller list for
    # partial fields) or where they disagree among themselves, the sources' value where ours lacks or differs from it
    target, basis = None, None
    if f['verdict'] in TARGET_FROM_SOURCES and prim:
        target, basis = prim[0][1], 'sources'
    elif ours is not None and f['verdict'] != 'no_data':
        target, basis = ours, 'ours'
    lookups = [(lab, grp, v) for lab, grp, v in (('questiedb:trace', 'questie', tv),
                                                 ('questiedb:generated', 'wowhead', gv),
                                                 ('warcraftdb', 'warcraftdb', wv)) if v is not None]
    f['lookup_match_ours'] = sorted(lab for lab, _, v in lookups if ours is not None and basis == 'sources'
                                    and _safe_eq(eq, v, ours))
    if basis is None or isinstance(target, dict):   # nothing to agree with / per-key counts: values only
        f['confirmed_by'], f['confirmed_value'], f['lookup_confirmed'], f['lookup_differs'] = [], None, 0, []
        return f
    agree_p = {fgroup if k == 'foreverdb' else k for k, v in prim if _safe_eq(eq, v, target)}
    agree_l = {g for _, g, v in lookups if _safe_eq(eq, v, target)}
    f['confirmed_by'] = sorted(agree_p | agree_l)
    f['confirmed_value'] = basis
    f['lookup_confirmed'] = len(agree_l - agree_p)
    f['lookup_differs'] = sorted(lab for lab, _, v in lookups if not _safe_eq(eq, v, target))
    return f


def annotate_entities(ents, lk, db=None, active=None):
    """Adds the lookup keys to every finding of check's entities (in place). active: {npc id: set of quest ids active
    in ours} for the NPC quest lists (the same filter check npc applies)."""
    lk = lk or Lookups()
    for e in ents:
        if e.get('verdict') == 'info':
            continue
        kind, i = e['kind'], e['id']
        if any(f['field'].startswith('de:') for f in e['findings']):
            vals = lk.de(i)
        elif kind == 'quest' and len(e['findings']) > 1:
            vals = lk.quest(i)
        elif kind == 'npc' and len(e['findings']) > 1:
            vals = lk.npc(i, (active or {}).get(i))
        else:
            vals = lk.exists(kind, i)
        rec = None
        if db and kind in ('quest', 'npc') and not any(f['field'].startswith('de:') for f in e['findings']):
            rec = db.quest(i) if kind == 'quest' else db.npc(i)
        for f in e['findings']:
            annotate(f, vals.get(f['field']) or {}, fdb_group(rec, kind, f['field']))
    return ents


def lookup_summary(entities):
    """Per kind: how many missing entities / findings the lookup sources additionally confirm (an independence group
    that ForeverDB / Wowhead / client do not already provide), and how many findings they contradict."""
    s = {}
    for e in entities:
        if e.get('verdict') == 'info':
            continue
        k = s.setdefault(e['kind'], {'missing_entities': 0, 'missing_lookup_confirmed': 0,
                                     'findings_lookup_confirmed': 0, 'change_findings_lookup_confirmed': 0,
                                     'findings_lookup_differs': 0})
        fs = e.get('findings') or ()
        ex = next((f for f in fs if f['field'] == 'exists'), None)
        if ex and ex['verdict'] == 'missing_in_ours':
            k['missing_entities'] += 1
            if ex.get('lookup_confirmed'):
                k['missing_lookup_confirmed'] += 1
        for f in fs:
            if f.get('lookup_confirmed'):
                k['findings_lookup_confirmed'] += 1
                if f['verdict'] in CHANGE_VERDICTS:
                    k['change_findings_lookup_confirmed'] += 1
            if f.get('lookup_differs'):
                k['findings_lookup_differs'] += 1
    return s


def load_lookups(args, warn):
    """Lookups for check (QuestieDB download + WarcraftDB raw store); missing ones are warnings."""
    if getattr(args, 'no_lookup', False):
        return Lookups()
    import questiedb_source
    import warcraftdb_source
    q, w = questiedb_source.try_load(getattr(args, 'qdb_dir', None), args.cache)
    if w:
        warn.append(w + ' (lookup source; check runs without it)')
    wc = warcraftdb_source.load(getattr(args, 'wcdb_raw', None))
    if not any(wc.ids(k) for k in warcraftdb_source.KINDS):
        wc = None
    return Lookups(q, wc)


def wh_listed(r):
    return bool(r) and r.get('found', True) is not False and bool((r.get('forever') or {}).get('listed'))


def select_ids(args, kind, db, wh):
    if args.all:
        ids = set()
        if db:
            ids |= set(db.ids(kind, forever_only=True))
        if wh:
            ids |= set(wh.ids(kind))
        return sorted(ids)
    vals = list(args.ids or [])
    if args.ids_file:
        vals.append(args.ids_file)
    if not vals:
        raise common.ToolError('no_ids', 'give ids, --ids <file|-> or --all', 2)
    import wowhead_source
    return wowhead_source.parse_ids(vals)


# ------------------------------------------------------------------------------------------------ check quest
def _rewards(items, key_item='item', key_count='count'):
    if items is None:
        return None
    return sorted('%s:%s' % (x.get(key_item, x.get('id')), x.get(key_count) or 1) for x in items)


def _refs_wh(lst):
    if lst is None:
        return None
    return sorted({ref(x.get('kind'), x.get('id')) for x in lst if x.get('id')})


FDB_OBJ = {'c': 'n', 'n': 'n', 'i': 'i', 'o': 'o'}
WH_OBJ = {'npc': 'n', 'item': 'i', 'object': 'o'}
OUR_OBJ = {0: 'n', 1: 'i', 2: 'o', 3: 'n'}   # QUEST_OBJECTIVE_MONSTER, ITEM, GAMEOBJECT, TALKTO (an npc, as Questie)


def our_quests(core, ids):
    """{quest id: dict} with every compared value of ours; batched, one query per table."""
    out = {}
    if core.db is None:
        return out
    cols = ('ID, HEX(LogTitle), AllowableRaces, RewardXPDifficulty, RewardXPMultiplier, ContentTuningID, '
            'RewardNextQuest, StartItem, ' + ', '.join('RewardItem%d, RewardAmount%d' % (i, i) for i in range(1, 5)) +
            ', ' + ', '.join('RewardChoiceItemID%d, RewardChoiceItemQuantity%d' % (i, i) for i in range(1, 7)))
    for r in core.q_in('SELECT %s FROM quest_template WHERE ID IN ({ids})' % cols, ids):
        q = {'id': int(r[0]), 'title': _unhex(r[1]), 'races': _int(r[2]), 'xp_diff': _int(r[3]),
             'xp_mult': _float(r[4]), 'ct': _int(r[5]), 'reward_next': _int(r[6]), 'start_item': _int(r[7])}
        q['reward_items'] = sorted('%d:%d' % (_int(r[8 + 2 * i]), _int(r[9 + 2 * i]) or 1) for i in range(4)
                                   if _int(r[8 + 2 * i]))
        q['reward_choice'] = sorted('%d:%d' % (_int(r[16 + 2 * i]), _int(r[17 + 2 * i]) or 1) for i in range(6)
                                    if _int(r[16 + 2 * i]))
        q.update(level=None, min_level=None, classic=False, money=None, classes=None, prev=set(), next=set(),
                 starts=set(), ends=set(), objectives=set(), counts={})
        out[q['id']] = q
    if not out:
        return out
    ids = sorted(out)
    for r in core.q_in('SELECT ID, QuestLevel FROM quest_template_classic_level WHERE ID IN ({ids})', ids):
        out[int(r[0])].update(classic=True, level=_int(r[1]))
    for r in core.q_in('SELECT ID, MinLevel FROM quest_classic_level WHERE ID IN ({ids})', ids):
        out[int(r[0])]['min_level'] = _int(r[1])
    for r in core.q_in('SELECT ID, RewardMoney, RewardMoneyMaxLevel FROM quest_classic_money WHERE ID IN ({ids})',
                       ids):
        # Quest::MoneyValue: a row gives max(RewardMoney, 0) at every level (a negative value is a cost)
        out[int(r[0])].update(money=max(_int(r[1]) or 0, 0), money_cost=min(_int(r[1]) or 0, 0),
                              money_max_level=_int(r[2]))
    for r in core.q_in('SELECT ID, AllowableClasses, PrevQuestID, NextQuestID FROM quest_template_addon '
                       'WHERE ID IN ({ids})', ids):
        q = out[int(r[0])]
        q['classes'] = _int(r[1])
        if _int(r[2]) and _int(r[2]) > 0:
            q['prev'].add(_int(r[2]))
        if _int(r[3]) and _int(r[3]) > 0:
            q['next'].add(_int(r[3]))
    for q in out.values():
        if q['reward_next']:
            q['next'].add(q['reward_next'])
    # the reverse links: quests that name ours as their prev / next
    for r in core.q_in('SELECT ID, PrevQuestID FROM quest_template_addon WHERE PrevQuestID IN ({ids})', ids):
        out[int(r[1])]['next'].add(int(r[0]))
    for r in core.q_in('SELECT ID, NextQuestID FROM quest_template_addon WHERE NextQuestID IN ({ids})', ids):
        out[int(r[1])]['prev'].add(int(r[0]))
    for r in core.q_in('SELECT ID, RewardNextQuest FROM quest_template WHERE RewardNextQuest IN ({ids})', ids):
        out[int(r[1])]['prev'].add(int(r[0]))
    for table, key, pre in (('creature_queststarter', 'starts', 'n'), ('gameobject_queststarter', 'starts', 'o'),
                            ('creature_questender', 'ends', 'n'), ('gameobject_questender', 'ends', 'o')):
        for r in core.q_in('SELECT id, quest FROM %s WHERE quest IN ({ids})' % table, ids):
            out[int(r[1])][key].add(pre + r[0])
    for qid, item in item_starters(core, ids).items():
        out[qid]['starts'].add('i%d' % item)
    for r in core.q_in('SELECT QuestID, Type, ObjectID, Amount FROM quest_objectives WHERE QuestID IN ({ids})', ids):
        k = OUR_OBJ.get(_int(r[1]))
        if k:
            o = '%s%s' % (k, r[2])
            out[int(r[0])]['objectives'].add(o)
            out[int(r[0])]['counts'][o] = _int(r[3])
    xp = core.db2('QuestXP')
    for q in out.values():
        q['xp'] = None
        if xp and q['level'] and q['level'] > 0 and q['xp_diff'] is not None and q['xp_diff'] < 10:
            row = xp.get(q['level'])
            if row:
                q['xp'] = int(math.ceil(row.get('Difficulty%d' % (q['xp_diff'] + 1), 0) * (q['xp_mult'] or 0)
                                        - 1e-6))
    return out


def item_starters(core, quest_ids):
    """{quest: item} for items whose StartQuestID names the quest: client ItemSparse, overridden by hotfixes."""
    wanted = set(quest_ids)
    out = {}
    rows = core.db2('ItemSparse')
    for i, r in (rows or {}).items():
        sq = r.get('StartQuestID')
        if sq and sq in wanted:
            out[sq] = i
    if core.hotfix:
        try:
            for r in core.q('SELECT ID, StartQuestID FROM item_sparse WHERE StartQuestID > 0', hotfix=True):
                if int(r[1]) in wanted:
                    out[int(r[1])] = int(r[0])
        except common.ToolError as e:
            core.warnings.append('hotfixes item_sparse not read: %s' % e.message)
    return out


def quest_client_ids(core):
    """(ids in the client QuestV2.db2, ids in hotfixes.quest_v2), each None when that layer was not read."""
    db2 = hotfix = None
    if core and core.data_dir:
        qv = core.db2('QuestV2')
        db2 = set(qv) if qv else None
    if core and core.hotfix:
        try:
            hotfix = {int(r[0]) for r in core.q('SELECT ID FROM quest_v2 WHERE VerifiedBuild > 0', hotfix=True)}
        except common.ToolError as e:
            core.warnings.append('hotfixes quest_v2 not read: %s' % e.message)
    return db2, hotfix


def check_quests(ids, db, wh, core, client_ids=(None, None)):
    ours = our_quests(core, ids) if core and core.db else {}
    no_db = not (core and core.db)
    ents = []
    for qid in ids:
        f = db.quest(qid) if db else None
        w = wh.quest(qid, de=False) if wh else None
        wl = w if wh_listed(w) else None
        o = ours.get(qid)
        name = (o or {}).get('title') or fval(f, 'title') or (w or {}).get('name') or (db.name('quest', qid) if db
                                                                                         else None)
        k = 'quest'
        out = []
        # ---- existence
        f_ex = None
        if f and f.get('forever_evidence'):
            f_ex = not (fval(f, 'likely_not_in_forever') or fval(f, 'unavailable'))
        w_ex = True if wl else None
        c_db2 = True if client_ids[0] is not None and qid in client_ids[0] else None
        c_hotfix = True if client_ids[1] is not None and qid in client_ids[1] else None
        c_ex = True if c_db2 or c_hotfix else None
        notes = []
        if w and not wl and w.get('found', True) is not False:
            notes.append('Wowhead page exists but is not listed for Forever')
        if f and not f.get('forever_evidence'):
            notes.append('ForeverDB knows it only from non-Forever sources (%s)' % ', '.join(f['known_in']))
        if f_ex is False:
            notes.append('ForeverDB: likely not in Forever / unavailable')
        if c_db2:
            notes.append('client QuestV2 has the record')
        if c_hotfix:
            notes.append('hotfixes quest_v2 has the record')
        # the client's QuestV2 row is only noted: the client also ships quests that are not in the game
        srcs = {'foreverdb': f_ex, 'wowhead': w_ex}
        if no_db:
            out.append(finding(k, qid, name, 'exists', 'no_data', None,
                               dict(srcs, client=c_ex, client_db2=c_db2, client_hotfix=c_hotfix),
                               sorted(x for x in srcs if srcs[x] is not None), 'no database (--no-db)'))
            ents.append(entity(k, qid, name, out))
            continue
        our_ex = bool(o and o['classic'])
        if o and not o['classic']:
            notes.append('ours: quest_template row without quest_template_classic_level (not active in Forever)')
        have = {x: v for x, v in srcs.items() if v is not None}
        ev = sorted(have)
        if not have:
            v = 'only_in_ours' if our_ex else 'no_data'
        elif len(set(have.values())) > 1:
            v = 'sources_disagree'
        elif list(have.values())[0]:
            v = ('agree' if len(have) >= 2 else 'single_source') if our_ex else 'missing_in_ours'
        else:
            v = 'ours_differs' if our_ex else 'agree'
        out.append(finding(k, qid, name, 'exists', v, our_ex,
                           dict(srcs, client=c_ex, client_db2=c_db2, client_hotfix=c_hotfix), ev, '; '.join(notes) or None))
        if not our_ex:
            ents.append(entity(k, qid, name, out))
            continue
        # ---- fields
        w_en = wl if wl and wl.get('lang', 'en') == 'en' else None   # a quest_de fallback page has German names
        out.append(compare_name(k, qid, name, 'title', o['title'], {'foreverdb': fval(f, 'title'),
                                                                     'wowhead': (w_en or {}).get('name')},
                                note='Wowhead page is German only' if wl and not w_en else None))
        wlev = (wl or {}).get('level')
        lnote = 'Wowhead level %s = scaling, not compared' % wlev if wl and wlev is not None and wlev <= 0 else None
        out.append(compare(k, qid, name, 'level', o['level'] if (o['level'] or 0) > 0 else None,
                           {'foreverdb': fval(f, 'level') or None, 'wowhead': wlev if wlev and wlev > 0 else None},
                           note=lnote))
        out.append(compare(k, qid, name, 'min_level', o['min_level'] or None,
                           {'foreverdb': fval(f, 'min_level'), 'wowhead': (wl or {}).get('req_level') or None},
                           note=None if o['min_level'] else 'ours: no quest_classic_level.MinLevel'))
        fs = FDB_SIDE.get(str(fval(f, 'side') or '').lower())
        if fs is None and fval(f, 'races_mask') is not None:
            fs = side_of_mask(fval(f, 'races_mask'))
        snote = 'AllowableRaces %s; Classic race bits + side bits 32/33 only' % o['races']
        if side_of_mask(o['races']) == 'both' and (o['races'] or 0) & 255 in (0, 255):
            snote += '; ours has no race restriction (the giver\'s faction limits it in game)'
        out.append(compare(k, qid, name, 'side', side_of_mask(o['races']),
                           {'foreverdb': fs, 'wowhead': WH_SIDE.get((wl or {}).get('side'))}, note=snote))
        fc, wc = fval(f, 'classes_mask'), (wl or {}).get('class_mask')
        oc = classes_of_mask(o['classes'] or 0)
        if fc is not None or wc is not None or oc != 'all':
            out.append(compare(k, qid, name, 'classes', oc, {'foreverdb': classes_of_mask(fc),
                                                             'wowhead': classes_of_mask(wc)},
                               note='Classic class bits (all = no restriction)'))
        for field, of, ff, wf in (('starts', 'starts', 'starts', 'start'), ('ends', 'ends', 'ends', 'end')):
            fvv = fval(f, ff)
            out.append(compare(k, qid, name, field, sorted(o[of]) or None,
                               {'foreverdb': sorted(fvv) if fvv else None,
                                'wowhead': _refs_wh((wl or {}).get(wf)) or None},
                               note='n<npc> o<object> i<item>; ForeverDB lists what players saw (a subset matches)',
                               partial=('foreverdb',)))
        fo = fval(f, 'objectives')
        f_obj = sorted({'%s%s' % (FDB_OBJ[x['type']], x['id']) for x in fo or () if x.get('type') in FDB_OBJ}) or None
        w_obj, w_cnt, skipped = None, {}, []
        if wl is not None:
            w_obj = set()
            for x in wl.get('objectives') or ():
                if x.get('provided'):
                    continue
                kk = WH_OBJ.get(x.get('kind'))
                if x.get('type') in ('kill', 'collect', 'object') and kk and x.get('id'):
                    w_obj.add(kk + str(x['id']))
                    w_cnt[kk + str(x['id'])] = x.get('count')
                else:
                    skipped.append(x.get('type'))
            w_obj = sorted(w_obj) or None
        onote = 'Wowhead %s objectives not mapped' % ','.join(sorted(set(map(str, skipped)))) if skipped else None
        if f_obj or w_obj or o['objectives']:
            out.append(compare(k, qid, name, 'objectives', sorted(o['objectives']) or None,
                               {'foreverdb': f_obj, 'wowhead': w_obj},
                               note='; '.join(x for x in (onote, 'ForeverDB (Questie) objectives may be partial (a '
                                                                 'subset matches)') if x), partial=('foreverdb',)))
        if w_cnt and o['counts']:
            common_keys = sorted(set(w_cnt) & set(o['counts']))
            if common_keys:
                out.append(compare(k, qid, name, 'objective_counts', {x: o['counts'][x] for x in common_keys},
                                   {'wowhead': {x: w_cnt[x] for x in common_keys}},
                                   note='objectives both have; ForeverDB counts are not per objective'))
        wr = (wl or {}).get('rewards') or {} if wl else None
        out.append(compare(k, qid, name, 'reward_items', o['reward_items'] or None,
                           {'foreverdb': _rewards(fval(f, 'reward_items')),
                            'wowhead': (_rewards(wr.get('items'), 'id') or None) if wr is not None else None}))
        out.append(compare(k, qid, name, 'reward_choice', o['reward_choice'] or None,
                           {'foreverdb': _rewards(fval(f, 'reward_choice')),
                            'wowhead': (_rewards(wr.get('choice_items'), 'id') or None) if wr is not None else None}))
        xnote = 'ours = ceil(QuestXP[level].Difficulty[RewardXPDifficulty] * RewardXPMultiplier); tolerance 2% or 10'
        if o['ct']:
            xnote += '; ours has ContentTuningID %s (its QuestXpMultiplier is not applied here)' % o['ct']
        fx = fval(f, 'xp') or None
        if fx and o['xp'] and abs(fx - math.floor(o['xp'] * 1.03)) <= 1:
            # ForeverDB's xp is what players saw; on ~450 quests it is floor(base * 1.03) while Wowhead shows the base
            # (148 quests where Wowhead = ours): the observers had a 3% XP bonus. Counted as the base value.
            xnote += '; ForeverDB %s = ours + 3%% (player-observed XP with a 3%% bonus), counted as %s' % (fx, o['xp'])
            fx = o['xp']
        out.append(compare(k, qid, name, 'xp', o['xp'] or None,
                           {'foreverdb': fx, 'wowhead': (wr or {}).get('xp') or None},
                           eq_tolerance(0.02, 10), xnote))
        msrcs = {'foreverdb': fval(f, 'money') or None, 'wowhead': (wr or {}).get('money') or None}
        if o['money'] is None:
            # no row: ours pays QuestMoneyReward[level].Difficulty[RewardMoneyDifficulty] (not computed here)
            out.append(finding(k, qid, name, 'money', 'no_data', None, msrcs, sorted(x for x in msrcs if msrcs[x]),
                               'ours: no quest_classic_money row, the QuestMoneyReward value is not computed here'))
        else:
            mnote = 'ours = max(quest_classic_money.RewardMoney, 0)'
            if o.get('money_cost'):
                mnote += '; RewardMoney %d is a cost' % o['money_cost']
            if o.get('money_max_level'):
                mnote += '; RewardMoneyMaxLevel %d (instead of XP at max level) not compared' % o['money_max_level']
            out.append(compare(k, qid, name, 'money', o['money'], msrcs, eq_tolerance(0, 0), mnote))
        fb, fa = fval(f, 'quests_before'), fval(f, 'quests_after')
        for field, ours_v, fv_, wv in (('prev', o['prev'], fb, (wl or {}).get('prev')),
                                       ('next', o['next'], fa, (wl or {}).get('next'))):
            fset = sorted({x['id'] if isinstance(x, dict) else int(x) for x in fv_}) if fv_ else None
            if ours_v or fset or wv:
                out.append(compare(k, qid, name, field, sorted(ours_v) or None,
                                   {'foreverdb': fset, 'wowhead': sorted(wv) if wv else None},
                                   note='ours: PrevQuestID / NextQuestID / RewardNextQuest and their reverse links; '
                                        'Wowhead: series neighbours'))
        ents.append(entity(k, qid, name, out))
    return ents


# ------------------------------------------------------------------------------------------------ check npc
WH_CLASS = {0: 'normal', 1: 'elite', 2: 'rare elite', 3: 'boss', 4: 'rare'}
OUR_CLASS = {0: 'normal', 1: 'elite', 2: 'rare elite', 3: 'boss', 4: 'rare', 5: 'trivial', 6: 'minus'}
FDB_RANK = {0: 'normal', 1: 'elite', 2: 'rare elite', 3: 'boss', 4: 'rare'}


def our_npcs(core, ids):
    out = {}
    if core.db is None:
        return out
    for r in core.q_in('SELECT entry, HEX(name), HEX(subname), faction, Classification FROM creature_template '
                       'WHERE entry IN ({ids})', ids):
        out[int(r[0])] = {'name': _unhex(r[1]), 'subname': _unhex(r[2]) or None, 'faction_template': _int(r[3]),
                          'classification': _int(r[4]), 'level': None, 'spawns': [], 'vendor': set(),
                          'starts': set(), 'ends': set(), 'loot_id': None}
    if not out:
        return out
    ids = sorted(out)
    for r in core.q_in('SELECT entry, level_min, level_max FROM creature_classic_level WHERE entry IN ({ids})', ids):
        out[int(r[0])]['level'] = [_int(r[1]), _int(r[2])]
    for r in core.q_in('SELECT id, map, position_x, position_y FROM creature WHERE id IN ({ids})', ids):
        out[int(r[0])]['spawns'].append((int(r[1]), float(r[2]), float(r[3])))
    for r in core.q_in('SELECT entry, item FROM npc_vendor WHERE type = 1 AND entry IN ({ids})', ids):
        out[int(r[0])]['vendor'].add(int(r[1]))
    active = {int(r[0]) for r in core.q('SELECT ID FROM quest_template_classic_level')}
    for table, key in (('creature_queststarter', 'starts'), ('creature_questender', 'ends')):
        for r in core.q_in('SELECT id, quest FROM %s WHERE id IN ({ids})' % table, ids):
            if int(r[1]) in active:
                out[int(r[0])][key].add(int(r[1]))
    for o in out.values():
        o['active_quests'] = active
    return out


def check_npcs(ids, db, wh, core, active_out=None):
    """active_out: dict that gets {npc id: quest ids active in ours} (for the lookup annotation)."""
    ours = our_npcs(core, ids) if core and core.db else {}
    ft = core.db2('FactionTemplate') if core else None
    ents = []
    k = 'npc'
    for nid in ids:
        f = db.npc(nid) if db else None
        w = wh.npc(nid) if wh else None
        wl = w if wh_listed(w) else None
        o = ours.get(nid)
        name = (o or {}).get('name') or fval(f, 'name') or (w or {}).get('name')
        out = []
        f_ex = True if f and f.get('forever_evidence') else None
        srcs = {'foreverdb': f_ex, 'wowhead': True if wl else None}
        if not (core and core.db):
            out.append(finding(k, nid, name, 'exists', 'no_data', None, srcs,
                               sorted(x for x in srcs if srcs[x]), 'no database (--no-db)'))
            ents.append(entity(k, nid, name, out))
            continue
        v, ev, _ = judge(True if o else None, srcs)
        if not o and v in ('agree', 'single_source'):
            v = 'missing_in_ours'
        notes = []
        if w and not wl and w.get('found', True) is not False:
            notes.append('Wowhead page exists but is not listed for Forever')
        if o and not o['level']:
            notes.append('ours: no creature_classic_level row')
        out.append(finding(k, nid, name, 'exists', v if o or ev else 'no_data', bool(o), srcs, ev,
                           '; '.join(notes) or None))
        if not o:
            ents.append(entity(k, nid, name, out))
            continue
        out.append(compare_name(k, nid, name, 'name', o['name'], {'foreverdb': fval(f, 'name'),
                                                                  'wowhead': (wl or {}).get('name')}))
        if o['subname'] or fval(f, 'title') or (wl or {}).get('subname'):
            out.append(compare(k, nid, name, 'subname', o['subname'],
                               {'foreverdb': fval(f, 'title'), 'wowhead': (wl or {}).get('subname')}))
        fl = fval(f, 'level')
        if isinstance(fl, (int, float)):
            fl = [fl, fl]
        wlv = [wl['level_min'], wl['level_max']] if wl and wl.get('level_min') else None
        out.append(compare(k, nid, name, 'level', o['level'], {'foreverdb': list(fl) if fl else None,
                                                               'wowhead': wlv},
                           note='ours: creature_classic_level' if o['level'] else
                           'ours: no creature_classic_level row (retail scaling)'))
        fr = fval(f, 'rank')
        wcl = (wl or {}).get('classification_id')
        out.append(compare(k, nid, name, 'classification', OUR_CLASS.get(o['classification']),
                           {'foreverdb': FDB_RANK.get(_int(fr)) if fr is not None else None,
                            'wowhead': WH_CLASS.get(wcl) if wcl is not None else None},
                           note='ForeverDB has a rank only for rares / elites'))
        wf = ((wl or {}).get('faction') or {}).get('id') if isinstance((wl or {}).get('faction'), dict) else None
        if wf is not None:
            of = (ft or {}).get(o['faction_template'], {}).get('Faction') if ft else None
            out.append(compare(k, nid, name, 'faction', of, {'wowhead': wf},
                               note='ours: FactionTemplate %s -> Faction (client DB2)' % o['faction_template']
                               if ft else 'no client FactionTemplate.db2: not mappable'))
        # ---- spawns
        pts = [core.ui_pos(*s) for s in o['spawns']]
        unm = sum(1 for p in pts if p is None)
        pts = [p for p in pts if p]
        oz = sorted({p[0] for p in pts}) or None
        wlocs = (wl or {}).get('locations') or []
        wz = sorted({x['ui_map_id'] for x in wlocs if x.get('ui_map_id')}) or None
        fsp = fval(f, 'seen_spots') or fval(f, 'spots')
        fz = sorted({s['map'] for s in fsp if isinstance(s, dict) and s.get('map')}) if isinstance(fsp, list) else None
        snote = 'uiMap of each spawn (UiMapAssignment, zone/dungeon maps)'
        if unm:
            snote += '; %d of our spawns have no uiMap' % unm
        if core.ui_maps() is None:
            snote = 'no client UiMap data: not mappable'
            oz = None
        if o['spawns'] or wz or fz:
            out.append(compare(k, nid, name, 'zones', oz, {'foreverdb': fz or None, 'wowhead': wz}, eq_compatible,
                               snote + '; zone lists match when one contains the other (UiMapAssignment regions are '
                                       'rectangles that overlap at zone borders)'))
        wpts = [(x['ui_map_id'], c[0], c[1]) for x in wlocs for c in x.get('coords') or () if x.get('ui_map_id')]
        if wpts and pts:
            def near(a, b):
                return a[0] == b[0] and abs(a[1] - b[1]) <= 3 and abs(a[2] - b[2]) <= 3
            cov = round(sum(1 for w_ in wpts if any(near(w_, p) for p in pts)) / len(wpts), 2)
            back = round(sum(1 for p in pts if any(near(p, w_) for w_ in wpts)) / len(pts), 2)
            v = 'single_source' if cov >= 0.6 else 'ours_differs'
            out.append(finding(k, nid, name, 'spawn_coords', v, {'spawns': len(pts), 'near_wowhead': back},
                               {'wowhead': {'points': len(wpts), 'covered': cov}}, ['wowhead'],
                               'covered = share of Wowhead points with one of our spawns within 3 map-%% (same uiMap), '
                               '>= 0.6 counts as matching; near_wowhead = the same the other way round (Wowhead '
                               'points are sightings, their count is not a spawn count)%s'
                               % ('' if v == 'single_source' else '; one source only: below the AGENTS.md bar')))
        elif wpts and o['spawns'] == []:
            out.append(finding(k, nid, name, 'spawn_coords', 'missing_in_ours', {'spawns': 0},
                               {'wowhead': {'points': len(wpts)}}, ['wowhead'],
                               'no creature rows; one source only: below the AGENTS.md bar'))
        # ---- vendor
        fv_ = None
        if db:
            vr = db.vendor(nid)
            items = {x['item'] for x in (vr or {}).get('items') or () if x.get('forever_evidence')}
            fv_ = sorted(items) or None
        wv = sorted({x['item_id'] for x in (wl or {}).get('sells') or () if x.get('item_id')}) or None
        if o['vendor'] or fv_ or wv:
            out.append(compare(k, nid, name, 'vendor_items', sorted(o['vendor']) or None,
                               {'foreverdb': fv_, 'wowhead': wv}, note='npc_vendor type 1 items; ForeverDB lists '
                                                                       'what players saw (a subset matches)',
                               partial=('foreverdb',)))
        # ---- quests
        wq = (wl or {}).get('quests') or {}
        act = o['active_quests']
        if active_out is not None:
            active_out[nid] = act
        for field, ok, ff, wf_ in (('starts_quests', 'starts', 'starts_quests', 'starts'),
                                   ('ends_quests', 'ends', 'ends_quests', 'ends')):
            fq = sorted(set(fval(f, ff) or ()) & act) or None
            wqq = sorted({x if isinstance(x, int) else x.get('id') for x in wq.get(wf_) or ()} & act) or None
            if o[ok] or fq or wqq:
                out.append(compare(k, nid, name, field, sorted(o[ok]) or None, {'foreverdb': fq, 'wowhead': wqq},
                                   note='only quests active in ours (quest_template_classic_level); quests ours '
                                        'lacks: check quest; ForeverDB lists what players saw (a subset matches)',
                                   partial=('foreverdb',)))
        ents.append(entity(k, nid, name, out))
    return ents


# ------------------------------------------------------------------------------------------------ check loot
VIA_REF = set()   # (npc, item) pairs our_loot reached through reference_loot_template (world drops etc.)


def our_loot(core, npcs=None, items=None):
    """{(npc, item): chance %} of creature_loot_template (DifficultyID 0 LootID), references resolved.
    Chance model (documented in README): a plain row = Chance; GroupId > 0 rows with Chance 0 share the rest of their
    group equally; a reference row multiplies the chances inside the reference by its Chance, MaxCount rolls give
    1-(1-p)^MaxCount; several rows of the same item add up as independent rolls."""
    if core.db is None:
        return {}, {}
    loot_of = {}
    if npcs is not None:
        rows = core.q_in('SELECT Entry, LootID FROM creature_template_difficulty WHERE DifficultyID = 0 AND '
                         'LootID > 0 AND Entry IN ({ids})', npcs)
    else:
        rows = core.q('SELECT Entry, LootID FROM creature_template_difficulty WHERE DifficultyID = 0 AND LootID > 0')
    for r in rows:
        loot_of[int(r[0])] = int(r[1])
    sel = 'SELECT Entry, ItemType, Item, Chance, GroupId, MaxCount, QuestRequired FROM %s WHERE Entry IN ({ids})'
    tables = {}
    if items is not None and npcs is None:
        # every loot table that holds the item, directly or through references (two levels)
        direct = core.q_in(sel.replace('Entry IN', 'ItemType = 0 AND Item IN') % 'creature_loot_template', items)
        refs = core.q_in(sel.replace('Entry IN', 'ItemType = 0 AND Item IN') % 'reference_loot_template', items)
        ref_ids = {int(r[0]) for r in refs}
        for _ in range(2):
            if not ref_ids:
                break
            up = core.q_in(sel.replace('Entry IN', 'ItemType = 1 AND Item IN') % 'reference_loot_template', ref_ids)
            ref_ids |= {int(r[0]) for r in up}
        holders = {int(r[0]) for r in direct}
        if ref_ids:
            holders |= {int(r[0]) for r in core.q_in(sel.replace('Entry IN', 'ItemType = 1 AND Item IN')
                                                       % 'creature_loot_template', ref_ids)}
        loot_of = {n: l for n, l in loot_of.items() if l in holders}
    for r in core.q_in(sel % 'creature_loot_template', set(loot_of.values())):
        tables.setdefault(('c', int(r[0])), []).append(r)
    pending = {int(r[2]) for rows_ in tables.values() for r in rows_ if r[1] == '1'}
    seen = set()
    while pending - seen:
        new = pending - seen
        seen |= new
        for r in core.q_in(sel % 'reference_loot_template', new):
            tables.setdefault(('r', int(r[0])), []).append(r)
            if r[1] == '1':
                pending.add(int(r[2]))

    memo = {}

    def resolve(key, depth=0):
        if key in memo:
            return memo[key]
        res, quest, via = {}, set(), set()
        memo[key] = (res, quest, via)
        if depth > 6:
            return memo[key]
        groups = {}
        for r in tables.get(key, ()):
            g = _int(r[4]) or 0
            groups.setdefault(g, []).append(r)
        for g, rows_ in groups.items():
            explicit = sum(_float(r[3]) or 0 for r in rows_)
            zero = [r for r in rows_ if not _float(r[3])]
            share = max(0.0, 100.0 - explicit) / len(zero) if g and zero else 0.0
            for r in rows_:
                ch = _float(r[3]) or (share if g else 0.0)
                if r[1] == '1':
                    sub, subq, _ = resolve(('r', int(r[2])), depth + 1)
                    via |= set(sub)
                    rolls = max(1, _int(r[5]) or 1)
                    for it, p in sub.items():
                        pp = 1 - (1 - (ch / 100.0) * (p / 100.0)) ** rolls
                        res[it] = 100 * (1 - (1 - res.get(it, 0) / 100.0) * (1 - pp))
                    quest |= subq
                else:
                    it = int(r[2])
                    res[it] = 100 * (1 - (1 - res.get(it, 0) / 100.0) * (1 - ch / 100.0))
                    if r[6] == '1':
                        quest.add(it)
        return memo[key]

    out, questreq = {}, {}
    for n, l in loot_of.items():
        res, quest, via = resolve(('c', l))
        for it, p in res.items():
            if items is None or it in items:
                out[(n, it)] = round(p, 3)
                if it in quest:
                    questreq[(n, it)] = True
                if it in via:
                    questreq.setdefault((n, it), False)
                    VIA_REF.add((n, it))
    return out, questreq


def loot_judge(ours, meas):
    """meas: [{source, k, n, rate}] -> (verdict, evidence, note, suggestion). Rates and intervals in percent."""
    best = {}   # largest measurement per source (the same pair can come from two ForeverDB files)
    for m in meas:
        if m['n'] >= MIN_SAMPLES and (m['source'] not in best or m['n'] > best[m['source']]['n']):
            best[m['source']] = m
    big = [best[s] for s in sorted(best)]
    ev = sorted(best)
    if not big:
        if meas:
            return 'low_samples', [], 'largest sample %d < %d' % (max(m['n'] for m in meas), MIN_SAMPLES), None
        return ('only_in_ours' if ours else 'no_data'), [], None, None
    for m in big:
        m['interval'] = [round(x, 3) for x in wilson(m['k'], m['n'])]
    # do the measurements agree with each other (overlapping intervals)?
    lo = max(m['interval'][0] for m in big)
    hi = min(m['interval'][1] for m in big)
    if len(big) >= 2 and lo > hi:
        return 'sources_disagree', ev, 'the 99% intervals of the measurements do not overlap', None
    k, n = sum(m['k'] for m in big), sum(m['n'] for m in big)
    pooled = round(100.0 * k / n, 2)
    o = ours or 0.0
    outside = [m for m in big if not (m['interval'][0] <= o <= m['interval'][1])]
    if not outside:
        return ('agree' if len(big) >= 2 else 'single_source'), ev, None, None
    if ours is None and pooled > 0:
        return 'missing_in_ours', ev, 'not in our loot tables', pooled
    if ours is None:
        return 'no_data', ev, 'measured 0 drops and not in our loot', None
    inside = [m['source'] for m in big if m not in outside]
    return 'ours_outside_interval', ev, ('outside the 99%% interval of %s' % ', '.join(m['source'] for m in outside)
                                         + ('; inside that of %s' % ', '.join(inside) if inside else '')), pooled


def check_loot(ids, by, db, wh, core):
    """Per (npc, item): our chance vs ForeverDB's Forever-measured rates (QuestRates / Loot.lua with samples) and
    Wowhead's drop counts (count of outof)."""
    pairs = {}   # (npc, item) -> [meas]
    uncounted = {}   # item -> npcs Wowhead lists for it without counts (count -1, e.g. transformed/zapped NPCs)

    def add(npc, item, m):
        pairs.setdefault((npc, item), []).append(m)
    for i in ids:
        if db:
            for r in db.loot(i, by='item' if by == 'item' else 'npc'):
                if r.get('source') != 'forever' or not r.get('samples') or r.get('chance_pct') is None:
                    continue
                npc = r.get('npc')
                if not npc:
                    continue
                n = int(r['samples'])
                add(npc, r['item'], {'source': 'foreverdb', 'n': n, 'k': int(round(r['chance_pct'] * n / 100.0)),
                                     'rate': r['chance_pct'], 'file': r['file'], 'samples_of': r.get('samples_of')})
        if wh:
            if by == 'item':
                w = wh.item(i)
                for d in (w or {}).get('dropped_by') or () if wh_listed(w) else ():
                    if d.get('npc_id') and not d.get('outof'):
                        uncounted.setdefault(i, set()).add(int(d['npc_id']))
                    if d.get('outof') and d.get('npc_id'):
                        add(d['npc_id'], i, {'source': 'wowhead', 'n': int(d['outof']), 'k': int(d.get('count') or 0),
                                         'rate': round(100.0 * (d.get('count') or 0) / d['outof'], 3)})
            else:
                w = wh.npc(i)
                if wh_listed(w):
                    for d in ((w.get('loot') or {}).get('drops') or ()):
                        if d.get('outof') and d.get('item_id'):
                            add(i, d['item_id'], {'source': 'wowhead', 'n': int(d['outof']),
                                                  'k': int(d.get('count') or 0),
                                                  'rate': round(100.0 * (d.get('count') or 0) / d['outof'], 3)})
    if core and core.db:
        if by == 'item':
            ours, qr = our_loot(core, items=set(ids))
        else:
            ours, qr = our_loot(core, npcs=set(ids))
    else:
        ours, qr = {}, {}
    keys = set(pairs) | set(ours)
    if by != 'item' and wh:
        # per-NPC mode: the item page tells which NPCs Wowhead lists without counts (only needed for missing pairs)
        for it in sorted({it for (n_, it) in pairs if (n_, it) not in ours}):
            wi = wh.item(it)
            for d in (wi or {}).get('dropped_by') or () if wh_listed(wi) else ():
                if d.get('npc_id') and not d.get('outof'):
                    uncounted.setdefault(it, set()).add(int(d['npc_id']))
    holders = {}   # item -> npcs that have it in ours
    if uncounted and core and core.db and by != 'item':
        for (n_, it) in our_loot(core, items=set(uncounted))[0]:
            holders.setdefault(it, set()).add(n_)   # item -> npcs that have it in ours
    for (n_, it) in ours:
        holders.setdefault(it, set()).add(n_)
    # items missing in our creature loot that ours has as pickpocketing / skinning loot: Wowhead's drop counts can
    # include those (e.g. Small Red Pouch 805 on 61, Thick Leather 4304 on 731)
    other_loot = {}
    missing_items = {it for (n_, it) in pairs if (n_, it) not in ours}
    if missing_items and core and core.db:
        for table, label in (('pickpocketing_loot_template', 'pickpocketing'), ('skinning_loot_template', 'skinning')):
            for r in core.q_in('SELECT DISTINCT Item FROM %s WHERE ItemType = 0 AND Item IN ({ids})' % table,
                               missing_items):
                other_loot.setdefault(int(r[0]), []).append(label)
    ents = {}
    for (npc, item) in sorted(keys):
        meas = pairs.get((npc, item), [])
        o = ours.get((npc, item))
        if not meas and not (core and core.db):
            continue
        if o is not None and not meas:
            continue   # only listed when a source measured it (a missing Wowhead row is not a 0-drop measurement)
        v, ev, note, sugg = loot_judge(o, [dict(m) for m in meas])
        big = {m['source']: m for m in meas if m['n'] >= MIN_SAMPLES}
        srcs = {}
        for s in ('foreverdb', 'wowhead'):
            ms = [m for m in meas if m['source'] == s]
            if ms:
                m = max(ms, key=lambda x: x['n'])
                d = {'rate': m['rate'], 'k': m['k'], 'n': m['n']}
                if m['n'] >= MIN_SAMPLES:
                    d['interval'] = [round(x, 3) for x in wilson(m['k'], m['n'])]
                srcs[s] = d
        if not (core and core.db):
            v, note = 'no_data', 'no database (--no-db)'
        if qr.get((npc, item)):
            note = '; '.join(x for x in (note, 'quest item (QuestRequired): rates count only looters on the quest')
                             if x)
        if (npc, item) in VIA_REF and v == 'ours_outside_interval':
            note = '; '.join(x for x in (note, 'ours through reference_loot_template (shared world-drop table: a '
                                         'change there moves every NPC using it)') if x)
        other = sorted(holders.get(item, set()) & uncounted.get(item, set()))
        if o is None and other:
            # Wowhead counts kills of a transformed NPC on the original id and lists the transformed one without
            # counts; ours has the item on that transformed NPC (e.g. 18956 on the Zapped giants 14603-14640)
            note = '; '.join(x for x in (note, 'ours has it on %s, which Wowhead lists without counts (transformed '
                                         'NPC?): check by hand' % ', '.join(map(str, other))) if x)
        iname = (db.name('item', item) if db else None)
        f = finding('loot', npc, iname, 'item:%d' % item, v, o, srcs, ev, note)
        f['item'] = item
        f['suggested_chance'] = sugg
        if o is None and other_loot.get(item):
            f['note'] = '; '.join(x for x in (f['note'], 'ours has the item as %s loot (Wowhead counts may include '
                                              'that): check by hand' % '/'.join(other_loot[item])) if x)
        if o is None and (other or other_loot.get(item)):
            f['actionable'] = False
        if v == 'ours_outside_interval':
            # AGENTS.md: two independent measurements (n >= 50) must agree, and ours lies outside both intervals
            f['actionable'] = len(big) >= 2 and all(not (d['interval'][0] <= (o or 0.0) <= d['interval'][1])
                                                    for d in srcs.values() if 'interval' in d)
            if len(big) < 2:
                f['note'] = '; '.join(x for x in (f['note'], 'one source only: below the AGENTS.md bar') if x)
        ents.setdefault(npc, []).append(f)
    out = []
    for npc, fs in sorted(ents.items()):
        name = (db.name('npc', npc) if db else None)
        out.append(entity('loot', npc, name, fs))   # finding name = the item's name, entity name = the NPC's
    return out


# ------------------------------------------------------------------------------------------------ check texts-de
DE_FIELDS = [('title', 'quest_template_locale', 'LogTitle', None),
             ('objective', 'quest_template_locale', 'LogDescription', 'objective'),
             ('description', 'quest_template_locale', 'QuestDescription', 'description'),
             ('progress', 'quest_request_items_locale', 'CompletionText', 'progress'),
             ('completion', 'quest_offer_reward_locale', 'RewardText', 'completion')]


PLACEHOLDER = re.compile(r'<NYI>|<TXT>|UNUSED|\\[PH\\]|zzOLD|REUSE', re.I)   # Blizzard placeholder markers in titles
DE_BOILERPLATE = ('diese quest ist nicht mehr im spiel verfügbar',)   # Wowhead's text for removed quests


def _de_title(w, de):
    """German title. de.wowhead's data blob name is English for records Wowhead has no translation of; on a German
    fallback page (lang 'de', no English page) the record's 'title' is the German page heading, so use that."""
    if w.get('lang') == 'de' and w.get('title'):
        return w['title']
    return de.get('name')


def _unbracket(s):
    """de.wowhead shows an untranslated string as the English text in square brackets ("[Field of Honor: Week 4]")."""
    return s[1:-1].strip() if len(s) > 1 and s[0] == '[' and s[-1] == ']' else s


# quest_objectives with an English Description, their deDE row (quest_objectives_locale) and the type / ObjectID that a
# linked de.wowhead objective row must match
DE_OBJ_SQL = ("SELECT o.QuestID, o.ID, o.StorageIndex, o.Type, o.ObjectID, HEX(o.Description), HEX(l.Description) "
              "FROM quest_objectives o LEFT JOIN quest_objectives_locale l ON l.ID = o.ID AND l.locale = 'deDE' "
              "WHERE o.QuestID IN ({ids})")
# --all: quests that lack a German objective text even without a de.wowhead page, restricted to quests a player can
# get: active in ours, not disabled (disables sourceType 1) and with a creature / gameobject quest starter
DE_OBJ_GAP_SQL = ("SELECT DISTINCT o.QuestID FROM quest_objectives o LEFT JOIN quest_objectives_locale l "
                  "ON l.ID = o.ID AND l.locale = 'deDE' "
                  "WHERE o.Description <> '' AND (l.Description IS NULL OR l.Description = '') "
                  "AND o.QuestID IN (SELECT ID FROM quest_template_classic_level) "
                  "AND o.QuestID NOT IN (SELECT entry FROM disables WHERE sourceType = 1) "
                  "AND (o.QuestID IN (SELECT quest FROM creature_queststarter) "
                  "OR o.QuestID IN (SELECT quest FROM gameobject_queststarter))")
# every English objective text that has a German one in ours (for the derived suggestion)
DE_OBJ_PAIRS_SQL = ("SELECT o.QuestID, HEX(o.Description), HEX(l.Description) FROM quest_objectives o "
                    "JOIN quest_objectives_locale l ON l.ID = o.ID AND l.locale = 'deDE' "
                    "WHERE o.Description <> '' AND l.Description <> ''")
# de.wowhead appends the required count ("... Lagerfeuers (1)") and marks items the quest hands out
# ("Totemtasche (Bereitgestellt)", quest 93227): both are page markup, not part of the objective text
DE_OBJ_SUFFIX = re.compile(r'\s*\((?:\d+|Provided|Bereitgestellt|Zur Verfügung gestellt)\)\s*$')
# quest_objectives.Type -> the link kind of a de.wowhead objective row (0 monster, 1 item, 2 gameobject, 3 talk to)
DE_OBJ_KIND = {0: 'npc', 1: 'item', 2: 'object', 3: 'npc'}


def our_objectives(core, ids):
    """{quest: [{id, index, type, object_id, en, de}]}: the objectives with a non-empty English Description in
    StorageIndex order (an objective without text is hidden in the client and has no German row to check)."""
    out = {}
    if not (core and core.db):
        return out
    for r in core.q_in(DE_OBJ_SQL, ids):
        en = norm_text(_unhex(r[5]))
        if not en:
            continue
        out.setdefault(int(r[0]), []).append({'id': int(r[1]), 'index': int(r[2]), 'type': int(r[3]),
                                              'object_id': int(r[4]), 'en': en, 'de': _unhex(r[6]) or None})
    for lst in out.values():
        lst.sort(key=lambda o: (o['index'], o['id']))
    return out


def objective_gap_quests(core):
    """Quests (active, not disabled, with a creature / gameobject starter) with an objective that lacks deDE."""
    if not (core and core.db):
        return set()
    return {int(r[0]) for r in core.q(DE_OBJ_GAP_SQL)}


def derived_objective_texts(core):
    """{English objective text: {normalised German text: (German text, [quest ids])}} over all of ours."""
    out = {}
    if not (core and core.db):
        return out
    for r in core.q(DE_OBJ_PAIRS_SQL):
        en, de = norm_text(_unhex(r[1])), _unhex(r[2])
        nd = norm_de(de)
        if en and nd:
            out.setdefault(en, {}).setdefault(nd, (de, []))[1].append(int(r[0]))
    return out


def map_de_objectives(objs, rows, en_names=None):
    """de.wowhead objective rows -> one German text (or None) per objective of ours. Conservative: the page must list
    exactly as many rows as ours has objectives with English text (de.wowhead adds rows of its own, e.g. quest 97951
    "Suche nach dem Jägerlager"), and a row that links an NPC / item / object must link the ObjectID of our objective
    of the matching type. A row that is only the link and reads like the linked thing's German name (or that name is
    unknown and the row is not our own German text) shows that name, not necessarily the objective text (quest 90702
    "Object recovered" -> "Ring des gefallenen Soldaten"): it is used only when our English Description is that
    thing's English name (en_names: objective_names(), {(kind, id): (English name, German name)}). The trailing " (N)"
    count and "(Bereitgestellt)" are dropped. Returns (texts, reasons) with one entry per objective, or
    (None, reason)."""
    if rows is None:
        return None, 'no de.wowhead page'
    if not rows:
        return None, 'de.wowhead page lists no objectives'
    if len(rows) != len(objs):
        return None, ('unmappable: de.wowhead lists %d objective row(s), ours has %d objective(s) with English text'
                      % (len(rows), len(objs)))
    for n, (row, o) in enumerate(zip(rows, objs), 1):
        if row.get('id') is not None and (row.get('kind') != DE_OBJ_KIND.get(o['type']) or
                                          int(row['id']) != o['object_id']):
            return None, ('unmappable: de.wowhead row %d links %s=%s, ours StorageIndex %d is type %d ObjectID %d'
                          % (n, row.get('kind'), row.get('id'), o['index'], o['type'], o['object_id']))
    texts, reasons = [], []
    for n, (row, o) in enumerate(zip(rows, objs), 1):
        t, why = _de_obj_text(row.get('text')), None
        if t and row.get('id') is not None and norm_text(row.get('name')) == norm_text(t):
            en, de = (en_names or {}).get((row['kind'], int(row['id']))) or (None, None)
            if de is not None:
                shows_name = norm_text(de).casefold() == norm_text(t).casefold()
            else:   # German name unknown: only a row that equals our own German objective text is known to be one
                shows_name = norm_de(o['de']) != norm_de(t)
            if shows_name and (not en or norm_text(en).casefold() != o['en'].casefold()):
                t, why = None, ('de.wowhead row %d shows only the linked %s name, ours English text %r is not its name '
                                '%r' % (n, row['kind'], o['en'], en))
        texts.append(t)
        reasons.append(why if t or why else 'de.wowhead row %d has no text' % n)
    return texts, reasons


def _de_obj_text(s):
    s = s or ''
    while True:
        t = DE_OBJ_SUFFIX.sub('', s)
        if t == s:
            return s.strip() or None
        s = t


def objective_names(core, objs):
    """{(kind, id): (English name, German name)} of the NPCs / objects / items our objectives name: creature_template /
    gameobject_template and their deDE locale rows; items from the client ItemSparse (enUS, deDE) overridden by
    hotfixes.item_sparse / item_sparse_locale."""
    want = {}
    for lst in objs.values():
        for o in lst:
            k = DE_OBJ_KIND.get(o['type'])
            if k:
                want.setdefault(k, set()).add(o['object_id'])
    en, de = {}, {}
    if not (core and core.db):
        return {}
    for k, table, col, lcol in (('npc', 'creature_template', 'name', 'Name'),
                                ('object', 'gameobject_template', 'name', 'name')):
        if want.get(k):
            for r in core.q_in('SELECT entry, HEX(%s) FROM %s WHERE entry IN ({ids})' % (col, table), want[k]):
                en[(k, int(r[0]))] = _unhex(r[1])
            for r in core.q_in("SELECT entry, HEX(%s) FROM %s_locale WHERE locale = 'deDE' AND entry IN ({ids})"
                               % (lcol, table), want[k]):
                de[(k, int(r[0]))] = _unhex(r[1])
    if want.get('item'):
        for loc, d in (('enUS', en), ('deDE', de)):
            sparse = core.db2('ItemSparse', loc) or {}
            for i in want['item']:
                if (sparse.get(i) or {}).get('Display'):
                    d[('item', i)] = sparse[i]['Display']
        if core.hotfix:
            try:
                for r in core.q_in('SELECT ID, HEX(Display) FROM item_sparse WHERE ID IN ({ids})', want['item'],
                                   hotfix=True):
                    if _unhex(r[1]):
                        en[('item', int(r[0]))] = _unhex(r[1])
                for r in core.q_in("SELECT ID, HEX(Display_lang) FROM item_sparse_locale WHERE locale = 'deDE' AND "
                                   "ID IN ({ids})", want['item'], hotfix=True):
                    if _unhex(r[1]):
                        de[('item', int(r[0]))] = _unhex(r[1])
            except common.ToolError as e:
                core.warnings.append('hotfixes item_sparse not read: %s' % e.message)
    return {k: (en.get(k), de.get(k)) for k in set(en) | set(de)}


def _derived_note(f, qid, alts, sn):
    """Adds the derived suggestion (same English text, exactly one German text elsewhere in ours) to finding f."""
    if len(alts) > 1:
        f['note'] = '; '.join(x for x in (f['note'], 'ours has %d different German texts for the same English text '
                                          'elsewhere: no suggestion' % len(alts)) if x)
        return
    if not alts:
        return
    (nd, (de, qs)), = alts.items()
    qs = sorted(set(qs) - {qid})
    if not qs:
        return
    f['suggested_de'] = de
    agree = '' if sn is None else '; matches de.wowhead' if nd == sn else '; differs from de.wowhead'
    where = ', '.join(map(str, qs[:5])) + (', ...' if len(qs) > 5 else '')
    f['note'] = '; '.join(x for x in (f['note'], (
        'derived source (ours, not de.wowhead): the same English text has exactly one German text in %d other '
        'objective(s) of ours (quest %s)%s' % (len(qs), where, agree))) if x)


def de_objective_findings(qid, name, objs, rows, derived=None, en_names=None):
    """Findings `de:objectives:<StorageIndex>` of one quest. objs: our_objectives()[qid]; rows: the de.wowhead
    objective rows (None = no German page); derived: derived_objective_texts() (suggestions for missing texts);
    en_names: objective_names()."""
    texts, reasons = map_de_objectives(objs, rows, en_names)
    out = []
    for n, o in enumerate(objs):
        src = texts[n] if texts else None
        why = reasons[n] if texts else reasons
        on, sn = norm_de(o['de']), norm_de(src)
        if sn and o['en'] in (sn, norm_text(_unbracket(sn))):
            sn, why = None, 'de.wowhead shows the English text (no German translation there)'
        where = 'quest_objectives_locale ID %d (QuestId %d, StorageIndex %d)' % (o['id'], qid, o['index'])
        if on is None:
            v, note = ('de_objective_missing_in_ours', where) if sn else (
                'de_objective_no_source', '; '.join(x for x in (why, where) if x))
        elif sn is None:
            v, note = 'de_no_source', why
        elif on == sn:
            v, note = 'single_source', None
        elif re.sub(r'\s+', '', on) == re.sub(r'\s+', '', sn):
            v, note = 'single_source', 'differs only in whitespace (Wowhead drops spaces around markup)'
        else:
            v, note = 'de_objective_differs', '%s; %s' % (where, _first_diff(on, sn))
        f = finding('quest', qid, name, 'de:objectives:%d' % o['index'], v, o['de'], {'wowhead': src if sn else None},
                    ['wowhead'] if sn else [], note, de_text=True)
        f.update(objective_id=o['id'], storage_index=o['index'], en=o['en'])
        if on is None and derived:
            _derived_note(f, qid, derived.get(o['en']) or {}, sn)
        out.append(f)
    return out


def check_texts_de(ids, wh, core, objectives_only=()):
    """objectives_only: quest ids (added by --all for their objective gaps) that get only de:objectives findings."""
    ours, active, known, objs, derived, en_titles, en_names = {}, set(), set(), {}, {}, {}, {}
    if core and core.db:
        for field, table, col, _ in DE_FIELDS:
            sql = "SELECT ID, HEX(%s) FROM %s WHERE locale = 'deDE' AND ID IN ({ids})" % (col, table)
            for r in core.q_in(sql, ids):
                ours.setdefault(int(r[0]), {})[field] = _unhex(r[1])
        en_titles = {int(r[0]): _unhex(r[1]) for r in core.q_in(
            "SELECT ID, HEX(LogTitle) FROM quest_template WHERE ID IN ({ids})", ids)}
        known = set(en_titles)
        active = {int(r[0]) for r in core.q_in("SELECT ID FROM quest_template_classic_level WHERE ID IN ({ids})", ids)}
        objs = our_objectives(core, ids)
        en_names = objective_names(core, objs)
        if any(o['de'] is None for lst in objs.values() for o in lst):
            derived = derived_objective_texts(core)
    objectives_only = set(objectives_only)
    ents = []
    for qid in ids:
        w = wh.quest(qid, de=True) if wh else None
        de = (w or {}).get('de') if w and w.get('found', True) is not False else None
        name = _de_title(w, de) if de else (w or {}).get('name')
        if not name and qid in objectives_only:
            name = (ours.get(qid) or {}).get('title') or en_titles.get(qid)
        en = ((w or {}).get('texts') or {}) if (w or {}).get('lang') == 'en' else {}
        en_title = (w or {}).get('name') if (w or {}).get('lang') == 'en' else None
        out = []
        for field, table, col, wk in (DE_FIELDS if qid not in objectives_only else ()):
            o = (ours.get(qid) or {}).get(field)
            src = _de_title(w, de) if (de and field == 'title') else ((de or {}).get('texts') or {}).get(wk)
            on, sn = norm_de(o), norm_de(src)
            note = None
            if sn and any(sn.casefold().startswith(b) for b in DE_BOILERPLATE):
                sn, note = None, 'de.wowhead shows its "no longer in the game" text'
            elif sn and _unbracket(sn) == norm_de(en_title if field == 'title' else en.get(wk)):
                sn, note = None, 'de.wowhead shows the English text (no German translation there)'
            srcs = {'wowhead': src or None}
            if not (core and core.db):
                v, note = 'no_data', 'no database (--no-db)'
            elif qid not in active:
                v, note = 'no_data', ('quest not active in ours (no quest_template_classic_level row)' if qid in known
                                      else 'quest not in ours (see check quest)')
            elif sn is None:
                v, note = ('de_no_source' if on else 'no_data'), (note or (None if de else 'no de.wowhead page'))
            elif on is None:
                v, note = 'de_missing_in_ours', '%s.%s' % (table, col)
            elif on == sn:
                v, note = 'single_source', None
            elif re.sub(r'\s+', '', on) == re.sub(r'\s+', '', sn):
                v, note = 'single_source', 'differs only in whitespace (Wowhead drops spaces around markup)'
            else:
                v, note = 'de_differs', _first_diff(on, sn)
            f = finding('quest', qid, name, 'de:' + field, v, o, srcs, ['wowhead'] if sn else [], note, de_text=True)
            if f['actionable'] and PLACEHOLDER.search(name or ''):
                f['actionable'] = False
                f['note'] = '; '.join(x for x in (f['note'], 'placeholder title (NYI / UNUSED / TXT): probably no '
                                                  'real content, check the quest first') if x)
            out.append(f)
        if core and core.db and qid in active and objs.get(qid):
            for f in de_objective_findings(qid, name, objs[qid], de.get('objectives') if de else None, derived,
                                           en_names):
                if f['actionable'] and PLACEHOLDER.search(name or ''):
                    f['actionable'] = False
                    f['note'] = '; '.join(x for x in (f['note'], 'placeholder title (NYI / UNUSED / TXT): probably '
                                                      'no real content, check the quest first') if x)
                out.append(f)
        ents.append(entity('quest', qid, name, out))
    return ents


def _first_diff(a, b):
    i = next((j for j in range(min(len(a), len(b))) if a[j] != b[j]), min(len(a), len(b)))
    return 'first difference at %d: ours %r / wowhead %r' % (i, a[max(0, i - 15):i + 25], b[max(0, i - 15):i + 25])


# ------------------------------------------------------------------------------------------------ check gaps
def check_gaps(kinds, db, wh, core, lk=None):
    """lk: Lookups; their ids are only counted (questiedb_only_missing), never listed as missing entities."""
    ents = []
    for kind in kinds:
        f_ids = set(db.ids(kind, forever_only=True)) if db else set()
        w_ids = set(wh.ids(kind)) if wh else set()
        ours = our_ids(core, kind, f_ids | w_ids)
        for i in sorted(f_ids | w_ids):
            have = {'foreverdb': True if i in f_ids else None, 'wowhead': True if i in w_ids else None}
            ev = sorted(x for x in have if have[x])
            if ours is None:
                v, note = 'no_data', 'ours not readable (--no-db / no table)'
            elif i in ours:
                v, note = ('agree' if len(ev) >= 2 else 'single_source'), None
            else:
                v, note = 'missing_in_ours', None
            if v == 'agree' or v == 'single_source':
                continue   # gaps lists what ours lacks; the counts are in the summary
            name = db.name(kind, i) if db else None
            ents.append(entity(kind, i, name, [finding(kind, i, name, 'exists', v, False if ours is not None else None,
                                                       have, ev, note)]))
        ents_summary = {'foreverdb_forever_ids': len(f_ids), 'wowhead_pages': len(w_ids),
                        'both': len(f_ids & w_ids),
                        'ours_has': len((f_ids | w_ids) & ours) if ours is not None else None}
        if lk and lk.qdb and kind in ('quest', 'npc', 'object'):
            q_ids = set(lk.qdb.ids(kind, 'trace')) | (set(lk.qdb.ids(kind, 'relations')) if kind == 'quest' else set())
            only = q_ids - f_ids - w_ids
            q_ours = our_ids(core, kind, only) if only else set()
            ents_summary['questiedb_trace_ids'] = len(q_ids)
            if q_ours is not None:
                miss = sorted(only - q_ours)
                ents_summary['questiedb_only_missing'] = len(miss)
                ents_summary['questiedb_only_missing_ids'] = miss[:200]
        if lk and lk.wcdb and kind in ('quest', 'npc', 'object'):
            ents_summary['warcraftdb_records'] = len(lk.wcdb.ids(kind))
        ents.append({'kind': kind, 'id': None, 'name': 'counts', 'verdict': 'info', 'status_suggestion': 'info',
                     'counts': ents_summary, 'findings': []})
    return ents


def our_ids(core, kind, ids):
    if not (core and core.db):
        return None
    if kind == 'quest':
        return {int(r[0]) for r in core.q_in('SELECT ID FROM quest_template_classic_level WHERE ID IN ({ids})', ids)}
    if kind == 'npc':
        return {int(r[0]) for r in core.q_in('SELECT entry FROM creature_template WHERE entry IN ({ids})', ids)}
    if kind == 'object':
        return {int(r[0]) for r in core.q_in('SELECT entry FROM gameobject_template WHERE entry IN ({ids})', ids)}
    if kind == 'item':
        s = set((core.db2('ItemSparse') or {}).keys())
        if core.hotfix:
            s |= {int(r[0]) for r in core.q('SELECT ID FROM item_sparse', hotfix=True)}
        return s & set(ids)
    return None


# ------------------------------------------------------------------------------------------------ verification stub
# Suggested entries for doc/matrix/verification.yaml (read by tools/variant_matrix/variant_matrix.py
# apply_verification): one entry per entity with an actionable finding, id fdata.<kind>.<id> (gaps:
# fdata.gaps.<entity kind>.<id>; the same rule as tools/variant_matrix/forever_checks.stub_id), a row of the area
# "Forever-Daten". Printed only, never written: a person pastes it after the in-game test and sets the status.
STUB_AREA = 'Forever-Daten'
STUB_VARIANT = 'forever'
STUB_TARGET = 'doc/matrix/verification.yaml'
WH_TYPE = {'quest': 'quest', 'npc': 'npc', 'object': 'object', 'item': 'item', 'loot': 'npc'}
KIND_TITLE = {'quest': 'Quest', 'npc': 'NPC', 'object': 'Object', 'item': 'Item', 'loot': 'Loot of NPC'}
_STUB_KEY = re.compile(r'^[A-Za-z0-9_.-]+$')


def stub_id(kind, ekind, eid):
    return 'fdata.gaps.%s.%s' % (ekind, eid) if kind == 'gaps' else 'fdata.%s.%s' % (kind, eid)


def yq(s):
    """A YAML double-quoted scalar: JSON string syntax is valid YAML; characters YAML does not allow raw
    (non-printable ones, line / paragraph separators) are escaped."""
    import json
    out = json.dumps('' if s is None else str(s), ensure_ascii=False)
    return ''.join(c if c.isprintable() else ('\\u%04x' % ord(c) if ord(c) < 0x10000 else '\\U%08x' % ord(c))
                   for c in out)


def _stub_value(v, n=160):
    if v is None:
        return '-'
    s = v if isinstance(v, str) else __import__('json').dumps(v, ensure_ascii=False, sort_keys=True)
    s = ' '.join(s.split())
    return s if len(s) <= n else s[:n - 3] + '...'


def _stub_source(kind, evidence, sources):
    fdb = (sources or {}).get('foreverdb') or {}
    parts = []
    if 'foreverdb' in evidence:
        parts.append('ForeverDB.net (%s)' % (fdb.get('credit') or 'Data from ForeverDB.net'))
    if 'wowhead' in evidence:
        parts.append('de.wowhead.com/forever' if kind == 'texts-de' else 'Wowhead Forever')
    if 'client' in evidence:
        parts.append('client DB2')
    return ' + '.join(parts) or 'no source'


def _stub_command(kind, ekind, eid):
    if kind == 'gaps':
        return ('./trinity-cli data check %s %s --text' % (ekind, eid) if ekind in ('quest', 'npc')
                else './trinity-cli data check show gaps %s --text' % eid)
    return './trinity-cli data check %s %s --text' % (kind, eid)


def verification_stub(kind, ents, sources=None, generated=None, today=None):
    """(YAML text, entries, findings): suggested verification.yaml entries for the actionable findings of ents."""
    today = today or datetime.date.today().isoformat()
    core = (sources or {}).get('core') or {}
    fdb = (sources or {}).get('foreverdb') or {}
    wh = (sources or {}).get('wowhead') or {}
    lines = ['# Suggested %s entries from ./trinity-cli data check %s' % (STUB_TARGET, kind),
             '# checked %s; core %s %s; ForeverDB %s build %s; Wowhead crawl, newest page %s' % (
                 generated or '?', (core.get('commit') or '?').split(' ')[0], core.get('world_db') or '?',
                 fdb.get('version') or '?', fdb.get('build') or '?', wh.get('newest_page') or '?'),
             '# Paste an entry only after the in-game test (clear the client cache first), then set status:',
             '#   confirmed = ours matches the sources (after the fix, or the test shows ours is right: say so in note)',
             '#   missing   = ours still differs',
             '# and fill ingame. While status is unknown the matrix shows the row as ungeprueft.']
    n_ent = n_f = 0
    for e in ents:
        if e.get('verdict') == 'info':
            continue
        fs = [f for f in e.get('findings') or [] if f.get('actionable')]
        if not fs:
            continue
        n_ent += 1
        n_f += len(fs)
        ek, eid = e.get('kind') or kind, e.get('id')
        key = stub_id(kind, ek, eid)
        ev = sorted({x for f in fs for x in f.get('evidence') or []})
        what = 'German texts of quest' if kind == 'texts-de' else KIND_TITLE['loot'] if kind == 'loot' else \
            KIND_TITLE.get(ek, ek)
        links = [_stub_command(kind, ek, eid)]
        wt = WH_TYPE.get('loot' if kind == 'loot' else ek)
        if wt:
            links.append('https://%s.wowhead.com/forever/%s=%s' % ('de' if kind == 'texts-de' else 'www', wt, eid))
        notes = []
        for f in fs:
            txt = '%s (%s): ours %s' % (f.get('field'), f.get('verdict'), _stub_value(f.get('ours')))
            for s_ in SOURCES:
                if f.get(s_) is not None:
                    txt += '; %s %s' % (s_, _stub_value(f.get(s_)))
            if f.get('suggested_chance') is not None:
                txt += '; suggested chance %s %%' % f['suggested_chance']
            notes.append(txt)
        lines += ['',
                  '%s:' % (key if _STUB_KEY.match(key) else yq(key)),
                  '  title: %s' % yq(' '.join(('%s %s %s' % (what, eid, e.get('name') or '')).split())),
                  '  area: %s' % STUB_AREA,
                  '  %s:' % STUB_VARIANT,
                  '    status: unknown   # after the in-game test: confirmed | missing',
                  '    source: %s' % yq('%s (check %s, %s): %s' % (
                      _stub_source(kind, ev, sources), kind, (generated or '?')[:10],
                      ', '.join(sorted({'%s %s' % (f.get('field'), f.get('verdict')) for f in fs})))),
                  '    evidence:'] + ['      - %s' % yq(x) for x in links] + [
                  '    note: %s' % yq(' | '.join(notes)),
                  '    # ingame: {date: %s, by: , result: ok}' % today]
    if not n_ent:
        lines.append('# no actionable findings in this selection')
    return '\n'.join(lines) + '\n', n_ent, n_f


def emit_stub(args, kind, ents, sources, generated, warnings):
    """--verification-stub: JSON envelope with data.yaml, --text the YAML only, --jsonl one entry per line."""
    if args.jsonl:
        common.emit(args, 'check %s --verification-stub' % kind, [
            {'id': stub_id(kind, e.get('kind') or kind, e.get('id')), 'kind': kind, 'entity': e.get('id'),
             'findings': [f for f in e['findings'] if f.get('actionable')]}
            for e in ents if e.get('verdict') != 'info' and any(f.get('actionable') for f in e.get('findings') or [])],
            sources, warnings)
        return
    text, n_ent, n_f = verification_stub(kind, ents, sources, generated)
    data = {'yaml': text, 'entries': n_ent, 'findings': n_f, 'target': STUB_TARGET, 'kind': kind,
            'checked': generated}
    common.emit(args, 'check %s --verification-stub' % kind, data, sources, warnings, text=lambda d: d['yaml'])


# ------------------------------------------------------------------------------------------------ output / cache
def _short(v, n=70):
    if v is None:
        return '-'
    s = v if isinstance(v, str) else __import__('json').dumps(v, ensure_ascii=False, sort_keys=True)
    s = norm_text(s)
    return s if len(s) <= n else s[:n - 3] + '...'


def text_result(d):
    lines = []
    for e in d.get('entities', ()):
        if e.get('verdict') == 'info':
            lines.append('%s counts %s' % (e['kind'], _short(e.get('counts'), 200)))
            continue
        lines.append('%s %s %s  %s (%s)' % (e['kind'], e['id'], e.get('name') or '?', e['verdict'],
                                           e['status_suggestion']))
        hidden = sum(1 for f in e['findings'] if f['verdict'] == 'no_data')
        for f in e['findings']:
            if f['verdict'] == 'no_data' and f['field'] != 'exists':
                continue
            lines.append('  %-16s %-21s ours=%s fdb=%s wh=%s%s%s%s%s%s%s' % (
                f['field'], f['verdict'], _short(f['ours'], 40), _short(f['foreverdb'], 40), _short(f['wowhead'], 40),
                ' client=%s' % _short(f['client'], 20) if f['client'] is not None else '',
                ' qdb(%s)=%s' % (f.get('questiedb_layer'), _short(f['questiedb'], 40))
                if f.get('questiedb') is not None else '',
                ' wcdb=%s' % _short(f['warcraftdb'], 40) if f.get('warcraftdb') is not None else '',
                ' confirmed_by=%s' % ','.join(f['confirmed_by']) if f.get('confirmed_by') else '',
                ' [actionable]' if f['actionable'] else '', ('  # ' + f['note']) if f['note'] else ''))
        if hidden:
            lines.append('  (%d no_data findings not shown in --text)' % hidden)
    lines.append('summary: ' + _short(d.get('summary'), 2000))
    if d.get('timing'):
        lines.append('timing: ' + _short(d['timing'], 300))
    return '\n'.join(lines)


def filter_entities(ents, only=None, ids=None, field=None, actionable_only=False):
    out = []
    for e in ents:
        if ids is not None and e.get('id') not in ids:
            continue
        if e.get('verdict') == 'info':
            if not only and not field:
                out.append(e)
            continue
        fs = [f for f in e['findings'] if (not only or f['verdict'] in only) and (not field or f['field'] == field
                                                                                    or f['field'].startswith(field))
              and (not actionable_only or f['actionable'])]
        if fs or (not only and not field and not actionable_only):
            out.append(dict(e, findings=fs))
    return out


def cache_path(args, kind):
    return os.path.join(args.cache, 'check', '%s.json' % kind)


def finish(args, kind, ents, sources, warnings, timing, options):
    import json
    real = [e for e in ents if e.get('verdict') != 'info']
    summary = summarize(real)
    for k, v in lookup_summary(real).items():
        summary.setdefault(k, {})['lookup'] = v
    data = {'summary': summary, 'entities': ents, 'options': options, 'timing': timing}
    if getattr(args, 'save', False):
        path = cache_path(args, kind)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        tmp = path + '.tmp'
        with open(tmp, 'w', encoding='utf-8') as fh:
            json.dump(common.envelope('check ' + kind, data, sources, warnings), fh, ensure_ascii=False,
                      sort_keys=True)
        os.replace(tmp, path)
        warnings = list(warnings) + ['saved to %s' % path]
    only = set(args.only_verdict.split(',')) if args.only_verdict else None
    if only:
        bad = only - set(VERDICTS)
        if bad:
            raise common.ToolError('bad_verdict', 'unknown verdict(s): %s' % ', '.join(sorted(bad)), 2)
    shown = filter_entities(ents, only, field=args.field, actionable_only=args.actionable)
    if getattr(args, 'verification_stub', False):
        emit_stub(args, kind, shown, sources, common.now(), warnings)
        return
    if args.jsonl:
        common.emit(args, 'check ' + kind, [f for e in shown for f in e['findings']], sources, warnings)
        return
    out = dict(data, entities=shown)
    if only or args.field or args.actionable:
        out['summary_shown'] = summarize([e for e in shown if e.get('verdict') != 'info'])
    common.emit(args, 'check ' + kind, out, sources, warnings, text_result)


# ------------------------------------------------------------------------------------------------ commands
def _setup(args, need_db=True):
    t0 = time.time()
    db, wh, warn = load_sources(args)
    core = None
    if not (args.no_db and args.no_client):
        core = Core(args.conf, args.no_db, args.no_client)
    t1 = time.time()
    return db, wh, core, warn, {'load_sources_s': round(t1 - t0, 2)}


def _options(args, n):
    return {'ids': n, 'all': bool(getattr(args, 'all', False)), 'no_db': args.no_db, 'no_client': args.no_client,
            'min_samples': MIN_SAMPLES, 'interval': 'Wilson score, 99% (z = 2.576)'}


def cmd_quest(args):
    db, wh, core, warn, timing = _setup(args)
    ids = select_ids(args, 'quest', db, wh)
    t = time.time()
    ents = check_quests(ids, db, wh, core, quest_client_ids(core))
    timing['check_s'] = round(time.time() - t, 2)
    lk = _lookups(args, ents, db, warn, timing)
    if core:
        warn += core.warnings
        core.close()
    if wh:
        wh.save_index()
    finish(args, 'quest', ents, source_info(db, wh, core, lk), warn, timing, _options(args, len(ids)))


def cmd_npc(args):
    db, wh, core, warn, timing = _setup(args)
    ids = select_ids(args, 'npc', db, wh)
    t = time.time()
    active = {}
    ents = check_npcs(ids, db, wh, core, active)
    timing['check_s'] = round(time.time() - t, 2)
    lk = _lookups(args, ents, db, warn, timing, active)
    if core:
        warn += core.warnings
        core.close()
    if wh:
        wh.save_index()
    finish(args, 'npc', ents, source_info(db, wh, core, lk), warn, timing, _options(args, len(ids)))


def cmd_loot(args):
    db, wh, core, warn, timing = _setup(args)
    if args.all:
        ids = set()
        if args.by == 'item':
            if db:
                ids |= {r['item'] for r in db.loot_rows() if r.get('source') == 'forever' and r.get('samples')}
            if wh:
                ids |= set(wh.ids('item'))
        else:
            if db:
                ids |= {r['npc'] for r in db.loot_rows() if r.get('source') == 'forever' and r.get('samples')
                        and r.get('npc')}
            if wh:
                ids |= set(wh.ids('npc'))
        ids = sorted(ids)
    else:
        ids = select_ids(args, args.by, db, wh)
    t = time.time()
    ents = check_loot(ids, args.by, db, wh, core)
    timing['check_s'] = round(time.time() - t, 2)
    annotate_entities(ents, Lookups())   # no loot data in the lookup sources: confirmed_by from fdb / wh only
    if core:
        warn += core.warnings
        core.close()
    if wh:
        wh.save_index()
    opts = _options(args, len(ids))
    opts['by'] = args.by
    finish(args, 'loot', ents, source_info(db, wh, core), warn, timing, opts)


def cmd_texts_de(args):
    db, wh, core, warn, timing = _setup(args)
    extra = set()
    if args.all:
        pages = set(wh.ids('quest_de')) if wh else set()
        # quests a player can get that lack a German objective text show up even without a de.wowhead page
        extra = objective_gap_quests(core) - pages
        ids = sorted(pages | extra)
    else:
        ids = select_ids(args, 'quest', db, wh)
    t = time.time()
    ents = check_texts_de(ids, wh, core, objectives_only=extra)
    timing['check_s'] = round(time.time() - t, 2)
    lk = _lookups(args, ents, None, warn, timing)
    if core:
        warn += [w for w in dict.fromkeys(core.warnings) if w not in warn]   # ItemSparse enUS + deDE: same text
        core.close()
    if wh:
        wh.save_index()
    opts = _options(args, len(ids))
    opts['objective_gap_quests_without_page'] = len(extra)
    finish(args, 'texts-de', ents, source_info(db, wh, core, lk), warn, timing, opts)


def cmd_gaps(args):
    db, wh, core, warn, timing = _setup(args)
    kinds = args.kind.split(',') if args.kind else ['quest', 'npc', 'object', 'item']
    lk = load_lookups(args, warn)
    t = time.time()
    ents = check_gaps(kinds, db, wh, core, lk)
    annotate_entities(ents, lk, db)
    timing['check_s'] = round(time.time() - t, 2)
    if core:
        warn += core.warnings
        core.close()
    warn.append('Wowhead ids are the crawled pages only: absence there is no evidence')
    finish(args, 'gaps', ents, source_info(db, wh, core, lk), warn, timing, {'kinds': kinds})


def cmd_show(args):
    import json
    path = cache_path(args, args.kind)
    if not os.path.exists(path):
        raise common.ToolError('not_saved', 'no saved result %s (run: check %s --all --save)' % (path, args.kind))
    with open(path, encoding='utf-8') as fh:
        env = json.load(fh)
    warn = list(env.get('warnings') or [])
    age = (time.time() - os.path.getmtime(path)) / 3600.0
    if args.max_age is not None and age > args.max_age:
        warn.append('saved result is %.1f h old (> --max-age %s h): re-run check %s --all --save'
                    % (age, args.max_age, args.kind))
    only = set(args.only_verdict.split(',')) if args.only_verdict else None
    ids = None
    if args.ids or args.ids_file:
        import wowhead_source
        ids = set(wowhead_source.parse_ids(list(args.ids or []) + ([args.ids_file] if args.ids_file else [])))
    d = env.get('data') or {}
    shown = filter_entities(d.get('entities') or [], only, ids, args.field, args.actionable)
    if args.verification_stub:
        emit_stub(args, args.kind, shown, env.get('sources'), env.get('generated'), warn)
        return
    if args.jsonl:
        common.emit(args, 'check show', [f for e in shown for f in e['findings']], env.get('sources'), warn)
        return
    out = dict(d, entities=shown, saved=path, saved_generated=env.get('generated'), age_hours=round(age, 2))
    out['summary_shown'] = summarize([e for e in shown if e.get('verdict') != 'info'])
    common.emit(args, 'check show', out, env.get('sources'), warn, text_result)


def _lookup_args(p):
    p.add_argument('--qdb-dir', help='QuestieDB download (env QDB_DIR, default <base>/questiedb; lookup source)')
    p.add_argument('--wcdb-raw', help='WarcraftDB raw store (env WCDB_RAW, default <base>/warcraftdb/raw; lookup '
                                      'source)')
    p.add_argument('--no-lookup', action='store_true', help='do not load the lookup sources QuestieDB / WarcraftDB '
                                                            '(the lookup keys stay, without their values)')


def _lookups(args, ents, db, warn, timing, active=None):
    t = time.time()
    lk = load_lookups(args, warn)
    annotate_entities(ents, lk, db, active)
    timing['lookup_s'] = round(time.time() - t, 2)
    return lk


SOURCES_KINDS = ('quest', 'npc', 'object')
SOURCES_COLS = ('ours', 'foreverdb', 'wowhead', 'client', 'questiedb', 'warcraftdb')
SOURCES_DOC = ('{kind, id, name, verdict, fields: {<field>: {ours, foreverdb, wowhead, client, client_db2, '
               'client_hotfix, questiedb, '
               'questiedb_layer, warcraftdb, verdict, actionable, confirmed_by, confirmed_value, lookup_confirmed, '
               'lookup_differs, note}}, records: {foreverdb, wowhead, questiedb, warcraftdb: the full record of each '
               'source or null}}; foreverdb / wowhead / client decide verdict and actionable, questiedb / warcraftdb '
               'are lookup values (never copied into SQL)')


def cmd_sources(args):
    """One entity side by side from every source: the lookup entry point."""
    db, wh, core, warn, timing = _setup(args)
    kind, i = args.kind, args.id
    lk = load_lookups(args, warn)
    active = {}
    if kind == 'quest':
        ents = check_quests([i], db, wh, core, quest_client_ids(core))
    elif kind == 'npc':
        ents = check_npcs([i], db, wh, core, active)
    else:
        f = db.object(i) if db else None
        w = wh.object(i) if wh else None
        ours = our_ids(core, 'object', [i])
        f_ex = True if f and f.get('forever_evidence') else None
        srcs = {'foreverdb': f_ex, 'wowhead': True if wh_listed(w) else None}
        name = fval(f, 'name') or (w or {}).get('name') or (db.name('object', i) if db else None)
        if ours is None:
            fd = finding(kind, i, name, 'exists', 'no_data', None, srcs, sorted(x for x in srcs if srcs[x]),
                         'ours not readable (--no-db)')
        else:
            v, ev, n = judge(True if i in ours else None, srcs)
            if i not in ours and v in ('agree', 'single_source'):
                v = 'missing_in_ours'
            fd = finding(kind, i, name, 'exists', v, i in ours, srcs, ev, n)
        ents = [entity(kind, i, name, [fd])]
    annotate_entities(ents, lk, db, active)
    e = ents[0]
    records = {
        'foreverdb': (getattr(db, kind)(i) if db else None),
        'wowhead': ((wh.quest(i, de=True) if kind == 'quest' else getattr(wh, kind)(i)) if wh else None),
        'questiedb': lk.qdb.record(kind, i) if lk.qdb else None,
        'warcraftdb': lk.wcdb.record(kind, i) if lk.wcdb else None}
    fields = {}
    for f in e['findings']:
        fields[f['field']] = {k: f.get(k) for k in ('ours', 'foreverdb', 'wowhead', 'client', 'client_db2',
                                                    'client_hotfix', 'questiedb',
                                                    'questiedb_layer', 'warcraftdb', 'verdict', 'actionable',
                                                    'confirmed_by', 'confirmed_value', 'lookup_confirmed',
                                                    'lookup_differs', 'note')}
    lvals = lk.quest(i) if kind == 'quest' else lk.npc(i, active.get(i)) if kind == 'npc' else lk.exists(kind, i)
    for field, lv in lvals.items():   # fields ours has no row for (e.g. missing in ours): lookup values only
        if field not in fields:
            fields[field] = {'questiedb': lv.get('trace', lv.get('generated')),
                             'questiedb_layer': 'trace' if 'trace' in lv else 'generated' if 'generated' in lv
                             else None, 'warcraftdb': lv.get('warcraftdb'),
                             'note': 'lookup values only (no finding: ours has no row; see --records for '
                                     'ForeverDB / Wowhead)'}
    if core:
        warn += core.warnings
        core.close()
    if records['questiedb'] and records['questiedb'].get('de'):
        fields.setdefault('de:name', {'questiedb': records['questiedb']['de'].get('name'),
                                      'questiedb_layer': 'trace', 'note': 'QuestieDB trace l10n deDE (lookup only)'})
    data = {'kind': kind, 'id': i, 'name': e.get('name'), 'verdict': e['verdict'], 'fields': fields,
            'records': records if args.records else None}
    if not args.records:
        data['records_found'] = {k: (bool(v) and v.get('found', True) is not False) for k, v in records.items()}
    common.emit(args, 'check sources', data, source_info(db, wh, core, lk), warn, text_sources)


def text_sources(d):
    lines = ['%s %s %s  %s' % (d['kind'], d['id'], d.get('name') or '?', d.get('verdict'))]
    rows = []
    for field, v in d['fields'].items():
        row = [field] + [_short(v.get(c), 34) if v.get(c) is not None else '-' for c in SOURCES_COLS]
        if v.get('questiedb_layer') and v.get('questiedb') is not None:
            row[5] += ' (%s)' % v['questiedb_layer']
        row.append(','.join(v.get('confirmed_by') or ()) or '-')
        row.append(v.get('verdict') or '-')
        rows.append(row)
    head = ['field'] + list(SOURCES_COLS) + ['confirmed_by', 'verdict']
    widths = [max(len(str(r[j])) for r in rows + [head]) for j in range(len(head))]
    for r in [head] + rows:
        lines.append('  ' + '  '.join(str(c).ljust(widths[j]) for j, c in enumerate(r)).rstrip())
    if d.get('records_found'):
        lines.append('records: ' + ', '.join('%s=%s' % (k, 'yes' if v else 'no')
                                             for k, v in d['records_found'].items()))
    lines.append('questiedb / warcraftdb: lookup only (confirm / compare, never copied into SQL)')
    return '\n'.join(lines)


def _add(sub, name, help_, func, ids=True, desc=None):
    p = sub.add_parser(name, help=help_, description=desc or help_)
    common.add_common_args(p)
    p.add_argument('--conf', default=default_conf(),
                   help='worldserver.conf of the core (env WORLDSERVER_CONF, else $INSTALL_DIR/etc/worldserver.conf, '
                        'default %(default)s)')
    p.add_argument('--no-db', action='store_true', help='do not read the world / hotfixes database')
    p.add_argument('--no-client', action='store_true', help='do not read the client DB2 files')
    _lookup_args(p)
    if ids:
        p.add_argument('ids', nargs='*', help='ids (numbers, comma lists, a file or -)')
        p.add_argument('--ids', dest='ids_file', help='file with ids (numbers or a JSON list / envelope) or -')
        p.add_argument('--all', action='store_true', help='every id ForeverDB (Forever evidence) or Wowhead knows')
    p.add_argument('--only-verdict', help='comma list of verdicts to show (%s)' % ', '.join(VERDICTS))
    p.add_argument('--field', help='only findings of this field (prefix match, e.g. de: or item:)')
    p.add_argument('--actionable', action='store_true', help='only findings that meet the AGENTS.md evidence bar')
    p.add_argument('--save', action='store_true', help='also write the full result to <cache>/check/<kind>.json')
    p.add_argument('--verification-stub', action='store_true', help=STUB_HELP)
    p.output_doc = ENTITY_DOC + STUB_DOC
    p.set_defaults(func=func, command_name='check ' + name)
    return p


def register(sub):
    _add(sub, 'quest', 'quests: existence, title, levels, side, classes, givers / enders, objectives, rewards, xp, '
                       'money, chain', cmd_quest)
    _add(sub, 'npc', 'NPCs: existence, name, subname, level range, classification, faction, zones / spawns, vendor '
                     'items, quests', cmd_npc)
    p = _add(sub, 'loot', 'loot chances vs measured rates (n >= 50, 99 percent Wilson interval) per NPC or item',
             cmd_loot)
    p.add_argument('--by', choices=('npc', 'item'), default='npc', help='ids are NPCs (default) or items')
    _add(sub, 'texts-de', 'German quest texts (quest_*_locale deDE) vs de.wowhead.com/forever', cmd_texts_de)
    p = _add(sub, 'gaps', 'ids ForeverDB and / or Wowhead know but ours lacks, per kind', cmd_gaps, ids=False)
    p.add_argument('--kind', help='comma list of quest, npc, object, item (default all)')
    p = _add(sub, 'sources', 'one quest / NPC / object side by side from every source: ours, ForeverDB, Wowhead, '
                             'client and the lookup sources QuestieDB / WarcraftDB (the lookup entry point)',
             cmd_sources, ids=False)
    p.add_argument('kind', choices=SOURCES_KINDS)
    p.add_argument('id', type=int)
    p.add_argument('--records', action='store_true', help='also include the full record of each source')
    p.output_doc = SOURCES_DOC
    p = sub.add_parser('show', help='print a result saved with --save, with filters',
                       description='print a result saved with --save (<cache>/check/<kind>.json), with filters')
    common.add_common_args(p)
    p.add_argument('kind', choices=('quest', 'npc', 'loot', 'texts-de', 'gaps'))
    p.add_argument('ids', nargs='*', help='only these ids')
    p.add_argument('--ids', dest='ids_file', help='file with ids or -')
    p.add_argument('--only-verdict', help='comma list of verdicts')
    p.add_argument('--field', help='only findings of this field (prefix match)')
    p.add_argument('--actionable', action='store_true', help='only actionable findings')
    p.add_argument('--max-age', type=float, default=24.0, help='warn when the saved result is older (hours, '
                                                                 'default %(default)s)')
    p.add_argument('--verification-stub', action='store_true', help=STUB_HELP)
    p.output_doc = ENTITY_DOC + ' plus {saved, saved_generated, age_hours, summary_shown}' + STUB_DOC
    p.set_defaults(func=cmd_show, command_name='check show')
