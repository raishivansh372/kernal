#!/usr/bin/env bash
# Fable OS — QEMU aarch64 smoke test
#   Phase 1: boot the Fable OS initramfs with Fable Kernel, run fableui --selftest, power off.
#   Phase 2: live boot the real FableUI on virtio-gpu fbdev, capture framebuffer screenshots
#            via QEMU monitor screendump (lock screen + after Enter-key unlock).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${FABLE_OUT:-$ROOT/build/out}"
BUILD="${FABLE_BUILD:-$ROOT/build}"
QEMU="${QEMU:-qemu-system-aarch64}"
IMAGE="$OUT/Image"
INITRD="$OUT/fable-os.cpio.gz"
LOG1="$BUILD/qemu-os-test.log"
LOG2="$BUILD/qemu-os-live.log"

[ -f "$IMAGE" ] || { echo "[os-smoke] missing $IMAGE" >&2; exit 1; }
[ -f "$INITRD" ] || { echo "[os-smoke] missing $INITRD" >&2; exit 1; }
command -v "$QEMU" >/dev/null 2>&1 || { echo "[os-smoke] missing $QEMU" >&2; exit 1; }
command -v python3 >/dev/null 2>&1 || { echo "[os-smoke] missing python3" >&2; exit 1; }
mkdir -p "$BUILD" "$OUT"

QEMU_COMMON=(-M virt -cpu cortex-a72 -smp 2 -m 1024
    -kernel "$IMAGE" -initrd "$INITRD"
    -device virtio-gpu-pci,xres=1280,yres=800
    -device virtio-tablet-pci -device virtio-keyboard-pci)

FAIL=0

# ---------------- Phase 1: self-test ----------------
echo "[os-smoke] Phase 1: Fable OS selftest boot (headless) ..."
set +e
timeout 180 "$QEMU" "${QEMU_COMMON[@]}" \
    -append "console=ttyAMA0 rdinit=/init quiet loglevel=4 fable.test=1" \
    -display none -serial "file:$LOG1" -monitor none -no-reboot
RC1=$?
set -e
echo "----- QEMU OS selftest log (tail) -----"
tail -n 60 "$LOG1" || true
echo "---------------------------------------"

check1() {
    if grep -aq "$1" "$LOG1"; then
        echo "[os-smoke] PASS: guest log has '$1'"
    else
        echo "[os-smoke] FAIL: guest log missing '$1'"
        FAIL=1
    fi
}
check1 "boot: Linux 7.3.0-Fable aarch64"
check1 "Fable OS 1.0"
check1 "framebuffer: /dev/fb0 1280,800 32bpp"
check1 "input: event0"
check1 "FABLE_UI_SELFTEST_OK"
check1 "FABLE_OS_TEST_OK"
echo "[os-smoke] Phase 1 qemu rc=$RC1"

# ---------------- Phase 2: live boot + screendump ----------------
echo "[os-smoke] Phase 2: live FableUI boot on virtio-gpu + screenshots ..."
SHOT_TMP="$(mktemp -d "${TMPDIR:-/tmp}/fable-os-shots.XXXXXX")"
MON="$SHOT_TMP/qmp.sock"
set +e
"$QEMU" "${QEMU_COMMON[@]}" \
    -append "console=ttyAMA0 rdinit=/init quiet loglevel=4" \
    -vnc 127.0.0.1:9 -serial "file:$LOG2" -qmp "unix:${MON},server=on,wait=off" \
    -no-reboot &
QPID=$!
set -e

READY=0
for i in $(seq 1 240); do
    if grep -aq "FABLE_UI_READY" "$LOG2" 2>/dev/null; then READY=1; break; fi
    if ! kill -0 "$QPID" 2>/dev/null; then break; fi
    sleep 0.5
done
if [ "$READY" != 1 ]; then
    echo "[os-smoke] FAIL: FABLE_UI_READY not seen in live boot log"
    echo "----- live log (tail) -----"
    tail -n 80 "$LOG2" || true
    echo "---------------------------"
    kill "$QPID" 2>/dev/null || true
    wait "$QPID" 2>/dev/null || true
    rm -rf "$SHOT_TMP"
    exit 1
fi
echo "[os-smoke] live FableUI reported FABLE_UI_READY, capturing framebuffer ..."
sleep 1.2

set +e
python3 "$ROOT/scripts/qemu-shots.py" "$MON" "$SHOT_TMP"
SHOT_RC=$?
set -e

# Wait for QEMU to quit after the monitor 'quit' command.
for i in $(seq 1 40); do
    if ! kill -0 "$QPID" 2>/dev/null; then break; fi
    sleep 0.25
done
if kill -0 "$QPID" 2>/dev/null; then
    kill "$QPID" 2>/dev/null || true
fi
set +e
wait "$QPID" 2>/dev/null
set -e

cp -f "$SHOT_TMP/live-lock.png" "$OUT/qemu-live-lock.png" 2>/dev/null || true
cp -f "$SHOT_TMP/live-home.png" "$OUT/qemu-live-home.png" 2>/dev/null || true
cp -f "$SHOT_TMP/live-calculator.png" "$OUT/qemu-live-calculator.png" 2>/dev/null || true
cp -f "$SHOT_TMP/live-calculator-7.png" "$OUT/qemu-live-calculator-7.png" 2>/dev/null || true
rm -rf "$SHOT_TMP"

if [ "$SHOT_RC" != 0 ] || [ ! -s "$OUT/qemu-live-lock.png" ] || [ ! -s "$OUT/qemu-live-home.png" ]; then
    echo "[os-smoke] FAIL: live QEMU screendump capture failed (rc=$SHOT_RC)"
    echo "----- live log (tail) -----"
    tail -n 80 "$LOG2" || true
    echo "---------------------------"
    FAIL=1
else
    echo "[os-smoke] PASS: captured live QEMU framebuffer screenshots"
    ls -lh "$OUT/qemu-live-lock.png" "$OUT/qemu-live-home.png"
    if [ ! -s "$OUT/qemu-live-calculator.png" ]; then
        echo "[os-smoke] FAIL: Calculator click screenshot missing"
        FAIL=1
    elif cmp -s "$OUT/qemu-live-home.png" "$OUT/qemu-live-calculator.png"; then
        echo "[os-smoke] FAIL: clicking Calculator icon did not change the screen"
        FAIL=1
    else
        echo "[os-smoke] PASS: pointer click opened Calculator in live guest"
    fi
    if [ ! -s "$OUT/qemu-live-calculator-7.png" ]; then
        echo "[os-smoke] FAIL: Calculator key click screenshot missing"
        FAIL=1
    elif cmp -s "$OUT/qemu-live-calculator.png" "$OUT/qemu-live-calculator-7.png"; then
        echo "[os-smoke] FAIL: clicking Calculator key did not change the display"
        FAIL=1
    else
        echo "[os-smoke] PASS: Calculator key click updated the display in live guest"
    fi
fi
echo "----- live log tail -----"
tail -n 20 "$LOG2" || true
echo "-------------------------"

if [ "$FAIL" != 0 ]; then
    echo "[os-smoke] Fable OS QEMU smoke test FAILED" >&2
    exit 1
fi
echo "[os-smoke] Fable OS QEMU smoke test PASSED (selftest + live UI + unlock + screenshots)"
