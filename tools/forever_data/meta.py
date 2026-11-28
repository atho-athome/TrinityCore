"""`schema`: lists every command with its arguments, so an agent can discover the tool without reading the code."""
import argparse

import common

GROUP = 'schema'
HELP = 'list all commands, their options and output (machine-readable)'


def register(sub):
    p = sub.add_parser('list', help=HELP, description=HELP)
    p.output_doc = '[{command, help, usage, options: [{flags, dest, help, required, default}], output}]'
    common.add_common_args(p)
    p.set_defaults(func=run, command_name='schema list')


def run(args):
    import forever_data
    ap = forever_data.build_parser()
    out = []
    for gaction in ap._subparsers._group_actions:
        for gname, gp in gaction.choices.items():
            for caction in [a for a in gp._actions if isinstance(a, argparse._SubParsersAction)]:
                for cname, cp in caction.choices.items():
                    opts = [{'flags': a.option_strings, 'dest': a.dest, 'help': a.help,
                             'required': bool(a.required), 'default': None if a.default is argparse.SUPPRESS else a.default}
                            for a in cp._actions if a.dest not in ('help',)]
                    out.append({'command': '%s %s' % (gname, cname), 'help': cp.description or cp.format_usage().strip(),
                                'usage': cp.format_usage().strip(), 'options': opts,
                                'output': getattr(cp, 'output_doc', None)})
    common.emit(args, 'schema list', out, text=lambda d: '\n'.join('%-28s %s' % (c['command'], c['help']) for c in d))
