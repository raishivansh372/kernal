#!/usr/bin/env bash
# Fable OS — reproducible build script
#   1. builds the host FableUI renderer (with zlib PNG output) and renders screenshots
#   2. cross-compiles fableui as a static aarch64 binary
#   3. assembles an Alpine 3.25.1 minirootfs + Fable init + fableui + DejaVu fonts
#   4. packs fable-os.cpio.gz, pairs it with the Fable Kernel Image and packages a QEMU bundle
#
# Env overrides:
#   FABLE_FONT_REGULAR / FABLE_FONT_BOLD   font paths
#   FABLE_IMAGE_SRC                        local kernel Image to use
#   FABLE_KERNEL_IMAGE_URL                 where to fetch Image if not local
#   HOST_CC, CROSS_COMPILE, JOBS
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
CACHE="${FABLE_CACHE:-$ROOT/.cache}"
BUILD="${FABLE_BUILD:-$ROOT/build}"
OUT="$BUILD/out"
UI="$ROOT/ui"
ALPINE_VER="3.25.1"
ALPINE_TAR="$CACHE/alpine-minirootfs-${ALPINE_VER}-aarch64.tar.gz"
ALPINE_URL="https://dl-cdn.alpinelinux.org/alpine/v3.25/releases/aarch64/alpine-minirootfs-${ALPINE_VER}-aarch64.tar.gz"
KERNEL_URL="${FABLE_KERNEL_IMAGE_URL:-https://github.com/raishivansh372/kernal/releases/download/fable-v1.0-qemu/Image}"
CROSS="${CROSS_COMPILE:-aarch64-linux-gnu-}"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"
HOST_CC="${HOST_CC:-clang}"
command -v "$HOST_CC" >/dev/null 2>&1 || HOST_CC=cc

mkdir -p "$CACHE" "$BUILD" "$OUT"

echo "[fable-os] $(date -u +%FT%TZ) build starting"

# ---------- fonts ----------
find_font() {
    local p
    for p in "$@"; do
        if [ -f "$p" ]; then echo "$p"; return 0; fi
    done
    return 1
}
FONT_REG="${FABLE_FONT_REGULAR:-$(find_font \
    /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
    /usr/share/fonts/TTF/DejaVuSans.ttf \
    /usr/share/fonts/dejavu/DejaVuSans.ttf \
    /data/data/com.termux/files/usr/share/fonts/TTF/DejaVuSans.ttf || true)}"
FONT_BOLD="${FABLE_FONT_BOLD:-$(find_font \
    /usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf \
    /usr/share/fonts/TTF/DejaVuSans-Bold.ttf \
    /usr/share/fonts/dejavu/DejaVuSans-Bold.ttf \
    /data/data/com.termux/files/usr/share/fonts/TTF/DejaVuSans-Bold.ttf || true)}"
[ -f "$FONT_REG" ] || { echo "[fable-os] ERROR: DejaVuSans.ttf not found (set FABLE_FONT_REGULAR)" >&2; exit 1; }
[ -f "$FONT_BOLD" ] || { echo "[fable-os] ERROR: DejaVuSans-Bold.ttf not found (set FABLE_FONT_BOLD)" >&2; exit 1; }
echo "[fable-os] fonts: $FONT_REG | $FONT_BOLD"

# ---------- 1. Host renderer + screenshots ----------
echo "[fable-os] building host renderer ($HOST_CC) ..."
"$HOST_CC" -O2 -std=gnu11 -DFABLE_HOST -DFABLE_HAVE_ZLIB -I"$UI" \
    "$UI"/*.c -lm -lz -o "$BUILD/fableui-host"

echo "[fable-os] host selftest ..."
"$BUILD/fableui-host" --selftest --font-regular "$FONT_REG" --font-bold "$FONT_BOLD" \
    > "$BUILD/host-selftest.log"
cat "$BUILD/host-selftest.log"

echo "[fable-os] rendering UI screenshots ..."
mkdir -p "$ROOT/screenshots"
"$BUILD/fableui-host" --render "$ROOT/screenshots" \
    --font-regular "$FONT_REG" --font-bold "$FONT_BOLD" \
    > "$BUILD/render.log"
tail -n 2 "$BUILD/render.log"

# ---------- 2. Cross-compile static guest binary ----------
if ! command -v "${CROSS}gcc" >/dev/null 2>&1; then
    echo "[fable-os] ERROR: ${CROSS}gcc not found (needed for aarch64 static guest binary)" >&2
    exit 1
fi
echo "[fable-os] cross-compiling fableui (static aarch64) ..."
"${CROSS}gcc" -O2 -std=gnu11 -static -s \
    -I"$UI" "$UI"/*.c -lm -o "$BUILD/fableui"
file "$BUILD/fableui" || true
ls -lh "$BUILD/fableui"

# ---------- 3. Fetch Alpine minirootfs ----------
fetch() {
    local url="$1" dest="$2"
    if [ ! -s "$dest" ]; then
        echo "[fable-os] downloading $(basename "$dest") ..."
        curl -fL --retry 3 --retry-delay 2 -o "$dest.part" "$url"
        mv "$dest.part" "$dest"
    else
        echo "[fable-os] using cached $(basename "$dest")"
    fi
}
fetch "$ALPINE_URL" "$ALPINE_TAR"

# ---------- 4. Assemble rootfs ----------
IR="$BUILD/rootfs"
echo "[fable-os] assembling Fable OS rootfs ..."
rm -rf "$IR"
mkdir -p "$IR"
tar -xzf "$ALPINE_TAR" -C "$IR"
mkdir -p "$IR/dev" "$IR/proc" "$IR/sys" "$IR/tmp" "$IR/run" "$IR/root" \
         "$IR/etc/fable" "$IR/usr/bin" "$IR/usr/share/fonts/fable" "$IR/var/log"
chmod 1777 "$IR/tmp"
rm -f "$IR/init"
cp -f "$ROOT/rootfs/init" "$IR/init"
cp -f "$ROOT/rootfs/etc/profile" "$IR/etc/profile"
cp -f "$ROOT/rootfs/etc/os-release" "$IR/etc/os-release"
cp -f "$ROOT/rootfs/etc/motd" "$IR/etc/motd"
cp -f "$ROOT/rootfs/etc/fable/guard.sh" "$IR/etc/fable/guard.sh"
cp -f "$BUILD/fableui" "$IR/usr/bin/fableui"
cp -f "$FONT_REG" "$IR/usr/share/fonts/fable/DejaVuSans.ttf"
cp -f "$FONT_BOLD" "$IR/usr/share/fonts/fable/DejaVuSans-Bold.ttf"
chmod 755 "$IR/init" "$IR/usr/bin/fableui"
chmod 644 "$IR/etc/profile" "$IR/etc/os-release" "$IR/etc/motd" "$IR/etc/fable/guard.sh" \
          "$IR/usr/share/fonts/fable/DejaVuSans.ttf" "$IR/usr/share/fonts/fable/DejaVuSans-Bold.ttf"
# root shell welcome
cat > "$IR/root/.profile" <<'EOF'
# Fable OS root profile
[ -f /etc/profile ] && . /etc/profile
EOF
chmod 644 "$IR/root/.profile"

echo "[fable-os] packing fable-os.cpio.gz ..."
(cd "$IR" && find . -print0 | cpio --null -o --format=newc 2>/dev/null | gzip -9) > "$OUT/fable-os.cpio.gz"
ls -lh "$OUT/fable-os.cpio.gz"

# ---------- 5. Kernel Image ----------
if [ -n "${FABLE_IMAGE_SRC:-}" ] && [ -f "$FABLE_IMAGE_SRC" ]; then
    echo "[fable-os] using kernel Image from FABLE_IMAGE_SRC=$FABLE_IMAGE_SRC"
    cp -f "$FABLE_IMAGE_SRC" "$BUILD/Image"
elif [ -f "$REPO/fable-kernel/build/out/Image" ]; then
    echo "[fable-os] using locally built kernel Image (fable-kernel/build/out/Image)"
    cp -f "$REPO/fable-kernel/build/out/Image" "$BUILD/Image"
elif [ -s "$CACHE/Image" ]; then
    echo "[fable-os] using cached kernel Image ($CACHE/Image)"
    cp -f "$CACHE/Image" "$BUILD/Image"
else
    echo "[fable-os] downloading Fable Kernel release Image ..."
    curl -fL --retry 3 --retry-delay 2 -o "$CACHE/Image.part" "$KERNEL_URL"
    mv "$CACHE/Image.part" "$CACHE/Image"
    cp -f "$CACHE/Image" "$BUILD/Image"
fi
cp -f "$BUILD/Image" "$OUT/Image"

# ---------- 6. Package QEMU bundle + checksums ----------
cp -f "$ROOT/scripts/run-fable-os.sh" "$OUT/run-fable-os.sh"
chmod 755 "$OUT/run-fable-os.sh"
rm -rf "$OUT/screenshots"
mkdir -p "$OUT/screenshots"
cp -f "$ROOT/screenshots/"*.png "$OUT/screenshots/"

(
    cd "$OUT"
    tar -czf fable-os-arm64.tar.gz Image fable-os.cpio.gz run-fable-os.sh
    sha256sum Image fable-os.cpio.gz fable-os-arm64.tar.gz run-fable-os.sh > SHA256SUMS
)

echo "[fable-os] $(date -u +%FT%TZ) build complete:"
ls -lh "$OUT" | sed 's/^/    /'
