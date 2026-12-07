#!/usr/bin/env python3
"""gas54.py - bobris: assemble C54x source with GNU as (binutils tic54x-coff)
the way TI's asm500 does it in this build.

    gas54.py [-dNAME[=v]]... [-Idir]... -o out.obj file.asm

Maps what build.py gives TI's tools: -v548 -> -mcpu=548, -mf -> far mode
(and __far_mode = 1, which asm500 sets itself), -dNAME -> NAME = 1.

GNU as gets a prepared copy of the source and of every file it includes
(same line numbers): include paths with \\ and in any case are found the way
Wine finds them, and .c_mode is dropped (asm500 ignores it with -mf), as are the DWARF
debug directives of compiler output (no debug sections).


Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AS = os.path.join(ROOT, "binutils", "bin", "tic54x-coff-as")


# an .include, maybe after a label on the same line
INCLUDE = re.compile(r'^((?:[\w$.:]+:?)?\s*\.include\s+)("([^"]*)"|([^\s;]+))(.*)$', re.I)
C_MODE = re.compile(r"^\s*\.c_mode\b", re.I)
# TI compiler output: DWARF debug directives (debug sections only, which the
# firmware image doesn't hold) and the options note: dropped
# "FP .set AR7" (compiler output): GNU as only knows *ARx(..) by name, so
# the alias becomes a text substitution, as asm500 treats it
REG_ALIAS = re.compile(r"^(\w+)\s+\.set\s+(AR[0-7]|SP)\s*(;.*)?$", re.I)
# "name: .set value": GNU makes name a label first (value = place + 1)
SET_COLON = re.compile(r"^(\S+):(\s+\.(set|equ)\b.*)$", re.I)
DEBUG = re.compile(r"^(\S*\s+)?\.(dw\w*|compiler_opts)\b", re.I)


def find_ci(name, dirs):
    """name (\\ or /, any case) in the first of dirs that has it, or None."""
    parts = [p for p in name.replace("\\", "/").split("/") if p not in ("", ".")]
    for d in dirs:
        cur = d
        for p in parts:
            if p == "..":
                cur = os.path.dirname(cur)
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
                return cur
    return None


class Prepare:
    """Copies of a source and its includes for GNU as, in a temp folder."""

    def __init__(self, incdirs, tmp):
        self.incdirs, self.tmp, self.done = incdirs, tmp, {}

    def file(self, path):
        path = os.path.realpath(path)
        if path in self.done:
            return self.done[path]
        out = os.path.join(self.tmp, "%d_%s" % (len(self.done), os.path.basename(path)))
        self.done[path] = out
        here = os.path.dirname(path)
        lines = []
        for line in open(path, encoding="latin-1").read().split("\n"):
            m = INCLUDE.match(line)
            if m:
                name = m.group(3) if m.group(3) is not None else m.group(4)
                found = find_ci(name, [here] + self.incdirs)
                if found:
                    line = '%s"%s"%s' % (m.group(1), self.file(found), m.group(5))
            elif SET_COLON.match(line) and not REG_ALIAS.match(SET_COLON.sub(r"\1\2", line)):
                line = SET_COLON.sub(r"\1\2", line)
            elif REG_ALIAS.match(line):
                m = REG_ALIAS.match(line)
                line = "\t.asg\t%s, %s" % (m.group(2), m.group(1))
            elif DEBUG.match(line):
                line = ";" + line
            elif C_MODE.match(line):
                line = ";" + line
            lines.append(line)
        open(out, "w", encoding="latin-1").write("\n".join(lines))
        return out


def command(args):
    out, src, cmd = None, None, [AS, "-mcpu=548", "-mfar-mode", "--defsym", "__far_mode=1"]
    i = 0
    while i < len(args):
        a = args[i]
        if a == "-o":
            out = args[i + 1]; i += 1
        elif a.startswith("-d"):
            name, _, val = a[2:].partition("=")
            cmd += ["--defsym", f"{name}={val or 1}"]
        elif a.startswith("-I"):
            cmd += ["-I", a[2:]]
        else:
            src = a
        i += 1
    return cmd, out, src


def assemble(args):
    cmd, out, src = command(args)
    incdirs = [cmd[i + 1] for i, a in enumerate(cmd) if a == "-I"]
    tmp = tempfile.mkdtemp(prefix="gas54_")
    try:
        prepared = Prepare([os.path.abspath(d) for d in incdirs], tmp).file(src)
        r = subprocess.run(cmd + ["-o", out, prepared], capture_output=True, text=True, errors="replace")
        # report the real file names
        msg = re.sub(re.escape(tmp) + r"/\d+_", "", r.stdout + r.stderr)
        # TI's sources use .def/.ref throughout; GNU only calls them old
        msg = "\n".join(l for l in msg.splitlines() if "Use of .def/.ref is deprecated" not in l
                        and not l.endswith("Assembler messages:"))
        msg = msg + "\n" if msg.strip() else ""
        sys.stderr.write(msg)
        return r.returncode
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    sys.exit(assemble(sys.argv[1:]))
