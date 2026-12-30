# Start here

Fritzing has a Breadboard Grid for building circuits without a mouse. You
move from hole to hole, and hear or read what is in each one.

1. Press Ctrl+Shift+B to open the grid from anywhere.
2. Move with the arrow keys.
3. Press P to place a part, and W to start a wire.
4. Press Enter for a menu of everything you can do at this hole.

Press Shift+F1 for a tutorial that builds a first circuit. You can go between
the tutorial and the grid: press Escape to close it, and Shift+F1 to open it
again at the same place.

The single letter keys only work inside the grid. On a Mac, use Command
instead of Ctrl, and Option instead of Alt. The Mac and Linux keys have not
been tested yet.

In this window, choose a topic and press Enter or Tab to read it.

# Moving around the window

- **Ctrl+Shift+B:** go to the Breadboard Grid.
- **F6 and Shift+F6:** next and previous area of the window, such as the parts
  bin, the Inspector and the grid. In the Code view, this is the way out of
  the code.
- **Ctrl+Tab and Ctrl+Shift+Tab:** next and previous view: Welcome,
  Breadboard, Schematic, PCB and Code. On a Mac, use the Control key.
- **F1:** this help.
- **Shift+F1:** the tutorial.

# The Schematic view

The schematic is a drawing of what is joined to what. The Circuit List gives
the same as text. With a screen reader, Ctrl+Tab to the Schematic view opens
it. You can also open it from the Window menu.

- **Up and Down:** next line. Each part is a line, and so is Connections.
- **Right and Left:** open and close a part, to read its pins. Each pin says
  what it is joined to.
- **Enter on a pin:** go to the next pin that is joined to it. Press it again
  to go on around the connection.
- **Letters:** go to a line that starts with them, such as R2.

The list cannot change the circuit. Use the Breadboard Grid for that.

# The PCB view

The PCB view is the circuit board: where each part sits, and the copper that
joins them. The Circuit List opens here too, with the same keys. Its lines
are:

- **To check:** press Right to read each problem.
- **Board:** its size and its mounting holes.
- **Each part:** where it is, in millimeters from the left and the top, and
  its size. Press Right for its pins. A pin says where copper is missing.
- **Connections:** everything that is joined.

To change the board, use the Routing menu. Arrange Parts places the parts,
and Make PCB also adds the copper and saves the files for a board maker.

# How the breadboard is laid out

The usual breadboard has columns 1 to 63 and rows A to J.

- The five holes A to E in one column are joined. So are F to J.
- A gap runs from side to side between rows E and F. It is not joined.
- Above row J are two long rails, Y and then Z. Below row A are X and then W.
  Every hole in a rail is joined.
- Fritzing says "Red" or "Black" when you move onto a rail. Red is normally
  plus and black is normally minus.
- Some rail columns have no hole, and the grid says "no hole" there.

# Moving in the grid

- **Arrow keys:** next hole.
- **Home and End:** first and last hole in the row.
- **Ctrl+Up and Ctrl+Down:** next group of rows, such as the rails or the
  upper half.
- **Ctrl+Left and Ctrl+Right:** next hole that is used.
- **Ctrl+G:** go to a hole by typing its name, such as E12.
- **N and Shift+N:** next and previous part.
- **Alt+arrow keys:** nearest part to the left, right, above or below.

# Finding out what is there

- **I:** full details of this hole.
- **C:** everything connected to this hole, through strips and wires.
- **L:** list of parts and their pins. Enter on a pin goes to its hole.
- **T:** Circuit Report. It lists problems first, then every part and what is
  joined. You can save it as text.
- **Shift+T:** PCB Report. It lists what is wrong with the circuit board, then
  the size of the board and where each part is.
- **Make a new part:** in the Enter menu, and in the Part menu as Make a Part.
  Type the measurements from the datasheet, and Fritzing draws the part. It
  makes parts with legs in one or two rows. Then press P and search for it.
- **Arrange Parts:** in the Enter menu and the Routing menu. It moves the
  parts on the circuit board closer together. The board can be as small as
  possible, the size it is now, or a size you type. If your size is too small,
  you hear about how small it can be. You can also check the parts that belong
  at an edge, such as a socket. One undo puts everything back.
- **Make PCB:** in the Enter menu and the Routing menu. It offers to arrange
  the parts, joins them with copper, checks the circuit board, and saves one
  zip file for a board maker. If it cannot make a good board, it tells you why
  and changes nothing.
- **Save Files for a Board Maker:** in the Enter menu and the Routing menu. It
  checks the circuit board first, and only saves if it finds no problems. You
  get one zip file, and hear its size, layers and number of holes.
- **S and Shift+S:** next and previous step for building the circuit by hand.

To save all the steps as text, use Build Instructions in the Enter menu, or
in the File menu under Export.

# Placing and changing parts

- **P:** find a part and hold it. Type a few letters, then press Down Arrow
  and Enter.
- **Arrow keys:** move the part you are holding. You hear where each pin goes.
- **Enter:** put it down. If you hear a warning, a second Enter puts it there
  anyway.
- **Escape:** cancel, with nothing changed.
- **R:** turn the part.
- **B:** choose a hole for each leg, if the legs bend.
- **O:** put a new part beside the breadboard.
- **M:** pick up the part at this hole and move it.
- **E:** change the values of the part, such as the resistor's ohms. Press
  Ctrl+Shift+B to come back.
- **Delete:** delete the part or wire at this hole.
- **Ctrl+Z and Ctrl+Y:** undo and redo. You hear what changed.

# Adding wires

- **W:** start a wire here. Go to the other end and press W again. Fritzing
  calls the jumper wires you would use on a real breadboard just wires.
- **K:** choose the color of the wire.
- **Escape:** cancel the wire.

For a part beside the breadboard, such as a battery, press L, go to the pin
and press W. Then press Ctrl+Shift+B, go to a hole and press W.

# Trying the circuit in the simulator

- **X:** run or stop the simulator.
- **U:** press or release a button or switch, or turn a potentiometer.
- **Q:** what every part is doing.
- **V:** the voltage at this hole, and the current through the part here.

You hear changes as they happen, such as "LED3 and M4 on". Each part also
beeps at its own pitch when it turns on: once for an LED, twice for a motor
and three times for a buzzer. An LED is louder with more current. When a part
turns off, the beep is short and soft. You can choose tones, words or both in
the settings below. Some parts cannot be simulated. Q tells you which.

# Running the circuit over time

Use this for a circuit that changes by itself, such as a flasher.

- **Shift+X:** run over time, or stop.
- **Space:** pause, or play on.
- **Period and comma:** one step forward and back. Each part that
  is on beeps.
- **J and Shift+J:** next and previous time something goes on or off, or high
  or low.
- **H:** Readings Over Time. It has a summary, a table that you can save as a
  spreadsheet, and any signal as sound.

If a sketch has an oscilloscope but no LEDs, each step beeps for its channels:
once for channel 1, twice for channel 2, and so on. A higher pitch is a higher
voltage.

If things change faster than they can be said, you hear the latest, and how
many changes were left out. Use J to hear each one.

If you change the circuit, such as by pressing a button with U, the run starts
again from the beginning.

# Speech and sound settings

Press Enter in the grid and choose "Speech and sound settings". You can
choose:

- How much is said when you move to a hole: short, normal or long.
- Tones, words or both, for parts that turn on or off in the simulator. Words
  are easier to follow in a circuit with many parts.
- If a summary is spoken when the run ends.
- If the first signal is played as sound when the run ends.

# What does not work yet

- The Schematic and PCB views do not have a grid. Fritzing makes a first
  version of both from your breadboard, but arranging them needs a mouse.
- Cut, paste and duplicate do not work in the grid.
- The simulator can't run every part. A buzzer is not played, but Fritzing
  says if it would buzz.
