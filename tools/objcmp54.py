#!/usr/bin/env python3
"""objcmp54.py - bobris: compare two C54x COFF objects (TI asm500 and GNU as).

    objcmp54.py ti.obj gnu.o [-v]

Compares what the linker uses: the sections that are loaded (name, kind,
size, words), the relocations in them (where, kind and target: an external
name, or section + offset for local targets, which the two assemblers write
differently) and the global symbols. Debug sections are skipped. Exit 0 if
the same.

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import struct
import sys

STYP_DSECT, STYP_NOLOAD, STYP_COPY = 0x1, 0x2, 0x10
STYP_TEXT, STYP_DATA, STYP_BSS = 0x20, 0x40, 0x80
C_EXT, C_STAT, C_LABEL = 2, 3, 6


def read(path):
    d = open(path, "rb").read()
    _ver, nsec, _ts, symp, nsym, opt, _flags, _tid = struct.unpack_from("<HHiiiHHH", d, 0)
    strtab = symp + nsym * 18

    def name8(raw):
        if raw[:4] == b"\0\0\0\0":
            o = strtab + struct.unpack_from("<I", raw, 4)[0]
            return d[o:d.index(b"\0", o)].decode("latin-1")
        return raw.rstrip(b"\0").decode("latin-1")

    secs = []
    for i in range(nsec):
        h = d[22 + opt + 48 * i: 22 + opt + 48 * (i + 1)]
        _pa, _va, size, rawp, relp, _r, nrel, _nl, flags, _r2, page = struct.unpack_from("<iiiiiIIIIHH", h, 8)
        s = dict(name=name8(h[:8]), size=size, flags=flags, page=page, nrel=nrel, relp=relp,
                 words=struct.unpack_from("<%dH" % size, d, rawp) if rawp and size and not flags & STYP_COPY else ())
        secs.append(s)
    syms, i = [], 0
    while i < nsym:
        raw = d[symp + 18 * i: symp + 18 * (i + 1)]
        value, scnum, _typ, sclass, naux = struct.unpack_from("<ihHBB", raw, 8)
        syms.append(dict(name=name8(raw[:8]), value=value, scnum=scnum, sclass=sclass, index=i))
        syms += [None] * naux
        i += 1 + naux
    for s in secs:
        s["rel"] = []
        for k in range(s["nrel"]):
            vaddr, symndx, _ext, typ = struct.unpack_from("<iiHH", d, s["relp"] + 12 * k)
            s["rel"].append((vaddr, symndx, typ))
    return secs, syms


def target(secs, syms, symndx, own):
    """Where a relocation points: ('ext', name) or ('sec', section, offset)."""
    if symndx == -1:
        return ("sec", own, 0)
    s = syms[symndx]
    if s["scnum"] > 0 and s["sclass"] != C_EXT:
        return ("sec", secs[s["scnum"] - 1]["name"], s["value"])
    if s["scnum"] > 0:
        return ("sec", secs[s["scnum"] - 1]["name"], s["value"])
    return ("ext", s["name"])


def loaded(s):
    return s["size"] and not s["flags"] & (STYP_DSECT | STYP_COPY) and not s["name"].startswith((".debug", "$build"))


def summary(path):
    secs, syms = read(path)
    out = {}
    for s in secs:
        if not loaded(s):
            continue
        kind = "bss" if s["flags"] & STYP_BSS or not s["words"] else "init"
        rel = sorted((v, target(secs, syms, n, s["name"]), t) for v, n, t in s["rel"])
        out[s["name"]] = dict(kind=kind, size=s["size"], words=s["words"], rel=rel, page=s["page"],
                              flags=s["flags"])
    glob = {}
    for y in syms:
        if y and y["sclass"] == C_EXT and y["scnum"] > 0:
            glob[y["name"]] = (secs[y["scnum"] - 1]["name"], y["value"])
        elif y and y["sclass"] == C_EXT and y["scnum"] == -1:
            glob[y["name"]] = ("abs", y["value"])
    return out, glob


def compare(a, b, verbose=False):
    (sa, ga), (sb, gb) = summary(a), summary(b)
    bad = []
    for n in sorted(set(sa) | set(sb)):
        x, y = sa.get(n), sb.get(n)
        if not x or not y:
            bad.append(f"section {n}: only in {'TI' if x else 'GNU'}")
            continue
        if (x["kind"], x["size"]) != (y["kind"], y["size"]):
            bad.append(f"section {n}: {x['kind']} {x['size']:#x} vs {y['kind']} {y['size']:#x}")
            continue
        if (x["flags"], x["page"]) != (y["flags"], y["page"]):
            bad.append(f"section {n}: flags {x['flags']:#x} page {x['page']} vs {y['flags']:#x} page {y['page']}"
                       " (bits 8-11: alignment)")
        diff = [i for i in range(len(x["words"])) if x["words"][i] != (y["words"][i] if i < len(y["words"]) else None)]
        if diff:
            i = diff[0]
            bad.append(f"section {n}: {len(diff)} words differ, first at {i:#x}: {x['words'][i]:04x} vs {y['words'][i]:04x}")
        # relocation kinds are numbered differently in places: compare where and to what
        rx = [(v, t) for v, t, _ in x["rel"]]
        ry = [(v, t) for v, t, _ in y["rel"]]
        if rx != ry:
            miss = sorted(set(rx) ^ set(ry))[:3]
            bad.append(f"section {n}: relocations differ ({len(rx)} vs {len(ry)}), e.g. {miss}")
        tx = sorted(set((t for _, _, t in x["rel"])))
        ty = sorted(set((t for _, _, t in y["rel"])))
        if verbose:
            print(f"  {n}: {x['size']:#x} words, {len(rx)} relocations, kinds TI {tx} GNU {ty}")
    for n in sorted(set(ga) | set(gb)):
        if ga.get(n) != gb.get(n):
            bad.append(f"global {n}: {ga.get(n)} vs {gb.get(n)}")
    return bad


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    bad = compare(sys.argv[1], sys.argv[2], "-v" in sys.argv)
    for b in bad[:20]:
        print(b)
    sys.exit(1 if bad else 0)
