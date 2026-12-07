#!/usr/bin/env python3
"""Read the sample-rate converter test (TEST=src build, SRC_test.c) over USB.

    sudo python3 src_read.py out.csv [samples]

Writes "cfg,index,value" lines for cfg 0-4 (8, 16, 22.05, 32, 48 kHz into
44.1 kHz) and a final "timing,ticks,ticks_per_ms" line (4096 outputs).
Uses libusb-1.0 through ctypes; run as root, player in USB mode.
"""
import ctypes
import sys

VID, PID, PER_SLICE = 0x0451, 0x5409, 30


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "src.csv"
    samples = int(sys.argv[2]) if len(sys.argv) > 2 else 3000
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
        r = usb.libusb_control_transfer(h, 0x80, 6, (3 << 8) | idx, lang, buf, 255, 5000)
        if r < 2:
            sys.exit(f"string {idx} lang {lang}: transfer failed ({r})")
        return buf.raw[2:r].decode("utf-16-le")

    with open(out, "w") as f:
        for cfg in range(5):
            for sl in range((samples + PER_SLICE - 1) // PER_SLICE):
                text = get(210 + cfg, sl)
                for k in range(0, len(text), 4):
                    v = int(text[k:k + 4], 16)
                    f.write(f"{cfg},{sl * PER_SLICE + k // 4},{v - 65536 if v >= 32768 else v}\n")
            print(f"cfg {cfg} done", flush=True)
        t = get(220, 0)
        f.write(f"timing,{int(t[0:8], 16)},{int(t[8:16], 16)}\n")
        print("timing done")


if __name__ == "__main__":
    main()
