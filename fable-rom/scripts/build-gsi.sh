#!/usr/bin/env bash
# Build a flashable FableOS GSI system image from an AndyYan LineageOS GSI base.
# Injects Fable Home as a privileged system launcher and replaces the boot animation.
#
# The LineageOS GSI system image is an ext4 filesystem with the Android-only
# 'shared_blocks' feature, so a normal Linux kernel refuses to mount it
# read-write. We modify it with e2fsprogs' debugfs instead (no root / loop
# mount required) and keep the filesystem size unchanged.
#
# Usage: build-gsi.sh <base.img.xz|base.img> <FableHome.apk> <bootanimation.zip> <out.img.xz> [label]
set -euo pipefail

BASE="${1:?base GSI image required}"
APK="${2:?FableHome.apk required}"
BOOTANIM="${3:?bootanimation.zip required}"
OUT="${4:?output .img.xz required}"
LABEL="${5:-FableOS}"

[ -s "$BASE" ] || { echo "[gsi] base image not found: $BASE" >&2; exit 1; }
[ -s "$APK" ] || { echo "[gsi] APK not found: $APK" >&2; exit 1; }
[ -s "$BOOTANIM" ] || { echo "[gsi] bootanimation not found: $BOOTANIM" >&2; exit 1; }

for tool in debugfs e2fsck dumpe2fs xz; do
    command -v "$tool" >/dev/null 2>&1 || { echo "[gsi] missing required tool: $tool" >&2; exit 1; }
done

APK_ABS="$(cd "$(dirname "$APK")" && pwd)/$(basename "$APK")"
BOOT_ABS="$(cd "$(dirname "$BOOTANIM")" && pwd)/$(basename "$BOOTANIM")"

WORK="$(mktemp -d)"
cleanup() { rm -rf "$WORK"; }
trap cleanup EXIT

IMG="$WORK/system.img"
echo "[gsi] ($LABEL) unpacking $BASE"
case "$BASE" in
    *.xz) xz -dc "$BASE" > "$IMG" ;;
    *) cp -f "$BASE" "$IMG" ;;
esac

# Android sparse image -> raw ext4
magic="$(head -c 4 "$IMG" | od -An -tx1 | tr -d ' \n')"
if [ "$magic" = "3aff26ed" ]; then
    echo "[gsi] ($LABEL) sparse image detected, converting with simg2img"
    if ! command -v simg2img >/dev/null 2>&1; then
        echo "[gsi] simg2img not found (install android-sdk-libsparse-utils)" >&2
        exit 1
    fi
    simg2img "$IMG" "$WORK/raw.img"
    rm -f "$IMG"
    mv "$WORK/raw.img" "$IMG"
fi

# Inspect the ext4 filesystem
BLOCK_COUNT="$(dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Block count:/{gsub(/ /,"",$2);print $2}')"
FREE_BLOCKS="$(dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Free blocks:/{gsub(/ /,"",$2);print $2}')"
BLOCK_SIZE="$(dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Block size:/{gsub(/ /,"",$2);print $2}')"
FEATURES="$(dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Filesystem features:/{print $2}' | tr -d '\n' || true)"
FSSTATE="$(dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Filesystem state:/{print $2}' | tr -d '\n' || true)"
FREE_MB=$(( ${FREE_BLOCKS:-0} * ${BLOCK_SIZE:-4096} / 1048576 ))
echo "[gsi] ($LABEL) image: $(( ${BLOCK_COUNT:-0} * ${BLOCK_SIZE:-4096} / 1048576 )) MB, free: ${FREE_MB} MB"
echo "[gsi] ($LABEL) state: ${FSSTATE:-?} features: ${FEATURES:-?}"
if [ "$FREE_MB" -lt 8 ]; then
    echo "[gsi] ($LABEL) not enough free space in image (${FREE_MB} MB)" >&2
    exit 1
fi

DBG() {
    local cmd="$1"
    local out
    out="$(debugfs -w -R "$cmd" "$IMG" 2>&1)" || true
    if printf '%s\n' "$out" | grep -qE 'File not found|No such file|already exists|Could not allocate|Bad magic|Filesystem not open|Failed|Operation not permitted|Permission denied|error reading|Invalid|not a directory|Unknown request'; then
        echo "[gsi] ($LABEL) debugfs failed: $cmd" >&2
        printf '%s\n' "$out" >&2
        exit 1
    fi
}

HAS_DIR() {
    debugfs -R "stat $1" "$IMG" 2>/dev/null | grep -q 'Type: directory'
}

HAS_FILE() {
    debugfs -R "stat $1" "$IMG" 2>/dev/null | grep -q 'Type: regular'
}

echo "[gsi] ($LABEL) image root:"
debugfs -R "ls -l /" "$IMG" 2>/dev/null | head -40 || true

ROOT=""
if HAS_DIR /system/priv-app; then
    ROOT="/system"
elif HAS_DIR /priv-app; then
    ROOT=""
else
    echo "[gsi] ($LABEL) could not locate priv-app inside image" >&2
    exit 1
fi
echo "[gsi] ($LABEL) system root: ${ROOT:-/}"

SYSTEM_CTX="u:object_r:system_file:s0"

# 1) Fable Home as a privileged launcher
echo "[gsi] ($LABEL) installing Fable Home"
PRIV="$ROOT/priv-app/FableHome"
DBG "mkdir $PRIV"
DBG "write $APK_ABS $PRIV/FableHome.apk"
DBG "sif $PRIV mode 040755"
DBG "sif $PRIV uid 0"
DBG "sif $PRIV gid 0"
DBG "ea_set $PRIV security.selinux $SYSTEM_CTX"
DBG "sif $PRIV/FableHome.apk mode 0100644"
DBG "sif $PRIV/FableHome.apk uid 0"
DBG "sif $PRIV/FableHome.apk gid 0"
DBG "ea_set $PRIV/FableHome.apk security.selinux $SYSTEM_CTX"
echo "[gsi] ($LABEL) Fable Home installed at $PRIV/FableHome.apk"

# 2) Replace boot animation wherever the GSI keeps it
echo "[gsi] ($LABEL) installing boot animation"
BOOT_TARGETS=()
if HAS_FILE "$ROOT/media/bootanimation.zip"; then
    BOOT_TARGETS+=("$ROOT/media/bootanimation.zip")
fi
if HAS_FILE "$ROOT/product/media/bootanimation.zip"; then
    BOOT_TARGETS+=("$ROOT/product/media/bootanimation.zip")
fi
if [ "${#BOOT_TARGETS[@]}" -eq 0 ]; then
    MEDIA="$ROOT/media"
    HAS_DIR "$MEDIA" || DBG "mkdir $MEDIA"
    BOOT_TARGETS+=("$MEDIA/bootanimation.zip")
fi
for target in "${BOOT_TARGETS[@]}"; do
    # rm + write gives us a clean inode for the new animation.
    DBG "rm $target"
    DBG "write $BOOT_ABS $target"
    DBG "sif $target mode 0100644"
    DBG "sif $target uid 0"
    DBG "sif $target gid 0"
    DBG "ea_set $target security.selinux $SYSTEM_CTX"
    echo "[gsi] ($LABEL) boot animation -> $target"
done

# 3) Check the filesystem is still clean
echo "[gsi] ($LABEL) checking filesystem"
E2OUT="$WORK/e2fsck.log"
set +e
e2fsck -f -y "$IMG" > "$E2OUT" 2>&1
E2RC=$?
set -e
tail -n 20 "$E2OUT" || true
if [ "$E2RC" -gt 1 ]; then
    echo "[gsi] ($LABEL) e2fsck reported uncorrected errors (rc=$E2RC)" >&2
    exit 1
fi

mkdir -p "$(dirname "$OUT")"
echo "[gsi] ($LABEL) compressing -> $OUT"
xz -T0 -5 -c "$IMG" > "$OUT"
xz -t "$OUT"
echo "[gsi] ($LABEL) done: $OUT ($(du -h "$OUT" | cut -f1))"
