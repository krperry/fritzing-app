# Fritzing accessibility review

Reviewed 2026-12-22 on Windows 11, branch `develop`, Qt 6.8.3.

The goal is that a blind person can build a circuit on the breadboard, get a
schematic and a circuit board from it, and send the board to be made. They
must be able to do this with a keyboard and a screen reader, with no mouse
and no sighted help.

## The short version

This is not possible today. Menus, tabs and view switching mostly work, but
the three tasks that matter most do not:

1. You cannot read the breadboard. A screen reader sees one empty box with no
   name.
2. You cannot add a chosen part. Parts are added by dragging with a mouse.
3. You cannot connect anything. Wires are drawn by dragging with a mouse.

The good news is that Fritzing already knows everything a screen reader needs
to say. Every hole has an identity, every connected strip is recorded, and
every pin has a name. That information is just never exposed.

## How this was checked

- I ran the program and read the Welcome and Breadboard windows through
  Windows UI Automation, one of the interfaces screen readers use.
- I read the source code for the breadboard, parts, wires, Inspector,
  routing and design check.
- I did not test with NVDA, JAWS or Narrator. I also did not run the Code
  view, Parts Editor, simulator or most dialogs. Findings about those need
  confirming, and are marked "from code" or listed under "Not checked".

Line numbers match the current code and will move as it changes.

## Critical: these block the goal

### 1. The breadboard is invisible to a screen reader

The breadboard view appears as a group with no name. No parts, holes or
wires appear inside it. The drawing uses a Qt graphics view, and Qt does not
expose the items in one. The source contains no custom accessibility code.

Fix: give the breadboard a real grid that a screen reader can read. See
`bb_plan.md`.

### 2. There is no cursor on the breadboard

Arrow keys do not explore. They move whatever part is selected
(`src/sketch/sketchwidget.cpp:5558`). A blind person exploring with the
arrow keys could move a part by accident and not be told.

Fix: arrow keys explore by default. Moving a part becomes a separate mode
that you turn on and that speaks.

### 3. A chosen part cannot be added from the keyboard

Parts are added through drag and drop (`sketchwidget.cpp:2132`). I found no
Enter or double-click handler in the parts bin. "Copy to Sketch" in the bin
menu adds every part in the bin, not the chosen one.

Fix: press Enter on a part to place it.

### 4. Wires cannot be made from the keyboard

A wire starts with a mouse press on a connector and follows the mouse. There
is no command that says "connect this hole to that hole".

Fix: a start-wire and finish-wire command. A function that builds a wire
between two connectors already exists (`sketchwidget.cpp:1385`).

### 5. Connections are never spoken

Which pin is in which hole, and what is joined to what, is shown by colour
and by pictures. The Inspector has a Connections section, but its values were
blank with no connector under the mouse.

Fix: speak the result of every connection, and provide a text list of all
connections.

### 6. Moving parts can depend on the mouse pointer

With Alt held, the arrow-key code looks at what is under the mouse pointer to
decide whether to drag a wire (`sketchwidget.cpp:2269`). A keyboard user's
result can depend on where an unseen pointer happens to be.

Fix: keyboard commands must only use the keyboard cursor and selection.

## High: these make other steps unusable or very hard

### 7. The parts bin opens in a view that cannot be read

Bins open as pictures. That view has no name and exposes no parts. There is a
"Show Bin in List View" command that uses a real list, but you have to know
it exists.

The list has its own problems, from code:

- Moving with the arrow keys does not update the Inspector. Only the mouse
  does.
- Category headings cannot be reached, so you do not know which category you
  are in.

Fix: use the list when a screen reader is running, update the Inspector as
you move, and speak the category.

### 8. Inspector fields have no names

These can be reached with the keyboard but have no accessible name:

- the part label
- the two location boxes
- the rotation box
- the size choice
- the mn, mpn and part number boxes

A screen reader may say only "edit" or "spin box". The visible label next to
each field is not linked to it.

Fix: link each label to its field, and name the two location boxes X and Y.

### 9. The Welcome page is mostly not reachable

"New Sketch" and "Open Sketch" cannot take keyboard focus. The recent
sketches list and the blog list can, but their items have no names.
Decorative pictures are exposed as meaningless characters.

Workaround today: Ctrl+N for a new sketch and Ctrl+O to open one.

Fix: make these real buttons and name each list item with its file name.

### 10. Problems are shown but not announced

- Trying to move a locked part flashes the part.
- Unconnected parts are highlighted while you hold the mouse on the routing
  status text.
- Some messages slide in and disappear after about four seconds.
- Status bar text changes without telling the screen reader.

Fix: send all of these through one announcement function, and keep a message
history that can be read again.

### 11. The PCB step can fail without saying so

When a part is added to the breadboard, Fritzing also puts it on the circuit
board and looks for free space. If the part does not fit, it is left off the
board, and the only record is a debug message
(`src/sketch/pcbsketchwidget.cpp:1304`). A blind user would not know.

Fix: say so, list the parts that are off the board, and offer to enlarge it.

### 12. Autorouting results need to be spoken

Autoroute has a menu command and a shortcut, which is good. Its progress and
result are in a dialog and a status label. The router may also leave
connections unfinished, which matters a great deal when ordering a board.

Fix: announce the final result, for example "12 of 14 connections routed",
and list the unfinished ones by part and pin.

### 13. Design check results are partly visual

The results are in a list that should be readable. However, the location of
each problem is shown only in red on the picture, and selecting an item
depends on a mouse press (`src/autoroute/drc.cpp`).

Fix: name the parts, the side of the board and the position in the text, and
let Enter select the part.

## Medium: these slow people down or confuse them

### 14. Unnamed controls

These also have no name:

- the bin menu button
- the zoom percentage box and the zoom slider
- the routing status box
- the parts and view tab groups

### 15. There are too many stops between areas

There are about 30 parts bin tabs in one row, and no obvious key to jump
between the breadboard, parts and Inspector.

Fix: add one key that cycles through the main areas, and direct keys to each.

### 16. Window menu items have three states

Parts, Inspector and similar items cycle through hidden, docked and floating.
The menu only exposes checked or not checked, so two states sound the same.

Fix: separate Show and Float commands, or put the state in the name.

### 17. Undo does not say what it undid

Undo is well supported, and each action has a text description. Nothing
speaks that description.

Fix: announce, for example, "Undid: Add 220 ohm resistor".

### 18. Colour carries meaning

Wire colours, connected and unconnected pins, and design errors use colour.
This also affects people who are colour blind or have low vision.

Fix: always give the same information in words, and add a high contrast
option. I did not measure contrast.

### 19. Some part data is poor for speech

Hole names in the parts files differ between breadboards. The default board
uses names such as `pin12E`, and older boards use `A1` or `A98`. Some boards
and shields name pins with codes such as `N$561`.

Fix: build spoken names in one place instead of reading raw names aloud.

## What already works

- The menu bar, main tabs and bin tabs have names.
- Most file, edit and view commands are in menus, and many have shortcuts.
- Rotate, Flip, Simulate and Share are real, named buttons.
- Undo and redo cover the main editing actions.
- Connections made on the breadboard are carried to the schematic and PCB
  views by the program. This is what makes your idea workable.
- Gerber export, which board makers use, is a menu command. There is also a
  command line export.

## Does the breadboard give you a board on its own?

Not quite. The connections carry over, but these steps remain:

1. Schematic: parts appear but are not neatly arranged, and lines between
   them are not drawn as finished wires.
2. PCB: parts must fit on the board, the copper traces must be routed, and
   the design check must pass.
3. Export: the files must be saved or the board ordered.

Each step has a menu command, so a guided, spoken "Make PCB" process looks
realistic. The breadboard should come first, since everything depends on it.

## Not checked

- Code view, Parts Editor, simulator, Preferences, Fab ordering and print
- File dialogs and the crash recovery dialog
- macOS with VoiceOver, and Linux with Orca
- Zoom, large text, contrast and high contrast themes
- Actual speech and braille output from any screen reader

## Suggested order of work

1. Breadboard grid, placing parts and wiring: findings 1 to 6
2. Parts list and Inspector: findings 7 and 8
3. Announcements: findings 10 and 17
4. PCB steps: findings 11 to 13
5. Welcome page and everything else
