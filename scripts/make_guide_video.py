#!/usr/bin/env python3
"""Make a video guide from a Physica.RecordGuide recording ("controls" or "explainer").

Usage: python -I scripts/make_guide_video.py <recording dir with frames/ and guide.json> <output dir>

Writes to the output dir, for the controls video (explainer: PHYSICA_E_mc2_Explained.*):
  PHYSICA_How_To_Use.mp4   title cards + the recorded visit + a summary (H.264, 20 fps, no sound)
  PHYSICA_How_To_Use.jpg   poster image
  PHYSICA_How_To_Use.srt   the captions as subtitles (the video also shows them on screen)

Text cards use Roboto from the Unreal Engine install (Apache License 2.0). Needs Pillow and ffmpeg.
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT, FPS = 1600, 900, 20
BACKGROUND = (11, 15, 20)      # UI token Background
SURFACE = (29, 37, 48)         # SurfaceRaised
TEXT = (242, 245, 248)         # TextPrimary
SECONDARY = (184, 194, 204)    # TextSecondary
FOCUS = (255, 209, 102)        # Focus
FONT_DIRS = [Path(os.environ.get("PHYSICA_UE_ROOT", r"C:\Program Files\Epic Games\UE_5.8")) / "Engine/Content/Slate/Fonts"]


def font(weight: str, size: int) -> ImageFont.FreeTypeFont:
    for folder in FONT_DIRS:
        path = folder / f"Roboto-{weight}.ttf"
        if path.is_file():
            return ImageFont.truetype(str(path), size)
    raise SystemExit("Roboto not found; set PHYSICA_UE_ROOT to the Unreal Engine 5.8 folder")


def wrap(draw: ImageDraw.ImageDraw, text: str, face, width: int) -> list[str]:
    lines, line = [], ""
    for word in text.split():
        candidate = f"{line} {word}".strip()
        if draw.textlength(candidate, font=face) <= width:
            line = candidate
        else:
            lines.append(line)
            line = word
    if line:
        lines.append(line)
    return lines


def key(draw: ImageDraw.ImageDraw, x: int, y: int, label: str, face) -> int:
    """Draws a key cap; returns its right edge."""
    w = int(draw.textlength(label, font=face)) + 28
    draw.rounded_rectangle((x, y, x + w, y + 46), radius=8, fill=SURFACE, outline=SECONDARY, width=2)
    draw.text((x + 14, y + 7), label, font=face, fill=TEXT)
    return x + w


def card(title: str, lines: list, footer: str = "") -> Image.Image:
    """A text card. Each line is text, or (label, text) for a two-column row whose label may hold [keys]."""
    image = Image.new("RGB", (WIDTH, HEIGHT), BACKGROUND)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, WIDTH, 10), fill=FOCUS)
    draw.text((110, 90), title, font=font("Bold", 64), fill=FOCUS)
    body, label_face, key_face = font("Regular", 36), font("Bold", 34), font("Bold", 28)
    y = 210
    for line in lines:
        if isinstance(line, tuple):
            label, text = line
            draw.text((110, y + 4), label, font=label_face, fill=TEXT)
            x = 560
            for part in text.split("|"):
                part = part.strip()
                if part.startswith("[") and part.endswith("]"):
                    x = key(draw, x, y, part[1:-1], key_face) + 12
                else:
                    draw.text((x, y + 4), part, font=body, fill=SECONDARY)
                    x += int(draw.textlength(part, font=body)) + 12
            y += 74
        else:
            for wrapped in wrap(draw, line, body, WIDTH - 220):
                draw.text((110, y), wrapped, font=body, fill=TEXT)
                y += 52
            y += 22
    if footer:
        draw.text((110, HEIGHT - 110), footer, font=font("Regular", 28), fill=SECONDARY)
    return image


def title_card() -> Image.Image:
    image = Image.new("RGB", (WIDTH, HEIGHT), BACKGROUND)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, WIDTH, 10), fill=FOCUS)
    draw.text((110, 250), "PHYSICA", font=font("Bold", 120), fill=FOCUS)
    draw.text((110, 400), "How to use the E = mc\u00b2 exhibit", font=font("Bold", 64), fill=TEXT)
    draw.text((110, 500), "A two-minute guide. There is no sound: read the captions.", font=font("Regular", 36), fill=SECONDARY)
    return image


CARDS_BEFORE = [
    (title_card, 4.0, "PHYSICA: how to use the E = mc\u00b2 exhibit. There is no sound: read the captions."),
    (lambda: card("Start the program", [
        "1.  Open the PHYSICA folder: D:\\PHYSICA",
        "2.  Double-click  Play PHYSICA.bat",
        "3.  Wait about 30 seconds (longer the first time). A window opens in front of the exhibit.",
        "To stop, close the window.",
    ], "It runs on this PC through the Unreal Editor program; there is no installer yet."), 9.0,
     "Start: open D:\\PHYSICA, double-click Play PHYSICA.bat, wait about 30 seconds. To stop, close the window."),
]

CARDS_AFTER = [
    (lambda: card("Controls at a glance", [
        ("Look around", "hold the right mouse button | + move the mouse"),
        ("Walk", "[W] [A] [S] [D] | or the arrow keys"),
        ("Point at a control", "move the mouse over a dial or button"),
        ("Press it", "left-click | or | [E]"),
        ("Turn a dial", "mouse wheel | or hold the left button and drag sideways"),
        ("Mass dial", "click it to choose which mass it changes"),
        ("Panel on the right", "click its buttons, or type a number and press | [Enter]"),
        ("Gamepad", "left stick walk, right stick look, A press, d-pad turn"),
    ]), 12.0, "Controls: look with the right mouse button, walk with W A S D, point and left-click, turn dials with the mouse wheel."),
    (lambda: card("Good to know", [
        "Every number is calculated for real: E = m \u00d7 c\u00b2, with c = 299,792,458 m/s.",
        "Rest energy: the energy equivalent of a mass. Reaction mode: the energy released when the total mass goes down.",
        "This is a work-in-progress build: no sound and no VR headset mode yet, and the science text still waits for a physics reviewer.",
    ]), 9.0, "Every number is calculated for real. This is a work-in-progress build: no sound or VR headset mode yet."),
]


def explainer_title() -> Image.Image:
    image = Image.new("RGB", (WIDTH, HEIGHT), BACKGROUND)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, WIDTH, 10), fill=FOCUS)
    draw.text((110, 250), "E = mc\u00b2", font=font("Bold", 120), fill=FOCUS)
    draw.text((110, 400), "explained in plain words", font=font("Bold", 64), fill=TEXT)
    draw.text((110, 500), "With PHYSICA's guided tour. There is no sound: read the text on screen.", font=font("Regular", 36), fill=SECONDARY)
    return image


# The idea in one minute: only the lesson's own statements (LES-REL-001) and exact conversions
# (c is exact; c squared = 8.988 x 10^16 m^2/s^2; 1 kWh = 3.6 x 10^6 J).
EXPLAINER_BEFORE = [
    (explainer_title, 4.0, "E = mc\u00b2 explained in plain words, with PHYSICA's guided tour. There is no sound."),
    (lambda: card("The idea in one minute", [
        "E = mc\u00b2 says how much energy a mass is equivalent to. E is energy, m is mass, c is the speed of light.",
        "c is 299,792,458 metres every second, and the formula squares it: about 90 quadrillion. So even 1 gram of mass is equivalent to about 90 trillion joules, as much as 25 million kilowatt-hours of electricity.",
        "But everyday things do not release that energy. A reaction releases energy only from the small amount by which the total mass goes down. The rest of the mass is still there.",
    ]), 16.0, "E = mc\u00b2 says how much energy a mass is equivalent to. 1 gram is equivalent to about 90 trillion joules, but a reaction releases only the energy of the small mass it loses."),
]

EXPLAINER_AFTER = [
    (lambda: card("Try it yourself", [
        "1.  Open D:\\PHYSICA and double-click  Play PHYSICA.bat",
        "2.  Click  Start the guided tour  on the left of the screen.",
        "3.  Follow the steps. If a step is hard, click  Do it for me.",
        "Under every result, \"What this means\" puts the number in everyday terms.",
    ]), 9.0, "Try it yourself: double-click Play PHYSICA.bat, then click Start the guided tour."),
]

VIDEOS = {
    "controls": ("PHYSICA_How_To_Use", CARDS_BEFORE, CARDS_AFTER, 5),
    "explainer": ("PHYSICA_E_mc2_Explained", EXPLAINER_BEFORE, EXPLAINER_AFTER, 4),
}


def srt_time(seconds: float) -> str:
    ms = int(round(seconds * 1000))
    return f"{ms // 3600000:02d}:{ms // 60000 % 60:02d}:{ms // 1000 % 60:02d},{ms % 1000:03d}"


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    recording, out = Path(sys.argv[1]), Path(sys.argv[2])
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        raise SystemExit("ffmpeg not found on PATH")
    guide = json.loads((recording / "guide.json").read_text(encoding="utf-8"))
    base, cards_before, cards_after, poster_step = VIDEOS[guide.get("video", "controls")]
    frames = sorted((recording / "frames").glob("frame_*.png"))
    if not frames or len(frames) != guide["frames_requested"]:
        raise SystemExit(f"expected {guide['frames_requested']} frames, found {len(frames)}")
    out.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        # One evenly numbered sequence at FPS: each card repeated for its duration, every recorded
        # frame normalised to WIDTH x HEIGHT RGB. (Mixing sizes or formats in ffmpeg's concat input
        # lost the cards' durations.)
        subtitles, count = [], 0

        def emit(image: Image.Image, copies: int) -> None:
            nonlocal count
            first = tmp / f"{count:06d}.png"
            image.save(first)
            for extra in range(1, copies):
                os.link(first, tmp / f"{count + extra:06d}.png")
            count += copies

        def add_card(make, seconds: float, caption: str) -> None:
            start = count / FPS
            emit(make(), round(seconds * FPS))
            subtitles.append((start, count / FPS, caption))

        for make, seconds, caption in cards_before:
            add_card(make, seconds, caption)
        visit_start = count / FPS
        for frame in frames:
            image = Image.open(frame).convert("RGB")
            if image.size != (WIDTH, HEIGHT):
                image = image.resize((WIDTH, HEIGHT), Image.LANCZOS)
            emit(image, 1)
        steps = guide["steps"]
        for index, step in enumerate(steps):
            end = steps[index + 1]["start_s"] if index + 1 < len(steps) else len(frames) / FPS
            subtitles.append((visit_start + step["start_s"], visit_start + end, step["caption"]))
        for make, seconds, caption in cards_after:
            add_card(make, seconds, caption)
        clock = count / FPS

        video = out / f"{base}.mp4"
        subprocess.run([ffmpeg, "-y", "-loglevel", "error", "-framerate", str(FPS), "-i", str(tmp / "%06d.png"),
                        "-c:v", "libx264", "-preset", "slow", "-crf", "22", "-pix_fmt", "yuv420p",
                        "-movflags", "+faststart", str(video)], check=True)

    poster = Image.open(frames[min(len(frames) - 1, int((steps[poster_step]["start_s"] + 5.0) * FPS))]).convert("RGB")
    poster.save(out / f"{base}.jpg", quality=88)
    with (out / f"{base}.srt").open("w", encoding="utf-8") as handle:
        for number, (start, end, text) in enumerate(subtitles, start=1):
            handle.write(f"{number}\n{srt_time(start)} --> {srt_time(end)}\n{text}\n\n")
    size = video.stat().st_size / 1e6
    print(f"{video} ({clock:.0f} s, {size:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
