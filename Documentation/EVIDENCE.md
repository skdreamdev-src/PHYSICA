# PHYSICA: evidence of progress

**Updated:** 2026-12-01 · **Exhibit:** REL-001 Mass-Energy Observatory (E = mc²) · **Code:** branch [`phase2/headless-slice`](https://github.com/skdreamdev-src/PHYSICA/tree/phase2/headless-slice)

Every image and video on this page was captured from the real game running in Unreal Engine 5.8.3 on Windows: the playable E = mc² exhibit, not a mock-up or concept art. The videos are scripted visits recorded frame by frame (`Physica.RecordGuide`), with title cards added. The visitor's own pointer presses the buttons and turns the dials. Nothing in the frames was edited.

The development PC has integrated Intel graphics and no VR headset, so these show the desktop version with blockout art and review lighting, not final visuals. [What is not done yet](#what-is-not-done-yet) lists the gaps.

## Videos

There is no sound: all text is on screen, and each video has a subtitle file next to it.

### 1. E = mc² explained in plain words (2 min 40 s)

The exhibit's guided tour from start to finish: what the letters mean, a first calculation, a question, doubling the mass, reaction mode and the recap.

![Preview of the explainer video: the guided tour, pressing Run, answering a question, and "Do it for me"](Evidence/2026-12-01/explainer_preview.gif)

[**Watch the full video (MP4, 3.8 MB)**](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_E_mc2_Explained.mp4) · [subtitles](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_E_mc2_Explained.srt)

### 2. How to use the program (1 min 55 s)

Looking around, walking to the console, pointing at controls, pressing Run, turning the Mass dial, switching to reaction mode, and Reset.

![Preview of the controls video: pointing at Run, pressing it, and turning the Mass dial with the mouse wheel](Evidence/2026-12-01/controls_preview.gif)

[**Watch the full video (MP4, 5.0 MB)**](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_How_To_Use.mp4) · [subtitles](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/Guide/PHYSICA_How_To_Use.srt)

On GitHub, click **View raw** or the download button to play an MP4.

## Screenshots: the guided tour

Full-size frames (1600 × 900) from the explainer video. Click an image to open it.

| | |
|---|---|
| [![Title card](Evidence/2026-12-01/E00_title_card.jpg)](Evidence/2026-12-01/E00_title_card.jpg) | [![The idea in one minute](Evidence/2026-12-01/E00_idea_in_one_minute.jpg)](Evidence/2026-12-01/E00_idea_in_one_minute.jpg) |
| Video title card | The idea in one minute: c² is about 90 quadrillion, so 1 g is equivalent to about 90 trillion joules, but a reaction releases only the energy of the mass it loses |
| [![Tour welcome](Evidence/2026-12-01/E01_tour_welcome.jpg)](Evidence/2026-12-01/E01_tour_welcome.jpg) | [![Words to know](Evidence/2026-12-01/E02_words_to_know.jpg)](Evidence/2026-12-01/E02_words_to_know.jpg) |
| On arrival: "New here?" offers the guided tour | Step 2: the letters of E = mc² as "words to know" |
| [![Result and what it means](Evidence/2026-12-01/E03_result_what_this_means.jpg)](Evidence/2026-12-01/E03_result_what_this_means.jpg) | [![Prediction feedback](Evidence/2026-12-01/E04_prediction_feedback.jpg)](Evidence/2026-12-01/E04_prediction_feedback.jpg) |
| After Run: the result, with "What this means" in everyday terms (kilowatt-hours, years of a 10-watt bulb) | Step 5: a question, with feedback on the answer |
| [!["Do it for me" in reaction mode](Evidence/2026-12-01/E05_do_it_for_me_reaction.jpg)](Evidence/2026-12-01/E05_do_it_for_me_reaction.jpg) | [![Mass difference](Evidence/2026-12-01/E06_mass_difference.jpg)](Evidence/2026-12-01/E06_mass_difference.jpg) |
| Step 7: "Do it for me" switched to reaction mode and ran it | Step 8: only the mass that is lost (Δm) gives the energy released |
| [![Recap](Evidence/2026-12-01/E07_recap.jpg)](Evidence/2026-12-01/E07_recap.jpg) | |
| The end of the tour: the recap and what the exhibit does not show | |

## Screenshots: using the controls

Frames from the controls video. The yellow ring is the pointer; the line at the bottom says what the control under it does.

| | |
|---|---|
| [![Arrival](Evidence/2026-12-01/C01_arrival.jpg)](Evidence/2026-12-01/C01_arrival.jpg) | [![Pointing at Run](Evidence/2026-12-01/C02_point_at_run.jpg)](Evidence/2026-12-01/C02_point_at_run.jpg) |
| Arrival in front of the exhibit and its console | Pointing at the Run button on the console |
| [![Turning the Mass dial](Evidence/2026-12-01/C03_turn_mass_dial.jpg)](Evidence/2026-12-01/C03_turn_mass_dial.jpg) | [![Reaction result](Evidence/2026-12-01/C04_reaction_result.jpg)](Evidence/2026-12-01/C04_reaction_result.jpg) |
| Turning the Mass dial with the mouse wheel (1 g to 2 g) | Reaction mode: mass difference and energy released, on the console screen and the panel |
| [![The balance](Evidence/2026-12-01/C05_balance.jpg)](Evidence/2026-12-01/C05_balance.jpg) | |
| The balance tips towards the heavier starting mass (an illustration; the numbers are the result) | |

More renders, including simulated VR headset views, are in the [visual review](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/VISUAL_REVIEW.md) with its findings and fixes.

## Tests and builds

| Check | Result | Evidence |
|---|---|---|
| Unreal automation tests | **80 of 80 passed** | [List of all 80 tests](Evidence/2026-12-01/automation-tests.md) |
| Editor build (Development) | Succeeded, 0 warnings | [Build results](Evidence/2026-12-01/builds.md) |
| Game build (Development) | Succeeded, 0 warnings | [Build results](Evidence/2026-12-01/builds.md) |
| Game build (Shipping) | Succeeded, 0 warnings | [Build results](Evidence/2026-12-01/builds.md) |
| Python checks | Passed: package structure, asset registers, register unit tests, ASCII-only C++ sources | `scripts/Test-Physica.ps1` |
| Video recordings | Both complete (2620 and 1620 frames), every scripted press and turn accepted by the exhibit | `scripts/Record-Guide.ps1` |

All numbers in the exhibit are calculated, with c = 299,792,458 m/s exactly; tests compare them with reference values.

## What is not done yet

- **Art and lighting:** the exhibit is a blockout model (v0.3) with built materials and review lighting. There is no final modelling, no textures, and no museum atrium yet.
- **Sound:** no narration or audio. All text is on screen (narration needs real recordings, D-009).
- **VR:** the views were simulated; nothing has been tried on a headset yet (no hardware, D-006 and D-007).
- **Science review:** the scientific claims are logged for a physicist to check: 18 claims, 6 of them still without a source, and no reviewer yet ([review log](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/SCIENTIFIC_REVIEW_LOG.md)).
- **Scope:** one complete exhibit (E = mc²) of the planned eight worlds. The other worlds have tested calculations and draft data only.
- **Branch:** the work is on `phase2/headless-slice` and has not been merged into `master` yet; merging waits for the owner's review.

Current status in detail: [BUILD_STATUS.md](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/BUILD_STATUS.md). How to run it: [HOW_TO_PLAY.md](https://github.com/skdreamdev-src/PHYSICA/blob/phase2/headless-slice/Documentation/HOW_TO_PLAY.md).
