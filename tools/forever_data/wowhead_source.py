"""Group `wh`: the Wowhead Forever crawl store (pages fetched by a person's browser with wowhead_crawler.js).

This tool never contacts wowhead.com. It reads the crawl store <raw>/<kind>/<id>.json.gz ({"status": <http>,
"html": "<page>"}; kinds quest, npc, object, item and <kind>_de / _fr ... for other languages), parses the embedded
page data as data (jslit; nothing is evaluated) and imports the crawler's downloads into the store (`wh import`).

Commands: status, quest, npc, object, item, ids, import, todo (README.md, section `wh`; `schema list` for the shapes).

Python API (used by `check`):

    import wowhead_source
    wh = wowhead_source.load(raw_dir=None, cache_dir=None)   # default raw: --wh-raw / env WH_RAW
    wh.quest(id, de=False) -> dict | None   # English record; German name/texts/objectives added when a quest_de page
                                            # exists (de=True: a missing German page is a warning)
    wh.npc(id) -> dict | None
    wh.object(id) -> dict | None
    wh.item(id) -> dict | None
    wh.ids(kind, states=('ok',)) -> [int]   # pages of that kind in these states
    wh.state(kind, id) -> str               # ok, not_found, captcha, rate_limited, http_<n>, no_data, unreadable,
                                            # missing
    wh.page(kind, id) -> {'status', 'html', 'mtime'} | None
    wh.status() -> {kind: {...}}            # what `wh status` prints
    wh.sources() -> {'wowhead': {...}}      # the envelope's source block

A record is None when no valid page exists (wh.state() tells why). Every record has 'found': True, 'page_state',
'page_time' (UTC ISO mtime of the stored page), 'confidence' (high: no warnings; medium: some data missing on the page;
low: core record missing) and 'warnings'.
"""
import argparse
import collections
import datetime
import gzip
import hashlib
import json
import os
import re
import sys
import tempfile
import time

import common
import wowhead_pages as pages

GROUP = 'wh'
HELP = ('Wowhead Forever crawl store: parsed quest/npc/object/item pages, store status, import of crawler downloads, '
        'todo')

BASE_KINDS = ('quest', 'npc', 'object', 'item')
KIND_RE = re.compile(r'^(quest|npc|object|item|spell|zone|faction)(?:_(%s))?$' % '|'.join(pages.LANGS))
DOWNLOADS = os.environ.get('WH_DOWNLOADS') or os.path.join(common.HOME, '.t3', 'userdata', 'server-browser',
                                                            'downloads')
INDEX_VERSION = 2
CORE_WARN = ('no g_', 'no quest body')


def _iso(ts):
    if ts is None:
        return None
    return datetime.datetime.fromtimestamp(ts, datetime.timezone.utc).replace(microsecond=0).isoformat()


def read_page_file(path):
    with gzip.open(path, 'rt', encoding='utf-8') as fh:
        d = json.load(fh)
    if not isinstance(d, dict) or not isinstance(d.get('html'), str):
        raise ValueError('not a page record')
    return d


class WH:
    """Read-only view of one crawl store. Parsed records are cached per instance."""

    def __init__(self, raw_dir=None, cache_dir=None):
        self.raw = os.path.abspath(os.path.expanduser(raw_dir or common.default_paths()['wh_raw']))
        self.cache_dir = cache_dir
        self._index = None
        self._index_dirty = False
        self._parsed = {}

    # ------------------------------------------------------------------ store
    def kinds(self):
        if not os.path.isdir(self.raw):
            return []
        return sorted(k for k in os.listdir(self.raw) if KIND_RE.match(k) and os.path.isdir(os.path.join(self.raw, k)))

    def path(self, kind, pid):
        return os.path.join(self.raw, kind, '%d.json.gz' % int(pid))

    def files(self, kind):
        """{id: (size, mtime_ns)} of the stored pages of one kind."""
        d = os.path.join(self.raw, kind)
        out = {}
        if not os.path.isdir(d):
            return out
        with os.scandir(d) as it:
            for e in it:
                m = re.fullmatch(r'(\d+)\.json\.gz', e.name)
                if m and e.is_file():
                    st = e.stat()
                    out[int(m.group(1))] = (st.st_size, st.st_mtime_ns)
        return out

    def page(self, kind, pid):
        p = self.path(kind, pid)
        if not os.path.exists(p):
            return None
        try:
            d = read_page_file(p)
        except (OSError, EOFError, ValueError):
            return None
        return {'status': d.get('status', 200), 'html': d['html'], 'mtime': os.path.getmtime(p)}

    # ------------------------------------------------------------------ index (state per page, cached by size+mtime)
    def _index_path(self):
        if not self.cache_dir:
            return None
        h = hashlib.sha1(self.raw.encode()).hexdigest()[:12]
        return os.path.join(self.cache_dir, 'wh_index_%s.json' % h)

    def _load_index(self):
        if self._index is not None:
            return
        self._index = {}
        p = self._index_path()
        if p and os.path.exists(p):
            try:
                with open(p, encoding='utf-8') as fh:
                    d = json.load(fh)
                if d.get('version') == INDEX_VERSION and d.get('raw') == self.raw:
                    self._index = d.get('kinds') or {}
            except (OSError, ValueError):
                self._index = {}

    def save_index(self):
        p = self._index_path()
        if not p or not self._index_dirty:
            return
        try:
            os.makedirs(os.path.dirname(p), exist_ok=True)
            fd, tmp = tempfile.mkstemp(dir=os.path.dirname(p), prefix='.wh_index.')
            with os.fdopen(fd, 'w', encoding='utf-8') as fh:
                json.dump({'version': INDEX_VERSION, 'raw': self.raw, 'kinds': self._index}, fh)
            os.replace(tmp, p)
            self._index_dirty = False
        except OSError:
            pass  # the cache is optional

    def states(self, kind):
        """{id: (state, mtime_ns)} for every stored page of a kind."""
        self._load_index()
        idx = self._index.setdefault(kind, {})
        files = self.files(kind)
        out = {}
        for pid, (size, mt) in files.items():
            key = str(pid)
            e = idx.get(key)
            if not e or e[0] != size or e[1] != mt:
                st = self._classify_file(kind, pid)
                idx[key] = e = [size, mt, st]
                self._index_dirty = True
            out[pid] = (e[2], mt)
        for key in [k for k in idx if int(k) not in files]:
            del idx[key]
            self._index_dirty = True
        return out

    def _classify_file(self, kind, pid):
        try:
            d = read_page_file(self.path(kind, pid))
        except (OSError, EOFError, ValueError):
            return 'unreadable'
        return pages.classify(kind, pid, d.get('status', 200), d['html'])

    def state(self, kind, pid):
        p = self.path(kind, pid)
        if not os.path.exists(p):
            return 'missing'
        return self._classify_file(kind, pid)

    def ids(self, kind, states=('ok',)):
        return sorted(pid for pid, (st, _) in self.states(kind).items() if st in states)

    # ------------------------------------------------------------------ records
    def parsed(self, kind, pid):
        """Parsed record of one stored page (any kind with a parser), or None if the page is not valid."""
        key = (kind, int(pid))
        if key in self._parsed:
            return self._parsed[key]
        pg = self.page(kind, pid)
        r = None
        if pg is not None:
            st = pages.classify(kind, pid, pg['status'], pg['html'])
            if st == 'ok':
                try:
                    r = pages.parse(kind, pid, pg['html'])
                except Exception as e:  # a parser bug must not hide the other ids; reported as a warning
                    r = {'id': int(pid), 'lang': pages.split_kind(kind)[1], 'warnings': ['parser error: %s: %s' % (
                        type(e).__name__, e)], 'parser_error': True}
                r.update(found=True, page_state=st, page_kind=kind, page_time=_iso(pg['mtime']))
                r['confidence'] = confidence(r['warnings'])
        self._parsed[key] = r
        return r

    def _base(self, base, pid):
        r = self.parsed(base, pid)
        if r is None:
            # fall back to a page in another language
            for k in self.kinds():
                if k.startswith(base + '_'):
                    r = self.parsed(k, pid)
                    if r is not None:
                        r = dict(r, warnings=r['warnings'] + ['only a %s page is stored' % k])
                        break
        return r

    def quest(self, qid, de=False):
        en = self.parsed('quest', qid)
        dep = self.parsed('quest_de', qid)
        if en is None and dep is None:
            return None
        r = dict(en if en is not None else dep)
        r['warnings'] = list(r['warnings'])
        if en is None:
            r['warnings'].append('no valid English page (%s); record from the German page' % self.state('quest', qid))
        if dep is not None:
            r['de'] = {'name': dep.get('name'), 'texts': dep.get('texts'),
                       'objectives': [{'kind': o['kind'], 'id': o['id'], 'name': o.get('name'), 'count': o['count'],
                                       'provided': o.get('provided'), 'text': o['text']}
                                      for o in dep.get('objectives') or []],
                       'page_time': dep.get('page_time'), 'warnings': dep.get('warnings')}
            if en is not None:
                diff = [f for f in ('level', 'req_level', 'side') if en.get(f) != dep.get(f)]
                if diff:
                    r['warnings'].append('German page differs in %s' % ', '.join(diff))
        else:
            r['de'] = None
            if de:
                r['warnings'].append('no German page (%s)' % self.state('quest_de', qid))
        r['confidence'] = confidence(r['warnings'])
        return r

    def npc(self, nid):
        return self._base('npc', nid)

    def object(self, oid):
        return self._base('object', oid)

    def item(self, iid):
        return self._base('item', iid)

    # ------------------------------------------------------------------ summaries
    def status(self, parse=False):
        out = {}
        for k in self.kinds():
            sts = self.states(k)
            c = collections.Counter(st for st, _ in sts.values())
            mts = [mt for _, mt in sts.values()]
            e = {'pages': len(sts), 'ok': c.get('ok', 0), 'states': dict(sorted(c.items())),
                 'not_200': sum(n for s, n in c.items() if s not in ('ok', 'no_data')),
                 'captcha': c.get('captcha', 0), 'no_data': c.get('no_data', 0),
                 'oldest': _iso(min(mts) / 1e9) if mts else None, 'newest': _iso(max(mts) / 1e9) if mts else None}
            if parse and pages.split_kind(k)[0] in pages.PARSERS:
                wc = collections.Counter()
                clean = 0
                for pid, (st, _) in sts.items():
                    if st != 'ok':
                        continue
                    r = self.parsed(k, pid)
                    if r is None:
                        continue
                    clean += not r['warnings']
                    for w in r['warnings']:
                        wc[re.sub(r'\d+', 'N', w)[:80]] += 1
                    self._parsed.pop((k, pid), None)  # keep memory flat
                e['parse'] = {'parsed': e['ok'], 'without_warnings': clean,
                              'warnings': dict(wc.most_common())}
            out[k] = e
        self.save_index()
        return out

    def sources(self):
        per, newest = {}, None
        for k in self.kinds():
            f = self.files(k)
            per[k] = len(f)
            if f:
                m = max(mt for _, mt in f.values())
                newest = m if newest is None or m > newest else newest
        return {'wowhead': {'raw': self.raw, 'pages': per, 'newest_page': _iso(newest / 1e9) if newest else None}}


def confidence(warnings):
    if any(w.startswith(CORE_WARN) or w.startswith('parser error') for w in warnings):
        return 'low'
    return 'medium' if warnings else 'high'


def load(raw_dir=None, cache_dir=None):
    return WH(raw_dir, cache_dir)


# ---------------------------------------------------------------------------------------------------- arguments

def _wh(args):
    w = WH(args.wh_raw, args.cache)
    if not os.path.isdir(w.raw):
        raise common.ToolError('no_store', 'Wowhead crawl store not found: %s (set --wh-raw or WH_RAW)' % w.raw)
    return w


def parse_ids(values):
    """Ids from arguments: numbers, comma lists, a file (numbers / JSON list) or '-' (stdin)."""
    out = []
    for v in values:
        if v == '-':
            out += _ids_from_text(sys.stdin.read())
        elif os.path.isfile(v):
            with open(v, encoding='utf-8') as fh:
                out += _ids_from_text(fh.read())
        else:
            for x in re.split(r'[,\s]+', v.strip()):
                if not x:
                    continue
                if not x.isdigit():
                    raise common.ToolError('bad_id', 'not an id: %r' % x, 2)
                out.append(int(x))
    return list(dict.fromkeys(out))


def _ids_from_text(t, kind=None):
    t = t.strip()
    if t[:1] in '[{':
        try:
            return _ids_from_json(json.loads(t), kind)
        except ValueError:
            raise common.ToolError('bad_ids', 'id list is not valid JSON', 2)
    return [int(x) for x in re.findall(r'\d+', t)]


def _ids_from_json(d, kind=None):
    """A JSON list of ids, of [kind, id] pairs, of {id[, kind]} dicts, or a forever_data envelope with such data."""
    if isinstance(d, dict):
        d = d.get('data', d.get('ids', []))
        if isinstance(d, dict):
            d = d.get('ids') or d.get('todo') or list(d.values())
    out = []
    for x in d if isinstance(d, list) else []:
        if isinstance(x, bool):
            continue
        if isinstance(x, int) or (isinstance(x, str) and x.isdigit()):
            out.append(int(x))
        elif isinstance(x, list) and len(x) == 2 and str(x[1]).isdigit():
            if kind is None or x[0] == kind:
                out.append(int(x[1]))
        elif isinstance(x, dict) and str(x.get('id', '')).isdigit():
            xk = x.get('kind', x.get('page_kind'))
            if kind is None or xk is None or (isinstance(xk, str)
                                              and pages.split_kind(xk)[0] == pages.split_kind(kind)[0]):
                out.append(int(x['id']))
    return out


def _add(sub, name, help_, doc, func, desc=None):
    p = sub.add_parser(name, help=help_, description=desc or help_)
    common.add_common_args(p)
    p.add_argument('--raw', dest='wh_raw', default=argparse.SUPPRESS, help='alias of --wh-raw')
    p.output_doc = doc
    p.set_defaults(func=func, command_name='wh ' + name)
    return p


# ---------------------------------------------------------------------------------------------------- commands

def cmd_status(args):
    w = _wh(args)
    data = w.status(parse=args.parse)
    warn = []
    for k, e in data.items():
        if e['captcha']:
            warn.append('%s: %d CAPTCHA pages stored (re-crawl: wh todo --kind %s)' % (k, e['captcha'], k))

    def text(d):
        lines = ['%-10s %6s %6s %7s %7s %7s  %-20s %s' % ('kind', 'pages', 'ok', 'not200', 'captcha', 'nodata',
                                                         'oldest', 'newest')]
        for k, e in d.items():
            lines.append('%-10s %6d %6d %7d %7d %7d  %-20s %s' % (k, e['pages'], e['ok'], e['not_200'], e['captcha'],
                                                                 e['no_data'], (e['oldest'] or '')[:19],
                                                                 (e['newest'] or '')[:19]))
            if 'parse' in e:
                lines.append('           parsed without warnings: %d of %d %s' % (
                    e['parse']['without_warnings'], e['parse']['parsed'], json.dumps(e['parse']['warnings'])))
        return '\n'.join(lines)
    common.emit(args, 'wh status', data, w.sources(), warn, text)


def _records(args, getter, kind):
    w = _wh(args)
    out, warn = [], []
    for pid in parse_ids(args.ids):
        r = getter(w)(pid)
        if r is None:
            st = w.state(kind, pid)
            out.append({'id': pid, 'found': False, 'page_state': st})
            warn.append('%s %d: no valid page (%s)' % (kind, pid, st))
        else:
            out.append(r)
    w.save_index()
    return w, out, warn


def _text_records(d):
    lines = []
    for r in d:
        if not r.get('found'):
            lines.append('%s: %s' % (r['id'], r['page_state']))
            continue
        bits = ['%s %s' % (r['id'], r.get('name'))]
        for f in ('level', 'req_level', 'side', 'level_min', 'level_max', 'classification', 'quality', 'item_level'):
            if r.get(f) is not None:
                bits.append('%s=%s' % (f, r[f]))
        bits.append('confidence=%s' % r.get('confidence'))
        lines.append('  '.join(bits))
        for wn in r.get('warnings') or []:
            lines.append('    ! ' + wn)
    return '\n'.join(lines)


def cmd_quest(args):
    w, out, warn = _records(args, lambda w: (lambda q: w.quest(q, de=args.de)), 'quest')
    if not args.de:
        for r in out:
            if r.get('found') and r.get('de') is None:
                r.pop('de', None)
    common.emit(args, 'wh quest', out, w.sources(), warn, _text_records)


def cmd_npc(args):
    w, out, warn = _records(args, lambda w: w.npc, 'npc')
    common.emit(args, 'wh npc', out, w.sources(), warn, _text_records)


def cmd_object(args):
    w, out, warn = _records(args, lambda w: w.object, 'object')
    common.emit(args, 'wh object', out, w.sources(), warn, _text_records)


def cmd_item(args):
    w, out, warn = _records(args, lambda w: w.item, 'item')
    common.emit(args, 'wh item', out, w.sources(), warn, _text_records)


def cmd_ids(args):
    if not KIND_RE.match(args.kind):
        raise common.ToolError('bad_kind', 'unknown kind %r' % args.kind, 2)
    w = _wh(args)
    states = tuple(args.state.split(',')) if args.state else ('ok',)
    data = w.ids(args.kind, states)
    w.save_index()
    common.emit(args, 'wh ids', data, w.sources(), [], lambda d: '\n'.join(str(x) for x in d))


# ---------------------------------------------------------------------------------------------------- import

def _download_lines(path):
    """(record dict, error) per line of one crawler download (gzip JSONL or plain JSONL)."""
    with open(path, 'rb') as fh:
        magic = fh.read(2)
    opener = gzip.open if magic == b'\x1f\x8b' else open
    with opener(path, 'rt', encoding='utf-8') as fh:
        for line in fh:
            line = line.strip()
            if not line:
                continue
            try:
                d = json.loads(line)
            except ValueError:
                yield None, 'bad json line'
                continue
            yield d, None


def _write_page(path, status, html, mtime):
    """Atomic write: temp file in the target folder, then rename; the file gets the download's time."""
    d = os.path.dirname(path)
    os.makedirs(d, exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=d, prefix='.' + os.path.basename(path) + '.', suffix='.tmp')
    try:
        with os.fdopen(fd, 'wb') as raw, gzip.GzipFile(fileobj=raw, mode='wb', mtime=0) as gz:
            gz.write(json.dumps({'status': status, 'html': html}).encode('utf-8'))
        os.utime(tmp, (mtime, mtime))
        os.replace(tmp, path)
    except BaseException:
        try:
            os.unlink(tmp)
        except OSError:
            pass
        raise


def import_downloads(w, dl_dir, dry_run=False):
    files = []
    for root, _, names in os.walk(dl_dir):
        for n in names:
            p = os.path.join(root, n)
            if os.path.isfile(p) and not n.endswith(('.crdownload', '.part', '.tmp')):
                files.append(p)
    counts = collections.Counter()
    skipped = collections.Counter()
    best = {}  # (kind, id) -> (rank, mtime, status, html, state)
    files_read = 0
    for p in sorted(files):
        mt = os.path.getmtime(p)
        try:
            n_ok = 0
            for d, err in _download_lines(p):
                if err:
                    skipped['bad_line'] += 1
                    continue
                if not isinstance(d, dict):
                    skipped['bad_record'] += 1
                    continue
                kind, pid = d.get('kind'), str(d.get('id', ''))
                if not isinstance(kind, str) or not KIND_RE.match(kind) or not pid.isdigit() \
                        or not isinstance(d.get('html'), str):
                    skipped['bad_record'] += 1
                    continue
                n_ok += 1
                counts['records'] += 1
                status = d.get('status', 200)
                st = pages.classify(kind, pid, status, d['html'])
                rank = {'ok': 2, 'not_found': 1}.get(st, 0)
                key = (kind, int(pid))
                cur = best.get(key)
                if cur is None or (rank, mt) > (cur[0], cur[1]):
                    best[key] = (rank, mt, status, d['html'], st)
            files_read += bool(n_ok)
        except (OSError, EOFError, UnicodeDecodeError):
            skipped['unreadable_file'] += 1
            continue
    changes = []
    for (kind, pid), (rank, mt, status, html, st) in sorted(best.items()):
        if rank == 0:
            skipped[st if st in ('captcha', 'rate_limited') else 'bad_page'] += 1
            continue
        path = w.path(kind, pid)
        old = None
        if os.path.exists(path):
            try:
                old = read_page_file(path)
                old_st = pages.classify(kind, pid, old.get('status', 200), old['html'])
            except (OSError, EOFError, ValueError):
                old, old_st = None, 'unreadable'
            old_mt = os.path.getmtime(path)
        if old is None and not os.path.exists(path):
            action = 'new'
        elif old is not None and old['html'] == html and old.get('status', 200) == status:
            counts['unchanged'] += 1
            continue
        elif st == 'not_found' and old_st == 'ok':
            skipped['keeps_good_page'] += 1
            continue
        elif old_st == 'ok' and st == 'ok' and old_mt >= mt:
            skipped['older_than_stored'] += 1
            continue
        else:
            action = 'updated'
        counts[action] += 1
        changes.append({'kind': kind, 'id': pid, 'action': action, 'state': st})
        if not dry_run:
            _write_page(path, status, html, mt)
    return {'downloads_dir': dl_dir, 'files': len(files), 'files_with_pages': files_read, 'dry_run': dry_run,
            'records': counts['records'], 'pages': len(best), 'new': counts['new'], 'updated': counts['updated'],
            'unchanged': counts['unchanged'], 'skipped': sum(skipped.values()), 'skipped_by_reason': dict(skipped),
            'changes': changes}


def cmd_import(args):
    dl = os.path.abspath(os.path.expanduser(args.downloads or DOWNLOADS))
    if not os.path.isdir(dl):
        raise common.ToolError('no_downloads', 'downloads folder not found: %s' % dl)
    w = WH(args.wh_raw, args.cache)
    if not args.dry_run and not os.path.isdir(w.raw):
        raise common.ToolError('no_store', 'Wowhead crawl store not found: %s (create it or set --raw)' % w.raw)
    data = import_downloads(w, dl, args.dry_run)
    if not args.changes:
        data['changes'] = len(data['changes'])
    warn = []
    if data['skipped_by_reason'].get('captcha'):
        warn.append('%d pages in the downloads are CAPTCHA pages and were not stored'
                    % data['skipped_by_reason']['captcha'])

    def text(d):
        return '%s%d new, %d updated, %d unchanged, %d skipped %s (from %d records in %d files)' % (
            'dry run: ' if d['dry_run'] else '', d['new'], d['updated'], d['unchanged'], d['skipped'],
            json.dumps(d['skipped_by_reason']), d['records'], d['files_with_pages'])
    common.emit(args, 'wh import', data, w.sources() if os.path.isdir(w.raw) else {}, warn, text)


# ---------------------------------------------------------------------------------------------------- todo

def cmd_todo(args):
    kinds = [k for k in args.kind.split(',') if k]
    for k in kinds:
        if not KIND_RE.match(k):
            raise common.ToolError('bad_kind', 'unknown kind %r' % k, 2)
    if bool(args.ids) == bool(args.missing_from):
        raise common.ToolError('usage', 'give exactly one of --ids or --missing-from', 2)
    w = _wh(args)
    stale_before = time.time() - args.stale_days * 86400 if args.stale_days is not None else None
    todo, counts = [], collections.Counter()
    given = parse_ids(args.ids) if args.ids else None
    if args.missing_from == '-':
        listing = sys.stdin.read()
    elif args.missing_from:
        if not os.path.isfile(args.missing_from):
            raise common.ToolError('no_file', 'file not found: %s' % args.missing_from, 2)
        with open(args.missing_from, encoding='utf-8') as fh:
            listing = fh.read()
    for k in kinds:
        ids = given if given is not None else list(dict.fromkeys(_ids_from_text(listing, k)))
        sts = w.states(k)
        for pid in ids:
            st, mt = sts.get(pid, ('missing', None))
            reason = None
            if st == 'ok':
                if stale_before is not None and mt / 1e9 < stale_before:
                    reason = 'stale'
            elif st == 'not_found':
                if args.retry_not_found:
                    reason = 'not_found'
                elif stale_before is not None and mt / 1e9 < stale_before:
                    reason = 'stale'
            else:
                reason = st
            counts['%s:%s' % (k, reason or 'done')] += 1
            if reason:
                todo.append({'kind': k, 'id': pid, 'reason': reason, 'path': pages.crawler_path(k, pid)})
    w.save_index()
    if args.format == 'crawler':
        json.dump([[e['kind'], str(e['id'])] for e in todo], sys.stdout)
        sys.stdout.write('\n')
        return
    data = {'kinds': kinds, 'stale_days': args.stale_days, 'count': len(todo), 'counts': dict(sorted(counts.items())),
            'todo': todo}

    def text(d):
        return '%d to crawl %s\n%s' % (d['count'], json.dumps(d['counts']),
                                       '\n'.join('%s %s %s' % (e['kind'], e['id'], e['reason']) for e in d['todo']))
    common.emit(args, 'wh todo', data, w.sources(), [], text)


# ---------------------------------------------------------------------------------------------------- register

QUEST_DOC = ('[{id, found, name, name_en, level, req_level, side (alliance|horde|both|none), side_id, race_mask, '
             'class_mask, races[], classes[], category, category2, zone_id, type, sharable, repeatable, daily, '
             'difficulty_levels[], start[{kind,id}], end[{kind,id}], series[{step, ids[], current}], prev[], next[], '
             'objectives[{type, kind, id, name, count, provided, text, members?}], provided_items[{id,name,count}], '
             'texts{objective, description, progress, completion}, rewards{xp, money, items[{id,count}], '
             'choice_items[{id,count}], currencies[], spells[], reputation[{faction_id,value}], scaling}, '
             'map_points[], '
             'de{name, texts, objectives, page_time, warnings}|null, forever{listed, added_in_patch, added_in_label, '
             'new_in_forever, env_change{status, labels, lines}}, infobox[], page_state, page_time, confidence, '
             'warnings[]} | {id, found: false, page_state}]')
NPC_DOC = ('[{id, found, name, subname, level_min, level_max, classification, classification_id, boss, type, type_id, '
           'family, react{alliance, horde, raw}, faction{id,name}, zones[], locations[{zone_id, zone, ui_map_id, '
           'count, '
           'coords[[x,y]]}], loot{drops|pickpocketing|skinning|...: [{item_id, name, quality, count, outof, rate, '
           'stack}], <list>_total}, quests{starts, ends, objective_of: [{id,name,level,side}]}, sells[{item_id, name, '
           'cost_money, cost_items, cost_currencies, stock, stack, standing}], abilities[{spell_id,name}], teaches[], '
           'worth_money, can_repair, relations{}, forever{}, infobox[], page_state, page_time, confidence, '
           'warnings[]}]')
OBJECT_DOC = ('[{id, found, name, type, zones[], locations[], opened_with_spell, quests{starts, ends, objective_of}, '
              'contains[{item_id, name, quality, count, outof, rate, stack}], relations{}, forever{}, infobox[], '
              'page_state, page_time, confidence, warnings[]}]')
ITEM_DOC = ('[{id, found, name, quality, item_level, req_level, class_id, subclass_id, slot, side, class_mask, icon, '
            'sell_price, max_count, source[], source_more[], tooltip, dropped_by[{npc_id, name, level_min, level_max, '
            'zones, count, outof, rate}], contained_in[{kind, id, name, count, outof, rate}], sold_by[{npc_id, name, '
            'zones, cost_money, stock}], quests{starts, objective_of, provided_for, reward_from}, relations{}, '
            'forever{}, infobox[], page_state, page_time, confidence, warnings[]}]')


def register(sub):
    p = _add(sub, 'status', 'pages per kind and their state (ok / 404 / CAPTCHA / rate limited / no data), file times',
             '{<kind>: {pages, ok, states{state: n}, not_200, captcha, no_data, oldest, newest, '
             'parse?{parsed, without_warnings, warnings{text: n}}}}', cmd_status)
    p.add_argument('--parse', action='store_true', help='also parse every valid page and count parser warnings')

    p = _add(sub, 'quest', 'normalised quest records (English, plus German texts when a quest_de page exists)',
             QUEST_DOC, cmd_quest)
    p.add_argument('ids', nargs='+', help='quest ids (numbers, comma lists, a file or - for stdin)')
    p.add_argument('--de', action='store_true',
                   help='always include the de block (null + warning without a German page)')

    p = _add(sub, 'npc', 'normalised NPC records: levels, classification, reaction, spawns, loot with rates, quests, '
                         'vendor items, abilities', NPC_DOC, cmd_npc)
    p.add_argument('ids', nargs='+', help='npc ids (numbers, comma lists, a file or -)')

    p = _add(sub, 'object', 'normalised game object records: spawns, quests, contents', OBJECT_DOC, cmd_object)
    p.add_argument('ids', nargs='+', help='object ids (numbers, comma lists, a file or -)')

    p = _add(sub, 'item', 'normalised item records: quality, level, dropped by (with counts), quests, sold by',
             ITEM_DOC, cmd_item)
    p.add_argument('ids', nargs='+', help='item ids (numbers, comma lists, a file or -)')

    p = _add(sub, 'ids', 'ids of the valid pages of one kind', '[id]', cmd_ids)
    p.add_argument('kind', help='quest, quest_de, npc, object, item, ...')
    p.add_argument('--state', help='comma list of page states instead of ok (e.g. captcha,rate_limited)')

    p = _add(sub, 'import', 'import crawler downloads (gzip JSONL {kind,id,status,html}) into the crawl store; '
                            'CAPTCHA / rate-limit pages are skipped, a good page is never replaced by a bad one',
             '{downloads_dir, files, files_with_pages, dry_run, records, pages, new, updated, unchanged, skipped, '
             'skipped_by_reason{}, changes (count, or [{kind,id,action,state}] with --changes)}', cmd_import)
    p.add_argument('downloads', nargs='?', help='downloads folder, searched recursively (env WH_DOWNLOADS, default %s)'
                   % DOWNLOADS)
    p.add_argument('--dry-run', action='store_true', help='only report what would be written')
    p.add_argument('--changes', action='store_true', help='list every new / updated page')

    p = _add(sub, 'todo', 'ids that still need a crawl: missing, CAPTCHA, rate limited, no data or older than N days',
             '{kinds, stale_days, count, counts{kind:reason: n}, todo[{kind, id, reason, path}]}; '
             '--format crawler: [[kind, "id"]] (not enveloped)', cmd_todo)
    p.add_argument('--kind', required=True, help='kind or comma list (e.g. quest,quest_de)')
    p.add_argument('--ids', nargs='+', help='ids: numbers, comma lists, a file or - (stdin)')
    p.add_argument('--missing-from', help='JSON file (or -) with ids: [id], [[kind, id]], [{id, kind}] or an envelope')
    p.add_argument('--stale-days', type=float, help='also re-crawl pages older than N days')
    p.add_argument('--retry-not-found', action='store_true', help='also re-crawl stored 404 pages')
    p.add_argument('--format', choices=('json', 'crawler'), default='json',
                   help='crawler: print only the JSON array of [kind, "id"] pairs for WHF.load()')
