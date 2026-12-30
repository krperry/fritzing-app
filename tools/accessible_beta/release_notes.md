This is an unofficial test version of Fritzing for Windows 10 and 11, 64-bit.
With the keyboard and a screen reader, you can build a circuit on the
breadboard, turn it into a printed circuit board, and save the files a board
maker needs to produce it.

It is not made or supported by the Fritzing project, so please do not report
its problems to them.

## How to install

Download the file that ends in `Setup.exe` and open it. Windows may warn that
it does not know the publisher, because the installer is not signed. Choose
"More info", then "Run anyway".

It can be installed beside the normal Fritzing, but do not run both at the
same time. Keep copies of sketches that matter to you.

## How to start

- **Ctrl+Shift+B** goes to the Breadboard Grid.
- **F1** lists all the keys.
- **Shift+F1** opens a tutorial that builds a first circuit. It is also the
  file `tutorial.md` below.

## What is different from the original Fritzing

- **Breadboard Grid:** explore the breadboard hole by hole, place parts and
  add wires.
- **Circuit List:** read the Schematic and PCB views as a list.
- **Reports:** the circuit, the board and the build steps as text.
- **Make PCB:** arranges the parts, draws the copper, runs the design check
  and saves one zip file for a board maker.
- **Make a Part:** makes a simple part from its measurements.
- **Simulator:** spoken readings, and sound.

All the changes are in
[accessibility_changes.md](https://github.com/krperry/fritzing-app/blob/accessible-breadboard/accessibility_changes.md).

No board made with this version has been ordered yet, as far as we know. Start
with the smallest number, and check that your real parts fit.

## New since beta 2

- When a part turns on or off in the simulator, you can choose tones, words or
  both. Words are easier to follow with many parts, such as "LED3 and M4 on".
  To choose, press Enter in the grid, then "Speech and sound settings".
- Motors and buzzers have tones too. An LED beeps once, a motor twice and a
  buzzer three times.
- Speech no longer falls behind when a circuit changes fast. You hear the
  latest, and how many changes were left out.
- The pick and place file, which tells an assembler where each part goes, had
  three mistakes. Parts turned 90 or 270 degrees were half a turn off, many
  through-hole parts were marked as surface mount, and some USB sockets were
  missing. If you correct the angles by hand now, stop doing that.

## What to tell us

Which screen reader you use, what you pressed, what you expected, and what you
heard instead.
