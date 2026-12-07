#!/usr/bin/env python3
"""Read the side-by-side run-time helper test (TEST=rtscmp build,
RTSCMP_test.c) over USB: our helpers against TI's on the player.

    sudo python3 rtscmp_read.py [slices]

For each helper, runs `slices` x 300 cases (default 10) and prints the
number of mismatches and the first one. Uses libusb-1.0 through ctypes;
run as root, player in USB mode.
"""
import ctypes
import sys

VID, PID = 0x0451, 0x5409
HELPERS = ["I$$DIV", "I$$MOD", "I$$UDIV", "I$$UMOD", "L$$MPY", "L$$SL", "L$$SRS",
           "L$$SRU", "L$$DIVS", "L$$MODS", "L$$DIVU", "L$$MODU"]
FIELDS = ["AG", "AH", "AL", "ST1", "BG", "BH", "BL", "T", "AR0", "AR1", "AR2", "AR3",
          "AR4", "AR5", "AR6", "AR7"]


def main():
    slices = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    usb = ctypes.CDLL("libusb-1.0.so.0")
    usb.libusb_open_device_with_vid_pid.restype = ctypes.c_void_p
    usb.libusb_open_device_with_vid_pid.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_uint16]
    usb.libusb_control_transfer.argtypes = [ctypes.c_void_p, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint16,
                                            ctypes.c_uint16, ctypes.c_char_p, ctypes.c_uint16, ctypes.c_uint]
    if usb.libusb_init(None) != 0:
        sys.exit("libusb_init failed")
    h = usb.libusb_open_device_with_vid_pid(None, VID, PID)
    if not h:
        sys.exit("player not found (USB mode? run as root?)")
    buf = ctypes.create_string_buffer(256)

    def get(idx, lang):
        r = usb.libusb_control_transfer(h, 0x80, 6, (3 << 8) | idx, lang, buf, 255, 10000)
        if r < 2:
            sys.exit(f"string {idx} lang {lang}: transfer failed ({r})")
        t = buf.raw[2:r].decode("utf-16-le")
        return [int(t[k:k + 4], 16) for k in range(0, len(t), 4)]

    total_bad = 0
    for i, name in enumerate(HELPERS):
        cases = bad = 0
        first = None
        for sl in range(slices):
            w = get(230 + i, sl)
            cases += w[0]
            bad += w[1]
            if w[1] and first is None:
                first = w[2:]
        total_bad += bad
        line = f"{name:8s} {cases:6d} cases  {bad:5d} mismatches"
        if first:
            inp, ti, own, diff = first[0:6], first[6:10], first[10:14], first[14]
            a = f"{inp[2] & 0xFF:02X}:{inp[0]:04X}{inp[1]:04X}"
            line += (f"\n    first: A={a} args={inp[3]:04X} {inp[4]:04X} SXM={inp[5]}"
                     f"\n      TI:   A={ti[0] & 0xFF:02X}:{ti[1]:04X}{ti[2]:04X} ST1={ti[3]:04X}"
                     f"\n      ours: A={own[0] & 0xFF:02X}:{own[1]:04X}{own[2]:04X} ST1={own[3]:04X}"
                     f"\n      differ: {', '.join(f for b, f in enumerate(FIELDS) if diff >> b & 1)}")
        print(line, flush=True)
    print("ALL MATCH" if total_bad == 0 else f"{total_bad} mismatches")


if __name__ == "__main__":
    main()
