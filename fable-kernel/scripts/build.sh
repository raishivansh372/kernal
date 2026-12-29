#!/usr/bin/env bash
# Fable Kernel — reproducible build script (Linux 7.3 LTS, arm64/QEMU)
# Downloads sources into fable-kernel/.cache, builds Image + initramfs into build/out.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CACHE="${FABLE_CACHE:-$ROOT/.cache}"
BUILD="${FABLE_BUILD:-$ROOT/build}"
OUT="$BUILD/out"
SRC="$BUILD/linux"
LINUX_VER="7.3"
TARBALL="$CACHE/linux-${LINUX_VER}.tar.xz"
LINUX_URL="https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-${LINUX_VER}.tar.xz"
LINUX_SHA256="87363c24f10e06321eb362765521094e94471f6bff8bce2d6b3e40f39f004953"
ALPINE_VER="3.25.1"
ALPINE_TAR="$CACHE/alpine-minirootfs-${ALPINE_VER}-aarch64.tar.gz"
ALPINE_URL="https://dl-cdn.alpinelinux.org/alpine/v3.25/releases/aarch64/alpine-minirootfs-${ALPINE_VER}-aarch64.tar.gz"
CROSS="${CROSS_COMPILE:-aarch64-linux-gnu-}"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

mkdir -p "$CACHE" "$OUT"

echo "[fable] $(date -u +%FT%TZ) build starting (linux ${LINUX_VER} LTS, arm64, jobs=$JOBS)"

# ---------- 1. Fetch sources ----------
fetch() {
    local url="$1" dest="$2"
    if [ ! -s "$dest" ]; then
        echo "[fable] downloading $(basename "$dest") ..."
        curl -fL --retry 3 --retry-delay 2 -o "$dest.part" "$url"
        mv "$dest.part" "$dest"
    else
        echo "[fable] using cached $(basename "$dest")"
    fi
}

fetch "$LINUX_URL" "$TARBALL"
if [ -n "${FABLE_SKIP_SHA_CHECK:-}" ]; then
    echo "[fable] sha256 check skipped (FABLE_SKIP_SHA_CHECK set)"
else
    echo "${LINUX_SHA256}  ${TARBALL}" | sha256sum -c -
fi
fetch "$ALPINE_URL" "$ALPINE_TAR"

# ---------- 2. Extract + brand kernel ----------
rm -rf "$SRC"
echo "[fable] extracting linux-${LINUX_VER}.tar.xz ..."
tar -xJf "$TARBALL" -C "$BUILD"
mv "$BUILD/linux-${LINUX_VER}" "$SRC"
python3 "$ROOT/scripts/apply_fable.py" "$SRC"

# ---------- 3. Configure (arm64 defconfig + Fable fragment) ----------
export ARCH=arm64
export CROSS_COMPILE="$CROSS"
if command -v ccache >/dev/null 2>&1 && [ -z "${CC:-}" ]; then
    export CC="ccache ${CROSS}gcc"
    echo "[fable] using ccache for kernel compilation"
fi
pushd "$SRC" >/dev/null
make -s defconfig
scripts/kconfig/merge_config.sh -m .config "$ROOT/configs/fable.fragment" >/dev/null
make -s olddefconfig
echo "[fable] config summary:"
grep -E '^CONFIG_(LOCALVERSION|HZ|PREEMPT|ZRAM|DRM_VIRTIO_GPU|FRAMEBUFFER_CONSOLE|VIRTIO_GPU|SCHED_AUTOGROUP)=' .config | sed 's/^/    /' || true

# ---------- 4. Build kernel Image ----------
echo "[fable] compiling kernel (-j${JOBS}) ..."
make -s -j"${JOBS}" Image

cp arch/arm64/boot/Image "$OUT/Image"
cp .config "$OUT/config-7.3-fable"
cp System.map "$OUT/System.map-7.3-fable"
popd >/dev/null

# ---------- 5. Build initramfs (Alpine minirootfs base + Fable init) ----------
IR="$BUILD/initramfs-root"
rm -rf "$IR"
mkdir -p "$IR"
tar -xzf "$ALPINE_TAR" -C "$IR"
mkdir -p "$IR/dev" "$IR/proc" "$IR/sys" "$IR/tmp" "$IR/run" "$IR/root" "$IR/etc/fable" "$IR/usr/bin"
rm -f "$IR/init"
cp -f "$ROOT/initramfs/init" "$IR/init"
chmod 755 "$IR/init"
cp -f "$ROOT/initramfs/etc/fable/guard.sh" "$IR/etc/fable/guard.sh"
chmod 644 "$IR/etc/fable/guard.sh"

echo "[fable] compiling fablesplash (static aarch64) ..."
"${CROSS}gcc" -O2 -std=gnu11 -static -Wall -Wextra -o "$IR/usr/bin/fablesplash" \
    "$ROOT/splash/fablesplash.c" -lm
chmod 755 "$IR/usr/bin/fablesplash"

echo "[fable] packing initramfs.cpio.gz ..."
(cd "$IR" && find . -print0 | cpio --null -o --format=newc 2>/dev/null | gzip -9) > "$OUT/initramfs.cpio.gz"

# ---------- 6. Package helpers / checksums ----------
cp -f "$ROOT/scripts/run-qemu.sh" "$OUT/run-fable-qemu.sh"
chmod 755 "$OUT/run-fable-qemu.sh"

(
    cd "$OUT"
    tar -czf fable-qemu-arm64.tar.gz Image initramfs.cpio.gz run-fable-qemu.sh config-7.3-fable
    sha256sum Image initramfs.cpio.gz fable-qemu-arm64.tar.gz run-fable-qemu.sh > SHA256SUMS
)

echo "[fable] $(date -u +%FT%TZ) build complete:"
ls -lh "$OUT" | sed 's/^/    /'
