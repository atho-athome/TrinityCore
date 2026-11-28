"""fdb_store: where the ForeverDB addon data lives on disk, its manifest, the parse cache and `fdb update`.

Layouts of an fdb folder (all read-only for every command except `fdb update`):

    flat       <dir>/manifest.json + <dir>/data/*.lua          (a plain download, e.g. ~/forever-data/foreverdb)
    versioned  <dir>/current  (text file: the version name)    (what `fdb update` maintains)
               <dir>/versions/<version>/manifest.json + data/*.lua
    version    a single <dir>/versions/<version> folder given directly

The data is ForeverDB.net's (GPL-3.0, credit "Data from ForeverDB.net, build <build>"); its Lua files are untrusted
data: they are parsed by lualite (literals only), never executed.
"""
import datetime
import gzip
import hashlib
import json
import os
import re
import shutil
import time
import urllib.error
import urllib.parse
import urllib.request

import common
import lualite

PARSER_VERSION = 2          # bump when lualite's output changes: invalidates the parse cache
USER_AGENT = 'ForeverCore-forever_data/1'
DEFAULT_BASE_URL = 'https://foreverdb.net/'
# where the ForeverDB Uploader (2.9.x) fetches the addon/data manifest; <base>manifest.json answers 404 since
# 28 Nov 2026
DEFAULT_MANIFEST_PATH = 'downloads/addon-manifest.json'
_VERSION_RE = re.compile(r'^[A-Za-z0-9][A-Za-z0-9._-]{0,80}$')
_FILE_RE = re.compile(r'^[A-Za-z0-9_][A-Za-z0-9_.-]{0,120}\.lua$')


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def manifest_local_name(path):
    """'Data/Quests.lua' -> 'Quests.lua'; None for anything that isn't a plain Data/<name>.lua entry."""
    if not isinstance(path, str):
        return None
    p = path.replace('\\', '/')
    if p.startswith('Data/'):
        p = p[5:]
    return p if _FILE_RE.match(p) else None


class Install:
    """One installed data version. Attributes: root (the --fdb-dir), layout, vdir (folder with manifest.json and
    data/), data_dir, manifest (dict or None), version (manifest data.version, else Meta.lua's)."""

    def __init__(self, root, layout, vdir):
        self.root, self.layout, self.vdir = root, layout, vdir
        self.data_dir = os.path.join(vdir, 'data')
        self.manifest = None
        mp = os.path.join(vdir, 'manifest.json')
        if os.path.isfile(mp):
            try:
                with open(mp, encoding='utf-8') as f:
                    self.manifest = json.load(f)
            except ValueError as e:
                raise common.ToolError('manifest_bad', 'cannot read %s: %s' % (mp, e))
        self._meta = None

    # ------------------------------------------------------------ manifest view
    def manifest_files(self):
        """{local name: {'path','url','sha256','bytes'}} from the manifest (only valid Data/<name>.lua entries)."""
        out = {}
        for e in ((self.manifest or {}).get('data') or {}).get('files') or []:
            name = manifest_local_name(e.get('path')) if isinstance(e, dict) else None
            if name:
                out[name] = e
        return out

    def local_files(self):
        """{name: path} of the *.lua files in data/ (other files, like stray downloads, are ignored)."""
        out = {}
        if os.path.isdir(self.data_dir):
            for n in sorted(os.listdir(self.data_dir)):
                p = os.path.join(self.data_dir, n)
                if _FILE_RE.match(n) and os.path.isfile(p):
                    out[n] = p
        return out

    def ignored_files(self):
        if not os.path.isdir(self.data_dir):
            return []
        return sorted(n for n in os.listdir(self.data_dir) if not (_FILE_RE.match(n) and
                                                                    os.path.isfile(os.path.join(self.data_dir, n))))

    def path(self, name):
        if not name.endswith('.lua'):
            name += '.lua'
        p = self.local_files().get(name)
        if not p:
            # case-insensitive help
            for n, q in self.local_files().items():
                if n.lower() == name.lower():
                    return q
            raise common.ToolError('file_not_found', 'no data file %s in %s' % (name, self.data_dir))
        return p

    # ------------------------------------------------------------ meta
    def meta_lua(self):
        """ns.meta of Meta.lua ({version, built, build, cap, site, addon}) or {}."""
        if self._meta is None:
            self._meta = {}
            p = self.local_files().get('Meta.lua')
            if p:
                try:
                    self._meta = lualite.load(p)['values'].get('meta') or {}
                except lualite.LuaDataError:
                    self._meta = {}
        return self._meta

    @property
    def version(self):
        v = ((self.manifest or {}).get('data') or {}).get('version')
        return v or self.meta_lua().get('version')

    def info(self):
        m = self.meta_lua()
        built = m.get('built')
        built_iso = None
        if isinstance(built, (int, float)):
            built_iso = datetime.datetime.fromtimestamp(built, datetime.timezone.utc).replace(microsecond=0).isoformat()
        return {'version': self.version, 'build': m.get('build'), 'built': built_iso,
                'addon_version': ((self.manifest or {}).get('addon') or {}).get('version') or m.get('addon'),
                'level_cap': m.get('cap'), 'site': m.get('site') or (self.manifest or {}).get('site'),
                'layout': self.layout, 'root': self.root, 'dir': self.vdir}

    def source_info(self):
        i = self.info()
        return {'version': i['version'], 'build': i['build'], 'addon_version': i['addon_version'],
                'credit': 'Data from ForeverDB.net, build %s' % (i['build'] or '?'), 'licence': 'GPL-3.0',
                'site': 'https://foreverdb.net'}


def resolve(fdb_dir, must_exist=True):
    """The install in fdb_dir (see the module docstring); None if there is none and must_exist is False."""
    root = os.path.abspath(os.path.expanduser(fdb_dir))
    cur = os.path.join(root, 'current')
    if os.path.isfile(cur):
        with open(cur, encoding='utf-8') as f:
            v = f.read().strip()
        if not _VERSION_RE.match(v):
            raise common.ToolError('layout_bad', '%s names an invalid version %r' % (cur, v))
        vdir = os.path.join(root, 'versions', v)
        if not os.path.isdir(vdir):
            raise common.ToolError('layout_bad', '%s points at a missing folder %s' % (cur, vdir))
        return Install(root, 'versioned', vdir)
    if os.path.isdir(os.path.join(root, 'data')) and (os.path.isfile(os.path.join(root, 'manifest.json')) or
                                                       os.path.isfile(os.path.join(root, 'data', 'Meta.lua'))):
        layout = 'version' if os.path.basename(os.path.dirname(root)) == 'versions' else 'flat'
        return Install(root, layout, root)
    if must_exist:
        raise common.ToolError('fdb_not_found', 'no ForeverDB data in %s (expected manifest.json + data/*.lua, or '
                               'current + versions/<version>/); set --fdb-dir or FDB_DIR' % root)
    return None


# ---------------------------------------------------------------------------------------------- parse cache
def _enc(v):
    if isinstance(v, dict):
        if all(isinstance(k, str) and not k.startswith('\x00') for k in v):
            return {k: _enc(x) for k, x in v.items()}
        return {'\x00m': [[k, _enc(x)] for k, x in v.items()]}
    if isinstance(v, list):
        return [_enc(x) for x in v]
    return v


def _dec_hook(d):
    if len(d) == 1 and '\x00m' in d:
        return {k: x for k, x in d['\x00m']}
    return d


class ParseCache:
    """Parsed files as gzipped JSON in <cache>/fdb/<version>/<name>.<sha256[:16]>.p<PARSER_VERSION>.json.gz."""

    def __init__(self, cache_dir, version, enabled=True):
        self.enabled = bool(enabled and cache_dir)
        self.dir = os.path.join(cache_dir, 'fdb', re.sub(r'[^A-Za-z0-9._-]', '_', version or 'unknown')) \
            if self.enabled else None
        self.hits = self.misses = 0

    def _path(self, name, sha):
        return os.path.join(self.dir, '%s.%s.p%d.json.gz' % (name, sha[:16], PARSER_VERSION))

    def get(self, name, sha):
        if not self.enabled:
            return None
        p = self._path(name, sha)
        try:
            with gzip.open(p, 'rt', encoding='utf-8') as f:
                v = json.load(f, object_hook=_dec_hook)
            self.hits += 1
            return v
        except (OSError, ValueError, EOFError):
            self.misses += 1
            return None

    def put(self, name, sha, parsed):
        if not self.enabled:
            return
        try:
            os.makedirs(self.dir, exist_ok=True)
            p = self._path(name, sha)
            tmp = '%s.tmp%d' % (p, os.getpid())
            with gzip.open(tmp, 'wt', encoding='utf-8', compresslevel=1) as f:
                json.dump(_enc(parsed), f, ensure_ascii=False, separators=(',', ':'))
            os.replace(tmp, p)
        except OSError:
            pass


# ---------------------------------------------------------------------------------------------- status
def status(inst):
    man = inst.manifest_files()
    loc = inst.local_files()
    files = []
    counts = {'ok': 0, 'mismatch': 0, 'missing': 0, 'extra': 0, 'unchecked': 0}
    for name in sorted(set(man) | set(loc)):
        e = man.get(name)
        row = {'file': name}
        if name in loc:
            row['bytes'] = os.path.getsize(loc[name])
            row['sha256'] = sha256_file(loc[name])
        if e and name in loc:
            row['status'] = 'ok' if row['sha256'] == e.get('sha256') else 'mismatch'
            if row['status'] == 'mismatch':
                row['manifest_sha256'] = e.get('sha256')
        elif e:
            row['status'] = 'missing'
        elif man:
            row['status'] = 'extra'
        else:
            row['status'] = 'unchecked'
        counts[row['status']] += 1
        files.append(row)
    info = inst.info()
    age = None
    if info['built']:
        built = datetime.datetime.fromisoformat(info['built'])
        age = round((datetime.datetime.now(datetime.timezone.utc) - built).total_seconds() / 86400.0, 2)
    versions = []
    vroot = os.path.join(inst.root, 'versions')
    if inst.layout == 'versioned' and os.path.isdir(vroot):
        versions = sorted(n for n in os.listdir(vroot) if _VERSION_RE.match(n))
    return dict(info, file_count=len(loc), manifest_file_count=len(man), counts=counts, age_days=age,
                has_manifest=inst.manifest is not None, ignored_files=inst.ignored_files(), versions=versions,
                files=files)


# ---------------------------------------------------------------------------------------------- update
def _fetch(url, timeout=60):
    req = urllib.request.Request(url, headers={'User-Agent': USER_AGENT, 'Accept': '*/*'})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, r.headers.get('Content-Type', ''), r.read()
    except urllib.error.HTTPError as e:
        body = e.read() if hasattr(e, 'read') else b''
        return e.code, e.headers.get('Content-Type', '') if e.headers else '', body
    except (urllib.error.URLError, OSError) as e:
        raise common.ToolError('fetch_failed', 'cannot fetch %s: %s' % (url, getattr(e, 'reason', e)))


def fetch_manifest(base_url, manifest_url=None):
    url = manifest_url or urllib.parse.urljoin(base_url, DEFAULT_MANIFEST_PATH)
    code, ctype, body = _fetch(url)
    try:
        m = json.loads(body.decode('utf-8'))
    except (UnicodeDecodeError, ValueError):
        snippet = body[:160].decode('utf-8', 'replace').replace('\n', ' ')
        raise common.ToolError('manifest_not_json', 'GET %s: HTTP %s, %s, not JSON (a Cloudflare challenge or an '
                               'HTML page?): %r' % (url, code, ctype or 'no content type', snippet))
    if code != 200:
        raise common.ToolError('fetch_failed', 'GET %s: HTTP %s' % (url, code))
    files = ((m.get('data') or {}).get('files')) if isinstance(m, dict) else None
    if not isinstance(files, list) or not (m.get('data') or {}).get('version'):
        raise common.ToolError('manifest_bad', 'manifest %s has no data.version / data.files' % url)
    if not _VERSION_RE.match(str(m['data']['version'])):
        raise common.ToolError('manifest_bad', 'manifest data.version %r is not a safe folder name' % m['data']['version'])
    return m, body


def _safe_url(base_url, rel):
    u = urllib.parse.urljoin(base_url, rel)
    b, p = urllib.parse.urlsplit(base_url), urllib.parse.urlsplit(u)
    if (p.scheme, p.netloc) != (b.scheme, b.netloc) or p.scheme not in ('http', 'https'):
        raise common.ToolError('url_outside_base', 'manifest url %r leaves %s' % (rel, base_url))
    return u


def plan_update(installed, manifest):
    """Compare the installed files (by sha256) with a fetched manifest."""
    new = {}
    for e in manifest['data']['files']:
        name = manifest_local_name(e.get('path')) if isinstance(e, dict) else None
        if not name:
            raise common.ToolError('manifest_bad', 'unexpected manifest entry %r' % (e,))
        if not re.match(r'^[0-9a-f]{64}$', str(e.get('sha256', ''))):
            raise common.ToolError('manifest_bad', 'manifest entry %s has no sha256' % name)
        new[name] = e
    old = {}
    if installed:
        for name, p in installed.local_files().items():
            old[name] = sha256_file(p)
    added = sorted(set(new) - set(old))
    removed = sorted(set(old) - set(new))
    changed = sorted(n for n in set(new) & set(old) if new[n]['sha256'] != old[n])
    unchanged = sorted(n for n in set(new) & set(old) if new[n]['sha256'] == old[n])
    return new, old, added, removed, changed, unchanged


def update(fdb_dir, base_url, dry_run=False, seed=None, log=None, manifest_url=None):
    """Fetch the manifest at base_url and install its data as <fdb_dir>/versions/<version>, then point
    <fdb_dir>/current at it. Unchanged files are copied from the installed version (or, for a new fdb_dir, from
    the folder `seed`); only changed and new files are downloaded. Every file's sha256 is checked before the switch;
    old versions are kept. A flat or single-version fdb_dir is never restructured (error layout_flat)."""
    log = log or (lambda m: None)
    root = os.path.abspath(os.path.expanduser(fdb_dir))
    inst = resolve(fdb_dir, must_exist=False)
    if inst and inst.layout != 'versioned' and not dry_run:
        raise common.ToolError('layout_flat', '%s is a %s data folder that `fdb update` does not restructure; run '
                               'update with --fdb-dir <new folder> --seed %s (unchanged files are copied from it)'
                               % (root, inst.layout, root))
    seed_inst = resolve(seed) if seed else None
    base = inst or seed_inst
    manifest, raw = fetch_manifest(base_url, manifest_url)
    new_version = manifest['data']['version']
    new, old, added, removed, changed, unchanged = plan_update(base, manifest)
    old_version = base.version if base else None
    res = {'old_version': old_version, 'new_version': new_version, 'base_url': base_url, 'dry_run': dry_run,
           'layout': inst.layout if inst else None, 'compared_with': base.vdir if base else None,
           'added': added, 'changed': changed, 'removed': removed,
           'unchanged': len(unchanged), 'download_bytes': sum(int(new[n].get('bytes') or 0) for n in added + changed),
           'addon_version': (manifest.get('addon') or {}).get('version'), 'switched': False}
    if inst and not (added or changed or removed) and old_version == new_version:
        res['up_to_date'] = True
        return res
    res['up_to_date'] = False
    if dry_run:
        return res
    # sources for unchanged files: the installed version, then --seed
    have = {}
    for src in (inst, seed_inst):
        if not src:
            continue
        for name, p in src.local_files().items():
            if name in new and name not in have:
                have[name] = p
    vroot = os.path.join(root, 'versions')
    final = os.path.join(vroot, new_version)
    if os.path.exists(final):
        raise common.ToolError('version_exists', '%s exists already but is not the current version; remove it or '
                               'point current at it' % final)
    tmp = os.path.join(vroot, '.%s.partial-%d' % (new_version, os.getpid()))
    os.makedirs(os.path.join(tmp, 'data'))
    copied, downloaded, dl_bytes = [], [], 0
    try:
        for name in sorted(new):
            e = new[name]
            dst = os.path.join(tmp, 'data', name)
            p = have.get(name)
            if p and sha256_file(p) == e['sha256']:
                shutil.copyfile(p, dst)
                copied.append(name)
                continue
            url = _safe_url(base_url, e.get('url') or e['path'])
            log('download %s' % name)
            code, _, body = _fetch(url)
            if code != 200:
                raise common.ToolError('fetch_failed', 'GET %s: HTTP %s' % (url, code))
            h = hashlib.sha256(body).hexdigest()
            if h != e['sha256']:
                raise common.ToolError('sha_mismatch', '%s: sha256 %s, manifest says %s' % (name, h, e['sha256']))
            with open(dst, 'wb') as f:
                f.write(body)
            downloaded.append(name)
            dl_bytes += len(body)
        for name in sorted(new):  # verify everything once more on disk
            h = sha256_file(os.path.join(tmp, 'data', name))
            if h != new[name]['sha256']:
                raise common.ToolError('sha_mismatch', '%s: sha256 %s on disk, manifest says %s' % (name, h, new[name]['sha256']))
        with open(os.path.join(tmp, 'manifest.json'), 'wb') as f:
            f.write(raw)
        os.replace(tmp, final)
    except BaseException:
        shutil.rmtree(tmp, ignore_errors=True)
        raise
    cur_tmp = os.path.join(root, '.current.tmp%d' % os.getpid())
    with open(cur_tmp, 'w', encoding='utf-8') as f:
        f.write(new_version + '\n')
    os.replace(cur_tmp, os.path.join(root, 'current'))
    res.update(switched=True, version_dir=final, copied=len(copied), downloaded=downloaded,
               downloaded_bytes=dl_bytes, kept_versions=sorted(n for n in os.listdir(vroot) if _VERSION_RE.match(n)),
               finished=common.now())
    return res


def timed(fn, *a, **kw):
    t = time.time()
    r = fn(*a, **kw)
    return r, time.time() - t
