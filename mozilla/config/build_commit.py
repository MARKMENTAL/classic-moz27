#!/usr/bin/env python3
"""Generate and substitute the displayed ClassicMoz27 commit build ID."""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

FALLBACK = "0000000000"
COMMIT_RE = re.compile(r"^[0-9a-f]{12}$")
PLACEHOLDER = "@BUILD_COMMIT@"


def write_if_changed(path, content):
    path = Path(path)
    try:
        if path.read_text(encoding="utf-8") == content:
            return False
    except (FileNotFoundError, OSError):
        pass

    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=path.name + ".", dir=str(path.parent))
    try:
        with open(fd, "w", encoding="utf-8", newline="") as tmp:
            tmp.write(content)
        Path(tmp_name).replace(path)
    except BaseException:
        try:
            Path(tmp_name).unlink()
        except OSError:
            pass
        raise
    return True


def get_commit_id(repo_root):
    try:
        output = subprocess.check_output(
            ["git", "-C", str(repo_root), "rev-parse", "--short=12", "HEAD"],
            stderr=subprocess.DEVNULL,
            text=True,
        ).strip()
    except (OSError, subprocess.CalledProcessError):
        return FALLBACK
    return output if COMMIT_RE.match(output) else FALLBACK


def read_commit_id(commit_file):
    try:
        value = Path(commit_file).read_text(encoding="utf-8").strip()
    except (FileNotFoundError, OSError):
        return FALLBACK
    return value if COMMIT_RE.match(value) else FALLBACK


def command_write(output_file, repo_root):
    write_if_changed(output_file, get_commit_id(repo_root) + "\n")


def command_substitute(input_file, output_file, commit_file):
    commit_id = read_commit_id(commit_file)
    template = Path(input_file).read_text(encoding="utf-8")
    write_if_changed(output_file, template.replace(PLACEHOLDER, commit_id))


def main(argv):
    if len(argv) == 4 and argv[1] == "write":
        command_write(argv[2], argv[3])
        return 0
    if len(argv) == 5 and argv[1] == "substitute":
        command_substitute(argv[2], argv[3], argv[4])
        return 0
    sys.stderr.write(
        "usage: build_commit.py write <output> <repo-root>\n"
        "       build_commit.py substitute <input> <output> <commit-file>\n"
    )
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
