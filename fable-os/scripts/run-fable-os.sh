#!/usr/bin/env bash
# Fable OS — QEMU aarch64 launcher (iOS-style FableUI · Fable Kernel 7.3 LTS)
# Usage: ./run-fable-os.sh [--vnc] [--vnc-display N] [--gui] [--headless] [--shell] [--test]
#                          [--image PATH] [--initrd PATH] [--memory MB] [--help]
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
if [ -f "$HERE/Image" ]; then DEFAULT_OUT="$HERE"; else DEFAULT_OUT="$HERE/../build/out"; fi

IMAGE="${FABLE_IMAGE:-$DEFAULT_OUT/Image}"
INITRD="${FABLE_INITRD:-$DEFAULT_OUT/fable-os.cpio.gz}"
QEMU="${QEMU:-qemu-system-aarch64}"
MODE="vnc"
VNC_DISPLAY="${FABLE_VNC_DISPLAY:-0}"
SHELL_MODE=0
TEST=0
MEM="${FABLE_MEM:-1024}"
SMP="${FABLE_SMP:-2}"
LOG="${FABLE_OS_LOG:-${TMPDIR:-/tmp}/fable-os-qemu.log}"

usage() {
    cat <<'EOF'
Fable OS QEMU launcher (aarch64 virt · 1280x800 · iOS-style UI)

Display modes:
  --vnc                 Headless VNC server on 127.0.0.1:5900 (default) — connect with any VNC viewer
  --vnc-display N       Use VNC display :N (port 5900+N)
  --gui                 Open a graphical QEMU window (GTK/SDL; needs X11/Wayland or Termux:X11)
  --headless            No display; serial console logs on this terminal (Ctrl-C to quit)

Boot options:
  --shell               Skip FableUI and boot straight to the root shell on serial console
  --test                Run Fable OS self-test and power off (CI mode)
  --image PATH          Override Fable Kernel Image path
  --initrd PATH         Override Fable OS initramfs path
  --memory MB           Guest RAM in MB (default 1024)
  -h, --help            Show this help

Inside Fable OS:
  - Lock screen: slide up (drag with mouse) or press Enter to unlock
  - Home: click app icons, swipe/drag left on the wallpaper for Widgets page
  - Control Center: click top-right corner (battery/wifi area)
  - Mouse: move the pointer, click to tap. Physical keyboard and the on-screen
    keyboard both work (Notes, Terminal, Fable AI).
  - Settings -> Lock Screen / Reboot / Power Off.

VNC: open a VNC viewer (e.g. bVNC / RealVNC / TigerVNC) and connect to
  127.0.0.1:5900  (set --vnc-display N for 5900+N). Use the viewer's mouse as
  the pointer. On Android Termux, 127.0.0.1 works inside the same device.
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --vnc) MODE="vnc" ;;
        --vnc-display) MODE="vnc"; VNC_DISPLAY="$2"; shift ;;
        --gui) MODE="gui" ;;
        --headless) MODE="headless" ;;
        --shell) SHELL_MODE=1 ;;
        --test) TEST=1; MODE="headless" ;;
        --image) IMAGE="$2"; shift ;;
        --initrd) INITRD="$2"; shift ;;
        --memory) MEM="$2"; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1 (try --help)" >&2; exit 1 ;;
    esac
    shift
done

[ -f "$IMAGE" ] || { echo "[Fable OS] Kernel Image not found: $IMAGE" >&2; exit 1; }
[ -f "$INITRD" ] || { echo "[Fable OS] Fable OS initramfs not found: $INITRD" >&2; exit 1; }
command -v "$QEMU" >/dev/null 2>&1 || {
    echo "[Fable OS] qemu-system-aarch64 not found." >&2
    echo "           Termux: pkg install qemu-system-aarch64-headless" >&2
    echo "           Debian/Ubuntu: sudo apt install qemu-system-arm" >&2
    echo "           (For the GUI window you may need a QEMU build with GTK/SDL or X11.)" >&2
    exit 1
}

APPEND="console=ttyAMA0 rdinit=/init quiet loglevel=4"
[ "$SHELL_MODE" = 1 ] && APPEND="$APPEND fable.shell=1"
[ "$TEST" = 1 ] && APPEND="$APPEND fable.test=1"

ARGS=(-M virt -cpu cortex-a72 -smp "$SMP" -m "$MEM"
      -kernel "$IMAGE" -initrd "$INITRD" -append "$APPEND"
      -device virtio-gpu-pci,xres=1280,yres=800
      -device virtio-tablet-pci
      -device virtio-keyboard-pci)

case "$MODE" in
    vnc)
        PORT=$((5900 + VNC_DISPLAY))
        ARGS+=(-vnc "127.0.0.1:${VNC_DISPLAY}" -serial "file:${LOG}" -monitor none)
        echo "[Fable OS] VNC server: 127.0.0.1:${PORT} (connect with a VNC viewer)"
        echo "[Fable OS] boot log: ${LOG}"
        echo "[Fable OS] Press Ctrl-C here to stop QEMU."
        ;;
    gui)
        ARGS+=(-serial "file:${LOG}" -monitor none)
        echo "[Fable OS] Opening QEMU graphical window (1280x800). Close the window or Ctrl-C to stop."
        echo "[Fable OS] boot log: ${LOG}"
        ;;
    headless)
        if [ "$TEST" = 1 ]; then
            ARGS+=(-display none -serial stdio -monitor none -no-reboot)
        else
            ARGS+=(-display none -serial stdio -monitor none)
        fi
        ;;
esac

echo "[Fable OS] launching QEMU (${MODE}) ..."
exec "$QEMU" "${ARGS[@]}"
