# How to use PHYSICA

**Video guide (2 minutes, no sound; captions on screen):** `Documentation/Guide/PHYSICA_How_To_Use.mp4`. A subtitle file (`.srt`) with the same captions sits next to it.

This build has one exhibit: the **Mass-Energy Observatory**, about E = mc². You stand in front of its control console. You set a mass, press Run, and see the energy that mass is equivalent to.

## 1. Start the program

1. Open the PHYSICA folder: `D:\PHYSICA`.
2. Double-click **`Play PHYSICA.bat`**.
3. Wait about 30 seconds (longer the first time). A window opens in front of the exhibit.

**To stop:** close the window.

There is no installer yet. This PC's graphics chip cannot run the packaged game, so the launcher runs it through the Unreal Editor program in game mode. Unreal Engine 5.8 must be installed, and the project must have been built once (`scripts\Build-Physica.ps1`).

This PC's Intel graphics driver dates from 2020, and Unreal lists it as having known problems. The launcher skips Unreal's warning about it, because the exhibit renders correctly with it. Updating the driver from Intel's website is still a good idea.

## 2. Move around

| To | Do this |
|---|---|
| Look around | Hold the **right mouse button** and move the mouse |
| Walk | **W A S D**, or the arrow keys |

## 3. Use the console

Point at a dial or button with the mouse. The line at the bottom of the screen says what it does.

| Control | Click it | Mouse wheel over it |
|---|---|---|
| **Mass** dial | Choose which mass the dial changes (the screen marks it "Mass dial") | Change that mass |
| **Unit** dial | Next unit (mg, g, kg, t) | Next or previous unit |
| **Mode** dial | Switch between Rest energy and Reaction mode | Same |
| **Precision** dial | One more significant figure (after the most, back to the fewest) | More or fewer significant figures |
| **Run** button | Calculate | – |
| **Reset** button | Put back the starting values | – |

You can also hold the left mouse button on a dial and drag sideways to turn it. The **E** key works like the left mouse button.

**The panel on the right** appears when you are near the exhibit. It has the same controls as buttons. To type a number, click the number box, type the value and press Enter.

**Gamepad:**
- left stick: walk
- right stick: look
- A: press
- D-pad up and down: turn the dial you are pointing at

## 4. What you see

- **Console screen and panel:** the values, the result and the worked equation, e.g. E0 = 1.000 g × (299,792,458 m/s)² = 8.988 × 10¹³ J.
- **Energy arc:** the ring of 24 blue segments lights up in proportion to the result. The screen says how many segments are lit and what full scale means.
- **Balance (Reaction mode):** it tips towards the heavier starting mass. The tilt only illustrates the difference; the numbers are the result.
- **Rest energy** is the energy equivalent of a mass. **Reaction mode** shows the energy released when the total mass goes down, for example from 1 g to 0.9 g.

## 5. Good to know

- Every number is calculated for real, with c = 299,792,458 m/s.
- This is a work-in-progress build:
  - There is no sound and no VR headset mode yet.
  - The science text is still waiting for a physics reviewer.
  - Text size and reduced motion have no settings screen yet.
