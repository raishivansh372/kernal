#!/usr/bin/env python3
"""Apply the Fable Kernel branding patch to a Linux source tree.

Usage: apply_fable.py <path-to-linux-source>
"""
import pathlib
import sys

BANNER = r'''	pr_notice("\n");
	pr_notice("  +-----------------------------------------------------+\n");
	pr_notice("  |   F A B L E   K E R N E L   7.3 LTS  (aarch64)      |\n");
	pr_notice("  |   Smooth. Fast. Safe-root. Built for QEMU virt.     |\n");
	pr_notice("  +-----------------------------------------------------+\n\n");
'''

HOOK = '\tpr_notice("%s", linux_banner);\n'


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: apply_fable.py <linux-source-dir>", file=sys.stderr)
        return 2
    src = pathlib.Path(sys.argv[1])
    main_c = src / "init" / "main.c"
    if not main_c.is_file():
        print(f"[fable] error: {main_c} not found", file=sys.stderr)
        return 1
    text = main_c.read_text(encoding="utf-8", errors="replace")
    if "F A B L E" in text:
        print("[fable] boot banner already applied")
        return 0
    if HOOK not in text:
        print("[fable] error: linux_banner hook not found in init/main.c", file=sys.stderr)
        return 1
    text = text.replace(HOOK, HOOK + BANNER, 1)
    main_c.write_text(text, encoding="utf-8")
    print("[fable] injected Fable boot banner into init/main.c")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
