#!/usr/bin/env python3
"""forever_data: query and check the Forever community data (ForeverDB addon data, Wowhead Forever crawl) against
the core, with machine-readable output. Run: python3 -I tools/forever_data/forever_data.py <group> <command> ...
or ./trinity-cli data <group> <command> ...   (see README.md, and `schema` for every command and its output).

Command groups are modules next to this file that define GROUP (name), HELP and register(subparsers); each command
sets args.func(args) -> None (prints via common.emit) and args.command_name.
"""
import argparse
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import common  # noqa: E402

# group modules in help order; a missing module is skipped (lets the groups be developed independently)
MODULES = ['fdb_source', 'wowhead_source', 'questiedb_source', 'warcraftdb_source', 'check', 'meta']


def build_parser():
    ap = argparse.ArgumentParser(prog='forever_data', description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='group', metavar='<group>')
    loaded = []
    for name in MODULES:
        try:
            mod = importlib.import_module(name)
        except ModuleNotFoundError as e:
            if e.name == name:
                continue
            raise
        g = sub.add_parser(mod.GROUP, help=mod.HELP, description=mod.HELP)
        mod.register(g.add_subparsers(dest='cmd', metavar='<command>'))
        loaded.append(mod)
    ap.set_defaults(_modules=loaded)
    return ap


def main(argv=None):
    ap = build_parser()
    args = ap.parse_args(argv)
    if not getattr(args, 'func', None):
        ap.print_help(sys.stderr)
        return 2
    try:
        args.func(args)
    except common.ToolError as e:
        common.emit_error(getattr(args, 'command_name', args.group), e)
        return e.exit_code
    return 0


if __name__ == '__main__':
    sys.exit(main())
