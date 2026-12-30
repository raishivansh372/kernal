# FableOS Phone 2.0 — iOS-style ROM for Redmi 8 (`olive`)

FableOS Phone turns a **Redmi 8 (olive, arm64)** into an iPhone-like Android:

- **Fable Home 2.1** — hand-written iOS-style launcher (Kotlin + plain Views/XML, zero Google deps)
  - iOS status bar (time, cellular bars, Wi-Fi, battery icon), true 4×6 home grid with
    equal-height rows and centred icons/labels, page dots, glass dock, glass Search pill,
    home indicator; icon size adapts to screen width
  - hand-drawn iOS icons: Phone, Messages, Safari compass, Camera lens, Photos flower,
    Settings gears, Calendar (real date), analog Clock (real time), Calculator, Notes,
    Files, Weather, Music, App Store, Mail, Contacts, Maps + generic app icons centre-cropped
    into the iOS squircle (fallback letter tiles use iOS gradients)
  - **App Library** — category cards with 3×3 mini icon previews (Suggestions, Communication,
    Creativity, Utilities, Other) that open full category pages
  - **Spotlight-style Search** — tap the Search pill, live filtering of all installed apps
  - **Control Center 2.0** — swipe down / tap top-right: glass connectivity module with circular
    Wi-Fi / Bluetooth / Airplane / Flashlight toggles, pill brightness + volume sliders,
    Dark Mode, wallpaper cycler, Settings
  - 4 procedural iOS-style gradient wallpapers, squircle icon mask, glass surfaces
- **Prebuilt GSI ROMs** — LineageOS 18.1 arm64 A/B GSI (Android 11) with Fable Home baked in
  as a privileged system launcher and Fable boot animation installed:
  - **GApps**: `FableOS-Phone-2.0-arm64-bgS-GApps.img.xz` (Play Store + PHH Superuser base)
  - **Vanilla**: `FableOS-Phone-2.0-arm64-bvS-Vanilla.img.xz` (no Google, microG friendly)
- **Fable boot animation** (720×1520 @ 30fps) generated in CI
- **vbmeta.img** with verified-boot verification disabled, ready for Redmi 8

Everything is built and published automatically by GitHub Actions
(`.github/workflows/fable-rom.yml` → release tag **`fableos-phone-v2.0`**).

---

## ⚠️ Read first — Redmi 8 facts

| Item | Value |
|---|---|
| Device | Xiaomi Redmi 8 (`olive`) |
| SoC | Snapdragon 439 (msm8937) |
| Current OS on this phone | MIUI 12.5 / Android 10 (locked bootloader) |
| Treble | Yes, system-as-root, needs GSI `arm64_b*S` |
| Unlock needed for ROM | **Yes** — Mi Unlock wipes all data and can take 168h after binding |

You **cannot** flash a ROM while the bootloader is locked. Until it is unlocked you can
still install **`FableHome.apk`** as a normal app on stock MIUI to try the iOS look —
no root or unlock required.

---

## Option A — Try instantly (no unlock): install `FableHome.apk`

1. Download `FableHome.apk` from the `fableos-phone-v2.0` release.
2. Install on the phone (allow "Install unknown apps").
3. Press Home → **Fable Home** → **Always**.
4. Tap the top-right status area (or swipe down there) for Control Center.

Works on stock MIUI (Android 10) and any custom ROM. No Google libraries inside, so it is
compatible with microG and degoogled setups.

---

## Option B — Flash the prebuilt FableOS GSI ROM (needs unlocked bootloader + TWRP)

The release `.img.xz` files are already **complete system images** — Fable Home is already
inside `/system/priv-app/FableHome/FableHome.apk` and the boot animation is replaced, so
no overlay zip is needed.

### What you need

1. **TWRP for olive** — e.g. `twrp-3.4.0-1-olive.img` from
   https://twrp.me/xiaomi/xiaomiredmi8.html
2. **FableOS release files**:
   - `FableOS-Phone-2.0-arm64-bgS-GApps.img.xz` (Play Store included) **or**
   - `FableOS-Phone-2.0-arm64-bvS-Vanilla.img.xz` (no Google / microG)
   - `vbmeta.img`
3. Decompress the `.img.xz` to a raw `system.img`:
   - Phone/Termux: `xz -d FableOS-Phone-2.0-arm64-bgS-GApps.img.xz`
   - Or any file manager/ZArchiver that can extract `.xz`.

> The compressed `.img.xz` is published because GitHub release assets are capped at 2 GB
> and the raw system image is ~2.4 GB. Extract it before flashing or using it in a VM.
> Raw image: 2,371 MB ext4 filesystem (fits inside the Redmi 8 system partition).

### Testing in an Android VM ("andvm") / emulator

Extract the `.img.xz` to `system.img`, then use that raw `system.img` as the **system
image** in the VM/emulator app (or convert it back to sparse with `img2simg system.img
system.simg` if the VM requires sparse images). It is a standard system-as-root arm64 A/B
GSI system image and boots on Treble arm64 devices / QEMU Android VMs without any other
partition changes.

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
3. Copy `system.img` (extracted from the `.img.xz`) to internal storage / SD card
4. **Install → Install Image** → select `system.img` → **System Image**
5. **Reboot → System** (no overlay zip required for these prebuilt images)
6. First boot: 5–10 minutes. Then Android setup appears; Fable Home launches as default.

### What the GSI builder does

`fable-rom/scripts/build-gsi-all.sh` downloads the LineageOS 18.1 bases, then
`build-gsi.sh` unpacks each GSI and modifies the ext4 filesystem with `debugfs`
(the LineageOS image uses Android's `shared_blocks` ext4 feature, so a normal kernel
refuses read-write loop mounts):

- injects `FableHome.apk` to `<root>/priv-app/FableHome/` with 0644/0755 perms, uid/gid 0
  and `u:object_r:system_file:s0` SELinux context
- Fable Home declares `HOME` with `priority="1000"`, so Android picks it over the stock
  launcher without deleting system apps
- replaces existing `bootanimation.zip`(s) with the Fable animation (or adds one to
  `<root>/media/`)
- runs `e2fsck -f -y` to verify the filesystem is clean, then compresses to `.img.xz`

The final raw image stays at the original ~2.37 GB size.

---

## Option C — Existing LineageOS GSI + TWRP overlay zip

If you already flashed a plain LineageOS 18.1 GSI, you can use `fableos-overlay.zip`
instead:

1. Copy `fableos-overlay.zip` to the phone (it already contains Fable Home + boot animation).
2. TWRP → **Install → Install Zip** → `fableos-overlay.zip`.
3. Reboot system.

`fableos-overlay.zip` mounts `/system`, copies Fable Home as a priv-app with system_file
context, disables stock launchers, and installs the Fable boot animation.

Base GSIs used by this project (from AndyYan):
- GApps: `lineage-18.1-20240121-UNOFFICIAL-arm64_bgS.img.xz`
- Vanilla: `lineage-18.1-20240121-UNOFFICIAL-arm64_bvS.img.xz`
- Source: https://sourceforge.net/projects/andyyan-gsi/files/lineage-18.x/

> Redmi 8 (`olive`) is A-only partition-wise but is a **system-as-root** device, so for
> AndyYan GSIs use **`arm64_b*`** (AB / system-as-root), not `arm64_a*` legacy images.
> (`b` = AB/system-as-root, `g` = GApps, `v` = vanilla, `S` = built-in PHH Superuser.)

---

## Controls after boot

| Action | Gesture |
|---|---|
| Home | press Home / swipe up home |
| App Library | swipe left on home |
| Search | tap Search pill |
| Control Center | tap top-right status area or swipe down there |
| Close Control Center | tap outside / Back |
| App info / uninstall | long-press an app icon |

---

## GApps vs microG

- **GApps GSI (`bgS`)**: Play Store + Google Play services baked in.
- **Vanilla GSI (`bvS`)**: no Google. Install **microG** (`GmsCore`, `FakeStore`, `GsfProxy`
  from https://microg.org/download) + Aurora Store/F-Droid if needed. Vanilla LineageOS has
  no signature spoofing, so full Play Services emulation needs a spoofing-patched ROM or
  module; basic microG location/push still works.

---

## Troubleshooting

- **Bootloop / "OS not installed" in TWRP**: wrong GSI type or data not formatted. Redmi 8
  needs `arm64_b*` (system-as-root) and a Format Data wipe of `/data`.
- **Fable Home not default**: Settings → Apps → Default apps → Home → Fable Home. On the
  prebuilt FableOS GSI it is selected automatically via HOME priority.
- **No Play Store**: you flashed the vanilla GSI; use the `bgS` GApps image or install
  microG/Play Store.
- **Brightness slider needs permission**: tap slider → allow "Modify system settings" for
  Fable Home.
- **Flashlight**: first use asks for Camera permission (required by Android for torch).
- **andvm/VM refuses .img.xz**: extract `.xz` first; if it needs sparse format, run
  `img2simg system.img system.simg` (from `android-sdk-libsparse-utils`).

---

## Repo layout

```
FableHome/                       Android launcher app (Kotlin, plain Views/XML, no deps)
  app/src/main/java/com/fable/home/
    HomeActivity.kt              launcher + control center + status bar
    CategoryActivity.kt          App Library category page
    SearchActivity.kt            Spotlight-style app search
    AppsRepository.kt            installed apps + iOS app roles + App Library categories
    IconFactory.kt               hand-drawn iOS-style squircle icons (live clock/calendar)
    AppIconView.kt               icon + label view
    WallpaperView.kt             iOS-style layered gradient wallpapers
    HomePager.kt                 swipeable pages with snap
    SignalBarsView.kt, BatteryView.kt, ControlCenterView.kt,
    CircleTileView.kt, FableSliderView.kt, SmallTileView.kt
FableHome/app/src/main/res/layout/
    activity_home.xml, page_home.xml, page_library.xml,
    activity_category.xml, activity_search.xml, view_control_center.xml
fable-rom/
  scripts/make-bootanimation.py  generates 720x1520 bootanimation.zip (Pillow)
  scripts/build-gsi-all.sh       downloads GSI bases + builds both FableOS GSI images
  scripts/build-gsi.sh           injects Fable Home + boot animation via debugfs
  scripts/build-overlay.sh       builds TWRP flashable overlay zip
  scripts/report_failure.sh      posts failed CI logs as a readable issue
.github/workflows/fable-rom.yml  builds APK + GSI ROMs, publishes "fableos-phone-v2.0"
```
