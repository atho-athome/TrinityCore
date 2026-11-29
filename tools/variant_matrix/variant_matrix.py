#!/usr/bin/env python3
"""Variant matrix: what each variant (retail / forever / classic) of this core does, where every value comes from and
how far it is verified, as one HTML page.

    python3 -I tools/variant_matrix/variant_matrix.py --repo . --out ~/variant-matrix
    python3 -I tools/variant_matrix/variant_matrix.py --repo . --out ~/variant-matrix --no-db --no-dbcache --no-quests

Reads only: the source tree, git, the config files and DBCache.bin files named in variants.yaml, the databases of
each instance (SELECT in a READ ONLY session) and the saved `./trinity-cli data check ... --save` results
(<FOREVER_DATA_CACHE or ~/.cache/forever_data>/check/*.json; --forever-data-dir, --no-forever-data). Manual verification comes from doc/matrix/verification.yaml.
Writes <out>/matrix.json and <out>/index.html, and a compact snapshot of the run to <out>/history/ (trend and
"changes since the last run"; --history DIR, --no-history, --history-keep N). --publish DIR copies index.html and
matrix.json to DIR afterwards (e.g. a folder Apache serves).
"""
import argparse
import collections
import datetime
import fnmatch
import json
import os
import shutil
import sys

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import collectors  # noqa: E402
import forever_checks  # noqa: E402
import quests  # noqa: E402
import glossary  # noqa: E402
import history  # noqa: E402
import render  # noqa: E402
import sources  # noqa: E402

AREAS = ['Regeln', 'Code-Weichen', 'Skripte', 'SQL', 'Hotfix-Pushes', 'Config', 'Hotfix-Blöcke', 'Tabellen'] + quests.AREAS + [forever_checks.AREA, 'Manuell']


def expand(p):
    return os.path.abspath(os.path.expanduser(p)) if p else p


def cell(status, reason='', value=None, auto=True, **kw):
    c = dict(status=status, reason=reason, auto=auto)
    if value is not None:
        c['value'] = value
    c.update({k: v for k, v in kw.items() if v not in (None, '', [], {})})
    return c


class Matrix:
    def __init__(self, variants):
        self.variants = variants
        self.rows = []
        self.by_id = {}

    def add(self, rid, area, title, cells, sub='', link=None, details=None, tags=()):
        r = dict(id=rid, area=area, title=title, sub=sub, link=link, cells=cells, details=details or {},
                 tags=list(tags))
        self.rows.append(r)
        self.by_id[rid] = r
        return r


# ------------------------------------------------------------------------------------------------------------- builders

def add_rules(m, repo, log):
    for e in collectors.rules(repo):
        name = e['name'] + ('#%d' % e['overload'] if e['overload'] else '')
        rid = 'rule.%s.%s' % (e['group'], name)
        fv, rt = e['impl'].get('forever'), e['impl'].get('retail')
        cells = {'retail': cell('upstream', 'Rules/Retail behält das upstream-Verhalten', auto=True,
                                file=rt and '%s:%d' % (rt['file'], rt['line']))}
        if not fv:
            cells['forever'] = cell('missing', 'keine Forever-Implementierung gefunden')
        elif rt and fv['norm'] == rt['norm']:
            cells['forever'] = cell('upstream', 'gleicher Code wie Retail', file='%s:%d' % (fv['file'], fv['line']))
        else:
            c = sources.classify(fv['comments'])
            cells['forever'] = cell(c['status'], c['reason'], file='%s:%d' % (fv['file'], fv['line']),
                                    signals=c['signals'], flags=c['flags'])
        last = log.get(fv['file']) if fv else None
        m.add(rid, 'Regeln', '%s::%s' % (e['group'], e['name']), cells, sub=e['doc'],
              link='%s:%d' % (e['header'], e['line']),
              details={'Signatur': '%s %s(%s) const' % (e['ret'], e['name'], e['params']),
                       'Forever-Kommentare': fv['comments'] if fv else '',
                       'Forever-Umfang': '%d Zeilen' % fv['lines'] if fv else '',
                       'Retail-Umfang': '%d Zeilen' % rt['lines'] if rt else '',
                       'Letzter Commit (Forever-Datei)': ' '.join(last['last']) if last else ''},
              tags=[e['group']])


def add_gates(m, repo):
    for g in collectors.gates(repo):
        txt = ', '.join('%d× %s' % (n, k) for k, n in g['counts'].items())
        top = g['file'].split('/')[3] if g['file'].count('/') > 3 else ''
        m.add('gate.' + g['file'], 'Code-Weichen', os.path.basename(g['file']),
              {'retail': cell('upstream', 'Retail-Zweig der Weiche'),
               'forever': cell('info', 'Forever-Zweig: ' + txt, value=txt)},
              sub=os.path.dirname(g['file']), link=g['file'],
              details={'Zeilen': ', '.join(str(x) for x in g['lines'])}, tags=[top])


def add_scripts(m, repo, log):
    for s in collectors.scripts(repo):
        c = sources.classify(s['head'] + ' ' + s['comments'])
        last = log.get(s['file'])
        m.add('script.' + s['file'], 'Skripte', os.path.basename(s['file']),
              {'retail': cell('na', 'an Forever-IDs gebunden'),
               'forever': cell(c['status'], c['reason'], value='%d Registrierungen' % s['registrations'],
                               signals=c['signals'], flags=c['flags'])},
              sub=s['head'][:300] or os.path.dirname(s['file']), link=s['file'],
              details={'Zeilen': s['lines'], 'Letzter Commit': ' '.join(last['last']) if last else '',
                       'Commits': last['count'] if last else 0},
              tags=[s['file'].split('/')[5] if s['file'].count('/') > 5 else 'Classic'])


def add_sql(m, repo, log, instances):
    for f in collectors.sql_custom(repo):
        lg = log.get(f['path'])
        first = lg['first'] if lg else ('', '', '')
        area_tag = first[2].split(':')[0] if ':' in first[2] else f['db']
        if f['empty']:
            fc = cell('na', 'leer (DO 0), Inhalt in eine spätere Datei gewandert')
        else:
            c = sources.classify(f['head'] + '\n' + (lg['last'][2] if lg else ''))
            fc = cell(c['status'], c['reason'], signals=c['signals'], flags=c['flags'])
        # applied per instance of each variant
        for inst in instances:
            upd = (inst.get('db') or {}).get('updates', {}).get(f['db'])
            if upd is None:
                continue
            u = upd.get(f['file'])
            if not u:
                state = 'ausstehend'
            elif u['hash'].upper() != f['sha1']:
                state = 'geändert seit Anwendung (%s)' % u['ts']
            else:
                state = 'angewendet %s' % u['ts']
            target = fc if inst['variant'] == 'forever' else None
            if target is not None:
                target.setdefault('instances', {})[inst['name']] = state
        if f['scope'] == 'forever':
            rc = cell('na', 'Forever-Datei')
        else:
            rc = cell('unknown', 'Name ohne forever/classic: läuft auf jeder DB mit diesem updates_include, '
                                 'also auch auf einer Retail-DB (common/forever-Trennung offen)')
        flags = (['DDL'] if f['ddl'] else []) + ([] if f['scope'] == 'forever' else ['gemeinsam?'])
        m.add('sql.%s.%s' % (f['db'], f['file'][:-4]), 'SQL', f['topic'], {'forever': fc, 'retail': rc},
              sub=f['head'].split('\n')[0][:300], link=f['path'],
              details={'Kopfkommentar': f['head'], 'Datei': f['path'], 'DB': f['db'],
                       'Hinzugefügt': ' '.join(first) if lg else '', 'Letzte Änderung': ' '.join(lg['last']) if lg else '',
                       'SHA1': f['sha1']},
              tags=[f['db'], area_tag] + flags)


def add_config(m, cfg_keys, instances, variants):
    def wanted(k):
        for p in cfg_keys:
            if fnmatch.fnmatchcase(k, p):
                return True
        return False
    keys = collections.OrderedDict()
    for inst in instances:
        for server in ('worldserver', 'bnetserver'):
            c = inst.get('conf', {}).get(server)
            if not c:
                continue
            for k, v in c['values'].items():
                d = c['dist'].get(k) if c['dist'] else None
                if wanted(k) or d != v:
                    keys.setdefault((server, k), None)
    for server, k in keys:
        cells = {}
        details = {}
        for vk in [v['key'] for v in variants]:
            vals = {}
            for inst in instances:
                if inst['variant'] != vk:
                    continue
                c = inst.get('conf', {}).get(server)
                if not c:
                    continue
                v = c['values'].get(k)
                d = c['dist'].get(k) if c['dist'] else None
                vals[inst['name']] = dict(value=collectors.redact(k, v) if v is not None else None,
                                          dist=collectors.redact(k, d) if d is not None else None,
                                          line=c['lines'].get(k), file=c['path'])
            if vals:
                shown = '; '.join('%s: %s' % (n, x['value']) for n, x in vals.items())
                diff = any(x['value'] != x['dist'] for x in vals.values())
                cells[vk] = cell('info', 'weicht von .conf.dist ab' if diff else 'wie .conf.dist', value=shown,
                                 instances={n: '%s (dist: %s)' % (x['value'], x['dist']) for n, x in vals.items()})
                for n, x in vals.items():
                    details['%s (%s)' % (n, server)] = '%s:%s' % (x['file'], x['line'])
        m.add('config.%s.%s' % (server, k), 'Config', k, cells, sub=server, details=details, tags=[server])


def add_hotfix_blocks(m, instances):
    for inst in instances:
        hd = (inst.get('db') or {}).get('hotfix_data')
        if not hd:
            continue
        blocks = collections.defaultdict(lambda: dict(n=0, ids=set(), status=collections.Counter(),
                                                       builds=collections.Counter(), uid_bad=0))
        for hid, uid, th, rid, st, vb in hd:
            b = blocks[hid // 1000 * 1000]
            b['n'] += 1
            b['ids'].add(hid)
            b['status'][st] += 1
            b['builds'][vb] += 1
            if uid and uid != hid + 1395720000:
                b['uid_bad'] += 1
        for start in sorted(blocks):
            b = blocks[start]
            st = ', '.join('%s×%d' % ({1: 'Valid', 2: 'Removed', 3: 'Invalid', 4: 'NotPublic'}.get(k, k), n)
                           for k, n in sorted(b['status'].items()))
            vb = ', '.join('%s×%d' % (k, n) for k, n in b['builds'].most_common(4))
            rid = 'hfblock.%d' % start
            r = m.by_id.get(rid) or m.add(rid, 'Hotfix-Blöcke', '%d–%d' % (start, start + 999), {},
                                          sub='hotfix_data-Id-Block', tags=['hotfix_data'])
            r['cells'].setdefault(inst['variant'], cell('info', '', value='', instances={}))
            c = r['cells'][inst['variant']]
            c.setdefault('instances', {})[inst['name']] = '%d Zeilen, %d Ids, Status %s, Build %s%s' % (
                b['n'], len(b['ids']), st, vb, ', UniqueId abweichend: %d' % b['uid_bad'] if b['uid_bad'] else '')
            c['value'] = '%d Zeilen' % b['n']
            if b['status'].get(3):
                c.setdefault('flags', []).append('Status 3')


def add_tables(m, instances):
    for inst in instances:
        for db, tabs in ((inst.get('db') or {}).get('tables') or {}).items():
            for t, n in tabs.items():
                rid = 'table.%s.%s' % (db, t)
                r = m.by_id.get(rid) or m.add(rid, 'Tabellen', t, {}, sub=db, tags=[db])
                c = r['cells'].setdefault(inst['variant'], cell('info', '', instances={}))
                c.setdefault('instances', {})[inst['name']] = '%d Zeilen' % n
                c['value'] = '%d' % n


def add_pushes(m, caches, pushes):
    for p in pushes:
        if p['same'] == p['records']:
            c = cell('confirmed', 'alle %d Records mit Blizzards Status in hotfix_data' % p['records'])
        elif p['same'] or p['other']:
            c = cell('partial', '%d/%d übernommen, %d mit anderem Status, %d fehlen' % (
                p['same'], p['records'], p['other'], p['absent']))
        else:
            c = cell('missing', 'kein Record in hotfix_data (kann schon im Client stecken oder eine Antwort auf eine '
                                'Client-Anfrage sein: prüfen mit tools/client_diff/dbcache.py classify)')
        c['value'] = '%d/%d' % (p['same'], p['records'])
        details = {'Records': p['records'], 'Blizzard-Status': json.dumps(p['statuses']),
                   'Tabellen': json.dumps(p['tables'], ensure_ascii=False),
                   'Records (Auszug)': '\n'.join('%s %d status %d -> %s %s' % (
                       d['table'], d['rid'], d['status'], d['ours'], d['our_ids'] or '') for d in p['detail'][:60])}
        if p.get('classes'):
            c, details = classified_push(p, details)
        tables = ', '.join('%s×%d' % kv for kv in list(p['tables'].items())[:6])
        m.add('push.%d' % p['push'], 'Hotfix-Pushes', 'Push %d' % p['push'],
              {'forever': c, 'retail': cell('na', 'Forever-Client-Push')}, sub=tables, details=details,
              tags=list(p['tables'])[:3])


DETAIL_LINES = 250  # record lines per push in the detail view (matrix.json size); counts per table are always complete


def classified_push(p, details):
    """Cell and details of a wave from the record categories of collectors.dbcache_classify."""
    k = collections.Counter(p['classes'])
    lab = collectors.CATEGORY_LABEL
    done, opened, unclear = k['ok'] + k['client'], k['open'], k['unclear']
    counted = done + opened + unclear
    parts = ', '.join('%d %s' % (k[x], lab[x]) for x in ('ok', 'client', 'open', 'unclear', 'na') if k[x])
    if not counted:
        c = cell('na', 'kein Hotfix zu übernehmen: ' + parts)
    elif not opened and not unclear:
        c = cell('confirmed', parts)
    elif not done and not unclear:
        c = cell('missing', parts)
    elif not done and not opened:
        c = cell('unknown', parts)
    else:
        c = cell('partial', parts)
    c['value'] = '%d/%d' % (done, counted) + (' (+%d Antw.)' % k['na'] if k['na'] else '')
    if unclear:
        c.setdefault('flags', []).append('%d prüfen' % unclear)
    d = dict(details)
    d.pop('Records (Auszug)', None)
    d['Klassen (dbcache.py classify)'] = parts
    d['Klassen je Tabelle'] = '\n'.join('%s: %d' % kv for kv in p['class_tables'].items())
    rows = p['class_detail']
    d['Records (offen zuerst)'] = '\n'.join('%s %d status %d -> %s | %s%s' % (
        x['table'], x['rid'], x['status'], lab[x['cat']], x['note'],
        ' (neuer: Push %d)' % x['newest'] if x.get('newest') not in (None, p['push']) else '')
        for x in rows[:DETAIL_LINES]) + ('\n… %d weitere' % (len(rows) - DETAIL_LINES) if len(rows) > DETAIL_LINES else '')
    return c, d


def classify_caches(repo, vkey, paths, instances, hd, cache_dir, step, warnings):
    """Record classification of the variant's caches against the first instance with a hotfixes DB and a DataDir;
    None (simple counting) when there is none or it fails."""
    for inst in instances:
        ws = inst.get('conf', {}).get('worldserver', {}).get('values') or {}
        info = collectors.db_info(ws, 'HotfixDatabaseInfo')
        if inst['variant'] != vkey or not info or not (inst.get('db') or {}).get('hotfix_data'):
            continue
        step('dbcache classify %s (%s)' % (vkey, inst['name']))
        t0 = datetime.datetime.now()
        try:
            res, errs = collectors.dbcache_classify(
                repo, paths, ws.get('DataDir'), info, hd, (inst['db'].get('updates') or {}).get('hotfixes'),
                expand(cache_dir), log=step)
        except Exception as e:  # noqa: BLE001  the classification is optional, the matrix falls back to counting
            warnings.append('%s: Klassifizierung der Hotfix-Pushes fehlgeschlagen (%s), nur Zählung' % (vkey, e))
            return None
        warnings += ['%s: %s' % (vkey, e) for e in errs]
        step('dbcache classify %s: %.1f s' % (vkey, (datetime.datetime.now() - t0).total_seconds()))
        return res or None
    warnings.append('%s: keine Instanz mit Hotfixes-DB und DataDir, Hotfix-Pushes nur gezählt' % vkey)
    return None


# ------------------------------------------------------------------------------------------------------- verification

def apply_verification(m, path, variant_keys):
    if not os.path.exists(path):
        return 0, []
    data = yaml.safe_load(open(path, encoding='utf8')) or {}
    n, problems = 0, []
    for fid, entry in data.items():
        if not isinstance(entry, dict):
            problems.append('%s: kein Mapping' % fid)
            continue
        r = m.by_id.get(fid)
        if r is None:
            r = m.add(fid, entry.get('area') or 'Manuell', entry.get('title') or fid, {}, sub=entry.get('sub', ''),
                      tags=['manuell'])
            if entry.get('area') and entry['area'] not in AREAS:
                AREAS.append(entry['area'])
        for vk, v in entry.items():
            if vk not in variant_keys:
                continue
            if not isinstance(v, dict):
                problems.append('%s.%s: kein Mapping' % (fid, vk))
                continue
            st = v.get('status')
            if st and st not in sources.STATUSES:
                problems.append('%s.%s: unbekannter Status %r' % (fid, vk, st))
                st = None
            old = r['cells'].get(vk, {})
            c = dict(old)
            c['auto_status'] = old.get('status')
            if st:
                c['status'] = st
                c['reason'] = v.get('source') or v.get('note') or 'manuell gesetzt'
            c['auto'] = False
            for k in ('source', 'note', 'evidence', 'ingame', 'value'):
                if k in v:
                    c[k] = v[k] if not isinstance(v[k], (datetime.date,)) else v[k].isoformat()
            if isinstance(c.get('ingame'), dict):
                c['ingame'] = {k: (x.isoformat() if isinstance(x, datetime.date) else x) for k, x in c['ingame'].items()}
            c.setdefault('status', 'unknown')
            r['cells'][vk] = c
            n += 1
    return n, problems


# ---------------------------------------------------------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--repo', default='.')
    ap.add_argument('--config', help='variants.yaml (default: next to this script)')
    ap.add_argument('--verification', help='verification.yaml (default: <repo>/doc/matrix/verification.yaml)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--no-db', action='store_true', help='do not query the instance databases')
    ap.add_argument('--no-dbcache', action='store_true', help='do not read DBCache.bin files')
    ap.add_argument('--no-classify', action='store_true',
                    help='hotfix waves: only count hotfix_data rows, no record classification (dbcache.py classify)')
    ap.add_argument('--classify-cache', default=os.path.join(os.environ.get('XDG_CACHE_HOME') or '~/.cache',
                                                             'variant_matrix'),
                    help='folder for the cached record classification (default: %(default)s)')
    ap.add_argument('--no-quests', action='store_true', help='skip the quest sweep (areas Quests, Quests (Zonen), Inhalt)')
    ap.add_argument('--no-forever-data', action='store_true',
                    help='skip the area Forever-Daten (saved ./trinity-cli data check results)')
    ap.add_argument('--forever-data-dir', default=forever_checks.default_dir(),
                    help='forever_data cache folder that holds check/<kind>.json (env FOREVER_DATA_CACHE, '
                         'default %(default)s)')
    ap.add_argument('--forever-data-max-age', type=float, default=7.0,
                    help='warn when a saved check result is older (days, default %(default)s)')
    ap.add_argument('--forever-data-top', type=int, default=forever_checks.TOP_DEFAULT,
                    help='actionable findings per kind in matrix.json and on the page (default %(default)s)')
    ap.add_argument('--history', help='snapshot folder (default: <out>/history)')
    ap.add_argument('--no-history', action='store_true', help='neither read nor write snapshots (no trend, no diff)')
    ap.add_argument('--history-keep', type=int, default=200, help='snapshots to keep (default 200, 0 = all)')
    ap.add_argument('--publish', help='copy index.html and matrix.json to this folder after writing')
    a = ap.parse_args()
    repo = os.path.abspath(a.repo)
    cfg = yaml.safe_load(open(a.config or os.path.join(os.path.dirname(os.path.abspath(__file__)), 'variants.yaml'),
                              encoding='utf8'))
    variants = cfg['variants']
    vkeys = [v['key'] for v in variants]
    warnings = []

    def step(msg):
        print('..', msg, file=sys.stderr, flush=True)

    # instances: configs and databases
    instances = []
    for inst in cfg.get('instances') or []:
        inst = dict(inst)
        inst['conf'] = {}
        for server in ('worldserver', 'bnetserver'):
            p = expand(inst.get(server))
            if not p:
                continue
            vals, lines = collectors.parse_conf(p)
            if vals is None:
                warnings.append('%s: %s fehlt' % (inst['name'], p))
                continue
            dist, _ = collectors.parse_conf(p + '.dist')
            inst['conf'][server] = dict(path=p, values=vals, lines=lines, dist=dist or {})
        ws = inst['conf'].get('worldserver', {}).get('values', {})
        want = next((v.get('ruleset') for v in variants if v['key'] == inst['variant']), None)
        have = ws.get('Game.Ruleset', 'forever (Default)')
        if want and ws and have.split()[0] != want:
            warnings.append('%s: Game.Ruleset = %s, Variante %s erwartet %s' % (inst['name'], have, inst['variant'], want))
        if not a.no_db and inst.get('database', True) and ws:
            step('database %s' % inst['name'])
            dbs = {k: collectors.db_info(ws, '%sDatabaseInfo' % n) for k, n in
                   (('auth', 'Login'), ('world', 'World'), ('characters', 'Character'), ('hotfixes', 'Hotfix'))}
            inst['db'] = collectors.collect_database(dbs, cfg.get('tables') or {})
            warnings += ['%s: %s' % (inst['name'], e) for e in inst['db']['errors']]
        instances.append(inst)

    m = Matrix(variants)
    step('git log')
    log = collectors.git_file_log(repo, ['sql/custom', collectors.RULES_DIR, 'src/server/scripts/Custom/Classic'])
    step('rules')
    add_rules(m, repo, log)
    step('gates')
    add_gates(m, repo)
    step('scripts')
    add_scripts(m, repo, log)
    step('sql/custom')
    add_sql(m, repo, log, instances)
    step('config')
    add_config(m, cfg.get('config_keys') or [], instances, variants)
    step('hotfix_data')
    add_hotfix_blocks(m, instances)
    add_tables(m, instances)
    if not a.no_db and not a.no_quests:
        quests.add_quests(m, cell, repo, instances, variants, warnings, step)
    caches = []
    if not a.no_dbcache:
        for v in variants:
            paths = [expand(p) for p in v.get('dbcache') or []]
            if not paths:
                continue
            hd = next((i['db'].get('hotfix_data') for i in instances
                       if i['variant'] == v['key'] and i.get('db') and i['db'].get('hotfix_data')), None)
            if hd is None:
                warnings.append('%s: DBCache ohne hotfix_data einer Instanz, Abdeckung nicht berechenbar' % v['key'])
                continue
            classified = None
            if not a.no_classify:
                classified = classify_caches(repo, v['key'], paths, instances, hd, a.classify_cache, step, warnings)
            step('dbcache %s' % v['key'])
            data_dir = next((d for d in ((i.get('conf', {}).get('worldserver', {}).get('values') or {}).get('DataDir')
                                         for i in instances if i['variant'] == v['key']) if d), None)
            cs, pushes = collectors.dbcache_pushes(repo, paths, hd, classified, data_dir)
            caches += [dict(c, variant=v['key']) for c in cs]
            add_pushes(m, cs, pushes)
    fdata = None
    if not a.no_forever_data:
        step('forever data %s' % expand(a.forever_data_dir))
        fdata = forever_checks.collect(expand(a.forever_data_dir), a.forever_data_max_age, a.forever_data_top)
        forever_checks.add_rows(m, cell, fdata, cfg.get('instances') or [], variants)
        warnings += fdata.pop('warnings')
    ver = expand(a.verification) if a.verification else os.path.join(repo, 'doc/matrix/verification.yaml')
    n, problems = apply_verification(m, ver, vkeys)
    warnings += ['verification.yaml: ' + p for p in problems]
    if fdata:
        forever_checks.mark_verified(fdata, m.by_id)

    # planned variants: one n/a cell everywhere, so the column is visible
    for v in variants:
        if v.get('planned'):
            for r in m.rows:
                r['cells'].setdefault(v['key'], cell('na', 'Variante geplant'))

    summary = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
    for r in m.rows:
        for vk, c in r['cells'].items():
            summary[vk][r['area']][c['status']] += 1
            if c.get('ingame'):
                summary[vk][r['area']]['_ingame'] += 1

    out = dict(generated=datetime.datetime.now().isoformat(timespec='seconds'), git=collectors.git_head(repo),
               variants=variants, areas=[x for x in AREAS if any(r['area'] == x for r in m.rows)],
               statuses=sources.STATUSES, signals=sources.SIGNAL_LABELS, glossary=glossary.GLOSSARY,
               instances=[dict(name=i['name'], variant=i['variant'], realm=i.get('realm'),
                               configs={s: c['path'] for s, c in i['conf'].items()},
                               databases={k: (collectors.db_info(i['conf'].get('worldserver', {}).get('values'), n) or {}
                                              ).get('db') for k, n in (('auth', 'Login'), ('world', 'World'),
                                                                       ('characters', 'Character'), ('hotfixes', 'Hotfix'))},
                               build_info=(i.get('db') or {}).get('build_info'),
                               realms=(i.get('db') or {}).get('realms')) for i in instances],
               caches=caches, manual_entries=n, verification_file=os.path.relpath(ver, repo),
               forever_data=fdata or dict(enabled=False),
               warnings=warnings, summary={k: {a: dict(c) for a, c in v.items()} for k, v in summary.items()},
               rows=m.rows)
    os.makedirs(expand(a.out), exist_ok=True)
    mode = '+'.join([x for x, on in (('no-db', a.no_db), ('no-dbcache', a.no_dbcache),
                                          ('no-classify', a.no_classify), ('no-quests', a.no_quests),
                                          ('no-forever-data', a.no_forever_data)) if on]) or 'full'
    hdir = expand(a.history) if a.history else os.path.join(expand(a.out), 'history')
    out['history'], snap = history.build(hdir, mode, out, enabled=not a.no_history)
    with open(os.path.join(expand(a.out), 'matrix.json'), 'w', encoding='utf8') as f:
        json.dump(out, f, ensure_ascii=False, indent=0)
    with open(os.path.join(expand(a.out), 'index.html'), 'w', encoding='utf8') as f:
        f.write(render.page(out))
    print('%d rows, %d manual entries, %d warnings -> %s' % (len(m.rows), n, len(warnings),
                                                            os.path.join(expand(a.out), 'index.html')))
    if snap is not None:
        name = history.write(hdir, snap, a.history_keep)
        h = out['history']
        print('history: %s (%s), %s' % (os.path.join(hdir, name), mode, '%d changes since %s' % (
            h['total_changes'], h['previous']['file']) if h['previous'] else 'first snapshot of this mode'))
    if a.publish:
        pub = expand(a.publish)
        os.makedirs(pub, exist_ok=True)
        for fn in ('index.html', 'matrix.json'):
            tmp = os.path.join(pub, '.%s.tmp' % fn)
            shutil.copyfile(os.path.join(expand(a.out), fn), tmp)
            os.replace(tmp, os.path.join(pub, fn))
        print('published -> %s' % pub)
    for w in warnings:
        print('warning:', w, file=sys.stderr)


if __name__ == '__main__':
    main()
