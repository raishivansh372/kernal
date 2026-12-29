#!/usr/bin/env bash
# Fable Kernel — QEMU aarch64 virt launcher
# Usage: ./run-fable-qemu.sh [--gui] [--test] [--no-state] [--nosplash] [--safe] [--image PATH] [--initrd PATH]
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
if [ -f "$HERE/Image" ]; then
    DEFAULT_OUT="$HERE"
else
    DEFAULT_OUT="$HERE/../build/out"
fi

IMAGE="${FABLE_IMAGE:-$DEFAULT_OUT/Image}"
INITRD="${FABLE_INITRD:-$DEFAULT_OUT/initramfs.cpio.gz}"
QEMU="${QEMU:-qemu-system-aarch64}"
GUI=0
TEST=0
STATE=1
APPEND_EXTRA=""

usage() {
    cat <<'EOF'
Fable Kernel QEMU launcher (aarch64 virt)

Options:
  --gui          Show graphical window (for the boot animation)
  --test         Run self-test mode and power off (fable.test=1)
  --no-state     Do not attach persistent boot-watchdog state disk
  --nosplash     Disable boot animation (fable.nosplash=1)
  --safe         Force safe mode (fable.safe=1)
  --image PATH   Override kernel Image path
  --initrd PATH  Override initramfs path
  -h, --help     Show this help

Interactive serial shell: press Ctrl-A then X to quit QEMU.
Root shell is ready from first boot (uid 0). Try: fable-guard status
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --gui) GUI=1 ;;
        --test) TEST=1; STATE=0 ;;
        --no-state) STATE=0 ;;
        --nosplash) APPEND_EXTRA="$APPEND_EXTRA fable.nosplash=1" ;;
        --safe) APPEND_EXTRA="$APPEND_EXTRA fable.safe=1" ;;
        --image) IMAGE="$2"; shift ;;
        --initrd) INITRD="$2"; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1 (try --help)" >&2; exit 1 ;;
    esac
    shift
done

[ -f "$IMAGE" ] || { echo "[Fable] Image not found: $IMAGE" >&2; exit 1; }
[ -f "$INITRD" ] || { echo "[Fable] Initramfs not found: $INITRD" >&2; exit 1; }
command -v "$QEMU" >/dev/null 2>&1 || {
    echo "[Fable] qemu-system-aarch64 not found." >&2
    echo "         Termux: pkg install qemu-system-aarch64-headless" >&2
    echo "         Debian/Ubuntu: sudo apt install qemu-system-arm" >&2
    exit 1
}

APPEND="console=ttyAMA0 rdinit=/init"
[ "$TEST" = 1 ] && APPEND="$APPEND fable.test=1"
APPEND="$APPEND$APPEND_EXTRA"

ARGS=(-M virt -cpu cortex-a72 -smp 2 -m 1024 -kernel "$IMAGE" -initrd "$INITRD")

if [ "$STATE" = 1 ] && [ "$TEST" = 0 ]; then
    STATE_IMG="${FABLE_STATE_IMG:-$DEFAULT_OUT/fable-state.img}"
    if [ ! -f "$STATE_IMG" ]; then
        dd if=/dev/zero of="$STATE_IMG" bs=1024 count=64 status=none 2>/dev/null || \
            busybox dd if=/dev/zero of="$STATE_IMG" bs=1024 count=64 2>/dev/null || \
            truncate -s 64K "$STATE_IMG"
    fi
    ARGS+=(-drive "file=$STATE_IMG,format=raw,if=virtio")
fi

if [ "$GUI" = 1 ]; then
    ARGS+=(-device virtio-gpu-pci -append "$APPEND")
else
    ARGS+=(-nographic -device virtio-gpu-pci -append "$APPEND")
fi

echo "[Fable] launching QEMU: $QEMU ${ARGS[*]}"
exec "$QEMU" "${ARGS[@]}"
