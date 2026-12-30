#!/usr/bin/env bash
# Build a flashable FableOS GSI system image from an AndyYan LineageOS GSI base.
# Injects Fable Home as a privileged system launcher, disables the stock launcher,
# replaces the boot animation and adds FableOS build props.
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

if [ "$(id -u)" -eq 0 ]; then SUDO=""; else SUDO="sudo"; fi

WORK="$(mktemp -d)"
MNT="$WORK/mnt"
cleanup() {
    if [ -n "${MNT:-}" ] && mountpoint -q "$MNT" 2>/dev/null; then
        $SUDO umount "$MNT" 2>/dev/null || true
    fi
    rm -rf "$WORK"
}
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

# Inspect the ext4 filesystem before modifying it.
BLOCK_COUNT="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Block count:/{gsub(/ /,"",$2);print $2}')"
FREE_BLOCKS="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Free blocks:/{gsub(/ /,"",$2);print $2}')"
BLOCK_SIZE="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Block size:/{gsub(/ /,"",$2);print $2}')"
FEATURES="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Filesystem features:/{print $2}' | tr -d '\n' || true)"
FSSTATE="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Filesystem state:/{print $2}' | tr -d '\n' || true)"
FREE_MB=$(( ${FREE_BLOCKS:-0} * ${BLOCK_SIZE:-4096} / 1048576 ))
echo "[gsi] ($LABEL) image: $(( ${BLOCK_COUNT:-0} * ${BLOCK_SIZE:-4096} / 1048576 )) MB, free: ${FREE_MB} MB"
echo "[gsi] ($LABEL) state: ${FSSTATE:-?} features: ${FEATURES:-?}"

# Android sparse ext4 GSIs often carry the 'shared_blocks' RO_COMPAT feature.
# Linux refuses to mount such a filesystem read-write unless blocks are unshared.
if echo "$FEATURES" | grep -q "shared_blocks"; then
    echo "[gsi] ($LABEL) shared_blocks feature detected; unsharing blocks"
    if ! $SUDO e2fsck -fy -E unshare_blocks "$IMG" >/dev/null 2>&1; then
        echo "[gsi] ($LABEL) unshare_blocks needs more space; growing image by 512 MB"
        truncate -s +512M "$IMG"
        $SUDO e2fsck -fy "$IMG" >/dev/null 2>&1 || true
        $SUDO resize2fs "$IMG" || true
        $SUDO e2fsck -fy -E unshare_blocks "$IMG" >/dev/null 2>&1 || {
            echo "[gsi] ($LABEL) unshare_blocks failed even after growing" >&2
            exit 1
        }
    fi
    echo "[gsi] ($LABEL) unshare_blocks done"
fi

# Repair any superblock/state issues left over from image conversion.
$SUDO e2fsck -fy "$IMG" >/dev/null 2>&1 || true

# Keep a little headroom for the injected launcher + boot animation.
FREE_BLOCKS="$($SUDO dumpe2fs -h "$IMG" 2>/dev/null | awk -F: '/^Free blocks:/{gsub(/ /,"",$2);print $2}')"
FREE_MB=$(( ${FREE_BLOCKS:-0} * ${BLOCK_SIZE:-4096} / 1048576 ))
if [ "$FREE_MB" -lt 8 ]; then
    echo "[gsi] ($LABEL) low free space (${FREE_MB} MB), growing image by 64 MB"
    truncate -s +64M "$IMG"
    $SUDO e2fsck -fy "$IMG" >/dev/null 2>&1 || true
    $SUDO resize2fs "$IMG" || true
fi

$SUDO mkdir -p "$MNT"
if ! $SUDO mount -o loop,rw "$IMG" "$MNT" 2>"$WORK/mount.err"; then
    echo "[gsi] ($LABEL) mount failed:" >&2
    cat "$WORK/mount.err" >&2
    echo "[gsi] ($LABEL) mount diagnostics:" >&2
    $SUDO dumpe2fs -h "$IMG" 2>&1 | grep -iE "features|state|block size|block count|free blocks" >&2 || true
    $SUDO dmesg 2>/dev/null | tail -n 15 >&2 || true
    exit 1
fi
echo "[gsi] ($LABEL) mounted at $MNT"

# Locate system root inside the image (usually /system or image root for SAR)
ROOT=""
if [ -d "$MNT/system/priv-app" ]; then
    ROOT="$MNT/system"
elif [ -d "$MNT/priv-app" ]; then
    ROOT="$MNT"
else
    PRIV="$(find "$MNT" -maxdepth 4 -type d -name priv-app | head -n 1 || true)"
    if [ -n "$PRIV" ]; then ROOT="$(dirname "$PRIV")"; fi
fi
if [ -z "$ROOT" ] || [ ! -d "$ROOT/priv-app" ]; then
    echo "[gsi] ($LABEL) could not locate priv-app inside image" >&2
    ls -la "$MNT" >&2 || true
    exit 1
fi
echo "[gsi] ($LABEL) system root: ${ROOT#$MNT}"

set_context() {
    local target="$1"
    if command -v setfattr >/dev/null 2>&1; then
        $SUDO setfattr -n security.selinux -v "u:object_r:system_file:s0" "$target" 2>/dev/null || true
    fi
}

# 1) Fable Home as privileged launcher
echo "[gsi] ($LABEL) installing Fable Home"
$SUDO mkdir -p "$ROOT/priv-app/FableHome"
$SUDO cp -f "$APK" "$ROOT/priv-app/FableHome/FableHome.apk"
$SUDO chmod 755 "$ROOT/priv-app/FableHome"
$SUDO chmod 644 "$ROOT/priv-app/FableHome/FableHome.apk"
$SUDO chown -R 0:0 "$ROOT/priv-app/FableHome" 2>/dev/null || true
set_context "$ROOT/priv-app/FableHome"
set_context "$ROOT/priv-app/FableHome/FableHome.apk"

# 2) Disable stock launchers
echo "[gsi] ($LABEL) disabling stock launchers"
while IFS= read -r -d '' dir; do
    while IFS= read -r -d '' apk; do
        lname="$(basename "$apk" | tr 'A-Z' 'a-z')"
        case "$lname" in
            *fablehome*) continue ;;
            *launcher*|*trebuchet*|*quickstep*)
                if $SUDO mv -f "$apk" "$apk.bak" 2>/dev/null; then
                    echo "[gsi] ($LABEL)   disabled ${apk#$MNT}"
                fi
                ;;
        esac
    done < <(find "$dir" -maxdepth 2 -type f -name '*.apk' -print0 2>/dev/null)
done < <(find "$MNT" -type d \( -name priv-app -o -name app \) -print0 2>/dev/null)

# 3) Boot animation
echo "[gsi] ($LABEL) installing boot animation"
$SUDO mkdir -p "$ROOT/media"
$SUDO cp -f "$BOOTANIM" "$ROOT/media/bootanimation.zip"
$SUDO chmod 644 "$ROOT/media/bootanimation.zip"
$SUDO chown 0:0 "$ROOT/media/bootanimation.zip" 2>/dev/null || true
set_context "$ROOT/media/bootanimation.zip"
while IFS= read -r -d '' anim; do
    if [ "$anim" != "$ROOT/media/bootanimation.zip" ]; then
        $SUDO cp -f "$BOOTANIM" "$anim"
        $SUDO chmod 644 "$anim"
        $SUDO chown 0:0 "$anim" 2>/dev/null || true
        set_context "$anim"
        echo "[gsi] ($LABEL)   replaced ${anim#$MNT}"
    fi
done < <(find "$MNT" -type f -name 'bootanimation.zip' -print0 2>/dev/null)

# 4) FableOS build props (do not touch fingerprint / model)
PROP="$ROOT/build.prop"
if [ -f "$PROP" ] && ! grep -q '^ro\.fableos\.version=' "$PROP"; then
    $SUDO tee -a "$PROP" >/dev/null <<'PROPS'

# FableOS Phone
ro.fableos.version=2.0
ro.fableos.build=2
PROPS
    echo "[gsi] ($LABEL) added FableOS build props"
fi

sync
$SUDO umount "$MNT"
MNT=""
echo "[gsi] ($LABEL) filesystem check"
$SUDO e2fsck -f -y "$IMG" >/dev/null 2>&1 || true

mkdir -p "$(dirname "$OUT")"
echo "[gsi] ($LABEL) compressing -> $OUT"
xz -T0 -5 -c "$IMG" > "$OUT"
xz -t "$OUT"
echo "[gsi] ($LABEL) done: $OUT ($(du -h "$OUT" | cut -f1))"
