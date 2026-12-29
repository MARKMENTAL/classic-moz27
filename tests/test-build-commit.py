#!/usr/bin/env python3
"""Checks for mozilla/config/build_commit.py."""

import os
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HELPER = ROOT / "mozilla" / "config" / "build_commit.py"


def run_helper(*args):
    subprocess.check_call([sys.executable, str(HELPER), *map(str, args)])


class BuildCommitTest(unittest.TestCase):
    def test_write_matches_git_short_hash(self):
        expected = subprocess.check_output(
            ["git", "-C", str(ROOT), "rev-parse", "--short=12", "HEAD"],
            text=True,
        ).strip()
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "build_commit"
            run_helper("write", out, ROOT)
            self.assertEqual(out.read_text(), expected + "\n")

    def test_write_is_idempotent(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "build_commit"
            run_helper("write", out, ROOT)
            before = out.stat().st_mtime_ns
            time.sleep(0.05)
            run_helper("write", out, ROOT)
            self.assertEqual(out.stat().st_mtime_ns, before)

    def test_write_falls_back_without_git(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "build_commit"
            run_helper("write", out, Path(tmp) / "not-a-repo")
            self.assertEqual(out.read_text(), "0000000000\n")

    def test_substitute_commit_and_fallback(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            template = tmp_path / "template.in"
            template.write_text("value=@BUILD_COMMIT@\n")
            commit = tmp_path / "build_commit"
            commit.write_text("0123456789ab\n")
            out = tmp_path / "out"
            run_helper("substitute", template, out, commit)
            self.assertEqual(out.read_text(), "value=0123456789ab\n")

            commit.write_text("not-a-commit\n")
            run_helper("substitute", template, out, commit)
            self.assertEqual(out.read_text(), "value=0000000000\n")


if __name__ == "__main__":
    unittest.main()
