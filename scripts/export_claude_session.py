#!/usr/bin/env python3
"""Export this project's Claude Code session logs into ClaudeSessions/, redacted, for publishing.

The owner asked for the session to be published publicly with personal details redacted.
Redaction targets are derived at run time, so this public script never contains them:
  * email addresses (except GitHub no-reply and noreply@anthropic.com addresses, which are public by design);
  * this PC's computer name, the Remote Desktop client name, and default Windows host names (DESKTOP-..., LAPTOP-..., WIN-...);
  * words from the local folder names above the repository (e.g. client or marketplace names);
  * names of the publishing account's private GitHub repositories, and other logged-in GitHub accounts;
  * GitHub tokens, should any ever appear;
  * extra terms listed one per line in .publish/redact-terms.local.txt (git-ignored).
After redacting, the output is re-scanned; if any target remains, nothing is written and the
exit code is 1, so the publisher will not push.

Usage: python -I scripts/export_claude_session.py [--account skdreamdev-src]
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
OUT_DIR = REPO / "ClaudeSessions"
LOCAL_DIR = REPO / ".publish"
EMAIL = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
ALLOWED_EMAIL = re.compile(r"(@users\.noreply\.github\.com|^noreply@anthropic\.com)$", re.IGNORECASE)
# No leading word boundary: in JSON logs a name often follows an escaped newline ("\\n").
HOST_PATTERN = re.compile(r"(?:DESKTOP|LAPTOP|WIN)-[A-Z0-9]{5,15}(?![a-z0-9])")
TOKEN = re.compile(r"\bgh[pousr]_[A-Za-z0-9]{30,}\b")
# Words that may appear in folder names but are part of the public project itself.
KEEP_WORDS = {"physica", "handoff", "claude", "code"}
# Generic computer names identify nobody and are ordinary words; redacting them would mangle text.
GENERIC_HOSTS = {"server", "pc", "desktop", "laptop", "workstation", "host", "localhost", "computer", "admin", "user"}


def sanitize(path: str) -> str:
    """Claude Code's project-folder naming: every non-alphanumeric character becomes '-'."""
    return re.sub(r"[^A-Za-z0-9]", "-", path)


def run(args: list[str]) -> str:
    return subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True).stdout


def folder_words(real_repo: Path) -> set[str]:
    words: set[str] = set()
    for part in real_repo.parent.parts[1:]:  # skip the drive
        for word in re.findall(r"[A-Za-z]{5,}", part):
            if word.lower() not in KEEP_WORDS:
                words.add(word)
    return words


def private_repo_names(account: str) -> set[str]:
    cache = LOCAL_DIR / "private-repos.local.txt"
    try:
        names = {line.strip() for line in run(["gh", "repo", "list", account, "--visibility", "private", "--limit", "1000",
                                                "--json", "name", "--jq", ".[].name"]).splitlines() if line.strip()}
        LOCAL_DIR.mkdir(exist_ok=True)
        cache.write_text("\n".join(sorted(names)) + "\n", encoding="utf-8")
        return names
    except (OSError, subprocess.CalledProcessError):
        if cache.is_file():
            return {line.strip() for line in cache.read_text(encoding="utf-8").splitlines() if line.strip()}
        raise SystemExit("ERROR: cannot list private repositories (gh unavailable) and no cache exists; refusing to export.")


def other_accounts(keep: set[str]) -> set[str]:
    try:
        status = subprocess.run(["gh", "auth", "status"], capture_output=True, text=True, encoding="utf-8", errors="replace").stdout
        status += subprocess.run(["gh", "auth", "status"], capture_output=True, text=True, encoding="utf-8", errors="replace").stderr
    except OSError:
        return set()
    return {name for name in re.findall(r"account (\S+)", status) if name.lower() not in keep}


def commit_authors() -> set[str]:
    out = run(["git", "-C", str(REPO), "log", "--all", "--format=%an"])
    return {line.strip().lower() for line in out.splitlines() if line.strip()}


def extra_terms() -> set[str]:
    path = LOCAL_DIR / "redact-terms.local.txt"
    if not path.is_file():
        return set()
    return {line.strip() for line in path.read_text(encoding="utf-8").splitlines() if line.strip() and not line.startswith("#")}


def expand_terms(terms: set[str]) -> set[str]:
    """Adds the distinctive parts of multi-part names (8+ characters), so a partial mention is caught too."""
    expanded = set(terms)
    for term in terms:
        expanded |= {part for part in re.split(r"[-_ .]+", term) if len(part) >= 8}
    return expanded


def email_local_parts(text: str) -> set[str]:
    """User names of private email addresses found in the text (redacted wherever they appear alone)."""
    return {m.group(0).split("@")[0] for m in EMAIL.finditer(text)
            if not ALLOWED_EMAIL.search(m.group(0)) and len(m.group(0).split("@")[0]) >= 5}


def build_term_pattern(terms: set[str]) -> re.Pattern[str] | None:
    terms = {t for t in terms if len(t) >= 3}
    if not terms:
        return None
    # Longest first so "Quarrybuild.com" style terms win over their parts.
    alternatives = sorted((re.escape(t) for t in terms), key=len, reverse=True)
    return re.compile("|".join(alternatives), re.IGNORECASE)


def redact(text: str, term_pattern: re.Pattern[str] | None, hosts: set[str]) -> str:
    text = TOKEN.sub("<redacted-token>", text)
    text = EMAIL.sub(lambda m: m.group(0) if ALLOWED_EMAIL.search(m.group(0)) else "<redacted-email>", text)
    text = HOST_PATTERN.sub("<redacted-computer>", text)
    for host in sorted(hosts, key=len, reverse=True):
        text = re.sub(r"" + re.escape(host) + r"", "<redacted-computer>", text)
    if term_pattern:
        text = term_pattern.sub("<redacted>", text)
    return text


def leaks(text: str, term_pattern: re.Pattern[str] | None, hosts: set[str]) -> list[str]:
    found = []
    if TOKEN.search(text):
        found.append("token")
    found += [m.group(0) for m in EMAIL.finditer(text) if not ALLOWED_EMAIL.search(m.group(0))][:3]
    if HOST_PATTERN.search(text) or any(re.search(r"" + re.escape(h) + r"", text) for h in hosts):
        found.append("computer name")
    if term_pattern and term_pattern.search(text):
        found.append("redaction term")
    return found


def markdown_transcript(jsonl: str) -> str:
    """Readable view: user prompts and Claude's text replies; tool calls shown by name only."""
    lines = ["# Claude Code session (redacted)", ""]
    for raw in jsonl.splitlines():
        try:
            entry = json.loads(raw)
        except json.JSONDecodeError:
            continue
        kind = entry.get("type")
        message = entry.get("message") or {}
        content = message.get("content")
        stamp = entry.get("timestamp", "")
        if kind == "user":
            if isinstance(content, str) and content.strip():
                lines += [f"## User ({stamp})", "", content.strip(), ""]
            elif isinstance(content, list):
                texts = [c.get("text", "") for c in content if isinstance(c, dict) and c.get("type") == "text"]
                if any(t.strip() for t in texts):
                    lines += [f"## User ({stamp})", "", "\n".join(t.strip() for t in texts if t.strip()), ""]
        elif kind == "assistant" and isinstance(content, list):
            parts = []
            for c in content:
                if not isinstance(c, dict):
                    continue
                if c.get("type") == "text" and c.get("text", "").strip():
                    parts.append(c["text"].strip())
                elif c.get("type") == "tool_use":
                    parts.append(f"*[tool: {c.get('name', '?')}]*")
            if parts:
                lines += [f"## Claude ({stamp})", "", "\n\n".join(parts), ""]
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--account", default="skdreamdev-src")
    args = parser.parse_args()

    real_repo = Path(os.path.realpath(REPO))
    projects = Path.home() / ".claude" / "projects"
    wanted = {sanitize(str(real_repo)).lower(), sanitize(str(real_repo.parent)).lower()}
    folders = [p for p in projects.iterdir() if p.is_dir() and p.name.lower() in wanted] if projects.is_dir() else []
    sessions = sorted(f for folder in folders for f in folder.glob("*.jsonl"))
    if not sessions:
        print("No Claude session logs found for this project; nothing to export.")
        return 0

    keep_accounts = {args.account.lower()} | commit_authors()
    terms = folder_words(real_repo) | private_repo_names(args.account) | other_accounts(keep_accounts) | extra_terms()
    terms |= {folder.name for folder in folders}  # the sanitized project-folder name itself
    terms = expand_terms(terms)
    hosts = {h for h in (os.environ.get("COMPUTERNAME", ""), os.environ.get("CLIENTNAME", ""))
             if len(h) >= 3 and h.lower() not in GENERIC_HOSTS}

    OUT_DIR.mkdir(exist_ok=True)
    pending: dict[Path, str] = {}
    for session in sessions:
        original = session.read_text(encoding="utf-8", errors="replace")
        session_pattern = build_term_pattern(terms | email_local_parts(original))
        text = redact(original, session_pattern, hosts)
        markdown = markdown_transcript(text)
        for name, body in ((session.stem + ".jsonl", text), (session.stem + ".md", markdown)):
            problems = leaks(body, session_pattern, hosts)
            if problems:
                print(f"ERROR: redaction incomplete in {name}: {', '.join(problems)}; nothing written.")
                return 1
            pending[OUT_DIR / name] = body

    for path, body in pending.items():
        path.write_text(body, encoding="utf-8", newline="\n")
    print(f"Exported {len(sessions)} session log(s) to {OUT_DIR.relative_to(REPO)} with {len(terms)} redaction term(s).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
