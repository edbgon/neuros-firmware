#!/usr/bin/env python3
"""image54.py - bobris: the Neuros flash image, in place of image.exe and the
other three post-build tools (hexmerger, bootversion, emuflash).

    image54.py image build/image.cmd          (run in the project folder)
    image54.py merge first.hex second.hex out.hex
    image54.py bootversion flashall.hex
    image54.py emuflash Private_Source/Neuros200.cmd

Gives the same output as the old tools, byte for byte (checked with
IMAGE=check in the development tree). Written from the firmware's own
source (FLASH/flash.h, BTLDR/BTLDR_backup.c: the flash sectors, the
parameter header and its checksum), TI's documentation of the C54x boot
table, and from comparing outputs. The code of image.exe was not used.

The image (all addresses in 16-bit words of the flash):

  0x2000, 0x3000   two copies of the parameter header (256 words):
                   5 entries, one after the other from word 0: address
                   (2 words), length (2), checksum (2), description (ASCII,
                   two characters per word, then two NULs, padded to a
                   word);
                   then blank (0xFFFF); word 0xFE is the header checksum.
  0x4000           boot loader (-b), then the test code (-m), then the
                   application (-a, its words below the data address), then
                   a second copy of the boot loader and one 0 word. The
                   input boot tables are not changed; they are packed one
                   after the other.
  data (-S)        the application's paged data, logical address L at
                   flash word (L >> 16) * 0x1000 + (L & 0x7FFF).

  entries: 1 boot loader, 2 its second copy, 3 test code, 4 application:
           flash address, length, checksum. 5 data: the logical data
           address, length 0x7FFFFF - that address, checksum.
  A checksum is the two's complement of the 16-bit sum of the words (for
  the data: the words in the image; for the header: words 0..0xFD, blank
  ones counted as 0xFFFF), so that words + checksum sum to 0.

Output records are the input records (same lengths), moved; an extended
address record (type 4) comes before a record whose upper 16 address bits
differ from the last one.

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import os
import sys

HEADERS = (0x2000, 0x3000)
HEADER_WORDS = 0x100
HEADER_SUM = 0xFE           # word of the header checksum (sum of 0..0xFD)
HEADER_ENTRIES_MAX = HEADER_SUM
FLASH_TOP = 0x7FFFFF


def find_ci(path):
    """A Windows-style path (any case, backslashes) on this file system."""
    path = path.replace("\\", "/")
    cur = "/" if path.startswith("/") else "."
    for p in path.split("/"):
        if p in ("", "."):
            continue
        if p == ".." or os.path.exists(os.path.join(cur, p)):
            cur = os.path.join(cur, p)
            continue
        low = {n.lower(): n for n in os.listdir(cur)} if os.path.isdir(cur) else {}
        cur = os.path.join(cur, low.get(p.lower(), p))
    return cur


def read_records(path):
    """Intel hex data records: [(word address, [words])], in file order."""
    base, recs = 0, []
    for line in open(path, encoding="latin-1"):
        line = line.strip()
        if not line.startswith(":"):
            continue
        n, a, t = int(line[1:3], 16), int(line[3:7], 16), int(line[7:9], 16)
        d = bytes.fromhex(line[9:9 + 2 * n])
        if t == 0:
            recs.append((base + a, [(d[i] << 8) | d[i + 1] for i in range(0, n - 1, 2)]))
        elif t == 4:
            base = int(line[9:13], 16) << 16
        elif t == 2:
            base = int(line[9:13], 16) << 4
        elif t == 1:
            break
        else:
            sys.exit(f"image54: {path}: record type {t} not handled")
    return recs


def record(addr, words, rtype=0):
    data = b"".join(w.to_bytes(2, "big") for w in words)
    raw = bytes([len(data), (addr >> 8) & 0xFF, addr & 0xFF, rtype]) + data
    return ":" + raw.hex().upper() + "%02X" % (-sum(raw) & 0xFF) + "\n"


class Writer:
    def __init__(self):
        self.lines, self.upper = [], 0

    def put(self, addr, words):
        if addr >> 16 != self.upper:
            self.upper = addr >> 16
            self.lines.append(record(0, [self.upper], 4))
        self.lines.append(record(addr & 0xFFFF, words))


def checksum(words):
    return -sum(words) & 0xFFFF


def parse_cmd(path):
    """image.cmd: '%' comments, '-x value' options (the value is the rest of the line)."""
    opts = {}
    for line in open(path, encoding="latin-1"):
        line = line.strip()
        if line.startswith("-") and len(line) > 2:
            opts[line[1]] = line[2:].strip()
    return opts


def image(cmdfile):
    o = parse_cmd(cmdfile)
    start, data_at = int(o["s"], 16), int(o["S"], 16)
    boot = read_records(find_ci(o["b"]))
    mfg = read_records(find_ci(o["m"]))
    app = read_records(find_ci(o["a"]))
    code = [r for r in app if r[0] < data_at]
    data = [r for r in app if r[0] >= data_at]

    out, entries, at = Writer(), [], start
    def place(recs):
        nonlocal at
        first, words = at, []
        for _, w in recs:
            out.put(at, w)
            at += len(w)
            words += w
        return first, len(words), checksum(words)
    b1 = place(boot)
    m = place(mfg)
    a = place(code)
    b2 = place(boot)
    out.put(at, [0])
    at += 1
    if at > (data_at >> 16) * 0x1000:
        sys.exit(f"image54: code ends at {at:#x}, past the data at {data_at:#x}")

    dwords = []
    for addr, w in data:
        if (addr & 0xFFFF) < 0x8000 or (addr & 0x7FFF) + len(w) > 0x8000:
            sys.exit(f"image54: data record at {addr:#x} is outside a flash page")
        out.put((addr >> 16) * 0x1000 + (addr & 0x7FFF), w)
        dwords += w
    d = (data_at, FLASH_TOP - data_at, checksum(dwords))

    entries = [(b1, o["B"]), (b2, o["B"]), (m, o["M"]), (a, o["A"]), (d, o["A"])]
    hdr = [0xFFFF] * HEADER_WORDS
    recs = []
    k = 0
    for (addr, length, cks), text in entries:
        nums = [addr >> 16, addr & 0xFFFF, length >> 16, length & 0xFFFF, 0, cks]
        b = text.encode("latin-1")
        b += bytes(2 + (len(b) & 1))          # two NULs, padded to a word
        desc = [(b[j] << 8) | b[j + 1] for j in range(0, len(b), 2)]
        if k + 6 + len(desc) > HEADER_ENTRIES_MAX:
            sys.exit("image54: descriptions too long for the header")
        hdr[k:k + 6] = nums
        hdr[k + 6:k + 6 + len(desc)] = desc
        recs += [(k, nums), (k + 6, desc)]
        k += 6 + len(desc)
    hsum = checksum(hdr[:HEADER_SUM])
    for base in HEADERS:
        for k, w in recs:
            out.put(base + k, w)
        out.put(base + HEADER_SUM, [hsum])
    out.lines.append(":00000001FF\n")

    with open(find_ci(o["O"]), "w", newline="\n") as f:
        f.writelines(out.lines)
    if "o" in o:
        with open(find_ci(o["o"]), "w", newline="\n") as f:
            f.write("image54.py (bobris)\n")
            for name, (addr, length, cks) in zip(("boot", "boot copy", "test", "app", "data"),
                                                 (b1, b2, m, a, d)):
                f.write(f"{name:10} {addr:#08x} length {length:#08x} checksum {cks:#06x}\n")
            f.write(f"header     {HEADERS[0]:#x} {HEADERS[1]:#x} checksum {hsum:#06x}\n")
    print(f"image54: {at - start:#x} words of boot tables, {len(dwords):#x} words of data")


def merge(first, second, outfile):
    """The first file without its last line (the end record), then the second."""
    a = open(first, "rb").read().splitlines(keepends=True)
    b = open(second, "rb").read()
    if not a:
        sys.exit(f"image54: {first} is empty")
    with open(outfile, "wb") as f:
        f.write(b"".join(a[:-1]) + b)


def bootversion(path):
    """Append '%', the byte offset (32-bit, big-endian) of the line after the
    basic boot loader, and its version: the data record at 0x1F7C (8 bytes,
    up to the first NUL) and a NUL. The loader must end at 0x2000, 8 records
    after the version."""
    raw = open(path, "rb").read()
    lines = raw.splitlines(keepends=True)
    pos = 0
    for i, line in enumerate(lines):
        if line[:1] == b":" and line[3:9] == b"1F7C00":
            version = bytes.fromhex(line[9:25].decode()).split(b"\0")[0]
            last = lines[i + 8] if i + 8 < len(lines) else b""
            n = int(last[1:3], 16) if last[7:9] == b"00" else 0
            if last[7:9] != b"00" or int(last[3:7], 16) + n // 2 != 0x2000:
                sys.exit("image54: basic boot loader does not end at 0x2000")
            offset = pos + sum(len(l) for l in lines[i:i + 9])
            with open(path, "ab") as f:
                f.write(b"%" + offset.to_bytes(4, "big") + version + b"\0")
            return
        pos += len(line)
    sys.exit(f"image54: no boot loader version record in {path}")


def emuflash(path):
    """Toggle the lines marked '/*^' in a linker command file: '/*^*/' <-> '/*^  '."""
    raw = bytearray(open(path, "rb").read())
    i = 0
    for line in raw.splitlines(keepends=True):
        if line.startswith(b"/*^") and len(line) >= 5:
            raw[i + 3:i + 5] = b"  " if line[3:4] == b"*" else b"*/"
        i += len(line)
    open(path, "wb").write(raw)


if __name__ == "__main__":
    cmds = {"image": (image, 1), "merge": (merge, 3), "bootversion": (bootversion, 1), "emuflash": (emuflash, 1)}
    if len(sys.argv) < 2 or sys.argv[1] not in cmds or len(sys.argv) != 2 + cmds[sys.argv[1]][1]:
        sys.exit(__doc__.split("\n\n")[1])
    cmds[sys.argv[1]][0](*sys.argv[2:])
