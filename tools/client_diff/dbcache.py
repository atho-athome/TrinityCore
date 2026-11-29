"""Read a client's DBCache.bin (Blizzard's hotfix pushes as the client stored them) and compare it with the client DB2
files and our hotfixes database.

DBCache.bin (`_forever_/Cache/ADB/<locale>/DBCache.bin`), format XFTH version 9:
    file header, 44 bytes: 'XFTH', uint32 version (9), uint32 build, 32 byte hash
    entries:   'XFTH', uint32 region, uint32 push id, uint32 unique id, uint32 TableHash, int32 RecordId,
               uint32 size, uint32 status (1 Valid, 2 RecordRemoved, 3 Invalid, 4 NotPublic), then size bytes of record
The record is in hotfix layout, the same bytes DB2StorageBase::WriteRecord sends: the meta fields of DB2Metadata.h in
order (the id only when the meta has it in the data, the parent/relation field last), every element at its full type
width, strings inline and zero terminated. A trailing remainder is optional data (e.g. a TactKey id); it is reported.

TableHash is Storm's SStrHash of the table name (checked against every 71139 DB2 header).
Entries with push id == unique id (2^24 and up, and 0xFFFFFFFF, in the 71139 cache) are not pushes but cached replies
to the client's own record queries (DBQueryBulk): status 3 there means "the server has no such record". The file is in
push id order; for a record with several entries the highest push id wins (ties: the later entry), see `order` in the
classify summary.

Field names and the SQL tables/columns come from our own source (DB2Metadata.h, DB2LoadInfo.h, HotfixDatabase.cpp), so
a decoded record lines up with the hotfixes row the worldserver would load. The file is untrusted data: it is only
parsed, never executed. Run with python3 -I.

    python3 -I tools/client_diff/dbcache.py summary  --repo . --cache DBCache.bin
    python3 -I tools/client_diff/dbcache.py show     --repo . --cache DBCache.bin --table SpellName --rid 408258 \
        [--db2 dbc/deDE] [--hotfixes hotfixes.sql.gz]
    python3 -I tools/client_diff/dbcache.py classify --repo . --cache DBCache.bin --db2 dbc/deDE \
        --hotfixes hotfixes.sql.gz --out dbcache-out [--skip-push 114344] [--tables Item,ItemSparse]
"""
import argparse
import collections
import json
import os
import re
import sqlite3
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wdc5  # noqa: E402
import sqldump  # noqa: E402

STATUS = {1: 'Valid', 2: 'RecordRemoved', 3: 'Invalid', 4: 'NotPublic'}

_SSTR = [0x486E26EE, 0xDCAA16B3, 0xE1918EEF, 0x202DAFDB, 0x341C7DC7, 0x1C365303, 0x40EF2D37, 0x65FD5E49,
         0xD6057177, 0x904ECE93, 0x1C38024F, 0x98FD323B, 0xE3061AE7, 0xA39B0FA1, 0x9797F25F, 0xE4444563]


def table_hash(name):
    """Storm SStrHash (case insensitive), which is what DB2 headers and hotfix_data.TableHash carry."""
    seed, shift = 0x7FED7FED, 0xEEEEEEEE
    for ch in name.upper().encode():
        seed = ((_SSTR[ch >> 4] - _SSTR[ch & 15]) ^ (shift + seed)) & 0xFFFFFFFF
        shift = (ch + seed + 33 * shift + 3) & 0xFFFFFFFF
    return seed or 1


# ---------------------------------------------------------------------------------------------------------------- cache

def read_dbcache(path):
    """Returns (header, entries). Entry: dict(pos, region, push, unique, th, rid, size, status, data)."""
    d = open(path, 'rb').read()
    if d[:4] != b'XFTH':
        raise ValueError('%s: not an XFTH file' % path)
    version, build = struct.unpack_from('<II', d, 4)
    if version != 9:
        raise ValueError('%s: XFTH version %d, only 9 is known' % (path, version))
    hdr = dict(version=version, build=build, hash=d[12:44].hex(), size=len(d))
    p, ents = 44, []
    while p + 32 <= len(d):
        magic, region, push, unique, th, rid, size, status = struct.unpack_from('<4sIIIIiII', d, p)
        if magic != b'XFTH' or p + 32 + size > len(d):
            raise ValueError('%s: bad entry at offset %d' % (path, p))
        ents.append(dict(pos=p, region=region, push=push, unique=unique, th=th, rid=rid, size=size, status=status,
                         data=d[p + 32:p + 32 + size]))
        p += 32 + size
    hdr['trailing'] = len(d) - p
    return hdr, ents


# -------------------------------------------------------------------------------------------------------------- layouts

# tables the client knows (their names are in Wow.exe, hashed with table_hash) but ships no DB2 file for, so neither the
# meta nor the file names name them; they turn up in DBCache.bin pushes (found by hashing Wow.exe's identifier strings)
NAMES_WITHOUT_FILE = ('AuctionHouseRedirect', 'ModelProperties', 'RaceStat', 'WorldState')


class Layouts:
    """Everything the repo says about a DB2 table: meta (hotfix layout), field names, the hotfix SQL table, whether the
    worldserver keeps a store for it (else only hotfix_blob can carry a push)."""

    def __init__(self, repo):
        self.repo = repo
        self.sch = wdc5.Schemas(repo)
        base = repo + '/src/server/game/DataStores/'
        self.by_hash = {table_hash(n): n for n in list(self.sch.meta) + list(NAMES_WITHOUT_FILE)}
        # stores the server loads: file name -> LoadInfo struct
        self.stores = {}
        txt = open(base + 'DB2Stores.cpp', encoding='utf8').read()
        for m in re.finditer(r'^DB2Storage<\w+>\s+\w+\("(\w+)\.db2", &(\w+)LoadInfo::Instance\)', txt, re.M):
            self.stores[m.group(1)] = m.group(2)
        # LoadInfo struct -> statement enum
        txt = open(base + 'DB2LoadInfo.h', encoding='utf8').read()
        self.stmt = {}
        for m in re.finditer(r'struct (\w+)LoadInfo\s*\{.*?Instance\{[^}]*?(HOTFIX_SEL_\w+)\s*\}', txt, re.S):
            self.stmt[m.group(1)] = m.group(2)
        # statement enum -> (table, columns), (locale table, columns); the first PrepareStatement is the Forever one
        txt = open(repo + '/src/server/database/Database/Implementation/HotfixDatabase.cpp', encoding='utf8').read()
        self.sql, self.sql_locale = {}, {}

        def parse(sqltxt):
            q = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', sqltxt))
            m = re.match(r'\s*SELECT (.*?) FROM `?(\w+)', q, re.S)
            return m.group(2), [c.strip().strip('`') for c in m.group(1).split(',')]
        for m in re.finditer(r'(PrepareStatement|PREPARE_LOCALE_STMT)\((HOTFIX_SEL_\w+?),\s*(".*?),\s*CONNECTION_SYNCH',
                             txt, re.S):
            kind, enum, body = m.groups()
            if kind == 'PrepareStatement':
                if enum not in self.sql and not enum.endswith('_LOCALE'):
                    self.sql[enum] = parse(body)
            elif enum not in self.sql_locale:
                self.sql_locale[enum] = parse(body)

    def add_file_names(self, db2dir):
        """Tables the client has but our source has no meta for (a new table): name them from the file names."""
        for f in os.listdir(db2dir):
            if f.endswith('.db2'):
                self.by_hash.setdefault(table_hash(f[:-4]), f[:-4])

    def has_meta(self, table):
        return table in self.sch.meta

    def name(self, th):
        return self.by_hash.get(th)

    def has_store(self, table):
        return table in self.stores

    def sql_table(self, table):
        """(table, columns, locale table, locale columns) or None for a table without a hotfix SQL table."""
        li = self.stores.get(table)
        enum = self.stmt.get(li) if li else None
        if not enum or enum not in self.sql:
            return None
        t, cols = self.sql[enum]
        lt, lcols = self.sql_locale.get(enum, (None, []))
        return t, cols, lt, lcols

    def field_list(self, table):
        """Ordered [(name, type, signed, in_data)]: the id first when the meta keeps it outside the data, then the meta
        fields (arrays flattened) in hotfix/LoadInfo order."""
        meta = self.sch.meta[table]
        idname, names = wdc5._flat_names(self.sch, table)
        out = []
        if meta['index'] == -1:
            out.append((idname, 'FT_INT', False, False))
        for (t, n, s), nm in zip(meta['fields'], names):
            for k in range(n):
                out.append((nm[k], t, s, True))
        return out


def _f32(b, o):
    return struct.unpack_from('<f', b, o)[0]


def decode(lay, table, data, rid):
    """Decode one hotfix-layout record. Returns (fields as ordered list of (name, value), leftover bytes, error)."""
    out, q = [], 0
    try:
        for name, t, s, in_data in lay.field_list(table):
            if not in_data:
                out.append((name, rid))
                continue
            if t in ('FT_STRING', 'FT_STRING_NOT_LOCALIZED'):
                k = data.index(b'\0', q)
                out.append((name, data[q:k].decode('utf8', 'replace')))
                q = k + 1
            elif t == 'FT_FLOAT':
                out.append((name, round(_f32(data, q), 6)))
                q += 4
            else:
                sz = wdc5.FT_SIZE[t]
                if q + sz > len(data):
                    raise IndexError('record too short')
                out.append((name, int.from_bytes(data[q:q + sz], 'little', signed=s)))
                q += sz
    except (ValueError, IndexError) as e:
        return out, data[q:], 'decode error at byte %d: %s' % (q, e)
    return out, data[q:], None


def field_types(lay, table):
    return {n: (t, s) for n, t, s, _ in lay.field_list(table)}


def same_value(a, b, t):
    """Compare a decoded value with a client/SQL value of field type t."""
    if a is None or b is None:
        return a == b
    if t == 'FT_FLOAT':
        a, b = float(a), float(b)
        return a == b or abs(a - b) <= 1e-5 * max(1.0, abs(a), abs(b))
    if t.startswith('FT_STRING'):
        return str(a) == str(b)
    bits = wdc5.FT_SIZE[t] * 8
    try:
        return (int(a) & ((1 << bits) - 1)) == (int(b) & ((1 << bits) - 1))
    except (TypeError, ValueError):
        return False


def row_diff(lay, table, dec, other):
    """{field: [ours, other]} for the fields where other (a client row or an SQL row with the same names) differs."""
    ft = field_types(lay, table)
    diff = {}
    for n, v in dec:
        if n not in other:
            continue
        if not same_value(v, other[n], ft[n][0]):
            diff[n] = [v, other[n]]
    return diff


# ----------------------------------------------------------------------------------------------------- client DB2 rows

def encrypted_ids(path):
    """Record ids that sit in encrypted (not decrypted) sections of a WDC5 file: the client has them, but we cannot read
    them."""
    d = open(path, 'rb').read()
    H = 136
    rc, fc, rs, sts, th, lh, minid, maxid, loc, flags, idxf, tfc, bpo, lcc, fsis, cds, pds, sc = \
        struct.unpack_from('<4I2I3I2H7I', d, H)
    p = H + 68
    out = set()
    for _ in range(sc):
        tact, fo, nr, ssz, ore, idl, rel, omc, cc = struct.unpack_from('<Q8I', d, p)
        p += 40
        if not tact or tact == wdc5.DECRYPTED_TACT_ID:
            continue
        ids_o = ore if flags & 1 else fo + nr * rs + ssz
        if idl:
            out.update(struct.unpack_from('<%dI' % (idl // 4), d, ids_o))
    return out


class Client:
    def __init__(self, lay, db2dir):
        self.lay, self.dir, self.cache, self.samples = lay, db2dir, {}, {}

    def set_samples(self, recs):
        """the newest status-1 record of every cache record ({(th, rid): entries}): what raw_check fits widths on"""
        self.samples = collections.defaultdict(list)
        for (th, rid), es in recs.items():
            e = newest(es)
            if e['status'] == 1 and e['data'] and self.lay.name(th):
                self.samples[self.lay.name(th)].append((rid, e['data']))

    def rows(self, table):
        if table not in self.cache:
            path = os.path.join(self.dir, table + '.db2')
            if not os.path.exists(path):
                self.cache[table] = None
            else:
                rows, info = wdc5.read_db2(path, self.lay.sch, table)
                self.cache[table] = (rows, encrypted_ids(path), info)
        return self.cache[table]

    def raw_check(self, table, rid, data, samples=None):
        """Compare a cache record of a table without a usable meta (client-only table or a meta that does not fit the
        client file) with the client's record, using the layout of the client file itself: uncompressed fields keep
        their stored width, compressed ones are 1, 2, 4 or 8 bytes wide in the hotfix layout. The widths are fitted
        on samples (all status-1 records of the table: [(rid, data)], the record itself when none are given) and
        must be the same for every record. Returns 'same', 'differs', 'lacks' (client has no such record),
        'has' (no data given, the client has the record), 'encrypted' or None (no client file, sparse file, or no width fit: cannot be compared)."""
        key = ('raw', table)
        if key not in self.cache:
            path = os.path.join(self.dir, table + '.db2')
            self.cache[key] = wdc5.read_raw(path) + (None,) if os.path.exists(path) else (None, None, None)
        rows, info, widths = self.cache[key]
        if rows is None:
            return None
        crec = rows.get(rid)
        if crec is None:
            return 'encrypted' if rid in info['encrypted_ids'] else 'lacks'
        if not data:
            return 'has'
        if widths is None:
            widths = self.cache[key] = (rows, info, _raw_widths(info, rows, samples or self.samples.get(table)
                                                                or [(rid, data)]))
            widths = widths[2]
        if not widths:
            return None
        return 'same' if _raw_match(info, crec, data, widths, rid) else 'differs'


def _raw_elems(info, crec, rid):
    """[(field, compression, client value, string bytes or None)] of one raw client record in hotfix order. The string
    is what the element would be as a string field (wdc5.read_raw info['strings']): inline and zero terminated in the
    hotfix layout."""
    strs = info.get('strings', {}).get(rid, {})
    out = []
    for i, vals in enumerate(crec):
        ct = info['fields'][i][0] if i < len(info['fields']) else 'rel'
        comp = 'pallet' if ct in (2, 3, 4) else ct
        out.extend((i, comp, v, strs.get((i, k))) for k, v in enumerate(vals))
    return out


def _raw_fits(v, w, b, comp):
    """bytes b (width w) hold client value v: unsigned, or v sign-extended to the width. comp 'pallet': pallet and
    common values are stored as 32 bits whatever the field's width, so only their low bytes count. Width 0 is the
    relation of a file whose parent is also a data field (not sent twice)."""
    if w == 0:
        return True
    u = int.from_bytes(b, 'little')
    if u != v & ((1 << 8 * w) - 1):
        return False
    return comp == 'pallet' or v >= 0 and v < 1 << 8 * w or v < 0 and v >= -(1 << 8 * w - 1)


def _raw_take(e, w, data, q):
    """offset after element e read with width w from data at q, None when it does not match. Width 'S': the element
    is a string field, sent inline with its terminator."""
    if w == 'S':
        if e[3] is None:
            return None
        n = q + len(e[3]) + 1
        return n if data[q:n] == e[3] + b'\0' else None
    return q + w if q + w <= len(data) and _raw_fits(e[2], w, data[q:q + w], e[1]) else None


def _raw_opts(info, el):
    """width options per element: uncompressed fields keep their width (a 32 bit one may also be a string when the
    file has strings), compressed ones 1, 2, 4 or 8, the relation 0 or 4"""
    fixed = {i: f[2] // 8 for i, f in enumerate(info['fields']) if f[0] == 0}
    strings = bool(info.get('strings'))
    return [((fixed[i], 'S') if strings and fixed[i] == 4 else (fixed[i],)) if i in fixed else
            ((0, 4) if c == 'rel' else (1, 2, 4, 8)) for i, c, _, _ in el]


def _raw_paths(info, crec, data, rid):
    """(elements, width options, back) where back[k] holds the byte offsets from which elements k.. match data up to
    its end; None when no width choice matches the whole record."""
    el = _raw_elems(info, crec, rid)
    n, size = len(el), len(data)
    opts = _raw_opts(info, el)
    back = [set() for _ in range(n + 1)]
    back[n] = {size}
    for k in range(n - 1, -1, -1):
        e = el[k]
        for w in opts[k]:
            m = w if w != 'S' else None if e[3] is None else len(e[3]) + 1
            if m is None:
                continue
            for end in back[k + 1]:
                if end >= m and _raw_take(e, w, data, end - m) == end:
                    back[k].add(end - m)
    return (el, opts, back) if 0 in back[0] else None


def _raw_widths(info, rows, samples):
    """one width per hotfix element, fitted on the samples that match their client record; [] when none fits.
    The widths are chosen element by element so that as many matching samples as possible still match to their end
    (ties, e.g. a field that is zero everywhere, take 4 where the sizes allow it)."""
    fits = []
    for rid, data in samples:
        if rid in rows and data:
            pr = _raw_paths(info, rows[rid], data, rid)
            if pr:
                fits.append([data, pr, 0])
    if not fits:
        return []
    n = len(fits[0][1][0])
    fits = [f for f in fits if len(f[1][0]) == n]
    widths = []
    for k in range(n):
        best = None
        for w in fits[0][1][1][k]:
            alive = [(f, q) for f in fits for q in [_raw_take(f[1][0][k], w, f[0], f[2])] if q in f[1][2][k + 1]]
            if best is None or (len(alive), w == 4) > (len(best[1]), best[0] == 4):
                best = (w, alive)
        if not best or not best[1]:
            return []
        w, alive = best
        for f, q in alive:
            f[2] = q
        fits = [f for f, _ in alive]
        widths.append(w)
    return widths


def _raw_match(info, crec, data, widths, rid):
    el = _raw_elems(info, crec, rid)
    if len(el) != len(widths):
        return False
    q = 0
    for e, w in zip(el, widths):
        q = _raw_take(e, w, data, q)
        if q is None:
            return False
    return q == len(data)


# -------------------------------------------------------------------------------------------------------- hotfixes DB

class HotfixDB:
    """Our hotfixes database from a mysqldump (sqlite in memory or in a file)."""

    def __init__(self, lay, dump, tables, sqlite_path=':memory:'):
        self.lay = lay
        self.con = sqlite3.connect(sqlite_path)
        want = {'hotfix_data', 'hotfix_blob'}
        for t in tables:
            st = lay.sql_table(t)
            if st:
                want.add(st[0])
                if st[2]:
                    want.add(st[2])
        self.cols = sqldump.load_dump(dump, want, self.con)
        self.hd = collections.defaultdict(list)
        for i, u, th, rid, s, vb in self.con.execute(
                'SELECT Id, UniqueId, TableHash, RecordId, Status, VerifiedBuild FROM hotfix_data'):
            self.hd[(th & 0xFFFFFFFF, rid)].append(dict(id=i, unique=u, status=s, build=vb))
        self.blob = collections.defaultdict(dict)
        for th, rid, loc, b, vb in self.con.execute('SELECT TableHash, RecordId, locale, `Blob`, VerifiedBuild FROM hotfix_blob'):
            self.blob[(th & 0xFFFFFFFF, rid)][loc] = vb
        self._idx = {}

    def row(self, table, rid):
        """(main row dict, {locale: locale row dict}) or (None, {})."""
        st = self.lay.sql_table(table)
        if not st or not self.cols.get(st[0]):
            return None, {}
        t, cols, lt, lcols = st
        main = self.con.execute('SELECT * FROM "%s" WHERE ID = ?' % t, (rid,)).fetchone()
        if main is None:
            return None, {}
        main = dict(zip(self.cols[t], main))
        locs = {}
        if lt and self.cols.get(lt):
            for r in self.con.execute('SELECT * FROM "%s" WHERE ID = ?' % lt, (rid,)):
                r = dict(zip(self.cols[lt], r))
                locs[r.get('locale')] = r
        return main, locs

    def as_fields(self, table, main):
        """Map an SQL row onto the decoded field names (by position: LoadInfo order = SELECT order)."""
        st = self.lay.sql_table(table)
        names = [n for n, *_ in self.lay.field_list(table)]
        cols = st[1]
        if len(cols) != len(names):
            return None
        return {n: main.get(c) for n, c in zip(names, cols)}


# ------------------------------------------------------------------------------------------- custom hotfix SQL files

# custom hotfix files that hold Blizzard's own records (sniffs, live pushes, player caches, client diff cleanups,
# imports from an official DBCache.bin: every file with "dbcache" in its name, AGENTS.md section 2.3): a row from them
# is older Blizzard data, not a deliberate Forever change. Every other file counts as deliberate.
BLIZZARD_FILES = r'(sniff|live_push|live_class|live_item|player_cache|launch_hunter_tuning|client_\d+_values|' \
                 r'baked_values|client_\d+_old_rows|client_\d+_cleanup|dbcache)'


class CustomSql:
    """Which sql/custom/hotfixes files write a given (sql table, id): statement level, for the conflict list."""

    def __init__(self, repo, blizzard_files=BLIZZARD_FILES):
        self.blizzard = re.compile(blizzard_files)
        self.idx = collections.defaultdict(set)
        self.commit = {}
        d = os.path.join(repo, 'sql/custom/hotfixes')
        for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
            if not f.endswith('.sql'):
                continue
            txt = open(os.path.join(d, f), encoding='utf8', errors='replace').read()
            txt = re.sub(r'--[^\n]*', '', txt)
            for stmt in txt.split(';\n'):
                m = re.search(r'(?:INSERT\s+(?:IGNORE\s+)?INTO|REPLACE\s+INTO|DELETE\s+FROM|UPDATE)\s+`?(\w+)`?', stmt, re.I)
                if not m:
                    continue
                t = m.group(1).lower()
                ids = set()
                if re.match(r'\s*(INSERT|REPLACE)', stmt, re.I):
                    # first value of every row tuple (the hotfix tables all start with ID)
                    ids.update(re.findall(r'(?:VALUES|\),)\s*\(\s*(-?\d+)\s*,', stmt, re.I))
                for a, b in re.findall(r'`?\bID`?\s*(?:=\s*(-?\d+)|IN\s*\(([^)]*)\))', stmt, re.I):
                    ids.update([a] if a else re.findall(r'-?\d+', b))
                for a, b in re.findall(r'`?\bID`?\s+BETWEEN\s+(-?\d+)\s+AND\s+(-?\d+)', stmt, re.I):
                    if int(b) - int(a) < 100000:
                        ids.update(str(v) for v in range(int(a), int(b) + 1))
                for v in ids:
                    self.idx[(t, int(v))].add(f)
        self.repo = repo

    def deliberate(self, f):
        return not self.blizzard.search(f)

    def files(self, sqltable, rid):
        return sorted(self.idx.get((sqltable.lower(), rid), ()))

    def last_commit(self, f):
        if f not in self.commit:
            try:
                out = subprocess.run(['git', '-C', self.repo, 'log', '-1', '--format=%h %s', '--',
                                      'sql/custom/hotfixes/' + f], capture_output=True, text=True, timeout=30).stdout
            except (OSError, subprocess.SubprocessError):
                out = ''
            self.commit[f] = out.strip()
        return self.commit[f]


# ------------------------------------------------------------------------------------------------------- classify

def newest(entries):
    """The entry that counts for a record: the one with the highest push id, the last in file order on a tie (the
    file is written in push order; 'order' in the summary shows where file order and push order disagree)."""
    best = entries[0]
    for e in entries[1:]:
        if e['push'] >= best['push']:
            best = e
    return best


def classify_record(lay, table, ents, client, hot, custom, locale='deDE'):
    """One record (all cache entries for TableHash+RecordId) -> result dict. locale: the cache's locale; its strings
    are compared with that locale row of ours (enUS: the main row)."""
    e = newest(ents)
    rid = e['rid']
    res = dict(table=table, rid=rid, push=e['push'], unique=e['unique'], status=e['status'],
               entries=[[x['push'], x['unique'], x['status']] for x in ents])
    st = lay.sql_table(table) if table else None
    res['server_store'] = bool(table and lay.has_store(table))
    res['sql_table'] = st[0] if st else None
    if table is None or not lay.has_meta(table):
        res['class'] = 'unknown_table' if table is None else 'no_meta'
        res['data_hex'] = e['data'].hex()
        if table and client:
            res['raw_client'] = client.raw_check(table, rid, e['data'])
        res['s1'] = dict(hotfix_data=hot.hd.get((e['th'], rid), []), blob_locales=sorted(hot.blob.get((e['th'], rid), {})))
        return res
    crow = client.rows(table)
    if crow is None:
        cstate, crec = 'no_client_file', None
    elif crow[2]['layout'] != crow[2]['layout_src']:
        # our meta does not describe the client file (e.g. Locale, UiModelSceneActor in 71139): its rows, ids included,
        # are misread, so whether the client has the record comes from the file's own layout, and so does the content
        # compare (raw_check below); a sparse file that read_raw cannot read keeps the misread ids
        crec = None
        cstate = {'has': 'client_has', 'lacks': 'client_lacks', 'encrypted': 'client_encrypted'}.get(
            client.raw_check(table, rid, None))
        if cstate is None:
            rows, enc, info = crow
            cstate = 'client_has' if rid in rows else 'client_encrypted' if rid in enc else 'client_lacks'
    else:
        rows, enc, info = crow
        if rid in rows:
            cstate, crec = 'client_has', rows[rid]
        elif rid in enc:
            cstate, crec = 'client_encrypted', None
        else:
            cstate, crec = 'client_lacks', None
    res['client'] = cstate
    if crow is not None:
        res['layout_ok'] = crow[2]['layout'] == crow[2]['layout_src']
    if not res['server_store'] and e['status'] == 1:
        # client-only table: only hotfix_blob can carry it, and Blizzard's bytes are the blob
        res['data_hex'] = e['data'].hex()
    dec = None
    if e['status'] == 1 and e['data']:
        dec, rest, err = decode(lay, table, e['data'], rid)
        res['fields'] = dict(dec)
        if rest:
            res['trailing_hex'] = rest.hex()
        if err:
            res['decode_error'] = err
        elif res.get('layout_ok') is False:
            res['decode_error'] = 'layout of our meta differs from the client file; %d bytes left' % len(rest)
        if res.get('decode_error'):
            # compare with the client record in the client file's own layout instead
            res['raw_client'] = client.raw_check(table, rid, e['data'])
        if crec is not None:
            res['client_diff'] = row_diff(lay, table, dec, crec)
        res['strings'] = [n for n, t, s, i in lay.field_list(table) if t == 'FT_STRING']
        res['strings_changed'] = sorted(n for n in res.get('client_diff', {}) if n in res['strings']) \
            if crec is not None else [n for n in res['strings'] if res['fields'].get(n)]
    # our side
    s1 = dict(hotfix_data=hot.hd.get((e['th'], rid), []), blob_locales=sorted(hot.blob.get((e['th'], rid), {})))
    if st:
        main, locs = hot.row(table, rid)
        if main is not None:
            s1['row'] = True
            s1['row_build'] = main.get('VerifiedBuild')
            fields = hot.as_fields(table, main)
            if fields is None:
                s1['row_cmp'] = 'column count mismatch'
            elif dec is not None:
                d = row_diff(lay, table, dec, fields)
                # strings: compare the cache's locale with our row of that locale (enUS is the main row)
                for n in res.get('strings', []) if locale != 'enUS' else []:
                    d.pop(n, None)
                    de = locs.get(locale, {}).get(n + '_lang')
                    if de is not None and de != res['fields'].get(n):
                        d['%s@%s' % (n, locale)] = [res['fields'].get(n), de]
                    elif de is None and res['fields'].get(n) and res['fields'].get(n) != fields.get(n):
                        # no locale row: these clients get the enUS text of the main row
                        s1.setdefault('%s_missing' % locale, []).append(n)
                s1['row_diff'] = d
                s1['enUS'] = {n: fields.get(n) for n in res.get('strings', []) if fields.get(n)}
            s1['locales'] = sorted(locs)
        else:
            s1['row'] = False
    files = custom.files(st[0], rid) if st else []
    if files:
        s1['custom_files'] = [[f, custom.last_commit(f), 'deliberate' if custom.deliberate(f) else 'blizzard'] for f in files]
    res['s1'] = s1
    # class
    s = e['status']
    has_row = s1.get('row') or s1['hotfix_data'] or s1['blob_locales']
    if s == 4:
        c = 'skip_notpublic'
    elif s == 3:
        c = 'st3_client_ships' if cstate in ('client_has', 'client_encrypted') else \
            ('st3_s1_has' if has_row else 'skip_notfound_reply')
    elif s == 2:
        c = 'cand_remove' if cstate in ('client_has', 'client_encrypted') else \
            ('cand_remove_s1' if has_row else 'skip_removed_absent')
    elif s == 1:
        if res.get('decode_error'):
            c = 'decode_error'
        elif cstate == 'client_has':
            if res.get('client_diff'):
                c = 'cand_changed'
            elif s1.get('row') and s1.get('row_diff'):
                c = 'cand_restore_client'   # our stale hotfix row masks the client record Blizzard still sends
            else:
                c = 'skip_same_as_client'
        elif cstate == 'client_encrypted':
            c = 'cand_encrypted'
        else:
            c = 'cand_new'
    else:
        c = 'skip_unknown_status'
    if c.startswith('cand') and has_row:
        if s1.get('row') and dec is not None and not s1.get('row_diff'):
            res['conflict'] = 'identical'
        elif any(x[2] == 'deliberate' for x in s1.get('custom_files', [])):
            res['conflict'] = 'custom'
        else:
            res['conflict'] = 'older'
    res['class'] = c
    return res


def group_records(ents, skip_push=()):
    recs = collections.OrderedDict()
    for e in ents:
        if e['push'] in skip_push:
            continue
        recs.setdefault((e['th'], e['rid']), []).append(e)
    return recs


def order_check(recs):
    """For records with several entries: is the last entry in the file also the one with the highest push id and the
    highest unique id?"""
    n = push_ok = uniq_ok = same_push_differs = order_matters = 0
    bad = []
    for k, es in recs.items():
        if len(es) < 2:
            continue
        n += 1
        if es[-1]['push'] == max(x['push'] for x in es):
            push_ok += 1
        elif len(bad) < 20:
            bad.append([k[0], k[1], [[x['push'], x['unique'], x['status']] for x in es]])
        if es[-1]['unique'] == max(x['unique'] for x in es):
            uniq_ok += 1
        b = newest(es)
        if any(x['data'] != b['data'] or x['status'] != b['status'] for x in es if x['push'] == b['push']):
            same_push_differs += 1
        if es[-1] is not b and (es[-1]['data'] != b['data'] or es[-1]['status'] != b['status']):
            order_matters += 1
    return dict(multi=n, last_is_max_push=push_ok, last_is_max_unique=uniq_ok, exceptions=bad,
                same_push_differs=same_push_differs, last_differs_from_newest=order_matters)


def _json(o):
    if isinstance(o, bytes):
        return o.hex()
    raise TypeError(type(o))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=['summary', 'show', 'classify'])
    ap.add_argument('--repo', default='.')
    ap.add_argument('--cache', required=True)
    ap.add_argument('--db2', help='client dbc/<locale> folder (same locale as the cache)')
    ap.add_argument('--hotfixes', help='mysqldump of the hotfixes database (.sql or .sql.gz)')
    ap.add_argument('--table')
    ap.add_argument('--rid', type=int)
    ap.add_argument('--tables', help='comma separated table names to classify (default: all)')
    ap.add_argument('--skip-push', default='', help='comma separated push ids to leave out (already imported)')
    ap.add_argument('--out')
    a = ap.parse_args()
    lay = Layouts(a.repo)
    hdr, ents = read_dbcache(a.cache)
    skip = {int(x) for x in a.skip_push.split(',') if x}
    if a.cmd == 'summary':
        recs = group_records(ents, skip)
        per = collections.defaultdict(lambda: collections.Counter())
        for (th, rid), es in recs.items():
            per[lay.name(th) or 'hash%d' % th][newest(es)['status']] += 1
        print(json.dumps(dict(header=hdr, entries=len(ents), records=len(recs),
                              pushes=len({e['push'] for e in ents}), order=order_check(recs)), indent=1))
        for t, c in sorted(per.items(), key=lambda kv: -sum(kv[1].values())):
            print('%-40s %6d  %s' % (t, sum(c.values()), dict(sorted(c.items()))))
        return
    client = Client(lay, a.db2) if a.db2 else None
    if a.db2:
        lay.add_file_names(a.db2)
    if a.cmd == 'show':
        th = table_hash(a.table)
        es = [e for e in ents if e['th'] == th and (a.rid is None or e['rid'] == a.rid)]
        hot = HotfixDB(lay, a.hotfixes, [a.table]) if a.hotfixes else None
        for e in es:
            dec, rest, err = decode(lay, a.table, e['data'], e['rid']) if e['status'] == 1 else ([], b'', None)
            print('push %d unique %d rid %d status %d (%s) size %d' % (e['push'], e['unique'], e['rid'], e['status'],
                                                                     STATUS.get(e['status']), e['size']))
            crow = client.rows(a.table) if client else None
            crec = crow[0].get(e['rid']) if crow else None
            for n, v in dec:
                c = '' if crec is None or n not in crec or same_value(v, crec[n], field_types(lay, a.table)[n][0]) \
                    else '   client: %r' % (crec[n],)
                print('  %-32s %r%s' % (n, v, c))
            if rest or err:
                print('  trailing %s %s' % (rest.hex(), err or ''))
            if hot:
                main, locs = hot.row(a.table, e['rid'])
                print('  hotfixes:', 'row' if main else 'no row', 'hotfix_data', hot.hd.get((th, e['rid']), []))
        return
    # classify
    if not (client and a.hotfixes and a.out):
        ap.error('classify needs --db2, --hotfixes and --out')
    want = set(a.tables.split(',')) if a.tables else None
    recs = group_records(ents, skip)
    tables = {lay.name(th) for th, _ in recs if lay.name(th) and lay.has_meta(lay.name(th))}
    if client:
        client.set_samples(recs)
    if want:
        tables &= want
    hot = HotfixDB(lay, a.hotfixes, tables)
    custom = CustomSql(a.repo)
    os.makedirs(a.out, exist_ok=True)
    counts = collections.defaultdict(collections.Counter)
    # the cache's locale, from the client folder (dbc/<locale>); strings are compared with our row of that locale
    loc = os.path.basename(os.path.normpath(a.db2))
    loc = loc if re.fullmatch(r'[a-z]{2}[A-Z]{2}', loc) else 'deDE'
    with open(os.path.join(a.out, 'records.jsonl'), 'w', encoding='utf8') as f:
        for (th, rid), es in recs.items():
            t = lay.name(th)
            if want and t not in want:
                continue
            r = classify_record(lay, t, es, client, hot, custom, loc)
            if t is None:
                r['table'] = 'hash%d' % th
            r['th'] = th
            counts[r['table']][r['class']] += 1
            f.write(json.dumps(r, ensure_ascii=False, default=_json) + '\n')
    summ = dict(header=hdr, skip_push=sorted(skip), order=order_check(recs),
                counts={t: dict(c) for t, c in sorted(counts.items())})
    json.dump(summ, open(os.path.join(a.out, 'summary.json'), 'w'), indent=1)
    tot = collections.Counter()
    for c in counts.values():
        tot.update(c)
    print(json.dumps(dict(tot), indent=1))


if __name__ == '__main__':
    main()
