# Build the Light Detector in Fritzing, Step by Step

This takes you from an empty sketch to one zip file that you can send to a
board maker, using only the keyboard. What the circuit does, and the parts to
buy, are in `audible_light_detector.md`.

The timer's Ground pin goes at E27, and every other part is placed to match.

These steps were done in Fritzing with JAWS running, using the holes given
here. The circuit matched every connection in the design, and the board passed
the design check. The circuit itself has not been built yet, so try it on a
real breadboard before you order boards.

## Before you start

- Open Fritzing and start a new sketch with Ctrl+N.
- Press Ctrl+Shift+B to go to the Breadboard Grid. You should hear a hole
  name.
- To go to a hole, press Ctrl+G, type its name, such as E27, and press Enter.
- If something goes wrong, press Ctrl+Z to undo it.
- Save often with Ctrl+S.

### How to place a part

Every part in step 2 is placed the same way:

1. Go to the hole with Ctrl+G.
2. Press P, and type the search words.
3. Press Down Arrow until you hear the full name given here, then press Enter.
4. You hear where each pin will go. If it matches, press Enter to put it down.

### How to set a value

1. Go to a hole that the part is in, and press E. You land in its value.
2. Type the new value and press Enter.
3. Press Ctrl+Shift+B to go back to the grid.
4. Press I to hear the value.

### How to add a wire

1. Go to the first hole and press W.
2. Go to the second hole and press W.
3. You hear "Wire added", with both holes.

## Step 1: Make the light sensor

You only do this once. If a search for "phototransistor" already finds
"Phototransistor TEPT4400", go to step 2.

1. In the grid, press Enter to open the menu, and choose Make a new part.
2. Fill in the form. Leave the other fields as they are.
   - **Name:** Phototransistor TEPT4400
   - **Label:** Q
   - **Shape:** Round, with legs in one row
   - **Pins:** type two lines, `emitter: the longer leg` and then
     `collector: the shorter leg`
   - **Distance between legs:** 2.54
   - **Thickness of a leg:** 0.7
   - **Body length or diameter:** 3.2
3. Go to "What will be made" and read it.
4. Choose Make Part.
5. Press Ctrl+Shift+B to go back to the grid.

## Step 2: Place the parts

Keep to this order, so that Fritzing gives the parts the names used here.

1. **U1, the timer.** Go to E27. Search for "555" and choose "555 Timer,
   package DIP8 [THT]". You hear Ground at E27.
   The other pins are Trigger E28, Output E29, Reset E30, Control Voltage F30,
   Threshold F29, Discharge F28 and Vcc Supply Voltage F27.
2. **R1.** Go to J24. Search for "resistor" and choose "220 Ω Resistor,
   package THT, pin spacing 400 mil". It goes from J24 to J28. Set its value
   to 47k.
3. **R2.** Go to H28. Place the same resistor, from H28 to H32. Set it to
   2.2k.
4. **R3.** Go to I16. Place the same resistor, from I16 to I20. Set it to 1k.
5. **R4.** Go to A29. Place the same resistor, from A29 to A33. Set it to 330.
6. **C1.** Go to B27. Search for "ceramic capacitor" and choose "Ceramic
   Capacitor, package 100 mil [THT, multilayer]". It goes from B27 to B28. It
   is already 100 nF.
7. **C2.** Go to G26. Place the same capacitor, from G26 to G27. Leave it at
   100 nF.
8. **C3.** Go to J30. Place the same capacitor, from J30 to J31. Set it to
   10n.
9. **C4.** Go to J35. Search for "electrolytic capacitor" and choose
   "Electrolytic Capacitor, package 100 mil [THT, electrolytic]". Minus goes
   to J35 and plus to J36. Set it to 10u.
10. **Q1, the light sensor.** Go to G19. Search for "phototransistor" and
    choose "Phototransistor TEPT4400". The emitter goes to G19 and the
    collector to G20.
11. **SG1, the piezo.** Go to B41. Search for "buzzer 12mm" and choose "Buzzer
    12mm, variant pth, package buzzer-12mm". Press R once to turn it. Pin 1
    goes to B41 and pin 2 to B48.
12. **R5, the volume knob.** Go to B35. Search for "rotary potentiometer" and
    choose "Rotary Potentiometer (Small), package THT". You hear leg1 in B35,
    wiper in B36 and leg2 in B37. It is already 10k.
13. **S1, the button.** Go to E12. Search for "pushbutton" and choose
    "Pushbutton, package [THT]". It has pins at E12, E14, F12 and F14.
14. **BAT1, the battery.** Stay in the grid. Search for "20pth" and choose
    "Battery Holders, variant 20pth, package battcom_20mm_pth". Press O to put
    it beside the breadboard.

In `audible_light_detector.md`, S1 is called SW1 and SG1 is called BZ1. They
are the same parts.

## Step 3: Add the wires

There are 19 wires. Rail Y is the red one, for plus. Rail Z is the black one,
for minus.

Between parts:

1. D28 to G29. This joins the timer's trigger and threshold.
2. I32 to I29. This joins R2 to the threshold.
3. J19 to I28. This joins the light sensor to the timer.
4. B33 to A37. This joins R4 to the loud end of the knob.
5. A36 to A41. This joins the middle of the knob to the piezo.

To plus:

6. G24 to Y24, for R1.
7. I27 to Y28, for the timer and C2.
8. A30 to Y30, for the timer's reset.
9. J16 to Y16, for R3.
10. I36 to Y36, for C4 plus.
11. J12 to Y12, for the button.
12. A35 to Y35, for the quiet end of the knob.
13. A48 to Y48, for the piezo.

To minus:

14. A27 to Z28, for the timer and C1.
15. H26 to Z27, for C2.
16. H31 to Z31, for C3.
17. I35 to Z35, for C4 minus.

To the battery, which is beside the breadboard:

18. Press L for the parts list. On BAT1, press Right Arrow to open it, go down
    to the plus pin, and press W. Press Ctrl+Shift+B, go to A14 and press W.
19. Press L again, go to the minus pin of BAT1, and press W. Press
    Ctrl+Shift+B, go to Z10 and press W.

## Step 4: Check the circuit

Press T for the Circuit Report. It should say:

- **Problems:** none found.
- **Wires:** 19.
- **Pins that are joined together:** 10 groups. They can be in any order:
  - BAT1 plus, S1 pins 1 and 2
  - BAT1 minus, C1 pin 0, C2 pin 0, C3 pin 1, C4 minus, U1 Ground
  - C1 pin 1, R2 pin 1, U1 Threshold, U1 Trigger
  - C2 pin 1, C4 plus, R1 pin 0, R3 pin 0, R5 leg1, S1 pins 3 and 4, SG1 pin
    2, U1 Reset, U1 Vcc Supply Voltage
  - C3 pin 0, U1 Control Voltage
  - Q1 emitter, R1 pin 1, R2 pin 0, U1 Discharge
  - Q1 collector, R3 pin 1
  - R4 pin 0, U1 Output
  - R4 pin 1, R5 leg2
  - R5 wiper, SG1 pin 1

Save the sketch now.

This is also the point to build it on a real breadboard, using the same holes.
The legs of a real piezo are much closer together than Fritzing's picture. Put
it anywhere, and use wires to join it to C41 and C48. If the knob does not sit
firmly in the holes, join it with wires too. Its left, middle and right legs
go to columns 35, 36 and 37. Turn it clockwise for louder.

## Step 5: Make the circuit board

1. In the grid, press Enter to open the menu, and choose Make a circuit board.
2. The first choice makes the board as small as possible. You can also type a
   size.
3. Go to the list "Parts that belong at an edge of the board". Go to Q1 and
   press Space, so that a finger on the button is less likely to cover the
   light sensor.
4. Press Enter for OK, and wait. It can take up to a minute.
5. Choose where to save the zip file.
6. Read the result. It gives the size of the board, the side that Q1 is on,
   and the number of holes, which is 39 or a few more.

With Q1 at an edge, the test made a board of 45 by 52 millimeters.

## Step 6: Check the board

Press Shift+T for the PCB Report. It lists any problems, and then where each
part is. Check that Q1 is not right beside S1. If it is, press Ctrl+Z twice to
go back, and try another board size.

## Step 7: Order the boards

Send the zip file to a board maker. Tell them, or choose on their website:

- 2 layers
- The size that Fritzing told you
- 1.6 millimeters thick, which is the usual choice

Before you order, check that the real battery holder, button, piezo and knob
fit the shapes on the board. Order the smallest number first and try one.
