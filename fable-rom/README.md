# FableOS Phone — iOS-style ROM for Redmi 8 (`olive`)

FableOS Phone turns a **Redmi 8 (olive, arm64)** into an iPhone-like Android:
- **Fable Home** — hand-written iOS-style launcher (plain Android Views + XML, Kotlin, no heavy deps)
  - status bar (clock, signal/wifi, battery), home icon grid, dock, page dots
  - **App Library** page (all apps, iOS style)
  - **Search** pill with live app search
  - **Control Center** (swipe down / tap top-right): Wi-Fi, Bluetooth, Airplane, Flashlight,
    brightness + volume sliders, Dark Mode, wallpaper cycler, Settings
  - 4 procedural iOS-26-style wallpapers, 16 custom vector app icons + rounded icon mask for the rest
- **GSI-based ROM** — LineageOS 18.1 arm64 A/B GSI (Android 11) + FableOS overlay
  - choose **GApps** base (`arm64_bgS`) for Play Store
  - or **vanilla** base (`arm64_bvS`) for no-Google / microG setups
- **Fable boot animation** (720×1520 @ 30fps) generated in CI
- **vbmeta.img** with verified-boot verification disabled, ready for Redmi 8

Everything is built and published automatically by GitHub Actions
(`.github/workflows/fable-rom.yml` → release tag **`fableos-phone-v1.0`**).

---

## ⚠️ Read first — Redmi 8 facts

| Item | Value |
|---|---|
| Device | Xiaomi Redmi 8 (`olive`) |
| SoC | Snapdragon 439 (msm8937) |
| Current OS on this phone | MIUI 12.5 / Android 10 (rooted? **no**, bootloader **locked**) |
| Treble | Yes, arm64 A/B (GSI `arm64_*S` required) |
| Unlock needed | **Yes** — Mi Unlock wipes all data and can take 168h after binding |

You **cannot** flash any ROM while the bootloader is locked. Unlock first
(Mi Unlock / XiaoMiTool V2), otherwise you can still install **`FableHome.apk`**
as a normal app on stock MIUI to try the iOS look — no root or unlock required.

---

## Option A — Try instantly (no unlock): install `FableHome.apk`

1. Download `FableHome.apk` from the release.
2. Install on the phone (allow "Install unknown apps").
3. Press Home → **Fable Home** → **Always**.
4. Tap top-right status area (or swipe down there) for Control Center.

Works on stock MIUI (Android 10) and any custom ROM. No Google libraries inside,
so it is fully compatible with microG and degoogled setups.

---

## Option B — Full FableOS ROM (needs unlocked bootloader + TWRP)

### What you need (PC with adb/fastboot, or another Android with Termux + adb)

1. **TWRP for olive** — e.g. `twrp-3.4.0-1-olive.img` from https://twrp.me/xiaomi/xiaomiredmi8.html
2. **Base GSI** (choose one):
   - GApps (Play Store): `lineage-18.1-20240121-UNOFFICIAL-arm64_bgS.img.xz`
   - Vanilla (for microG / no Google): `lineage-18.1-20240121-UNOFFICIAL-arm64_bvS.img.xz`
   - From: https://sourceforge.net/projects/andyyan-gsi/files/lineage-18.x/
   - Decompress: `xz -d lineage-18.1-....img.xz` → `system.img`
3. **FableOS release files**: `fableos-overlay.zip`, `vbmeta.img`

> Redmi 8 (`olive`) is A-only partition-wise, but it is a **system-as-root**
> device launched with Android 9. For AndyYan GSIs that means you must use the
> **`arm64_b*` (AB / system-as-root)** image — `arm64_bgS` or `arm64_bvS` —
> **not** the `arm64_agS` / `arm64_avS` (legacy system-as-system) images.
> (`b` = AB/system-as-root, `g` = GApps, `v` = vanilla, `S` = built-in PHH Superuser.)

### Steps (data will be erased!)

```sh
# 0) Backup photos/contacts first. Charge > 60%.
# 1) Unlock bootloader (Mi Unlock) — wait 168h if needed, wipes data.

# 2) Flash TWRP + disabled-verity vbmeta
fastboot flash recovery twrp.img
fastboot --disable-verity --disable-verification flash vbmeta vbmeta.img
fastboot reboot recovery
```

On the phone (TWRP):
1. **Wipe → Format Data** → type `yes`
2. **Wipe → Advanced Wipe** → System, Data, Cache, Dalvik
3. Copy `system.img` (decompressed GSI) and `fableos-overlay.zip` to internal storage / SD card
4. **Install → Install Image** → select `system.img` → **System Image**
5. **Install → Install Zip** → `fableos-overlay.zip`
6. **Reboot → System**
7. First boot: 5–10 minutes. Then Android setup appears.

### What the overlay zip does

- mounts `/system` (auto-detects SAR layout `/system` vs `/system/system`)
- copies `FableHome.apk` to `priv-app/FableHome/` with 0644 perms + system_file context
- renames stock launchers (`Launcher*`, `Trebuchet*`, `QuickStep*`) to `.apk.bak` so Fable Home is default HOME
- installs `bootanimation.zip` to `/system/media/bootanimation.zip`

### Controls after boot

| Action | Gesture |
|---|---|
| Unlock / apps | normal Android |
| Home | press Home / swipe up home |
| App Library | swipe left on home |
| Search | tap Search pill |
| Control Center | tap top-right status area or swipe down there |
| App info / uninstall | long-press an app icon |

### GApps vs microG

- **GApps base (`bgS`)**: Play Store + Google Play services baked in by the GSI (nothing extra to flash).
- **Vanilla base (`bvS`)**: no Google. Install **microG** (`GmsCore`, `FakeStore`, `GsfProxy` from
  https://microg.org/download) + Aurora Store/F-Droid if you need Play apps.
  Note: LineageOS vanilla has no signature spoofing, so microG needs a spoofing-patched ROM or
  `sigspoof` module for full Play Services emulation; basic microG location/push still works.

---

## Troubleshooting

- **Bootloop / "OS not installed" in TWRP**: wrong GSI type or data not formatted. Redmi 8 needs **arm64_bgS** / **arm64_bvS** (AB / system-as-root) and a format-data wipe of /data.
- **Fable Home not default**: TWRP → Mount → System, then re-flash `fableos-overlay.zip`, or Settings → Apps → Default apps → Home → Fable Home.
- **No Play Store**: you flashed the vanilla GSI; use `bgS` or install microG/Play Store.
- **Brightness slider needs permission**: tap slider → allow "Modify system settings" for Fable Home.
- **Flashlight**: first use asks for Camera permission (required by Android for torch).

---

## Repo layout

```
FableHome/                     Android launcher app (Kotlin, plain Views/XML, no deps)
  app/src/main/java/com/fable/home/
    HomeActivity.kt            launcher + control center + status bar
    SearchActivity.kt          search overlay
    AppsRepository.kt          installed apps + iOS app roles (phone/sms/browser/...)
    IconFactory.kt             custom vector icons + rounded squircle mask
    WallpaperView.kt           iOS-style layered gradient wallpapers
    HomePager.kt               swipeable pages with snap
    ControlCenterView.kt, CircleTileView.kt, FableSliderView.kt, SmallTileView.kt
fable-rom/
  scripts/make-bootanimation.py  generates 720x1520 bootanimation.zip (Pillow)
  scripts/build-overlay.sh       builds TWRP flashable overlay zip
  scripts/report_failure.sh      posts failed CI logs as a readable issue
.github/workflows/fable-rom.yml  builds APK + overlay, publishes "fableos-phone-v1.0" release
```
