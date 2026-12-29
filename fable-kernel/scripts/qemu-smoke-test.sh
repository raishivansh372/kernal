#!/usr/bin/env bash
# Fable Kernel — QEMU smoke test (headless, self-test mode)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${FABLE_OUT:-$ROOT/build/out}"
QEMU="${QEMU:-qemu-system-aarch64}"
LOG="$ROOT/build/qemu-smoke.log"

[ -f "$OUT/Image" ] || { echo "[smoke] missing $OUT/Image" >&2; exit 1; }
[ -f "$OUT/initramfs.cpio.gz" ] || { echo "[smoke] missing $OUT/initramfs.cpio.gz" >&2; exit 1; }

set +e
timeout 150 "$QEMU" \
    -M virt -cpu cortex-a72 -smp 2 -m 1024 \
    -kernel "$OUT/Image" -initrd "$OUT/initramfs.cpio.gz" \
    -append "console=ttyAMA0 rdinit=/init fable.test=1" \
    -display none -device virtio-gpu-pci -serial stdio -monitor none -no-reboot \
    > "$LOG" 2>&1
RC=$?
set -e

echo "----- QEMU smoke log (tail) -----"
tail -n 80 "$LOG" || true
echo "---------------------------------"

FAIL=0
check() {
    if grep -aq "$1" "$LOG"; then
        echo "[smoke] PASS: $1"
    else
        echo "[smoke] FAIL: missing '$1'"
        FAIL=1
    fi
}
check "Linux version 7.3.0-Fable"
check "F A B L E   K E R N E L"
check "fablesplash: rendering"
check "fablesplash: animation complete"
check "FABLE_MARK guard=ok"
check "FABLE_BOOT_OK"

if [ "$FAIL" != 0 ]; then
    echo "[smoke] QEMU smoke test FAILED (qemu rc=$RC)" >&2
    exit 1
fi
echo "[smoke] QEMU smoke test PASSED (qemu rc=$RC)"
