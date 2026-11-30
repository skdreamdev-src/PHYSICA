"""Unit tests for physica_registers (P1-014: the validator must catch incomplete records).

Run: python -m unittest discover -s scripts/tests -t scripts
"""
from __future__ import annotations

import csv
import datetime as dt
import tempfile
import unittest
from pathlib import Path

import physica_registers as registers

TODAY = dt.date(2026, 11, 30)
GOOD_HASH = "a" * 64


def asset_row(**overrides: str) -> dict[str, str]:
    row = {
        "Asset_ID": "AST-0001",
        "Title": "Brushed steel panel",
        "Creator": "Example Creator",
        "Source_URL": "https://example.org/assets/steel",
        "License": "CC0-1.0",
        "License_URL": "https://creativecommons.org/publicdomain/zero/1.0/",
        "Attribution_Text": "",
        "Downloaded_Date": "2026-11-29",
        "Source_SHA256": GOOD_HASH,
        "File_Path": "Art/ThirdParty/steel/steel.png",
        "Modification_Notes": "none",
        "Usage_Location": "Atrium floor trim",
        "Approval_Status": "approved",
        "Reviewer": "Owner",
    }
    row.update(overrides)
    return row


def audio_row(**overrides: str) -> dict[str, str]:
    row = {
        "Audio_ID": "AUD-0001",
        "Title": "REL-001 narration, line 1",
        "Creator_or_Performer": "Narrator Name",
        "Source_URL_or_Contract": "contracts/narrator-2026.pdf",
        "License_or_Rights": "Commissioned, all rights assigned",
        "Attribution": "",
        "Language": "en",
        "Duration": "00:00:07",
        "File_Path": "Audio/ThirdParty/vo/rel001_001.wav",
        "Script_or_Cue_Sheet": "docs/lessons/REL-001_script.md",
        "Subtitles_Path": "Physica/Content/Subtitles/en/rel001_001.srt",
        "Mix_Version": "v1",
        "Approval_Status": "approved",
        "Reviewer": "Owner",
    }
    row.update(overrides)
    return row


class RegisterTestCase(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS, [])
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS, [])

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def write_csv(self, relative: Path, columns: list[str], rows: list[dict[str, str]]) -> None:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("w", newline="", encoding="utf-8") as handle:
            writer = csv.DictWriter(handle, fieldnames=columns)
            writer.writeheader()
            writer.writerows(rows)

    def touch(self, relative: str) -> None:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"x")

    def check(self) -> registers.Report:
        return registers.check_repository(self.root, today=TODAY)

    def assertErrorContains(self, report: registers.Report, fragment: str) -> None:
        self.assertTrue(any(fragment in error for error in report.errors),
                        f"no error containing {fragment!r}; errors were: {report.errors}")


class EmptyAndCompleteRegisters(RegisterTestCase):
    def test_empty_registers_are_valid(self) -> None:
        self.assertEqual(self.check().errors, [])

    def test_complete_approved_rows_are_valid(self) -> None:
        self.touch("Art/ThirdParty/steel/steel.png")
        self.touch("Audio/ThirdParty/vo/rel001_001.wav")
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS, [asset_row()])
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS, [audio_row()])
        self.assertEqual(self.check().errors, [])

    def test_missing_register_file_is_reported(self) -> None:
        (self.root / registers.AUDIO_REGISTER).unlink()
        self.assertErrorContains(self.check(), "register file not found")

    def test_missing_column_is_reported(self) -> None:
        self.write_csv(registers.ASSET_REGISTER, [c for c in registers.ASSET_COLUMNS if c != "Source_SHA256"], [])
        self.assertErrorContains(self.check(), "missing columns: Source_SHA256")


class IncompleteAssetRecords(RegisterTestCase):
    def assertRowError(self, fragment: str, create_file: bool = True, **overrides: str) -> None:
        if create_file:
            self.touch(overrides.get("File_Path", "Art/ThirdParty/steel/steel.png"))
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS, [asset_row(**overrides)])
        self.assertErrorContains(self.check(), fragment)

    def test_blank_creator(self) -> None:
        self.assertRowError("Creator is blank", Creator="")

    def test_blank_source_hash(self) -> None:
        self.assertRowError("Source_SHA256 is blank", Source_SHA256="")

    def test_malformed_hash(self) -> None:
        self.assertRowError("Source_SHA256 must be 64 hexadecimal", Source_SHA256="abc123")

    def test_url_must_be_http(self) -> None:
        self.assertRowError("Source_URL 'polyhaven' must be an http(s) URL", Source_URL="polyhaven")

    def test_date_format(self) -> None:
        self.assertRowError("must be YYYY-MM-DD", Downloaded_Date="30/11/2026")

    def test_future_date(self) -> None:
        self.assertRowError("is in the future", Downloaded_Date="2027-01-01")

    def test_attribution_required_for_cc_by(self) -> None:
        self.assertRowError("Attribution_Text is required", License="CC-BY-4.0", Attribution_Text="")

    def test_non_commercial_cannot_be_approved(self) -> None:
        self.assertRowError("interim commercial-use policy", License="CC-BY-NC-4.0", Attribution_Text="Example")

    def test_personal_use_cannot_be_approved(self) -> None:
        self.assertRowError("interim commercial-use policy", License="Fab Standard (Personal)")

    def test_restricted_licence_may_be_pending(self) -> None:
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS,
                       [asset_row(License="CC-BY-NC-4.0", Attribution_Text="Example", Approval_Status="pending", Reviewer="")])
        self.touch("Art/ThirdParty/steel/steel.png")
        self.assertEqual(self.check().errors, [])

    def test_invalid_status(self) -> None:
        self.assertRowError("Approval_Status 'ok' must be one of", Approval_Status="ok")

    def test_reviewer_required_when_approved(self) -> None:
        self.assertRowError("Reviewer is required", Reviewer="")

    def test_approved_file_must_exist(self) -> None:
        self.assertRowError("does not exist", create_file=False)

    def test_absolute_path_rejected(self) -> None:
        self.assertRowError("must be relative", create_file=False, File_Path="C:/assets/steel.png")

    def test_duplicate_ids(self) -> None:
        self.touch("Art/ThirdParty/steel/steel.png")
        self.touch("Art/ThirdParty/steel/steel_n.png")
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS,
                       [asset_row(), asset_row(File_Path="Art/ThirdParty/steel/steel_n.png")])
        self.assertErrorContains(self.check(), "duplicate Asset_ID 'AST-0001'")


class IncompleteAudioRecords(RegisterTestCase):
    def test_approved_speech_needs_subtitles(self) -> None:
        self.touch("Audio/ThirdParty/vo/rel001_001.wav")
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS, [audio_row(Subtitles_Path="")])
        self.assertErrorContains(self.check(), "Subtitles_Path is required for approved speech")

    def test_music_does_not_need_subtitles(self) -> None:
        self.touch("Audio/ThirdParty/music/atrium_bed.wav")
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS,
                       [audio_row(Language="zxx", Subtitles_Path="", Script_or_Cue_Sheet="",
                                  File_Path="Audio/ThirdParty/music/atrium_bed.wav")])
        self.assertEqual(self.check().errors, [])

    def test_approved_audio_needs_mix_version(self) -> None:
        self.touch("Audio/ThirdParty/vo/rel001_001.wav")
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS, [audio_row(Mix_Version="")])
        self.assertErrorContains(self.check(), "Mix_Version is required")

    def test_blank_rights(self) -> None:
        self.touch("Audio/ThirdParty/vo/rel001_001.wav")
        self.write_csv(registers.AUDIO_REGISTER, registers.AUDIO_COLUMNS, [audio_row(License_or_Rights="")])
        self.assertErrorContains(self.check(), "License_or_Rights is blank")


class MissingProvenance(RegisterTestCase):
    def test_unregistered_third_party_file(self) -> None:
        self.touch("Physica/Content/ThirdParty/Kit/SM_Bench.uasset")
        self.assertErrorContains(self.check(), "Physica/Content/ThirdParty/Kit/SM_Bench.uasset: third-party file has no register row")

    def test_licence_notice_files_are_not_assets(self) -> None:
        self.touch("Art/ThirdParty/steel/LICENSE.txt")
        self.touch("Art/ThirdParty/steel/README.md")
        self.assertEqual(self.check().errors, [])

    def test_registered_file_is_covered(self) -> None:
        self.touch("Art/ThirdParty/steel/steel.png")
        self.write_csv(registers.ASSET_REGISTER, registers.ASSET_COLUMNS, [asset_row()])
        self.assertEqual(self.check().errors, [])


class LicenceClassification(unittest.TestCase):
    def test_restricted(self) -> None:
        for licence in ("CC-BY-NC-4.0", "CC BY-NC-SA 4.0", "CC-BY-ND-4.0", "Fab Standard (Personal)", "Editorial use only", "Non-commercial"):
            self.assertTrue(registers.is_restricted_licence(licence), licence)

    def test_not_restricted(self) -> None:
        for licence in ("CC0-1.0", "CC-BY-4.0", "CC BY-SA 4.0", "Fab Standard (Professional)", "Commissioned, all rights assigned"):
            self.assertFalse(registers.is_restricted_licence(licence), licence)

    def test_attribution(self) -> None:
        self.assertTrue(registers.requires_attribution("CC-BY-4.0"))
        self.assertTrue(registers.requires_attribution("CC BY-SA 4.0"))
        self.assertFalse(registers.requires_attribution("CC0-1.0"))


if __name__ == "__main__":
    unittest.main()
