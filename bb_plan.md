# Plan: an accessible breadboard

## Goal

A blind person can start Fritzing, place parts on a breadboard, wire them,
check the circuit and save it, using only a keyboard and a screen reader.

The finished test is a real circuit: a battery, a resistor and an LED, built
and checked with the monitor off.

Problems this plan fixes are described in `accessible_review.md`.

## The rule for everything in Fritzing

If a person needs to do something in Fritzing, a blind person must be able to
do it too, by keyboard and screen reader. If the usual way depends on seeing
or dragging, add another way that gives the same result. It is not finished
until it has been tried with a screen reader.

## The main idea

Your comparison to a spreadsheet fits well. A breadboard already is a grid,
with numbered columns and lettered rows.

I recommend adding a **Breadboard Grid**: a real table beside the picture,
showing the same breadboard. Screen readers already know how to read tables,
and Qt already makes its table control accessible.

The other choice is to make the picture itself accessible. That means writing
our own version of what the table gives us, with more risk of trouble in
different screen readers. The picture stays for sighted people, and both
always show the same circuit. When you move in the grid, the picture
highlights the same hole, so a sighted teacher or friend can follow along.

## Progress

Exploring the breadboard (read only) is built on the `accessible-breadboard`
branch. It has been tried on Windows with JAWS, NVDA and Narrator, and works
well with all three. The visible focus outline and the Mac and Linux keys are
built too, but nothing has been tested on a Mac or Linux yet.

Placing, moving, rotating and deleting parts is built and passes its checks,
and has had a first try with a screen reader. Wiring is built and passes its
checks, and has built a first circuit. The steps are in `add_wires.md`.

Checking the circuit is built: the Circuit Report, saved build instructions,
stepping through them, and changing values.

Hearing the simulator is built and passes its checks, and is waiting to be
tried with a screen reader. That includes circuits that change over time.

## Keep Fritzing the same for sighted mouse users

Someone who uses a mouse should not notice this work unless they look for it.
We only change what they see or do if there is no other way.

- The grid is hidden until it is opened with a menu command or its shortcut.
- Dragging parts, drawing wires, clicking and the existing shortcuts all work
  as they do now. New shortcuts never replace old ones.
- In the picture, the arrow keys still move the selected part. Only the grid
  uses them to explore.
- The highlight in the picture only appears while the grid is open.
- Names and announcements for screen readers add nothing to the screen.
- Settings that suit screen readers, such as showing parts as a list, do not
  change the default for everyone else.
- There is no accessibility on/off option. Any change to how sighted people
  use Fritzing is noted in `accessibility_changes.md`, so the documentation
  can be updated.
- If a visible change cannot be avoided, it is written down here with the
  reason, and you decide before it is made.

Visible changes so far: three new commands in the View menu, and one new
entry in the Window menu.

## What the grid looks like

It matches the default breadboard as drawn. From top to bottom:

- Row Z and row Y: upper power rails
- Rows J, I, H, G, F: upper half
- The centre gap
- Rows E, D, C, B, A: lower half
- Row X and row W: lower power rails

Left and right move through columns 1 to 63. The rails only have holes from
column 3 to 61, and skip every sixth one, such as 8 and 14.

How the holes are joined:

- In one column, A to E are joined. F to J are joined separately.
- The centre gap separates E from F.
- Each rail is joined along its whole length.

## What you would hear

Moving to an empty hole:

> E12, empty

Moving to a used hole:

> E12, LED1 anode. Strip also has R1 pin 2

Moving onto a rail:

> Rail Z, column 12, empty. Rail has battery plus

Crossing the centre:

> F12, upper half, empty

Moving where there is no hole:

> Rail Z, column 14, no hole

Short speech is the default. A key gives full details, and a setting chooses
how much is said.

## Keys

These are a first proposal, to be adjusted after you try them. They only
apply inside the grid.

Moving around:

- Arrow keys: move one hole
- Home and End: first and last hole in the row
- Ctrl+Up and Ctrl+Down: jump between rails, upper half and lower half
- Ctrl+Left and Ctrl+Right: jump to the next used hole
- Ctrl+G: go to a hole by typing its name, such as E12
- N and Shift+N: next and previous part
- Alt+arrow keys: nearest part to the left, right, above or below
- F6 and Shift+F6: next and previous area of the window. In the Code view
  this is also the way out of the code, because Tab types a tab there

Finding out more:

- I: full details of this hole
- C: everything connected to this hole, through strips and wires
- L: list of all parts and their pins
- T: Circuit Report
- Shift+T: PCB Report
- S and Shift+S: next and previous step of the build instructions

Building:

- P: choose a part to place
- W: start a wire here, then W again to finish it
- K: choose the color of the wire being drawn, or of the wire at this hole
- M: move the part at this hole
- R: rotate the part being placed or moved. If nothing is held, it picks up
  the part at this hole and turns it
- B: while holding a part with bendable legs, choose a hole for each leg
- O: while holding a new part, put it beside the breadboard
- Enter: confirm, or open the menu of actions for this hole
- E: change the values of this part in the Inspector
- X: run or stop the simulator
- Q: what every part is doing while it runs
- V: voltage at this hole, and the current through the part in it
- U: press or release a button or switch, or turn a potentiometer
- Shift+X: run the simulator over time, or stop it
- Space: pause and play a run over time
- Period and comma: one step forward and back, with a beep for each part that is on
- J and Shift+J: next and previous time something goes on or off
- H: readings over time, as a summary, a table and sound
- Delete: remove the part or wire here, after saying what it is
- Escape: cancel, and say that nothing changed
- Ctrl+Z: undo, and say what was undone

Every command is also in the menu that Enter opens, so nobody has to memorise
the keys. Arrow keys never move a part unless you pressed M first.

## Placing a part

1. Press P and type a few letters, such as "resistor".
2. Arrow through the results and press Enter.
3. You return to the grid holding the part. Fritzing says where each leg
   would go: "Holding resistor. Pin 1 at E10, pin 2 at E14".
4. Move with the arrow keys. The new positions are spoken.
5. Press Enter to place it, or Escape to cancel.

Fritzing warns you before placing when:

- a leg would miss a hole or land in a used one
- two legs of the part would be in the same strip, which joins them together
- a chip does not straddle the centre gap

Parts with bendable legs, such as many resistors and LEDs, can also be placed
by choosing a hole for each leg in turn. For an LED it asks for each leg by
name, so you never have to guess which side is positive.

## Parts that are not on the breadboard

An Arduino or a battery sits beside the breadboard and has no hole to land
in. Fritzing places it in free space by itself. You reach its pins through
the parts list, and can start or finish a wire on any pin there:

> Arduino Uno, pin 13, not connected

## Wiring

1. Go to the first hole or pin and press W: "Wire started at E14".
2. Go to the second and press W: "Wire added, E14 to Rail Z 16, blue".

Fritzing warns you if both ends are already joined, since the wire would do
nothing. You can choose the wire colour, or let Fritzing choose.

## Checking the circuit

A **Circuit Report** gives the whole circuit as plain text:

- each part, its value, and the hole each pin is in
- each group of joined pins, such as "Battery plus, R1 pin 1"
- pins connected to nothing
- parts with two pins in the same strip

The report can be read in the program and saved to a text file. It is how a
blind user confirms the circuit without asking someone to look at it.

## Saving build instructions as text

**Save Build Instructions** writes the breadboard out as numbered steps that
say what goes where, so that someone can build the real circuit by touch.

The style follows the project instructions APH wrote for its Snap Circuits
Jr. Access Kit. Those give a short description, a parts list, then steps such
as "Place S1 switch e3 - e5". Direction is mentioned only when it matters.

For a small LED circuit, the file would read:

```
LED light

Description: (your own words, typed when you save)

Breadboard: 63 columns. Rows from top to bottom are
rail Z, rail Y, J to F, centre gap, E to A, rail X, rail W.

Parts needed:
- One 220 ohm resistor, R1
- One red LED, LED1
- One battery, B1
- Two jumper wires

Place the parts:
1. Place resistor R1, J10 - J14. Either direction.
2. Place LED1, H14 - H15, with the positive (long) leg at H14.

Add the wires:
3. Connect a wire from rail Z column 10 to I10.
4. Connect a wire from I15 to rail Y column 15.

Connect the power last:
5. Connect battery B1 negative to rail Y column 3.
6. Connect battery B1 positive to rail Z column 3.

Check your work:
- Column 10, J to F: R1 and the wire to rail Z.
- Column 14, J to F: R1 and the LED1 positive leg.
- Column 15, J to F: LED1 negative leg and the wire to rail Y.
```

How it works:

- One action per step, with the same hole names the grid speaks.
- Direction is always given for LEDs, chips, batteries and other parts where
  it matters. For a chip it gives the hole for pin 1.
- Parts come first, then wires, then power. APH starts with the battery pack,
  but on a real breadboard it is safer to connect power last.
- Low parts are placed before tall ones, so they are easier to reach.
- It is a plain text file with no tables or pictures, so it works with
  speech, a braille display or a braille translator.
- You can also step through it inside Fritzing, one step at a time. The grid
  moves to the holes for each step.
- If a part is unconnected, or a leg is not in a hole, the file says so at
  the top. It never leaves a part out silently.

## Work in stages

Each stage can be tested before the next one starts.

### Stage 0: prove the approach

Build a small read-only grid with real hole names. You try it with your
screen reader.

Done when: you can find hole E12 and say what is in it. If the table reads
badly, we change the approach here, before much work is spent.

### Stage 1: explore

- Full grid with parts, strips, rails and wires described
- Go to hole, next part, details and connections commands
- Matching highlight in the picture
- A key to move between the grid, the parts list and the Inspector

Done when: you can open an example sketch and describe the circuit.

### Stage 2: place parts

- Search for and choose a part from the keyboard
- Place, move, rotate and delete, with spoken positions and warnings
- Leg-by-leg placement
- Parts beside the breadboard

Done when: you can place a resistor, an LED and a chip in chosen holes.

### Stage 3: wire

- Start and finish wires between holes and part pins
- Change or remove a wire
- Wire warnings

Done when: you can build the battery, resistor and LED circuit alone.

### Stage 4: check and edit values

- Circuit Report
- Save Build Instructions, and stepping through them in the program
- Inspector fields named, so you can change a resistor's value
- Spoken undo and redo

Done when: you can find and fix a deliberate mistake in a sketch, and someone
who has not seen the sketch can build the real circuit from the saved text.

### Stage 5: hear the simulator

Fritzing has a simulator, but it only shows its results in the picture. This
stage makes it usable without sight.

First, with the normal simulator, which works out one steady state:

- Start and stop from the grid, and hear what each part does, such as "LED1
  is on, 4 milliamps"
- Hear what changed after you edit the circuit or press a button
- Optional tones when an LED turns on or off, with a pitch for each LED
- Read a multimeter as text
- Read the voltage at any hole or pin, and the current through a part where
  the simulator works it out
- Press switches and turn potentiometers from the keyboard
- Faults in words: a short circuit, a part with too much current, a circuit
  the simulator cannot solve, and parts it leaves out
- Say when a buzzer would sound. Fritzing has no simulation data for the Piezo
  Speaker, so this goes by the voltage across it. It works when the buzzer is
  beside other parts, but not when current has to flow through the buzzer to
  reach them

Then, for circuits that change over time:

- Pause, resume, and move one step at a time, or to the next time something
  switches
- A summary in words when the run ends, such as "LED1 blinks once every 1.257
  seconds"
- A table of results over time that a screen reader can move through and save
  for a spreadsheet
- Oscilloscope waveforms as sound, with the numbers as text

This uses Fritzing's own time-based simulation, a beta feature that is turned
off in normal copies. The grid can start it with Shift+X. The beta entry in
the Simulate button's menu has not changed.

What was checked first, with the example circuits that come with Fritzing:

- **Reliable:** a run that is left alone. A 30 millisecond pulse and a 60
  times a second sine wave were exact. A 555 timer repeated every 0.95
  seconds, where the textbook formula gives 1.0. A two-transistor flasher was
  steady at 1.257 seconds.
- **Not reliable:** changing the circuit during a run. The beta tries to go on
  from the middle, which puts pulses at the wrong time, and stops a 555
  circuit with an error. So a run started from the grid begins again from the
  start after any change. This means you cannot press a button halfway through
  a run and hear what follows.

A run lasts 10 seconds of circuit time, or the width of the oscilloscope's
screen if there is one. Things that happen much faster than the steps need an
oscilloscope with a shorter time per division.

Done when: you can run the button, LED and buzzer circuit, press the button
from the keyboard, and hear what happens, and find a fault by ear.

### Stage 6: finish for other users

- Done: settings for how much is spoken, in the Enter menu
- Done: a help window listing the keys (F1) and the tutorial (Shift+F1)
- Done: an installer for testers. Build Fritzing, then run
  `tools\accessible_beta\make_beta.ps1 -Version beta1`. The installer goes in
  `build\beta`. It needs Inno Setup 6 and Python
- Testing by several blind users with different screen readers

### Stage 7: optional AI helper

This comes last because it uses the commands built in the earlier stages. It
is off until you turn it on, and everything works without it.

You type a request in your own words. The helper can:

- turn "put a 220 ohm resistor from E10 to E14" into the real commands
- answer questions such as "what is connected to the LED?"
- help find a part when you do not know its name
- explain a warning in plain language

Rules that keep it safe:

- It reads back the exact steps, and nothing changes until you press Enter.
- It gets holes and connections from Fritzing, and never guesses them.
- It uses the same commands and checks as the keyboard.
- One undo reverses the whole request.
- It never decides that a circuit is correct or a board is ready to order.

It starts with a small model on your own computer, for privacy and offline
use. An online model could be plugged in later. Fritzing would say that your
circuit is being sent out, and ask first.

Done when: you can build the LED circuit by typing requests, a wrong request
is caught before it changes anything, and the Circuit Report confirms the
result.

### Next project: make a circuit board

Goal: go from a finished breadboard to one zip file that a board maker
accepts, knowing that it is right without anyone looking at it.

The steps, in order:

1. **PCB Report** (built): says in words if every part is on the board, if
   every connection has copper, and what is wrong if not.
2. **Safe export** (built): checks the board, then saves one zip with the
   copper, solder mask, silkscreen, outline and drill files. It reads the
   files back and says what is in them, such as "2 layers, 50 by 40
   millimeters, 24 holes".
3. **Arrange Parts** (built): finds a better layout, on the smallest board or
   on a board of the size you choose.
4. **Make PCB** (built): one command that arranges,
   routes, checks and exports, and stops only when it needs a decision.

Make PCB must route with more space than the design check asks for. The check
wants 10 thousandths of an inch between traces, and the autorouter aims for
the same but can end up slightly under. A 555 circuit failed every time when
routed with 10 or 12, and passed every time with 14, 16 and 20.

It must never say a board is ready if a connection is unfinished.

Arrange Parts uses simulated annealing: make a small random change, score it,
usually keep it if it is better, and repeat many times. The score counts the
length of the connections, connections that cross, overlaps, and board size.
The best layout is routed and checked. If it fails, Arrange Parts tries again
with more space between the parts.

Parts that belong at an edge, such as a light sensor or a socket, are chosen
in its form. Fritzing remembers them until the sketch is closed. Still to do:
parts that belong close together, such as a chip and its capacitor.

Nothing changes for sighted people unless they choose a new command:

- The normal Gerber export, Autoroute, the design check and the place where a
  new part lands all stay as they are.
- Arrange Parts is for everyone. It leaves locked parts alone, asks first if
  traces are already drawn, and one undo puts everything back.

Soldering and boards made to be read by touch are not part of this.

The test circuit is a light detector for a blind person, with a pitch that
rises as the light gets brighter. The design is in
`audible_light_detector.md`. A test program has taken it from breadboard
wiring to a checked zip. Arranged, its board is 45 by 52 millimeters.
Before, it was the standard 84.6 by 56.3.

Done when: a board maker accepts the zip for the light detector, and the
board works.

### Then: make your own parts

Sooner or later, a circuit needs a part that Fritzing does not have. The Parts
Editor is not a way in for blind people. It needs drawings made in another
program, and pins are matched to them by clicking on the picture.

**Make a Part** (built, but not yet tried with a screen reader) is a form
filled in from the datasheet:

1. Name, description and search words.
2. Type of part: legs in one row, legs in two rows, or a round part with legs.
3. Number of pins, and the name of each one.
4. Distance between pins, distance between rows, and thickness of the legs.
5. Body size, and how to tell which way round the part goes, such as a longer
   leg.

Fritzing then draws every view, works out the hole and copper sizes, and reads
all the measurements back in words. It warns about likely mistakes, such as
holes smaller than the legs or copper that touches. The part goes into My
Parts, can be found with Add Part, and can be saved as a file to share.

A second command, **Describe Part**, reads out the same measurements for any
part, so a downloaded part can be compared with its datasheet.

The Parts Editor stays as it is for people who draw their own. Its forms for
the name, description, tags and pins still need checking with a screen reader.

Done when: a blind person makes a part from a datasheet without help, and it
passes the checks for a board maker.

### Then: check the rest of Fritzing against the rule

Go through every menu, window and view, and list what cannot be done by
keyboard and screen reader. Known places to check first:

- Opening and importing part files, and the parts bins
- The size and shape of the circuit board, and mounting holes
- Moving one part or drawing one trace in the PCB view
- The Schematic view
- The settings windows

## Notes for developers

- **Grid data:** a new `BreadboardGridModel` built from the breadboard's
  connectors. Use hole positions and bus data as well as names, because names
  differ between breadboards.
- **Grid control:** a new `BreadboardGridView`, based on `QTableView`, in its
  own dock.
- **Connections:** `ConnectorItem::collectEqualPotential` already follows
  strips and wires.
- **Wires:** `SketchWidget::createWire` already builds an undoable wire
  between two connectors and can carry it to the other views.
- **Placing:** the useful part of `SketchWidget::dropItemEvent` is tied to
  the mouse drop. Move it into a shared function that both use, so that
  keyboard and mouse give the same result.
- **Landing in holes:** line up the first pin with the chosen hole, then let
  the existing `findConnectorsUnder` decide what is connected. Do not write a
  second set of connection rules.
- **Bendable legs:** 125 core part files define them. Use the existing leg
  commands so undo works.
- **Speech:** use one `announce()` function. `QAccessibleAnnouncementEvent`
  needs Qt 6.8, but the project allows 6.5.3, so older versions need a
  fallback such as a readable status field.
- **Build instructions:** create them from the same circuit data as the
  Circuit Report. Never write them with the AI helper, since every hole must
  be exact.
- **AI helper:** give the model a short, fixed list of commands to call, and
  check every value it returns. Keep the model behind one interface so it can
  be swapped. Treat text in part files and sketches as data, not as
  instructions to the model.
- **Wording:** keep all spoken text translatable and in one place.
- **Existing arrow keys:** leave them alone in the picture for sighted users.
  Only the grid gets the new behaviour.

## Testing

- Automatic tests for hole names, strips, the centre gap and missing rail
  holes, on all the standard breadboards
- Automatic tests that a part or wire added by keyboard matches one added by
  mouse, including undo and the other two views
- An automatic check that every control in the grid has a name
- A check at each stage that mouse dragging, wiring, existing shortcuts and
  the starting window layout have not changed
- An automatic test that follows the saved build instructions on an empty
  breadboard and checks that every connection matches the original
- A fixed set of typed requests for the AI helper, including unclear and
  impossible ones, run again whenever the model changes
- Your own testing at the end of each stage, which decides if it is done

## Risks

- **Too much speech.** Moving quickly has to stay quick. Test this early.
- **Key clashes.** Screen readers use some keys themselves. Test with each.
- **Unusual parts.** Odd shapes may not line up with holes. Start with common
  parts and say clearly when a part is not supported.
- **Two views disagreeing.** Avoid this by keeping only one copy of the
  circuit, which both the grid and the picture read.
- **The AI helper being wrong.** Small models can sound sure and be mistaken.
  Reading back the steps and using Fritzing's own checks limits the harm.
- **Acceptance by the Fritzing project.** Contact the maintainers early if
  you want this in the official version.

## Decisions for you

1. Which screen reader and version do you use, and do you use braille?
2. Should left and right follow the 63 columns, as drawn, or would you prefer
   the columns to run down the page like spreadsheet rows?
3. Are single letter keys such as W and P comfortable, or do you prefer Ctrl
   combinations?
4. Is this for your own use first, or for the official Fritzing project?

My suggestion is NVDA first because it is free for testers, columns as drawn,
single letters, and your own use first.

## Sources

APH project instructions, used as the model for the build instructions:

- Snap Circuits Jr. Access Kit, 2017:
  <https://media.aph.org/app/uploads/2021/06/Snap-Circuits-Jr-Project-Instructions.pdf>
- Snap Circuits Junior, projects 1 to 130:
  <https://media.aph.org/app/uploads/2023/06/Snap-Circuits-Jr-130-Instructional-Manual-Accessible.pdf>
