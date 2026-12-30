#!/usr/bin/env python3
"""Generate the FableOS boot animation (Android bootanimation.zip) for Redmi 8 (720x1520).

Usage: make-bootanimation.py <output.zip>
Requires Pillow (CI installs python3-pil / fonts-dejavu-core).
"""
import io
import math
import os
import sys
import zipfile

try:
    from PIL import Image, ImageDraw, ImageFont
except Exception as exc:  # pragma: no cover
    print("Pillow is required: %s" % exc, file=sys.stderr)
    raise SystemExit(1)

W, H = 720, 1520
FPS = 30
FRAMES = 36

FONT_CANDIDATES = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/system/fonts/Roboto-Bold.ttf",
]


def load_font(size):
    for path in FONT_CANDIDATES:
        if os.path.isfile(path):
            try:
                return ImageFont.truetype(path, size)
            except Exception:
                pass
    try:
        return ImageFont.load_default()
    except Exception:
        return None


def lerp_color(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def vertical_gradient(top, bottom):
    img = Image.new("RGB", (1, H))
    px = img.load()
    for y in range(H):
        px[0, y] = lerp_color(top, bottom, y / max(1, H - 1))
    return img.resize((W, H))


def draw_centered(draw, text, font, y, fill):
    if font is None:
        return
    try:
        bbox = draw.textbbox((0, 0), text, font=font)
        tw = bbox[2] - bbox[0]
    except Exception:
        tw = len(text) * 20
    draw.text(((W - tw) / 2, y), text, font=font, fill=fill)


def make_frames():
    top = (4, 8, 22)
    bottom = (12, 38, 92)
    base = vertical_gradient(top, bottom)
    title_font = load_font(112)
    sub_font = load_font(32)
    small_font = load_font(22)

    for i in range(FRAMES):
        t = i / float(FRAMES)  # 0..1 loop phase
        frame = base.copy().convert("RGBA")
        overlay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        od = ImageDraw.Draw(overlay)

        # Soft radial glow behind the wordmark
        glow_alpha = int(70 + 45 * math.sin(t * 2 * math.pi))
        for r, alpha in ((520, int(glow_alpha * 0.35)), (360, int(glow_alpha * 0.55)), (220, glow_alpha)):
            od.ellipse((W / 2 - r, H * 0.42 - r * 0.72, W / 2 + r, H * 0.42 + r * 0.72),
                       fill=(40, 150, 255, alpha))
        frame = Image.alpha_composite(frame, overlay)
        d = ImageDraw.Draw(frame)

        # App-logo tile (squircle-like rounded square) with an F
        tile = 190
        tx = (W - tile) // 2
        ty = int(H * 0.42 - tile // 2 - 70)
        d.rounded_rectangle((tx, ty, tx + tile, ty + tile), radius=44, fill=(10, 132, 255, 255))
        d.rounded_rectangle((tx + 14, ty + 14, tx + tile - 14, ty + tile - 14), radius=34,
                            outline=(255, 255, 255, 70), width=3)
        f_font = load_font(132)
        if f_font is not None:
            try:
                bb = d.textbbox((0, 0), "F", font=f_font)
                fw, fh = bb[2] - bb[0], bb[3] - bb[1]
                d.text((tx + (tile - fw) / 2 - bb[0], ty + (tile - fh) / 2 - bb[1]), "F",
                       font=f_font, fill=(255, 255, 255, 255))
            except Exception:
                pass

        draw_centered(d, "FABLE", title_font, int(H * 0.42) + 58, (255, 255, 255, 255))
        draw_centered(d, "O S   1 . 0", sub_font, int(H * 0.42) + 196, (190, 220, 255, 235))
        draw_centered(d, "smooth · fast · yours", small_font, int(H * 0.42) + 248, (160, 190, 230, 200))

        # Animated loading bar
        bar_w, bar_h = 420, 12
        bx = (W - bar_w) // 2
        by = int(H * 0.72)
        d.rounded_rectangle((bx, by, bx + bar_w, by + bar_h), radius=6, fill=(255, 255, 255, 46))
        progress = 0.18 + 0.62 * (0.5 + 0.5 * math.sin(t * 2 * math.pi))
        fill_w = int(bar_w * progress)
        d.rounded_rectangle((bx, by, bx + fill_w, by + bar_h), radius=6, fill=(255, 255, 255, 235))

        # Three pulsing dots
        for j in range(3):
            phase = (i / float(FRAMES) + j * 0.18) % 1.0
            alpha = int(80 + 150 * (0.5 + 0.5 * math.sin(phase * 2 * math.pi)))
            cx = W / 2 + (j - 1) * 34
            cy = by + 76
            d.ellipse((cx - 8, cy - 8, cx + 8, cy + 8), fill=(255, 255, 255, alpha))

        # Bottom caption
        draw_centered(d, "aarch64 · Fable Kernel 7.3 LTS", small_font, H - 120, (130, 160, 200, 190))

        buf = io.BytesIO()
        frame.convert("RGB").save(buf, format="PNG", optimize=True)
        yield i, buf.getvalue()


def main():
    if len(sys.argv) != 2:
        print("usage: make-bootanimation.py <output.zip>", file=sys.stderr)
        return 2
    out_path = sys.argv[1]
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    desc = f"{W} {H} {FPS}\np 1 0 part0\n"
    with zipfile.ZipFile(out_path, "w", compression=zipfile.ZIP_STORED) as zf:
        zf.writestr("desc.txt", desc)
        for idx, png in make_frames():
            zf.writestr("part0/%05d.png" % idx, png)
    print("[fable-rom] bootanimation written: %s (%d frames, %.1f KB)" %
          (out_path, FRAMES, os.path.getsize(out_path) / 1024.0))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
