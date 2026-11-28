#!/usr/bin/env python3
"""Generate sql/custom/world files that set quest money rewards from the Forever sources.

    python3 -I tools/forever_data/quest_money_sql.py --conf <worldserver.conf> --out-dir sql/custom/world \
        --two-source-file YYYY_MM_DD_NN_world_forever_quest_money_sources.sql \
        --fdb-only-file YYYY_MM_DD_NN_world_forever_quest_money_fdb_only.sql --report <report.json>

Reads only (the world DB through check.Core / ReadOnlyMySQL, the client DB2, the ForeverDB data and the Wowhead crawl
store); writes the two SQL files and a JSON report. Re-run it after new Wowhead pages were crawled: fdb-only quests
that Wowhead now confirms move to the two-source file.

Second and later passes: run it against a copy of the world DB on which the files of the earlier passes are applied
(--conf with that copy's WorldDatabaseInfo) and give it new file names (--after names the earlier files in the
headers). It then emits only what is still missing, so the new files never conflict with the earlier ones: the final
state after all files is the two-source value (or the fdb-only value).

What ours pays (Quest::MoneyValue, Player::RewardQuest):
- a quest_classic_money row: max(RewardMoney, 0) at every level (a negative RewardMoney is a cost); at max level
  RewardMoneyMaxLevel is added (instead of xp);
- no row: QuestMoneyReward[quest level].Difficulty[RewardMoneyDifficulty] * RewardMoneyMultiplier, the quest level
  from quest_template_classic_level.QuestLevel (> 0) or the ContentTuning; at max level RewardBonusMoney is added.

Rules (user decisions of 2026-11-28):
- two_source: ForeverDB (Forever evidence) and Wowhead Forever (listed page) give the same amount and ours pays
  something else: set the sources' amount (guarded UPDATE of RewardMoney; no row: insert one with
  RewardMoneyMaxLevel = RewardBonusMoney, so the max-level bonus stays what it was).
- fdb_only: ours pays 0 (a row with RewardMoney 0, or no row and the core computes 0; such a quest gets a row with
  RewardMoneyMaxLevel = RewardBonusMoney), only ForeverDB has an amount, ForeverDB players_seen > 10 and no sign that
  the amount was seen at max level only: set it (guarded UPDATE). Everything else is listed in the report.
- ours > 0 and only ForeverDB differs: report only.
- ForeverDB money without Forever evidence (CMaNGOS / Classic only): never used (group cmangos_only).
"""
import argparse
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import check  # noqa: E402
import common  # noqa: E402
import fdb_source  # noqa: E402
import wowhead_source  # noqa: E402

MAX_LEVEL = 60
MIN_PLAYERS = 10        # fdb-only: players_seen must be greater than this


def f32(x):
    return struct.unpack('<f', struct.pack('<f', float(x)))[0]


def fdb_field(rec, name):
    v = check.fval(rec, name)
    return v


def load_ours(core):
    q = {}
    for r in core.q('SELECT ID, HEX(LogTitle), ContentTuningID, RewardMoneyDifficulty, RewardMoneyMultiplier, '
                    'RewardBonusMoney FROM quest_template'):
        q[int(r[0])] = {'id': int(r[0]), 'title': check._unhex(r[1]), 'ct': check._int(r[2]),
                        'diff': check._int(r[3]), 'mult': check._float(r[4]), 'bonus': check._int(r[5]),
                        'level': None, 'row': None}
    for r in core.q('SELECT ID, QuestLevel FROM quest_template_classic_level'):
        if int(r[0]) in q:
            q[int(r[0])]['level'] = check._int(r[1])
    for r in core.q('SELECT ID, RewardMoney, RewardMoneyMaxLevel FROM quest_classic_money'):
        if int(r[0]) in q:
            q[int(r[0])]['row'] = (check._int(r[1]), check._int(r[2]))
    return q


def money_table(core):
    rows = dict(core.db2('QuestMoneyReward') or {})
    # hotfixes override the client rows
    try:
        cols = core.q('SHOW COLUMNS FROM quest_money_reward', hotfix=True)
        names = [c[0] for c in cols]
        for r in core.q('SELECT * FROM quest_money_reward', hotfix=True):
            d = dict(zip(names, r))
            i = int(d['ID'])
            rows[i] = {'ID': i, **{'Difficulty%d' % (k + 1): check._int(d.get('Difficulty%d' % (k + 1))) or 0
                                   for k in range(10)}}
    except common.ToolError:
        pass
    return rows


def computed_money(o, qmr, ct_rows):
    """(copper, note) the core pays below max level for a quest without a quest_classic_money row."""
    level = o['level'] if o['level'] and o['level'] > 0 else None
    note = 'quest_template_classic_level %s' % level
    if level is None:
        ct = (ct_rows or {}).get(o['ct'] or 0)
        if not ct:
            return None, 'no classic level and no ContentTuning %s' % o['ct']
        if ct.get('MinLevel') != ct.get('MaxLevel'):
            return None, 'ContentTuning %s scales %s-%s' % (o['ct'], ct.get('MinLevel'), ct.get('MaxLevel'))
        level = ct.get('MaxLevel')
        note = 'ContentTuning %s level %s' % (o['ct'], level)
    row = qmr.get(level)
    d = o['diff'] or 0
    if not row or not 0 <= d < 10:
        return 0, note + ', no QuestMoneyReward row'
    return int(row.get('Difficulty%d' % (d + 1), 0) * f32(o['mult'] or 0)), note + ', difficulty %d' % d


def max_level_signs(f, row):
    """Reasons to believe the ForeverDB amount was seen at max level (RewardMoney + RewardMoneyMaxLevel)."""
    signs = []
    low = fdb_field(f, 'lowest_level_completed')
    xps = fdb_field(f, 'xp_seen') or {}
    if low is not None and low >= MAX_LEVEL:
        signs.append('lowest_level_completed %s' % low)
    if xps and xps.get('level') is not None and xps['level'] >= MAX_LEVEL:
        signs.append('xp_seen at level %s' % xps['level'])
    if xps and xps.get('xp') == 0:
        signs.append('xp_seen 0')
    money = fdb_field(f, 'money')
    if row and row[1] and money in (row[1], max(row[0], 0) + row[1]):
        signs.append('amount equals our RewardMoney + RewardMoneyMaxLevel (%d)' % row[1])
    return signs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p = common.default_paths()
    ap.add_argument('--conf', default=check.default_conf())
    ap.add_argument('--fdb-dir', default=p['fdb_dir'])
    ap.add_argument('--wh-raw', default=p['wh_raw'])
    ap.add_argument('--cache', default=p['cache'])
    ap.add_argument('--out-dir', required=True)
    ap.add_argument('--two-source-file', required=True)
    ap.add_argument('--fdb-only-file', required=True)
    ap.add_argument('--report', required=True)
    ap.add_argument('--wh-date', default=None, help='date of the Wowhead crawl for the SQL header')
    ap.add_argument('--after', action='append', default=[],
                    help='earlier file of this generator already applied to the DB of --conf (header note)')
    a = ap.parse_args(argv)

    core = check.Core(a.conf)
    db = fdb_source.load(a.fdb_dir, a.cache)
    wh = wowhead_source.load(a.wh_raw, a.cache)
    info = db.source_info()['foreverdb']
    build = info.get('build')
    ours = load_ours(core)
    qmr = money_table(core)
    ct_rows = core.db2('ContentTuning')

    ids = sorted((set(db.ids('quest', forever_only=True)) | set(wh.ids('quest'))) & set(ours))
    rep = {k: [] for k in ('two_source', 'two_source_same', 'two_source_cost', 'two_source_no_compute',
                           'sources_disagree', 'fdb_only_set', 'fdb_only_few_players', 'fdb_only_max_level',
                           'fdb_only_cost', 'fdb_only_no_row', 'fdb_only_ours_paid', 'wh_only_differs',
                           'cmangos_only')}
    for qid in ids:
        o = ours[qid]
        f = db.quest(qid)
        w = wh.quest(qid, de=False)
        wl = w if check.wh_listed(w) else None
        fm = fdb_field(f, 'money') or None
        wm = ((wl or {}).get('rewards') or {}).get('money') or None
        # ForeverDB money that is not Forever evidence (CMaNGOS / Classic)
        fraw = None if fm else (((f or {}).get('fields') or {}).get('money') or {}).get('value') or None
        if not fm and not wm and not fraw:
            continue
        row = o['row']
        if row is not None:
            eff, how = max(row[0], 0), 'quest_classic_money RewardMoney %d' % row[0]
        else:
            eff, how = computed_money(o, qmr, ct_rows)
            how = 'no row, core computes %s (%s)' % (eff, how)
        e = {'id': qid, 'title': o['title'], 'ours': eff, 'ours_how': how, 'row': row, 'foreverdb': fm,
             'wowhead': wm, 'players_seen': fdb_field(f, 'players_seen'),
             'lowest_level_completed': fdb_field(f, 'lowest_level_completed'), 'xp_seen': fdb_field(f, 'xp_seen'),
             'bonus': o['bonus']}
        if fm and wm:
            if fm != wm:
                rep['sources_disagree'].append(e)
            elif row is not None and row[0] < 0:
                rep['two_source_cost'].append(e)
            elif eff is None:
                rep['two_source_no_compute'].append(e)
            elif eff == fm:
                rep['two_source_same'].append(e)
            else:
                e['new'] = fm
                rep['two_source'].append(e)
        elif fm:
            if row is None and eff != 0:
                rep['fdb_only_no_row'].append(e)
            elif row is not None and row[0] < 0:
                rep['fdb_only_cost'].append(e)
            elif eff > 0:
                if eff != fm:
                    rep['fdb_only_ours_paid'].append(e)
            else:
                e['max_level_signs'] = max_level_signs(f, row)
                if e['max_level_signs']:
                    rep['fdb_only_max_level'].append(e)
                elif not (e['players_seen'] or 0) > MIN_PLAYERS:
                    rep['fdb_only_few_players'].append(e)
                else:
                    e['new'] = fm
                    rep['fdb_only_set'].append(e)
        elif wm:
            if eff is not None and eff != wm:
                e['foreverdb_no_evidence'] = fraw
                rep['cmangos_only' if fraw else 'wh_only_differs'].append(e)
        elif fraw and eff is not None and eff != fraw:
            e['foreverdb_no_evidence'] = fraw
            rep['cmangos_only'].append(e)

    credit = 'Data from ForeverDB.net, build %s (GPL-3.0)' % build
    whdate = a.wh_date or (wh.sources()['wowhead'].get('newest_page') or '')[:10]

    def stmt(e):
        old = e['row']
        t = (e['title'] or '').replace('\n', ' ')
        if old is not None:
            return ['-- %d %s: %d -> %d' % (e['id'], t, old[0], e['new']),
                    'UPDATE `quest_classic_money` SET `RewardMoney`=%d WHERE `ID`=%d AND `RewardMoney`=%d;'
                    % (e['new'], e['id'], old[0])]
        return ['-- %d %s: %s -> %d' % (e['id'], t, e['ours_how'], e['new']),
                'DELETE FROM `quest_classic_money` WHERE `ID`=%d;' % e['id'],
                'INSERT INTO `quest_classic_money` (`ID`,`RewardMoney`,`RewardMoneyMaxLevel`) VALUES (%d,%d,%d);'
                % (e['id'], e['new'], e['bonus'] or 0)]

    two = [
        '-- WoW Forever quest money rewards where ForeverDB and Wowhead Forever agree and ours paid something else.',
        '-- %s: QuestGuide money (source flag forever = Forever evidence).' % credit,
        '-- Wowhead Forever (www.wowhead.com/forever quest pages, crawl of %s): reward money of the listed page.' % whdate,
        '-- Ours: quest_classic_money.RewardMoney (Quest::MoneyValue pays max(RewardMoney, 0) at every level; at max',
        '-- level RewardMoneyMaxLevel is added). Quests without a row paid QuestMoneyReward[level].Difficulty *',
        '-- RewardMoneyMultiplier (client QuestMoneyReward.db2); they get a row with the sources\' amount and',
        '-- RewardMoneyMaxLevel = quest_template.RewardBonusMoney (the max-level bonus they had). Only RewardMoney is',
        '-- changed; UPDATEs are guarded on the old value. Generated by tools/forever_data/quest_money_sql.py.',
        '-- Safe to run again.', '']
    after = (['-- Generated against a world DB on which these earlier files are already applied:'] +
             ['--   %s' % n for n in a.after] +
             ['-- Only what is still missing after them is set here (no overlap with them).', '']) if a.after else []
    if after:
        two[-1:-1] = after[:-1]
    for e in rep['two_source']:
        two += stmt(e)
    fdb = [
        '-- WoW Forever quest money rewards that only ForeverDB records (no Wowhead Forever page with money) for',
        '-- quests ours paid nothing for (quest_classic_money.RewardMoney 0, or no row and the core computes 0: they',
        '-- get a row with RewardMoneyMaxLevel = quest_template.RewardBonusMoney).',
        '-- %s: QuestGuide money (source flag forever).' % credit,
        '-- Taken only when more than %d players recorded the quest (QuestForever players_seen) and nothing hints'
        % MIN_PLAYERS,
        '-- that it was seen at max level only (lowest level completed and xp_seen level below %d, xp_seen > 0,'
        % MAX_LEVEL,
        '-- amount not our RewardMoney + RewardMoneyMaxLevel). RewardMoneyMaxLevel stays. UPDATEs are guarded on the',
        '-- old value. Generated by tools/forever_data/quest_money_sql.py. Safe to run again.', '']
    if after:
        fdb[-1:-1] = after[:-1]
    for e in rep['fdb_only_set']:
        fdb += stmt(e)
    for name, lines in ((a.two_source_file, two), (a.fdb_only_file, fdb)):
        with open(os.path.join(a.out_dir, name), 'w', encoding='utf-8', newline='\n') as fh:
            fh.write('\n'.join(lines) + '\n')
    summary = {k: len(v) for k, v in rep.items()}
    with open(a.report, 'w', encoding='utf-8') as fh:
        json.dump({'generated': common.now(), 'foreverdb': info, 'wowhead': wh.sources()['wowhead'],
                   'core': core.info(), 'summary': summary, 'groups': rep}, fh, indent=1, default=str)
    print(json.dumps(summary, indent=1))
    core.close()


if __name__ == '__main__':
    main()
