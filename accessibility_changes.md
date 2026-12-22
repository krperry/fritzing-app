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
- **Going to the Code view with Ctrl+Tab** leaves the keyboard on the Code
  tab, and Tab then moves into the code. Clicking the tab still goes straight
  into the code.
- **View menu** has three new commands: Explore Breadboard Grid
  (Ctrl+Shift+B), Next Area (F6) and Previous Area (Shift+F6). They are also
  in the View menu of the Code view.
- **Window menu** has a new Breadboard Grid entry.
- **Breadboard Grid panel** is hidden until it is opened. If it is open when
  Fritzing closes, it opens again next time, and the keyboard starts in it.
- **Keyboard focus outline:** a black and white outline shows where the
  keyboard is. It appears when Tab, F6 or the arrow keys are used to move
  around, and goes away at the next mouse click. Moving a part in the
  picture with the arrow keys does not make it appear.
- **Highlight in the picture:** while the grid is open, a black and white
  box marks the current hole.

## Changes only when a screen reader is running (Windows)

- When a sketch opens in the Breadboard view, or you move to that tab with
  Ctrl+Tab, the Breadboard Grid opens and the keyboard moves into it.

## Keys on each system

- **Linux:** the same keys as Windows.
- **Mac:** Command instead of Ctrl, and Option instead of Alt, with two
  exceptions. Control+Tab and Control+Shift+Tab step through the view tabs,
  and Control+Command+Right and Left also work for F6 and Shift+F6.

The Mac and Linux keys have not been tested on those systems yet.

## Not changed

- Dragging parts, drawing wires, clicking, and moving parts in the picture
  with the arrow keys.
