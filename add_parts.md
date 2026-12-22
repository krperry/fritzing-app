# Finding and adding parts from the keyboard

These are the steps for testing part placement on the breadboard with a
screen reader. You add parts in the Breadboard Grid, not in the Parts panel
that F6 goes to. The Parts panel is made of pictures and still needs a mouse.

Press Enter, Escape and the letter keys on their own, without Ctrl or Alt.

## 1. Get to the breadboard grid

1. Start Fritzing. A new, empty sketch has one breadboard in it.
2. Press Ctrl+Shift+B. This opens the grid from any view.
3. You should hear a hole, such as "Upper rails. Black. Rail Z 3, empty".
   The arrow keys now move from hole to hole.

The color, red or black, is only spoken when you move onto a power rail.

If you get lost, press Ctrl+Shift+B again. It always brings you back.

## 2. Find and place a resistor

1. Press Ctrl+G, type `E10` and press Enter. You are at hole E10.
2. Press P. The Choose a Part window opens in its search field.
3. Type `resistor` and wait a moment. You hear how many parts were found.
4. Press Down Arrow to go to the results. Up and Down move through them.
   Up from the first result goes back to the search field.
5. On the resistor you want, press Enter.
6. You are back in the grid, holding the resistor. You hear where each pin
   would go: "Holding 220Ω Resistor. Pin 0 at E10, Pin 1 at E14".
7. Use the arrow keys if you want to move it. The new holes are spoken.
8. Press Enter to put it down. You hear "Placed R1" and the holes it is in.

To stop without adding anything, press Escape.

## 3. Place an LED one leg at a time

1. Press Ctrl+G, type `A20` and press Enter.
2. Press P, type `LED`, press Down Arrow, then Enter on "Red LED - 5mm".
3. Press B to choose a hole for each leg.
4. It asks for the cathode, the negative leg. Press Enter to use A20.
5. It asks for the anode, the positive leg. Go to A25 and press Enter.
6. You hear "Placed LED1", with the cathode in A20 and the anode in A25.

## 4. Place a chip

1. Press Ctrl+G, type `E30` and press Enter.
2. Press P, type `555`, press Down Arrow, then Enter on "555 Timer, package
   DIP8".
3. Press Enter to put it down. It sits across the centre gap, in rows E and F.

A chip that is not across the gap gives a warning, because its pins would be
joined together. Try it from A30 to hear one.

## 5. Add a part that is not on the breadboard

1. Press P, type `arduino uno`, press Down Arrow, then Enter.
2. It goes beside the breadboard by itself.
3. Press L for the list of parts. Right Arrow on a part opens its pins.
4. Press Ctrl+Shift+B to go back to the grid.

For a battery, press O while you are holding it to put it beside the
breadboard.

## 6. Change your mind

First go to a hole that has the part in it. Alt+Right and Alt+Left jump from
part to part.

- **M:** pick the part up and move it.
- **R:** pick it up and turn it. Press R again to keep turning.
- **Delete:** delete it.
- **Ctrl+Z:** undo. You hear what was undone.
- **Enter:** open a menu of everything you can do at this hole.

If you hear a warning when you put a part down, press Enter again to put it
there anyway, or Escape to cancel.

## On a Mac

Use Command instead of Ctrl, and Option instead of Alt. This has not been
tested on a Mac yet.
