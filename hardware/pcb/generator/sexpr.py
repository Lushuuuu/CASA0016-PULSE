"""Minimal S-expression reader/writer for KiCad files (PULSE project tooling)."""
import re


class Sym(str):
    """Unquoted atom."""


class QStr(str):
    """Quoted string."""


_tok = re.compile(r'\s*(\(|\)|"(?:\\.|[^"\\])*"|[^\s()"]+)', re.S)


def loads(text):
    pos = 0
    stack = [[]]
    n = len(text)
    while pos < n:
        m = _tok.match(text, pos)
        if not m:
            if text[pos:].strip() == "":
                break
            raise ValueError("parse error at %d" % pos)
        t = m.group(1)
        pos = m.end()
        if t == "(":
            stack.append([])
        elif t == ")":
            lst = stack.pop()
            stack[-1].append(lst)
        elif t.startswith('"'):
            stack[-1].append(QStr(bytes(t[1:-1], "utf-8").decode("unicode_escape") if "\\" in t else t[1:-1]))
        else:
            stack[-1].append(Sym(t))
    return stack[0][0]


def _q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'


def dumps(e, indent=0):
    pad = "\t" * indent
    if isinstance(e, list):
        if not e:
            return "()"
        simple = all(not isinstance(x, list) for x in e)
        if simple and len(e) < 12:
            return "(" + " ".join(dumps(x) for x in e) + ")"
        head = []
        rest = []
        for i, x in enumerate(e):
            if not isinstance(x, list) and not rest:
                head.append(dumps(x))
            else:
                rest.append(x)
        out = "(" + " ".join(head)
        for x in rest:
            out += "\n" + pad + "\t" + dumps(x, indent + 1)
        out += "\n" + pad + ")"
        return out
    if isinstance(e, QStr):
        return _q(e)
    if isinstance(e, Sym):
        return str(e)
    if isinstance(e, bool):
        return "yes" if e else "no"
    if isinstance(e, float):
        s = ("%.4f" % e).rstrip("0").rstrip(".")
        return "0" if s in ("-0", "") else s
    if isinstance(e, int):
        return str(e)
    if isinstance(e, str):
        return _q(e)
    raise TypeError(type(e))


def find(e, key):
    for x in e:
        if isinstance(x, list) and x and x[0] == key:
            yield x


def first(e, key):
    for x in find(e, key):
        return x
    return None
