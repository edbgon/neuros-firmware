#!/usr/bin/env python3
"""Generate audio_metcoef.h: the metronome's clicks and timing (AUDIO_metro.c).

bobris. Tools > Metronome. The codec runs at 12 MHz / 272 = 44117.6 Hz;
the click is a damped sine from a two-pole resonator (AUDIO_metrun.asm):

    y = (2 a1 y1 - a2 y2 + 4000h) >> 15        a1 = 2 r cos w (Q14)
    y2 = y1, y1 = y                            a2 = r^2       (Q15)

started from y1 = 0, y2 = -B (so it begins at phase 0, without a step) and
cut after CLICK_N samples (8 time constants, a few LSB left). The accent
(the first beat of a bar) is higher and louder.

Timing: per sample acc += bpm * 272; a beat starts at the sample where
acc reaches 60 * 12000000 (then acc -= that), so the tempo is exact to the
codec's clock.

The model below is what AUDIO_metro.c and AUDIO_metrun.asm compute, bit
for bit (tools/sim54/metro.py checks it).

    ./gen_metro.py          writes audio_metcoef.h
    ./gen_metro.py --check  only checks that it is up to date

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import math
import os
import sys

FS = 12000000.0 / 272
FSNUM = 272                     # per sample: acc += bpm * FSNUM
PERIOD = 60 * 12000000          # acc reaches this at a beat
TAU = 0.005                     # click time constant, s
CLICK_N = int(round(8 * TAU * FS))
CLICKS = [("ACC", 1760.0, 16000), ("BEAT", 1320.0, 11000)]
BPM_MIN, BPM_MAX = 40, 240
BLK = 64                        # samples per channel per codec frame


def click(f, amp):
    w = 2 * math.pi * f / FS
    r = math.exp(-1.0 / (TAU * FS))
    a1 = int(round(2 * r * math.cos(w) * 16384))
    a2 = int(round(r * r * 32768))
    b = int(round(amp * math.sin(w) / (r * r)))
    assert -32768 <= a1 <= 32767 and 0 <= a2 <= 32767
    return a1, a2, b


def tone(osc, n):
    """MET_tone: n samples; osc = [y1, y2, a1, a2] (changed in place)."""
    out = []
    y1, y2, a1, a2 = osc
    for _ in range(n):
        y = (2 * a1 * y1 - a2 * y2 + 0x4000) >> 15
        assert -32768 <= y <= 32767
        y2, y1 = y1, y
        out.append(y)
    osc[0], osc[1] = y1, y2
    return out


class Metro:
    """MET_put, frame by frame (AUDIO_metro.c)."""

    def __init__(self):
        self.osc = [0, 0, 0, 0]
        self.acc = 0
        self.left = 0
        self.beat = 0
        self.count = 0
        self.frames = 0
        self.bpm = 120
        self.beats = 4
        self.run = 0
        self.sync = 0

    def _render(self, out, m):
        while m:
            r = m
            if 0 < self.left < r:
                r = self.left
            out += tone(self.osc, r)
            if self.left > 0:
                self.left -= r
                if self.left == 0:
                    self.osc[0] = self.osc[1] = 0
            m -= r

    def _trigger(self):
        self.beat += 1
        if self.beat >= self.beats:
            self.beat = 0
        a1, a2, b = TABLE[0 if (self.beat == 0 and self.beats > 1) else 1]
        self.osc = [0, -b, a1, a2]
        self.left = CLICK_N
        self.count = (self.count + 1) & 0xFFFF

    def frame(self):
        out = []
        self.frames = (self.frames + 1) & 0xFFFF
        if self.sync:
            self.sync = 0
            self.acc = PERIOD - 1
            self.beat = self.beats - 1
        pos = 0
        while pos < BLK:
            n = BLK - pos
            if self.run:
                step = self.bpm * FSNUM
                k = (PERIOD - self.acc + step - 1) // step      # >= 1
                if k <= n:
                    self._render(out, k - 1)
                    self.acc += k * step - PERIOD
                    self._trigger()
                    pos += k - 1
                    self._render(out, 1)
                    pos += 1
                    continue
                self.acc += n * step
            self._render(out, n)
            pos += n
        return out


TABLE = [click(f, a) for _, f, a in CLICKS]


def header():
    lines = ["/* audio_metcoef.h - made by gen_metro.py, do not edit.",
             "   The metronome's clicks and timing (AUDIO_metro.c). */",
             "#ifndef AUDIO_METCOEF_H", "#define AUDIO_METCOEF_H",
             "#define MET_FSNUM\t%d\t\t/* per sample: acc += bpm * MET_FSNUM */" % FSNUM,
             "#define MET_PERIOD\t%dL\t/* acc at a beat: 60 s * 12 MHz */" % PERIOD,
             "#define MET_CLICK_N\t%d\t\t/* click length, samples */" % CLICK_N,
             "#define MET_BPM_MIN\t%d" % BPM_MIN,
             "#define MET_BPM_MAX\t%d" % BPM_MAX]
    for (name, f, amp), (a1, a2, b) in zip(CLICKS, TABLE):
        lines.append("/* %s: %.0f Hz, peak about %d */" % (name.lower(), f, amp))
        lines.append("#define MET_%s_A1\t%d" % (name, a1))
        lines.append("#define MET_%s_A2\t%d" % (name, a2))
        lines.append("#define MET_%s_B\t%d" % (name, b))
    lines.append("#endif")
    return "\n".join(lines) + "\n"


def main():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio_metcoef.h")
    text = header()
    if "--check" in sys.argv:
        old = open(path).read() if os.path.exists(path) else ""
        if old != text:
            sys.exit("audio_metcoef.h is out of date: run gen_metro.py")
        return
    open(path, "w").write(text)
    peak = [max(abs(v) for v in tone([0, -b, a1, a2], CLICK_N)) for a1, a2, b in TABLE]
    tail = [abs(tone([0, -b, a1, a2], CLICK_N)[-1]) for a1, a2, b in TABLE]
    print("audio_metcoef.h: click %d samples, peaks %s, last %s" % (CLICK_N, peak, tail))


if __name__ == "__main__":
    main()
