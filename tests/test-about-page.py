#!/usr/bin/env python3
"""Regression checks for the generated about: page and its policy view."""

import os
import subprocess
import unittest
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEMPLATE = (
    ROOT
    / "mozilla"
    / "xpfe"
    / "global"
    / "resources"
    / "locale"
    / "en-US"
    / "about.html.in"
)
OBJDIR = Path(os.environ.get("MOZ_OBJDIR", ROOT / "obj-x86_64"))
GENERATED = OBJDIR / "xpfe" / "global" / "about.html"
JAR = OBJDIR / "dist" / "bin" / "chrome" / "en-US.jar"


class AboutPageTest(unittest.TestCase):
    def template_text(self):
        return TEMPLATE.read_text(encoding="utf-8")

    def test_user_agent_script_preserved(self):
        text = self.template_text()
        self.assertIn('document.getElementById("mozver")', text)
        self.assertIn("navigator.userAgent", text)
        self.assertIn("catch (e)", text)

    def test_policy_view_uses_read_only_getters(self):
        text = self.template_text()
        for getter in (
            ".allowLAN",
            ".allowLocalhost",
            ".allowFile",
            ".siteCount",
            ".getSiteHost(",
            ".getSitePort(",
            ".getSiteApprovedIPs(",
            ".getSiteState(",
        ):
            self.assertIn(getter, text)
        for mutator in (
            "setAllowLAN",
            "setAllowLocalhost",
            "setAllowFile",
            "addSite",
            "reapproveSite",
            "removeSite",
            "refreshSites",
        ):
            self.assertNotIn(mutator, text)
        self.assertNotIn("innerHTML", text)
        for control in ("<input", "<button", "<select", "<textarea"):
            self.assertNotIn(control, text)

    def test_generated_about_page_has_policy_markup_and_commit_id(self):
        if not GENERATED.exists():
            self.skipTest("build tree does not contain generated about.html")
        expected_commit = subprocess.check_output(
            ["git", "-C", str(ROOT), "rev-parse", "--short=12", "HEAD"],
            text=True,
        ).strip()
        text = GENERATED.read_text(encoding="utf-8")
        self.assertIn(f"<p>Build ID: {expected_commit}</p>", text)
        for marker in (
            'id="localPolicyTable"',
            'id="policy-lan"',
            'id="policy-localhost"',
            'id="policy-file"',
            'id="publicSitesTable"',
            'id="policy-public-sites"',
            "RenderJavascriptPolicy();",
        ):
            self.assertIn(marker, text)
        self.assertNotIn("@BUILD_COMMIT@", text)

    def test_packaged_about_page_matches_generated_file(self):
        if not GENERATED.exists() or not JAR.exists():
            self.skipTest("build tree does not contain about.html and en-US.jar")
        expected = GENERATED.read_bytes()
        with zipfile.ZipFile(JAR) as archive:
            packaged = archive.read("locale/en-US/global/about.html")
        self.assertEqual(packaged, expected)


if __name__ == "__main__":
    unittest.main()
