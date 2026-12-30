# Accessibility changes to document

This lists what the accessibility work changes for people using Fritzing, so
the documentation can be updated. Add to it whenever something changes.

## Changes everyone may notice

- **Ctrl+Tab and Ctrl+Shift+Tab** now move between the view tabs (Welcome,
  Breadboard, Schematic, PCB, Code) from anywhere in the main window, and
  wrap around. Before, they moved between the open code files when you were
  in the Code view, and between bins when you were in the parts bin. Code
  files and bins can still be changed by clicking.
- **Switching the active copper layer** in the PCB view moved from
  Ctrl+Shift+Tab to Ctrl+Shift+L, because Ctrl+Shift+Tab now goes to the
  previous view tab. Ctrl+Shift+1, 2 and 3 still choose a layer directly.
- **Going to the Code view with Ctrl+Tab** puts the keyboard in the code, as
  clicking the tab does. Tab types a tab there; F6 or Ctrl+Tab leaves it.
- **View menu** has three new commands: Explore Breadboard Grid
  (Ctrl+Shift+B), Next Area (F6) and Previous Area (Shift+F6). They are also
  in the View menu of the Code view.
- **Window menu** has a new Breadboard Grid entry.
- **Breadboard Grid panel** is hidden until it is opened. If it is open when
  Fritzing closes, it opens again next time, and the keyboard starts in it.
- **Window menu** also has Circuit List. It shows what is in the Schematic
  or PCB view as a list of parts, pins and connections. For the PCB, it also
  has problems, the board, and where each part is. It is hidden until it is
  opened. It only reads the circuit; the picture is still used to change it.
- **Keyboard focus outline:** a black and white outline shows where the
  keyboard is. It appears when Tab, F6 or the arrow keys are used to move
  around, and goes away at the next mouse click. Moving a part in the
  picture with the arrow keys does not make it appear.
- **Help menu** has two new entries at the top: Keyboard Help (F1) and
  Keyboard Tutorial (Shift+F1). F1 did nothing before.
- **File menu, Export** has a new entry, Build Instructions as Text. It saves
  numbered steps for building the breadboard circuit by hand.
- **Routing menu** has a new entry in the Breadboard and PCB views, PCB
  Report. It describes the circuit board in words: parts that are not on the
  board, connections without copper, outlines that overlap, the size of the
  board, and where each part is. It changes nothing in the sketch.
- **Pick and place file:** three mistakes are fixed. Parts turned 90 or 270
  degrees were half a turn off, many through-hole parts were marked SMT, and
  some surface mount parts were missing. Anyone who corrects the angles by
  hand now needs to stop.
- **Part menu** has Make a Part. It is a form that makes a simple new part
  from its measurements, without drawing. The part goes into My Parts. The
  Parts Editor has not changed.
- **Routing menu** has Arrange Parts in the same two views. It moves parts
  closer together and fits the board around them, or makes the board the size
  you choose. Parts can be marked to go at an edge. It leaves locked parts
  alone, and one undo puts everything back.
  Only plain rectangular boards can be arranged. The size changes even if the
  board is locked, because Fritzing locks every new board.
- **Routing menu** has Make PCB in the same two views. It offers to arrange
  the parts first. It runs Autoroute with
  a little more space than the design check asks for, runs the design check,
  tries again with other amounts of space if that fails, and saves one zip
  file. It asks before replacing traces, and one undo takes the new ones away.
  Autoroute itself has not changed.
- **Routing menu** also has Save Files for a Board Maker in the same two
  views. It runs the checks of the PCB Report and the design check, and saves
  nothing if there is a problem. Otherwise it saves one zip file, after
  reading the files back to check them. The Gerber export in the File menu
  has not changed, and still does not check the board.
- **Inspector:** after you type a value and press Enter, the keyboard stays on
  that field. Before, some fields lost it.
- **Highlight in the picture:** while the grid is open, a black and white
  box marks the current hole.

## New in the Breadboard Grid panel

The grid can now change the sketch. These keys only work inside it:

- **P:** search for a part and place it. Common parts from the Core bin are
  listed first.
- **M:** move the part at this hole.
- **R:** turn the part being held, or pick up the part at this hole and turn
  it.
- **B:** while holding a part whose legs bend, choose a hole for each leg.
- **O:** while holding a new part, put it beside the breadboard. Parts that
  do not plug in, such as an Arduino, go there by themselves.
- **Enter:** put the part down. If there is a problem, such as two legs in
  one strip, it warns first and a second Enter goes ahead. When nothing is
  held, Enter opens a menu of commands for the hole.
- **Escape:** cancel, with nothing changed.
- **Delete or Backspace:** delete the part or wire at this hole. It also
  works on a part in the Parts and pins list.
- **W:** start a wire at this hole, then W or Enter at the other end. It also
  works on a pin in the Parts and pins list. It warns if the hole is used or
  the two ends are already joined.
- **K:** choose the color of the wire being drawn, or of a wire at this hole.
  As with the mouse, new wires use the last color chosen.
- **T:** open the Circuit Report, which lists problems, parts, joined pins and
  wires as text that can be saved.
- **Shift+T:** open the PCB Report, the same as in the Routing menu.
- **S and Shift+S:** next and previous step for building the circuit by hand.
- **E:** select the part at this hole and go to its main value in the
  Inspector. It also works in the Parts and pins list.
- **X:** run or stop the simulator, the same as the Simulate button.
- **Q:** what every part is doing while the simulator runs.
- **V:** the voltage at this hole, and the current through the part in it. It
  also works in the Parts and pins list.
- **U:** press or release a button or switch, or turn a potentiometer. It is
  the same as changing "switch status" or "knob status" in the Inspector.
- **Shift+X:** run the simulator over time, or stop it. The picture plays the
  run, as it does in Fritzing's beta Transient Mode. That mode's own menu
  entry has not changed.
- **Space:** pause a run over time, or play on. At the end, it plays again.
- **Period and comma:** one step forward and back in time. This also pauses.
  Each oscilloscope channel is spoken, and each part that is on beeps. A part
  that has just turned on beeps alone.
- **In a sketch without LEDs,** period and comma beep for the oscilloscope
  channels instead, in the order they are spoken. Channel 1 beeps once,
  channel 2 twice, and so on. A higher pitch is a higher voltage, from the
  lowest to the highest that channel has in the run.
- **J and Shift+J:** next and previous time something goes on or off, or high
  or low.
- **H:** open Readings Over Time: a summary, a table that can be saved as a
  spreadsheet file, and any signal as sound. A higher pitch is a higher value.
- **While the simulator runs** and the grid is open, LEDs, motors and buzzers
  that turn on or off are given as tones, words or both. Words are short, and
  parts that change together are said together: "LED3, LED5 and M4 on". Press
  V or Q for the current or voltage.
- **In a run over time,** speech does not fall behind. If changes come too
  fast, only the latest for each part is said, and then how many were left
  out. A warning is said once in each run. Stepping gives every change.
- **Tones:** an LED beeps once, a motor twice and a buzzer three times. Each
  part has its own pitch among its kind, in the order of their names, and
  each is 1.8 times the one before. With more than five of a kind the pitches
  are closer together. More current makes the beep of an LED louder, up to 20
  milliamps. Turning a potentiometer beeps the LEDs that it changes. The
  beep for turning off is short and soft; in a run over time there is none.
  With the grid closed there is no sound.
- **When a run over time ends,** a summary is spoken.
- **Speech and sound settings,** in the grid's Enter menu, choose how much is
  said for each hole, and tones, words or both for parts that turn on or off.
  They also choose if a summary is spoken when a run over time ends, and if
  its first signal is played as sound; that is off to begin with. The earlier
  choices for beeps and speech are kept.
- **If the circuit changes during a run started with Shift+X,** the run begins
  again from the start.
- **Ctrl+Z and Ctrl+Y:** undo and redo as before, and now say what changed.

On boards drawn with colored lines beside the power rails, the grid says "Red"
or "Black" when you move onto a rail, but not as you move along it. Red is
normally plus and black is normally minus. The black rail's line is drawn blue
in the picture. These are only markings; a rail has power when something is
connected to it.

While a part is held, a dashed outline in the picture shows where it would
go. Deleting a part this way also deletes wires joined directly to it, the
same as the Delete key in the picture.

While a wire is being drawn, a thin line shows it in the picture. The
finished wire is the same as one drawn with the mouse.

A tutorial for building a circuit is in `tutorial.md`, with more on wires in
`add_wires.md`.

## Names for screen readers

Buttons and fields that were read without a name now have one. Nothing looks
different on the screen. They include the Parts bin menu button, the part
search field, every Inspector field, the zoom controls, the Welcome page
lists, and the unclear buttons in Preferences and the Parts Editor.

On the Welcome page, the keyboard can now reach New Sketch, Open Sketch,
Projects, Blog, the web page links, All Tips and Next Tip, and Enter or Space
presses them. Before, they only worked with a mouse. In the lists of recent
sketches and news, the arrow keys choose and Enter opens, and each list is one
Tab stop. The tip of the day is read when Tab comes to it.

One more small change on the Welcome page: the empty, invisible button after a
recent sketch is no longer a Tab stop.

## Changes only when a screen reader is running (Windows)

- When a sketch opens in the Breadboard view, or you move to that tab with
  Ctrl+Tab, the Breadboard Grid opens and the keyboard moves into it.
- Ctrl+Tab and Ctrl+Shift+Tab speak once, about the place you land on. In the
  Breadboard view that is the sketch name, the tab, the hole and what is in
  it. In the Welcome view it is a recent sketch: the newest one, or
  later the one you were on. The Code view says that this is the editor.
- Going to the Schematic or PCB view with Ctrl+Tab opens the Circuit List and
  puts the keyboard in it.
- The window title no longer has the name of the view, such as
  "[Breadboard View]", because it was read again each time it changed.
- Coming back to Fritzing from another program reads the sketch name, the tab
  and the control that has the keyboard, as after Ctrl+Tab.
- Choosing a command in a menu that opens a dialog reads only the dialog, not
  the control behind it first.
- NVDA no longer reads all the text of a report, the help, Make a Part,
  Arrange Parts, Readings Over Time or Preferences when it opens. It reads
  the title and the control that has the keyboard.
- F6 reads each area once, with its name. The tabs of the parts bin are read
  once too.
- Lists on the Welcome page and in Choose a Part have their name read once,
  with the first item, not twice.
- Coming back to the Breadboard Grid, such as after Escape in the part search
  or in Go to Hole, reads only the hole and what is in it. The rest of the
  strip is read again after moving. The grid is no longer given to screen
  readers as a table, so they do not add its name, the column heading, or row
  and column numbers.
- Choose a Part and Go to Hole open inside the Fritzing window, not as
  windows of their own, so that closing them does not read the window title.
- The search field in Choose a Part no longer has the access key Alt+S,
  because it was read out each time. The keyboard starts in that field, and
  Up from the first result goes back to it.

## Keys on each system

- **Linux:** the same keys as Windows.
- **Mac:** Command instead of Ctrl, and Option instead of Alt, with two
  exceptions. Control+Tab and Control+Shift+Tab step through the view tabs,
  and Control+Command+Right and Left also work for F6 and Shift+F6.

The Mac and Linux keys have not been tested on those systems yet.

## Not changed

- Dragging parts, drawing wires, clicking, and moving parts in the picture
  with the arrow keys.
