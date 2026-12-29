#!/usr/bin/env python3
"""Regression checks for packaging/changelog/generate-release-notes.sh."""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCAFFOLD = (
    ".git-changelog.toml",
    "packaging/changelog/forge-agnostic.md.jinja",
    "packaging/changelog/generate-release-notes.sh",
)


def git_env():
    env = os.environ.copy()
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = "/dev/null"
    env["GIT_TERMINAL_PROMPT"] = "0"
    return env


def git(repo, *args, check=True):
    return subprocess.run(
        ["git", "-C", str(repo), *args],
        check=check,
        env=git_env(),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


def init_repo(repo):
    repo.mkdir(parents=True, exist_ok=True)
    git(repo, "init", "-q")
    git(repo, "symbolic-ref", "HEAD", "refs/heads/main")
    git(repo, "config", "user.name", "ClassicMoz27 Tests")
    git(repo, "config", "user.email", "tests@example.invalid")
    git(repo, "config", "commit.gpgsign", "false")
    git(repo, "config", "tag.gpgsign", "false")


def install_scaffold(repo):
    for rel in SCAFFOLD:
        source = ROOT / rel
        target = repo / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)


def commit_file(repo, message, filename="notes.txt"):
    path = repo / filename
    path.parent.mkdir(parents=True, exist_ok=True)
    previous = path.read_text() if path.exists() else ""
    path.write_text(previous + message + "\n")
    git(repo, "add", filename)
    git(repo, "commit", "-q", "-m", message)
    return git(repo, "rev-parse", "--short=7", "HEAD").stdout.strip()


def make_work_repo(tmp_path, remote_name="github", published=(), local=()):
    tmp_path = Path(tmp_path)
    remote = tmp_path / f"{remote_name}.git"
    subprocess.run(
        ["git", "init", "-q", "--bare", str(remote)],
        check=True,
        env=git_env(),
    )
    git(remote, "symbolic-ref", "HEAD", "refs/heads/main")

    repo = tmp_path / "work"
    init_repo(repo)
    install_scaffold(repo)

    published_commits = []
    for index, message in enumerate(published):
        commit_file(repo, message, f"published-{index}.txt")
        published_commits.append(git(repo, "rev-parse", "--short=7", "HEAD").stdout.strip())
    if not published_commits:
        commit_file(repo, "docs: published initial", "published-0.txt")
        published_commits.append(git(repo, "rev-parse", "--short=7", "HEAD").stdout.strip())

    git(repo, "remote", "add", remote_name, str(remote))
    git(repo, "push", "-q", "-u", remote_name, "main")
    git(repo, "fetch", "-q", remote_name)

    base_commit = git(repo, "rev-parse", "HEAD").stdout.strip()
    base_short = base_commit[:7]

    local_commits = []
    for index, message in enumerate(local):
        short = commit_file(repo, message, f"local-{index}.txt")
        local_commits.append((message, short))

    return {
        "tmp": tmp_path,
        "repo": repo,
        "remote": remote,
        "remote_name": remote_name,
        "published_commits": published_commits,
        "base_commit": base_commit,
        "base_short": base_short,
        "local_commits": local_commits,
    }


def run_notes(repo, *args):
    script = repo / "packaging/changelog/generate-release-notes.sh"
    return subprocess.run(
        [str(script), *args],
        cwd=repo,
        env=git_env(),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


class ReleaseNotesTest(unittest.TestCase):
    def test_default_baselines_on_github_remote(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published first item", "docs: published second item"),
                local=("feat: local new feature", "docs: local new documentation"),
            )
            result = run_notes(fixture["repo"])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(
                f"Changes since `github/main` (`{fixture['base_short']}`).",
                result.stdout,
            )
            for message, short in fixture["local_commits"]:
                self.assertIn(message.split(": ", 1)[1], result.stdout)
                self.assertIn(f"`{short}`", result.stdout)
            for message in ("published first item", "published second item"):
                self.assertNotIn(message, result.stdout)

    def test_default_uses_origin_when_github_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                remote_name="origin",
                published=("docs: published origin item",),
                local=("feat: local origin feature",),
            )
            result = run_notes(fixture["repo"])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(
                f"Changes since `origin/main` (`{fixture['base_short']}`).",
                result.stdout,
            )
            self.assertIn("local origin feature", result.stdout)
            self.assertNotIn("published origin item", result.stdout)

    def test_explicit_range_overrides_remote(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published base item",),
                local=("feat: local first feature", "docs: local second feature"),
            )
            git(fixture["repo"], "remote", "set-url", "github", "/nonexistent/remote.git")
            result = run_notes(fixture["repo"], "--range", "HEAD~1..HEAD")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertNotIn("Changes since", result.stdout)
            self.assertIn("local second feature", result.stdout)
            self.assertNotIn("local first feature", result.stdout)
            self.assertNotIn("published base item", result.stdout)

    def test_update_changelog_uses_baseline_range(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published old item",),
                local=("feat: local updated feature", "docs: local updated docs"),
            )
            repo = fixture["repo"]
            changelog = repo / "CHANGELOG.md"
            changelog.write_text(
                "# ClassicMoz27 Changelog\n\n"
                "Release notes generated from the local ClassicMoz27 Git repository.\n\n"
                "<!-- insertion marker -->\n"
                "## Unreleased\n\n"
                "### Misc\n\n"
                "- published old entry (`deadbee`)\n\n"
                "<!-- insertion marker -->\n"
            )
            output = repo / "release-notes.md"
            result = run_notes(
                repo,
                "--update-changelog",
                "--output",
                str(output),
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            updated = changelog.read_text()
            self.assertIn(
                f"Changes since `github/main` (`{fixture['base_short']}`).",
                updated,
            )
            self.assertIn("local updated feature", updated)
            self.assertIn("local updated docs", updated)
            self.assertNotIn("published old entry", updated)
            self.assertEqual(updated.count("<!-- insertion marker -->"), 2)
            notes = output.read_text()
            self.assertIn("local updated feature", notes)
            self.assertNotIn("published old entry", notes)

    def test_offline_remote_falls_back_to_tracking_ref(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published offline base",),
                local=("feat: local offline feature",),
            )
            git(
                fixture["repo"],
                "remote",
                "set-url",
                "github",
                "/nonexistent/offline-remote.git",
            )
            result = run_notes(fixture["repo"])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("warning", result.stderr)
            self.assertIn("using local tracking ref", result.stderr)
            self.assertIn(
                f"Changes since `github/main` (`{fixture['base_short']}`).",
                result.stdout,
            )
            self.assertIn("local offline feature", result.stdout)
            self.assertNotIn("published offline base", result.stdout)

    def test_missing_remote_without_range_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp) / "work"
            init_repo(repo)
            install_scaffold(repo)
            commit_file(repo, "docs: local only commit", "local-only.txt")
            result = run_notes(repo)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("no github or origin remote configured", result.stderr)
            self.assertIn("--range", result.stderr)
            self.assertEqual(result.stdout, "")

    def test_no_new_commits_update_leaves_changelog_unchanged(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published current tip",),
            )
            changelog = fixture["repo"] / "CHANGELOG.md"
            original = "# Sentinel changelog\n\n<!-- insertion marker -->\n"
            changelog.write_text(original)
            result = run_notes(fixture["repo"], "--update-changelog")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(changelog.read_text(), original)
            self.assertIn(
                f"no new commits since github/main ({fixture['base_short']})",
                result.stderr,
            )
            self.assertEqual(result.stdout, "")

    def test_no_new_commits_notes_reports_baseline(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published no-new base",),
            )
            result = run_notes(fixture["repo"])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(
                f"No new commits since `github/main` (`{fixture['base_short']}`).",
                result.stdout,
            )
            self.assertNotIn("published no-new base", result.stdout)

    def test_remote_tip_object_is_fetched_when_missing_locally(self):
        with tempfile.TemporaryDirectory() as tmp:
            fixture = make_work_repo(
                tmp,
                published=("docs: published initial item",),
            )
            other = Path(tmp) / "other"
            subprocess.run(
                ["git", "clone", "-q", str(fixture["remote"]), str(other)],
                check=True,
                env=git_env(),
            )
            git(other, "config", "user.name", "ClassicMoz27 Tests")
            git(other, "config", "user.email", "tests@example.invalid")
            git(other, "config", "commit.gpgsign", "false")
            commit_file(other, "docs: remote-only commit", "remote-only.txt")
            git(other, "push", "-q", "origin", "main")
            new_tip_short = git(other, "rev-parse", "--short=7", "HEAD").stdout.strip()
            self.assertNotEqual(new_tip_short, fixture["base_short"])

            result = run_notes(fixture["repo"])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(
                f"No new commits since `github/main` (`{new_tip_short}`).",
                result.stdout,
            )


if __name__ == "__main__":
    unittest.main()
