"""Unit tests for export_claude_session (the redaction that guards everything published).

All names here are fictional. Run: python -m unittest discover -s scripts/tests -t scripts
"""
from __future__ import annotations

import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import export_claude_session as ex

# Built from pieces so this file itself never looks like private data to the publisher's tree scan
# (which would rightly refuse to publish it). The user name is under 5 characters, so it is never
# promoted to a redaction term either.
FAKE_EMAIL = "ann" + "@" + "example.org"
FAKE_HOST = "DESK" + "TOP-AB12CD3"


class RedactTests(unittest.TestCase):
    def setUp(self) -> None:
        self.pattern = ex.build_term_pattern({"Acme-Client", "AcmeClient.example", "privaterepo-alpha"})

    def test_personal_email_is_redacted_public_addresses_kept(self) -> None:
        text = f"mail {FAKE_EMAIL}; trailer noreply@anthropic.com; bot 123+bot@users.noreply.github.com"
        out = ex.redact(text, None, set())
        self.assertNotIn(FAKE_EMAIL, out)
        self.assertIn("<redacted-email>", out)
        self.assertIn("noreply@anthropic.com", out)
        self.assertIn("123+bot@users.noreply.github.com", out)

    def test_git_remote_user_name_is_not_an_email(self) -> None:
        text = "origin https://publisher-acct@github.com/publisher-acct/REPO.git"
        self.assertEqual(ex.redact(text, None, set()), text)
        self.assertEqual(ex.email_local_parts(text), set())

    def test_terms_are_case_insensitive_and_longest_first(self) -> None:
        out = ex.redact("Folder acmeclient.EXAMPLE and ACME-client and privaterepo-alpha", self.pattern, set())
        self.assertEqual(out, "Folder <redacted> and <redacted> and <redacted>")

    def test_host_names_and_tokens(self) -> None:
        token = "ghp_" + "A1" * 18
        out = ex.redact(f"host {FAKE_HOST} client OFFICEBOX token {token}", None, {"OFFICEBOX"})
        self.assertEqual(out, "host <redacted-computer> client <redacted-computer> token <redacted-token>")

    def test_leak_report_never_contains_the_address(self) -> None:
        kinds = ex.leak_kinds(f"contact {FAKE_EMAIL}", None, set())
        self.assertEqual(kinds, {"email"})

    def test_expand_terms_adds_distinctive_parts_only(self) -> None:
        self.assertEqual(ex.expand_terms({"someaccount-sketch"}), {"someaccount-sketch", "someaccount"})


class ScanTreeTests(unittest.TestCase):
    def test_flags_only_publishable_text_files(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            (root / ".gitignore").write_text("ignored.txt\n", encoding="utf-8")
            (root / "clean.md").write_text("Nothing private here.\n", encoding="utf-8")
            (root / "leak.md").write_text("Built for ACME-CLIENT last week.\n", encoding="utf-8")
            (root / "mail.txt").write_text(f"ask {FAKE_EMAIL}\n", encoding="utf-8")
            (root / "ignored.txt").write_text("Acme-Client\n", encoding="utf-8")  # never committed
            (root / "asset.bin").write_bytes(b"\0binary Acme-Client")  # LFS-style binary
            (root / "ClaudeSessions").mkdir()
            (root / "ClaudeSessions" / "s.md").write_text("Acme-Client\n", encoding="utf-8")  # checked separately
            with mock.patch.object(ex, "REPO", root):
                problems = ex.scan_tree(ex.build_term_pattern({"Acme-Client"}), set())
        self.assertEqual(problems, ["leak.md (redaction term)", "mail.txt (email)"])


if __name__ == "__main__":
    unittest.main()
