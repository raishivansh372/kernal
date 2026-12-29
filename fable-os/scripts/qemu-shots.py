#!/usr/bin/env python3
"""Drive QEMU's HMP monitor over a unix socket to capture Fable OS screenshots.

Usage: qemu-shots.py <monitor.sock> <outdir>
Captures:
  live-lock.ppm  -> live-lock.png   (real guest framebuffer: lock screen)
  live-home.ppm  -> live-home.png   (after sending Enter key: unlocked home)
Then sends 'quit'.
"""
import os
import socket
import struct
import sys
import time
import zlib


def read_until_prompt(sock, timeout=10.0):
    buf = b""
    end = time.time() + timeout
    sock.settimeout(0.25)
    while time.time() < end:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            if b"(qemu) " in buf:
                break
            continue
        if not chunk:
            break
        buf += chunk
        if buf.rstrip().endswith(b"(qemu)"):
            break
    return buf.decode("utf-8", "replace")


def hmp(sock, cmd, timeout=10.0):
    sock.sendall((cmd + "\n").encode())
    out = read_until_prompt(sock, timeout)
    print("[shots] HMP %r -> %r" % (cmd, out[-200:]))
    return out


def convert_ppm_to_png(ppm_path, png_path):
    with open(ppm_path, "rb") as f:
        data = f.read()
    if not data.startswith(b"P6"):
        raise RuntimeError("not a P6 PPM: %s" % ppm_path)
    # parse header tokens (skip comments)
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
    return os.path.exists(path)


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    mon, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    for _ in range(100):
        try:
            sock.connect(mon)
            break
        except OSError:
            time.sleep(0.2)
    else:
        print("[shots] ERROR: cannot connect to monitor socket %s" % mon)
        return 1
    read_until_prompt(sock, 3.0)

    lock_ppm = os.path.join(outdir, "live-lock.ppm")
    home_ppm = os.path.join(outdir, "live-home.ppm")
    for p in (lock_ppm, home_ppm):
        if os.path.exists(p):
            os.unlink(p)

    hmp(sock, "screendump %s" % lock_ppm, timeout=10.0)
    if not wait_file(lock_ppm):
        print("[shots] ERROR: lock screendump failed")
        hmp(sock, "quit", timeout=2.0)
        return 1

    # Physical keyboard Enter unlocks the lock screen (tests virtio-keyboard + evdev + UI input).
    hmp(sock, "sendkey ret", timeout=5.0)
    time.sleep(1.6)
    hmp(sock, "screendump %s" % home_ppm, timeout=10.0)
    ok = wait_file(home_ppm)
    hmp(sock, "quit", timeout=2.0)
    try:
        sock.close()
    except OSError:
        pass
    if not ok:
        print("[shots] ERROR: home screendump failed")
        return 1
    convert_ppm_to_png(lock_ppm, os.path.join(outdir, "live-lock.png"))
    convert_ppm_to_png(home_ppm, os.path.join(outdir, "live-home.png"))
    print("[shots] OK lock + home screenshots captured from live QEMU guest")
    return 0


if __name__ == "__main__":
    sys.exit(main())
