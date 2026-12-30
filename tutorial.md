# Tutorial: build a circuit you can hear

In this tutorial you build a small circuit on Fritzing's breadboard, using
only the keyboard and a screen reader. It has a battery, a push button, a
resistor, an LED and a buzzer. When you build the real one and press the
button, the buzzer sounds and the LED lights.

## Install and start

1. Run the installer, `Fritzing-Accessible-Beta-beta1-Setup.exe`. If Windows
   says that it does not know the publisher, choose **More info**, then **Run
   anyway**.
2. Open **Fritzing Accessible Beta** from the Start menu.
3. Press **Ctrl+N** for a new sketch, then **Ctrl+Shift+B** for the Breadboard
   Grid.

You can also read this tutorial inside Fritzing. Press **Shift+F1** to open
it, Escape to go back to the grid, and Shift+F1 again to carry on where you
were. **F1** lists all the keys.

## Before you start

You work in the Breadboard Grid. Press the letter keys on their own, without
Ctrl or Alt. On a Mac, use Command instead of Ctrl. This has not been tested
on a Mac yet.

- **Arrow keys:** move from hole to hole.
- **Ctrl+G:** go to a hole. Type its name, such as `E5`, and press Enter.
- **P:** find and place a part.
- **W:** start a wire, and W again to finish it.
- **L:** list of parts and their pins.
- **Escape:** cancel.
- **Ctrl+Z:** undo.
- **Ctrl+Shift+B:** come back to the grid from anywhere.

The breadboard has columns 1 to 63 and rows A to J:

- The five holes A to E in one column are joined together. So are F to J.
- A gap runs from side to side between rows E and F. It is not joined.
- Above row J are two long rails, Y and then Z. Every hole in a rail is
  joined. Rail Y is red, for plus. Rail Z is black, for minus.
- Some rail columns have no hole, and the grid says "no hole" there.

## Part 1: place the parts

In a new sketch, press Ctrl+Shift+B if you are not in the grid. You hear
"Upper rails. Black. Rail Z 3, empty".

### The battery

1. Press P. A search window opens.
2. Type `battery` and wait until you hear how many parts were found.
3. Press Down Arrow to go to the first result, "Battery". Press Enter.
4. Press O to put it beside the breadboard. A warning about "no hole" before
   this is normal, because the battery does not plug in.

You hear "Placed VCC1, Battery: beside the breadboard".

### The button

1. Go to E5 with Ctrl+G.
2. Press P, type `pushbutton` and wait for the count.
3. Press Down Arrow twice, to "Pushbutton, package [THT]". You want the one
   that says THT in brackets, which has four legs. Press Enter.
4. You hear a hole for each pin. Press Enter to put it down.

You hear "Placed S1", with pins in F7, E7, F5 and E5. The button sits across
the gap. Pressing it joins column 5 to column 7.

### The resistor

The resistor protects the LED from too much current.

1. Go to D7.
2. Press P, type `resistor`, press Down Arrow to "220 Ω Resistor", and press
   Enter.
3. Press Enter to put it down.

You hear "Placed R1", with pin 0 in D7 and pin 1 in D11.

### The LED

1. Go to A10.
2. Press P, type `LED`, press Down Arrow to "Red LED - 5mm", and press Enter.
3. Press Enter to put it down.

You hear "Placed LED1", with the cathode in A10 and the anode in A11. The
anode is the plus leg and the cathode is the minus leg.

### The buzzer

Fritzing calls it a Piezo Speaker. You choose a hole for each of its legs, so
they are as far apart as on many real buzzers.

1. Go to G21.
2. Press P, type `piezo`, press Down Arrow to "Piezo Speaker", and press
   Enter.
3. Press B to choose a hole for each leg.
4. It asks for pin1, the minus leg. Press Enter to use G21.
5. It asks for pin2, the plus leg. Go to G24 and press Enter.

You hear "Placed J1", with pin1 in G21 and pin2 in G24. J1 is only the name
Fritzing gives this part. It is not the hole J1.

## Part 2: add the wires

There are six wires. Fritzing says "Wire added" after each one, with both
ends. If you want, press K while drawing a wire to choose its color.

### From the battery

The battery's pins are in the parts list, because it is not on the
breadboard.

1. Press L. Press Down Arrow until you hear "VCC1, Battery".
2. Press Right Arrow to open it, then Down Arrow until you hear "+: not
   connected".
3. Press W to start the wire.
4. Press Ctrl+Shift+B to go back to the grid. Go to Y3 and press W.
5. Press L. You are back on the plus pin. Press Up Arrow for the minus pin.
6. Press W, then Ctrl+Shift+B. Go to Z3 and press W.

### On the breadboard

For each of these, go to the first hole and press W, then go to the second
hole and press W.

1. **Y5 to J5:** plus to the button.
2. **B10 to Z10:** the LED's minus leg to the black rail.
3. **H7 to H24:** the button to the buzzer's plus leg.
4. **H21 to Z21:** the buzzer's minus leg to the black rail.

## Part 3: check it

Go to each hole and press C. You should hear these, in any order:

- **J5:** S1 Pin 3, S1 Pin 4 and VCC1 +
- **E7:** J1 pin2, R1 Pin 0, S1 Pin 1 and S1 Pin 2
- **A11:** LED1 anode and R1 Pin 1
- **A10:** J1 pin1, LED1 cathode and VCC1 -

Two more keys help you check:

- **T:** opens the Circuit Report. It lists any problems first, then each part
  and what is joined to what. Read it with the arrow keys, and press Escape to
  close it.
- **S:** goes to the next step of building the circuit, and **Shift+S** goes
  back. The grid moves to the hole for each step.

If something is different, press L and check what each pin is connected to. To
remove a wire, go to either end and press Delete.

Press Ctrl+S to save your sketch.

To save the steps as a text file, press Enter at any hole and choose Build
Instructions. Type a description if you want one, then press Enter to save.
It is also in the File menu, under Export.

## Part 4: try it in the simulator

1. In the grid, press **X** to run the simulator. You hear: "Simulator
   running. J1 is silent. LED1 is off. S1 is released."
2. Press **U** to press the button. You hear one beep for the LED and three
   for the buzzer, and: "S1 is pressed. J1 and LED1 on."
3. Press **U** again to let go. The beeps are short and soft, and you hear:
   "S1 is released. J1 and LED1 off."
4. Press **V** at any hole to hear its voltage, and the current through the
   part there.
5. Press **Q** to hear everything again.
6. Press **X** to stop.

To hear a fault, run the simulator and join the two rails with a wire, from Y6
to Z6. It warns that the battery is overloaded. Press Ctrl+Z to undo it. Never
do this with a real battery.

If you do not want the beeps, press Enter at any hole, choose "Speech and
sound settings", and choose "Words only" for when a part turns on or off.

### A circuit that changes over time

Your button circuit stays the same until you press the button. To hear one
that changes by itself, try the flasher that comes with Fritzing. It blinks
two LEDs in turn.

1. In the **File** menu, choose **Open Example**, then **All**, then
   **FlipFlop Led Flashing**. The list is long, so press F to jump closer.
2. In the grid, press **Shift+X**. It plays 10 seconds. You hear a beep each
   time an LED turns on. Each LED has its own pitch: LED1 is low and LED2 is
   higher. A brighter LED beeps louder.
3. Wait for the end. You hear a summary, such as "LED1 blinks once every 1.257
   seconds, and is on 52 percent of the time".
4. Press **H** for the readings. The summary comes first. Press Tab for the
   table, and use the arrow keys in it.
5. Press Tab until you reach **Play**, and press Space. A higher pitch is a
   higher value. Choose what to hear, and how slowly, just before it.
6. Press Escape to go back to the grid.
7. Press **Shift+J** and **J** to go back and forth between the times when
   something turns on or off.
8. Press **period** and **comma** to move one small step in time. You hear
   the voltage of each oscilloscope channel, and the same beep as in the run
   for the LED that is lit. If both are lit, you hear both beeps. Press **Q**
   to hear everything at that moment.
9. Press **Space** to play on, and Space again to pause.
10. Press **X** to stop.

## Part 5: build the real one

Fritzing does not make the buzzer's own sound. You hear that when you build
the circuit with real parts.

### What you need

- A breadboard with power rails and jumper wires
- A holder for two AA batteries, with wires, which gives 3 volts
- A push button with four legs
- A 220 ohm resistor
- A red LED
- A buzzer. Ask for an **active buzzer** that works at 3 volts, with two pins
  or wires. Active means it sounds by itself when it gets power. A plain
  piezo disc or a passive buzzer will only click

### Telling the parts apart by touch

- **LED:** on a new one, the longer leg is the anode, plus. The rim is often
  flat on the cathode side, minus.
- **Buzzer:** if one leg is longer, it is plus. If it has wires, red is plus
  and black is minus, so ask someone or use a color reader app.
- **Battery holder:** red is plus and black is minus here too.
- **Resistor:** it works either way round. Keep it in a labelled bag, because
  different values feel the same.

### Put it together

Leave the batteries out until the end. Turn the board so the gap runs from
left to right, with column 1 on the left and row A nearest to you. The rails
you need are the two farthest from you. Y is the one next to row J, and Z is
the one at the edge.

If your board's rails are marked the other way round, or have holes in
different columns, that is fine. Keep all the plus wires in one rail and all
the minus wires in the other. On some long boards the rails are split in the
middle, but this circuit only uses the left half.

1. **Button:** across the gap, with legs in E5, E7, F5 and F7. It clicks in
   when it is the right way round.
2. **Resistor:** D7 and D11.
3. **LED:** short leg in A10, long leg in A11.
4. **Buzzer:** minus in G21, plus in G24. If its legs are a different
   distance apart, keep minus in column 21 and use another column for plus.
   Then take the wire from H7 to that column instead of 24.
5. **Wires:** Y5 to J5, B10 to Z10, H7 to H24, and H21 to Z21.
6. **Battery holder:** plus wire in Y3, minus wire in Z3.
7. Put the batteries in and press the button. The buzzer sounds and the LED
   lights for as long as you hold it.

### If it does not work

Take the batteries out before you move anything.

- **No sound:** check the batteries, then turn the buzzer round. Many only
  work one way.
- **It sounds all the time:** the button is turned a quarter of the way
  round. Take it out, turn it and put it back.
- **It only clicks:** the buzzer is passive. You need an active one.
- **Sound but no light:** the LED may be the wrong way round. Someone who
  can see, or a light detector app, can tell you if it is lit.
- **Something gets warm:** take the batteries out at once, and check that no
  wire joins the two rails.

## More to try

- **M:** pick up the part at this hole and move it.
- **R:** pick it up and turn it.
- **Enter:** a menu of everything you can do at this hole.
- **I:** full details of this hole.
- **E:** change the values of the part here, such as the resistor's ohms. Type
  the value and press Enter. Ctrl+Shift+B takes you back to the grid.
- **Alt+arrow keys:** jump from part to part.

If you hear a warning when you put a part down, press Enter again to put it
there anyway, or Escape to cancel. Press F1 for a list of all the keys.
