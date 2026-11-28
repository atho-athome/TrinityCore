#!/usr/bin/env python3
"""Smoke test of tools/forever_data's fdb part with tiny self-made Lua fixtures (no ForeverDB file is used or
shipped). Run: python3 -I tools/forever_data/smoke_test.py   (exit 0 = all passed)."""
import contextlib
import functools
import hashlib
import http.server
import io
import json
import os
import sys
import tempfile
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import common  # noqa: E402
import fdb_source  # noqa: E402
import fdb_store  # noqa: E402
import forever_data  # noqa: E402
import lualite  # noqa: E402

FAILS = []


def check(name, cond, detail=''):
    if not cond:
        FAILS.append(name)
        print('FAIL %s %s' % (name, detail))


# ---------------------------------------------------------------------------------------------- lualite
def test_lualite():
    src = r'''-- a comment
--[==[ a long
comment ]==]
local _, ns = ...
ns.a = { 1, 2, 3, }
ns.b = { x = "q\"uote\n", ['y z'] = 'single', [10] = -5, [0x1F] = 0x10, [2.0] = 1e3; }
ns.long = [[
first line
second]]
ns.level = [=[with ]] inside]=]
ns.esc = "\65\066\x43\u{48}\z
          end\
next"
ns.nest = { { 1, { 2, { 3 } } }, k = { v = true, w = false, n = nil } }
ns.mix = { "p", k = 1, "q" }
ns.neg = { -1, - 2.5, -0x10, 1.5e-3, 0xA.8p1 }
ns.t = ns.t or {}
ns.t[5] = "five"
ns.t.name = "named"
do
  local packed = { [101] = "1v 2 a" }
end
ns.code = function() return 1 end
ns.expr = 1 + 2
ns.call = print("x")
ns.name = other
ns.bad = { 1, f(), 3 }
for k, v in pairs(ns.a) do ns.a[k] = v end
ns.after = "still parsed"
'''
    r = lualite.parse(src)
    v = r['values']
    check('list', v.get('a') == [1, 2, 3], v.get('a'))
    check('dict keys', v.get('b') == {'x': 'q"uote\n', 'y z': 'single', 10: -5, 31: 16, 2: 1000.0}, v.get('b'))
    check('long string', v.get('long') == 'first line\nsecond', repr(v.get('long')))
    check('level string', v.get('level') == 'with ]] inside', repr(v.get('level')))
    check('escapes', v.get('esc') == 'ABCHend\nnext', repr(v.get('esc')))
    check('nested', v.get('nest') == {1: [1, [2, [3]]], 'k': {'v': True, 'w': False}}, v.get('nest'))
    check('mixed', v.get('mix') == {1: 'p', 'k': 1, 2: 'q'}, v.get('mix'))
    check('negative/hex', v.get('neg') == [-1, -2.5, -16, 0.0015, 21.0], v.get('neg'))
    check('or {} + index assignment', v.get('t') == {5: 'five', 'name': 'named'}, v.get('t'))
    check('local in do block', v.get('packed') == {101: '1v 2 a'}, v.get('packed'))
    check('after code', v.get('after') == 'still parsed')
    for name in ('code', 'expr', 'call', 'name', 'bad'):
        check('non-literal %s not stored' % name, name not in v, v.get(name))
    reasons = ' '.join(s['statement'] for s in r['skipped'])
    for frag in ('ns.code', 'ns.expr', 'ns.call', 'ns.name', 'ns.bad', 'for k'):
        check('skipped %s reported' % frag, frag in reasons, reasons)
    for bad in ('f()', 'x', '{1, y}', '"unterminated', '1 + 1', '{[nil] = 1}', '"bad \\q escape"', '12abc'):
        try:
            lualite.parse_value(bad)
            check('parse_value refuses %s' % bad, False)
        except lualite.LuaDataError:
            pass
    check('parse_value ok', lualite.parse_value(' { "a", [[b]] } -- c') == ['a', 'b'])


# ---------------------------------------------------------------------------------------------- fixtures
HEAD = '-- fixture written by smoke_test.py, not ForeverDB data\nlocal _, ns = ...\n'
FIXTURE = {
    'Meta.lua': 'ns.meta = { version = "%(version)s", built = 1795794259, build = "1.60.1.99999", cap = 60, '
                'addon = "0.0.1", site = "https://example.invalid" }\n',
    'QuestForever.lua': 'ns.qfQuests = {\n[1]="Forever Title|10|0|Kill 5 rats.|n100|n100|7|1|0|9|a|9|",\n'
                        '[2]="Both|20|18|Do it.|n100|n101|3|0|0|0||0|",\n}\n'
                        'ns.qfNpcNames = { [100] = "Giver" }\nns.qfNpcSpots = { [100] = "nos1qy" }\n'
                        'ns.qfPoi = { [1] = { s = "nos1qy", e = "nos1qy", o = { [1] = "nos1qy nos1qy" } } }\n'
                        'ns.qfItemSrc = {}\nns.qfSeen = {}\nns.qfTwin = {}\nns.qfRemoved = {}\nns.qfItems = { [500] = "Rat Tail" }\n',
    'QuestClassic.lua': 'ns.qcQuests = {\n[2]="Both|21|18|a|0|77|||0|n100|n101|i500:6||||",\n'
                        '[3]="Classic Only|30|25|h|0|178|||0|n102|n102|c103:4||g||",\n}\n'
                        'ns.qcNpc = { [102] = "Classic Npc|nos1qy" }\nns.qcItem = { [500] = "n103:25" }\n',
    'QuestQuestie.lua': 'ns.qqQuests = { [4] = "Questie New|40|38|1023|n104|n104|i500:1|nt||" }\n'
                        'ns.qqNpc = {}\nns.qqObj = {}\nns.qqItem = {}\n',
    'QuestRates.lua': 'ns.qrItem = { [500] = "n103:2550:200;n105:1000:12" }\n',
    'QuestCompletist.lua': 'ns.qkQuests = { [9] = "secret" }\n',
}


def write_fixture(root, version, change=None):
    os.makedirs(os.path.join(root, 'data'), exist_ok=True)
    files = dict(FIXTURE)
    if change:
        files.update(change)
    entries = []
    for name, body in sorted(files.items()):
        raw = (HEAD + body % {'version': version} if name == 'Meta.lua' else HEAD + body).encode()
        with open(os.path.join(root, 'data', name), 'wb') as f:
            f.write(raw)
        entries.append({'path': 'Data/' + name, 'url': 'downloads/addon-data/%s?v=1' % name,
                        'sha256': hashlib.sha256(raw).hexdigest(), 'bytes': len(raw)})
    manifest = {'addon': {'version': '0.0.1'}, 'data': {'version': version, 'files': entries},
                'site': 'https://example.invalid'}
    with open(os.path.join(root, 'manifest.json'), 'w') as f:
        json.dump(manifest, f)
    return manifest


def run_cli(*argv):
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        code = forever_data.main(list(argv))
    text = out.getvalue()
    try:
        return code, json.loads(text)
    except ValueError:
        return code, text


def test_records(tmp):
    root = os.path.join(tmp, 'flat')
    write_fixture(root, 'v1')
    cache = os.path.join(tmp, 'cache')
    db = fdb_source.load(root, cache)
    q1 = db.quest(1)
    check('quest 1 found', q1 and q1['known_in'] == ['QuestForever.lua'], q1)
    check('quest 1 title from forever', q1['fields']['title'] == {'value': 'Forever Title', 'source': 'forever',
                                                                    'forever_evidence': True, 'conflict': False})
    check('min level 0 = unknown', 'min_level' not in q1['fields'])
    check('poi decoded', q1['fields']['client_poi']['value']['start'] == [{'map': 1432, 'x': 34.1, 'y': 46.6}])
    q2 = db.quest(2)
    lv = q2['fields']['level']
    check('forever beats cmangos', lv['value'] == 20 and lv['source'] == 'forever' and lv['conflict'], lv)
    check('all values listed', [a['source'] for a in lv['all']] == ['forever', 'cmangos'], lv)
    q3 = db.quest(3)
    check('classic only: no evidence', q3['forever_evidence'] is False and
          q3['fields']['title']['source'] == 'cmangos', q3)
    q4 = db.quest(4)
    check('questie new layer is evidence', q4['forever_evidence'] and q4['new_in_forever'] is True, q4)
    check('unknown quest', db.quest(999) is None)
    check('ids', db.ids('quest') == [1, 2, 3, 4], db.ids('quest'))
    check('ids forever-only', db.ids('quest', forever_only=True) == [1, 2, 4], db.ids('quest', True))
    check('QuestCompletist never used', all('QuestCompletist.lua' not in (db.quest(i) or {}).get('known_in', [])
                                            for i in (1, 9)) and db.quest(9) is None)
    loot = db.loot(500, by='item')
    check('loot rows', [(r['source'], r.get('npc')) for r in loot] ==
          [('forever', 103), ('forever', 105), ('cmangos', 103)], loot)
    check('chance in percent', loot[0]['chance_pct'] == 25.5 and loot[0]['samples'] == 200, loot[0])
    rates = db.rates(2)
    check('rates from objectives', rates['items'][0]['item'] == 500 and len(rates['items'][0]['measured']) == 2,
          rates)
    n = db.npc(100)
    check('npc starts quests', n['fields']['starts_quests']['value'] == [1, 2], n['fields'].get('starts_quests'))
    hits = db.search('rat')
    check('search', any(h['kind'] == 'item' and h['id'] == 500 for h in hits), hits)
    # cache: a second load reads the cache
    db2 = fdb_source.load(root, cache)
    db2.quest(1)
    check('cache hit', db2.cache.hits >= 1, (db2.cache.hits, db2.cache.misses))
    check('cache keeps int keys', db2.table('QuestForever', 'qfQuests').get(1) is not None)
    # CLI
    code, out = run_cli('fdb', 'quest', '1', '3', '--fdb-dir', root, '--cache', cache)
    check('cli quest', code == 0 and out['sources']['foreverdb']['credit'] ==
          'Data from ForeverDB.net, build 1.60.1.99999' and out['data'][1]['forever_evidence'] is False, out)
    code, out = run_cli('fdb', 'status', '--fdb-dir', root, '--cache', cache)
    check('cli status', code == 0 and out['data']['counts']['ok'] == len(FIXTURE), out)
    code, out = run_cli('fdb', 'get', 'QuestCompletist', '--fdb-dir', root, '--no-cache')
    check('get warns on QuestCompletist', code == 0 and any('not GPL' in w for w in out['warnings']), out)
    code, out = run_cli('fdb', 'get', 'QuestForever', 'qfQuests', 'nope', '--fdb-dir', root)
    check('get bad path', code == 1 and out['error']['code'] == 'path_not_found', out)
    # diff
    root2 = os.path.join(tmp, 'flat2')
    write_fixture(root2, 'v2', {'QuestClassic.lua': FIXTURE['QuestClassic.lua'].replace('Classic Only|30', 'Classic Only|31')
                                .replace('[3]=', '[5]="New|1|1|a|0|77|||0|n102|n102|||||",\n[3]=')})
    code, out = run_cli('fdb', 'diff', root, root2, '--kind', 'quest', '--cache', cache)
    k = out['data']['kinds']['quest'] if code == 0 else {}
    check('diff', k.get('added_ids') == [5] and k.get('changed_ids') == [{'id': 3, 'fields': ['level']}], out)
    return root


class _Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a):
        pass


def test_update(tmp, seed):
    site = os.path.join(tmp, 'site')
    os.makedirs(os.path.join(site, 'downloads', 'addon-data'))
    stage = os.path.join(tmp, 'stage')
    m = write_fixture(stage, 'v2', {'QuestRates.lua': 'ns.qrItem = { [500] = "n103:5000:400" }\n',
                                    'Extra.lua': 'ns.extra = { 1 }\n'})
    for e in m['data']['files']:
        name = e['path'][5:]
        with open(os.path.join(stage, 'data', name), 'rb') as f, \
                open(os.path.join(site, 'downloads', 'addon-data', name), 'wb') as g:
            g.write(f.read())
    with open(os.path.join(site, 'downloads', 'addon-manifest.json'), 'w') as f:
        json.dump(m, f)
    os.makedirs(os.path.join(tmp, 'html', 'downloads'))
    with open(os.path.join(tmp, 'html', 'downloads', 'addon-manifest.json'), 'w') as f:
        f.write('<!doctype html><title>Just a moment</title>')
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(_Quiet, directory=tmp))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    base = 'http://127.0.0.1:%d/site/' % srv.server_address[1]
    try:
        inst = os.path.join(tmp, 'inst')
        code, out = run_cli('fdb', 'update', '--fdb-dir', inst, '--seed', seed, '--base-url', base, '--dry-run')
        d = out.get('data', {}) if code == 0 else {}
        check('dry run plan', d.get('added') == ['Extra.lua'] and d.get('changed') == ['Meta.lua', 'QuestRates.lua']
              and d.get('old_version') == 'v1' and not os.path.exists(inst), out)
        code, out = run_cli('fdb', 'update', '--fdb-dir', inst, '--seed', seed, '--base-url', base)
        d = out.get('data', {}) if code == 0 else {}
        check('update switched', d.get('switched') and sorted(d.get('downloaded', [])) ==
              ['Extra.lua', 'Meta.lua', 'QuestRates.lua'] and d.get('copied') == len(FIXTURE) - 2, out)
        check('current', fdb_store.resolve(inst).version == 'v2')
        code, out = run_cli('fdb', 'update', '--fdb-dir', inst, '--base-url', base)
        check('up to date', code == 0 and out['data']['up_to_date'] is True, out)
        code, out = run_cli('fdb', 'status', '--fdb-dir', inst)
        check('status versioned', code == 0 and out['data']['layout'] == 'versioned' and
              out['data']['counts']['ok'] == len(FIXTURE) + 1, out)
        code, out = run_cli('fdb', 'update', '--fdb-dir', inst, '--base-url', base.replace('/site/', '/html/'))
        check('manifest_not_json', code == 1 and out['error']['code'] == 'manifest_not_json', out)
        code, out = run_cli('fdb', 'update', '--fdb-dir', seed, '--base-url', base)
        check('flat refused', code == 1 and out['error']['code'] == 'layout_flat', out)
        # a manifest whose sha256 is wrong: nothing switches
        m['data']['version'] = 'v3'
        m['data']['files'][0]['sha256'] = '0' * 64
        with open(os.path.join(site, 'downloads', 'addon-manifest.json'), 'w') as f:
            json.dump(m, f)
        code, out = run_cli('fdb', 'update', '--fdb-dir', inst, '--base-url', base)
        check('sha mismatch', code == 1 and out['error']['code'] == 'sha_mismatch' and
              fdb_store.resolve(inst).version == 'v2' and sorted(os.listdir(os.path.join(inst, 'versions'))) == ['v2'],
              out)
    finally:
        srv.shutdown()


def test_schema():
    code, out = run_cli('schema', 'list')
    cmds = {c['command'] for c in out['data']} if code == 0 else set()
    want = {'fdb ' + c for c in ('status', 'update', 'files', 'get', 'quest', 'npc', 'item', 'object', 'loot',
                                 'rates', 'rares', 'vendor', 'ids', 'search', 'diff')}
    check('schema list', want <= cmds, sorted(want - cmds))


def main():
    test_lualite()
    with tempfile.TemporaryDirectory(prefix='fdb_smoke_') as tmp:
        os.environ['FOREVER_DATA_CACHE'] = os.path.join(tmp, 'cache')
        seed = test_records(tmp)
        test_update(tmp, seed)
    test_schema()
    print('%d failed' % len(FAILS) if FAILS else 'all passed')
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
