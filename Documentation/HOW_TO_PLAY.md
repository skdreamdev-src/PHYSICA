# How to use PHYSICA

**Two short videos (no sound; the text is on screen), in `Documentation/Guide/`:**
- `PHYSICA_E_mc2_Explained.mp4`: what E = mc² means, in plain words, following the guided tour.
- `PHYSICA_How_To_Use.mp4`: how to start the program and use the controls.

Each has a subtitle file (`.srt`) with the same text.

This build has one exhibit: the **Mass-Energy Observatory**, about E = mc². You stand in front of its control console. You set a mass, press Run, and see the energy that mass is equivalent to.

## 1. Start the program

1. Open the PHYSICA folder: `D:\PHYSICA`.
2. Double-click **`Play PHYSICA.bat`**.
3. Wait about 30 seconds (longer the first time). A window opens in front of the exhibit.

**To stop:** close the window.

There is no installer yet. This PC's graphics chip cannot run the packaged game, so the launcher runs it through the Unreal Editor program in game mode. Unreal Engine 5.8 must be installed, and the project must have been built once (`scripts\Build-Physica.ps1`).

This PC's Intel graphics driver dates from 2020, and Unreal lists it as having known problems. The launcher skips Unreal's warning about it, because the exhibit renders correctly with it. Updating the driver from Intel's website is still a good idea.

## 2. The guided tour (start here)

When you arrive, a box on the left asks **"New here?"**. Click **Start the guided tour**. It explains the exhibit in 10 short steps, in plain words:

1. What the letters E, m and c mean.
2. Pressing Run to see the energy of 1 gram.
3. Why the number is so big.
4. A question to think about: what happens if you double the mass? Then you test it.
5. Reaction mode: where the energy of a reaction really comes from.
6. A last question and a short summary.

Use **Next** and **Back** to move through the steps. If a step asks you to do something and you are not sure how, click **Do it for me**. Every answer gets a friendly explanation, and you can always continue.

**Explore on my own** hides the tour. The **Start the guided tour** button brings it back.

## 3. Move around

| To | Do this |
|---|---|
| Look around | Hold the **right mouse button** and move the mouse |
| Walk | **W A S D**, or the arrow keys |

## 4. Use the console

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

## 5. What you see

- **Console screen and panel:** the values, the result and the worked equation, e.g. E0 = 1.000 g × (299,792,458 m/s)² = 8.988 × 10¹³ J.
- **What this means** (on the panel, under every result): the same number in everyday terms. For example, 1 gram is "about 90 trillion joules", which is about 25 million kilowatt-hours of electricity, or enough to keep a 10-watt LED bulb lit for about 280,000 years.
- **Energy arc:** the ring of 24 blue segments lights up in proportion to the result. The screen says how many segments are lit and what full scale means.
- **Balance (Reaction mode):** it tips towards the heavier starting mass. The tilt only illustrates the difference; the numbers are the result.
- **Rest energy** is the energy equivalent of a mass. **Reaction mode** shows the energy released when the total mass goes down, for example from 1 g to 0.9 g.

## 6. Good to know

- Every number is calculated for real, with c = 299,792,458 m/s.
- This is a work-in-progress build:
  - There is no sound and no VR headset mode yet.
  - The science text is still waiting for a physics reviewer.
  - Text size and reduced motion have no settings screen yet.
