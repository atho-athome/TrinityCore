"""Read-only collectors: source code, configs, sql/custom, git, databases (SELECT only) and DBCache.bin files."""
import collections
import hashlib
import inspect
import json
import os
import re
import subprocess
import sys
import tempfile

RULES_DIR = 'src/server/game/Rules'


# ------------------------------------------------------------------------------------------------------------ helpers

def _strip_comments(code):
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.S)
    return re.sub(r'//[^\n]*', '', code)


def _comments(code):
    """All comment text in code (line and block comments), one string."""
    out = re.findall(r'//+[ \t]?([^\n]*)', code) + re.findall(r'/\*(.*?)\*/', code, re.S)
    return ' '.join(x.strip() for x in out if x.strip() and not re.fullmatch(r'\w+', x.strip()))


def _matching_brace(txt, start):
    depth = 0
    i = start
    while i < len(txt):
        c = txt[i]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i
        elif c == '/' and txt.startswith('//', i):
            i = txt.find('\n', i)
            if i < 0:
                return len(txt) - 1
        elif c == '/' and txt.startswith('/*', i):
            i = txt.find('*/', i) + 1
        elif c in '"\'':
            q = c
            i += 1
            while i < len(txt) and txt[i] != q:
                i += 2 if txt[i] == '\\' else 1
        i += 1
    return len(txt) - 1


def _lineno(txt, pos):
    return txt.count('\n', 0, pos) + 1


# -------------------------------------------------------------------------------------------------------------- rules

def _interface_methods(path):
    txt = open(path, encoding='utf8').read()
    cls = re.search(r'class\s+(?:TC_GAME_API\s+)?(\w+Rules)\b', txt)
    out = []
    rx = re.compile(r'((?:[ \t]*///[^\n]*\n)*)[ \t]*virtual\s+([^;{}()]*?)\b(\w+)\s*\(([^;{}]*?)\)\s*const\s*(=\s*0\s*;|\{)')
    for m in rx.finditer(txt):
        doc = ' '.join(re.sub(r'^\s*///\s?', '', l) for l in m.group(1).splitlines() if l.strip())
        if m.group(3) in ('~',):
            continue
        out.append(dict(name=m.group(3), ret=' '.join(m.group(2).split()), params=' '.join(m.group(4).split()),
                        doc=doc.strip(), line=_lineno(txt, m.start(3)), default_impl=m.group(5) == '{'))
    # section headings ("// Avoidance. ...") give the method a group inside the interface
    return (cls.group(1) if cls else os.path.basename(path)[:-2]), txt, out


def _implementations(path, cls):
    """{method: [dict(body, comments, line)]} for 'Ret Cls::Method(...) const { ... }' definitions."""
    if not os.path.exists(path):
        return {}
    txt = open(path, encoding='utf8').read()
    out = collections.defaultdict(list)
    for m in re.finditer(r'^[^\n;{}]*?\b%s::(\w+)\s*\(' % re.escape(cls), txt, re.M):
        brace = txt.find('{', m.end())
        if brace < 0:
            continue
        end = _matching_brace(txt, brace)
        # comment lines directly above the definition
        pre = txt[:m.start()].rstrip('\n').splitlines()
        above = []
        for l in reversed(pre):
            if l.strip().startswith('//'):
                above.insert(0, l)
            else:
                break
        body = txt[brace:end + 1]
        out[m.group(1)].append(dict(line=_lineno(txt, m.start()), comments=_comments('\n'.join(above) + body),
                                    norm=re.sub(r'\s+', '', _strip_comments(body)), lines=body.count('\n') + 1))
    return out


def rules(repo):
    """One entry per rule method: interface doc, Forever and Retail implementation (comments, size, same body)."""
    base = os.path.join(repo, RULES_DIR)
    res = []
    for f in sorted(os.listdir(base)):
        if not f.endswith('Rules.h'):
            continue
        group, _, methods = _interface_methods(os.path.join(base, f))
        impl = {}
        for variant, prefix in (('forever', 'Forever'), ('retail', 'Retail')):
            cpp = os.path.join(base, prefix, prefix + group + '.cpp')
            impl[variant] = (os.path.relpath(cpp, repo), _implementations(cpp, prefix + group))
        seen = collections.Counter()
        for m in methods:
            n = seen[m['name']]
            seen[m['name']] += 1
            e = dict(group=group, header=os.path.join(RULES_DIR, f), **m, overload=n, impl={})
            for variant, (cpp, defs) in impl.items():
                d = defs.get(m['name'], [])
                d = d[n] if n < len(d) else None
                e['impl'][variant] = dict(file=cpp, line=d['line'], comments=d['comments'], lines=d['lines'],
                                          norm=d['norm']) if d else None
            res.append(e)
    return res


# -------------------------------------------------------------------------------------------------- gates / scripts

GATE_RX = {
    'sRuleset': re.compile(r'\bsRuleset\b'),
    'IsClassicClient': re.compile(r'\bIsClassicClient\s*\('),
    'ClassicSpellData': re.compile(r'\bClassicSpellData\s*\('),
}


def gates(repo):
    """Files outside Rules/ that branch on the ruleset or the client protocol, with counts and line numbers."""
    res = []
    for root, dirs, files in os.walk(os.path.join(repo, 'src')):
        dirs.sort()
        if os.path.relpath(root, repo).startswith(RULES_DIR):
            continue
        for f in sorted(files):
            if not f.endswith(('.cpp', '.h')):
                continue
            p = os.path.join(root, f)
            txt = open(p, encoding='utf8', errors='replace').read()
            counts, lines = {}, []
            for k, rx in GATE_RX.items():
                hits = [_lineno(txt, m.start()) for m in rx.finditer(txt)]
                if hits:
                    counts[k] = len(hits)
                    lines += hits
            if counts:
                res.append(dict(file=os.path.relpath(p, repo), counts=counts, lines=sorted(set(lines))[:40]))
    return res


def scripts(repo, rel='src/server/scripts/Custom/Classic'):
    res = []
    base = os.path.join(repo, rel)
    for root, dirs, files in os.walk(base):
        dirs.sort()
        for f in sorted(files):
            if not f.endswith(('.cpp', '.h')):
                continue
            p = os.path.join(root, f)
            txt = open(p, encoding='utf8', errors='replace').read()
            body = re.sub(r'^/\*.*?\*/', '', txt, count=1, flags=re.S)  # licence
            head = re.match(r'\s*((?://[^\n]*\n|/\*.*?\*/\s*)+)', body, re.S)
            regs = len(re.findall(r'\bRegister\w*Script\w*\s*\(|\bnew\s+\w+\s*\(\s*\)\s*;', txt))
            res.append(dict(file=os.path.relpath(p, repo), lines=txt.count('\n') + 1, registrations=regs,
                            head=_comments(head.group(1)) if head else '', comments=_comments(body)[:4000]))
    return res


# ------------------------------------------------------------------------------------------------------------- config

SECRET_KEY_RX = re.compile(r'password|secret|token|apikey|api\.key', re.I)


def parse_conf(path):
    """{key: value} of a TrinityCore .conf (last assignment wins), and the line of each key."""
    vals, lines = {}, {}
    if not path or not os.path.exists(path):
        return None, None
    for i, l in enumerate(open(path, encoding='utf8', errors='replace'), 1):
        m = re.match(r'\s*([A-Za-z][\w.]*)\s*=\s*(.*?)\s*$', l)
        if m and not l.lstrip().startswith('#'):
            v = m.group(2)
            if len(v) >= 2 and v[0] == v[-1] == '"':
                v = v[1:-1]
            vals[m.group(1)] = v
            lines[m.group(1)] = i
    return vals, lines


def redact(key, value):
    if key.endswith('DatabaseInfo'):
        p = value.split(';')
        if len(p) >= 5:
            p[2] = p[3] = '***'
        return ';'.join(p)
    if SECRET_KEY_RX.search(key) and value:
        return '***'
    return value


def db_info(conf_vals, key):
    v = (conf_vals or {}).get(key)
    if not v:
        return None
    p = v.split(';')
    if len(p) < 5:
        return None
    return dict(host=p[0], port=p[1], user=p[2], password=p[3], db=p[4])


# ---------------------------------------------------------------------------------------------------------- sql/custom

def sql_custom(repo):
    res = []
    base = os.path.join(repo, 'sql/custom')
    for db in sorted(os.listdir(base)):
        d = os.path.join(base, db)
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if not f.endswith('.sql'):
                continue
            raw = open(os.path.join(d, f), 'rb').read()
            txt = raw.decode('utf8', errors='replace')
            head = []
            for l in txt.splitlines():
                if l.startswith('--'):
                    head.append(l[2:].strip())
                elif l.strip() and head:
                    break
                elif l.strip():
                    break
                if len(head) >= 80:
                    break
            body = re.sub(r'--[^\n]*', '', txt).strip()
            m = re.match(r'(\d{4})_(\d\d)_(\d\d)_(\d+)_(?:%s_)?(.*)\.sql$' % re.escape(db), f)
            topic = m.group(5).replace('_', ' ') if m else f[:-4]
            res.append(dict(db=db, file=f, path='sql/custom/%s/%s' % (db, f), date='%s-%s-%s' % m.group(1, 2, 3) if m else '',
                            topic=topic, head='\n'.join(head), empty=body in ('', 'DO 0;', 'DO 0'),
                            ddl=bool(re.search(r'\b(CREATE|ALTER|DROP)\s+TABLE\b', body, re.I)),
                            scope='forever' if re.search(r'forever|classic', f) else 'gemeinsam?',
                            sha1=hashlib.sha1(raw).hexdigest().upper(), size=len(raw)))
    return res


# ----------------------------------------------------------------------------------------------------------------- git

def git_file_log(repo, paths):
    """{path: dict(first=(hash, date, subject), last=(...), count=n)} for files under paths."""
    try:
        out = subprocess.run(['git', '-C', repo, 'log', '--no-merges', '--format=%x00%h%x09%ad%x09%s', '--date=short',
                              '--name-only', '--'] + paths, capture_output=True, text=True, timeout=600).stdout
    except (OSError, subprocess.SubprocessError) as e:
        print('git log failed: %s' % e, file=sys.stderr)
        return {}
    res = {}
    for block in out.split('\x00')[1:]:
        lines = block.strip('\n').split('\n')
        h, date, subj = (lines[0].split('\t', 2) + ['', ''])[:3]
        for p in lines[1:]:
            p = p.strip()
            if not p:
                continue
            e = res.get(p)
            if e is None:
                res[p] = dict(last=(h, date, subj), first=(h, date, subj), count=1)
            else:
                e['first'] = (h, date, subj)
                e['count'] += 1
    return res


def git_head(repo):
    def run(*a):
        try:
            return subprocess.run(['git', '-C', repo] + list(a), capture_output=True, text=True, timeout=60).stdout.strip()
        except (OSError, subprocess.SubprocessError):
            return ''
    return dict(branch=run('rev-parse', '--abbrev-ref', 'HEAD'), commit=run('log', '-1', '--format=%h %ad %s',
                                                                             '--date=short'),
                dirty=bool(run('status', '--porcelain', '--untracked-files=no')))


# ---------------------------------------------------------------------------------------------------------------- MySQL

class ReadOnlyMySQL:
    """mysql CLI with a 0600 defaults file and a READ ONLY session: only SELECT statements are sent."""

    def __init__(self, info):
        self.info = info
        fd, self.cnf = tempfile.mkstemp(prefix='variant_matrix_', suffix='.cnf')
        with os.fdopen(fd, 'w') as f:
            f.write('[client]\nhost=%s\nport=%s\nuser=%s\npassword="%s"\n' % (
                info['host'], info['port'], info['user'], info['password'].replace('"', '\\"')))
        os.chmod(self.cnf, 0o600)

    def close(self):
        try:
            os.unlink(self.cnf)
        except OSError:
            pass

    def query(self, sql, db=None):
        if not re.match(r'\s*(SELECT|SHOW)\b', sql, re.I):
            raise ValueError('read-only collector: only SELECT/SHOW allowed')
        args = ['mysql', '--defaults-extra-file=' + self.cnf, '--batch', '--raw', '--skip-column-names',
                '--init-command=SET SESSION TRANSACTION READ ONLY']
        if db:
            args.append(db)
        p = subprocess.run(args + ['-e', sql], capture_output=True, text=True, timeout=300)
        if p.returncode:
            raise RuntimeError(p.stderr.strip())
        return [l.split('\t') for l in p.stdout.splitlines()]


def collect_database(dbs, tables_of_interest):
    """dbs: {'auth': info, 'world': info, ...}. Returns per database: updates, hotfix_data, counts, realms."""
    res = dict(errors=[])
    con = None
    try:
        for kind, info in dbs.items():
            if not info:
                continue
            if con is None:
                con = ReadOnlyMySQL(info)
            name = info['db']
            try:
                rows = con.query('SELECT name, hash, state, timestamp FROM `%s`.`updates`' % name)
                res.setdefault('updates', {})[kind] = {r[0]: dict(hash=r[1], state=r[2], ts=r[3]) for r in rows}
            except RuntimeError as e:
                res['errors'].append('%s.updates: %s' % (name, e))
            if kind == 'hotfixes':
                try:
                    rows = con.query('SELECT Id, UniqueId, TableHash, RecordId, Status, VerifiedBuild FROM `%s`.`hotfix_data`'
                                     % name)
                    res['hotfix_data'] = [tuple(int(x) for x in r) for r in rows]
                except RuntimeError as e:
                    res['errors'].append('%s.hotfix_data: %s' % (name, e))
            if kind == 'auth':
                try:
                    res['build_info'] = [r[0] for r in con.query('SELECT build FROM `%s`.`build_info` ORDER BY build' % name)]
                    res['realms'] = [dict(id=r[0], name=r[1], port=r[2], build=r[3])
                                     for r in con.query('SELECT id, name, port, gamebuild FROM `%s`.`realmlist`' % name)]
                except RuntimeError as e:
                    res['errors'].append('%s auth: %s' % (name, e))
            pats = tables_of_interest.get(kind, [])
            if pats:
                like = ' OR '.join("table_name LIKE '%s'" % p.replace("'", '') for p in pats)
                try:
                    names = [r[0] for r in con.query("SELECT table_name FROM information_schema.tables WHERE "
                                                     "table_schema='%s' AND (%s) ORDER BY table_name" % (name, like))]
                    for t in names:
                        n = con.query('SELECT COUNT(*) FROM `%s`.`%s`' % (name, t))[0][0]
                        res.setdefault('tables', {}).setdefault(kind, {})[t] = int(n)
                except RuntimeError as e:
                    res['errors'].append('%s tables: %s' % (name, e))
    finally:
        if con:
            con.close()
    return res


# ------------------------------------------------------------------------------------------------------------ DBCache

WAVE_MIN, WAVE_MAX = 100000, 1000000  # Blizzard hotfix waves; ids above are per-request replies, 0xFFFFFFFF are local


def dbcache_pushes(repo, cache_paths, hotfix_data, classified=None, data_dir=None):
    """Per Blizzard push id in the official caches: records (newest entry per table/record), and how many of them our
    hotfix_data carries with the same status. Pushes that are our own hotfix_data ids (a cache that also saw our
    server) are left out. classified (from dbcache_classify) adds the record categories (push_classes). data_dir
    (<DataDir> with dbc/<locale>) names the client-only tables from the client's file names."""
    sys.path.insert(0, os.path.join(repo, 'tools/client_diff'))
    import dbcache  # noqa: E402  (parser only, no side effects)
    lay = dbcache.Layouts(repo)
    for path in cache_paths:
        db2dir = os.path.join(data_dir or '', 'dbc', os.path.basename(os.path.dirname(path)))
        if data_dir and os.path.isdir(db2dir):
            lay.add_file_names(db2dir)
    ours = {}
    own_ids = collections.defaultdict(set)
    for hid, uid, th, rid, st, vb in hotfix_data or []:
        ours.setdefault((th, rid), []).append((hid, st, vb))
        own_ids[hid].add((th, rid))
    pushes = {}
    caches = []
    for path in cache_paths:
        if not os.path.exists(path):
            caches.append(dict(path=path, error='fehlt'))
            continue
        hdr, ents = dbcache.read_dbcache(path)
        caches.append(dict(path=path, build=hdr['build'], entries=len(ents)))
        for e in ents:
            if not WAVE_MIN <= e['push'] < WAVE_MAX:
                continue
            if (e['th'], e['rid']) in own_ids.get(e['push'], ()):
                continue  # our own push seen by this client
            p = pushes.setdefault(e['push'], {})
            k = (e['th'], e['rid'])
            if k not in p or e['pos'] >= p[k]['pos']:
                p[k] = dict(pos=e['pos'], status=e['status'], cache=os.path.basename(os.path.dirname(path)))
    res = []
    for pid in sorted(pushes):
        recs = pushes[pid]
        tables = collections.Counter()
        same = other = absent = 0
        detail = []
        for (th, rid), r in recs.items():
            t = lay.name(th) or 'hash%d' % th
            tables[t] += 1
            mine = ours.get((th, rid), [])
            if any(st == r['status'] for _, st, _ in mine):
                same += 1
                state = 'übernommen'
            elif mine:
                other += 1
                state = 'anderer Status (%s)' % ','.join(str(st) for _, st, _ in mine)
            else:
                absent += 1
                state = 'fehlt'
            if len(detail) < 200:
                detail.append(dict(table=t, rid=rid, status=r['status'], ours=state,
                                   our_ids=[h for h, _, _ in mine][:5]))
        res.append(dict(push=pid, records=len(recs), same=same, other=other, absent=absent,
                        tables=dict(tables.most_common()), detail=detail,
                        statuses=dict(collections.Counter(r['status'] for r in recs.values())),
                        **(push_classes(lay, recs, classified) if classified is not None else {})))
    return caches, res


def push_classes(lay, recs, classified):
    """Per wave: category counts and the record list from dbcache_classify (a record in several caches takes the
    worst category). {} for a wave whose records no cache classified."""
    counts, rows, per = collections.Counter(), [], collections.Counter()
    for (th, rid), r in recs.items():
        got = [(c[(th, rid)], os.path.basename(os.path.dirname(p))) for p, c in classified.items() if (th, rid) in c]
        if not got:
            continue
        worst = min(got, key=lambda g: CATEGORY_ORDER.index(g[0]['cat']))[0]
        counts[worst['cat']] += 1
        t = lay.name(th) or 'hash%d' % th
        per[(t, worst['cat'])] += 1
        rows.append((CATEGORY_ORDER.index(worst['cat']), t, rid, r['status'], worst['cat'],
                     # one note when every cache says the same, else per locale
                     '%s: %s' % (got[0][0]['cls'], got[0][0]['note'])
                     if len({(g['cls'], g['note']) for g, _ in got}) == 1 else
                     '; '.join('%s %s: %s' % (loc, g['cls'], g['note']) for g, loc in got),
                     worst.get('newest')))
    if not rows:
        return {}
    rows.sort()
    return dict(classes=dict(counts), class_tables={'%s %s' % k: n for k, n in sorted(per.items())},
                class_detail=[dict(table=t, rid=rid, status=st, cat=cat, note=note, newest=nw)
                              for _, t, rid, st, cat, note, nw in rows])


# --------------------------------------------------------------------------------------------- DBCache classification

# bump when the stored record result or its mapping changes: old cache files are then recomputed
CLASSIFY_VERSION = 3

# dbcache.classify_record class -> matrix category of one record:
#   ok: imported (our hotfix_data carries Blizzard's status and our row equals the record); client: the client DB2
#   already ships the identical record; na: a reply to a client query / nothing to do (not counted); open: missing or
#   different in ours; unclear: cannot be compared (decode error, no meta, Invalid for a record the client ships)
CATEGORY_ORDER = ['open', 'unclear', 'ok', 'client', 'na']   # worst first: a record seen in two caches takes the worse
CATEGORY_LABEL = {'ok': 'übernommen', 'client': 'im Client', 'na': 'Antwort/kein Hotfix', 'open': 'fehlt/abweichend',
                  'unclear': 'nicht prüfbar'}


def record_category(r, locale):
    """(category, short note) for one dbcache.classify_record result of a cache of that locale."""
    c, st = r['class'], r['status']
    hd = [x['status'] for x in r['s1']['hotfix_data']]
    same_hd = st in hd
    if c == 'skip_same_as_client':
        return ('ok', 'gleich Client, hotfix_data %s' % hd) if same_hd else ('client', 'Client hat denselben Record')
    if c.startswith('skip_'):
        return 'na', {'skip_notfound_reply': 'Invalid für einen Record, den es nicht gibt (Antwort)',
                      'skip_removed_absent': 'Removed für einen Record, den weder Client noch wir haben',
                      'skip_notpublic': 'NotPublic'}.get(c, c)
    raw = r.get('raw_client')
    if c in ('decode_error', 'no_meta') and raw:
        # compared in the client file's own layout (dbcache.Client.raw_check)
        has = bool(hd or r['s1']['blob_locales'])
        if st == 1 and raw == 'same':
            return ('ok', 'gleich Client, hotfix_data %s' % hd) if same_hd else \
                ('client', 'Client hat denselben Record (Layout der Client-Datei)')
        if st == 1 and raw == 'differs':
            if same_hd and locale in r['s1']['blob_locales']:
                return 'ok', 'hotfix_blob %s vorhanden' % locale
            return 'open', 'weicht vom Client ab (Layout der Client-Datei), kein hotfix_blob %s' % locale
        if st in (2, 3) and raw == 'lacks':
            return ('ok', 'Status %d wie Blizzard' % st) if same_hd else \
                ('open', 'Blizzard: Status %d, wir: hotfix_data %s' % (st, hd)) if has else \
                ('na', 'Status %d für einen Record, den weder Client noch wir haben' % st)
    if c in ('decode_error', 'no_meta', 'unknown_table'):
        return ('ok', 'hotfix_data mit Blizzards Status (Inhalt nicht verglichen: %s)' % c) if same_hd else \
            ('unclear', {'decode_error': 'nicht dekodierbar (unser Layout passt nicht zur Client-Datei)',
                         'no_meta': 'Tabelle ohne Layout im Source (nur als hotfix_blob der Rohdaten möglich)',
                         'unknown_table': 'unbekannte Tabelle'}[c])
    if c == 'st3_client_ships':
        # Invalid for a record the client ships is a per-request reply (item query bundles, e.g. push 113672); taking it
        # over would drop the client's own record (never status 3 for client records, AGENTS.md)
        if same_hd:
            return 'ok', 'Status 3 wie Blizzard'
        if r['table'] in ('Item', 'ItemSparse', 'ItemSearchName'):
            return 'na', 'Invalid-Antwort für einen Client-Record (Item-Abfrage-Bündel, nie Status 3 für Client-Records)'
        return 'unclear', 'Invalid für einen Client-Record: prüfen'
    if c in ('st3_s1_has', 'cand_remove', 'cand_remove_s1'):
        return ('ok', 'Status %d wie Blizzard' % st) if same_hd else \
            ('open', 'Blizzard: Status %d, wir: %s' % (st, 'hotfix_data %s' % hd if hd else 'Zeile ohne Push'))
    # cand_new, cand_changed, cand_encrypted, cand_restore_client: Blizzard's record differs from the client
    if c == 'cand_restore_client':
        return 'open', 'unsere Zeile weicht ab, Blizzard sendet den Client-Record'
    if not r['server_store']:
        # client-only table: only a hotfix_blob of this locale reaches these clients (bytes are not compared)
        if same_hd and locale in r['s1']['blob_locales']:
            return 'ok', 'hotfix_blob %s vorhanden' % locale
        return 'open', ('kein hotfix_blob %s (nur %s)' % (locale, ','.join(r['s1']['blob_locales']) or '-')) if same_hd \
            else 'fehlt (nur als hotfix_blob möglich)'
    if r.get('conflict') == 'identical':
        return ('ok', 'Zeile gleich') if same_hd else ('open', 'Zeile gleich, aber kein hotfix_data-Push')
    if r['s1'].get('row'):
        diff = sorted(r['s1'].get('row_diff') or {})
        return 'open', '%sZeile weicht ab: %s' % ('eigene Forever-' if r.get('conflict') == 'custom' else '',
                                                  ', '.join(diff[:6]) or r['s1'].get('row_cmp', '?'))
    return 'open', 'fehlt' if not hd else 'hotfix_data %s ohne Zeile' % hd


def _file_sig(path):
    try:
        s = os.stat(path)
        return [path, s.st_mtime_ns, s.st_size]
    except OSError:
        return [path, None]


def _src_sig(repo, dbcache_mod):
    """Decoder, layout sources and sql/custom/hotfixes (conflict detection) in one hash."""
    # this module only through its classification code, so other collectors can change without a recomputation
    h = hashlib.sha1((str(CLASSIFY_VERSION) + inspect.getsource(record_category) +
                      inspect.getsource(dbcache_classify)).encode())
    paths = [os.path.join(os.path.dirname(dbcache_mod.__file__), f) for f in ('dbcache.py', 'wdc5.py', 'sqldump.py')] + \
        [os.path.join(repo, 'src/server/game/DataStores', f) for f in ('DB2Metadata.h', 'DB2LoadInfo.h', 'DB2Stores.cpp')] + \
        [os.path.join(repo, 'src/server/database/Database/Implementation/HotfixDatabase.cpp')]
    d = os.path.join(repo, 'sql/custom/hotfixes')
    paths += [os.path.join(d, f) for f in sorted(os.listdir(d))] if os.path.isdir(d) else []
    for p in paths:
        try:
            h.update(p.encode() + open(p, 'rb').read())
        except OSError:
            pass
    return h.hexdigest()


def _mysqldump(info, tables, path):
    """mysqldump of the given tables. Read only: one consistent-snapshot transaction, no locks; the credentials go
    through the 0600 defaults file of ReadOnlyMySQL, which is removed afterwards. No --hex-blob: sqldump reads a 0x
    literal as a number and drops the row (hotfix_blob)."""
    con = ReadOnlyMySQL(info)
    try:
        p = subprocess.run(['mysqldump', '--defaults-extra-file=' + con.cnf, '--single-transaction', '--skip-lock-tables',
                            '--no-tablespaces', '--skip-triggers', '--default-character-set=utf8mb4',
                            '--result-file=' + path, info['db']] + sorted(tables),
                           capture_output=True, text=True, timeout=1800)
        if p.returncode:
            raise RuntimeError('mysqldump: ' + p.stderr.strip()[:500])
    finally:
        con.close()


def dbcache_classify(repo, cache_paths, data_dir, hot_info, hotfix_data, hot_updates, cache_dir, log=None):
    """Classify every record of a Blizzard wave in each cache with tools/client_diff/dbcache.py: client DB2 of the
    cache's locale (<DataDir>/dbc/<locale>), our hotfixes DB from a read-only mysqldump into a temp dir that is removed
    afterwards. The result is cached in cache_dir, keyed by the cache file (mtime, size), the client DB2 files, the
    decoder/layout sources, sql/custom/hotfixes and the hotfixes DB state (updates table, hotfix_data, table update
    times). Returns ({cache path: {(th, rid): dict(cat, note, cls, ...)}}, errors)."""
    sys.path.insert(0, os.path.join(repo, 'tools/client_diff'))
    import dbcache  # noqa: E402
    say = log or (lambda m: None)
    errors, out = [], {}
    own = collections.defaultdict(set)
    for hid, uid, th, rid, st, vb in hotfix_data or []:
        own[hid].add((th, rid))
    lay = dbcache.Layouts(repo)
    src = _src_sig(repo, dbcache)
    con = ReadOnlyMySQL(hot_info)
    try:
        existing = {r[0]: r[1] for r in con.query(
            "SELECT table_name, IFNULL(update_time, '') FROM information_schema.tables WHERE table_schema='%s'"
            % hot_info['db'].replace("'", ''))}
    finally:
        con.close()
    dbsig = hashlib.sha1(json.dumps([sorted((hot_updates or {}).items()), sorted(hotfix_data or []),
                                     sorted(existing.items())], sort_keys=True, default=str).encode()).hexdigest()
    todo = []
    for path in cache_paths:
        if not os.path.exists(path):
            continue
        locale = os.path.basename(os.path.dirname(path))
        db2dir = os.path.join(data_dir or '', 'dbc', locale)
        if not data_dir or not os.path.isdir(db2dir):
            errors.append('%s: Client-DB2 %s fehlt, keine Klassifizierung' % (path, db2dir))
            continue
        hdr, ents = dbcache.read_dbcache(path)
        ents = [e for e in ents if (e['th'], e['rid']) not in own.get(e['push'], ())]
        recs = dbcache.group_records(ents)
        wave = {k for k, es in recs.items() if any(WAVE_MIN <= e['push'] < WAVE_MAX for e in es)}
        tables = sorted({lay.name(th) for th, _ in wave} - {None})
        sig = hashlib.sha1(json.dumps([src, dbsig, _file_sig(path), db2dir] +
                                      [_file_sig(os.path.join(db2dir, t + '.db2')) for t in tables]).encode()).hexdigest()
        cfile = os.path.join(cache_dir, 'dbcache-classify-%s-%s.json' % (locale, hashlib.sha1(path.encode()).hexdigest()[:10]))
        try:
            with open(cfile, encoding='utf8') as f:
                c = json.load(f)
            if c.get('sig') == sig:
                out[path] = {tuple(int(x) for x in k.split(':')): v for k, v in c['records'].items()}
                say('dbcache classify %s: aus dem Cache %s' % (locale, cfile))
                continue
        except (OSError, ValueError, KeyError):
            pass
        todo.append(dict(path=path, locale=locale, db2dir=db2dir, recs=recs, wave=wave, tables=tables, sig=sig,
                         cfile=cfile))
    if not todo:
        return out, errors
    # one dump for all caches: hotfix_data, hotfix_blob and the SQL tables (and locale tables) of every wave table
    tables = set().union(*(x['tables'] for x in todo))
    want = {'hotfix_data', 'hotfix_blob'}
    for t in tables:
        st = lay.sql_table(t)
        if st:
            want.update(x for x in (st[0], st[2]) if x)
    tmp = tempfile.mkdtemp(prefix='variant_matrix_dump_')
    try:
        dump = os.path.join(tmp, 'hotfixes.sql')
        say('dbcache classify: mysqldump von %d Tabellen' % len(want & set(existing)))
        _mysqldump(hot_info, want & set(existing), dump)
        say('dbcache classify: Dump laden')
        hot = dbcache.HotfixDB(lay, dump, tables)
        # HotfixDB.row looks rows up by ID: index the in-memory copies (a full scan per record takes minutes)
        for t, cols in hot.cols.items():
            if 'ID' in cols:
                hot.con.execute('CREATE INDEX IF NOT EXISTS "ix_%s" ON "%s" (ID)' % (t, t))
    finally:
        for f in os.listdir(tmp):
            os.unlink(os.path.join(tmp, f))
        os.rmdir(tmp)
    custom = dbcache.CustomSql(repo)
    for x in todo:
        say('dbcache classify %s: %d Records' % (x['locale'], len(x['wave'])))
        client = dbcache.Client(lay, x['db2dir'])
        lay.add_file_names(x['db2dir'])
        client.set_samples(x['recs'])
        res = {}
        for k in x['wave']:
            try:
                r = dbcache.classify_record(lay, lay.name(k[0]), x['recs'][k], client, hot, custom, locale=x['locale'])
            except Exception as e:  # noqa: BLE001  one broken record or DB2 file must not stop the matrix
                res[k] = dict(cat='unclear', note='Fehler: %s' % e, cls='error')
                continue
            cat, note = record_category(r, x['locale'])
            res[k] = dict(cat=cat, note=note, cls=r['class'], newest=r['push'], status=r['status'],
                          client=r.get('client'), conflict=r.get('conflict'),
                          hd=[h['status'] for h in r['s1']['hotfix_data']])
        out[x['path']] = res
        try:
            os.makedirs(cache_dir, exist_ok=True)
            with open(x['cfile'] + '.tmp', 'w', encoding='utf8') as f:
                json.dump(dict(sig=x['sig'], records={'%d:%d' % k: v for k, v in res.items()}), f, ensure_ascii=False)
            os.replace(x['cfile'] + '.tmp', x['cfile'])
        except OSError as e:
            errors.append('Klassifizierungs-Cache %s: %s' % (x['cfile'], e))
    return out, errors
