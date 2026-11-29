"""Content gaps: the quest sweep of tools/quest_health run read-only against each Forever instance's world database.

Areas:
  Quests          one row per quest with a finding (id quest.<id>): "missing" for a hard gap (ender, kill, item, object,
                  area trigger, "go there" quest without completion), "partial" when only the map area (quest_poi) is
                  missing. A finding whose id is named in the C++ scripts is flagged "C++?": code may cover it.
  Quests (Zonen)  one row per zone / quest sort (id questzone.<sort>): quests checked, quests with a finding. A zone
                  without a finding is "unknown", not "confirmed": no data gap found says nothing about whether the data
                  matches the original. Only doc/matrix/verification.yaml sets "confirmed".
  Inhalt          counts per instance (quests, Classic levels, spawns, loot tables, vendors): info rows.

The quest_health checks themselves are imported (quest_health.sweep), not re-implemented. The database is read through
collectors.ReadOnlyMySQL (0600 defaults file, READ ONLY session, SELECT/SHOW only).
"""
import collections
import os
import sys
import time

import collectors

AREAS = ['Quests', 'Quests (Zonen)', 'Inhalt']
HARD = ('ender', 'kill', 'item', 'object', 'trigger', 'no-objective')
KIND_LABEL = {'ender': 'Abgeber', 'kill': 'Kill', 'item': 'Item', 'object': 'Objekt', 'trigger': 'Areatrigger',
              'no-objective': 'ohne Abschluss', 'marker': 'Kartenmarker'}

# Inhalt: label, SQL (one number), on the world database
CONTENT = [
    ('quests', 'Quests (quest_template)', 'SELECT COUNT(*) FROM quest_template'),
    ('classic_level', 'Quests mit Classic-Level', 'SELECT COUNT(*) FROM quest_template_classic_level'),
    ('quest_poi', 'Quests mit Kartenbereich (quest_poi)', 'SELECT COUNT(DISTINCT QuestID) FROM quest_poi'),
    ('creature', 'Kreatur-Spawns (creature)', 'SELECT COUNT(*) FROM creature'),
    ('gameobject', 'Objekt-Spawns (gameobject)', 'SELECT COUNT(*) FROM gameobject'),
    ('creature_loot', 'Kreatur-Loottabellen', 'SELECT COUNT(DISTINCT Entry) FROM creature_loot_template'),
    ('gameobject_loot', 'Objekt-Loottabellen', 'SELECT COUNT(DISTINCT Entry) FROM gameobject_loot_template'),
    ('vendor', 'Händler (npc_vendor)', 'SELECT COUNT(DISTINCT entry) FROM npc_vendor'),
    ('smart_scripts', 'SmartAI-Zeilen', 'SELECT COUNT(*) FROM smart_scripts'),
]


class WorldDb:
    """The interface quest_health.sweep expects (rows / ints / has_table), on top of ReadOnlyMySQL."""

    def __init__(self, con, name):
        self.con, self.name = con, name
        self.queries = 0

    def rows(self, sql):
        self.queries += 1
        return [r for r in self.con.query(sql, self.name) if r != ['']]

    def ints(self, sql):
        return {int(r[0]) for r in self.rows(sql) if r[0] not in ('', 'NULL')}

    def has_table(self, name):
        return bool(self.rows("SHOW TABLES LIKE '%s'" % name.replace("'", '')))


def _import_quest_health(repo):
    sys.path.insert(0, os.path.join(repo, 'tools', 'quest_health'))
    import quest_health  # noqa: E402  (functions only; main() is not run)
    return quest_health


def _db2_folder(data_dir):
    for loc in ('enUS', 'deDE'):
        p = os.path.join(data_dir or '', 'dbc', loc)
        if data_dir and os.path.isdir(p):
            return p
    return None


def _sort_names(repo, data_dir):
    """{QuestSortID: name}: AreaTable for zones (> 0), QuestSort for the negative ids; German when the client has it."""
    sys.path.insert(0, os.path.join(repo, 'tools', 'client_diff'))
    from wdc5 import Schemas, read_db2  # noqa: E402
    names = {}
    for loc in ('deDE', 'enUS'):
        base = os.path.join(data_dir or '', 'dbc', loc)
        if not data_dir or not os.path.isdir(base):
            continue
        sch = Schemas(repo)
        try:
            for r in read_db2(os.path.join(base, 'AreaTable.db2'), sch)[0].values():
                names.setdefault(r['ID'], r.get('AreaName') or r.get('ZoneName') or '')
            for r in read_db2(os.path.join(base, 'QuestSort.db2'), sch)[0].values():
                names.setdefault(-r['ID'], r.get('SortName') or '')
        except (OSError, ValueError, KeyError):
            pass
        break
    return names


def collect(repo, ws_values):
    """Runs the sweep for one instance. Returns a dict or raises RuntimeError (database) / OSError (files)."""
    info = collectors.db_info(ws_values, 'WorldDatabaseInfo')
    if not info:
        raise RuntimeError('WorldDatabaseInfo fehlt')
    data_dir = ws_values.get('DataDir')
    db2 = _db2_folder(data_dir)
    qh = _import_quest_health(repo)
    con = collectors.ReadOnlyMySQL(info)
    try:
        db = WorldDb(con, info['db'])
        t0 = time.time()
        res = qh.sweep(db, repo, db2)
        res['seconds'] = time.time() - t0
        res['levels'] = {int(r[0]): int(r[1]) for r in db.rows('SELECT ID, QuestLevel FROM quest_template_classic_level')} \
            if db.has_table('quest_template_classic_level') else {}
        res['content'] = {}
        for key, _, sql in CONTENT:
            try:
                res['content'][key] = int(db.rows(sql)[0][0])
            except (RuntimeError, IndexError, ValueError):
                res['content'][key] = None
        res['queries'] = db.queries
    finally:
        con.close()
    res['db2'] = db2
    res['world'] = info['db']
    res['severity'] = qh.SEVERITY
    res['sort_names'] = _sort_names(repo, data_dir)
    return res


def _worse(a, b):
    order = ['missing', 'partial', 'unknown']
    return a if order.index(a) <= order.index(b) else b


def add_quests(m, cell, repo, instances, variants, warnings, step):
    """Adds the Quests / Quests (Zonen) / Inhalt rows for every instance of a variant with ruleset forever."""
    fv_keys = {v['key'] for v in variants if v.get('ruleset') == 'forever'}
    other = [v['key'] for v in variants if v['key'] not in fv_keys and not v.get('planned')]
    def na(why='Quest-Prüfung nur gegen Forever-Welt-DBs (Quests mit Classic-Level)'):
        return {k: cell('na', why) for k in other}
    for inst in instances:
        if inst['variant'] not in fv_keys or not inst.get('database', True):
            continue
        ws = inst.get('conf', {}).get('worldserver', {}).get('values')
        if not ws:
            continue
        step('quests %s' % inst['name'])
        try:
            res = collect(repo, ws)
        except (RuntimeError, OSError, ValueError) as e:
            warnings.append('%s: Quest-Prüfung fehlgeschlagen: %s' % (inst['name'], str(e)[:300]))
            continue
        step('quests %s: %d geprüft, %d Befunde, %.1f s' % (inst['name'], res['startable'], len(res['findings']),
                                                             res['seconds']))
        if not res['db2']:
            warnings.append('%s: kein DB2-Ordner unter DataDir, Zauber- und Areatrigger-Prüfungen übersprungen'
                            % inst['name'])
        _add_instance(m, cell, inst, res, na)


def _zone(res, sort):
    if sort == 0:
        return 'ohne Zone'
    n = res['sort_names'].get(sort)
    return n if n else ('Zone %d' % sort if sort > 0 else 'Kategorie %d' % sort)


def _add_instance(m, cell, inst, res, na):
    vk, name, sev = inst['variant'], inst['name'], res['severity']
    per_quest = collections.defaultdict(list)
    for f in res['findings']:
        per_quest[f[1]].append(f)

    # one row per quest with a finding
    for qid, fs in sorted(per_quest.items()):
        title, sort = fs[0][2], fs[0][3]
        kinds = list(dict.fromkeys(f[4] for f in fs))
        hard = [f for f in fs if f[4] in HARD]
        in_code = [f for f in fs if f[0] > sev[f[4]]]
        script = next((f[6].split(' (id ')[0] for f in fs if f[6] and not f[6].startswith('(id ')), '')
        if hard:
            status = 'missing'
            reason = '; '.join('%s: %s' % (KIND_LABEL[f[4]], f[5]) for f in hard[:3])
        else:
            status = 'partial'
            reason = 'abschließbar, aber ohne Kartenbereich (quest_poi)'
        flags = (['C++?'] if in_code else []) + (['Skript: ' + script] if script else [])
        if in_code or script:
            reason += ' — ein C++-Skript kann das abdecken, im Spiel prüfen'
        lvl = res['levels'].get(qid)
        rid = 'quest.%d' % qid
        r = m.by_id.get(rid)
        c = cell(status, reason, value=', '.join(KIND_LABEL[k] for k in kinds), flags=flags,
                 instances={name: '; '.join(f[4] for f in fs)})
        if r is None:
            details = {'Quest-ID': qid, 'Zone/QuestSortID': '%s (%d)' % (_zone(res, sort), sort),
                       'Classic-Level': lvl if lvl is not None else '',
                       'Skript (Quest/Geber/Abgeber)': script,
                       'Befunde': '\n'.join('[%s] %s%s' % (f[4], f[5], ' — %s' % f[6] if f[6] else '') for f in fs),
                       'Quelle': 'tools/quest_health/quest_health.py gegen %s (%s), DB2 %s' % (
                           res['world'], name, res['db2'] or 'keine'),
                       'Wowhead Forever': 'https://www.wowhead.com/forever/quest=%d' % qid}
            m.add(rid, 'Quests', title or 'Quest %d' % qid, dict(na(), **{vk: c}),
                  sub='%s · Stufe %s' % (_zone(res, sort), lvl if lvl is not None else '?'), details=details,
                  tags=kinds + (['C++?'] if in_code else []) + [_zone(res, sort)])
        else:   # a second instance of the same variant
            old = r['cells'].get(vk)
            if old:
                old['status'] = _worse(old['status'], status)
                old.setdefault('instances', {})[name] = c['instances'][name]
            else:
                r['cells'][vk] = c

    # one row per zone: checked quests and those with a finding
    zones = collections.defaultdict(lambda: dict(checked=0, hard=0, marker=0, in_code=0))
    for qid, q in res['checked'].items():
        z = zones[q['sort']]
        z['checked'] += 1
        fs = per_quest.get(qid)
        if fs:
            if any(f[4] in HARD for f in fs):
                z['hard'] += 1
            else:
                z['marker'] += 1
            if any(f[0] > sev[f[4]] for f in fs):
                z['in_code'] += 1
    for sort, z in sorted(zones.items(), key=lambda kv: (-(kv[1]['hard']), -kv[1]['checked'])):
        found = z['hard'] + z['marker']
        val = '%d geprüft, %d mit Befund' % (z['checked'], found)
        if z['hard']:
            st, why = 'missing', '%d Quests mit Datenlücke, %d nur ohne Kartenmarker' % (z['hard'], z['marker'])
        elif z['marker']:
            st, why = 'partial', '%d Quests ohne Kartenmarker, sonst keine Datenlücke' % z['marker']
        else:
            st, why = 'unknown', ('keine Datenlücke gefunden — das ist nicht "bestätigt"; bestätigt wird nur über '
                                  'doc/matrix/verification.yaml')
        rid = 'questzone.%d' % sort
        c = cell(st, why, value=val, flags=['%d C++?' % z['in_code']] if z['in_code'] else [],
                 instances={name: '%s (%d Datenlücke, %d Marker)' % (val, z['hard'], z['marker'])})
        r = m.by_id.get(rid)
        if r is None:
            m.add(rid, 'Quests (Zonen)', _zone(res, sort), dict(na(), **{vk: c}),
                  sub='QuestSortID %d' % sort, details={'Geprüft': z['checked'], 'Mit Datenlücke': z['hard'],
                                                        'Nur Kartenmarker fehlt': z['marker'],
                                                        'Davon ID in C++-Skripten': z['in_code']},
                  tags=['Zone' if sort > 0 else 'Kategorie'])
        else:
            old = r['cells'].setdefault(vk, c)
            if old is not c:
                old['status'] = _worse(old['status'], st)
                old.setdefault('instances', {})[name] = c['instances'][name]

    # Inhalt: counts per instance
    counts = list(res['content'].items()) + [
        ('quests_checked', res['startable']), ('quests_found', len(per_quest)),
        ('quests_hard', sum(1 for fs in per_quest.values() if any(f[4] in HARD for f in fs)))]
    labels = dict((k, l) for k, l, _ in CONTENT)
    labels.update(quests_checked='Quests geprüft (startbar, mit Classic-Level)', quests_found='Quests mit Befund',
                  quests_hard='Quests mit Datenlücke (ohne reine Marker)')
    for key, n in counts:
        rid = 'content.%s' % key
        r = m.by_id.get(rid) or m.add(rid, 'Inhalt', labels[key], na('keine Instanz dieser Variante'), sub='Welt-DB',
                                      details={'Quest-Prüfung': '%.1f s, %d Abfragen (%s)' % (
                                          res['seconds'], res['queries'], name)},
                                      tags=['Zähler'])
        c = r['cells'].setdefault(vk, cell('info', '', instances={}))
        c.setdefault('instances', {})[name] = 'n/a' if n is None else str(n)
        c['value'] = '; '.join('%s: %s' % kv for kv in c['instances'].items()) if len(c['instances']) > 1 else \
            ('n/a' if n is None else str(n))
