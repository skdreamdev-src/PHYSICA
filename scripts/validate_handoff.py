#!/usr/bin/env python3
"""Run structural checks on the PHYSICA Claude Code handoff package."""
from __future__ import annotations

import csv
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
REQUIRED_FILES = [
    "README.md", "CLAUDE.md", "PROJECT_STATUS.md",
    "docs/00_PROJECT_CHARTER.md", "docs/01_MASTER_PRODUCTION_BIBLE.md",
    "docs/04_AUDIO_VOICE_BIBLE.md", "docs/06_PC_VR_DESIGN.md",
    "docs/07_TECHNICAL_ARCHITECTURE.md", "docs/08_SCIENTIFIC_VALIDATION.md",
    "docs/experiments/EXP-REL-001_MASS_ENERGY_OBSERVATORY.md",
    "docs/assets/CUSTOM_MODEL_BRIEFS.md", "planning/IMPLEMENTATION_BACKLOG.csv",
    "planning/ACCEPTANCE_MATRIX.csv", "planning/CLAUDE_CODE_PHASE_PROMPTS.md",
]


def main() -> int:
    errors: list[str] = []
    for rel in REQUIRED_FILES:
        if not (ROOT / rel).is_file():
            errors.append(f"Missing required file: {rel}")

    json_files = sorted((ROOT / "config").rglob("*.json"))
    for path in json_files:
        try:
            with path.open(encoding="utf-8") as handle:
                json.load(handle)
        except Exception as exc:  # noqa: BLE001 - validation report
            errors.append(f"Invalid JSON {path.relative_to(ROOT)}: {exc}")

    csv_files = sorted(ROOT.rglob("*.csv"))
    for path in csv_files:
        try:
            with path.open(encoding="utf-8-sig", newline="") as handle:
                rows = list(csv.reader(handle))
            if not rows or len(rows[0]) < 2:
                errors.append(f"CSV has no valid header: {path.relative_to(ROOT)}")
        except Exception as exc:  # noqa: BLE001 - validation report
            errors.append(f"Invalid CSV {path.relative_to(ROOT)}: {exc}")

    world_registry = ROOT / "config/world_registry.json"
    if world_registry.exists():
        data = json.loads(world_registry.read_text(encoding="utf-8"))
        worlds = data.get("worlds", []) if isinstance(data, dict) else []
        if len(worlds) != 8:
            errors.append(f"Expected 8 worlds in registry, found {len(worlds)}")

    backlog = ROOT / "planning/IMPLEMENTATION_BACKLOG.csv"
    if backlog.exists():
        with backlog.open(encoding="utf-8-sig", newline="") as handle:
            rows = list(csv.DictReader(handle))
        ids = [row.get("ID", "").strip() for row in rows]
        if not rows:
            errors.append("Implementation backlog is empty")
        if len(ids) != len(set(ids)):
            errors.append("Implementation backlog contains duplicate IDs")
        if any(not row.get("Definition_of_Done", "").strip() for row in rows):
            errors.append("Some backlog rows lack Definition_of_Done")

    if errors:
        print("PHYSICA HANDOFF VALIDATION FAILED")
        for error in errors:
            print(f"- {error}")
        return 1

    print("PHYSICA handoff structure valid")
    print(f"Required files checked: {len(REQUIRED_FILES)}")
    print(f"JSON files parsed: {len(json_files)}")
    print(f"CSV files parsed: {len(csv_files)}")
    print("World registry: 8 worlds")
    print("Implementation backlog: unique IDs and definitions of done present")
    print("Note: this structural check does not verify external license terms, runtime builds, visual quality, audio quality or scientific review completion.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
