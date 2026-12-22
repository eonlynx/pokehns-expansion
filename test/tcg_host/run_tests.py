#!/usr/bin/env python3
"""Build and run the versioned TCG native host harness.

The harness compiles the pure TCG modules against the minimal stubs in
test/tcg_host/stub.  No GBA/ROM toolchain is used and no ROM build is run.

Usage:
    python3 test/tcg_host/run_tests.py
    python3 test/tcg_host/run_tests.py --clean
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST_DIR = Path(__file__).resolve().parent
STUB_DIR = HOST_DIR / "stub"
BUILD_DIR = ROOT / "build" / "tcg_host_test"
EXE = BUILD_DIR / ("tcg_host_test.exe" if os.name == "nt" else "tcg_host_test")

HOST_SOURCES = [
    "src/tcg_hand.c",
    "src/tcg_turn.c",
    "src/tcg_field.c",
    "src/tcg_trainer_rules.c",
    "src/tcg_trainer_cards.c",
    "src/tcg_flow.c",
    "src/tcg_attack_rules.c",
    "src/tcg_save.c",
    "src/tcg_text.c",
]

MIN_CHECKS = 1226


def find_compiler():
    env_cc = os.environ.get("HOST_CC") or os.environ.get("CC")
    if env_cc:
        found = shutil.which(env_cc) or (env_cc if Path(env_cc).is_file() else None)
        if found:
            return str(found)
    found = shutil.which("gcc")
    if found:
        return found
    candidates = []
    for root in (Path(os.environ.get("DEVKITPRO", r"C:\devkitPro")), Path(r"C:\devkitPro")):
        candidates.extend([
            root / "msys2/mingw64/bin/gcc.exe",
            root / "msys2/usr/bin/gcc.exe",
        ])
    candidates.append(Path(r"C:\msys64\mingw64\bin\gcc.exe"))
    for candidate in candidates:
        if candidate.is_file():
            return str(candidate)
    return None


def build():
    compiler = find_compiler()
    if compiler is None:
        raise SystemExit(
            "Host gcc not found. Put gcc on PATH or set HOST_CC/CC to the host compiler."
        )
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    cmd = [
        compiler,
        "-std=gnu17",
        "-O0",
        "-g",
        "-ffunction-sections",
        "-fdata-sections",
        "-Wl,--gc-sections",
        "-include", str(STUB_DIR / "global.h"),
        "-include", str(STUB_DIR / "battle.h"),
        "-I", str(STUB_DIR),
        "-I", str(ROOT / "include"),
        str(HOST_DIR / "main.c"),
        *[str(ROOT / src) for src in HOST_SOURCES],
        "-o", str(EXE),
    ]
    print("Building native harness:", " ".join(cmd))
    env = os.environ.copy()
    if os.name == "nt":
        compiler_dir = str(Path(compiler).parent)
        extra = [
            compiler_dir,
            r"C:\devkitPro\msys2\usr\bin",
            r"C:\devkitPro\devkitARM\bin",
        ]
        parts = [p for p in env.get("PATH", "").split(os.pathsep) if p]
        for entry in reversed(extra):
            if entry.lower() not in [p.lower() for p in parts]:
                parts.insert(0, entry)
        env["PATH"] = os.pathsep.join(parts)
    result = subprocess.run(cmd, cwd=ROOT, env=env)
    if result.returncode != 0:
        raise SystemExit(result.returncode)


def run():
    result = subprocess.run(
        [str(EXE)],
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    print(result.stdout, end="")
    if result.returncode != 0:
        return result.returncode
    match = re.search(r"Native baseline:\s*(\d+)\s+checks,\s*(\d+)\s+failures", result.stdout)
    if not match:
        print("ERROR: harness summary line not found", file=sys.stderr)
        return 1
    checks, failures = int(match.group(1)), int(match.group(2))
    if failures != 0 or checks < MIN_CHECKS:
        print(
            f"ERROR: expected 0 failures and >= {MIN_CHECKS} checks; got {checks} checks, {failures} failures",
            file=sys.stderr,
        )
        return 1
    print(f"[HOST PASS] {checks} checks, 0 failures")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clean", action="store_true", help="remove build output before building")
    args = parser.parse_args()
    if args.clean and EXE.exists():
        EXE.unlink()
    build()
    return run()


if __name__ == "__main__":
    raise SystemExit(main())
