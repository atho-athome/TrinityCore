"""Shared helpers of tools/forever_data: paths, the JSON envelope and errors.

Every command prints one JSON document (default), or with --jsonl one JSON object per line for long lists, or with
--text a short human summary. The envelope is stable so that scripts and AI agents can rely on it:

    {"tool": "forever_data", "schema": 1, "command": "fdb quest", "generated": "<UTC ISO>",
     "sources": {"foreverdb": {...version...}, "wowhead": {...}}, "data": <command result>, "warnings": [...]}

Errors: {"tool": "forever_data", "schema": 1, "command": ..., "error": {"code": "<slug>", "message": "..."}} on stdout,
exit code 1 (usage errors: 2). Nothing here writes to a database; all inputs are data that is parsed, never executed.
"""
import datetime
import json
import os
import sys

SCHEMA = 1
HOME = os.path.expanduser('~')


def default_paths():
    """Folders of the data sources; each can be overridden by an environment variable or a command line option."""
    base = os.environ.get('FOREVER_DATA_DIR') or os.path.join(HOME, 'forever-data')
    cache = os.path.join(os.environ.get('XDG_CACHE_HOME') or os.path.join(HOME, '.cache'), 'forever_data')
    return {
        'base': base,
        # ForeverDB addon data (manifest.json + *.lua); the folder of the current version
        'fdb_dir': os.environ.get('FDB_DIR') or os.path.join(base, 'foreverdb'),
        # Wowhead crawl store: raw/<kind>/<id>.json.gz ({"status": 200, "html": "..."})
        'wh_raw': os.environ.get('WH_RAW') or os.path.join(base, 'wowhead', 'raw'),
        'cache': os.environ.get('FOREVER_DATA_CACHE') or cache,
    }


def add_common_args(ap):
    p = default_paths()
    ap.add_argument('--fdb-dir', default=p['fdb_dir'], help='ForeverDB data folder (env FDB_DIR, default %(default)s)')
    ap.add_argument('--wh-raw', default=p['wh_raw'], help='Wowhead crawl store (env WH_RAW, default %(default)s)')
    ap.add_argument('--cache', default=p['cache'], help='cache folder (env FOREVER_DATA_CACHE, default %(default)s)')
    g = ap.add_mutually_exclusive_group()
    g.add_argument('--jsonl', action='store_true', help='one JSON object per line for list results')
    g.add_argument('--text', action='store_true', help='short human-readable output instead of JSON')


class ToolError(Exception):
    def __init__(self, code, message, exit_code=1):
        super().__init__(message)
        self.code, self.message, self.exit_code = code, message, exit_code


def now():
    return datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0).isoformat()


def envelope(command, data, sources=None, warnings=None):
    return {'tool': 'forever_data', 'schema': SCHEMA, 'command': command, 'generated': now(),
            'sources': sources or {}, 'data': data, 'warnings': warnings or []}


def emit(args, command, data, sources=None, warnings=None, text=None):
    """Print the result. text: optional callable(data) -> str for --text."""
    if getattr(args, 'text', False):
        out = text(data) if text else json.dumps(data, ensure_ascii=False, indent=1)
        sys.stdout.write(out.rstrip('\n') + '\n')
        for w in warnings or []:
            sys.stderr.write('warning: %s\n' % w)
        return
    if getattr(args, 'jsonl', False) and isinstance(data, list):
        for item in data:
            sys.stdout.write(json.dumps(item, ensure_ascii=False, sort_keys=True) + '\n')
        return
    json.dump(envelope(command, data, sources, warnings), sys.stdout, ensure_ascii=False, sort_keys=True)
    sys.stdout.write('\n')


def emit_error(command, err):
    json.dump({'tool': 'forever_data', 'schema': SCHEMA, 'command': command,
               'error': {'code': err.code, 'message': err.message}}, sys.stdout, ensure_ascii=False)
    sys.stdout.write('\n')
