#!/usr/bin/env python3
"""Generate audio_spacoef.h: the spectrum analyzer's tables (AUDIO_spa.c).

bobris. Tools > Spectrum. 1024 mic samples (23 ms at 44117.6 Hz) go
through a 1024-point real FFT, made as a 512-point complex one (the even
samples real, the odd imaginary) and a split step; a Hann window is
applied after it (Y[k] = X[k]/2 - (X[k-1] + X[k+1])/4); the power of the
bins is summed in 20 bands, about a third of an octave each from 86 Hz
to 16 kHz, and shown in dB.

Fixed point, as AUDIO_sparun.asm computes it:

    peak   = max |x|;  sh = the largest of -1..12 with peak << sh < 4000h
    x      = x << sh (>> 1 for -1), then bit-reversed order (512 complex)
    FFT    9 radix-2 stages, each halved and rounded:
              t = W b (W = c - js, Q15; c, s up to 32767)
              a' = (a << 15 + t + 8000h) >> 16,  b' = (a << 15 - t + 8000h) >> 16
           (|z| < 2^14 sqrt 2 before, so no stage can overflow)
    split  X[k] = (Z[k] + Z*[m])/2 - j W1024^k (Z[k] - Z*[m])/2, m = 512 - k,
           halved again (>> 17 with 10000h rounding), k = 1..256 (and m);
           X[0] = (Zr[0] + Zi[0]) >> 1
    window Y = (2 X[k] - X[k-1] - X[k+1] + 2) >> 2, re and im
    band   P = sum of Yr^2 + Yi^2 over its bins, at most 7FFFFFFFh
    dB     log2 from the top bit and a 64-entry table, then quarter dB,
           0 = a full-scale sine's bin (the sh is taken back out)

The model below is AUDIO_spa.c + AUDIO_sparun.asm bit for bit
(tools/sim54/spa.py checks it, and against numpy's float FFT).

    ./gen_spa.py          writes audio_spacoef.h
    ./gen_spa.py --check  only checks that it is up to date

Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
"""
import math
import os
import sys

FS = 12000000.0 / 272
N = 1024                        # real samples per look
NC = N // 2                     # complex FFT size
BANDS = 20
F_LO, F_HI = 86.0, 16000.0
SH_MAX = 12
DB_FLOOR = -120 * 4             # quarter dB for no power at all


def qcos():
    """cos(2 pi k / 1024), k = 0..256, Q15 (32767 at most)."""
    return [int(round(32767 * math.cos(2 * math.pi * k / N))) for k in range(NC // 2 + 1)]


Q = qcos()


def twiddles():
    """tw[2k] = cos, tw[2k+1] = sin of 2 pi k / 1024, k = 0..511 (SPA_reset)."""
    tw = []
    for k in range(NC):
        if k <= 256:
            c, s = Q[k], Q[256 - k]
        else:
            c, s = -Q[512 - k], Q[k - 256]
        tw += [c, s]
    return tw


TW = twiddles()


def edges():
    """Band b is bins e[b] .. e[b+1]-1 (bin = FS / 1024 = 43.1 Hz)."""
    lo, hi = F_LO * N / FS, F_HI * N / FS
    e = []
    for b in range(BANDS + 1):
        v = int(round(lo * (hi / lo) ** (b / BANDS)))
        if e and v <= e[-1]:
            v = e[-1] + 1
        e.append(v)
    return e


EDGES = edges()


def logtab():
    """log2(1 + i/64) * 256, i = 0..63."""
    return [int(round(256 * math.log2(1 + i / 64.0))) for i in range(64)]


LOG = logtab()


def db4(p, sh):
    """Quarter dB of band power p after a shift of sh, before SPA_REF."""
    if p <= 0:
        return None
    e = p.bit_length() - 1
    m = (p >> (e - 6)) & 63 if e >= 6 else (p << (6 - e)) & 63
    l2 = e * 256 + LOG[m] - 512 * sh
    return (l2 * 3083 + 32768) >> 16


REF = db4((32767 * 32767) // 16, 0)     # a full-scale sine's bin


def peak_sh(x):
    pk = max(abs(v) for v in x)
    sh = SH_MAX
    while sh > -1 and (pk << sh) >= 0x4000:
        sh -= 1
    return pk, sh


def rev9(i):
    return int(format(i, "09b")[::-1], 2)


def fft(z):
    """z: list of [re, im], natural order in, natural order out (in place)."""
    for i in range(NC):
        j = rev9(i)
        if i < j:
            z[i], z[j] = z[j], z[i]
    L = 1
    while L < NC:
        tstep = NC // L                 # in W1024 units: k = j * 512 / L
        for j in range(L):
            c, s = TW[2 * j * tstep], TW[2 * j * tstep + 1]
            for g in range(0, NC, 2 * L):
                a, b = z[g + j], z[g + j + L]
                tr = c * b[0] + s * b[1]
                ti = c * b[1] - s * b[0]
                z[g + j] = [((a[0] << 15) + tr + 0x8000) >> 16, ((a[1] << 15) + ti + 0x8000) >> 16]
                z[g + j + L] = [((a[0] << 15) - tr + 0x8000) >> 16, ((a[1] << 15) - ti + 0x8000) >> 16]
                for v in z[g + j] + z[g + j + L]:
                    assert -32768 <= v <= 32767
        L *= 2
    return z


def split(z):
    X = [None] * NC
    for k in range(1, 257):
        m = NC - k
        zrk, zik = z[k]
        zrm, zim = z[m]
        c, s = TW[2 * k], TW[2 * k + 1]
        A = ((zrk + zrm) << 15) + 0x10000
        B = c * (zik + zim) - s * (zrk - zrm)
        S = s * (zik + zim)
        D = ((zik - zim) << 15) - c * (zrk - zrm)
        A1 = D - S + 0x10000
        X[k] = [(A + B) >> 17, A1 >> 17]
        X[m] = [(A - B) >> 17, (A1 - ((zik - zim) << 16)) >> 17]
    X[0] = [(z[0][0] + z[0][1]) >> 1, 0]
    for v in X:
        assert -32768 <= v[0] <= 32767 and -32768 <= v[1] <= 32767
    return X


def bands(X):
    P = []
    for b in range(BANDS):
        acc = 0
        for k in range(EDGES[b], EDGES[b + 1]):
            yr = (2 * X[k][0] - X[k - 1][0] - X[k + 1][0] + 2) >> 2
            yi = (2 * X[k][1] - X[k - 1][1] - X[k + 1][1] + 2) >> 2
            acc += yr * yr + yi * yi
        P.append(min(acc, 0x7FFFFFFF))
    return P


def look(x):
    """1024 samples -> (sh, P[20], levels in quarter dB, 0 = full scale)."""
    pk, sh = peak_sh(x)
    xs = [(v << sh) if sh >= 0 else (v >> 1) for v in x]
    z = [[xs[2 * i], xs[2 * i + 1]] for i in range(NC)]
    X = split(fft(z))
    P = bands(X)
    lv = []
    for p in P:
        d = db4(p, sh)
        lv.append(DB_FLOOR if d is None else max(DB_FLOOR, d - REF))
    return sh, P, lv


def header():
    lines = ["/* audio_spacoef.h - made by gen_spa.py, do not edit.",
             "   The spectrum analyzer's tables (AUDIO_spa.c). */",
             "#ifndef AUDIO_SPACOEF_H", "#define AUDIO_SPACOEF_H",
             "#define SPA_N\t\t%d\t\t/* samples per look */" % N,
             "#define SPA_BANDS\t%d" % BANDS,
             "#define SPA_SH_MAX\t%d" % SH_MAX,
             "#define SPA_REF\t\t%d\t\t/* quarter dB of a full-scale sine's bin */" % REF,
             "#define SPA_DB_FLOOR\t(%d)" % DB_FLOOR,
             "/* cos(2 pi k / 1024), k = 0..256, Q15 */",
             "#define SPA_QCOS { \\"]
    for i in range(0, len(Q), 12):
        lines.append("\t" + ", ".join("%d" % v for v in Q[i:i + 12]) + (", \\" if i + 12 < len(Q) else " }"))
    lines.append("/* band b: bins e[b] .. e[b+1]-1, %.1f Hz a bin; from %s Hz */" % (
        FS / N, " ".join("%.0f" % (e * FS / N) for e in EDGES)))
    lines.append("#define SPA_EDGES { " + ", ".join("%d" % v for v in EDGES) + " }")
    lines.append("/* log2(1 + i/64) * 256 */")
    lines.append("#define SPA_LOG { \\")
    for i in range(0, 64, 16):
        lines.append("\t" + ", ".join("%d" % v for v in LOG[i:i + 16]) + (", \\" if i + 16 < 64 else " }"))
    lines.append("#endif")
    return "\n".join(lines) + "\n"


def main():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio_spacoef.h")
    text = header()
    if "--check" in sys.argv:
        old = open(path).read() if os.path.exists(path) else ""
        if old != text:
            sys.exit("audio_spacoef.h is out of date: run gen_spa.py")
        return
    open(path, "w").write(text)
    print("audio_spacoef.h: edges %s, REF %d" % (EDGES, REF))


if __name__ == "__main__":
    main()
