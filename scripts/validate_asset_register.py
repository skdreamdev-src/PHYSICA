#!/usr/bin/env python3
"""Validate required provenance columns in PHYSICA ASSET_REGISTER.csv."""
from pathlib import Path
import csv
import sys

REQUIRED = [
    "Asset_ID", "Title", "Creator", "Source_URL", "License", "License_URL",
    "Downloaded_Date", "File_Path", "Usage_Location", "Approval_Status"
]


def main() -> int:
    path = (Path(sys.argv[1]) if len(sys.argv) > 1 else
            Path(__file__).resolve().parents[1] / "docs" / "assets" / "ASSET_REGISTER.csv")
    if not path.exists():
        print(f"ERROR: register not found: {path}")
        return 2
    errors = []
    with path.open(newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        missing_cols = [col for col in REQUIRED if col not in (reader.fieldnames or [])]
        if missing_cols:
            print("ERROR: missing columns: " + ", ".join(missing_cols))
            return 2
        for line, row in enumerate(reader, start=2):
            if not any((value or "").strip() for value in row.values()):
                continue
            for col in REQUIRED:
                if not (row.get(col) or "").strip():
                    errors.append(f"line {line}: {col} is blank")
            status = (row.get("Approval_Status") or "").strip().lower()
            if status and status not in {"approved", "pending", "rejected", "not_applicable"}:
                errors.append(f"line {line}: invalid Approval_Status '{status}'")
    if errors:
        print("ASSET REGISTER VALIDATION FAILED")
        for error in errors:
            print("- " + error)
        return 1
    print("Asset register structure valid. This script does not verify external license truth or URL availability.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
