"""Unit tests of forever_checks.py (per-source confirmation of saved forever_data findings) on a synthetic check file.

Run: python3 -I tools/variant_matrix/test_forever_checks.py
"""
import datetime
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import forever_checks as fc  # noqa: E402


def finding(fid, field, verdict, ours, fdb=None, wh=None, client=None, evidence=None, actionable=False, qdb=None,
            layer=None, wcdb=None, confirmed_value=None, lookup_differs=()):
    return {'kind': 'quest', 'id': fid, 'name': 'Q%d' % fid, 'field': field, 'verdict': verdict, 'ours': ours,
            'foreverdb': fdb, 'wowhead': wh, 'client': client,
            'evidence': evidence if evidence is not None else sorted(
                k for k, v in (('foreverdb', fdb), ('wowhead', wh)) if v is not None),
            'actionable': actionable, 'note': None, 'questiedb': qdb, 'questiedb_layer': layer, 'warcraftdb': wcdb,
            'confirmed_by': [], 'confirmed_value': confirmed_value, 'lookup_confirmed': 0,
            'lookup_differs': list(lookup_differs), 'lookup_match_ours': []}


def by_src(states):
    return {s['src']: s for s in states}


class SourceStates(unittest.TestCase):
    def test_change_finding(self):
        f = finding(1, 'xp', 'ours_differs', 840, 875, 880, actionable=True, qdb=870, layer='trace',
                    confirmed_value='sources', lookup_differs=['questiedb:trace'])
        s = by_src(fc.source_states(f, ('questiedb', 'warcraftdb')))
        self.assertEqual(s['foreverdb']['state'], 'confirms')
        self.assertEqual(s['wowhead']['state'], 'confirms')
        self.assertEqual(s['ours']['state'], 'ours')
        self.assertNotIn('client', s)                       # no client value: not listed
        self.assertEqual(s['questiedb']['state'], 'lookup')
        self.assertFalse(s['questiedb']['agrees'])
        self.assertEqual(s['questiedb']['layer'], 'trace')
        self.assertEqual(s['warcraftdb']['state'], 'no_data')  # loaded, no record

    def test_lookups_not_loaded_are_left_out(self):
        s = by_src(fc.source_states(finding(1, 'title', 'agree', 'A', 'A', 'A')))
        self.assertNotIn('questiedb', s)
        self.assertNotIn('warcraftdb', s)

    def test_partial_list_equal_to_ours(self):
        f = finding(2, 'starts', 'ours_differs', ['n1'], ['n1'], ['n1', 'n2'], actionable=True)
        s = by_src(fc.source_states(f))
        self.assertEqual(s['foreverdb']['state'], 'contradicts')
        self.assertTrue(s['foreverdb']['matches_ours'])
        self.assertEqual(s['wowhead']['state'], 'confirms')

    def test_sources_disagree_relative_to_ours(self):
        f = finding(3, 'level', 'sources_disagree', 10, 10, 12)
        s = by_src(fc.source_states(f))
        self.assertEqual(s['foreverdb']['state'], 'confirms')
        self.assertEqual(s['wowhead']['state'], 'contradicts')

    def test_missing_with_client_and_no_data(self):
        f = finding(4, 'exists', 'missing_in_ours', False, True, None, client=True, evidence=['foreverdb'])
        s = by_src(fc.source_states(f))
        self.assertEqual(s['foreverdb']['state'], 'confirms')
        self.assertEqual(s['wowhead']['state'], 'no_data')
        self.assertEqual(s['client']['state'], 'confirms')
        self.assertFalse(s['client']['evidence'])           # client QuestV2 record: not counted as evidence

    def test_de_text_skips_foreverdb(self):
        f = finding(5, 'de:title', 'de_missing_in_ours', None, None, 'Titel', actionable=True)
        s = by_src(fc.source_states(f))
        self.assertNotIn('foreverdb', s)
        self.assertEqual(s['wowhead']['state'], 'confirms')

    def test_loot_interval(self):
        out = finding(6, 'item:1', 'ours_outside_interval', 0.004,
                      wh={'interval': [0.007, 0.1], 'k': 3, 'n': 11404, 'rate': 0.026},
                      fdb={'interval': [0.001, 0.05], 'k': 1, 'n': 400, 'rate': 0.01}, evidence=['wowhead'])
        s = by_src(fc.source_states(out))
        self.assertEqual(s['wowhead']['state'], 'confirms')
        self.assertEqual(s['foreverdb']['state'], 'contradicts')   # its interval contains ours
        low = finding(7, 'item:2', 'low_samples', 80.0, wh={'k': 1, 'n': 21, 'rate': 4.7}, evidence=[])
        self.assertEqual(by_src(fc.source_states(low))['wowhead']['state'], 'no_data')


class ReadKind(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.tmp.name, 'check'))
        ents = [
            {'kind': 'quest', 'id': 1, 'name': 'Q1', 'verdict': 'ours_differs', 'findings': [
                finding(1, 'xp', 'ours_differs', 840, 875, 880, actionable=True, qdb=880, layer='trace',
                        confirmed_value='sources'),
                finding(1, 'title', 'agree', 'Q1', 'Q1', 'Q1', confirmed_value='ours')]},
            {'kind': 'quest', 'id': 2, 'name': 'Q2', 'verdict': 'missing_in_ours', 'findings': [
                finding(2, 'exists', 'missing_in_ours', False, True, None, client=True, evidence=['client'],
                        actionable=True)]},
            {'kind': 'quest', 'id': 3, 'name': 'Q3', 'verdict': 'ours_differs', 'findings': [
                finding(3, 'starts', 'ours_differs', ['n1'], ['n1'], ['n1', 'n2'], actionable=True)]},
            {'kind': 'quest', 'id': None, 'name': 'counts', 'verdict': 'info', 'counts': {'x': 1}},
        ]
        env = {'command': 'check quest --all --save', 'generated': '2026-11-28T10:00:00+00:00',
               'sources': {'questiedb': {'use': 'lookup'}}, 'warnings': [],
               'data': {'entities': ents, 'options': {'all': True}, 'summary': {}}}
        with open(os.path.join(self.tmp.name, 'check', 'quest.json'), 'w', encoding='utf-8') as fh:
            json.dump(env, fh)

    def tearDown(self):
        self.tmp.cleanup()

    def test_aggregates(self):
        now = datetime.datetime(2026, 11, 28, 12, tzinfo=datetime.timezone.utc)
        k = fc.read_kind(self.tmp.name, 'quest', now, 24 * 7, fc.TOP_DEFAULT)
        self.assertEqual(k['actionable'], 3)
        self.assertEqual(len(k['top']), 3)
        self.assertEqual(k['lookups_loaded'], ['questiedb'])
        self.assertEqual(k['evidence_combos'], {'foreverdb+wowhead': 2, 'client': 1})
        sup = k['source_support']
        self.assertEqual(sup['foreverdb'], {'confirms': 2, 'contradicts': 1, 'no_data': 0})
        self.assertEqual(sup['wowhead'], {'confirms': 2, 'contradicts': 0, 'no_data': 1})
        self.assertEqual(sup['client'], {'confirms': 1, 'contradicts': 0, 'no_data': 0})
        self.assertEqual(sup['questiedb'], {'confirms': 1, 'contradicts': 0, 'no_data': 2})
        self.assertNotIn('warcraftdb', sup)
        self.assertEqual(k['source_support_all']['foreverdb']['confirms'], 3)   # + the agreeing title
        self.assertEqual(k['actionable_by_field_detail']['xp'], {'n': 1, 'ids': [1]})
        self.assertEqual(k['actionable_by_field'], {'xp': 1, 'exists': 1, 'starts': 1})
        for f in k['top']:
            self.assertTrue(f['sources'])
            self.assertIn('evidence', f)                    # old keys kept
        # --forever-data-top still limits the carried list, the counts stay complete
        k1 = fc.read_kind(self.tmp.name, 'quest', now, 24 * 7, 1)
        self.assertEqual(len(k1['top']), 1)
        self.assertEqual(k1['actionable'], 3)
        self.assertEqual(k1['top'][0]['field'], 'exists')   # missing_in_ours sorts first

    def test_collect_and_rows(self):
        d = fc.collect(self.tmp.name, now=datetime.datetime(2026, 11, 28, 12, tzinfo=datetime.timezone.utc))
        self.assertEqual(d['top_n'], fc.TOP_DEFAULT)
        self.assertIn('error', d['kinds']['npc'])           # not saved: an n/a kind, no exception
        json.dumps(d)

    def test_texts_de_objectives(self):
        missing = finding(4, 'de:objectives:0', 'de_objective_missing_in_ours', None, wh='Setzt Euch ans Feuer',
                          evidence=['wowhead'], actionable=True)
        nosrc = finding(96607, 'de:objectives:2', 'de_objective_no_source', None, evidence=[])
        nosrc.update(note='no de.wowhead page', en='Sit near the campfire', suggested_de='Setzt Euch ans Feuer')
        env = {'command': 'check texts-de --all --save', 'generated': '2026-11-28T10:00:00+00:00', 'sources': {},
               'warnings': [], 'data': {'entities': [
                   {'kind': 'quest', 'id': 4, 'name': 'Q4', 'verdict': 'de_objective_missing_in_ours',
                    'findings': [missing]},
                   {'kind': 'quest', 'id': 96607, 'name': 'Q', 'verdict': 'de_objective_no_source',
                    'findings': [nosrc]}], 'options': {'all': True}, 'summary': {}}}
        with open(os.path.join(self.tmp.name, 'check', 'texts-de.json'), 'w', encoding='utf-8') as fh:
            json.dump(env, fh)
        now = datetime.datetime(2026, 11, 28, 12, tzinfo=datetime.timezone.utc)
        k = fc.read_kind(self.tmp.name, 'texts-de', now, 24 * 7, fc.TOP_DEFAULT)
        self.assertEqual(k['actionable_by_field'], {'de:objectives': 1})
        self.assertEqual(k['top'][0]['sources'][0], {'src': 'wowhead', 'value': 'Setzt Euch ans Feuer',
                                                     'state': 'confirms'})
        # the gap without a source is carried (visible), not actionable
        self.assertEqual(k['nosource'], 1)
        ns = k['nosource_top'][0]
        self.assertEqual((ns['id'], ns['field'], ns['suggested_de'], ns['en']),
                         (96607, 'de:objectives:2', 'Setzt Euch ans Feuer', 'Sit near the campfire'))
        self.assertEqual(fc._field_group('item:5'), 'item')
        self.assertEqual(fc._field_group('de:title'), 'de:title')


if __name__ == '__main__':
    unittest.main()
