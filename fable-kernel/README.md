# Fable Kernel — Linux 7.3 LTS (aarch64 · QEMU)

This directory contains everything needed to build **Fable Kernel**:
a branded, performance/smoothness-tuned Linux **7.3 LTS** kernel with a
custom animated boot splash, root-from-first-boot shell, Fable Safety Guard
and boot-loop watchdog.

## Layout

| Path | Purpose |
|---|---|
| `configs/fable.fragment` | Kconfig fragment merged over arm64 defconfig |
| `scripts/apply_fable.py` | Injects Fable boot banner into `init/main.c` |
| `scripts/build.sh` | Full reproducible build (downloads Linux 7.3 + Alpine rootfs) |
| `scripts/qemu-smoke-test.sh` | Headless QEMU boot self-test |
| `scripts/run-qemu.sh` | User launcher for QEMU `virt` |
| `splash/fablesplash.c` | 30fps framebuffer boot animation |
| `initramfs/init` | PID 1: banner, watchdog, splash, tuning, root shell |
| `initramfs/etc/fable/guard.sh` | Fable Safety Guard (`dd`/`rm` wrappers) |

## Build

Requirements (CI installs these automatically):

```sh
gcc-aarch64-linux-gnu flex bison bc libssl-dev libelf-dev cpio xz-utils python3 qemu-system-arm
```

```sh
cd fable-kernel
bash scripts/build.sh          # outputs to build/out/
bash scripts/qemu-smoke-test.sh
```

Outputs in `build/out/`:

- `Image` — arm64 kernel
- `initramfs.cpio.gz` — Alpine rootfs + Fable init + fablesplash
- `run-fable-qemu.sh` — ready launcher
- `fable-qemu-arm64.tar.gz` — bundle
- `config-7.3-fable`, `SHA256SUMS`

## Run in QEMU

```sh
./run-fable-qemu.sh          # serial root shell
./run-fable-qemu.sh --gui    # graphical boot animation
./run-fable-qemu.sh --test   # self-test + poweroff
```

## Notes

- The build downloads ~155 MB Linux tarball + ~3 MB Alpine minirootfs into
  `.cache/` (git-ignored). CI caches them between runs.
- `CONFIG_LOCALVERSION="-Fable"` makes the kernel report `7.3.0-Fable`.
- Tested in CI on every push to `main`; release assets published under tag
  `fable-v1.0-qemu`.
