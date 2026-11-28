"""lualite: read the literal data out of a Lua data file without executing anything.

ForeverDB's addon data files are Lua chunks of the form

    local _, ns = ...
    ns.name = { ...table constructor... }
    do local packed = { ... }  for ... end end

Lua is untrusted data here: this module never runs it. It understands only *literals* (table constructors, strings
including long strings [[..]] / [==[..]==], numbers incl. hex and exponents, true/false/nil, unary minus on a number)
on the right side of `ns.<name>[.<name>...][<literal key>...] = <literal>` and `local <name> = <literal>` statements,
at top level or inside `do ... end` blocks. The idiom `ns.a = ns.a or {}` is understood as "an empty table unless it
exists"; index assignments `ns.a[k] = v` store into that table. Every other statement (loops, function definitions, calls, multiple assignment, any
expression such as `a or {}`, `x .. y`, `f()`, a bare name) is skipped without being evaluated and reported in
`skipped`; a table constructor that contains a non-literal (a function, a name, an operator) is refused as a whole.

Result of parse(text): {'values': {name: value}, 'skipped': [{'line', 'statement', 'reason'}]}.
Lua tables become Python lists when they have only positional entries ({a, b, c} -> [a, b, c]) and dicts otherwise
(keys int/float/str/bool, positional entries of a mixed table get the keys 1, 2, ...). Later duplicate keys win, as in
Lua. Strings are decoded as UTF-8 (byte escapes \\ddd and \\xXX are joined first; invalid UTF-8 becomes U+FFFD).

Locals are stored under their name too; one that clashes with an `ns.` name is stored as 'local:<name>'.
"""
import bisect
import re

__all__ = ['LuaDataError', 'parse', 'parse_value', 'load']


class LuaDataError(ValueError):
    def __init__(self, message, pos=None, line=None):
        super().__init__(message if line is None else '%s (line %d)' % (message, line))
        self.pos, self.line = pos, line


_WS = re.compile(r'(?:[ \t\r\n\f\v]+|--\[(=*)\[.*?\]\1\]|--[^\n]*)*', re.S)
_NAME = re.compile(r'[A-Za-z_][A-Za-z_0-9]*')
_NUM = re.compile(r'0[xX](?:[0-9a-fA-F]+(?:\.[0-9a-fA-F]*)?|\.[0-9a-fA-F]+)(?:[pP][-+]?\d+)?'
                  r'|(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?')
_SIMPLE_STR = {'"': re.compile(r'"([^"\\\n]*)"'), "'": re.compile(r"'([^'\\\n]*)'")}
_LONG_OPEN = re.compile(r'\[(=*)\[')
_KEYWORDS = {'and', 'break', 'do', 'else', 'elseif', 'end', 'false', 'for', 'function', 'goto', 'if', 'in', 'local',
             'nil', 'not', 'or', 'repeat', 'return', 'then', 'true', 'until', 'while'}
_ESC = {'a': 7, 'b': 8, 'f': 12, 'n': 10, 'r': 13, 't': 9, 'v': 11, '\\': 92, '"': 34, "'": 39, '\n': 10}
_LOCAL_ASSIGN = re.compile(r'local\s+([A-Za-z_][A-Za-z_0-9]*)\s*=(?!=)')
_OR_EMPTY = re.compile(r'\s*(ns(?:\s*\.\s*[A-Za-z_][A-Za-z_0-9]*)+)\s+or\s*\{\s*\}')
_NS_HEADER = re.compile(r'local\s+_\s*,\s*ns\s*=\s*\.\.\.')
# tokens a literal may legally be followed by when the statement ends there
_OPERATOR_AFTER = re.compile(r'\.\.|[-+*/%^#<>=~(\[.:,{"\']|(?:and|or)\b')


class _Parser:
    def __init__(self, text):
        self.s = text
        self.n = len(text)
        self.i = 0
        self._nl = None

    # ---------------------------------------------------------------- helpers
    def line(self, pos=None):
        if self._nl is None:
            self._nl = [m.start() for m in re.finditer('\n', self.s)]
        return bisect.bisect_left(self._nl, self.i if pos is None else pos) + 1

    def err(self, msg, pos=None):
        pos = self.i if pos is None else pos
        return LuaDataError('%s at %r' % (msg, self.s[pos:pos + 30]), pos, self.line(pos))

    def ws(self):
        self.i = _WS.match(self.s, self.i).end()

    def peek(self):
        return self.s[self.i] if self.i < self.n else ''

    # ---------------------------------------------------------------- literals
    def long_bracket(self):
        m = _LONG_OPEN.match(self.s, self.i)
        close = ']' + m.group(1) + ']'
        j = self.s.find(close, m.end())
        if j < 0:
            raise self.err('unfinished long string')
        start = m.end()
        if self.s.startswith('\r\n', start):  # Lua skips the first newline
            start += 2
        elif self.s.startswith('\n', start) or self.s.startswith('\r', start):
            start += 1
        self.i = j + len(close)
        return self.s[start:j]

    def string(self):
        q = self.s[self.i]
        m = _SIMPLE_STR[q].match(self.s, self.i)
        if m:
            self.i = m.end()
            return m.group(1)
        s, i, n = self.s, self.i + 1, self.n
        out = bytearray()
        while True:
            if i >= n:
                raise self.err('unfinished string')
            c = s[i]
            if c == q:
                self.i = i + 1
                return out.decode('utf-8', 'replace')
            if c == '\n':
                raise self.err('newline in string', i)
            if c != '\\':
                j = i
                while j < n and s[j] not in (q, '\\', '\n'):
                    j += 1
                out += s[i:j].encode('utf-8')
                i = j
                continue
            d = s[i + 1] if i + 1 < n else ''
            if d in _ESC:
                out.append(_ESC[d])
                i += 2
            elif d == '\r':
                out.append(10)
                i += 3 if s.startswith('\n', i + 2) else 2
            elif d.isdigit():
                m = re.compile(r'\d{1,3}').match(s, i + 1)
                v = int(m.group(0))
                if v > 255:
                    raise self.err('decimal escape too large', i)
                out.append(v)
                i = m.end()
            elif d == 'x':
                m = re.compile(r'[0-9a-fA-F]{2}').match(s, i + 2)
                if not m:
                    raise self.err('bad \\x escape', i)
                out.append(int(m.group(0), 16))
                i = m.end()
            elif d == 'z':
                i = re.compile(r'\s*').match(s, i + 2).end()
            elif d == 'u':
                m = re.compile(r'\{([0-9a-fA-F]+)\}').match(s, i + 2)
                if not m:
                    raise self.err('bad \\u escape', i)
                out += chr(int(m.group(1), 16)).encode('utf-8', 'surrogatepass')
                i = m.end()
            else:
                raise self.err('invalid escape', i)

    def number(self, neg=False):
        m = _NUM.match(self.s, self.i)
        if not m:
            raise self.err('number expected')
        t = m.group(0)
        self.i = m.end()
        if self.i < self.n and (self.s[self.i].isalnum() or self.s[self.i] == '_'):
            raise self.err('malformed number')
        if t[:2] in ('0x', '0X'):
            if '.' in t or 'p' in t or 'P' in t:
                v = float.fromhex(t)
            else:
                v = int(t, 16)
        elif '.' in t or 'e' in t or 'E' in t:
            v = float(t)
        else:
            v = int(t)
        return -v if neg else v

    def value(self):
        """One literal. Raises LuaDataError for anything that isn't one."""
        self.ws()
        c = self.peek()
        if c == '{':
            return self.table()
        if c in ('"', "'"):
            return self.string()
        if c == '[' and _LONG_OPEN.match(self.s, self.i):
            return self.long_bracket()
        if c == '-' and not self.s.startswith('--', self.i):
            self.i += 1
            self.ws()
            if self.s.startswith('-', self.i):
                return -self.value_number_only()
            return self.number(neg=True)
        if c.isdigit() or (c == '.' and self.s[self.i + 1:self.i + 2].isdigit()):
            return self.number()
        m = _NAME.match(self.s, self.i)
        if m:
            w = m.group(0)
            if w in ('true', 'false', 'nil'):
                self.i = m.end()
                return {'true': True, 'false': False, 'nil': None}[w]
            raise self.err('not a literal (name %r)' % w)
        raise self.err('not a literal')

    def value_number_only(self):
        self.i += 1  # the second '-'
        self.ws()
        return self.number()

    def table(self):
        self.i += 1  # '{'
        d = {}
        arr = []
        keyed = False
        s = self.s
        while True:
            self.ws()
            c = self.peek()
            if c == '}':
                self.i += 1
                break
            if not c:
                raise self.err('unfinished table')
            if c == '[' and not _LONG_OPEN.match(s, self.i):
                self.i += 1
                k = self.value()
                if k is None or (isinstance(k, float) and k != k):
                    raise self.err('invalid table key')
                if isinstance(k, float) and k.is_integer():
                    k = int(k)
                self.ws()
                if self.peek() != ']':
                    raise self.err("']' expected")
                self.i += 1
                self.ws()
                if self.peek() != '=':
                    raise self.err("'=' expected")
                self.i += 1
                v = self.value()
                if v is not None:  # [k] = nil leaves the key absent, as in Lua
                    d[k] = v
                keyed = True
            else:
                m = _NAME.match(s, self.i)
                if m and m.group(0) not in _KEYWORDS:
                    j = _WS.match(s, m.end()).end()
                    if j < self.n and s[j] == '=' and s[j + 1:j + 2] != '=':
                        self.i = j + 1
                        v = self.value()
                        if v is not None:
                            d[m.group(0)] = v
                        keyed = True
                        self.sep()
                        continue
                arr.append(self.value())
            self.sep()
        if not keyed:
            return arr
        for idx, v in enumerate(arr, 1):  # positional entries win over [n]= in Lua's constructor order only roughly
            d[idx] = v
        return d

    def sep(self):
        self.ws()
        c = self.peek()
        if c in (',', ';'):
            self.i += 1
        elif c != '}':
            raise self.err("',' or '}' expected")

    # ---------------------------------------------------------------- statements (skipping only)
    def skip_token(self):
        """Consume one token of any kind; returns it (strings as a marker)."""
        self.ws()
        if self.i >= self.n:
            return None
        c = self.s[self.i]
        if c in ('"', "'"):
            self.string()
            return '<str>'
        if c == '[' and _LONG_OPEN.match(self.s, self.i):
            self.long_bracket()
            return '<str>'
        m = _NAME.match(self.s, self.i)
        if m:
            self.i = m.end()
            return m.group(0)
        if c.isdigit() or (c == '.' and self.s[self.i + 1:self.i + 2].isdigit()):
            m = _NUM.match(self.s, self.i)
            self.i = m.end()
            return '<num>'
        for op in ('...', '..', '==', '~=', '<=', '>=', '::', '//', '<<', '>>'):
            if self.s.startswith(op, self.i):
                self.i += len(op)
                return op
        self.i += 1
        return c

    def skip_statement(self, start):
        """Skip one statement we don't understand: through the matching `end`/`until` of any block it opens, else to
        the end of its line outside brackets."""
        depth = 0
        brackets = 0
        line_of_start = self.line(start)
        while True:
            save = self.i
            self.ws()
            if self.i >= self.n:
                return
            if depth == 0 and brackets == 0 and self.i > start and self.line() > line_of_start:
                # a new line begins a new statement unless the last token continues the expression
                self.i = save
                return
            t = self.skip_token()
            if t in ('function', 'do', 'if', 'repeat'):
                depth += 1
            elif t in ('end', 'until'):
                depth -= 1
                if depth <= 0 and brackets == 0:
                    if t == 'until':  # its condition is on the same line
                        line_of_start = self.line()
                        depth = 0
                        continue
                    return
            elif t in ('(', '{', '['):
                brackets += 1
            elif t in (')', '}', ']'):
                brackets -= 1
            if depth > 0 or brackets > 0:
                line_of_start = self.line()

    def statements(self, out, skipped, in_block=False):
        s = self.s
        while True:
            self.ws()
            if self.i >= self.n:
                if in_block:
                    raise self.err('missing end of do block')
                return
            start = self.i
            m = _NS_HEADER.match(s, self.i)
            if m:
                self.i = m.end()
                continue
            m = _NAME.match(s, self.i)
            word = m.group(0) if m else None
            if word == 'end' and in_block:
                self.i = m.end()
                return
            if word == 'do':
                self.i = m.end()
                self.statements(out, skipped, in_block=True)
                continue
            if s[self.i] == ';':
                self.i += 1
                continue
            target = self.target()
            if target is not None:
                kind, path = target
                v, why = None, None
                if kind == 'ns' and self.or_empty_table(path):  # the idiom `ns.x = ns.x or {}`
                    self.store(out, path, {}, skipped, start, only_if_missing=True)
                    continue
                try:
                    v = self.value()
                    if not self.statement_ends():
                        why = 'expression'
                except LuaDataError as e:
                    why = 'not a literal: %s' % e
                if why is None:
                    if kind == 'local':
                        name = path[0]
                        out['local:' + name if name in out else name] = v
                    else:
                        self.store(out, path, v, skipped, start)
                    continue
                self.i = start
                self.skip_statement(start)
                skipped.append({'line': self.line(start), 'statement': s[start:min(self.i, start + 80)].split('\n')[0],
                                'reason': why})
                continue
            self.skip_statement(start)
            if self.i == start:
                self.i += 1
            skipped.append({'line': self.line(start), 'statement': s[start:min(self.i, start + 80)].split('\n')[0],
                            'reason': 'statement'})

    def statement_ends(self):
        save = self.i
        self.ws()
        ok = self.i >= self.n or not _OPERATOR_AFTER.match(self.s, self.i)
        self.i = save
        return ok

    def target(self):
        """`ns.a.b[lit]... =` or `local name =` at the current position: ('ns', path) / ('local', [name]), with the
        position after the '='; else None (position unchanged)."""
        s, start = self.s, self.i
        m = _LOCAL_ASSIGN.match(s, self.i)
        if m:
            self.i = m.end()
            return 'local', [m.group(1)]
        m = _NAME.match(s, self.i)
        if not m or m.group(0) != 'ns':
            return None
        self.i = m.end()
        path = []
        try:
            while True:
                self.ws()
                c = self.peek()
                if c == '.' and not s.startswith('..', self.i):
                    self.i += 1
                    self.ws()
                    m = _NAME.match(s, self.i)
                    if not m:
                        raise LuaDataError('name expected')
                    path.append(m.group(0))
                    self.i = m.end()
                elif c == '[' and not _LONG_OPEN.match(s, self.i):
                    self.i += 1
                    k = self.value()
                    if isinstance(k, (dict, list)) or k is None:
                        raise LuaDataError('bad key')
                    self.ws()
                    if self.peek() != ']':
                        raise LuaDataError("']' expected")
                    self.i += 1
                    path.append(k)
                else:
                    break
            if path and self.peek() == '=' and s[self.i + 1:self.i + 2] != '=':
                self.i += 1
                return 'ns', path
        except LuaDataError:
            pass
        self.i = start
        return None

    def or_empty_table(self, path):
        save = self.i
        m = _OR_EMPTY.match(self.s, self.i)
        if m and [p for p in re.split(r'\s*\.\s*', m.group(1))][1:] == path and self.statement_ends_at(m.end()):
            self.i = m.end()
            return True
        self.i = save
        return False

    def statement_ends_at(self, pos):
        save = self.i
        self.i = pos
        ok = self.statement_ends()
        self.i = save
        return ok

    @staticmethod
    def store(out, path, v, skipped, start, only_if_missing=False):
        cur = out
        for p in path[:-1]:
            nxt = cur.get(p)
            if isinstance(nxt, list):  # ns.a = {...}; ns.a[5] = ...: a list becomes a map with keys 1..n
                nxt = {i: x for i, x in enumerate(nxt, 1)}
                cur[p] = nxt
            elif nxt is None:
                nxt = {}
                cur[p] = nxt
            elif not isinstance(nxt, dict):
                skipped.append({'line': None, 'statement': 'ns.' + '.'.join(map(str, path)),
                                'reason': 'parent is not a table'})
                return
            cur = nxt
        if isinstance(cur, dict) and not (only_if_missing and path[-1] in cur):
            cur[path[-1]] = v


def parse(text):
    """Parse a Lua data chunk; see the module docstring. Never executes anything."""
    if text.startswith('﻿'):
        text = text[1:]
    if text.startswith('#'):  # shebang line
        text = text[text.find('\n') + 1 if '\n' in text else len(text):]
    p = _Parser(text)
    values, skipped = {}, []
    p.statements(values, skipped)
    return {'values': values, 'skipped': skipped}


def parse_value(text):
    """Parse exactly one literal (e.g. '{1, 2, x = "a"}'); raises LuaDataError otherwise."""
    p = _Parser(text)
    v = p.value()
    p.ws()
    if p.i != p.n:
        raise p.err('trailing data after the literal')
    return v


def load(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return parse(f.read())
