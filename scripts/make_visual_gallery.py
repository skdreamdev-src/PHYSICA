#!/usr/bin/env python3
"""Turn a Capture-Showcase run into gallery assets for review (D-017).

For TestResults/visual-<stamp>/ it writes gallery/:
  * <shot>.jpg for each desktop and play shot (max 1600 px wide);
  * <pair>.jpg for each VR pair: left and right eye side by side (cross-check stereo);
  * gallery.json: one record per image with the manifest's camera and exhibit state.

Usage: python -I scripts/make_visual_gallery.py TestResults/visual-<stamp>
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

from PIL import Image

MAX_WIDTH = 1600
QUALITY = 86


def save_jpeg(image: Image.Image, path: Path) -> None:
    if image.width > MAX_WIDTH:
        image = image.resize((MAX_WIDTH, round(image.height * MAX_WIDTH / image.width)), Image.LANCZOS)
    image.convert("RGB").save(path, "JPEG", quality=QUALITY, optimize=True)


def record(shot: dict, file_name: str, **extra) -> dict:
    keys = ("description", "mode", "beam_tilt_deg", "panel_status", "panel_message", "fidelity", "inputs", "outputs",
            "equation", "eye_cm", "target_cm", "horizontal_fov_deg", "desktop_panel_shown", "arc_lit_segments",
            "arc_scale", "mass_dial_input", "carousel_yaw_deg", "console_min_text_deg", "material_slots",
            "material_slots_built", "pressed", "pointer_focus", "pawn", "map")
    entry = {"file": file_name, "name": shot["name"]}
    entry.update({k: shot[k] for k in keys if k in shot})
    entry.update(extra)
    return entry


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    run = Path(sys.argv[1]).resolve()
    out = run / "gallery"
    out.mkdir(exist_ok=True)
    entries = []
    renderer = None

    for set_name in ("desktop", "vr", "play"):
        manifest_path = run / set_name / "manifest.json"
        if not manifest_path.is_file():
            continue
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        renderer = renderer or f"{manifest.get('rhi', '?')} on {manifest.get('adapter', '?')}"
        shots = manifest["shots"]
        if set_name in ("desktop", "play"):
            for shot in shots:
                name = f"{shot['name']}.jpg"
                save_jpeg(Image.open(run / set_name / shot["file"]), out / name)
                entries.append(record(shot, name, set=set_name))
            continue
        # VR: pair <name>_L / <name>_R into one side-by-side image.
        by_pair: dict[str, dict[str, dict]] = {}
        for shot in shots:
            match = re.fullmatch(r"(.+)_([LR])", shot["name"])
            if match:
                by_pair.setdefault(match.group(1), {})[match.group(2)] = shot
        for pair, eyes in by_pair.items():
            if set(eyes) != {"L", "R"}:
                continue
            left = Image.open(run / set_name / eyes["L"]["file"])
            right = Image.open(run / set_name / eyes["R"]["file"])
            both = Image.new("RGB", (left.width + right.width, max(left.height, right.height)))
            both.paste(left, (0, 0))
            both.paste(right, (left.width, 0))
            name = f"{pair}.jpg"
            save_jpeg(both, out / name)
            shot = dict(eyes["L"], name=pair, description=eyes["L"]["description"].replace(" (left eye)", ""))
            entries.append(record(shot, name, set="vr", ipd_cm=manifest.get("ipd_cm")))

    (out / "gallery.json").write_text(json.dumps({"renderer": renderer, "images": entries}, indent=1, ensure_ascii=False),
                                      encoding="utf-8")
    print(f"{len(entries)} images -> {out}")
    return 0 if entries else 1


if __name__ == "__main__":
    sys.exit(main())
