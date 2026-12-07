#!/usr/bin/env python3
"""lnkcmp54.py - bobris: compare two linked C54x COFF files (lnk500 and
tools/lnk54.py): every section's run and load address, size, flags, page
and words. Exit 0 if the same.

    lnkcmp54.py ti.out ours.out [max lines]

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import struct
import sys


def read(path):
    d = open(path, "rb").read()
    _v, nsec, _ts, symp, nsym, opt, _f, _t = struct.unpack_from("<HHiiiHHH", d, 0)
    strtab = symp + nsym * 18
    out = {}
    for i in range(nsec):
        h = d[22 + opt + 48 * i: 22 + opt + 48 * (i + 1)]
        if h[:4] == b"\0\0\0\0":
            o = strtab + struct.unpack_from("<I", h, 4)[0]
            name = d[o:d.index(b"\0", o)].decode("latin-1")
        else:
            name = h[:8].rstrip(b"\0").decode("latin-1")
        run, load, size, rawp, _rp, _r, _nr, _nl, flags, _r2, page = struct.unpack_from("<iiiiiIIIIHH", h, 8)
        if name.startswith(".debug"):
            continue        # sizes in bytes; not loaded
        words = struct.unpack_from("<%dH" % size, d, rawp) if rawp and size else None
        out[name] = dict(run=run, load=load, size=size, flags=flags, page=page, words=words)
    return out


def compare(a, b):
    bad = []
    for n in sorted(set(a) | set(b), key=lambda n: (a.get(n) or b.get(n))["run"]):
        if n.startswith((".debug", "$build")):
            continue
        x, y = a.get(n), b.get(n)
        if not x or not y:
            bad.append(f"{n}: only in {'TI' if x else 'ours'}")
            continue
        d = [k for k in ("run", "load", "size", "flags", "page") if x[k] != y[k]]
        if d:
            bad.append(f"{n}: " + ", ".join(f"{k} {x[k]:#x} vs {y[k]:#x}" for k in d))
            continue
        if x["words"] != y["words"]:
            if x["words"] is None or y["words"] is None:
                bad.append(f"{n}: data in {'TI' if x['words'] else 'ours'} only")
            else:
                diff = [i for i in range(len(x["words"])) if x["words"][i] != y["words"][i]]
                i = diff[0]
                bad.append(f"{n}: {len(diff)} words differ, first at {x['run'] + i:#x}: {x['words'][i]:04x} vs {y['words'][i]:04x}")
    return bad


if __name__ == "__main__":
    bad = compare(read(sys.argv[1]), read(sys.argv[2]))
    for line in bad[:int(sys.argv[3]) if len(sys.argv) > 3 else 60]:
        print(line)
    print(f"{len(bad)} sections differ")
    sys.exit(1 if bad else 0)
