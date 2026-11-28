#!/usr/bin/env python3
"""Test of the lookup sources tools/forever_data/questiedb_source.py (QuestieDB Lua parser, field keys from the meta
files, enum symbols, layers, deDE l10n) and warcraftdb_source.py (record normalisation) on tiny self-made fixtures.
No network, database, client or real download is used.
Run: python3 -I tools/forever_data/test_questiedb.py   (exit 0 = all passed)."""
import json
import os
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import check  # noqa: E402
import lualite  # noqa: E402
import questiedb_source as qs  # noqa: E402
import warcraftdb_source as ws  # noqa: E402

COMMIT = 'a' * 40

ENUM_EXPANSIONS = """local _, LibQuestieDB = ...
local constants = LibQuestieDB.Enum
constants.raceMaskById = {
  [1] = 1, -- HUMAN
  [2] = 2, -- ORC
  [4] = 8, -- NIGHT_ELF
  [95] = 4294967296, -- SKYBORNE_ALLIANCE
}
local raceMaskById = constants.raceMaskById
local classicHorde = raceMaskById[2]
constants.byExpansion = {
  Classic = {
    classKeys = { NONE = 0, WARRIOR = 1, PALADIN = 2 },
  },
  Forever = {
    raceKeys = {
      NONE = 0,
      HUMAN = raceMaskById[1],
      NIGHT_ELF = raceMaskById[4],
      SKYBORNE_ALLIANCE = raceMaskById[95],
      ALL_HORDE = classicHorde,
    },
  },
}
"""
ENUM_ZONES = """local _, LibQuestieDB = ...
local constants = LibQuestieDB.Enum
constants.zoneIDs = {
  ELWYNN_FOREST = 12, -- a comment
  DUROTAR = 14,
}
"""
ENUM_EMPTY = 'local _, LibQuestieDB = ...\n'
QUEST_META = """local meta = {
  entity = 'Quest',
  keys = {
    -- Localized quest name.
    ['name'] = 1,
    ['startedBy'] = 2,
    ['finishedBy'] = 3,
    ['requiredLevel'] = 4,
    ['questLevel'] = 5,
    ['requiredRaces'] = 6,
    ['requiredClasses'] = 7,
    ['objectivesText'] = 8,
    ['objectives'] = 10,
    ['zoneOrSort'] = 17,
    ['nextQuestInChain'] = 22,
  },
}
"""
NPC_META = """local meta = {
  keys = {
    ['name'] = 1,
    ['minLevel'] = 4,
    ['maxLevel'] = 5,
    ['rank'] = 6,
    ['questStarts'] = 10,
    ['questEnds'] = 11,
    ['subName'] = 14,
  },
}
"""
OBJECT_META = "local meta = { keys = { ['name'] = 1, ['questStarts'] = 2 } }\n"
QUEST_TRACE = """---@class ForeverQuestTraces
-- Source trace files: 10
-- Sessions aggregated: 20
-- Generated at: 2026-11-27T17:13:27.295Z
function ForeverQuestTraces:Load()
    local questKeys = QuestieDB.questKeys

    return {
        [461] = {
            [questKeys.startedBy_add] = {nil,{556683}},
        },
        [97185] = {
            [questKeys.name] = "Justice and Retribution",
            [questKeys.questLevel] = 60,
            [questKeys.startedBy_add] = {{246378}},
            [questKeys.objectives] = {nil,nil,{{18792},{276783}}},
            [questKeys.nextQuestInChain] = 0,
        },
    }
end
"""
QUEST_RELATIONS = """function ForeverQuestRelationTraces:Load()
    local questKeys = QuestieDB.questKeys
    return {
        [97185] = {
            [questKeys.finishedBy] = {{246379}},
        },
    }
end
"""
QUEST_GENERATED = """-- Generated delta-base.
function ForeverBaseQuest:Load()
    local questKeys = QuestieDB.questKeys
    local raceIDs = QuestieDB.raceKeys
    local zoneIDs = ZoneDB.zoneIDs
    return {
        [272] = { -- Trial of the Sea Lion : https://wowhead.com/forever/quest=272/trial-of-the-sea-lion
            [questKeys.requiredRaces] = raceIDs.NIGHT_ELF + raceIDs.SKYBORNE_ALLIANCE,
            [questKeys.zoneOrSort] = zoneIDs.ELWYNN_FOREST,
        },
        [97185] = { -- Justice : https://wowhead.com/forever/quest=97185
            [questKeys.requiredLevel] = 60,
            [questKeys.requiredRaces] = raceIDs.ALL_HORDE,
            [questKeys.requiredClasses] = classIDs.NOT_A_CLASS, -- unresolved: kept as a symbol
        },
    }
end
"""
NPC_TRACE = """function ForeverNpcTraces:Load()
    local npcKeys = QuestieDB.npcKeys
    return {
        [217300] = {
            [npcKeys.name] = "Skonk",
            [npcKeys.minLevel] = 40,
            [npcKeys.maxLevel] = 40,
            [npcKeys.questStarts] = {79677,79678},
            [npcKeys.questEnds] = {79624,79677,79678},
            [npcKeys.subName] = "Amateur Chef",
        },
    }
end
"""
NPC_GENERATED = """function ForeverBaseNpc:Load()
    local npcKeys = QuestieDB.npcKeys
    return {
        [217300] = { [npcKeys.rank] = 1, },
    }
end
"""
OBJECT_EMPTY = """function X:Load()
    return {
    }
end
"""
QUEST_DE = """if GetLocale() ~= "deDE" then
    return
end
l10n.questLookup["deDE"] = loadstring([[return {
[97185] = {"Gerechtigkeit und Vergeltung",{"Bringt 10 Stück.","Zweite Zeile."},nil},
[461] = {"Nur Titel",nil},
}]])
"""
NPC_DE = """l10n.npcNameLookup["deDE"] = loadstring([[return {
[217300] = {"Skonk","Amateurkoch"},
[6] = {"Koboldgezücht",nil},
}]])
"""
OBJECT_DE = 'l10n.objectLookup["deDE"] = loadstring([[return {\n[1] = "Kiste",\n}]])\n'


def make_tree(root):
    d = os.path.join(root, COMMIT)
    files = {qs.LAYER_FILES[('quest', 'trace')]: QUEST_TRACE, qs.LAYER_FILES[('quest', 'relations')]: QUEST_RELATIONS,
             qs.LAYER_FILES[('quest', 'generated')]: QUEST_GENERATED, qs.LAYER_FILES[('npc', 'trace')]: NPC_TRACE,
             qs.LAYER_FILES[('npc', 'generated')]: NPC_GENERATED, qs.LAYER_FILES[('object', 'trace')]: OBJECT_EMPTY,
             qs.LAYER_FILES[('object', 'generated')]: OBJECT_EMPTY, qs.DE_FILES['quest']: QUEST_DE,
             qs.DE_FILES['npc']: NPC_DE, qs.DE_FILES['object']: OBJECT_DE, qs.META_FILES['quest']: QUEST_META,
             qs.META_FILES['npc']: NPC_META, qs.META_FILES['object']: OBJECT_META}
    for f in qs.ENUM_FILES:
        files[f] = ENUM_EXPANSIONS if f.endswith('expansions.lua') else ENUM_ZONES if f.endswith('zones.lua') \
            else ENUM_EMPTY
    for rel, text in files.items():
        p = os.path.join(d, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8') as fh:
            fh.write(text)
    with open(os.path.join(d, '.complete'), 'w', encoding='utf-8') as fh:
        json.dump({'commit': COMMIT, 'downloaded': 'test'}, fh)
    with open(os.path.join(root, 'current'), 'w', encoding='utf-8') as fh:
        fh.write(COMMIT)


class Parser(unittest.TestCase):
    def test_meta_keys(self):
        self.assertEqual(qs.meta_keys(QUEST_META)['questLevel'], 5)

    def test_enum_env(self):
        env = qs.enum_env([ENUM_EXPANSIONS, ENUM_ZONES])
        self.assertEqual(env['raceIDs']['SKYBORNE_ALLIANCE'], 4294967296)
        self.assertEqual(env['raceIDs']['ALL_HORDE'], 2)
        self.assertEqual(env['zoneIDs']['ELWYNN_FOREST'], 12)
        self.assertEqual(env['classIDs']['PALADIN'], 2)   # Classic class keys as fallback

    def test_module_symbols_sums_comments(self):
        env = qs.enum_env([ENUM_EXPANSIONS, ENUM_ZONES])
        unresolved = {}
        tab = qs.parse_module(QUEST_GENERATED, env, unresolved)
        self.assertEqual(tab[272]['requiredRaces'], 8 + 4294967296)
        self.assertEqual(tab[272]['zoneOrSort'], 12)
        self.assertIsInstance(tab[97185]['requiredClasses'], qs.Symbol)
        self.assertEqual(unresolved, {'classIDs.NOT_A_CLASS': 1})

    def test_nil_holes_and_add(self):
        tab = qs.parse_module(QUEST_TRACE, {}, {})
        self.assertEqual(tab[461]['startedBy_add'], [None, [556683]])
        keys = qs.meta_keys(QUEST_META)
        warn = set()
        e = qs.norm_entry('quest', tab[461], keys, warn)
        self.assertEqual(e['starts'], ['o556683'])
        self.assertEqual(e['_ops'], {'starts': 'add'})
        e = qs.norm_entry('quest', tab[97185], keys, warn)
        self.assertEqual(e['objectives']['refs'], ['i18792', 'i276783'])
        self.assertEqual(e['level'], 60)
        self.assertEqual(warn, set())

    def test_no_code_executed(self):
        with self.assertRaises(lualite.LuaDataError):
            qs.parse_module('function X:Load() return { [1] = os.exit(1) } end', {}, {})

    def test_l10n(self):
        tab = qs.parse_l10n(QUEST_DE)
        self.assertEqual(tab[97185][0], 'Gerechtigkeit und Vergeltung')
        self.assertEqual(qs.parse_l10n(OBJECT_DE)[1], 'Kiste')


class Store(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        make_tree(os.path.join(cls.tmp.name, 'qdb'))
        cls.q = qs.load(os.path.join(cls.tmp.name, 'qdb'), cache_dir=os.path.join(cls.tmp.name, 'cache'))
        cls.q.data()

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_layers_and_provenance(self):
        r = self.q.record('quest', 97185)
        self.assertEqual(r['use'], 'lookup')
        self.assertEqual(sorted(r['layers']), ['generated', 'relations', 'trace'])
        self.assertEqual(r['fields']['name']['source'], 'questie_trace')
        self.assertTrue(r['fields']['name']['forever_evidence'])
        mn = r['fields']['min_level']
        self.assertEqual((mn['source'], mn['forever_evidence'], mn['derived_from']),
                         ('questie_generated', False, 'wowhead'))
        self.assertEqual(r['fields']['races_mask']['value'], 2)
        self.assertEqual(r['fields']['ends']['value'], ['n246379'])
        self.assertEqual(r['de']['name'], 'Gerechtigkeit und Vergeltung')
        self.assertEqual(self.q.ids('quest', 'trace'), [461, 97185])
        self.assertEqual(self.q.ids('quest', 'de'), [461, 97185])

    def test_cache_roundtrip(self):
        q2 = qs.load(self.q.root, cache_dir=self.q.cache_dir)
        self.assertTrue(os.path.exists(q2.cache_path()))
        self.assertEqual(q2.record('npc', 217300), self.q.record('npc', 217300))

    def test_lookups_values(self):
        lk = check.Lookups(self.q, None)
        v = lk.quest(97185)
        self.assertEqual(v['title'], {'trace': 'Justice and Retribution'})
        self.assertEqual(v['side'], {'generated': 'horde'})
        self.assertEqual(v['ends'], {'trace': ['n246379']})   # relations belong to the trace group
        self.assertNotIn('next', v)                           # 0 = no next quest
        n = lk.npc(217300, active={79677})
        self.assertEqual(n['starts_quests'], {'trace': [79677]})
        self.assertEqual(n['level'], {'trace': [40, 40]})
        self.assertEqual(n['classification'], {'generated': 'elite'})
        self.assertEqual(lk.de(97185)['de:objective'], {'trace': 'Bringt 10 Stück.\nZweite Zeile.'})

    def test_cli(self):
        import io
        from contextlib import redirect_stdout
        import forever_data
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = forever_data.main(['qdb', 'quest', '97185', '--qdb-dir', self.q.root, '--cache',
                                    self.q.cache_dir])
        self.assertEqual(rc or 0, 0)
        env = json.loads(buf.getvalue())
        self.assertEqual(env['sources']['questiedb']['use'], 'lookup')
        self.assertEqual(env['data'][0]['fields']['level']['value'], 60)


class WarcraftDB(unittest.TestCase):
    def test_normalise_quest(self):
        n = {'name': 'Justice and Retribution', 'level': 60, 'min_level': '60', 'side': 'Both',
             'objectives': [{'link_node': 'item', 'link_id': 18792, 'amount': 1},
                            {'link_node': 'npc', 'link_id': '5', 'amount': 3}],
             'rewards': {'xp': 9950, 'money': 29850, 'items': [{'id': 7, 'quantity': 2}]}}
        r = ws.normalise('quest', n)
        self.assertEqual(r['objectives'], ['i18792', 'n5'])
        self.assertEqual(r['objective_counts'], {'i18792': 1, 'n5': 3})
        self.assertEqual((r['level'], r['min_level'], r['side'], r['xp']), (60, 60, 'both', 9950))
        self.assertEqual(r['reward_items'], [{'item': 7, 'count': 2}])

    def test_normalise_npc(self):
        rc = ('<span class="npc-reaction-friendly"><img src="/i/faction-alliance.webp">Friendly</span>'
              '<span class="npc-reaction-hostile"><img src="/i/faction-horde.webp">Hostile</span>')
        r = ws.normalise('npc', {'name': 'Skonk', 'level': '38 - 40', 'title': 'Amateur &amp; Chef',
                                 'reaction': rc})
        self.assertEqual((r['level'], r['subname'], r['friendly_to']), ([38, 40], 'Amateur & Chef', 'alliance'))

    def test_record_from_store(self):
        with tempfile.TemporaryDirectory() as t:
            w = ws.WCDB(t)
            os.makedirs(os.path.join(t, 'npc'))
            body = {'data': {'name': 'Skonk', 'level': '40'}, 'tabs': [{'slug': 'starts', 'count': 2},
                                                                     {'slug': 'ends', 'count': 0}]}
            with open(w.path('npc', 217300), 'w', encoding='utf-8') as fh:
                json.dump({'status': 200, 'body': body, 'url': 'x', 'fetched': 'now'}, fh)
            with open(w.path('npc', 217300, 'starts'), 'w', encoding='utf-8') as fh:
                json.dump({'status': 200, 'body': {'rows': [{'id': 79678}, {'id': 79677}]}}, fh)
            r = w.record('npc', 217300)
            self.assertEqual((r['use'], r['licence'], r['forever_evidence']), ('lookup', ws.LICENCE, True))
            self.assertEqual(r['starts_quests'], [79677, 79678])
            self.assertEqual(r['ends_quests'], [])          # listed with count 0
            self.assertEqual(w.ids('npc'), [217300])
            lk = check.Lookups(None, w)
            self.assertEqual(lk.npc(217300)['starts_quests'], {'warcraftdb': [79677, 79678]})


if __name__ == '__main__':
    unittest.main()
