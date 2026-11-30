# UI/UX Specification

## UX goal

The interface should feel like an elegant museum instrument: clear, calm, legible and tactile. Use screen-space UI on desktop and appropriately sized world-space panels/controls in VR.

## Main menu
- Enter the Universe
- Explore Worlds
- Continue Learning
- Free Experiments
- Challenges
- Scientific Library
- Progress
- Settings / Accessibility
- Quit

## In-world HUD

Keep persistent HUD minimal. Show only current exhibit title, a compact interaction hint and a quick menu/return action. Place detailed explanations in contextual panels.

## Exhibit panel layout
1. Exhibit title and one-sentence purpose.
2. Guided / Free / Investigate mode selector.
3. Variable controls with unit and current value.
4. Run / Pause / Reset.
5. Visualization area.
6. Result readout and graph, where relevant.
7. Explanation tabs: Discover / Explore / Investigate.
8. Assumptions and source references.

## Interaction feedback
- Focus state, hover/point state and selected state must be distinct.
- Controls display current values and units.
- Invalid inputs explain how to recover.
- Run/pause/reset has immediate visual and audio feedback.
- Do not use color as the only feedback signal.

## Design tokens

Create a centralized token asset or style system for type scale, spacing, panels, world accent tokens, contrast pairs, motion durations and UI sound events. Typography should use properly licensed fonts and include all required language glyphs. Verify license and redistribution rights before packaging fonts.

## Accessibility
- Adjustable text scale.
- High-contrast mode.
- Captions/subtitles and transcript access.
- Motion reduction.
- Color-independent status markers.
- Rebindable inputs.
- Audio controls separated by bus.
- Seated/standing VR and left/right hand options.
- Do not flash high-contrast patterns or use rapid strobing.
