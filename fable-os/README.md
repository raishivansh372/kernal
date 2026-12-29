# Fable OS 1.0 — iOS-style Linux on Fable Kernel 7.3 LTS

**Fable OS** is a complete, bootable aarch64 Linux userspace with a hand-written
iOS-style interface, running on **Fable Kernel (Linux 7.3 LTS)** in QEMU `virt`.
No Jetpack Compose, no browser, no huge desktop stack — the whole UI is a single
static C framebuffer program (`fableui`) that renders straight to `/dev/fb0`.

![Lock screen](screenshots/01-lock.png)

## ✨ Features

- **iOS-like shell** — lock screen with slide-to-unlock, 2-page home grid,
  widgets page, frosted dock, status bar, zoom app-open/close transitions
- **Control Center** — frosted panel with Wi-Fi / Bluetooth / Airplane / Dark Mode
  tiles, brightness & volume sliders, and a 6-wallpaper picker
- **On-screen QWERTY keyboard** with shift, backspace, symbols layer and space bar;
  physical keyboard (evdev) works too
- **Apps** — Calculator, Terminal (real `/bin/sh`, Fable Safety Guard sourced),
  Settings, Notes, Clock, Photos, Weather, Calendar, Files, Fable AI
- **Dark + Light themes**, 3 dark and 3 light procedural wallpapers with
  pre-blurred home-screen caches
- **Root from first boot** + **Fable Safety Guard** (`fable-guard status`)
- **Smoothness** — 1280×800 offscreen canvas, cached home/app/wallpaper layers,
  eased tweens, ~60fps paced live loop, kernel tuned by Fable (PREEMPT, HZ=1000,
  schedutil, mq-deadline)

## 📸 Screenshots

All images below are rendered by `fableui --render` (host build) unless marked
**live**, which is a real `screendump` from a QEMU boot of the guest binary.

| Lock | Home | Widgets | Control Center |
|---|---|---|---|
| ![](screenshots/01-lock.png) | ![](screenshots/02-home.png) | ![](screenshots/03-widgets.png) | ![](screenshots/05-control-center.png) |

| Settings | Terminal | Notes | Fable AI |
|---|---|---|---|
| ![](screenshots/04-settings.png) | ![](screenshots/07-terminal.png) | ![](screenshots/08-notes.png) | ![](screenshots/15-fable-ai.png) |

| Calculator | Clock | Photos | Weather |
|---|---|---|---|
| ![](screenshots/06-calculator.png) | ![](screenshots/09-clock.png) | ![](screenshots/10-photos.png) | ![](screenshots/12-weather.png) |

| Calendar | Files | Light Home | Light Settings |
|---|---|---|---|
| ![](screenshots/13-calendar.png) | ![](screenshots/14-files.png) | ![](screenshots/16-light-home.png) | ![](screenshots/17-light-settings.png) |

## 🚀 Run in QEMU

Download `fable-os-arm64.tar.gz` from the **`fable-os-v1.0-qemu`** release, or
use the workflow artifact, then:

```sh
# Termux: pkg install qemu-system-aarch64-headless
# Ubuntu: sudo apt install qemu-system-arm
tar -xzf fable-os-arm64.tar.gz
./run-fable-os.sh              # headless VNC server on 127.0.0.1:5900
./run-fable-os.sh --gui        # graphical window
./run-fable-os.sh --shell      # serial root shell, skip UI
./run-fable-os.sh --test       # self-test and power off (CI mode)
```

Connect a VNC viewer (bVNC, RealVNC, TigerVNC, …) to `127.0.0.1:5900`.
Use `--vnc-display N` to pick port `5900+N`.

### Controls

| Action | Input |
|---|---|
| Unlock | Drag the lock screen up, or press **Enter** |
| Open app | Click its icon |
| Widgets page | Drag left on the home wallpaper (or click page dots) |
| Control Center | Click the top-right status area |
| Home / back | Click the home gesture bar or the floating back pill in apps |
| On-screen keyboard | Tap a text field (Notes, Terminal, Fable AI) |
| Physical keyboard | USB/virtio keyboard events via evdev |

## 🏗️ Layout

```
fable-os/
├── ui/                     # FableUI — single static C program
│   ├── fable.h / fui.h     # shared types, OS state, UI constants
│   ├── gfx.c               # canvas, clipping, rounded rects, alpha blend
│   ├── font.c              # stb_truetype wrapper (DejaVu Sans / Bold)
│   ├── theme.c             # procedural wallpapers + blur + palettes
│   ├── input.c             # evdev keyboard / tablet / mouse
│   ├── icons.c             # vector icon set
│   ├── apps.c / apps2.c    # Calculator, Terminal, Settings, Notes, Clock, …
│   ├── overlay.c           # Control Center, keyboard, toast, cursor
│   ├── shell.c             # lock, home, widgets, dock, status, transitions
│   └── main.c              # fbdev live loop, --render, --selftest
├── rootfs/
│   ├── init                # PID 1: mounts, tuning, GPIO waiting, launches fableui
│   └── etc/                # profile, os-release, motd, fable/guard.sh
├── scripts/
│   ├── build-os.sh         # host render + static cross compile + rootfs + bundle
│   ├── qemu-os-smoke-test.sh  # selftest boot + live QEMU framebuffer screenshots
│   ├── qemu-shots.py       # QEMU HMP monitor screendump → PNG
│   └── run-fable-os.sh     # user launcher (VNC / GUI / shell / test)
└── screenshots/            # verified UI renders
```

### Rootfs

`build-os.sh` starts from an Alpine 3.25.1 aarch64 minirootfs, replaces `/init`
with Fable OS's PID 1, installs the static `fableui` binary and DejaVu fonts,
copies `guard.sh`, and packs `fable-os.cpio.gz`. `run-fable-os.sh` boots it with
the Fable Kernel `Image` and QEMU devices:

```
-device virtio-gpu-pci,xres=1280,yres=800
-device virtio-tablet-pci
-device virtio-keyboard-pci
```

### Build locally (Linux host / WSL / CI)

```sh
# Ubuntu deps: gcc gcc-aarch64-linux-gnu zlib1g-dev fonts-dejavu-core \
#              cpio gzip curl python3 qemu-system-arm
bash fable-os/scripts/build-os.sh
bash fable-os/scripts/qemu-os-smoke-test.sh
```

Outputs in `fable-os/build/out/`: `Image`, `fable-os.cpio.gz`,
`run-fable-os.sh`, `fable-os-arm64.tar.gz`, `SHA256SUMS`, plus live
`screendump` screenshots `qemu-live-lock.png` / `qemu-live-home.png`.

### Host preview / tests

```sh
clang -O2 -std=gnu11 -DFABLE_HOST -DFABLE_HAVE_ZLIB -Ifable-os/ui fable-os/ui/*.c -lm -lz -o fableui-host
./fableui-host --selftest
./fableui-host --render fable-os/screenshots
```

On Termux, pass `--font-regular` / `--font-bold` if DejaVu is not at the default
paths (or set `FABLE_FONT_REGULAR` / `FABLE_FONT_BOLD`).
