#!/usr/bin/env python3
"""Read TI equaliser impulse responses from a TEST=eq build over USB.

USB string descriptor 200 + cfg with language ID = slice returns 30 samples
(4 hex digits each) of configuration cfg's impulse response (EQ_test.c).
Uses libusb-1.0 through ctypes; run as root, with the player in USB mode:

    sudo python3 eq_read.py out.csv [samples]

Writes "cfg,index,value" lines.
"""
import ctypes
import sys

VID, PID = 0x0451, 0x5409
CFGS, PER_SLICE = 8, 30


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "eq_ir.csv"
    samples = int(sys.argv[2]) if len(sys.argv) > 2 else 4096
    usb = ctypes.CDLL("libusb-1.0.so.0")
    usb.libusb_open_device_with_vid_pid.restype = ctypes.c_void_p
    usb.libusb_open_device_with_vid_pid.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_uint16]
    usb.libusb_control_transfer.argtypes = [ctypes.c_void_p, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint16,
                                            ctypes.c_uint16, ctypes.c_char_p, ctypes.c_uint16, ctypes.c_uint]
    usb.libusb_close.argtypes = [ctypes.c_void_p]
    if usb.libusb_init(None) != 0:
        sys.exit("libusb_init failed")
    h = usb.libusb_open_device_with_vid_pid(None, VID, PID)
    if not h:
        sys.exit("player not found (USB mode? run as root?)")
    buf = ctypes.create_string_buffer(256)
    slices = (samples + PER_SLICE - 1) // PER_SLICE
    with open(out, "w") as f:
        for cfg in range(CFGS):
            for sl in range(slices):
                # GET_DESCRIPTOR, string 200+cfg, wIndex = slice
                r = usb.libusb_control_transfer(h, 0x80, 6, (3 << 8) | (200 + cfg), sl, buf, 255, 5000)
                if r < 2:
                    sys.exit(f"cfg {cfg} slice {sl}: transfer failed ({r})")
                text = buf.raw[2:r].decode("utf-16-le")
                for k in range(0, len(text), 4):
                    v = int(text[k:k + 4], 16)
                    f.write(f"{cfg},{sl * PER_SLICE + k // 4},{v - 65536 if v >= 32768 else v}\n")
            print(f"cfg {cfg} done", flush=True)
    usb.libusb_close(h)


if __name__ == "__main__":
    main()
