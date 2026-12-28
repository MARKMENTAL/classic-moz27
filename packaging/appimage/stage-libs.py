#!/usr/bin/env python3
"""Copy non-glibc shared-library dependencies into a staged AppDir runtime."""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

EXCLUDED_PATTERNS = (
    re.compile(r"^linux-vdso\.so"),
    re.compile(r"^linux-gate\.so"),
    re.compile(r"^ld-linux.*\.so"),
    re.compile(r"^libc\.so"),
    re.compile(r"^libm\.so"),
    re.compile(r"^libdl\.so"),
    re.compile(r"^libpthread\.so"),
    re.compile(r"^librt\.so"),
    re.compile(r"^libresolv\.so"),
    re.compile(r"^libutil\.so"),
    re.compile(r"^libnsl\.so"),
    re.compile(r"^libanl\.so"),
)

LDD_LINE = re.compile(r"^\s*(\S+)\s+=>\s+(\S+)\s+\(0x[0-9a-fA-F]+\)\s*$")


def is_excluded(soname: str) -> bool:
    return any(pattern.match(soname) for pattern in EXCLUDED_PATTERNS)


def is_elf(path: Path) -> bool:
    try:
        with path.open("rb") as handle:
            return handle.read(4) == b"\x7fELF"
    except OSError:
        return False


def elf_files(runtime: Path) -> list[Path]:
    result: list[Path] = []
    for root, dirs, files in os.walk(runtime):
        dirs.sort()
        for name in sorted(files):
            path = Path(root) / name
            if path.is_file() and is_elf(path):
                result.append(path)
    return result


def run_ldd(elf: Path, runtime: Path) -> list[tuple[str, str]]:
    env = os.environ.copy()
    lib_paths = [str(runtime), str(runtime / "plugins")]
    if env.get("LD_LIBRARY_PATH"):
        lib_paths.append(env["LD_LIBRARY_PATH"])
    env["LD_LIBRARY_PATH"] = ":".join(lib_paths)
    proc = subprocess.run(
        ["ldd", str(elf)],
        env=env,
        check=False,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"ldd failed for {elf}:\n{proc.stdout}")
    deps: list[tuple[str, str]] = []
    for line in proc.stdout.splitlines():
        if "not found" in line:
            raise RuntimeError(f"Unresolved dependency for {elf}: {line.strip()}")
        match = LDD_LINE.match(line)
        if match:
            deps.append((match.group(1), match.group(2)))
    return deps


def stage(runtime: Path) -> int:
    if not runtime.is_dir():
        raise RuntimeError(f"runtime directory does not exist: {runtime}")

    copied: dict[str, Path] = {}
    # Repeat until a pass finds nothing new, in case a copied dependency
    # introduces an ELF file not covered by the initial runtime scan.
    for _ in range(8):
        changed = False
        for elf in elf_files(runtime):
            for soname, source_name in run_ldd(elf, runtime):
                if is_excluded(soname):
                    continue
                target = runtime / soname
                if target.exists():
                    continue
                source = Path(source_name)
                if not source.is_file():
                    raise RuntimeError(f"dependency source missing for {soname}: {source}")
                shutil.copy2(source, target)
                copied[soname] = source
                changed = True
        if not changed:
            break
    else:
        raise RuntimeError("dependency staging did not converge")

    print(f"Staged {len(copied)} shared-library dependencies into {runtime}")
    return 0


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"usage: {argv[0]} APPDIR_RUNTIME_DIR", file=sys.stderr)
        return 2
    try:
        return stage(Path(argv[1]).resolve())
    except Exception as error:
        print(f"stage-libs: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
