#!/usr/bin/env python3
"""Drive QEMU's QMP monitor to test Fable UI input and capture screenshots.

Usage: qemu-shots.py <qmp.sock> <outdir>
Captures real guest framebuffer screens:
  live-lock.png           initial lock screen
  live-home.png           after Enter key unlock (virtio-keyboard)
  live-calculator.png     after absolute pointer click on Calculator icon
  live-calculator-7.png   after clicking the "7" key inside Calculator
Then quits QEMU.
"""
import json
import os
import socket
import struct
import sys
import time
import zlib


class QMP:
    def __init__(self, path, timeout=10.0):
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.settimeout(timeout)
        for _ in range(150):
            try:
                self.sock.connect(path)
                break
            except OSError:
                time.sleep(0.2)
        else:
            raise RuntimeError("cannot connect to QMP socket %s" % path)
        self.buf = b""
        self.events = []
        self._read_msg()  # greeting

    def _read_msg(self):
        while b"\n" not in self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise RuntimeError("QMP connection closed")
            self.buf += chunk
        line, self.buf = self.buf.split(b"\n", 1)
        return json.loads(line.decode("utf-8", "replace"))

    def cmd(self, execute, arguments=None):
        msg = {"execute": execute}
        if arguments is not None:
            msg["arguments"] = arguments
        self.sock.sendall((json.dumps(msg) + "\n").encode())
        while True:
            reply = self._read_msg()
            if "event" in reply:
                self.events.append(reply)
                continue
            if "return" in reply:
                return reply["return"]
            if "error" in reply:
                raise RuntimeError("QMP %s error: %s" % (execute, reply["error"]))
            return reply

    def close(self):
        try:
            self.sock.close()
        except OSError:
            pass


def convert_ppm_to_png(ppm_path, png_path):
    with open(ppm_path, "rb") as f:
        data = f.read()
    if not data.startswith(b"P6"):
        raise RuntimeError("not a P6 PPM: %s" % ppm_path)
    tokens = []
    i = 2
    n = len(data)
    while len(tokens) < 3:
        while i < n and data[i:i + 1] in b" \t\r\n":
            i += 1
        if data[i:i + 1] == b"#":
            while i < n and data[i:i + 1] != b"\n":
                i += 1
            continue
        j = i
        while j < n and data[j:j + 1] not in b" \t\r\n":
            j += 1
        tokens.append(data[i:j])
        i = j
    i += 1  # single whitespace byte after maxval
    w, h, maxv = int(tokens[0]), int(tokens[1]), int(tokens[2])
    if maxv != 255:
        raise RuntimeError("unsupported PPM maxval %d" % maxv)
    pixels = data[i:i + w * h * 3]
    if len(pixels) < w * h * 3:
        raise RuntimeError("truncated PPM: got %d want %d" % (len(pixels), w * h * 3))
    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)
        raw.extend(pixels[y * stride:(y + 1) * stride])
    comp = zlib.compress(bytes(raw), 6)

    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", comp)
    png += chunk(b"IEND", b"")
    with open(png_path, "wb") as f:
        f.write(png)
    print("[shots] wrote %s (%dx%d, %d bytes)" % (png_path, w, h, len(png)))


def wait_file(path, timeout=15.0):
    end = time.time() + timeout
    last = -1
    while time.time() < end:
        if os.path.exists(path):
            sz = os.path.getsize(path)
            if sz > 0 and sz == last:
                return True
            last = sz
        time.sleep(0.15)
    return os.path.exists(path) and os.path.getsize(path) > 0


def screendump(qmp, outdir, name):
    ppm = os.path.join(outdir, name + ".ppm")
    png = os.path.join(outdir, name + ".png")
    for p in (ppm, png):
        if os.path.exists(p):
            os.unlink(p)
    qmp.cmd("screendump", {"filename": ppm})
    if not wait_file(ppm):
        raise RuntimeError("screendump failed for %s" % name)
    convert_ppm_to_png(ppm, png)
    return png


def move_abs(qmp, x, y):
    # QEMU absolute pointer range is 0..0x7fff over the 1280x800 display.
    vx = int(round(x * 32767.0 / 1280.0))
    vy = int(round(y * 32767.0 / 800.0))
    qmp.cmd("input-send-event", {"events": [
        {"type": "abs", "data": {"axis": "x", "value": vx}},
        {"type": "abs", "data": {"axis": "y", "value": vy}},
    ]})


def click(qmp, x, y, settle=0.25):
    move_abs(qmp, x, y)
    time.sleep(0.12)
    qmp.cmd("input-send-event", {"events": [
        {"type": "btn", "data": {"down": True, "button": "left"}},
    ]})
    time.sleep(0.08)
    qmp.cmd("input-send-event", {"events": [
        {"type": "btn", "data": {"down": False, "button": "left"}},
    ]})
    time.sleep(settle)


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    sock_path, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    qmp = QMP(sock_path)
    qmp.cmd("qmp_capabilities")
    try:
        screendump(qmp, outdir, "live-lock")

        # Physical keyboard Enter unlocks the lock screen (virtio-keyboard + evdev).
        qmp.cmd("send-key", {"keys": [{"type": "qcode", "data": "ret"}]})
        time.sleep(1.6)
        screendump(qmp, outdir, "live-home")

        # Absolute pointer click on the Calculator icon (center ~192,208),
        # same input path as the VNC viewer's mouse.
        click(qmp, 192, 208, settle=1.3)
        screendump(qmp, outdir, "live-calculator")

        # Click the "7" key inside Calculator (row 0 col 0, center ~203,290).
        click(qmp, 203, 290, settle=0.55)
        screendump(qmp, outdir, "live-calculator-7")
        print("[shots] OK captured lock, home, calculator and calculator-7 screenshots")
        rc = 0
    except Exception as exc:
        print("[shots] ERROR: %s" % exc)
        rc = 1
    finally:
        try:
            qmp.cmd("quit")
        except Exception:
            pass
        qmp.close()
    return rc


if __name__ == "__main__":
    sys.exit(main())
