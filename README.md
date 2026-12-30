<div align="center">

<img src="fable-kernel/assets/fable-banner.svg" alt="Fable Kernel 7.3 LTS banner" width="100%">

# ⚡ Fable Kernel

### *Smooth. Fast. Safe-root. — My own kernel, built on Linux 7.3 LTS.*

[![Base](https://img.shields.io/badge/base-Linux%207.3%20LTS-1f6feb?style=for-the-badge&logo=linux&logoColor=white)](https://kernel.org)
[![Arch](https://img.shields.io/badge/arch-aarch64-8957e5?style=for-the-badge&logo=arm&logoColor=white)](#)
[![Target](https://img.shields.io/badge/target-QEMU%20virt-2ea043?style=for-the-badge&logo=qemu&logoColor=white)](#-quick-start-qemu)
[![Build](https://img.shields.io/github/actions/workflow/status/raishivansh372/kernal/fable-kernel.yml?label=build&style=for-the-badge&logo=githubactions&logoColor=white)](../../actions/workflows/fable-kernel.yml)
[![License](https://img.shields.io/badge/license-GPL--2.0%20%2B%20MIT-orange?style=for-the-badge)](LICENSE)
[![Release](https://img.shields.io/github/v/release/raishivansh372/kernal?style=for-the-badge&label=Fable%20v1.0&color=00b4d8)](../../releases)

</div>

```
  +-----------------------------------------------------+
  |   F A B L E   K E R N E L   7.3 LTS  (aarch64)      |
  |   Smooth. Fast. Safe-root. Built for QEMU virt.     |
  +-----------------------------------------------------+
```

**Fable Kernel** is a custom-tuned Linux **7.3 LTS** kernel for **aarch64 (QEMU `virt`)**, with our own branding, an animated boot splash, root from first boot, brick-protection guard and a smooth+fast performance profile. Every push builds the kernel, boots it in QEMU, runs self-tests and publishes ready-to-run images to **Releases**.

---

## ✨ Features

| Feature | What it does |
|---|---|
| 🌊 **Smoothness first** | `PREEMPT`, `HZ=1000`, high-res timers, `schedutil` governor, `SCHED_AUTOGROUP` |
| ⚡ **Performance profile** | `mq-deadline` I/O, read-ahead tuning, LZ4 `zram` ready, `vfs_cache_pressure` tuned |
| 🎨 **Fable boot animation** | Custom 30fps framebuffer splash (`fablesplash`) — animated logo, glow underline, loading bar |
| 🔓 **Root from first boot** | Interactive shell is `uid 0` by default — no unlock ritual on QEMU/Linux |
| 🛡️ **Fable Safety Guard** | Blocks accidental raw writes (`dd`/`rm -rf`) to protected boot/block devices unless overridden |
| ⏱️ **Boot-loop watchdog** | Counts failed boots on a state disk; after 3 failed boots boots into **SAFE MODE** automatically |
| 🧪 **CI tested** | GitHub Actions compiles with `aarch64-linux-gnu-gcc`, boots QEMU, checks markers, publishes release |
| 🧩 **Reproducible** | Pinned Linux 7.3 tarball + SHA-256, config fragment, initramfs build script |

---

## 🚀 Quick start (QEMU)

### 1. Download

Grab the latest release files from **[Releases](../../releases)**:
`Image` · `initramfs.cpio.gz` · `run-fable-qemu.sh` · `fable-qemu-arm64.tar.gz`

Or use the artifact from a workflow run.

### 2. Install QEMU (`qemu-system-aarch64`)

```sh
# Termux (Android)
pkg install qemu-system-aarch64-headless

# Debian / Ubuntu / WSL
sudo apt install qemu-system-arm

# macOS
brew install qemu
```

### 3. Boot Fable

```sh
tar -xzf fable-qemu-arm64.tar.gz
./run-fable-qemu.sh              # interactive root shell over serial
./run-fable-qemu.sh --gui        # graphical window → watch the Fable boot animation
./run-fable-qemu.sh --test       # automated self-test and poweroff
./run-fable-qemu.sh --safe       # force SAFE MODE
./run-fable-qemu.sh --nosplash   # skip animation
```

**Inside the root shell:**

```sh
uname -a                     # Linux ... 7.3.0-Fable ...
fable-guard status           # Safety Guard status
dd if=/dev/zero of=/dev/vda  # ❌ blocked by Fable Guard
fable-guard allow-danger     # override for this shell only
reboot -f                    # restart
poweroff -f                  # shutdown
```
Quit QEMU with **Ctrl-A** then **X**.

---

## 📱 Fable OS (iOS-style UI)

**[Fable OS 1.0](fable-os/)** is a complete bootable Linux userspace sitting on
top of this kernel: a hand-written iOS-style framebuffer UI (`fableui`) —
lock screen, home grid, widgets, frosted dock, Control Center, on-screen
keyboard, dark/light themes, and 10 working apps (Calculator, Terminal,
Settings, Notes, Clock, Photos, Weather, Calendar, Files, Fable AI) — plus
root-from-first-boot and the Fable Safety Guard.

[![Fable OS CI](https://img.shields.io/github/actions/workflow/status/raishivansh372/kernal/fable-os.yml?label=Fable%20OS&style=for-the-badge&logo=githubactions&logoColor=white)](../../actions/workflows/fable-os.yml)

<p align="center">
  <img src="fable-os/screenshots/01-lock.png" width="31%" alt="Fable OS lock screen">
  <img src="fable-os/screenshots/02-home.png" width="31%" alt="Fable OS home screen">
  <img src="fable-os/screenshots/05-control-center.png" width="31%" alt="Fable OS Control Center">
</p>
<p align="center">
  <img src="fable-os/screenshots/04-settings.png" width="31%" alt="Fable OS Settings">
  <img src="fable-os/screenshots/07-terminal.png" width="31%" alt="Fable OS Terminal">
  <img src="fable-os/screenshots/16-light-home.png" width="31%" alt="Fable OS light theme">
</p>

### Run Fable OS in QEMU

Grab the **`fable-os-v1.0-qemu`** release (or workflow artifact) and:

```sh
# Termux: pkg install qemu-system-aarch64-headless
tar -xzf fable-os-arm64.tar.gz
./run-fable-os.sh              # headless VNC on 127.0.0.1:5900
./run-fable-os.sh --gui        # graphical window (GTK/SDL or Termux:X11)
./run-fable-os.sh --shell      # serial root shell (no UI)
./run-fable-os.sh --test       # automated self-test and poweroff
```

Connect a VNC viewer to `127.0.0.1:5900`. Drag up (or press **Enter**) to unlock;
drag left on the home wallpaper for the Widgets page; click the top-right corner
for Control Center. Full details and all 17 screenshots: **[fable-os/README.md](fable-os/README.md)**.

---

## 🏗️ How it's built

```
fable-kernel/
├── configs/fable.fragment          # Fable config on top of arm64 defconfig
├── initramfs/
│   ├── init                        # PID 1: banner, watchdog, splash, tuning, root shell
│   └── etc/fable/guard.sh          # Fable Safety Guard (dd/rm wrappers)
├── splash/fablesplash.c            # 30fps fbdev boot animation
├── scripts/
│   ├── build.sh                    # fetch + brand + compile + pack initramfs
│   ├── apply_fable.py              # injects Fable banner into init/main.c
│   ├── qemu-smoke-test.sh          # headless QEMU boot self-test
│   └── run-qemu.sh                 # user QEMU launcher
└── README.md
```

**Build pipeline** (`fable-kernel.yml`):
1. Download Linux **7.3** tarball → verify SHA-256
2. Apply Fable branding patch + config fragment
3. Build `Image` with cross compiler (`aarch64-linux-gnu-gcc`)
4. Build static `fablesplash`, pack Alpine-based initramfs with Fable `init`
5. Boot in QEMU (`virt`, virtio-gpu) → verify banner, splash, guard, root
6. Upload artifacts + publish release

### Build locally (Linux host / WSL / CI)

```sh
cd fable-kernel
bash scripts/build.sh
bash scripts/qemu-smoke-test.sh
```

---

## 🔐 Root + Safety design

**Root from first boot**
- Fable's initramfs drops directly to a **root shell** (`uid 0`). No password, no unlock.
- Full root is intentional and free — the guard is a safety net, not a jail.

**Fable Safety Guard**
- Shell functions wrap `dd` and `rm`.
- Writes to `/dev/vda*`, `/dev/sd*`, `/dev/mmcblk*`, `/dev/nvme*`, `/dev/block/*`, `/dev/mapper/*` are **blocked** by default.
- `rm -rf /`, `/system`, `/vendor`, `/boot`, `/dev/block` are blocked by default.
- Override per-shell: `fable-guard allow-danger`; toggle: `fable-guard off` / `on`.

**Boot-loop watchdog**
- Attach a small raw state disk (the launcher does this automatically as `/dev/vda`).
- Each boot increments `COUNT`; a boot that survives 12 seconds resets it to `0`.
- **3 failed boots → SAFE MODE**: splash + performance tweaks skipped, guard stays on, root shell still available.

---

## 📱 FableOS Phone — iOS-style ROM for Redmi 8 (`olive`)

**Fable Home 2.1** is a hand-written iOS-style Android launcher (Kotlin + plain Views/XML, zero Google deps):
live iOS-style squircle icons (analog Clock, Calendar with real date, Safari compass, Photos flower...),
iOS status bar, true 4×6 home grid (equal-height rows, centred icons, adaptive icon size), glass dock, page dots,
**App Library** with 3×3 preview cards, **Search**,
**Control Center** (glass connectivity module with circular toggles, brightness/volume pill sliders,
dark mode, wallpaper cycler) and 4 iOS-style gradient wallpapers.

Ready-to-flash files are published on the **`fableos-phone-v2.0`** release:

| File | Purpose |
|---|---|
| `FableOS-Phone-2.0-arm64-bgS-GApps.img.xz` | Complete Android 11 GSI ROM (LineageOS 18.1 + GApps + PHH Superuser) with Fable Home baked in + Fable boot animation |
| `FableOS-Phone-2.0-arm64-bvS-Vanilla.img.xz` | Same GSI ROM without Google apps (vanilla / microG) |
| `FableHome.apk` | Install directly on MIUI/any Android 8+ to preview the iOS look (no unlock needed) |
| `fableos-overlay.zip` | TWRP/OrangeFox overlay for an existing LineageOS 18.1 GSI |
| `bootanimation.zip` | FableOS 720×1520 30fps boot splash |
| `vbmeta.img` | Verification-disabled vbmeta for `olive` |
| `SHA256SUMS`, `GSI-SHA256SUMS` | Checksums |

- **Base ROM:** LineageOS 18.1 arm64 GSI (Android 11) — `arm64_bgS` (GApps) / `arm64_bvS` (vanilla).
- **Test in an Android VM / "andvm":** extract the `.img.xz` → raw `system.img` (~2.37 GB), then use it as the VM's system image (see [`fable-rom/README.md`](fable-rom/README.md)).
- **Full step-by-step guide:** [`fable-rom/README.md`](fable-rom/README.md)
- ⚠️ Flashing the ROM needs an **unlocked Redmi 8 bootloader** (Mi Unlock wipes data). Until then, use `FableHome.apk`.

---

## 🗺️ Roadmap

- [x] **v1.0** — Linux 7.3 LTS · QEMU arm64 · splash animation · root + Safety Guard · CI release
- [x] **Fable OS 1.0** — iOS-style framebuffer UI · 10 apps · Control Center · on-screen keyboard · dark/light themes · live QEMU screenshots
- [ ] **v1.1** — More Fable tuning (scheduler latency, zram auto-setup, boot splash variations)
- [ ] **v1.2** — Custom kernel logo + early boot animation in kernel
- [ ] **Fable Linux for Redmi 8 (`olive`)** — mainline 7.x with `lk2nd` (needs unlocked bootloader)
- [x] **FableOS Phone v1.0** — iOS-style Fable Home launcher + LineageOS 18.1 GSI overlay (`fableos-phone-v1.0`)
- [x] **FableOS Phone 2.0** — iOS-style redesign (App Library 2.0, Control Center 2.0, live icons) + prebuilt flashable GSI ROMs GApps/Vanilla (`fableos-phone-v2.0`)
- [ ] **Fable-Android** — 4.9/4.19 downstream kernel for Android ROM/GSI (separate build)

> ⚠️ **Phone flashing note:** mainline Linux 7.x boots Linux userspaces (Ubuntu/Alpine/postmarketOS), not Android/MIUI. The Redmi 8 `olive` port needs an unlocked bootloader and is planned separately.

---

## 📁 Other stuff in this repo

- `Fable/` — early Android app experiments
- `main.c`, `terminal.c` — terminal/automation helpers
- `kernel/` — old from-scratch microkernel sketch (superseded by `fable-kernel/`)

---

<div align="center">

**Built with ❤️ on Termux · powered by Linux 7.3 LTS · pushed with GitHub Actions**

</div>
