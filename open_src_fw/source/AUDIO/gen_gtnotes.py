#!/usr/bin/env python3
"""Generate audio_gtnotes.h: the guitar tuner's note table (AUDIO_gtuner.c).

bobris. Xtra Gear > Guitar Tuner listens to the microphone and shows the
nearest note, how many cents off it is, and a needle.

The codec runs in the AIC23's USB mode from the 12 MHz clock: 12 MHz / 272
= 44117.6 Hz (not 44100; 0.7 cents, so it counts here). The mic samples
are taken four at a time:

    s   = (x0 + x1 + x2 + x3) >> 2                   mean of four
    hp  = s - (dc >> 16)                             dc: 32 bits, Q16 of s
    dc += hp << 8                                    a 7 Hz high-pass
    v   = hp >> 2
    l1 += (K (v - l1) + 4000h) >> 15                 two one-pole low-passes
    l2 += (K (l1 - l2) + 4000h) >> 15                at 1 kHz (K = 0.434, Q15)
    out = l2 >> 1                                    13-bit samples, 11029.4 Hz

The low-pass keeps the upper harmonics out of the period search: a real
string's overtones are a little sharp (inharmonicity), and a bright pluck
then reads up to 7 cents sharp without it, about 0.5 with it.

and collected into one window of NF = 1232 samples (112 ms); then the
interrupt only keeps the filters running until the screen has looked at
the window (every 60 ms it checks; a look that finds no full window does
nothing) and asks for the next. The first N = W + TMAX + 1 samples of the
window are looked at (YIN, de Cheveigne and Kawahara 2002):

    E     = sum x^2 >> 8
    floor = E if E < floor, else floor + floor / 64 + 1  (the noise: falls at
            once, rises 0.7 dB a second; starts at GATE / 16)
    quiet if E < GATE (-46 dBFS rms) or E >> 4 < floor (12 dB over the noise:
            closer to the player's own mic whine, 689 Hz, a fading low E
            reads up to 20 cents off)
    sh    = bits(E + 2) - 14, at least 0             so that D < 2^24
    D(t)  = sum_{j<W} (x[j] - x[j+t])^2 >> sh        t = 1 .. TMAX
    cum   = D(1) + .. + D(t)
    the first t >= TMIN with t D(t) < (cum / 20) 3   d'(t) < 0.15
    then down hill while D(t+1) < D(t), and a parabola through
    D(t-1), D(t), D(t+1): off = (D(t-1) - D(t+1)) 128 / (D(t-1) - 2 D(t)
    + D(t+1)), |off| <= 128; the period P = 256 t + off (Q8 samples).

While it is quiet (E >> 1 <= floor: within 3 dB) D of the noise alone is
learnt, Dn += (D << sh - Dn) >> 3, and taken off D during a note:
D(t) = max(0, D(t) - Dn(t) >> sh). The player's mic hums at 120 Hz (with
odd harmonics, about -64 dBFS) and whines at 689 Hz; their own D adds a
slope near a low string's period that pulls it sharp or flat by up to
20 cents as the note fades. Taken off, about 2 cents are left.

All of it fits in 32 bits (t D(t) < 200 * 2^24, cum < 200 * 2^24,
floor < 2^29, Dn < 2^31).

Nothing is shown for the first look after a quiet one (its window is
half silence). Then the shown period is the median of the last three when
they are within 3% of each other, else the last one; three quiet looks in
a row start it again. The note is the table entry nearest to P in cents:

    cents * 10 = 34625 (Pn - P) / (Pn + P)
               (= 12000 log2(Pn / P) within 0.01 cent for |cents| < 60)

W = 1024 (93 ms), TMIN = 10 (1103 Hz), TMAX = 200 (55.1 Hz). The table goes
from G1 (MIDI 31) to E6 (MIDI 88), A4 = 440 Hz.

The Model class below is what AUDIO_gtrun.asm and AUDIO_gtuner.c compute,
bit for bit (tools/sim54/gtuner.py checks it in sim54).

    tools: ./gen_gtnotes.py          writes audio_gtnotes.h
           ./gen_gtnotes.py --check  only checks that it is up to date

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import math
import os
import sys

import numpy as np

FS = 12000000.0 / 272 / 4        # decimated rate, 11029.41 Hz
W = 1024
TMIN = 10
TMAX = 200
N = W + TMAX + 1
NF = 1232                        # window, a whole number of 16-sample blocks
LEARN_SH = 6                     # learn the noise's D only when sh <= this
GATE = 2010                      # E (sum x^2 >> 8) for -46 dBFS rms
WARMUP = 160                     # 64-sample blocks (232 ms) before looking
MIDI_LO, MIDI_HI = 31, 88
NONE = 0xFFFF                    # GTU_detect: no new window
F10 = int(FS * 256 * 10)
LP_K = int(round((1 - math.exp(-2 * math.pi * 1000.0 / FS)) * 32768))         # 0.1 Hz = F10 / P
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


def note_periods():
    out = []
    for m in range(MIDI_LO, MIDI_HI + 1):
        f = 440.0 * 2.0 ** ((m - 69) / 12.0)
        p = int(round(FS * 256 / f))
        assert p < 65536
        out.append(p)
    return out


PN = note_periods()


def cdiv(a, b):
    """C division: truncates towards zero."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b >= 0) else -q


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def note_of(p):
    """(index into PN, cents * 10) for a period p (Q8), as GTU_note."""
    k = 0
    while k < len(PN) - 1 and PN[k] > p:
        k += 1
    c = cdiv(34625 * (PN[k] - p), PN[k] + p)
    if k > 0:
        c2 = cdiv(34625 * (PN[k - 1] - p), PN[k - 1] + p)
        if abs(c2) < abs(c):
            return k - 1, c2
    return k, c


class Model:
    def __init__(self):
        self.work = [0] * NF
        self.fill = 0
        self.ready = False
        self.dc = 0
        self.l1 = self.l2 = 0
        self.blocks = 0
        self.hist = []
        self.miss = 0
        self.floor = GATE // 16
        self.dn = [0] * (TMAX + 1)

    def block(self, x):
        """One 64-sample mic block (GTU_pcmGet / GTU_decim)."""
        b = self.dc
        l1, l2 = self.l1, self.l2
        keep = not self.ready
        for i in range(0, len(x), 4):
            a = (x[i] + x[i + 1] + x[i + 2] + x[i + 3]) >> 2
            a -= b >> 16
            b += a << 8
            v = a >> 2
            l1 += (LP_K * (v - l1) + 0x4000) >> 15
            l2 += (LP_K * (l1 - l2) + 0x4000) >> 15
            assert -32768 <= v - l1 <= 32767 and -32768 <= l1 - l2 <= 32767
            if keep:
                self.work[self.fill + i // 4] = l2 >> 1
        self.dc = s32(b)
        self.l1, self.l2 = l1, l2
        if keep:
            self.fill += len(x) // 4
            if self.fill >= NF:
                self.ready = True
        if self.blocks < WARMUP:
            self.blocks += 1

    def raw(self):
        """The period (Q8) of the window, or 0; and E."""
        w = self.work[:N]
        e = sum(v * v for v in w) >> 8
        if self.blocks < WARMUP:
            return 0, e
        if e < self.floor:
            self.floor = e
        else:
            self.floor += (self.floor >> 6) + 1
        sh = max(0, (e + 2).bit_length() - 14)
        learn = (e >> 1) <= self.floor and sh <= LEARN_SH
        if not learn and (e < GATE or (e >> 4) < self.floor):
            return 0, e
        x = np.array(w, dtype=np.int64)
        d = [0] * (TMAX + 1)
        for t in range(1, TMAX + 1):
            v = x[:W] - x[t:t + W]
            d[t] = int(np.dot(v, v)) >> sh
            assert d[t] < 1 << 24
        if learn:
            for t in range(1, TMAX + 1):
                self.dn[t] += ((d[t] << sh) - self.dn[t]) >> 3
                assert 0 <= self.dn[t] < 1 << 31
            return 0, e
        for t in range(1, TMAX + 1):
            d[t] = max(0, d[t] - (self.dn[t] >> sh))
        cum = 0
        t = 0
        for u in range(1, TMAX):
            cum += d[u]
            if u >= TMIN and u * d[u] < (cum // 20) * 3:
                t = u
                break
        if not t:
            return 0, e
        while t < TMAX - 1 and d[t + 1] < d[t]:
            t += 1
        a, b, c = d[t - 1], d[t], d[t + 1]
        den = a - 2 * b + c
        off = 0
        if den > 0:
            off = cdiv((a - c) * 128, den)
            off = max(-128, min(128, off))
        return 256 * t + off, e

    def detect(self):
        """What GTU_detect returns: (shown P, raw P, E); (NONE, NONE, 0)
        when no full window is waiting."""
        if not self.ready:
            return NONE, NONE, 0
        p, e = self.raw()
        self.fill = 0
        self.ready = False
        if not p:
            self.miss += 1
            if self.miss >= 3:
                self.hist = []
            return 0, 0, e
        self.miss = 0
        self.hist = (self.hist + [p])[-3:]
        if len(self.hist) < 2:
            return 0, p, e
        q = p
        if len(self.hist) == 3:
            lo, hi = min(self.hist), max(self.hist)
            if hi * 100 <= lo * 103:
                q = sorted(self.hist)[1]
        return q, p, e


def header():
    lines = [
        "/* audio_gtnotes.h - generated by gen_gtnotes.py, do not edit.",
        "   Guitar tuner note periods (Q8 samples at %.4f Hz), MIDI %d .. %d. */" % (FS, MIDI_LO, MIDI_HI),
        "#ifndef AUDIO_GTNOTES_H",
        "#define AUDIO_GTNOTES_H",
        "",
        "#define GTU_W       %d" % W,
        "#define GTU_TMIN    %d" % TMIN,
        "#define GTU_TMAX    %d" % TMAX,
        "#define GTU_N       %d" % N,
        "#define GTU_NF      %d" % NF,
        "#define GTU_NONE    0x%XU /* GTU_detect: no new window */" % NONE,
        "#define GTU_GATE    %dL" % GATE,
        "#define GTU_WARMUP  %d" % WARMUP,
        "#define GTU_F10     %dUL /* 0.1 Hz = GTU_F10 / P */" % F10,
        "#define GTU_LP_K    %d /* 1 kHz low-pass, Q15 */" % LP_K,
        "#define GTU_MIDI_LO %d" % MIDI_LO,
        "#define GTU_NOTES   %d" % len(PN),
        "",
        "#define GTU_PERIODS { \\",
    ]
    for i in range(0, len(PN), 8):
        part = PN[i:i + 8]
        sep = ", " if i + 8 < len(PN) else ""
        lines.append("\t" + ", ".join("%5d" % v for v in part) + sep + " \\")
    lines += ["}", "", "#endif", ""]
    return "\n".join(lines)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    path = os.path.join(here, "audio_gtnotes.h")
    text = header()
    if "--check" in sys.argv:
        with open(path, "rb") as f:
            ok = f.read().decode() == text
        print("audio_gtnotes.h", "up to date" if ok else "OUT OF DATE")
        return 0 if ok else 1
    with open(path, "wb") as f:
        f.write(text.encode())
    print("wrote", path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
