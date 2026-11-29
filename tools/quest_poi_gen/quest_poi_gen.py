#!/usr/bin/env python3
"""Quest map marker generator: writes SELF-BUILT (inferred) quest_poi / quest_poi_points rows for quests that have
objectives but no map area at all (the "marker" findings of tools/quest_health).

Blizzard's real POI polygons only exist in packet sniffs and no Forever source has them, so the areas are derived from
our own world data, the way 2026_11_16_16_world_forever_testing_the_wells_map_markers.sql was made by hand:

  objective areas   the spawn positions of each objective's target:
                      Monster / TalkTo  creature spawns of ObjectID and of every creature whose KillCredit1/2 is ObjectID
                      Item              creatures / gameobjects whose loot holds the item (creature_loot_template through
                                        creature_template_difficulty.LootID, gameobject_loot_template through the
                                        chest / fishing hole / gathering node loot id, reference loot resolved); the
                                        sources with at least 20 % of the best drop chance (none when the best is
                                        below 1 %: a rare drop, or more than 40 loot tables: a world drop); else:
                                        skinning / pickpocket loot, the spawns that drop the container item it comes
                                        from (item_loot_template), the vendors that sell it
                      GameObject        gameobject spawns of ObjectID
                      AreaTrigger       the client AreaTrigger.db2 position and radius / box (ObjectID -1: the quest's
                                        areatrigger_involvedrelation triggers)
                    positions are clustered per map (single linkage, 80 yd), the biggest clusters are kept (at most 3
                    per objective, each with at least 10 % of the biggest one's spawns); a cluster wider than 1500 yd is
                    split (linkage 40 / 20 yd, then 700 yd grid cells). Each cluster becomes one blob: the convex hull of
                    its spawns widened by 15 yd, an octagon of 20 yd round a single spawn.
  turn-in           ObjectiveIndex -1, Flags 1 (as in the hand-made Forever markers): an octagon of 20 yd round the
                    ender's spawn (creature_questender / gameobject_questender); of several spawns the one nearest to the
                    objective areas (or to the quest giver when there is no objective area).
  map               MapID from the spawns, UiMapID from the client (UiMapAssignment by the terrain area of the position,
                    as tools/forever_data Core.ui_pos does it since a08bb200ae), Z the average spawn height.

Skipped, and listed in the --report file: objectives without a spawned target (currency, money, reputation, criteria
tree objectives have none), items the quest hands out itself (StartItem), world drops and rare drops (see above),
positions on a map without a UiMap (the Forever client has no dungeon or raid UiMaps), quests that already have
quest_poi_points rows.

The SQL only adds rows for a quest that has no quest_poi row at all (and, for the points, no quest_poi_points row), so
a later real sniff wins and running it again changes nothing. Read-only on the database; writes the SQL file(s).

    python3 -I tools/quest_poi_gen/quest_poi_gen.py --repo . --world s1_world --user trinity --password trinity \\
        --data /home/claude/forever-test/data --out sql/custom/world/2026_11_29_00_world_forever_quest_markers_inferred.sql \\
        [--report quest-poi-gen.md] [--max-bytes 5000000]
"""
import argparse
import math
import os
import re
import sys
from collections import Counter, defaultdict

VERSION = '1.1'
VERIFIED_BUILD = 0          # like the hand-made Forever markers; the rows are told apart by the guard, not by this value
LINK = 80.0                 # single-linkage distance (yd)
MAX_ACROSS = 1500.0         # a blob may not be wider than this
WIDEN = 15.0                # hull widened by this (yd)
POINT_RADIUS = 20.0         # octagon round a single position (yd)
MAX_BLOBS = 3               # per objective
MIN_SHARE = 0.10            # a kept cluster has at least this share of the biggest cluster's spawns
MAX_SOURCES = 40            # more creature / object kinds than this drop the item: a world drop, no area
CHANCE_SHARE = 0.20         # loot sources below this share of the best chance are left out
MIN_CHANCE = 1.0            # an item whose best drop chance is below this (%) is a rare drop, no area
MAX_FOCUS_SPAWNS = 10       # spell focus fallback only for a focus object with at most this many spawns (no anvils, fires)
TYPE_NAMES = {0: 'monster', 1: 'item', 2: 'gameobject', 3: 'talkto', 4: 'currency', 5: 'learnspell', 6: 'min reputation',
              7: 'max reputation', 8: 'money', 9: 'player kills', 10: 'areatrigger', 14: 'criteria tree', 15: 'progress bar',
              19: 'areatrigger enter', 20: 'areatrigger exit'}

HERE = os.path.dirname(os.path.abspath(__file__))


# ------------------------------------------------------------------------------------------------ geometry
def octagon(x, y, r):
    return [(x + r * math.cos(math.pi * k / 4), y + r * math.sin(math.pi * k / 4)) for k in range(8)]


def convex_hull(pts):
    pts = sorted(set(pts))
    if len(pts) <= 2:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def across(pts):
    h = convex_hull([(p[0], p[1]) for p in pts])
    return max((math.dist(a, b) for i, a in enumerate(h) for b in h[i + 1:]), default=0.0)


def area_polygon(pts):
    """pts: [(x, y, z)] of one cluster -> integer polygon (hull widened by WIDEN, octagon for one position)"""
    xy = sorted({(p[0], p[1]) for p in pts})
    if len(xy) == 1:
        poly = octagon(xy[0][0], xy[0][1], POINT_RADIUS)
    else:
        h = convex_hull(xy)
        poly = convex_hull([q for p in h for q in octagon(p[0], p[1], WIDEN)])
    out = convex_hull([(int(round(x)), int(round(y))) for x, y in poly])
    return out


def link_clusters(pts, dist):
    """single linkage through a grid of cell size dist; pts: [(x, y, z)] -> [[(x, y, z)]]"""
    parent = list(range(len(pts)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    grid = defaultdict(list)
    for i, p in enumerate(pts):
        grid[(int(p[0] // dist), int(p[1] // dist))].append(i)
    d2 = dist * dist
    for (cx, cy), members in grid.items():
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                other = grid.get((cx + dx, cy + dy))
                if not other:
                    continue
                for i in members:
                    for j in other:
                        if j <= i:
                            continue
                        a, b = pts[i], pts[j]
                        if (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 <= d2:
                            ri, rj = find(i), find(j)
                            if ri != rj:
                                parent[ri] = rj
    groups = defaultdict(list)
    for i, p in enumerate(pts):
        groups[find(i)].append(p)
    return list(groups.values())


def split_wide(cluster):
    """clusters no wider than MAX_ACROSS"""
    if across(cluster) <= MAX_ACROSS:
        return [cluster]
    for dist in (LINK / 2, LINK / 4):
        parts = link_clusters(cluster, dist)
        if len(parts) > 1:
            return [q for p in parts for q in split_wide(p)]
    cells = defaultdict(list)
    for p in cluster:
        cells[(int(p[0] // 700), int(p[1] // 700))].append(p)
    if len(cells) == 1:      # cannot happen for a 700 yd cell, but never loop
        return [cluster]
    return [q for c in cells.values() for q in split_wide(c)]


def clusters_of(positions):
    """positions: [(map, x, y, z)] -> [(map, [(x, y, z)])], biggest first, at most MAX_BLOBS"""
    by_map = defaultdict(list)
    for m, x, y, z in positions:
        by_map[m].append((x, y, z))
    out = []
    for m, pts in by_map.items():
        for c in link_clusters(pts, LINK):
            for part in split_wide(c):
                out.append((m, part))
    out.sort(key=lambda c: (-len(c[1]), c[0], min(c[1])))
    if not out:
        return []
    keep = max(1, int(math.ceil(len(out[0][1]) * MIN_SHARE)))
    return [c for c in out if len(c[1]) >= keep][:MAX_BLOBS]


# ------------------------------------------------------------------------------------------------ data
class World:
    def __init__(self, db, quest_ids):
        self.db = db
        q = ','.join(map(str, sorted(quest_ids))) or '0'
        self.objectives = defaultdict(list)
        for r in db.rows('SELECT QuestID, ID, Type, StorageIndex, ObjectID, Description FROM quest_objectives '
                         'WHERE QuestID IN (%s) ORDER BY QuestID, `Order`, StorageIndex, ID' % q):
            self.objectives[int(r[0])].append(dict(id=int(r[1]), type=int(r[2]), index=int(r[3]), obj=int(r[4]), desc=r[5]))
        self.start_item = {int(a): int(b) for a, b in db.rows('SELECT ID, StartItem FROM quest_template WHERE ID IN (%s)' % q)}
        self.title = {int(a): b for a, b in db.rows('SELECT ID, LogTitle FROM quest_template WHERE ID IN (%s)' % q)}
        self.sort = {int(a): int(b) for a, b in db.rows('SELECT ID, QuestSortID FROM quest_template WHERE ID IN (%s)' % q)}
        self.points_present = db.ints('SELECT DISTINCT QuestID FROM quest_poi_points WHERE QuestID IN (%s)' % q)
        self.poi_present = db.ints('SELECT DISTINCT QuestID FROM quest_poi WHERE QuestID IN (%s)' % q)

        self.c_spawns, self.g_spawns = defaultdict(list), defaultdict(list)
        for i, m, x, y, z in db.rows('SELECT id, map, position_x, position_y, position_z FROM creature ORDER BY guid'):
            self.c_spawns[int(i)].append((int(m), float(x), float(y), float(z)))
        for i, m, x, y, z in db.rows('SELECT id, map, position_x, position_y, position_z FROM gameobject ORDER BY guid'):
            self.g_spawns[int(i)].append((int(m), float(x), float(y), float(z)))
        self.credit_of = defaultdict(set)              # kill credit -> creatures that give it
        for e, k1, k2 in db.rows('SELECT entry, KillCredit1, KillCredit2 FROM creature_template WHERE KillCredit1 > 0 OR KillCredit2 > 0'):
            for k in (k1, k2):
                if int(k):
                    self.credit_of[int(k)].add(int(e))
        self.c_names = {int(a): b for a, b in db.rows('SELECT entry, name FROM creature_template')}
        self.g_names = {int(a): b for a, b in db.rows('SELECT entry, name FROM gameobject_template')}

        # loot id -> creature / object entries
        self.c_loot, self.c_skin, self.c_pick = defaultdict(set), defaultdict(set), defaultdict(set)
        for e, l, s, p in db.rows('SELECT Entry, LootID, SkinLootID, PickPocketLootID FROM creature_template_difficulty'):
            for store, v in ((self.c_loot, l), (self.c_skin, s), (self.c_pick, p)):
                if int(v):
                    store[int(v)].add(int(e))
        self.g_loot = defaultdict(set)
        for e, t, d1 in db.rows('SELECT entry, type, Data1 FROM gameobject_template WHERE type IN (3, 25, 50)'):
            if int(d1):
                self.g_loot[int(d1)].add(int(e))
        self.refs = defaultdict(list)                  # reference entry -> [(ItemType, Item, Chance)]
        for e, t, i, c in db.rows('SELECT Entry, ItemType, Item, Chance FROM reference_loot_template'):
            self.refs[int(e)].append((int(t), int(i), float(c)))
        self.loot = {}
        for table in ('creature', 'gameobject', 'skinning', 'pickpocketing', 'item'):
            self.loot[table] = self._item_index(db.rows('SELECT Entry, ItemType, Item, Chance FROM %s_loot_template' % table))
        self.vendors = defaultdict(set)
        for e, i in db.rows('SELECT entry, item FROM npc_vendor WHERE item > 0'):
            self.vendors[int(i)].add(int(e))

        self.enders = defaultdict(list)
        for qq, i in db.rows('SELECT quest, id FROM creature_questender WHERE quest IN (%s)' % q):
            self.enders[int(qq)].append(('c', int(i)))
        for qq, i in db.rows('SELECT quest, id FROM gameobject_questender WHERE quest IN (%s)' % q):
            self.enders[int(qq)].append(('g', int(i)))
        self.starters = defaultdict(list)
        for qq, i in db.rows('SELECT quest, id FROM creature_queststarter WHERE quest IN (%s)' % q):
            self.starters[int(qq)].append(('c', int(i)))
        for qq, i in db.rows('SELECT quest, id FROM gameobject_queststarter WHERE quest IN (%s)' % q):
            self.starters[int(qq)].append(('g', int(i)))
        self.involved = defaultdict(set)
        for t, qq in db.rows('SELECT id, quest FROM areatrigger_involvedrelation WHERE quest IN (%s)' % q):
            self.involved[int(qq)].add(int(t))
        # server-side area triggers (areatrigger spawns, shape from areatrigger_create_properties): area trigger id ->
        # [(map, x, y, z, radius)]
        props = {}
        for i, t, shape, d0, d1 in db.rows('SELECT Id, AreaTriggerId, Shape, ShapeData0, ShapeData1 FROM areatrigger_create_properties'):
            r = max(float(d0), float(d1)) if int(shape) in (0, 1, 4) else 0.0
            props[int(i)] = (int(t), r)
        self.sv_triggers = defaultdict(list)
        for pid, m, x, y, z in db.rows('SELECT AreaTriggerCreatePropertiesId, MapId, PosX, PosY, PosZ FROM areatrigger'):
            if int(pid) in props:
                t, r = props[int(pid)]
                self.sv_triggers[t].append((int(m), float(x), float(y), float(z), r))
        # SmartAI quest credit (action 33 KILLEDMONSTER on a creature's own script) -> creatures that give it
        self.sai_credit = defaultdict(set)
        for e, v in db.rows('SELECT entryorguid, action_param1 FROM smart_scripts WHERE source_type = 0 AND action_type = 33 '
                            'AND entryorguid > 0 AND action_param1 > 0'):
            self.sai_credit[int(v)].add(int(e))
        # spell target conditions (CONDITION_SOURCE_TYPE_SPELL / SPELL_IMPLICIT_TARGET, CONDITION_OBJECT_ENTRY_GUID on a
        # creature): spell -> creature entries
        self.spell_target = defaultdict(set)
        for sp, v in db.rows('SELECT SourceEntry, ConditionValue2 FROM conditions WHERE SourceTypeOrReferenceId IN (13, 17) '
                             'AND ConditionTypeOrReference = 31 AND ConditionValue1 = 3 AND ConditionValue2 > 0 AND NegativeCondition = 0'):
            self.spell_target[int(sp)].add(int(v))
        self.focus_objects = defaultdict(set)          # spell focus -> gameobject entries (type 8 SPELL_FOCUS)
        for e, f in db.rows('SELECT entry, Data0 FROM gameobject_template WHERE type = 8 AND Data0 > 0'):
            self.focus_objects[int(f)].add(int(e))

    def _item_index(self, rows):
        """loot rows -> item -> {loot entry: (best chance, through a reference)}"""
        out = defaultdict(dict)

        def put(item, entry, chance, ref):
            old = out[item].get(entry)
            if old is None or chance > old[0]:
                out[item][entry] = (chance, ref)

        def walk(entry, ref_id, depth, seen):
            if depth > 4 or ref_id in seen:
                return
            seen = seen | {ref_id}
            for t, i, c in self.refs.get(ref_id, ()):
                if t == 0:
                    put(i, entry, c, True)
                elif t == 1:
                    walk(entry, i, depth + 1, seen)
        for e, t, i, c in rows:
            e, t, i, c = int(e), int(t), int(i), float(c)
            if t == 0:
                put(i, e, c, False)
            elif t == 1:
                walk(e, i, 0, frozenset())
        return out

    def spawns(self, kind, entry):
        return (self.c_spawns if kind == 'c' else self.g_spawns).get(entry, [])

    def name(self, kind, entry):
        return (self.c_names if kind == 'c' else self.g_names).get(entry, '?')


def item_sources(w, item):
    """-> ([(kind, entry)], how) or ([], why)"""
    stats = dict(entries=0, best=0.0, grouped=False)

    def chosen(table, store, kind):
        hits = w.loot[table].get(item, {})
        direct = {e: c for e, (c, ref) in hits.items() if not ref}
        use = direct or {e: c for e, (c, ref) in hits.items()}
        if not use:
            return []
        stats['entries'] += len(use)
        best = max(use.values())
        stats['best'] = max(stats['best'], best)
        stats['grouped'] |= any(c <= 0 for c in use.values())     # chance 0: equal chance inside a loot group
        ents = set()
        for e, c in use.items():
            if best <= 0 or c <= 0 or c >= best * CHANCE_SHARE:
                ents |= {(kind, x) for x in store.get(e, ())}
        return sorted(ents)
    skinned = len(w.loot['skinning'].get(item, {})) + len(w.loot['pickpocketing'].get(item, {}))
    if skinned > MAX_SOURCES:
        # a material skinned / pickpocketed from very many creature kinds (Thick Leather): its few ordinary drops
        # are incidental, no place on the map
        return [], 'world skinning/pickpocket material (%d loot tables)' % skinned
    main = [s for s in chosen('creature', w.c_loot, 'c') + chosen('gameobject', w.g_loot, 'g') if w.spawns(*s)]
    if len(main) > MAX_SOURCES or stats['entries'] > MAX_SOURCES:
        return [], 'world drop (%d loot tables, %d spawned creature/object kinds)' % (stats['entries'], len(main))
    if main and not stats['grouped'] and stats['best'] < MIN_CHANCE:
        return [], 'rare drop (best chance %.2f %%)' % stats['best']
    if main:
        return main, 'loot'
    extra = [s for s in chosen('skinning', w.c_skin, 'c') + chosen('pickpocketing', w.c_pick, 'c') if w.spawns(*s)]
    if extra and len(extra) <= MAX_SOURCES:
        return extra, 'skinning/pickpocket loot'
    containers = sorted(w.loot['item'].get(item, {}))
    for cont in containers:
        got, how = item_sources_flat(w, cont)
        if got:
            return got, 'container item %d (%s)' % (cont, how)
    vend = [('c', e) for e in sorted(w.vendors.get(item, ())) if w.c_spawns.get(e)]
    if vend and len(vend) <= MAX_SOURCES:
        return vend, 'vendor'
    return [], 'no spawned loot source, container or vendor'


def item_sources_flat(w, item):
    """creature / object loot only (for container items)"""
    hits = [(k, e) for table, store, k in (('creature', w.c_loot, 'c'), ('gameobject', w.g_loot, 'g'))
            for le in w.loot[table].get(item, {}) for e in store.get(le, ()) if w.spawns(k, e)]
    hits = sorted(set(hits))
    return (hits, 'loot') if 0 < len(hits) <= MAX_SOURCES else ([], '')


class UiMaps:
    """UiMapID of a world position, through tools/forever_data Core.ui_pos (UiMapAssignment by terrain area)"""

    def __init__(self, repo, data_dir):
        sys.path.insert(0, os.path.join(repo, 'tools', 'forever_data'))
        import check
        core = check.Core.__new__(check.Core)
        core.warnings, core._db2, core.data_dir = [], {}, data_dir
        self.core = core
        self.ui = core.db2('UiMap') or {}
        self.at = core.db2('AreaTrigger') or {}
        # client spells: kill credit -> spells that give it (KILL_CREDIT 90 / KILL_CREDIT2 134), item -> spells that create
        # it (CREATE_ITEM 24), spell -> required spell focus (SpellCastingRequirements)
        self.credit_spells, self.create_spells = defaultdict(set), defaultdict(set)
        for e in (core.db2('SpellEffect') or {}).values():
            if e['Effect'] in (90, 134) and e['EffectMiscValue1'] > 0:
                self.credit_spells[e['EffectMiscValue1']].add(e['SpellID'])
            elif e['Effect'] == 24 and e['EffectItemType'] > 0:
                self.create_spells[e['EffectItemType']].add(e['SpellID'])
        self.focus = {r['SpellID']: r['RequiresSpellFocus'] for r in (core.db2('SpellCastingRequirements') or {}).values()
                      if r['RequiresSpellFocus']}
        self.assign_maps = defaultdict(set)
        self.any_assign = defaultdict(list)            # map -> assignments of any UiMap type (battlegrounds: Type 6)
        for a in (core.db2('UiMapAssignment') or {}).values():
            self.assign_maps[a['UiMapID']].add(a['MapID'])
            m = self.ui.get(a['UiMapID']) if self.ui else None
            if m and m.get('System') == 0 and m.get('Type', 0) >= 3:
                self.any_assign[a['MapID']].append(a)
        for lst in self.any_assign.values():
            lst.sort(key=lambda a: abs((a['Region2X'] - a['Region1X']) * (a['Region2Y'] - a['Region1Y'])))
        if not self.ui:
            sys.exit('no UiMap.db2 under %s/dbc/enUS' % data_dir)
        self.cache = {}

    def at_pos(self, m, x, y):
        key = (m, int(x // 8), int(y // 8))
        if key not in self.cache:
            r = self.core.ui_pos(m, x, y)       # zone / dungeon maps (Type 3/4)
            if not r:                            # else a battleground map (Type 6) whose region holds the position
                r = next(((a['UiMapID'],) for a in self.any_assign.get(m, ())
                          if a['Region1X'] <= x <= a['Region2X'] and a['Region1Y'] <= y <= a['Region2Y']), None)
            self.cache[key] = r[0] if r else None
        return self.cache[key]

    def of_cluster(self, m, pts):
        step = max(1, len(pts) // 40)
        votes = Counter(self.at_pos(m, p[0], p[1]) for p in pts[::step])
        votes.pop(None, None)
        return votes.most_common(1)[0][0] if votes else None


# ------------------------------------------------------------------------------------------------ generator
def build(w, ui, qids, log):
    """-> {quest: [blob dict(blob, idx, objindex, objid, objectid, map, ui, flags, z, poly)]}"""
    out = {}
    for qid in sorted(qids):
        if qid in w.poi_present:
            continue
        if qid in w.points_present:
            log['skip_quest'].append((qid, 'has quest_poi_points rows without quest_poi'))
            continue
        blobs = []
        centres = []
        for o in w.objectives.get(qid, []):
            t, obj = o['type'], o['obj']
            positions, why, targets = [], '', []
            if t in (0, 3):
                ents = [obj] + sorted(w.credit_of.get(obj, ()))
                targets = [('c', e) for e in ents if w.c_spawns.get(e)]
                why = 'creature %d and its kill credit creatures not spawned' % obj
                if not targets:
                    # credit given by a script or a spell: the creatures whose SmartAI gives it, or the creatures a
                    # spell with this KILL_CREDIT effect must target (conditions)
                    via = set(w.sai_credit.get(obj, ()))
                    for sp in ui.credit_spells.get(obj, ()):
                        via |= w.spell_target.get(sp, set())
                    targets = [('c', e) for e in sorted(via) if w.c_spawns.get(e)]
                    if targets:
                        log['item_how']['credit target (SmartAI / spell condition)'] += 1
                        o['via'] = 'credit from ' + ', '.join('%d %s' % (e, w.name('c', e)) for k, e in targets)
            elif t == 1:
                if obj == w.start_item.get(qid):
                    log['skip_obj'].append((qid, o, 'the quest hands the item out itself (StartItem)'))
                    continue
                targets, why = item_sources(w, obj)
                if not targets:
                    # made by a spell that needs a spell focus object with few spawns (a spout, an altar): that object
                    foc = [('g', e) for sp in sorted(ui.create_spells.get(obj, ())) if ui.focus.get(sp)
                           for e in sorted(w.focus_objects.get(ui.focus[sp], ())) if w.g_spawns.get(e)]
                    if foc and sum(len(w.spawns(*f)) for f in foc) <= MAX_FOCUS_SPAWNS:
                        targets, why = foc, 'spell focus object'
                        o['via'] = 'made at ' + ', '.join('%d %s' % (e, w.name('g', e)) for k, e in foc)
                if targets:
                    log['item_how'][why.split(' (')[0]] += 1
            elif t == 2:
                targets = [('g', obj)] if w.g_spawns.get(obj) else []
                why = 'gameobject %d not spawned' % obj
            elif t in (10, 19, 20):
                trig = sorted(w.involved.get(qid, ())) if obj == -1 else [obj]
                shapes = [(i, ui.at[i]) for i in trig if i in ui.at]
                # server-side triggers (areatrigger spawns), when the client does not have the id
                for i in trig:
                    if i in ui.at:
                        continue
                    for m, x, y, z, r in w.sv_triggers.get(i, ()):
                        shapes.append((i, dict(ContinentID=m, PosX=x, PosY=y, PosZ=z, Radius=r, ShapeType=0, BoxLength=0)))
                        o['via'] = 'server-side area trigger %d' % i
                for i, a in shapes:
                    m, x, y, z = int(a['ContinentID']), a['PosX'], a['PosY'], a['PosZ']
                    poly = trigger_polygon(a)
                    u = ui.at_pos(m, x, y)
                    if u is None:
                        log['skip_obj'].append((qid, o, 'trigger %d: no UiMap at its position (map %d)' % (i, m)))
                        continue
                    blobs.append(dict(o=o, map=m, ui=u, z=int(round(z)), poly=poly, n=1))
                    centres.append((m, x, y))
                if not shapes:
                    log['skip_obj'].append((qid, o, 'area trigger %s not in the client AreaTrigger.db2 nor spawned server-side' % (
                        'of areatrigger_involvedrelation' if obj == -1 else obj)))
                continue
            else:
                log['skip_obj'].append((qid, o, '%s objective: no place on the map' % TYPE_NAMES.get(t, 'type %d' % t)))
                continue
            for k, e in targets:
                positions += w.spawns(k, e)
            if not positions:
                log['skip_obj'].append((qid, o, why or 'no spawned target'))
                continue
            n_ok = 0
            for m, pts in clusters_of(positions):
                u = ui.of_cluster(m, pts)
                if u is None:
                    log['skip_blob'].append((qid, o, 'map %d near (%d, %d): no UiMap' % (m, pts[0][0], pts[0][1])))
                    continue
                blobs.append(dict(o=o, map=m, ui=u, z=int(round(sum(p[2] for p in pts) / len(pts))), poly=area_polygon(pts),
                                  n=len(pts)))
                centres.append((m, sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)))
                n_ok += 1
            if not n_ok:
                log['skip_obj'].append((qid, o, 'all spawn areas lie on maps without a UiMap'))
        turn = turn_in(w, ui, qid, centres, log)
        if not blobs and not turn:
            log['skip_quest'].append((qid, 'no objective area and no spawned ender with a UiMap'))
            continue
        rows = []
        idx = 0
        if turn:
            turn.update(blob=0, idx=0)
            rows.append(turn)
            idx = 1
        per_obj = Counter()
        for b in blobs:
            b.update(blob=per_obj[b['o']['id']], idx=idx)
            per_obj[b['o']['id']] += 1
            idx += 1
            rows.append(b)
        out[qid] = rows
    return out


def trigger_polygon(a):
    x, y = a['PosX'], a['PosY']
    if a.get('ShapeType') == 1 or (a.get('BoxLength') or 0) > 0:       # box
        hl, hw = (a.get('BoxLength') or 0) / 2 + 5, (a.get('BoxWidth') or 0) / 2 + 5
        yaw = a.get('BoxYaw') or 0.0
        c, s = math.cos(yaw), math.sin(yaw)
        pts = [(x + c * dx - s * dy, y + s * dx + c * dy) for dx, dy in ((hl, hw), (-hl, hw), (-hl, -hw), (hl, -hw))]
    else:
        pts = octagon(x, y, max(a.get('Radius') or 0, 10) + 5)
    return convex_hull([(int(round(px)), int(round(py))) for px, py in pts])


def turn_in(w, ui, qid, centres, log):
    spots = [(k, e, s) for k, e in w.enders.get(qid, []) for s in w.spawns(k, e)]
    if not spots:
        log['no_turnin'].append(qid)
        return None
    ref = centres or [(s[0], s[1], s[2]) for k, e in w.starters.get(qid, []) for s in w.spawns(k, e)]

    def score(spot):
        m, x, y = spot[2][0], spot[2][1], spot[2][2]
        same = [math.hypot(x - cx, y - cy) for cm, cx, cy in ref if cm == m]
        return (0, min(same)) if same else (1, 0.0)
    k, e, (m, x, y, z) = min(spots, key=score) if ref else spots[0]
    u = ui.at_pos(m, x, y)
    if u is None:
        log['no_turnin'].append(qid)
        return None
    return dict(o=None, map=m, ui=u, z=int(round(z)), poly=convex_hull([(int(round(px)), int(round(py)))
                                                                       for px, py in octagon(x, y, POINT_RADIUS)]),
                n=1, ender=(k, e))


def check_rows(out, ui):
    """sanity: width, UiMap exists and belongs to the blob's map, polygon has 3+ points"""
    bad = []
    for qid, rows in out.items():
        for b in rows:
            if across([(x, y, 0) for x, y in b['poly']]) > MAX_ACROSS + 2 * WIDEN + 2:
                bad.append((qid, b['idx'], 'wider than %d yd' % MAX_ACROSS))
            if b['ui'] not in ui.ui:
                bad.append((qid, b['idx'], 'UiMap %d not in UiMap.db2' % b['ui']))
            elif b['map'] not in ui.assign_maps.get(b['ui'], ()):
                bad.append((qid, b['idx'], 'UiMap %d has no assignment on map %d' % (b['ui'], b['map'])))
            if len(b['poly']) < 3:
                bad.append((qid, b['idx'], 'polygon with %d points' % len(b['poly'])))
    return bad


POI_COLS = ('QuestID', 'BlobIndex', 'Idx1', 'ObjectiveIndex', 'QuestObjectiveID', 'QuestObjectID', 'MapID', 'UiMapID',
            'Priority', 'Flags', 'WorldEffectID', 'PlayerConditionID', 'NavigationPlayerConditionID', 'SpawnTrackingID',
            'AlwaysAllowMergingBlobs', 'VerifiedBuild')
PT_COLS = ('QuestID', 'Idx1', 'Idx2', 'X', 'Y', 'Z', 'VerifiedBuild')


def poi_tuple(qid, b):
    o = b['o']
    if o is None:
        return (qid, b['blob'], b['idx'], -1, 0, 0, b['map'], b['ui'], 0, 1, 0, 0, 0, 0, 0, VERIFIED_BUILD)
    return (qid, b['blob'], b['idx'], o['index'], o['id'], o['obj'], b['map'], b['ui'], 0, 0, 0, 0, 0, 0, 0, VERIFIED_BUILD)


def header(part, parts, n_quests, n_blobs, n_points, world, data):
    cols = lambda c: ','.join('`%s`' % x for x in c)
    return '\n'.join([
        '-- Quest map markers for %d Forever quests that had objectives but no map area at all (quest_health "marker",' % n_quests,
        '-- variant matrix "teilweise / Kartenmarker"). Part %d of %d: %d areas, %d polygon points.' % (part, parts, n_blobs, n_points),
        '--',
        '-- The areas are SELF-BUILT (INFERRED from our own spawn and loot data), NOT Blizzard data: the real POI polygons only',
        '-- exist in packet sniffs and no Forever source has them. Made like 2026_11_16_16 (Testing the Wells) and 2026_11_21_53',
        '-- (Darkshore), which were accepted in game: per objective the spawns of its target (creature + KillCredit creatures;',
        '-- item: creatures / objects whose loot holds it, reference loot resolved, none for world drops (more than %d loot' % MAX_SOURCES,
        '-- tables) or rare drops (below %d %%), else skinning / pickpocket / container item / vendor; gameobject; client area' % MIN_CHANCE,
        '-- trigger), clustered per map (single linkage %d yd, at most %d areas per objective,' % (LINK, MAX_BLOBS),
        '-- none wider than %d yd), each the convex hull widened by %d yd (octagon of %d yd round a single spawn); the turn-in' % (MAX_ACROSS, WIDEN, POINT_RADIUS),
        '-- (ObjectiveIndex -1, Flags 1) an octagon round the ender spawn nearest to the objective areas. UiMapID from the client',
        '-- UiMapAssignment by terrain area, MapID from the spawns, Z the average spawn height.',
        '-- Sources: world tables quest_objectives, quest_template, creature, gameobject, creature_template (KillCredit),',
        '-- creature_template_difficulty, gameobject_template, creature/gameobject/reference/skinning/pickpocketing/item_loot_template,',
        '-- npc_vendor, creature_questender, gameobject_questender, creature_queststarter, areatrigger_involvedrelation (%s);' % world,
        '-- client UiMap.db2, UiMapAssignment.db2, AreaTable.db2, AreaTrigger.db2 and maps/*.map (%s).' % data,
        '-- Generator: tools/quest_poi_gen/quest_poi_gen.py version %s. VerifiedBuild %d.' % (VERSION, VERIFIED_BUILD),
        '--',
        '-- Guarded per quest: rows only go in for a quest that has no quest_poi row (points: and no quest_poi_points row), so a',
        '-- later real sniff wins and running this again is a no-op. Applied through one mysql session (temporary tables).',
        '',
        'DROP TEMPORARY TABLE IF EXISTS `tmp_quest_poi_inferred`;',
        'DROP TEMPORARY TABLE IF EXISTS `tmp_quest_poi_points_inferred`;',
        'CREATE TEMPORARY TABLE `tmp_quest_poi_inferred` LIKE `quest_poi`;',
        'CREATE TEMPORARY TABLE `tmp_quest_poi_points_inferred` LIKE `quest_poi_points`;',
        '', '']), cols


def footer(cols):
    return '\n'.join([
        '',
        '-- points first: only for quests without any quest_poi or quest_poi_points row',
        'INSERT INTO `quest_poi_points` (%s)' % cols(PT_COLS),
        'SELECT %s FROM `tmp_quest_poi_points_inferred` `t`' % ','.join('`t`.`%s`' % c for c in PT_COLS),
        'WHERE NOT EXISTS (SELECT 1 FROM `quest_poi` `p` WHERE `p`.`QuestID`=`t`.`QuestID`)',
        '  AND NOT EXISTS (SELECT 1 FROM `quest_poi_points` `x` WHERE `x`.`QuestID`=`t`.`QuestID`);',
        '-- then the areas: only for quests without any quest_poi row',
        'INSERT INTO `quest_poi` (%s)' % cols(POI_COLS),
        'SELECT %s FROM `tmp_quest_poi_inferred` `t`' % ','.join('`t`.`%s`' % c for c in POI_COLS),
        'WHERE NOT EXISTS (SELECT 1 FROM `quest_poi` `p` WHERE `p`.`QuestID`=`t`.`QuestID`);',
        '',
        'DROP TEMPORARY TABLE `tmp_quest_poi_inferred`;',
        'DROP TEMPORARY TABLE `tmp_quest_poi_points_inferred`;',
        ''])


def values_sql(table, cols, tuples, per=400):
    out = []
    for i in range(0, len(tuples), per):
        chunk = tuples[i:i + per]
        out.append('INSERT INTO `%s` (%s) VALUES\n%s;\n' % (table, ','.join('`%s`' % c for c in cols),
                                                         ',\n'.join('(' + ','.join(map(str, t)) + ')' for t in chunk)))
    return ''.join(out)


def quest_sql(qid, rows):
    pois = [poi_tuple(qid, b) for b in rows]
    pts = [(qid, b['idx'], k, x, y, b['z'], VERIFIED_BUILD) for b in rows for k, (x, y) in enumerate(b['poly'])]
    return pois, pts


def write(out, path, max_bytes, world, data):
    """one file, or <path>_61, _62 ... style parts when bigger than max_bytes; -> [paths]"""
    quests = sorted(out)
    bodies = []
    for qid in quests:
        pois, pts = quest_sql(qid, out[qid])
        bodies.append((qid, pois, pts, sum(len(str(t)) + 2 for t in pois + pts)))
    parts, cur, size = [], [], 0
    for b in bodies:
        if cur and size + b[3] > max_bytes - 8000:
            parts.append(cur)
            cur, size = [], 0
        cur.append(b)
        size += b[3]
    if cur:
        parts.append(cur)
    base, ext = os.path.splitext(path)
    stem, num = base.rsplit('_', 1)[0], None
    try:   # 2026_11_29_00_world_x -> the file number is the 4th field
        head = os.path.basename(base).split('_')
        num = int(head[3])
    except (ValueError, IndexError):
        num = None
    paths = []
    for n, part in enumerate(parts):
        if n == 0 or num is None:
            p = path if n == 0 else '%s_part%d%s' % (base, n + 1, ext)
        else:
            head = os.path.basename(base).split('_')
            head[3] = '%02d' % (num + n)
            p = os.path.join(os.path.dirname(path), '_'.join(head) + ext)
        pois = [t for b in part for t in b[1]]
        pts = [t for b in part for t in b[2]]
        text, cols = header(n + 1, len(parts), len(part), len(pois), len(pts), world, data)
        text += '-- quests: %s\n\n' % ' '.join(str(b[0]) for b in part)
        text += values_sql('tmp_quest_poi_inferred', POI_COLS, pois)
        text += values_sql('tmp_quest_poi_points_inferred', PT_COLS, pts)
        text += footer(cols)
        tmp = p + '.tmp'
        with open(tmp, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write(text)
        os.replace(tmp, p)
        paths.append(p)
    return paths


def write_replace(out, path, w, world, data, note):
    """--replace: one file that DELETEs the quests' quest_poi / quest_poi_points rows and INSERTs the new ones (for a
    named set of quests, e.g. ones added in one batch); -> [path]"""
    quests = sorted(out)
    pois = [t for q in quests for t in quest_sql(q, out[q])[0]]
    pts = [t for q in quests for t in quest_sql(q, out[q])[1]]
    ids = ','.join(map(str, quests))
    lines = [
        '-- Quest map markers (quest_poi / quest_poi_points) for %d Forever quests without any map area: %d areas, %d points.'
        % (len(quests), len(pois), len(pts))]
    lines += ['-- ' + x for x in note]
    lines += [
        '--',
        '-- INFERRED: every area is SELF-BUILT from our own world data, NOT Blizzard data (the real POI polygons only exist in',
        '-- packet sniffs; the client QuestPOIBlob.db2 / QuestPOIPoint.db2 has none of these quests). Method as in',
        '-- 2026_11_29_00: per objective the spawns of its target (creature + KillCredit creatures; item: creatures / objects',
        '-- whose loot holds it, else skinning / pickpocket / container / vendor; gameobject; area trigger), clustered per map',
        '-- (single linkage %d yd, at most %d areas per objective), each the convex hull widened by %d yd, an octagon of %d yd'
        % (LINK, MAX_BLOBS, WIDEN, POINT_RADIUS),
        '-- round a single spawn; area triggers an octagon of their radius + 5 yd (at least 15 yd). Fallbacks new in version 1.1:',
        '-- server-side area triggers (areatrigger spawns + areatrigger_create_properties), the creatures whose SmartAI or whose',
        '-- KILL_CREDIT spell condition gives a never-spawned credit creature, the spell focus object (at most %d spawns) of the'
        % MAX_FOCUS_SPAWNS,
        '-- spell that makes an item. Turn-in: ObjectiveIndex -1, Flags 1, octagon round the ender spawn nearest to the',
        '-- objective areas. UiMapID from the client UiMapAssignment by terrain area, Z the average spawn height.',
        '-- Sources: world tables of %s (quest_objectives, quest_template, creature, gameobject, creature_template,' % world,
        '-- creature_template_difficulty, gameobject_template, *_loot_template, npc_vendor, creature/gameobject_questender,',
        '-- areatrigger, areatrigger_create_properties, smart_scripts, conditions); client UiMap.db2, UiMapAssignment.db2,',
        '-- AreaTable.db2, AreaTrigger.db2, SpellEffect.db2, SpellCastingRequirements.db2 and maps/*.map (%s).' % data,
        '-- Generator: tools/quest_poi_gen/quest_poi_gen.py version %s --replace. VerifiedBuild %d.' % (VERSION, VERIFIED_BUILD),
        '-- Safe to run again: DELETE by QuestID, then INSERT.',
        '--',
        '-- Per quest (Idx1 0 = turn-in when present, then the objective areas in objective order):']
    for q in quests:
        parts = []
        for b in out[q]:
            if b['o'] is None:
                k, e = b['ender']
                parts.append('turn-in %s %d %s' % ('npc' if k == 'c' else 'object', e, w.name(k, e)))
        objs = Counter(b['o']['id'] for b in out[q] if b['o'] is not None)
        for o in w.objectives.get(q, []):
            if objs.get(o['id']):
                parts.append('obj %d (%s %d) %d area%s%s' % (o['index'], TYPE_NAMES.get(o['type'], o['type']), o['obj'],
                                                           objs[o['id']], 's' if objs[o['id']] > 1 else '',
                                                           ' (%s)' % o['via'] if o.get('via') else ''))
        lines.append('--   %d %s: %s' % (q, w.title.get(q, '?'), '; '.join(parts)))
    lines += ['',
              'DELETE FROM `quest_poi_points` WHERE `QuestID` IN (%s);' % ids,
              'DELETE FROM `quest_poi` WHERE `QuestID` IN (%s);' % ids, '']
    text = '\n'.join(lines) + '\n'
    text += values_sql('quest_poi', POI_COLS, pois)
    text += values_sql('quest_poi_points', PT_COLS, pts)
    tmp = path + '.tmp'
    with open(tmp, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(text)
    os.replace(tmp, path)
    return [path]


def report(path, out, log, w, bad, startable, n_markers):
    lines = ['# quest_poi_gen report', '',
             '%d startable quests checked by quest_health, %d marker findings, %d quests got inferred areas.' % (
                 startable, n_markers, len(out)), '']
    n_turn = sum(1 for r in out.values() if r and r[0]['o'] is None)
    n_obj = sum(1 for r in out.values() for b in r if b['o'] is not None)
    lines += ['- quests with a turn-in area: %d; objective areas: %d' % (n_turn, n_obj),
              '- quests with only the turn-in area (no objective area could be built): %d' % sum(
                  1 for r in out.values() if all(b['o'] is None for b in r)),
              '- item objectives placed by: %s' % ', '.join('%s %d' % kv for kv in log['item_how'].most_common()),
              '- sanity problems: %d' % len(bad), '']
    for q, i, why in bad:
        lines.append('  - %d blob %d: %s' % (q, i, why))
    lines += ['', '## Quests left without any area (%d)' % len(log['skip_quest']), '']
    for q, why in log['skip_quest']:
        lines.append('- %d %s: %s' % (q, w.title.get(q, '?'), why))
    lines += ['', '## Quests without a turn-in area (%d)' % len(log['no_turnin']), '',
              ' '.join(str(q) for q in sorted(set(log['no_turnin']))), '',
              '## Objectives without an area (%d)' % len(log['skip_obj']), '']
    why_count = Counter(re.sub(r'\(.*?\)|-?\d+', '', why).split(':')[0].strip() for q, o, why in log['skip_obj'])
    lines.append('By reason: ' + ', '.join('%s %d' % kv for kv in why_count.most_common()))
    lines.append('')
    for q, o, why in log['skip_obj']:
        lines.append('- %d obj %d (%s %d, "%s"): %s' % (q, o['id'], TYPE_NAMES.get(o['type'], o['type']), o['obj'],
                                                       (o['desc'] or '').replace('|', '/'), why))
    lines += ['', '## Areas without a UiMap (%d)' % len(log['skip_blob']), '']
    for q, o, why in log['skip_blob']:
        lines.append('- %d obj %d: %s' % (q, o['id'], why))
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(lines) + '\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--repo', default='.')
    ap.add_argument('--world', required=True)
    ap.add_argument('--data', required=True, help='server data folder with dbc/enUS and maps (DataDir)')
    ap.add_argument('--mysql', default='mysql')
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=3306)
    ap.add_argument('--socket')
    ap.add_argument('--user', default='trinity')
    ap.add_argument('--password', default=None)
    ap.add_argument('--out', required=True)
    ap.add_argument('--report')
    ap.add_argument('--max-bytes', type=int, default=5000000)
    ap.add_argument('--quests', help='comma list: only these quests (still only quest_health marker findings)')
    ap.add_argument('--also', help='comma list: also these quests (e.g. without objectives: turn-in area only)')
    ap.add_argument('--replace', action='store_true', help='one file: DELETE the quests\' rows by QuestID, then INSERT')
    ap.add_argument('--note', action='append', default=[], help='--replace: extra header comment line (repeatable)')
    a = ap.parse_args()
    repo = os.path.abspath(a.repo)
    sys.path.insert(0, os.path.join(repo, 'tools', 'quest_health'))
    import quest_health
    db = quest_health.Db(a)
    db2 = os.path.join(a.data, 'dbc', 'enUS')
    res = quest_health.sweep(db, repo, db2)
    markers = {f[1] for f in res['findings'] if f[4] == 'marker'}
    if a.quests:
        markers &= {int(x) for x in a.quests.split(',')}
    if a.also:
        # quests without objectives (talk-to / delivery): quest_health does not report them, they get only the turn-in
        markers |= {int(x) for x in a.also.split(',')}
    w = World(db, markers)
    ui = UiMaps(repo, a.data)
    log = dict(skip_quest=[], skip_obj=[], skip_blob=[], no_turnin=[], item_how=Counter())
    out = build(w, ui, markers, log)
    bad = check_rows(out, ui)
    bad_q = {q for q, i, why in bad}
    for q in bad_q:
        log['skip_quest'].append((q, 'failed the sanity check: ' + '; '.join(why for qq, i, why in bad if qq == q)))
        del out[q]
    if a.replace:
        paths = write_replace(out, a.out, w, a.world, 'client data folder dbc/enUS', a.note)
    else:
        paths = write(out, a.out, a.max_bytes, a.world, 'client data folder dbc/enUS')
    if a.report:
        report(a.report, out, log, w, bad, res['startable'], len(markers))
    print('%d marker quests, %d with areas (%d areas), %d left without; sanity problems %d -> %s' % (
        len(markers), len(out), sum(len(r) for r in out.values()), len(markers) - len(out), len(bad), ', '.join(paths)))


if __name__ == '__main__':
    main()
