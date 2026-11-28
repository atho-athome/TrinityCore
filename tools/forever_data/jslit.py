"""Safe reader for JavaScript object/array literals embedded in web pages (Wowhead). Never evaluates anything.

parse(s, pos) reads one JS value starting at s[pos] and returns (value, end). JSON is a subset; in addition it accepts
unquoted and single-quoted keys, single-quoted / template strings, trailing commas, comments, `undefined`, hex
numbers and leading '+'/'.' numbers. Anything that is not a literal (identifiers such as WH.TERMS.drops, function
calls, `new X(...)`, functions) is skipped by bracket matching and returned as JSExpr(<source text>), so a page can
never make the reader run code.
"""
import json
import re


class JSExpr(str):
    """Source text of a non-literal JS expression (kept as text, never executed)."""
    __slots__ = ()

    def __repr__(self):
        return 'JSExpr(%s)' % str.__repr__(self)


class JSParseError(ValueError):
    pass


_WS = re.compile(r'(?:\s+|//[^\n]*|/\*.*?\*/)+', re.S)
_NUM = re.compile(r'[+-]?(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)')
_IDENT = re.compile(r'[A-Za-z_$][\w$]*')
_KEYWORDS = {'true': True, 'false': False, 'null': None, 'undefined': None, 'NaN': None, 'Infinity': None}
_RUN = {q: re.compile('[^%s\\\\]+' % q) for q in '"\'`'}
_ESC = {'n': '\n', 't': '\t', 'r': '\r', 'b': '\b', 'f': '\f', 'v': '\v', '0': '\0'}


def _ws(s, i):
    m = _WS.match(s, i)
    return m.end() if m else i


def _string(s, i):
    q = s[i]
    out = []
    i += 1
    n = len(s)
    plain_run = _RUN[q]
    while i < n:
        m = plain_run.match(s, i)
        if m:
            out.append(m.group(0))
            i = m.end()
            if i >= n:
                break
        c = s[i]
        if c == q:
            return ''.join(out), i + 1
        if c == '\\':
            i += 1
            if i >= n:
                break
            e = s[i]
            if e == 'u':
                if s[i + 1:i + 2] == '{':
                    j = s.index('}', i)
                    out.append(chr(int(s[i + 2:j], 16)))
                    i = j + 1
                    continue
                code = int(s[i + 1:i + 5], 16)
                i += 5
                # surrogate pairs as JSON writes them
                if 0xD800 <= code < 0xDC00 and s[i:i + 2] == '\\u':
                    low = int(s[i + 2:i + 6], 16)
                    if 0xDC00 <= low < 0xE000:
                        code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00)
                        i += 6
                out.append(chr(code))
                continue
            if e == 'x':
                out.append(chr(int(s[i + 1:i + 3], 16)))
                i += 3
                continue
            if e == '\n':
                i += 1
                continue
            out.append(_ESC.get(e, e))
            i += 1
            continue
        out.append(c)
        i += 1
    raise JSParseError('unterminated string at %d' % i)


def skip_expr(s, i, stop=',}];)'):
    """End index of a JS expression starting at i: up to a top-level stop character, brackets and strings matched."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c in '"\'`':
            _, i = _string(s, i)
            continue
        if c == '/' and s[i + 1:i + 2] in '/*':
            i = _ws(s, i)
            continue
        if c in '([{':
            depth += 1
        elif c in ')]}':
            if depth == 0:
                return i
            depth -= 1
        elif depth == 0 and c in stop:
            return i
        i += 1
    return i


def parse(s, pos=0):
    """Read one JS value at s[pos] (leading whitespace allowed). Returns (value, end index)."""
    i = _ws(s, pos)
    if i >= len(s):
        raise JSParseError('end of input at %d' % i)
    c = s[i]
    if c == '{':
        obj = {}
        i = _ws(s, i + 1)
        while True:
            if i >= len(s):
                raise JSParseError('unterminated object')
            if s[i] == '}':
                return obj, i + 1
            if s[i] in '"\'':
                key, i = _string(s, i)
            else:
                m = _IDENT.match(s, i) or _NUM.match(s, i)
                if not m:
                    raise JSParseError('bad object key at %d: %r' % (i, s[i:i + 20]))
                key, i = m.group(0), m.end()
            i = _ws(s, i)
            if s[i:i + 1] != ':':
                # shorthand property {a, b}
                obj[key] = JSExpr(key)
            else:
                obj[key], i = _value(s, i + 1, ',}')
            i = _ws(s, i)
            if s[i:i + 1] == ',':
                i = _ws(s, i + 1)
            elif s[i:i + 1] != '}':
                raise JSParseError('expected , or } at %d: %r' % (i, s[i:i + 20]))
    if c == '[':
        arr = []
        i = _ws(s, i + 1)
        while True:
            if i >= len(s):
                raise JSParseError('unterminated array')
            if s[i] == ']':
                return arr, i + 1
            if s[i] == ',':  # hole
                arr.append(None)
                i = _ws(s, i + 1)
                continue
            val, i = _value(s, i, ',]')
            arr.append(val)
            i = _ws(s, i)
            if s[i:i + 1] == ',':
                i = _ws(s, i + 1)
            elif s[i:i + 1] != ']':
                raise JSParseError('expected , or ] at %d: %r' % (i, s[i:i + 20]))
    if c in '"\'`':
        return _string(s, i)
    m = _NUM.match(s, i)
    if m and not _IDENT.match(s, m.end()):
        t = m.group(0).lstrip('+')
        if t.lstrip('-').lower().startswith('0x'):
            v = int(t, 16)
        elif re.fullmatch(r'-?\d+', t):
            v = int(t)
        else:
            v = float(t)
        return v, m.end()
    m = _IDENT.match(s, i)
    if m and m.group(0) in _KEYWORDS:
        j = _ws(s, m.end())
        if j >= len(s) or s[j] in ',}]);':
            return _KEYWORDS[m.group(0)], m.end()
    j = skip_expr(s, i)
    if j == i:
        raise JSParseError('unexpected %r at %d' % (s[i:i + 20], i))
    return JSExpr(s[i:j].strip()), j


def _value(s, i, stop):
    """A member value: a literal, or (when an operator follows, e.g. "a" + WH.sprintf(...)) the whole expression as
    JSExpr."""
    start = _ws(s, i)
    val, j = parse(s, start)
    k = _ws(s, j)
    if k < len(s) and s[k] not in stop:
        j = skip_expr(s, start)
        val = JSExpr(s[start:j].strip())
    return val, j


def parse_at(s, pos):
    """parse() that returns None instead of raising."""
    try:
        return parse(s, pos)[0]
    except (JSParseError, ValueError, IndexError):
        return None


def plain(v):
    """Replace JSExpr values by {'$js': text} so the result is plain JSON."""
    if isinstance(v, JSExpr):
        return {'$js': str(v)}
    if isinstance(v, dict):
        return {k: plain(x) for k, x in v.items()}
    if isinstance(v, list):
        return [plain(x) for x in v]
    return v
