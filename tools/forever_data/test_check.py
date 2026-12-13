#!/usr/bin/env python3
"""Smoke test of tools/forever_data/check.py: verdict logic, Wilson interval, mask mappings, German text
normalisation, loot judgement and a full CLI run without database and client (--no-db --no-client) on tiny
self-made fixtures. No database, client, ForeverDB or Wowhead file is read.
Run: python3 -I tools/forever_data/test_check.py   (exit 0 = all passed)."""
import io
import json
import os
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import check  # noqa: E402
import forever_data  # noqa: E402


def run_cli(*argv):
    buf = io.StringIO()
    with redirect_stdout(buf):
        rc = forever_data.main(list(argv))
    return rc, buf.getvalue()


class Judge(unittest.TestCase):
    def test_verdicts(self):
        j = check.judge
        self.assertEqual(j(5, {'foreverdb': 5, 'wowhead': 5})[0], 'agree')
        self.assertEqual(j(5, {'foreverdb': 5, 'wowhead': None})[0], 'single_source')
        self.assertEqual(j(5, {'client': 5})[0], 'agree')   # the client alone is enough
        self.assertEqual(j(4, {'foreverdb': 5, 'wowhead': 5})[0], 'ours_differs')
        self.assertEqual(j(None, {'foreverdb': 5, 'wowhead': 5})[0], 'missing_in_ours')
        v, ev, note = j(5, {'foreverdb': 5, 'wowhead': 6})
        self.assertEqual((v, ev, note), ('sources_disagree', ['foreverdb', 'wowhead'], 'ours matches foreverdb'))
        self.assertEqual(j(None, {'foreverdb': None})[0], 'no_data')
        self.assertEqual(j(True, {'foreverdb': None, 'wowhead': None})[0], 'only_in_ours')
        self.assertEqual(j('Hogger ', {'wowhead': 'hogger'})[0], 'single_source')   # case / space insensitive

    def test_partial_lists(self):
        # ForeverDB lists are partial observations: a subset matches, a disjoint list does not
        self.assertEqual(check.judge([1, 2, 3], {'foreverdb': [2], 'wowhead': [1, 2, 3]},
                                     partial=('foreverdb',))[0], 'agree')
        self.assertEqual(check.judge([1, 2, 3], {'foreverdb': [2], 'wowhead': [1, 2, 3]})[0], 'sources_disagree')
        self.assertEqual(check.judge([1], {'foreverdb': [4]}, partial=('foreverdb',))[0], 'ours_differs')
        # a partial list equal to ours does not back the change: only wowhead is evidence, so not actionable
        v, ev, note = check.judge([2], {'foreverdb': [2], 'wowhead': [1, 2]}, partial=('foreverdb',))
        self.assertEqual((v, ev), ('ours_differs', ['wowhead']))
        self.assertIn('foreverdb', note)
        self.assertFalse(check.actionable(v, ev))
        self.assertTrue(check.eq_compatible([1, 2], [2]))
        self.assertFalse(check.eq_compatible([1, 2], [3]))

    def test_tolerance(self):
        eq = check.eq_tolerance(0.02, 10)
        self.assertTrue(eq(1000, 1015))
        self.assertFalse(eq(1000, 1100))

    def test_actionable(self):
        self.assertTrue(check.actionable('missing_in_ours', ['foreverdb', 'wowhead']))
        self.assertFalse(check.actionable('missing_in_ours', ['foreverdb']))
        self.assertTrue(check.actionable('ours_differs', ['client']))
        self.assertFalse(check.actionable('agree', ['foreverdb', 'wowhead']))
        self.assertTrue(check.actionable('de_missing_in_ours', ['wowhead'], de_text=True))
        f = check.finding('quest', 1, 'x', 'level', 'missing_in_ours', None, {'foreverdb': 5}, ['foreverdb'])
        self.assertEqual(f['status_suggestion'], 'missing')
        doc = check.re.sub(r'\[[^]]*\]', '', check.FINDING_DOC).strip('{}').replace(' ', '').replace(':', '')
        self.assertEqual(set(f), set(doc.split(',')))


class Masks(unittest.TestCase):
    def test_side(self):
        s = check.side_of_mask
        self.assertEqual(s(77), 'alliance')            # human, dwarf, night elf, gnome
        self.assertEqual(s(178), 'horde')              # orc, undead, tauren, troll
        self.assertEqual(s(2 ** 32 + 77), 'alliance')
        self.assertEqual(s(2 ** 32), 'alliance')       # side bit only (93963)
        self.assertEqual(s(2 ** 33), 'horde')
        self.assertEqual(s(0), 'both')
        self.assertEqual(s(-1), 'both')
        self.assertEqual(s(255), 'both')
        self.assertEqual(s(333), 'alliance')           # Questie 77 + 256
        self.assertIsNone(s(1 << 10))                  # no Classic race, no side bit: unmappable
        self.assertIsNone(s(None))

    def test_classes(self):
        c = check.classes_of_mask
        self.assertEqual(c(0), 'all')
        self.assertEqual(c(-1), 'all')
        self.assertEqual(c(1503), 'all')               # every Classic class
        self.assertEqual(c(2), 2)                      # paladin
        self.assertEqual(c(1 | 1024), 1025)            # warrior + druid
        self.assertEqual(c(1 | 2048), 1)               # monk bit (no Classic class) is dropped
        self.assertIsNone(c(2048))

    def test_objective_types(self):
        # quest_objectives Type 3 (TALKTO) is an npc objective like Questie's/Wowhead's, e.g. 91294 Touring the Grounds
        self.assertEqual(check.OUR_OBJ[3], 'n')
        self.assertEqual(check.OUR_OBJ[0], 'n')


class Stats(unittest.TestCase):
    def test_wilson(self):
        lo, hi = check.wilson(50, 100)
        self.assertAlmostEqual(lo, 37.53, delta=0.01)   # z = 2.5758
        self.assertAlmostEqual(hi, 62.47, delta=0.01)
        lo, hi = check.wilson(0, 200)
        self.assertEqual(lo, 0.0)
        self.assertAlmostEqual(hi, 3.21, delta=0.05)
        lo, hi = check.wilson(758, 1158)
        self.assertTrue(61 < lo < 62 and 68 < hi < 70)

    def test_loot_judge(self):
        lj = check.loot_judge
        m = lambda s, k, n: {'source': s, 'k': k, 'n': n, 'rate': 100.0 * k / n}   # noqa: E731
        self.assertEqual(lj(50.0, [m('wowhead', 500, 1000)])[0], 'single_source')
        self.assertEqual(lj(50.0, [m('wowhead', 500, 1000), m('foreverdb', 52, 100)])[0], 'agree')
        v, ev, note, sugg = lj(20.0, [m('wowhead', 500, 1000), m('foreverdb', 50, 100)])
        self.assertEqual((v, ev, sugg), ('ours_outside_interval', ['foreverdb', 'wowhead'], 50.0))
        self.assertEqual(lj(20.0, [m('wowhead', 500, 1000), m('foreverdb', 10, 100)])[0], 'sources_disagree')
        self.assertEqual(lj(None, [m('wowhead', 300, 1000)])[0], 'missing_in_ours')
        self.assertEqual(lj(None, [m('wowhead', 0, 1000)])[0], 'single_source')   # 0 measured, 0 in ours
        self.assertEqual(lj(20.0, [m('wowhead', 30, 40)])[0], 'low_samples')     # n < 50: never judged
        # the largest measurement per source counts, a second smaller one of the same source is ignored
        self.assertEqual(lj(50.0, [m('foreverdb', 500, 1000), m('foreverdb', 5, 60)])[0], 'single_source')


class TextsDe(unittest.TestCase):
    def test_norm_de(self):
        n = check.norm_de
        self.assertEqual(n('Hallo $gFreund:Freundin;, $N!'), n('Hallo <Freund/Freundin>, <Name>!'))
        self.assertEqual(n('Seid gegrüßt, $C.'), n('Seid gegrüßt, <Klasse>.'))
        self.assertEqual(n('Ein $R  hier.$B$BMehr'), n('Ein <Volk> hier.\n\nMehr'))
        self.assertNotEqual(n('Hallo Freund'), n('Hallo Freundin'))
        self.assertEqual(n('$g ein: eine ;'), '<G ein/eine>')   # not converted twice
        self.assertIsNone(n(None))
        self.assertIsNone(n('   '))

    def test_placeholder(self):
        self.assertTrue(check.PLACEHOLDER.search('[<NYI> A Blessing of Light]'))
        self.assertTrue(check.PLACEHOLDER.search('[UNUSED] x'))
        self.assertFalse(check.PLACEHOLDER.search('Eilige Flucht'))

    def test_unbracket(self):
        # de.wowhead shows untranslated strings as "[English]" (quest 96915)
        self.assertEqual(check._unbracket('[Field of Honor: Week 4]'), 'Field of Honor: Week 4')
        self.assertEqual(check._unbracket('Feld der Ehre'), 'Feld der Ehre')
        self.assertEqual(check._unbracket('[x] mehr'), '[x] mehr')


def _obj(idx, en, de=None, typ=4, oid=0, rid=None):
    return {'id': rid or 1000 + idx, 'index': idx, 'type': typ, 'object_id': oid, 'en': en, 'de': de}


def _row(text, kind=None, eid=None, name=None):
    return {'kind': kind, 'id': eid, 'name': name, 'count': None, 'provided': None, 'text': text}


class TextsDeObjectives(unittest.TestCase):
    def test_map_counts_must_match(self):
        # quest 97951: de.wowhead adds a row of its own -> unmappable, never shifted onto our objectives
        objs = [_obj(0, 'Search the hunter camp')]
        texts, why = check.map_de_objectives(objs, [_row('Suche nach dem Jägerlager (1)'), _row('Sonstiges (1)')])
        self.assertIsNone(texts)
        self.assertIn('unmappable', why)
        self.assertEqual(check.map_de_objectives(objs, None), (None, 'no de.wowhead page'))
        self.assertIsNone(check.map_de_objectives(objs, [])[0])

    def test_map_strips_suffixes(self):
        objs = [_obj(0, 'Sit near the campfire'), _obj(1, 'Totem bag', typ=1, oid=7)]
        texts, _ = check.map_de_objectives(objs, [_row('Setzt Euch an das Lagerfeuer (1)'),
                                                  _row('Totemtasche (Bereitgestellt) (1)', 'item', 7, 'Totemtasche')],
                                           {('item', 7): ('Totem bag', 'Totemtasche')})
        self.assertEqual(texts, ['Setzt Euch an das Lagerfeuer', 'Totemtasche'])

    def test_map_linked_id_must_match(self):
        objs = [_obj(0, 'Wolf slain', typ=0, oid=5)]
        texts, why = check.map_de_objectives(objs, [_row('Wolf getötet (8)', 'npc', 6, 'Wolf')])
        self.assertIsNone(texts)
        self.assertIn('links npc=6', why)
        self.assertEqual(check.map_de_objectives(objs, [_row('Wolf getötet (8)', 'npc', 5, 'Wolf')])[0],
                         ['Wolf getötet'])

    def test_map_link_only_row(self):
        # quest 90702: the page shows the linked item name, not the objective text "Object recovered"
        objs = [_obj(0, 'Object recovered', typ=1, oid=9)]
        rows = [_row('Ring des gefallenen Soldaten (1)', 'item', 9, 'Ring des gefallenen Soldaten')]
        names = {('item', 9): ("Fallen Soldier's Ring", 'Ring des gefallenen Soldaten')}
        texts, why = check.map_de_objectives(objs, rows, names)
        self.assertEqual(texts, [None])
        self.assertIn('shows only the linked item name', why[0])
        # our English text is the item name: the row is the objective text
        objs = [_obj(0, "Fallen Soldier's Ring", typ=1, oid=9)]
        self.assertEqual(check.map_de_objectives(objs, rows, names)[0], ['Ring des gefallenen Soldaten'])

    def test_findings(self):
        objs = [_obj(0, 'Sit near the campfire'), _obj(1, 'Gain the buff', 'Erhaltet den Buff'),
                _obj(2, 'Kill it', 'Tötet es'), _obj(3, 'Plain English')]
        rows = [_row('Setzt Euch ans Feuer'), _row('Erhaltet  den Buff'), _row('Tötet das'),
                _row('[Plain English]')]
        fs = check.de_objective_findings(5, 'Q', objs, rows)
        self.assertEqual([f['field'] for f in fs], ['de:objectives:%d' % i for i in range(4)])
        self.assertEqual([f['verdict'] for f in fs], ['de_objective_missing_in_ours', 'single_source',
                                                      'de_objective_differs', 'de_objective_no_source'])
        self.assertEqual([f['actionable'] for f in fs], [True, False, True, False])
        self.assertEqual(fs[0]['wowhead'], 'Setzt Euch ans Feuer')
        self.assertIn('quest_objectives_locale ID 1000', fs[0]['note'])
        self.assertEqual((fs[0]['objective_id'], fs[0]['storage_index'], fs[0]['en']),
                         (1000, 0, 'Sit near the campfire'))
        self.assertIn('English text', fs[3]['note'])
        # quest 96607: no de.wowhead page -> visible, not actionable
        fs = check.de_objective_findings(96607, 'Q', objs[:1], None)
        self.assertEqual((fs[0]['verdict'], fs[0]['actionable']), ('de_objective_no_source', False))
        self.assertIn('no de.wowhead page', fs[0]['note'])

    def test_derived_suggestion(self):
        objs = [_obj(0, 'Sit near the campfire')]
        one = {'Sit near the campfire': {check.norm_de('Setzt Euch ans Feuer'): ('Setzt Euch ans Feuer', [7, 8])}}
        f, = check.de_objective_findings(5, 'Q', objs, None, one)
        self.assertEqual(f['verdict'], 'de_objective_no_source')
        self.assertFalse(f['actionable'])
        self.assertEqual(f['suggested_de'], 'Setzt Euch ans Feuer')
        self.assertIn('derived source', f['note'])
        self.assertIn('quest 7, 8', f['note'])
        f, = check.de_objective_findings(5, 'Q', objs, [_row('Setzt Euch ans Feuer')], one)
        self.assertIn('matches de.wowhead', f['note'])
        two = {'Sit near the campfire': {'a': ('A', [7]), 'b': ('B', [8])}}
        f, = check.de_objective_findings(5, 'Q', objs, None, two)
        self.assertNotIn('suggested_de', f)
        self.assertIn('no suggestion', f['note'])
        self.assertEqual(check.STATUS['de_objective_no_source'], 'missing')
        self.assertIn('de_objective_missing_in_ours', check.TARGET_FROM_SOURCES)


class Cli(unittest.TestCase):
    """End to end without core data: every finding must be no_data (ours unknown), never a change verdict."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = ['--fdb-dir', os.path.join(self.tmp.name, 'fdb'), '--wh-raw', os.path.join(self.tmp.name, 'wh'),
                     '--cache', os.path.join(self.tmp.name, 'cache')]

    def tearDown(self):
        self.tmp.cleanup()

    def test_schema_lists_check(self):
        rc, out = run_cli('schema', 'list')
        self.assertEqual(rc, 0)
        names = json.dumps(json.loads(out)['data'])
        for c in ('check quest', 'check npc', 'check loot', 'check texts-de', 'check gaps', 'check show'):
            self.assertIn(c, names)

    def test_no_db_run_and_show(self):
        rc, out = run_cli('check', 'quest', '97185', '--no-db', '--no-client', '--save', *self.base)
        env = json.loads(out)
        self.assertEqual(rc, 0, out)
        self.assertEqual(env['command'], 'check quest')
        self.assertIn('summary', env['data'])
        for e in env['data']['entities']:
            for f in e['findings']:
                self.assertNotIn(f['verdict'], check.CHANGE_VERDICTS, f)
        saved = os.path.join(self.tmp.name, 'cache', 'check', 'quest.json')
        self.assertTrue(os.path.exists(saved))
        with open(saved) as fh:
            self.assertEqual(json.load(fh)['command'], 'check quest')
        rc, out = run_cli('check', 'show', 'quest', *self.base)
        self.assertEqual(rc, 0, out)
        self.assertIn('age_hours', json.loads(out)['data'])

    def test_bad_verdict(self):
        rc, out = run_cli('check', 'quest', '1', '--no-db', '--no-client', '--only-verdict', 'nonsense', *self.base)
        self.assertNotEqual(rc, 0)
        self.assertEqual(json.loads(out)['error']['code'], 'bad_verdict')

    def test_show_without_save(self):
        rc, out = run_cli('check', 'show', 'npc', *self.base)
        self.assertNotEqual(rc, 0)
        self.assertEqual(json.loads(out)['error']['code'], 'not_saved')

    def _write_saved(self, kind, ents):
        path = os.path.join(self.tmp.name, 'cache', 'check', '%s.json' % kind)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        env = {'tool': 'forever_data', 'schema': 1, 'command': 'check %s' % kind, 'generated': '2026-11-28T08:00:00Z',
               'sources': STUB_SOURCES, 'data': {'summary': {}, 'entities': ents, 'options': {}, 'timing': {}},
               'warnings': []}
        with open(path, 'w', encoding='utf-8') as fh:
            json.dump(env, fh)

    def test_schema_lists_verification_stub(self):
        rc, out = run_cli('schema', 'list')
        self.assertEqual(rc, 0)
        self.assertIn('--verification-stub', out)

    def test_show_verification_stub(self):
        self._write_saved('quest', STUB_ENTS)
        rc, out = run_cli('check', 'show', 'quest', '--verification-stub', *self.base)
        self.assertEqual(rc, 0, out)
        env = json.loads(out)
        self.assertEqual(env['command'], 'check quest --verification-stub')
        d = env['data']
        self.assertEqual((d['entries'], d['findings'], d['target']), (1, 1, 'doc/matrix/verification.yaml'))
        self.assertIn('fdata.quest.100:', d['yaml'])
        rc, text = run_cli('check', 'show', 'quest', '--verification-stub', '--text', *self.base)
        self.assertEqual(rc, 0)
        self.assertEqual(text.rstrip('\n'), d['yaml'].rstrip('\n'))
        rc, out = run_cli('check', 'show', 'quest', '--verification-stub', '--jsonl', *self.base)
        self.assertEqual(rc, 0)
        rows = [json.loads(x) for x in out.splitlines() if x.strip()]
        self.assertEqual([r['id'] for r in rows], ['fdata.quest.100'])
        self.assertTrue(all(f['actionable'] for f in rows[0]['findings']))


STUB_SOURCES = {'foreverdb': {'version': '2026-11-27.x', 'build': '1.60.1.71139',
                              'credit': 'Data from ForeverDB.net, build 1.60.1.71139'},
                'wowhead': {'newest_page': '2026-11-27T10:00:00Z'},
                'core': {'commit': 'abc123 subject', 'world_db': 's1_world'}}


def _finding(field, verdict, actionable, ours, fdb, wh=None, evidence=('foreverdb', 'wowhead')):
    return {'field': field, 'verdict': verdict, 'actionable': actionable, 'ours': ours, 'foreverdb': fdb,
            'wowhead': wh, 'client': None, 'evidence': list(evidence), 'note': ''}


STUB_ENTS = [
    {'kind': 'quest', 'id': 100, 'name': 'A "quoted" quest ', 'verdict': 'ours_differs',
     'status_suggestion': 'missing',
     'findings': [_finding('starts', 'ours_differs', True, [1], [2], [2]),
                  _finding('ends', 'single_source', False, [1], [3], evidence=('foreverdb',))]},
    {'kind': 'quest', 'id': 101, 'name': 'Only single source', 'verdict': 'single_source',
     'status_suggestion': 'unknown', 'findings': [_finding('starts', 'single_source', False, [1], [5])]},
    {'kind': 'info', 'id': 'counts', 'verdict': 'info', 'counts': {}, 'findings': []},
]


class VerificationStub(unittest.TestCase):
    def test_stub_id(self):
        self.assertEqual(check.stub_id('quest', 'quest', 5), 'fdata.quest.5')
        self.assertEqual(check.stub_id('loot', 'npc', 7), 'fdata.loot.7')
        self.assertEqual(check.stub_id('gaps', 'object', 9), 'fdata.gaps.object.9')

    def test_yq(self):
        self.assertEqual(check.yq('a "b"'), '"a \\"b\\""')
        self.assertEqual(check.yq(None), '""')
        self.assertNotIn(' ', check.yq('x y'))

    def test_format(self):
        text, n_ent, n_f = check.verification_stub('quest', STUB_ENTS, STUB_SOURCES, '2026-11-28T08:00:00Z',
                                                   today='2026-11-28')
        self.assertEqual((n_ent, n_f), (1, 1))
        self.assertIn('fdata.quest.100:', text)
        self.assertNotIn('fdata.quest.101', text)  # only non-actionable findings
        self.assertNotIn('ends (single_source)', text)  # non-actionable finding of an actionable entity
        self.assertIn('s1_world', text)
        self.assertIn('# ingame: {date: 2026-11-28', text)
        try:
            import yaml
        except ImportError:
            return
        doc = yaml.safe_load(text)
        e = doc['fdata.quest.100']
        self.assertEqual(e['area'], 'Forever-Daten')
        self.assertIn('A "quoted" quest', e['title'])
        v = e['forever']
        self.assertEqual(v['status'], 'unknown')
        self.assertIn('ForeverDB.net', v['source'])
        self.assertIn('Wowhead Forever', v['source'])
        self.assertIn('./trinity-cli data check quest 100 --text', v['evidence'])
        self.assertIn('https://www.wowhead.com/forever/quest=100', v['evidence'])
        self.assertIn('starts (ours_differs)', v['note'])
        self.assertNotIn('ingame', v)

    def test_texts_de_and_gaps(self):
        ents = [{'kind': 'quest', 'id': 3, 'name': 'Q', 'verdict': 'ours_differs', 'status_suggestion': 'missing',
                 'findings': [_finding('de:title', 'ours_differs', True, 'a', None, 'b', evidence=('wowhead',))]}]
        text, _, _ = check.verification_stub('texts-de', ents, STUB_SOURCES, None, today='2026-11-28')
        self.assertIn('fdata.texts-de.3:', text)
        self.assertIn('de.wowhead.com/forever/quest=3', text)
        ents = [dict(ents[0], kind='object', id=4)]
        text, _, _ = check.verification_stub('gaps', ents, STUB_SOURCES, None, today='2026-11-28')
        self.assertIn('fdata.gaps.object.4:', text)
        self.assertIn('check show gaps 4 --text', text)

    def test_texts_de_objective(self):
        f = _finding('de:objectives:0', 'de_objective_missing_in_ours', True, None, None, 'Setzt Euch ans Feuer',
                     evidence=('wowhead',))
        f.update(objective_id=473701, storage_index=0, en='Sit near the campfire')
        ents = [{'kind': 'quest', 'id': 96607, 'name': 'Q', 'verdict': 'de_objective_missing_in_ours',
                 'status_suggestion': 'missing', 'findings': [f]}]
        text, n_ent, n_f = check.verification_stub('texts-de', ents, STUB_SOURCES, None, today='2026-11-28')
        self.assertEqual((n_ent, n_f), (1, 1))
        self.assertIn('fdata.texts-de.96607:', text)
        self.assertIn('de:objectives:0 (de_objective_missing_in_ours)', text)

    def test_none_actionable(self):
        text, n_ent, n_f = check.verification_stub('npc', STUB_ENTS[1:], STUB_SOURCES, None, today='2026-11-28')
        self.assertEqual((n_ent, n_f), (0, 0))
        self.assertIn('# no actionable findings', text)


class LookupSources(unittest.TestCase):
    """QuestieDB / WarcraftDB are lookup values: they add confirmed_by / lookup_confirmed, never a verdict change."""

    def f(self, field, verdict, ours, **srcs):
        ev = sorted(k for k, v in srcs.items() if v is not None)
        return check.finding('quest', 1, 'x', field, verdict, ours, srcs, ev)

    def test_keys_present_without_lookup(self):
        f = self.f('level', 'single_source', 10, foreverdb=10)
        for k in check.LOOKUP_KEYS:
            self.assertIn(k, f)

    def test_verdict_and_actionable_unchanged(self):
        f = self.f('level', 'missing_in_ours', None, foreverdb=10)
        before = (f['verdict'], f['actionable'], list(f['evidence']))
        check.annotate(f, {'trace': 10, 'generated': 10, 'warcraftdb': 10})
        self.assertEqual((f['verdict'], f['actionable'], f['evidence']), before)
        self.assertFalse(f['actionable'])          # still one source only by the AGENTS.md bar
        self.assertEqual(f['confirmed_by'], ['foreverdb', 'questie', 'warcraftdb', 'wowhead'])
        self.assertEqual(f['lookup_confirmed'], 3)
        self.assertEqual(f['confirmed_value'], 'sources')

    def test_independence_questie(self):
        # ForeverDB's value came from Questie: ForeverDB + QuestieDB trace are one group
        f = self.f('title', 'single_source', 'A', foreverdb='A')
        check.annotate(f, {'trace': 'A'}, fgroup='questie')
        self.assertEqual(f['confirmed_by'], ['questie'])
        self.assertEqual(f['lookup_confirmed'], 0)

    def test_independence_wowhead(self):
        # the QuestieDB generated layer is made from Wowhead: Wowhead + generated are one group
        f = self.f('side', 'single_source', 'horde', wowhead='horde')
        check.annotate(f, {'generated': 'horde'})
        self.assertEqual(f['confirmed_by'], ['wowhead'])
        self.assertEqual(f['lookup_confirmed'], 0)
        check.annotate(f, {'generated': 'horde', 'warcraftdb': 'horde'})
        self.assertEqual(f['confirmed_by'], ['warcraftdb', 'wowhead'])
        self.assertEqual(f['lookup_confirmed'], 1)

    def test_differs_and_match_ours(self):
        f = self.f('title', 'ours_differs', 'Ours', foreverdb='Theirs')
        check.annotate(f, {'trace': 'Ours', 'warcraftdb': 'Theirs'})
        self.assertEqual(f['lookup_differs'], ['questiedb:trace'])
        self.assertEqual(f['lookup_match_ours'], ['questiedb:trace'])
        self.assertEqual(f['confirmed_by'], ['foreverdb', 'warcraftdb'])

    def test_partial_lists(self):
        # trace _add lists are partial: a subset of ours is no contradiction
        f = check.finding('npc', 1, 'x', 'starts_quests', 'agree', [1, 2, 3],
                          {'foreverdb': [1, 2], 'wowhead': [1, 2, 3]}, ['foreverdb', 'wowhead'])
        check.annotate(f, {'trace': [3]})
        self.assertEqual(f['confirmed_by'], ['foreverdb', 'questie', 'wowhead'])
        self.assertEqual(f['lookup_differs'], [])

    def test_fdb_group(self):
        self.assertEqual(check.fdb_group({'known_in': ['QuestAtt.lua', 'QuestQuestie.lua']}, 'quest', 'exists'),
                         'questie')
        self.assertEqual(check.fdb_group({'known_in': ['QuestForever.lua', 'QuestQuestie.lua']}, 'quest', 'exists'),
                         'foreverdb')
        rec = {'fields': {'level': {'value': 5, 'source': 'questie', 'forever_evidence': True}}}
        self.assertEqual(check.fdb_group(rec, 'quest', 'level'), 'questie')
        self.assertEqual(check.fsrc(rec, 'level'), 'questie')

    def test_summary(self):
        f = self.f('exists', 'missing_in_ours', False, foreverdb=True)
        check.annotate(f, {'trace': True})
        s = check.lookup_summary([check.entity('quest', 1, 'x', [f])])
        self.assertEqual(s['quest']['missing_entities'], 1)
        self.assertEqual(s['quest']['missing_lookup_confirmed'], 1)

    def test_schema_lists_sources(self):
        rc, out = run_cli('schema', 'list')
        self.assertEqual(rc, 0)
        names = json.dumps(json.loads(out)['data'])
        for c in ('check sources', 'qdb update', 'qdb quest', 'qdb ids', 'wcdb fetch', 'wcdb npc', '--no-lookup'):
            self.assertIn(c, names)


class StubCore:
    db = None
    data_dir = 'client'
    hotfix = True

    def __init__(self, db2, hotfix_rows):
        self.warnings = []
        self._db2, self._hotfix = db2, hotfix_rows

    def db2(self, table):
        return self._db2 if table == 'QuestV2' else None

    def q(self, sql, hotfix=False):
        return self._hotfix if hotfix and 'quest_v2' in sql else []


class QuestClientLayers(unittest.TestCase):
    def test_ids_per_layer(self):
        self.assertEqual(check.quest_client_ids(StubCore({1: {}, 2: {}}, [(2,), (3,)])), ({1, 2}, {2, 3}))
        self.assertEqual(check.quest_client_ids(None), (None, None))

    def test_exists_reports_db2_and_hotfix(self):
        core = StubCore({}, [])
        exists = {}
        for qid in (1, 2, 3, 4):
            ent = check.check_quests([qid], None, None, core, ({1, 2}, {2, 3}))[0]
            f = ent['findings'][0]
            exists[qid] = (f['client'], f['client_db2'], f['client_hotfix'])
        self.assertEqual(exists, {1: (True, True, None), 2: (True, True, True), 3: (True, None, True),
                                  4: (None, None, None)})

    def test_finding_without_layers(self):
        f = check.finding('npc', 1, 'x', 'level', 'agree', [5, 5], {'foreverdb': [5, 5], 'wowhead': [5, 5]})
        self.assertEqual((f['client'], f['client_db2'], f['client_hotfix']), (None, None, None))


if __name__ == '__main__':
    unittest.main()
