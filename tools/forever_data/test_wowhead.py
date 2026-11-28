#!/usr/bin/env python3
"""Smoke test of the `wh` group with tiny hand-made pages (not real Wowhead pages; only the structures the parsers
look for). No network, writes only to a temp folder. Run: python3 -I tools/forever_data/test_wowhead.py
"""
import gzip
import io
import json
import os
import sys
import tempfile
import time
import unittest
from contextlib import redirect_stdout

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import forever_data  # noqa: E402
import jslit  # noqa: E402
import wowhead_pages as P  # noqa: E402
import wowhead_source as S  # noqa: E402


def infobox(markup):
    return '<script>WH.markup.printHtml(%s, "infobox-contents-0", {});</script>' % json.dumps(markup)


QUEST = (
    '<html><head><title>Test Quest - Quest - WoW Forever</title></head><body>'
    '<script>$.extend(g_quests[900001], {"category":16,"category2":1,"id":900001,"level":48,"name":"Test Quest",'
    '"reqlevel":45,"side":1,"xp":4400,"money":8350,"reprewards":[[69,100]],"itemchoices":[[1001,1],[1002,1]],'
    '"itemrewards":[[1003,2]],"envChange":{"status":"new","labels":[],"lines":[]}});</script>'
    + infobox('[ul][li]Level: 48[/li][li]Requires level 45[/li][li]Side: [span class=icon-alliance]Alliance[/span]'
              '[/li][li][icon name=quest-start]Start: [url=/forever/npc=500/test-giver]Test Giver[/url][/icon][/li]'
              '[li][icon name=quest-end]End: [url=/forever/object=600/test-chest]Test Chest[/url][/icon][/li]'
              '[li]Sharable[/li][li]Added in patch [acronym="1.60.1.70862"]1.60.1[/acronym][/li][/ul]')
    + '<table class="series"><tr><th>1.</th><td><div><a href="/forever/quest=900000/first">First</a></div></td></tr>'
    '<tr><th>2.</th><td><div><b>Test Quest</b></div></td></tr>'
    '<tr><th>3.</th><td><div><a href="/forever/quest=900002/third">Third</a></div></td></tr></table>'
    '<h1 class="heading-size-1">Test Quest</h1>Kill 8 test naga for &lt;class&gt;.<br /><br />Then return.'
    '<table class="icon-list"><tr data-icon-list-quantity="8"><th></th><td><a href="/forever/npc=700/naga">Naga'
    '</a> slain<span class="icon-list-quantity-wrapper">&nbsp;(<span class="icon-list-quantity">8</span>)</span>'
    '</td></tr>'
    '<tr><th></th><td><a href="javascript:;" onclick="WH.disclose(WH.ge(\'npcgroup-701\'))">Any naga</a>&nbsp;(10)'
    '<div id="npcgroup-701" style="display: none"><table class="icon-list"><tr><td><a href="/forever/npc=702/a">A'
    '</a></td></tr><tr><td><a href="/forever/npc=703/b">B</a></td></tr></table></div></td></tr>'
    '<tr data-icon-list-quantity="1"><th></th><td><a href="/forever/item=800/rod">Rod</a> (Provided)</td></tr>'
    '</table>'
    '<div id="lksjdowlha"></div>'
    '<h2 class="heading-size-3">Description</h2>The naga are a threat.<br />Go now, &lt;name&gt;.'
    '<h2 class="heading-size-3"><a href="javascript:;">Progress</a></h2>'
    '<div id="abc-progress" style="display: none">Did you do it?</div>'
    '<h2 class="heading-size-3"><a href="javascript:;">Completion</a></h2>'
    '<div id="abc-completion" style="display: none">Well done.</div>'
    '<h2 class="heading-size-3">Rewards</h2>You will be able to choose one of these rewards:'
    '<table class="icontab icontab-box" id="choicerewards"><tr><td>x</td></tr></table>'
    '<script>WH.ge("i1").appendChild(g_items.createIcon(1001, 1, "1"));'
    'WH.ge("i2").appendChild(g_items.createIcon(1002, 1, "1"));</script>'
    'You will also receive:<table class="icontab icontab-box"><tr><td>y</td></tr></table>'
    '<script>WH.ge("i3").appendChild(g_items.createIcon(1003, 1, "2"));</script>'
    '<h2 class="heading-size-3">Gains</h2><ul><li><span>100</span> reputation with '
    '<a href="/forever/faction=69/darnassus">Darnassus</a></li></ul>'
    '<div id="quest-reward-slider"></div><script>WH.Wow.Quest.setupScalingRewards({"minLevel":48,"maxLevel":48,'
    '"xp":{"multiplier":1,"levels":{"48":4400}}});</script>'
    '<h2 class="heading-size-2 clear">Related</h2>'
    '<script>new Mapper({"parent":"x","objectives":{"16":{"zone":"Azshara","levels":[[{"point":"start","name":'
    '"Test Giver","coords":[[50.5,60.1]],"id":500,"type":1}]]}}});</script>'
    '</body></html>')

NPC = (
    '<html><body><script>$.extend(g_npcs[900500], {"classification":1,"id":900500,"location":[16],"maxlevel":47,'
    '"minlevel":46,"name":"Test Naga","react":[-1,-1],"type":7,"envChange":{"status":"unchanged"}});'
    'var g_mapperData = {"16":[{"count":2,"coords":[[10.1,20.2],[11,21]],"uiMapId":1447,"uiMapName":"Azshara"}]};'
    '</script>'
    + infobox('[ul][li]Level: 46 - 47[/li][li]Worth: [money=291][/li][li]Faction: [url=/forever/faction=16/x]Naga'
              '[/url][/li][li]Added in patch [acronym="1.13.2.30406"]1.13.2[/acronym] "Classic"[/li][/ul]')
    + '<script>var tabsRelated = new Tabs({});'
    'new Listview({template: \'item\', id: \'drops\', name: WH.TERMS.drops, tabs: tabsRelated, _totalCount: 3000, '
    'note: "<span>" + WH.sprintf(WH.TERMS.x, 1) + "</span>", computeDataFunc: Listview.funcBox.initLootTable, '
    'data: [{"id":1645,"name":"Juice","quality":1,"modes":{"mode":[0],"0":{"count":75,"outof":3000}},'
    '"count":75,"stack":[1,1]}, {"id":1646,"name":"Unknown","count":-1}]});'
    'new Listview({template: \'quest\', id: \'starts\', data: [{"id":900001,"name":"Test Quest","level":48,'
    '"side":1}]});'
    'new Listview({template: \'item\', id: \'sells\', data: [{"id":159,"name":"Water","cost":[[25,[],[]]],'
    '"avail":-1,"stack":[1]}]});'
    'new Listview({template: \'comment\', id: \'comments\', data: lv_comments0});'
    '</script></body></html>')

CAPTCHA = '<html><head><title>Human Verification</title></head><body>awswaf</body></html>'


def store_page(raw, kind, pid, status, html, mtime=None):
    d = os.path.join(raw, kind)
    os.makedirs(d, exist_ok=True)
    p = os.path.join(d, '%d.json.gz' % pid)
    with gzip.open(p, 'wt') as fh:
        json.dump({'status': status, 'html': html}, fh)
    if mtime:
        os.utime(p, (mtime, mtime))
    return p


def run_cli(*argv):
    buf = io.StringIO()
    with redirect_stdout(buf):
        rc = forever_data.main(list(argv))
    out = buf.getvalue()
    return rc, out


class JSLit(unittest.TestCase):
    def test_literals(self):
        v, _ = jslit.parse('{a: 1, \'b\': "x\\u00e4\\n", c: [1,,2,], d: -0x10, e: undefined, f: WH.TERMS.x, '
                           'g: "a" + f(1), h: .5, i: true}')
        self.assertEqual(v['a'], 1)
        self.assertEqual(v['b'], 'x\xe4\n')
        self.assertEqual(v['c'], [1, None, 2])
        self.assertEqual(v['d'], -16)
        self.assertIsNone(v['e'])
        self.assertIsInstance(v['f'], jslit.JSExpr)
        self.assertEqual(v['g'], '"a" + f(1)')
        self.assertEqual(v['h'], 0.5)
        self.assertIs(v['i'], True)

    def test_never_runs_code(self):
        v, _ = jslit.parse('{x: (function(){ throw 1 })(), y: 2}')
        self.assertIsInstance(v['x'], jslit.JSExpr)
        self.assertEqual(v['y'], 2)


class Pages(unittest.TestCase):
    def test_classify(self):
        self.assertEqual(P.classify('quest', 900001, 200, QUEST), 'ok')
        self.assertEqual(P.classify('quest', 900001, 405, CAPTCHA), 'captcha')
        self.assertEqual(P.classify('quest', 900001, 202, CAPTCHA), 'captcha')
        self.assertEqual(P.classify('quest', 900001, 429, 'x'), 'rate_limited')
        self.assertEqual(P.classify('quest', 900001, 404, 'x'), 'not_found')
        self.assertEqual(P.classify('quest', 900002, 200, QUEST), 'no_data')

    def test_quest(self):
        r = P.parse_quest(QUEST, 900001)
        self.assertEqual(r['warnings'], [])
        self.assertEqual((r['name'], r['level'], r['req_level'], r['side']), ('Test Quest', 48, 45, 'alliance'))
        self.assertEqual(r['start'], [{'kind': 'npc', 'id': 500}])
        self.assertEqual(r['end'], [{'kind': 'object', 'id': 600}])
        self.assertTrue(r['sharable'])
        self.assertEqual((r['prev'], r['next']), ([900000], [900002]))
        o = r['objectives']
        self.assertEqual([(x['type'], x['id'], x['count']) for x in o],
                         [('kill', 700, 8), ('kill_group', 701, 10), ('collect', 800, 1)])
        self.assertEqual([m['id'] for m in o[1]['members']], [702, 703])
        self.assertTrue(o[2]['provided'])
        self.assertEqual(r['provided_items'], [{'id': 800, 'name': 'Rod', 'count': 1}])
        t = r['texts']
        self.assertEqual(t['objective'], 'Kill 8 test naga for <class>.\n\nThen return.')
        self.assertEqual(t['description'], 'The naga are a threat.\nGo now, <name>.')
        self.assertEqual((t['progress'], t['completion']), ('Did you do it?', 'Well done.'))
        rw = r['rewards']
        self.assertEqual(rw['choice_items'], [{'id': 1001, 'count': 1}, {'id': 1002, 'count': 1}])
        self.assertEqual(rw['items'], [{'id': 1003, 'count': 2}])
        self.assertEqual(rw['reputation'], [{'faction_id': 69, 'value': 100}])
        self.assertEqual((rw['xp'], rw['money']), (4400, 8350))
        self.assertTrue(r['forever']['new_in_forever'])
        self.assertEqual(r['forever']['added_in_patch'], '1.60.1.70862')
        self.assertEqual(r['map_points'][0]['coords'], [[50.5, 60.1]])

    def test_quest_objective_case_from_meta(self):
        # link text in the body is lower case, the meta description has the quest string (quest 96873)
        h = QUEST.replace('<head>', '<head><meta name="description" content="Kill 8 Test naga for &lt;class&gt;. Then return.">')
        h = h.replace('Kill 8 test naga', 'Kill 8 <a href="/forever/npc=700/x">test naga</a>')
        self.assertEqual(P.parse_quest(h, 900001)['texts']['objective'], 'Kill 8 Test naga for <class>.\n\nThen return.')

    def test_npc(self):
        r = P.parse_npc(NPC, 900500)
        self.assertEqual(r['warnings'], [])
        self.assertEqual((r['level_min'], r['level_max'], r['classification']), (46, 47, 'elite'))
        self.assertEqual(r['react']['alliance'], 'hostile')
        self.assertEqual(r['faction'], {'id': 16, 'name': 'Naga'})
        self.assertEqual(r['worth_money'], 291)
        d = r['loot']['drops']
        self.assertEqual((d[0]['item_id'], d[0]['count'], d[0]['outof'], d[0]['rate']), (1645, 75, 3000, 2.5))
        self.assertIsNone(d[1]['rate'])  # Wowhead has no count (-1)
        self.assertEqual(r['quests']['starts'][0]['id'], 900001)
        self.assertEqual(r['sells'][0]['cost_money'], 25)
        self.assertIsNone(r['sells'][0]['stock'])
        self.assertEqual(r['locations'][0]['coords'], [[10.1, 20.2], [11, 21]])
        self.assertFalse(r['forever']['new_in_forever'])
        self.assertEqual(r['forever']['added_in_label'], 'Classic')
        self.assertNotIn('comments', r['relations'])


class Store(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.raw = os.path.join(self.tmp.name, 'raw')
        self.dl = os.path.join(self.tmp.name, 'dl')
        self.cache = os.path.join(self.tmp.name, 'cache')
        os.makedirs(self.dl)
        old = time.time() - 30 * 86400
        store_page(self.raw, 'quest', 900001, 200, QUEST, old)
        store_page(self.raw, 'npc', 900500, 200, NPC, old)
        store_page(self.raw, 'quest_de', 900001, 405, CAPTCHA, old)

    def tearDown(self):
        self.tmp.cleanup()

    def download(self, records):
        p = os.path.join(self.dl, 'whf3_test.jsonl.gz')
        with gzip.open(p, 'wt') as fh:
            for r in records:
                fh.write(json.dumps(r) + '\n')
        return p

    def test_api(self):
        w = S.load(self.raw, self.cache)
        self.assertEqual(w.ids('quest'), [900001])
        self.assertEqual(w.state('quest_de', 900001), 'captcha')
        q = w.quest(900001, de=True)
        self.assertEqual(q['name'], 'Test Quest')
        self.assertIsNone(q['de'])
        self.assertIn('no German page (captcha)', q['warnings'])
        self.assertEqual(w.npc(900500)['loot']['drops'][0]['rate'], 2.5)
        self.assertIsNone(w.item(1))
        st = w.status()
        self.assertEqual((st['quest_de']['captcha'], st['quest']['ok']), (1, 1))

    def test_import(self):
        de = QUEST.replace('Test Quest', 'Testquest').replace('Description', 'Beschreibung')
        self.download([
            {'kind': 'quest', 'id': '900001', 'status': 405, 'html': CAPTCHA},   # never over a good page
            {'kind': 'npc', 'id': 900500, 'status': 404, 'html': 'gone'},       # 404 never over a good page
            {'kind': 'quest_de', 'id': '900001', 'status': 200, 'html': de},    # replaces the CAPTCHA page
            {'kind': 'item', 'id': '42', 'status': 200, 'html': '$.extend(g_items[42], {"name":"X"})'},  # new
            {'kind': 'item', 'id': '43', 'status': 429, 'html': 'slow'},        # rate limit: skipped
            {'kind': '../evil', 'id': '1', 'status': 200, 'html': 'x'},         # bad kind
        ])
        rc, out = run_cli('wh', 'import', self.dl, '--raw', self.raw, '--cache', self.cache, '--dry-run')
        d = json.loads(out)['data']
        self.assertEqual((rc, d['new'], d['updated']), (0, 1, 1))
        self.assertEqual(S.load(self.raw).state('quest_de', 900001), 'captcha')  # dry run wrote nothing
        rc, out = run_cli('wh', 'import', self.dl, '--raw', self.raw, '--cache', self.cache)
        d = json.loads(out)['data']
        self.assertEqual((d['new'], d['updated']), (1, 1))
        self.assertEqual(d['skipped_by_reason'], {'bad_record': 1, 'captcha': 1, 'keeps_good_page': 1,
                                                  'rate_limited': 1})
        w = S.load(self.raw, self.cache)
        self.assertEqual(w.state('quest', 900001), 'ok')
        self.assertEqual(w.state('npc', 900500), 'ok')
        self.assertEqual(w.quest(900001)['de']['name'], 'Testquest')
        self.assertEqual(w.ids('item'), [42])
        self.assertFalse([n for n in os.listdir(os.path.join(self.raw, 'quest_de')) if n.endswith('.tmp')])
        rc, out = run_cli('wh', 'import', self.dl, '--raw', self.raw, '--cache', self.cache)
        d = json.loads(out)['data']
        self.assertEqual((d['new'], d['updated'], d['unchanged']), (0, 0, 2))

    def test_todo(self):
        rc, out = run_cli('wh', 'todo', '--kind', 'quest,quest_de', '--ids', '900001,900009', '--raw', self.raw,
                          '--cache', self.cache)
        d = json.loads(out)['data']
        self.assertEqual([(e['kind'], e['id'], e['reason']) for e in d['todo']],
                         [('quest', 900009, 'missing'), ('quest_de', 900001, 'captcha'),
                          ('quest_de', 900009, 'missing')])
        rc, out = run_cli('wh', 'todo', '--kind', 'quest', '--ids', '900001', '--stale-days', '7', '--format',
                          'crawler', '--raw', self.raw, '--cache', self.cache)
        self.assertEqual(json.loads(out), [['quest', '900001']])

    def test_records_cli(self):
        rc, out = run_cli('wh', 'quest', '900001', '5', '--raw', self.raw, '--cache', self.cache)
        env = json.loads(out)
        self.assertEqual(env['command'], 'wh quest')
        self.assertEqual(env['data'][0]['confidence'], 'high')
        self.assertEqual(env['data'][1], {'id': 5, 'found': False, 'page_state': 'missing'})
        self.assertEqual(env['sources']['wowhead']['pages'], {'npc': 1, 'quest': 1, 'quest_de': 1})
        rc, out = run_cli('wh', 'npc', 'x', '--raw', self.raw)
        self.assertEqual((rc, json.loads(out)['error']['code']), (2, 'bad_id'))


if __name__ == '__main__':
    unittest.main()
