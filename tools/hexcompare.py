#!/usr/bin/env python3
"""Compare two Intel-hex firmware images region by region.

    hexcompare.py ours.hex reference.hex [block_kib]
"""
import sys
from collections import defaultdict


def load(path):
    mem = {}
    base = 0
    trailer = b""
    with open(path, "rb") as f:
        for raw in f:
            line = raw.strip()
            if not line.startswith(b":"):
                trailer += raw
                continue
            rec = bytes.fromhex(line[1:].decode())
            n, addr, typ, data = rec[0], (rec[1] << 8) | rec[2], rec[3], rec[4:4 + rec[0]]
            if typ == 0:
                for i, b in enumerate(data):
                    mem[base + addr + i] = b
            elif typ == 2:
                base = int.from_bytes(data, "big") << 4
            elif typ == 4:
                base = int.from_bytes(data, "big") << 16
    return mem, trailer


def main():
    a, ta = load(sys.argv[1])
    b, tb = load(sys.argv[2])
    blk = int(sys.argv[3]) * 1024 if len(sys.argv) > 3 else 64 * 1024
    print(f"ours: {len(a)} bytes of data   reference: {len(b)} bytes of data")
    print(f"trailers: ours {ta!r}  reference {tb!r}")
    blocks = defaultdict(lambda: [0, 0, 0, 0])  # only-ours, only-ref, same, different
    for addr in a.keys() | b.keys():
        k = addr // blk
        if addr not in b:
            blocks[k][0] += 1
        elif addr not in a:
            blocks[k][1] += 1
        elif a[addr] == b[addr]:
            blocks[k][2] += 1
        else:
            blocks[k][3] += 1
    tot = [0, 0, 0, 0]
    print(f"{'block':>10} {'only ours':>10} {'only ref':>9} {'same':>8} {'different':>10}")
    for k in sorted(blocks):
        v = blocks[k]
        tot = [x + y for x, y in zip(tot, v)]
        print(f"{k * blk:#10x} {v[0]:>10} {v[1]:>9} {v[2]:>8} {v[3]:>10}")
    both = tot[2] + tot[3]
    print(f"{'total':>10} {tot[0]:>10} {tot[1]:>9} {tot[2]:>8} {tot[3]:>10}   "
          f"identical where both have data: {100 * tot[2] / both:.1f}%")


if __name__ == "__main__":
    main()
