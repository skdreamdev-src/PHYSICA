#!/usr/bin/env python3
"""Validate PHYSICA's asset and audio provenance registers (backlog P1-014).

Usage:
  python scripts/validate_asset_register.py            # both registers + unregistered-file scan
  python scripts/validate_asset_register.py PATH.csv   # one asset register only (original behaviour)

Exit codes: 0 valid, 1 validation errors, 2 register missing or malformed.
This script does not verify external licence truth or URL availability.
"""
from __future__ import annotations

import datetime
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import physica_registers as registers  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


def main(argv: list[str]) -> int:
    if len(argv) > 1:
        report = registers.Report()
        registers.check_asset_register(ROOT, Path(argv[1]).resolve(), report, datetime.date.today())
    else:
        report = registers.check_repository(ROOT)

    for warning in report.warnings:
        print("WARNING " + warning)
    if report.errors:
        print("PROVENANCE VALIDATION FAILED")
        for error in report.errors:
            print("- " + error)
        structural = any("register file not found" in e or "missing columns" in e for e in report.errors)
        return 2 if structural else 1

    print("Asset and audio registers valid; no unregistered third-party files.")
    print("Note: this does not verify external licence truth or URL availability.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
