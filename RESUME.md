# SHIVANSH RAI

**Student Developer · Systems & Android**

Mau, Uttar Pradesh, India · [github.com/raishivansh372](https://github.com/raishivansh372)
Date of Birth: 2 November 2011

---

## Summary

Self-taught student developer who builds operating-system and Android projects end-to-end from an Android phone using Termux. Creator of **Fable Kernel** (a custom Linux 7.3 LTS kernel), **Fable OS** (a bootable iOS-style Linux userspace), and **FableOS Phone** (an iOS-style Android launcher and GSI ROM), along with open-source Android voice-assistant projects. Comfortable with low-level C, Kotlin, Python, shell scripting, and CI/CD automation.

---

## Education

**Jawahar Navodaya Vidyalaya (JNV), Mau, Uttar Pradesh**
Class 10 (CBSE) — Completed 2026

---

## Technical Skills

- **Languages:** C, Kotlin, Python, Shell/Bash
- **Systems:** Linux kernel (7.3 LTS, aarch64), QEMU, initramfs, framebuffer graphics, boot animations, cross-compilation
- **Android:** Kotlin, Android Views/XML, custom Views, GSI ROMs, LineageOS 18.1, TWRP/OrangeFox overlays, APK builds
- **Tools & Platforms:** Git, GitHub Actions (CI/CD), Gradle, Termux, Linux command line, debugfs
- **Interests:** Operating systems, kernel development, mobile UI, AI voice assistants

---

## Projects

### Fable Kernel 7.3 LTS — Custom Linux Kernel (C, Kconfig, Shell)
- Built a custom-tuned **Linux 7.3 LTS** kernel for **aarch64 (QEMU virt)** with a branded boot banner and a 30fps framebuffer boot splash (`fablesplash`).
- Configured smoothness/performance tuning: `PREEMPT`, `HZ=1000`, high-res timers, `schedutil`, `mq-deadline` I/O, and `SCHED_AUTOGROUP`.
- Implemented **Fable Safety Guard** to block accidental writes to boot/block devices and a **boot-loop watchdog** that enters SAFE MODE after 3 failed boots.
- Automated build, QEMU boot self-test, and release publishing with GitHub Actions; reproducible build pinned to a verified Linux tarball.

### Fable OS 1.0 — Bootable Linux Userspace (C, Framebuffer UI)
- Wrote a complete aarch64 Linux userspace with an iOS-style interface rendered directly to `/dev/fb0` by a single static C program (`fableui`).
- Features lock screen, home grid, widgets, frosted dock, Control Center, on-screen keyboard, dark/light themes, and 10 working apps (Calculator, Terminal, Settings, Notes, Clock, Photos, Weather, Calendar, Files, Fable AI).
- Optimized with offscreen canvases and cached layers for smooth ~60fps rendering.

### FableOS Phone 2.0 / Fable Home 2.1 — Android Launcher & ROM (Kotlin, XML)
- Developed a hand-written iOS-style Android launcher using **Kotlin and plain Android Views/XML** with zero Google dependencies.
- Built custom drawn views: squircle icons, analog clock, calendar, Control Center, App Library, Search, and gradient wallpapers.
- Produced and released flashable **LineageOS 18.1 arm64 GSI ROMs** (GApps and Vanilla) for Redmi 8 (`olive`) with the launcher baked in and a custom boot animation.

### DeVA — Open-Source AI Voice Assistant for Android (Kotlin)
- Android voice assistant that controls the phone using natural-language commands; open source on GitHub.

### Hark — Open-Source Voice Assistant (OACP)
- On-device AI voice assistant built on the Open App Capability Protocol that discovers and controls Android apps.

### Pinex & Terminal — C Utilities
- Systems/terminal utilities written in C, including terminal automation helpers.

---

## Highlights

- Self-taught developer building kernel, OS, ROM, and app projects entirely from an Android phone with Termux and CLI tools.
- Ships projects with automated GitHub Actions pipelines, tested release artifacts, and public releases.
- Maintains multiple open-source repositories on GitHub.

---

*Last updated: December 2026*
