#!/usr/bin/env python3
"""lnk54.py - bobris: a linker for TI C54x COFF objects, in place of lnk500.

    lnk54.py -@build.lkf            (run in the project folder)
    lnk54.py [options] files...

Reads the same option files and linker command files as TI's linker and
writes a COFF .out and a map file with the parts the build reads. Only what
the Neuros build uses: MEMORY with pages; SECTIONS with UNION, GROUP, load,
run, '>', PAGE, align, (HIGH), type = NOLOAD/DSECT, LOAD_START, symbol
assignments and '. +='; -l, -stack, -priority, -c, -m, -o, -i, -x, -z, -q;
archives; the three relocation kinds TI's tools emit (0x2B, 0x2C, 0x2D).

Placement follows what lnk500's output shows (checked against it with
tools/lnkcmp54.py): units (a section, a UNION as big as its largest member,
a GROUP as big as its members together) go into their memory area largest
first, at the first place they fit with their alignment ((HIGH): the last);
inside an output section, the sections one input spec matches go in largest
first, also first fit.

Written from TI's documentation of the linker and the COFF format and from
comparing outputs; lnk500 itself was not looked into.


Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import os
import re
import struct
import sys

STYP_DSECT, STYP_NOLOAD, STYP_COPY, STYP_CLINK = 0x1, 0x2, 0x10, 0x4000
STYP_TEXT, STYP_DATA, STYP_BSS = 0x20, 0x40, 0x80
C_EXT = 2


class LinkError(Exception):
    pass


# ---------------------------------------------------------------- files

def find_ci(path, dirs=(".",)):
    """A path with \\ or / in any case, tried in dirs; None if not found."""
    path = path.replace("\\", "/")
    if os.path.isabs(path):
        bases, parts = ["/"], path.split("/")[1:]
    else:
        bases, parts = list(dirs), path.split("/")
    for base in bases:
        cur = base
        for p in parts:
            if p in ("", "."):
                continue
            if p == "..":
                cur = os.path.join(cur, "..")
                continue
            try:
                hit = [n for n in os.listdir(cur) if n.lower() == p.lower()]
            except OSError:
                hit = []
            if not hit:
                break
            cur = os.path.join(cur, hit[0])
        else:
            if os.path.isfile(cur):
                return os.path.normpath(cur)
    return None


class InSec:
    def __init__(self, obj, index, name, size, flags, words):
        self.obj, self.index, self.name, self.size, self.flags = obj, index, name, size, flags
        self.words = words
        self.align = 1 << ((flags >> 8) & 0xF)
        self.out = None         # OutSec
        self.offset = 0         # in the output section
        self.rel = []

    def addr(self):
        return self.out.run + self.offset


class Obj:
    """One COFF object (a file or an archive member)."""

    def __init__(self, data, name, lib=None):
        self.name, self.lib = name, lib
        d = data
        _ver, nsec, _ts, symp, nsym, opt, _fl, _tid = struct.unpack_from("<HHiiiHHH", d, 0)
        strtab = symp + nsym * 18

        def name8(raw):
            if raw[:4] == b"\0\0\0\0":
                o = strtab + struct.unpack_from("<I", raw, 4)[0]
                return d[o:d.index(b"\0", o)].decode("latin-1")
            return raw.rstrip(b"\0").decode("latin-1")

        self.secs = []
        for i in range(nsec):
            h = d[22 + opt + 48 * i: 22 + opt + 48 * (i + 1)]
            _pa, _va, size, rawp, relp, _r, nrel, _nl, flags, _r2, _page = struct.unpack_from("<iiiiiIIIIHH", h, 8)
            nm = name8(h[:8])
            init = rawp and size and not flags & (STYP_BSS | STYP_COPY | STYP_DSECT)
            words = list(struct.unpack_from("<%dH" % size, d, rawp)) if init else None
            s = InSec(self, i, nm, size, flags, words)
            for k in range(nrel):
                s.rel.append(struct.unpack_from("<iiHH", d, relp + 12 * k))   # vaddr, symndx, ext, type
            self.secs.append(s)
        self.syms = []
        i = 0
        while i < nsym:
            raw = d[symp + 18 * i: symp + 18 * (i + 1)]
            value, scnum, _typ, sclass, naux = struct.unpack_from("<ihHBB", raw, 8)
            self.syms.append(dict(name=name8(raw[:8]), value=value, scnum=scnum, sclass=sclass))
            self.syms += [None] * naux
            i += 1 + naux


def read_archive(path):
    """(member name, data) of an ar archive (TI uses the common format)."""
    d = open(path, "rb").read()
    if d[:8] != b"!<arch>\n":
        raise LinkError(f"{path}: not an archive")
    pos, names, out, longs = 8, b"", [], []
    while pos + 60 <= len(d):
        h = d[pos:pos + 60]
        name = h[:16].decode("latin-1").rstrip()
        size = int(h[48:58].decode().strip())
        body = d[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name == "//":
            names = body
            continue
        if name in ("/", "__.SYMDEF"):
            continue
        if name == "<filenames>/":
            # TI: full names of the members whose name was cut to 15
            longs = [n.rstrip("/") for n in body.decode("latin-1").split("\n") if n]
            continue
        if name.startswith("/") and name[1:].isdigit():
            o = int(name[1:])
            name = names[o:names.index(b"\n", o)].decode("latin-1")
        name = name.rstrip("/")
        if len(name) == 15:
            for n in longs:
                if n.startswith(name):
                    longs.remove(n)
                    name = n
                    break
        out.append((name, body))
    return out


# ---------------------------------------------------------------- command language

TOKEN = re.compile(r"""\s*(?:
    (?P<str>"[^"]*")
  | (?P<num>0[xX][0-9a-fA-F]+|[0-9][0-9a-fA-F]*[hH](?![\w.])|\d+)
  | (?P<op>\+=|-=|[{}()\[\],;:=>+\-*/|<&])
  | (?P<id>[A-Za-z_.$\\][\w.$\\]*)
)""", re.X)


def number(t):
    if t.lower().startswith("0x"):
        return int(t, 16)
    if t[-1] in "hH":
        return int(t[:-1], 16)
    return int(t)


def strip_comments(text):
    return re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)


class Item:
    """An output section, UNION or GROUP of the SECTIONS directive."""

    def __init__(self, kind, name=None):
        self.kind, self.name = kind, name           # 'sec', 'union', 'group'
        self.members = []                           # union/group
        self.contents = []                          # sec: ('in', file, [names]) / ('sym', name, expr) / ('dot', expr)
        self.braces = False
        self.run = None                             # (memory or address, page, high)
        self.load = None
        self.align = 1
        self.type = None                            # NOLOAD, DSECT, COPY
        self.load_start = []
        self.run_start = []
        self.size_sym = []
        self.parent = None


class Script:
    def __init__(self, linker):
        self.lk = linker
        self.memory = []      # dict(name, page, origin, length)
        self.items = []       # top-level Items
        self.assigns = []     # (name, expr) outside SECTIONS

    # tokens ----------------------------------------------------------
    def tokens(self, text):
        out, pos = [], 0
        while pos < len(text):
            m = TOKEN.match(text, pos)
            if not m or m.end() == pos:
                if text[pos:].strip() == "":
                    break
                raise LinkError(f"command file: cannot read near {text[pos:pos + 40]!r}")
            pos = m.end()
            kind = m.lastgroup
            out.append((kind, m.group(kind)))
        return out

    def read(self, path):
        text = strip_comments(open(path, encoding="latin-1").read().replace("\r", ""))
        # option lines (depth 0, starting with -) are taken out first
        body, depth = [], 0
        for line in text.split("\n"):
            s = line.strip()
            if depth == 0 and s.startswith("-"):
                self.lk.option_line(s)
                body.append("")
                continue
            depth += line.count("{") - line.count("}")
            body.append(line)
        self.toks = self.tokens("\n".join(body))
        self.i = 0
        while self.i < len(self.toks):
            k, t = self.toks[self.i]
            if k == "id" and t.upper() == "MEMORY":
                self.i += 1
                self.parse_memory()
            elif k == "id" and t.upper() == "SECTIONS":
                self.i += 1
                self.expect("{")
                self.items += self.parse_items(None)
            elif k == "id" and self.peek(1) == "=":
                name = t
                self.i += 2
                self.assigns.append((name, self.parse_expr()))
                self.accept(";")
            elif k == "str" or k == "id":
                # a file name in a command file
                self.lk.add_input(t.strip('"'))
                self.i += 1
            else:
                raise LinkError(f"command file: unexpected {t!r}")

    def peek(self, n=0):
        j = self.i + n
        return self.toks[j][1] if j < len(self.toks) else None

    def next(self):
        t = self.toks[self.i][1]
        self.i += 1
        return t

    def accept(self, t):
        if self.peek() is not None and self.peek().upper() == t.upper():
            self.i += 1
            return True
        return False

    def expect(self, t):
        if not self.accept(t):
            raise LinkError(f"command file: expected {t!r}, found {self.peek()!r}")

    # MEMORY ----------------------------------------------------------
    def parse_memory(self):
        self.expect("{")
        page = 0
        while not self.accept("}"):
            if self.accept("PAGE"):
                page = number(self.next())
                self.expect(":")
                continue
            name = self.next()
            if self.accept("("):
                while not self.accept(")"):
                    self.next()
            self.expect(":")
            origin = length = None
            while True:
                key = self.next().lower()
                self.expect("=")
                val = self.parse_expr()
                if key in ("origin", "org", "o"):
                    origin = val
                elif key in ("length", "len", "l"):
                    length = val
                if not self.accept(","):
                    break
            self.memory.append(dict(name=name, page=page, origin=self.lk.eval(origin), length=self.lk.eval(length)))

    # SECTIONS --------------------------------------------------------
    def parse_items(self, parent):
        items = []
        while not self.accept("}"):
            items.append(self.parse_item(parent))
        return items

    def parse_item(self, parent):
        t = self.next()
        if t.upper() in ("UNION", "GROUP"):
            it = Item(t.lower())
            it.parent = parent
            self.accept(":")
            self.parse_specs(it)
            self.expect("{")
            it.members = self.parse_items(it)
            self.parse_specs(it)
            return it
        it = Item("sec", t)
        it.parent = parent
        self.parse_specs(it)
        self.accept(":")
        self.parse_specs(it)
        if self.accept("{"):
            it.braces = True
            self.parse_contents(it)
        self.parse_specs(it)
        return it

    def parse_target(self):
        k, t = self.toks[self.i]
        if k == "num":
            self.i += 1
            target = number(t)
        else:
            target = self.next()
        page = None
        high = False
        if self.accept("PAGE"):
            page = number(self.next())
        if self.peek() == "(" and (self.peek(1) or "").upper() == "HIGH":
            self.i += 3
            high = True
        return (target, page, high)

    def parse_specs(self, it):
        while True:
            t = self.peek()
            if t is None:
                return
            u = t.upper()
            if t == ",":
                self.i += 1
            elif t == ">":
                self.i += 1
                it.load = self.parse_target()
            elif u in ("LOAD", "RUN") and self.peek(1) == "=":
                self.i += 2
                tg = self.parse_target()
                if u == "LOAD":
                    it.load = tg
                else:
                    it.run = tg
            elif u == "PAGE":
                self.i += 1
                p = number(self.next())
                tg = it.load or (None, None, False)
                it.load = (tg[0], p, tg[2])
            elif u == "ALIGN" and self.peek(1) == "(":
                self.i += 2
                it.align = max(it.align, self.lk.eval(self.parse_expr()))
                self.expect(")")
            elif u == "TYPE" and self.peek(1) == "=":
                self.i += 2
                it.type = self.next().upper()
            elif t == "(" and (self.peek(1) or "").upper() in ("DSECT", "NOLOAD", "COPY") and self.peek(2) == ")":
                it.type = self.peek(1).upper()
                self.i += 3
            elif u in ("LOAD_START", "RUN_START", "SIZE") and self.peek(1) == "(":
                self.i += 2
                name = self.next()
                self.expect(")")
                {"LOAD_START": it.load_start, "RUN_START": it.run_start, "SIZE": it.size_sym}[u].append(name)
            else:
                return

    def parse_contents(self, it):
        while not self.accept("}"):
            t = self.peek()
            if t == ";":
                self.i += 1
            elif t == "." and self.peek(1) in ("+=", "="):
                op = self.toks[self.i + 1][1]
                self.i += 2
                it.contents.append(("dot", op, self.parse_expr()))
            elif self.toks[self.i][0] == "id" and self.peek(1) == "=" and t != "*":
                self.i += 2
                it.contents.append(("sym", t, self.parse_expr()))
            else:
                f = self.next().strip('"')
                names = None
                if self.accept("("):
                    names = []
                    while not self.accept(")"):
                        n = self.next()
                        if n != ",":
                            names.append(n)
                it.contents.append(("in", f, names))

    # expressions: a list of tokens kept for later (symbols and '.')
    def parse_expr(self):
        """Tokens of one expression: operands and operators alternate, so it
        ends where an operand is not followed by an operator."""
        out, depth, want_operand = [], 0, True
        ops = {"+", "-", "*", "/", "&", "|"}
        while True:
            t = self.peek()
            if t is None:
                return out
            if want_operand:
                if t in ("-", "~"):
                    pass
                elif t == "(":
                    depth += 1
                else:
                    want_operand = False
            else:
                if t in ops:
                    want_operand = True
                elif t == ")" and depth > 0:
                    depth -= 1
                else:
                    return out
            out.append(self.toks[self.i])
            self.i += 1


# ---------------------------------------------------------------- the linker

class OutSec:
    def __init__(self, item):
        self.item, self.name = item, item.name
        self.inputs = []        # InSec in place order
        self.syms = []          # (name, offset)
        self.size = 0
        self.align = item.align
        self.run = self.load = 0
        self.page = 0
        self.flags = 0
        self.alloc = True       # False: no input sections at all (not placed)
        self.has_load = False


class Linker:
    def __init__(self):
        self.libdirs = []
        self.inputs = []        # files in command order: ('obj', path) / ('lib', path) / ('cmd', path)
        self.out_path, self.map_path = "a.out", None
        self.stack = 0x400
        self.cinit_ram = False
        self.rom_init = False
        self.objs = []
        self.script = Script(self)
        self.symbols = {}       # global name -> address
        self.entry = "_c_int00"
        self.force = set()      # -u: pull these from libraries
        self.archives = {}

    # options ---------------------------------------------------------
    def option_line(self, line):
        self.options(split_args(line))

    def options(self, args):
        i = 0
        while i < len(args):
            a = args[i]
            nxt = lambda: args[i + 1]
            if a.startswith("-@"):
                self.options(split_args(open(a[2:]).read()))
            elif a in ("-z", "-q", "-x", "-priority", "-w", "-a", "-r"):
                pass
            elif a == "-c":
                self.rom_init = True
            elif a == "-cr":
                self.cinit_ram = True
            elif a.startswith("-m"):
                self.map_path = a[2:] or nxt()
                i += 0 if a[2:] else 1
            elif a.startswith("-o"):
                self.out_path = a[2:] or nxt()
                i += 0 if a[2:] else 1
            elif a.startswith("-i"):
                self.libdirs.append(a[2:] or nxt())
                i += 0 if a[2:] else 1
            elif a.startswith("-l"):
                self.add_input(a[2:] or nxt(), lib=True)
                i += 0 if a[2:] else 1
            elif a == "-stack":
                self.stack = self.eval_num(nxt())
                i += 1
            elif a == "-heap":
                i += 1
            elif a.startswith("-u"):
                self.force.add(a[2:] or nxt())
                i += 0 if a[2:] else 1
            elif a == "-e":
                self.entry = nxt()
                i += 1
            elif a.startswith("-"):
                raise LinkError(f"option {a} not supported")
            else:
                self.add_input(a)
            i += 1

    def eval_num(self, t):
        return number(t)

    def add_input(self, name, lib=False):
        p = find_ci(name, ["."] + (self.libdirs if lib else []))
        if p is None:
            raise LinkError(f"cannot find {name}")
        low = p.lower()
        if low.endswith(".cmd"):
            self.inputs.append(("cmd", p))
            self.script.read(p)
        elif open(p, "rb").read(8) == b"!<arch>\n":
            self.inputs.append(("lib", p))
        else:
            self.inputs.append(("obj", p))

    # expressions -----------------------------------------------------
    def eval(self, toks, dot=None, extra=None):
        toks = list(toks) if isinstance(toks, list) else toks
        pos = [0]

        def peek():
            return toks[pos[0]][1] if pos[0] < len(toks) else None

        def atom():
            k, t = toks[pos[0]]
            pos[0] += 1
            if t == "(":
                v = expr()
                pos[0] += 1
                return v
            if t == "-":
                return -atom()
            if t == "~":
                return ~atom()
            if k == "num":
                return number(t)
            if t == ".":
                if dot is None:
                    raise LinkError("'.' outside a section")
                return dot
            if extra and t in extra:
                return extra[t]
            if t in self.symbols:
                return self.symbols[t]
            raise LinkError(f"symbol {t} not defined (in an expression)")

        def term():
            v = atom()
            while peek() in ("*", "/"):
                op = peek()
                pos[0] += 1
                w = atom()
                v = v * w if op == "*" else v // w
            return v

        def expr():
            v = term()
            while peek() in ("+", "-", "&", "|"):
                op = peek()
                pos[0] += 1
                w = term()
                v = {"+": v + w, "-": v - w, "&": v & w, "|": v | w}[op]
            return v

        if isinstance(toks, int):
            return toks
        return expr()

    # loading ---------------------------------------------------------
    def archive(self, path):
        """The COFF members of an archive (read once)."""
        if path not in self.archives:
            self.archives[path] = [(n, d) for n, d in read_archive(path)
                                   if d[:2] in (b"\xc2\x00", b"\xc1\x00")]
        return self.archives[path]

    def load_all(self):
        for kind, p in self.inputs:
            if kind == "obj":
                self.objs.append(Obj(open(p, "rb").read(), os.path.basename(p)))
        defined = set()
        undefined = set()
        for o in self.objs:
            for y in o.syms:
                if y and y["sclass"] == C_EXT:
                    (defined if y["scnum"] != 0 else undefined).add(y["name"])
        undefined |= self.force
        script_syms = {n for n, _ in self.script.assigns}
        for it in walk(self.script.items):
            if it.kind == "sec":
                script_syms |= {c[1] for c in it.contents if c[0] == "sym"}
                script_syms |= set(it.load_start + it.run_start + it.size_sym)
        need = undefined - defined - script_syms - LINKER_SYMBOLS
        # archives: pull members that define what is still needed (again
        # and again, as -x does)
        libs = [p for k, p in self.inputs if k == "lib"]
        changed = True
        while need and changed:
            changed = False
            for p in libs:
                for mname, data in self.archive(p):
                    o = Obj(data, mname, lib=os.path.basename(p))
                    defs = {y["name"] for y in o.syms if y and y["sclass"] == C_EXT and y["scnum"] != 0}
                    if defs & need:
                        self.objs.append(o)
                        defined |= defs
                        for y in o.syms:
                            if y and y["sclass"] == C_EXT and y["scnum"] == 0:
                                undefined.add(y["name"])
                        need = undefined - defined - script_syms - LINKER_SYMBOLS
                        changed = True
        if need:
            raise LinkError("undefined symbols: " + ", ".join(sorted(need)))
        self.drop_unused()

    def drop_unused(self):
        """Sections marked STYP_CLINK (the compiler's .const:name ones) are
        linked only when something linked refers to them."""
        where = {}
        for ob in self.objs:
            for y in ob.syms:
                if y and y["sclass"] == C_EXT and y["scnum"] > 0:
                    where[y["name"]] = ob.secs[y["scnum"] - 1]
        # the order matters too: lnk500 lists kept ones after the others,
        # in the order they are found to be used (ties in placement keep it)
        order = [s for ob in self.objs for s in ob.secs
                 if not s.flags & STYP_CLINK and not s.name.startswith(".debug")]
        keep = {id(s) for s in order}
        i = 0
        while i < len(order):
            s = order[i]
            i += 1
            for _v, symndx, _e, _t in s.rel:
                if symndx == -1:
                    continue
                y = s.obj.syms[symndx]
                if y["scnum"] > 0:
                    u = s.obj.secs[y["scnum"] - 1]
                elif y["scnum"] == 0 and y["name"] in where:
                    u = where[y["name"]]
                else:
                    continue
                if id(u) not in keep:
                    keep.add(id(u))
                    order.append(u)
        order += [s for ob in self.objs for s in ob.secs if s.name.startswith(".debug")]
        for ob in self.objs:
            for s in ob.secs:
                s.dropped = id(s) not in keep
        self.in_order = order

    # input sections to output sections -------------------------------
    def assign(self):
        self.outs = []
        self.out_of = {}
        for it in walk(self.script.items):
            if it.kind == "sec":
                o = OutSec(it)
                it.out = o
                self.outs.append(o)
                self.out_of[it.name] = o
        all_in = [s for s in self.in_order if not s.name.startswith("$build")]
        taken = set()

        def matches(sec, names):
            if names is None:
                return True
            for n in names:
                if sec.name == n or sec.name.startswith(n + ":"):
                    return True
            return False

        def file_match(sec, f):
            if f == "*":
                return True
            base = re.split(r"[\\/]", f)[-1].lower()
            if sec.obj.lib:
                return sec.obj.lib.lower() == base or sec.obj.name.lower() == base
            return sec.obj.name.lower() == base

        # the spec list: explicit file names first, then '*', then the empty
        # default (same name), each in script order
        specs = []
        for o in self.outs:
            for n, c in enumerate(o.item.contents):
                if c[0] == "in":
                    specs.append((0 if c[1] != "*" else 1, o, n, c))
            if not any(c[0] == "in" for c in o.item.contents):
                specs.append((2, o, -1, ("in", "*", [o.name])))
        specs.sort(key=lambda s: s[0])
        self.spec_inputs = {}
        for prio, o, n, c in specs:
            got = [s for s in all_in if id(s) not in taken and file_match(s, c[1]) and matches(s, c[2])]
            for s in got:
                taken.add(id(s))
            self.spec_inputs[(id(o), n)] = got
        # what no spec names: output sections of their own (orphans)
        self.orphans = []
        for s in all_in:
            if id(s) in taken or s.name.startswith((".debug", "$")):
                continue
            o = self.out_of.get(s.name)
            if o is None:
                it = Item("sec", s.name)
                it.braces = True
                o = OutSec(it)
                it.out = o
                self.outs.append(o)
                self.out_of[s.name] = o
                self.orphans.append(it)
                self.spec_inputs[(id(o), -1)] = []
            self.spec_inputs[(id(o), -1)].append(s)
            taken.add(id(s))

    # sizes of output sections -----------------------------------------
    def layout(self):
        for o in self.outs:
            it = o.item
            parts = []
            for n, c in enumerate(it.contents):
                if c[0] == "in":
                    parts.append(("in", self.spec_inputs.get((id(o), n), [])))
                else:
                    parts.append(c)
            if (id(o), -1) in self.spec_inputs:
                parts.append(("in", self.spec_inputs[(id(o), -1)]))
            end = 0
            has_any = False
            for p in parts:
                if p[0] == "in":
                    # largest first; equal sizes by section name, then file
                    # name (one case in TI's WMA library goes otherwise)
                    secs = sorted(p[1], key=lambda s: (-s.size, s.name, s.obj.name))
                    if secs:
                        # the spec's block starts at its largest alignment
                        end = align_up(end, max(s.align for s in secs))
                    holes = []      # only this spec's sections fill its holes
                    for s in secs:
                        has_any = True
                        pos = None
                        for h in holes:
                            a = align_up(h[0], s.align)
                            if s.size and a + s.size <= h[1]:
                                pos = a
                                holes.remove(h)
                                if a > h[0]:
                                    holes.append((h[0], a))
                                if a + s.size < h[1]:
                                    holes.append((a + s.size, h[1]))
                                holes.sort()
                                break
                        if pos is None:
                            a = align_up(end, s.align)
                            if a > end:
                                holes.append((end, a))
                            pos = a
                            end = a + s.size
                        s.out, s.offset = o, pos
                        o.inputs.append(s)
                        o.align = max(o.align, s.align)
                elif p[0] == "dot":
                    has_any = True
                    v = self.eval(p[2], dot=end)
                    end = end + v if p[1] == "+=" else v
                elif p[0] == "sym":
                    has_any = True
                    o.syms.append((p[1], p[2], end))
            if o.name == ".cinit" and self.rom_init and has_any:
                end += 1        # the table ends with a 0 word (-c)
            o.size = end
            o.inputs.sort(key=lambda s: s.offset)
            o.alloc = has_any
            # the kind: from the input sections with something in them; if
            # all are empty, from named empty ones (not .text/.data/.bss);
            # else uninitialized
            kinds = STYP_TEXT | STYP_DATA | STYP_BSS
            fl = 0
            for s in o.inputs:
                if s.size:
                    fl |= s.flags & kinds
            if not fl and not any(c[0] == "sym" for c in it.contents):
                for s in o.inputs:
                    if s.name not in (".text", ".data", ".bss"):
                        fl |= s.flags & kinds
            if fl & STYP_BSS and fl & (STYP_TEXT | STYP_DATA):
                fl &= ~STYP_BSS
            o.flags = fl or (STYP_BSS if o.alloc else 0)

    # memory ----------------------------------------------------------
    def memory(self, target, page):
        """The memory area for target (a name, or an address)."""
        if isinstance(target, int):
            return None
        for m in self.areas:
            if m["name"].upper() == str(target).upper() and (page is None or m["page"] == page):
                return m
        raise LinkError(f"memory {target} (page {page}) not defined")

    def place(self, area, size, align, high):
        """First fit (or last, for HIGH) in area; returns the address."""
        if size == 0:
            return area["origin"]
        best = None
        for (a, b) in area["free"]:
            if high:
                x = (b - size) // align * align
                if x >= a:
                    best = (x, (a, b))
            else:
                x = align_up(a, align)
                if x + size <= b:
                    best = (x, (a, b))
                    break
        if best is None:
            raise LinkError(f"no room for {size:#x} words in {area['name']}")
        x, (a, b) = best
        area["free"].remove((a, b))
        if a < x:
            area["free"].append((a, x))
        if x + size < b:
            area["free"].append((x + size, b))
        area["free"].sort()
        area["used"] += size
        return x

    def unit_size(self, it):
        """(size, align) of an item at run time."""
        if it.kind == "sec":
            o = it.out
            if it.type == "DSECT":
                return 0, o.align
            return o.size, max(o.align, it.align)
        if it.kind == "union":
            sz, al = 0, it.align
            for m in it.members:
                s, a = self.unit_size(m)
                sz, al = max(sz, s), max(al, a)
            return sz, al
        end, al = 0, it.align
        for m in it.members:
            s, a = self.unit_size(m)
            end = align_up(end, a) + s
            al = max(al, a)
        return end, al

    def set_run(self, it, addr, page):
        if it.kind == "sec":
            o = it.out
            o.run, o.page = addr, page
            if not o.has_load:
                o.load = addr
            return
        if it.kind == "union":
            for m in it.members:
                self.set_run(m, align_up(addr, self.unit_size(m)[1]), page)
            return
        cur = addr
        for m in it.members:
            s, a = self.unit_size(m)
            cur = align_up(cur, a)
            self.set_run(m, cur, page)
            cur += s

    def holds(self, it):
        """Does an item hold anything to place?"""
        if it.kind == "sec":
            return it.out.alloc and it.type != "DSECT"
        return any(self.holds(m) for m in it.members)

    def mark_members(self, it):
        """Members of a union/group that holds something are all placed,
        empty ones too (uninitialized, size 0); else none of them."""
        if it.kind == "sec":
            return
        full = self.holds(it)
        for m in it.members:
            if m.kind == "sec":
                if full and not m.out.alloc:
                    m.out.alloc = True
                    m.out.flags = m.out.flags or STYP_BSS
                if full and m.type == "DSECT":
                    m.out.alloc = True
                    m.out.flags = m.out.flags or STYP_BSS
                if not full:
                    m.out.alloc = False
            else:
                if not full:
                    for x in walk([m]):
                        if x.kind == "sec":
                            x.out.alloc = False
                else:
                    self.mark_members(m)

    def allocate(self):
        for it in self.script.items:
            if it.kind != "sec":
                self.mark_members(it)
        self.areas = []
        for m in self.script.memory:
            self.areas.append(dict(m, free=[(m["origin"], m["origin"] + m["length"])], used=0))
        units = []      # (size, order, callback)
        order = [0]

        def add(size, align, area, high, cb):
            units.append((size, order[0], align, area, high, cb))
            order[0] += 1

        def visit(it, top):
            if it.kind == "sec":
                o = it.out
                if not o.alloc or (it.type == "DSECT" and top):
                    if top:
                        o.run = o.load = 0
                    return
                if it.type == "DSECT":
                    return
                # a separate load place
                if it.load is not None and (not top or it.run is not None):
                    tg = it.load
                    area = self.memory(tg[0], tg[1])
                    o.has_load = True
                    sz, al = self.unit_size(it)

                    def cb(x, o=o, area=area):
                        o.load = x
                        o.load_page = area["page"]
                    if sz:
                        add(sz, al, area, tg[2], cb)
                    else:
                        o.has_load = False
                if top:
                    tg = it.run or it.load
                    if tg is None:
                        tg = self.default_area(o)
                    area = self.memory(tg[0], tg[1])
                    sz, al = self.unit_size(it)
                    add(sz, al, area, tg[2], lambda x, it=it, area=area: self.set_run(it, x, area["page"]))
                return
            if top:
                tg = it.run or it.load
                area = self.memory(tg[0], tg[1])
                sz, al = self.unit_size(it)
                add(sz, al, area, tg[2], lambda x, it=it, area=area: self.set_run(it, x, area["page"]))
            for m in it.members:
                visit(m, False)

        for it in self.script.items:
            visit(it, True)
        units.sort(key=lambda u: (-u[0], u[1]))
        for size, _, align, area, high, cb in units:
            cb(self.place(area, size, align, high))
        # sections the script doesn't name: afterwards, where they fit
        units.clear()
        for it in self.orphans:
            visit(it, True)
        units.sort(key=lambda u: (-u[0], u[1]))
        for size, _, align, area, high, cb in units:
            cb(self.place(area, size, align, high))
        for o in self.outs:
            if o.has_load and hasattr(o, "load_page") and o.load_page is not None:
                o.page = o.load_page

    def default_area(self, o):
        """Where a section the script doesn't place goes: the first memory
        area of page 0 (code, data) or page 1 (uninitialized) with room."""
        page = 1 if o.flags & STYP_BSS or not o.flags & (STYP_TEXT | STYP_DATA) else 0
        if o.flags & STYP_DATA and o.size == 0:
            page = 0
        for m in self.areas:
            if m["page"] != page:
                continue
            for (a, b) in m["free"]:
                if align_up(a, o.align) + o.size <= b and a < b:
                    return (m["name"], page, False)
        raise LinkError(f"no room for {o.name}")

    # symbols ---------------------------------------------------------
    def resolve(self):
        sym = self.symbols
        # objects' symbols first (script assignments may use them)
        for ob in self.objs:
            for y in ob.syms:
                if y and y["sclass"] == C_EXT and y["scnum"] != 0:
                    if y["scnum"] > 0:
                        s = ob.secs[y["scnum"] - 1]
                        if s.out is None:
                            continue
                        v = s.addr() + y["value"]
                    else:
                        v = y["value"]
                    if y["name"] in sym and y["name"] != "__lflags" and sym[y["name"]] != v:
                        raise LinkError(f"{y['name']} defined twice")
                    sym[y["name"]] = v
        for o in self.outs:
            for n in o.item.load_start:
                sym[n] = o.load
            for n in o.item.run_start:
                sym[n] = o.run
            for n in o.item.size_sym:
                sym[n] = o.size
        # the linker's own: table addresses, or -1 when there is no table
        for name, sec in (("cinit", ".cinit"), ("pinit", ".pinit"), ("binit", ".binit")):
            o = self.out_of.get(sec)
            v = o.run if (o and o.alloc and o.size and self.rom_init) else -1
            sym.setdefault(name, v)
            sym.setdefault("___%s__" % name, v)
        sym.setdefault("__STACK_SIZE", self.stack)
        # assignments, in any order: again until all are done
        todo = [(n, e, None) for n, e in self.script.assigns]
        todo += [(n, e, o.run + off) for o in self.outs for n, e, off in o.syms]
        while todo:
            left = []
            for n, e, dot in todo:
                try:
                    sym[n] = self.eval(e, dot=dot)
                except LinkError:
                    left.append((n, e, dot))
            if len(left) == len(todo):
                self.eval(left[0][1], dot=left[0][2])     # raises with the name
            todo = left

    def relocate(self):
        for ob in self.objs:
            for s in ob.secs:
                if s.out is None or s.words is None or not s.rel:
                    continue
                w = s.words
                for vaddr, symndx, _ext, typ in s.rel:
                    if symndx == -1:
                        delta = s.addr()
                    else:
                        y = ob.syms[symndx]
                        if y["scnum"] > 0:
                            ts = ob.secs[y["scnum"] - 1]
                            if ts.out is None:
                                raise LinkError(f"{ob.name}: relocation against {ts.name}, which is not placed")
                            delta = ts.addr()
                        elif y["scnum"] == 0:
                            if y["name"] not in self.symbols:
                                raise LinkError(f"{ob.name}: {y['name']} not defined")
                            delta = self.symbols[y["name"]]
                        else:
                            delta = 0
                    r = vaddr
                    if typ == 0x2C:
                        w[r] = (w[r] + delta) & 0xFFFF
                    elif typ == 0x2B:
                        old = ((w[r] & 0x7F) << 16) | w[r + 1]
                        new = (old + delta) & 0x7FFFFF
                        w[r] = (w[r] & ~0x7F & 0xFFFF) | (new >> 16)
                        w[r + 1] = new & 0xFFFF
                    elif typ == 0x2D:
                        new = (((w[r] & 0x7F) << 16) + delta) >> 16 & 0x7F
                        w[r] = (w[r] & ~0x7F & 0xFFFF) | new
                    else:
                        raise LinkError(f"{ob.name} ({s.name}): relocation kind {typ:#x} not supported")

    # output ------------------------------------------------------------
    def write_out(self):
        secs = [o for o in self.outs]
        nsec = len(secs)
        hdr_size = 22 + 28 + 48 * nsec
        data, pos = [], hdr_size
        heads = []
        strtab = bytearray(b"\0\0\0\0")
        for o in secs:
            fl = o.flags
            al = 0
            while (1 << al) < max(o.align, o.item.align):
                al += 1
            if not o.alloc:
                fl = STYP_COPY
                run = load = 0
                o.page = 0
            else:
                run, load = o.run, o.load
            if o.item.type == "NOLOAD":
                fl |= STYP_NOLOAD
            if o.item.type == "DSECT":
                fl |= STYP_DSECT
            fl |= al << 8
            raw = 0
            body = b""
            if o.alloc and o.size and not fl & (STYP_BSS | STYP_DSECT | STYP_COPY | STYP_NOLOAD):
                words = [0] * o.size
                for s in o.inputs:
                    if s.words:
                        words[s.offset:s.offset + s.size] = s.words
                body = struct.pack("<%dH" % o.size, *words)
                raw = pos
                pos += len(body)
                data.append(body)
            nm = o.name.encode("latin-1")
            if len(nm) > 8:
                name8 = b"\0\0\0\0" + struct.pack("<I", len(strtab))
                strtab += nm + b"\0"
            else:
                name8 = nm.ljust(8, b"\0")
            heads.append(name8 + struct.pack("<iiiiiIIIIHH", run, load, o.size, raw, 0, 0, 0, 0, fl, 0, o.page))
        struct.pack_into("<I", strtab, 0, len(strtab))
        entry = self.symbols.get(self.entry, 0)
        fhdr = struct.pack("<HHiiiHHH", 0xC2, nsec, 0, pos, 0, 28, 0x1103, 0x98)
        ohdr = struct.pack("<hhiiiiii", 0x108, 0, 0, 0, 0, entry, 0, 0)
        with open(self.out_path, "wb") as f:
            f.write(fhdr + ohdr + b"".join(heads) + b"".join(data) + bytes(strtab))

    def write_map(self):
        if not self.map_path:
            return
        with open(self.map_path, "w") as f:
            f.write("lnk54.py link map\n\nOUTPUT FILE NAME:   <%s>\nENTRY POINT SYMBOL: \"%s\"  address: %08x\n\n"
                    % (self.out_path, self.entry, self.symbols.get(self.entry, 0)))
            f.write("SECTION ALLOCATION MAP\n\n")
            for o in self.outs:
                f.write("%-10s %d    %08x    %08x     %s\n" % (o.name, o.page, o.run, o.size,
                        "UNINITIALIZED" if o.flags & STYP_BSS else ""))
                for s in o.inputs:
                    who = ("%s : %s" % (s.obj.lib, s.obj.name)) if s.obj.lib else s.obj.name
                    f.write("                  %08x    %08x     %s (%s)\n" % (s.addr(), s.size, who, s.name))
                f.write("\n")
            f.write("\nGLOBAL SYMBOLS: SORTED BY Symbol Address \n\naddress    name\n--------   ----\n")
            for n, v in sorted(self.symbols.items(), key=lambda x: (x[1], x[0])):
                f.write("%08x   %s\n" % (v & 0xFFFFFFFF, n))

    def link(self):
        self.load_all()
        self.assign()
        self.layout()
        self.allocate()
        self.resolve()
        self.relocate()
        self.write_out()
        self.write_map()


LINKER_SYMBOLS = {"cinit", "___cinit__", "pinit", "___pinit__", "binit", "___binit__", "__STACK_SIZE"}


def walk(items):
    for it in items:
        yield it
        if it.kind != "sec":
            yield from walk(it.members)


def align_up(x, a):
    return (x + a - 1) // a * a


def split_args(text):
    out = []
    for m in re.finditer(r'"([^"]*)"|(\S+)', text):
        a = m.group(1) if m.group(1) is not None else m.group(2)
        # -m"x" / -o"x" / -i"x"
        a = a.replace('"', "")
        out.append(a)
    return out


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    lk = Linker()
    try:
        lk.options(sys.argv[1:])
        lk.link()
    except LinkError as e:
        raise SystemExit("lnk54: " + str(e))
