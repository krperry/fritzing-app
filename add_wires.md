# Adding wires from the keyboard

These are the steps for testing jumper wires on the breadboard with a screen
reader. A wire is not in the parts search. You press W at one end, then W
again at the other end.

This builds a small circuit: a battery, a resistor and an LED. The steps for
placing parts are explained in `add_parts.md`.

## 1. Place the parts

1. Start a new sketch and press Ctrl+Shift+B to get to the grid.
2. Press Ctrl+G, type `E10` and press Enter. Press P, find a 220 ohm
   resistor whose pins land on E10 and E14, and press Enter to place it.
3. Go to A20. Press P, find "Red LED - 5mm", then press B. Press Enter to put
   the cathode in A20, go to A25, and press Enter to put the anode there.
4. Press P, find "Battery", then press O to put it beside the breadboard.

## 2. Connect the battery to the rails

The battery is not on the breadboard, so its pins are in the parts list.

1. Press L for the parts list and arrow to "VCC1, Battery".
2. Press Right Arrow to open it, then Down Arrow to the plus pin.
3. Press W. You hear "Wire started at VCC1 +".
4. Press Ctrl+Shift+B to go back to the grid, and go to Y3 on the red rail.
5. Press W. You hear "Wire added, VCC1 + to Rail Y 3" and its color.
6. Do the same from the minus pin to Z3 on the black rail.

## 3. Connect the parts

1. Go to Y10 and press W. Go to A10 and press W. This joins the red rail to
   the resistor.
2. Go to A14 and press W. Go to C25 and press W. This joins the resistor to
   the LED's anode.
3. Go to C20 and press W. Go to Z21 and press W. This joins the LED's cathode
   to the black rail.

Some rail columns have no hole, such as 8, 14 and 20. The grid says "no hole"
there.

## 4. Check it

Press C to hear which parts a hole is connected to:

- At A10: R1 Pin 0 and VCC1 +
- At E14: LED1 anode and R1 Pin 1
- At A20: LED1 cathode and VCC1 -

## Other things to try

- **K:** choose a color. While you are drawing a wire, it sets that wire's
  color. At a hole with a wire, it changes that wire. New wires use the last
  color you chose.
- **Escape:** cancel the wire you are drawing.
- **Delete:** delete the wire at this hole. You hear which wire it was.
- **Ctrl+Z:** undo.
- **Enter:** also finishes a wire you are drawing.

You get a warning if the hole is already used, or if both ends are already
joined so the wire would do nothing. Press W again to add it anyway.

If you press W on a pin in the parts list and that pin is in the breadboard,
the wire goes to the nearest empty hole joined to it. You hear which hole.

To move one end of a wire, delete it and add it again.
