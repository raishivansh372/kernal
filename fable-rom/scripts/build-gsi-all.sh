#!/usr/bin/env bash
# Download LineageOS 18.1 GSI bases (GApps + Vanilla, arm64 AB) and build
# FableOS Phone GSI images with Fable Home baked in.
#
# Usage: build-gsi-all.sh <out_dir> [work_dir]
set -euo pipefail

OUT_DIR="${1:-gsi}"
WORK_DIR="${2:-$OUT_DIR}"
SELF_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

mkdir -p "$OUT_DIR" "$WORK_DIR"

BASE_BG_FILE="lineage-18.1-20240121-UNOFFICIAL-arm64_bgS.img.xz"
BASE_BV_FILE="lineage-18.1-20240121-UNOFFICIAL-arm64_bvS.img.xz"

fetch_base() {
    local file="$1" dest="$2"
    local urls=(
        "https://downloads.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://netix.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://altushost-swe.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://yer.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://deac-fra.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://zenlayer.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://pilotfiber.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
        "https://master.dl.sourceforge.net/project/andyyan-gsi/lineage-18.x/${file}?viasf=1"
    )
    local u sz magic
    for u in "${urls[@]}"; do
        echo "[gsi] downloading $file from $u"
        if curl -fL --retry 3 --retry-delay 5 --connect-timeout 25 -o "$dest" "$u"; then
            sz=$(stat -c%s "$dest" 2>/dev/null || echo 0)
            magic=$(head -c 6 "$dest" 2>/dev/null | od -An -tx1 | tr -d ' \n')
            echo "[gsi] downloaded size=$sz magic=$magic"
            if [ "$sz" -gt 100000000 ] && [ "$magic" = "fd377a585a00" ]; then
                return 0
            fi
        fi
        rm -f "$dest"
    done
    echo "[gsi] all mirrors failed for $file" >&2
    return 1
}

build_one() {
    local base_file="$1" base_path="$2" out_file="$3" label="$4"
    fetch_base "$base_file" "$base_path"
    bash "$SELF_DIR/build-gsi.sh" \
        "$base_path" out/FableHome.apk out/bootanimation.zip \
        "$OUT_DIR/$out_file" "$label"
    rm -f "$base_path"
}

df -h / /tmp || true

build_one "$BASE_BG_FILE" "$WORK_DIR/base-bgS.img.xz" \
    "FableOS-Phone-2.0-arm64-bgS-GApps.img.xz" "GApps"
build_one "$BASE_BV_FILE" "$WORK_DIR/base-bvS.img.xz" \
    "FableOS-Phone-2.0-arm64-bvS-Vanilla.img.xz" "Vanilla"

(cd "$OUT_DIR" && sha256sum FableOS-Phone-2.0-arm64-*.img.xz > GSI-SHA256SUMS)
ls -lh "$OUT_DIR"
df -h / || true
