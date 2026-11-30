"""Provenance checks for PHYSICA's asset and audio registers (backlog P1-014).

The registers are the project's licence evidence (CLAUDE.md 1.2 and 1.4). This module
checks that every row is complete and self-consistent, that approved rows meet the
interim licence policy (Documentation/DECISIONS.md D-008), and that no third-party
file sits in the repository without a register row.

It cannot confirm that a licence is what the row says it is; a human still reads the
licence on the asset's page. Standard library only.
"""
from __future__ import annotations

import csv
import datetime as _dt
import re
from dataclasses import dataclass, field
from pathlib import Path

ASSET_REGISTER = Path("docs/assets/ASSET_REGISTER.csv")
AUDIO_REGISTER = Path("docs/assets/AUDIO_ASSET_REGISTER.csv")

# Folders where downloaded third-party files must live. Every file in them needs a row.
THIRD_PARTY_DIRS = (
    Path("Art/ThirdParty"),
    Path("Audio/ThirdParty"),
    Path("Physica/Content/ThirdParty"),
)
# Licence and notice files that travel with an asset are not assets themselves.
NOTICE_FILE = re.compile(r"^(licen[cs]e|readme|attribution|notice|credits)([._-].*)?$", re.IGNORECASE)

APPROVAL_STATES = {"approved", "pending", "rejected", "not_applicable"}

ASSET_COLUMNS = [
    "Asset_ID", "Title", "Creator", "Source_URL", "License", "License_URL", "Attribution_Text",
    "Downloaded_Date", "Source_SHA256", "File_Path", "Modification_Notes", "Usage_Location",
    "Approval_Status", "Reviewer",
]
ASSET_ALWAYS_REQUIRED = [
    "Asset_ID", "Title", "Creator", "Source_URL", "License", "License_URL", "Downloaded_Date",
    "Source_SHA256", "File_Path", "Modification_Notes", "Usage_Location", "Approval_Status",
]

AUDIO_COLUMNS = [
    "Audio_ID", "Title", "Creator_or_Performer", "Source_URL_or_Contract", "License_or_Rights",
    "Attribution", "Language", "Duration", "File_Path", "Script_or_Cue_Sheet", "Subtitles_Path",
    "Mix_Version", "Approval_Status", "Reviewer",
]
AUDIO_ALWAYS_REQUIRED = [
    "Audio_ID", "Title", "Creator_or_Performer", "Source_URL_or_Contract", "License_or_Rights",
    "Language", "Duration", "File_Path", "Approval_Status",
]
# Language values that mean "no speech" (music, ambience, SFX). ISO 639 "zxx" = no linguistic content.
NO_SPEECH = {"n/a", "na", "none", "zxx", "-"}

# Licence terms that block an *approved* row under the interim policy (D-008): a commercial
# release must stay possible, so non-commercial, no-derivatives and personal/editorial-only
# terms cannot be approved. Pending rows may carry them while being evaluated.
RESTRICTED_TOKENS = {"NC", "ND", "NONCOMMERCIAL", "NODERIVATIVES", "NODERIVS", "PERSONAL", "EDITORIAL"}
RESTRICTED_PHRASES = ("NON COMMERCIAL", "NO DERIVATIVES", "PERSONAL USE", "EDITORIAL USE")

SHA256 = re.compile(r"^[0-9a-fA-F]{64}$")
URL = re.compile(r"^https?://\S+$")


@dataclass
class Report:
    errors: list[str] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)

    def error(self, where: str, message: str) -> None:
        self.errors.append(f"{where}: {message}")

    def warning(self, where: str, message: str) -> None:
        self.warnings.append(f"{where}: {message}")


def _licence_tokens(licence: str) -> set[str]:
    return {token for token in re.split(r"[^A-Za-z0-9]+", licence.upper()) if token}


def is_restricted_licence(licence: str) -> bool:
    upper = re.sub(r"[^A-Z0-9]+", " ", licence.upper())
    return bool(_licence_tokens(licence) & RESTRICTED_TOKENS) or any(phrase in upper for phrase in RESTRICTED_PHRASES)


def requires_attribution(licence: str) -> bool:
    """CC BY family (including BY-SA) and anything that says attribution is required."""
    return "BY" in _licence_tokens(licence) or "ATTRIBUTION" in licence.upper()


def _read_rows(path: Path, expected_columns: list[str], report: Report) -> list[tuple[int, dict[str, str]]]:
    where = path.as_posix()
    if not path.is_file():
        report.error(where, "register file not found")
        return []
    with path.open(newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        columns = reader.fieldnames or []
        missing = [column for column in expected_columns if column not in columns]
        if missing:
            report.error(where, "missing columns: " + ", ".join(missing))
            return []
        rows = []
        for line, row in enumerate(reader, start=2):
            values = {key: (value or "").strip() for key, value in row.items() if key is not None}
            if any(values.values()):
                rows.append((line, values))
        return rows


def _check_common(where: str, row: dict[str, str], id_column: str, seen: dict[str, str], report: Report) -> str:
    row_id = row.get(id_column, "")
    if row_id:
        if row_id in seen:
            report.error(where, f"duplicate {id_column} '{row_id}' (also at {seen[row_id]})")
        else:
            seen[row_id] = where
    status = row.get("Approval_Status", "").lower()
    if status and status not in APPROVAL_STATES:
        report.error(where, f"Approval_Status '{status}' must be one of {', '.join(sorted(APPROVAL_STATES))}")
    if status in {"approved", "rejected"} and not row.get("Reviewer"):
        report.error(where, f"Reviewer is required when Approval_Status is {status}")
    return status


def _check_file(where: str, root: Path, file_path: str, status: str, report: Report) -> None:
    if not file_path:
        return
    candidate = Path(file_path)
    if candidate.is_absolute():
        report.error(where, f"File_Path '{file_path}' must be relative to the repository root")
    elif status == "approved" and not (root / candidate).is_file():
        report.error(where, f"File_Path '{file_path}' does not exist")


def check_asset_register(root: Path, path: Path, report: Report, today: _dt.date) -> set[str]:
    """Validates ASSET_REGISTER.csv. Returns the repository-relative file paths it covers."""
    covered: set[str] = set()
    seen: dict[str, str] = {}
    for line, row in _read_rows(path, ASSET_COLUMNS, report):
        where = f"{path.as_posix()}:{line}"
        for column in ASSET_ALWAYS_REQUIRED:
            if not row.get(column):
                report.error(where, f"{column} is blank")
        status = _check_common(where, row, "Asset_ID", seen, report)

        for column in ("Source_URL", "License_URL"):
            value = row.get(column, "")
            if value and not URL.match(value):
                report.error(where, f"{column} '{value}' must be an http(s) URL")

        downloaded = row.get("Downloaded_Date", "")
        if downloaded:
            try:
                if _dt.date.fromisoformat(downloaded) > today:
                    report.error(where, f"Downloaded_Date {downloaded} is in the future")
            except ValueError:
                report.error(where, f"Downloaded_Date '{downloaded}' must be YYYY-MM-DD")

        digest = row.get("Source_SHA256", "")
        if digest and not SHA256.match(digest):
            report.error(where, "Source_SHA256 must be 64 hexadecimal characters")

        licence = row.get("License", "")
        if licence and requires_attribution(licence) and not row.get("Attribution_Text"):
            report.error(where, f"Attribution_Text is required for licence '{licence}'")
        if status == "approved" and licence and is_restricted_licence(licence):
            report.error(where, f"licence '{licence}' cannot be approved under the interim commercial-use policy (DECISIONS D-008)")

        _check_file(where, root, row.get("File_Path", ""), status, report)
        if row.get("File_Path"):
            covered.add(Path(row["File_Path"]).as_posix())
    return covered


def check_audio_register(root: Path, path: Path, report: Report) -> set[str]:
    """Validates AUDIO_ASSET_REGISTER.csv. Returns the repository-relative file paths it covers."""
    covered: set[str] = set()
    seen: dict[str, str] = {}
    for line, row in _read_rows(path, AUDIO_COLUMNS, report):
        where = f"{path.as_posix()}:{line}"
        for column in AUDIO_ALWAYS_REQUIRED:
            if not row.get(column):
                report.error(where, f"{column} is blank")
        status = _check_common(where, row, "Audio_ID", seen, report)

        rights = row.get("License_or_Rights", "")
        if rights and requires_attribution(rights) and not row.get("Attribution"):
            report.error(where, f"Attribution is required for '{rights}'")
        if status == "approved":
            if rights and is_restricted_licence(rights):
                report.error(where, f"rights '{rights}' cannot be approved under the interim commercial-use policy (DECISIONS D-008)")
            if not row.get("Mix_Version"):
                report.error(where, "Mix_Version is required for approved audio")
            is_speech = row.get("Language", "").lower() not in NO_SPEECH
            if is_speech:
                # docs/04: narration needs an approved script and synchronised subtitles.
                for column in ("Script_or_Cue_Sheet", "Subtitles_Path"):
                    if not row.get(column):
                        report.error(where, f"{column} is required for approved speech")

        _check_file(where, root, row.get("File_Path", ""), status, report)
        if row.get("File_Path"):
            covered.add(Path(row["File_Path"]).as_posix())
    return covered


def check_unregistered_files(root: Path, covered: set[str], report: Report) -> None:
    """Every file under a third-party folder must appear in a register (missing provenance)."""
    for folder in THIRD_PARTY_DIRS:
        base = root / folder
        if not base.is_dir():
            continue
        for item in sorted(base.rglob("*")):
            if item.is_file() and not NOTICE_FILE.match(item.name):
                relative = item.relative_to(root).as_posix()
                if relative not in covered:
                    report.error(relative, "third-party file has no register row (missing provenance)")


def check_repository(root: Path, today: _dt.date | None = None,
                     asset_register: Path | None = None, audio_register: Path | None = None) -> Report:
    today = today or _dt.date.today()
    report = Report()
    covered = check_asset_register(root, root / (asset_register or ASSET_REGISTER), report, today)
    covered |= check_audio_register(root, root / (audio_register or AUDIO_REGISTER), report)
    check_unregistered_files(root, covered, report)
    return report
