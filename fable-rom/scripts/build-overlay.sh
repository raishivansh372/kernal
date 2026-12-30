#!/usr/bin/env bash
# Package the FableOS overlay flashable zip for TWRP/OrangeFox.
# Usage: build-overlay.sh <FableHome.apk> <bootanimation.zip> <out.zip>
set -euo pipefail

APK="${1:?apk path required}"
BOOTANIM="${2:?bootanimation path required}"
OUT="${3:?output zip required}"

[ -s "$APK" ] || { echo "APK not found: $APK" >&2; exit 1; }
[ -s "$BOOTANIM" ] || { echo "bootanimation not found: $BOOTANIM" >&2; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
META="$WORK/META-INF/com/google/android"
mkdir -p "$META"

cp -f "$APK" "$WORK/FableHome.apk"
cp -f "$BOOTANIM" "$WORK/bootanimation.zip"
chmod 644 "$WORK/FableHome.apk" "$WORK/bootanimation.zip"

cat > "$META/updater-script" <<'EOF'
# FableOS overlay — installer logic lives in update-binary (shell)
EOF

cat > "$META/update-binary" <<'EOF'
#!/sbin/sh
umask 022
OUTFD=$2
ZIPFILE=$3

ui_print() {
    if [ -n "$OUTFD" ] && [ -e "/proc/self/fd/$OUTFD" ]; then
        printf 'ui_print %s\nui_print\n' "$1" > "/proc/self/fd/$OUTFD" 2>/dev/null || echo "$1"
    else
        echo "$1"
    fi
}

ui_print "==================================="
ui_print "  FableOS Phone overlay installer"
ui_print "  iOS-style Fable Home + boot splash"
ui_print "==================================="

TMPDIR=/tmp/fableos-overlay
rm -rf "$TMPDIR"
mkdir -p "$TMPDIR"
cd "$TMPDIR" || exit 1

if ! unzip -o "$ZIPFILE" FableHome.apk bootanimation.zip -d "$TMPDIR" >/dev/null 2>&1; then
    if ! busybox unzip -o "$ZIPFILE" FableHome.apk bootanimation.zip -d "$TMPDIR" >/dev/null 2>&1; then
        ui_print "! Could not extract payload from zip"
        exit 1
    fi
fi

ui_print "Mounting system..."
mount -o rw,remount / 2>/dev/null || true
for mountpoint in /system /system_root /system_ext /product; do
    mount -o rw,remount "$mountpoint" 2>/dev/null || true
done
mount -o rw /system 2>/dev/null || true
mount -o rw /system_root 2>/dev/null || true

SYSROOT=""
for base in /system /system_root /system/system /system_root/system; do
    if [ -d "$base/priv-app" ]; then
        SYSROOT="$base"
        break
    fi
done

EXTRA_MOUNT=""
if [ -z "$SYSROOT" ]; then
    for dev in /dev/block/bootdevice/by-name/system /dev/block/by-name/system /dev/block/mmcblk0p*/by-name/system; do
        if [ -e "$dev" ]; then
            mkdir -p /tmp/fableos-sys
            if mount -t ext4 -o rw "$dev" /tmp/fableos-sys 2>/dev/null; then
                EXTRA_MOUNT=/tmp/fableos-sys
                break
            fi
        fi
    done
    for base in "$EXTRA_MOUNT" "$EXTRA_MOUNT/system"; do
        [ -n "$base" ] || continue
        if [ -d "$base/priv-app" ]; then
            SYSROOT="$base"
            break
        fi
    done
fi

if [ -z "$SYSROOT" ] || [ ! -d "$SYSROOT/priv-app" ]; then
    ui_print "! System partition not found / not mountable"
    exit 1
fi
ui_print "System root: $SYSROOT"

# 1) Preinstall Fable Home as a privileged app
ui_print "Installing Fable Home launcher..."
mkdir -p "$SYSROOT/priv-app/FableHome"
cp -f "$TMPDIR/FableHome.apk" "$SYSROOT/priv-app/FableHome/FableHome.apk" || exit 1
chmod 755 "$SYSROOT/priv-app/FableHome"
chmod 644 "$SYSROOT/priv-app/FableHome/FableHome.apk"
chown 0:0 "$SYSROOT/priv-app/FableHome" "$SYSROOT/priv-app/FableHome/FableHome.apk" 2>/dev/null || true
if command -v chcon >/dev/null 2>&1; then
    chcon u:object_r:system_file:s0 "$SYSROOT/priv-app/FableHome/FableHome.apk" 2>/dev/null || true
else
    restorecon "$SYSROOT/priv-app/FableHome/FableHome.apk" 2>/dev/null || true
fi

# 2) Disable other launchers so Fable Home is the one true HOME app
ui_print "Disabling stock launchers..."
for dir in "$SYSROOT/priv-app" "$SYSROOT/product/priv-app" "$SYSROOT/system_ext/priv-app" "$SYSROOT/app" "$SYSROOT/product/app"; do
    [ -d "$dir" ] || continue
    find "$dir" -type f -name '*.apk' 2>/dev/null | while IFS= read -r apk; do
        lname=$(basename "$apk" | tr 'A-Z' 'a-z')
        case "$lname" in
            *fablehome*) continue ;;
            *launcher*|*trebuchet*|*quickstep*)
                mv "$apk" "$apk.bak" 2>/dev/null && ui_print "  disabled: $(basename "$apk")"
                ;;
        esac
    done
done

# 3) Install Fable boot animation
ui_print "Installing Fable boot animation..."
mkdir -p "$SYSROOT/media"
cp -f "$TMPDIR/bootanimation.zip" "$SYSROOT/media/bootanimation.zip" || exit 1
chmod 644 "$SYSROOT/media/bootanimation.zip"
chown 0:0 "$SYSROOT/media/bootanimation.zip" 2>/dev/null || true
for media in "$SYSROOT/product/media" "$SYSROOT/system_ext/media"; do
    if [ -d "$media" ] && [ -f "$media/bootanimation.zip" ]; then
        cp -f "$TMPDIR/bootanimation.zip" "$media/bootanimation.zip" 2>/dev/null || true
        chmod 644 "$media/bootanimation.zip" 2>/dev/null || true
    fi
done

sync
cd /
rm -rf "$TMPDIR"
[ -n "$EXTRA_MOUNT" ] && umount "$EXTRA_MOUNT" 2>/dev/null || true

ui_print "Done! Reboot to system."
ui_print "First boot can take 5-10 minutes."
exit 0
EOF
chmod 755 "$META/update-binary"
chmod 644 "$META/updater-script"

python3 - "$WORK" "$OUT" <<'PY'
import os, stat, sys, zipfile

work, out = sys.argv[1], sys.argv[2]
os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
if os.path.exists(out):
    os.remove(out)

with zipfile.ZipFile(out, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
    for root, dirs, files in os.walk(work):
        dirs.sort()
        files.sort()
        for name in files:
            full = os.path.join(root, name)
            rel = os.path.relpath(full, work)
            info = zipfile.ZipInfo(rel)
            mode = os.stat(full).st_mode
            info.external_attr = (stat.S_IMODE(mode) | stat.S_IFREG) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            with open(full, "rb") as fh:
                zf.writestr(info, fh.read())
print("[fable-rom] overlay zip written: %s (%.2f MB)" % (out, os.path.getsize(out) / 1048576.0))
PY
