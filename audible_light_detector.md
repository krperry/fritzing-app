# Audible Light Detector – Version 2.1

## Project description

an  audible small light detector . Hold down the button and it makes a
tone. Darkness gives a low pitch, and more light gives a higher pitch. A small
knob sets the volume.

It runs on one CR2032 coin cell. A phototransistor changes the timing of a
TLC555 oscillator, and a passive piezo turns the output into sound. There is
no microcontroller and nothing to program.

This version has been calculated but not built. Try it on a breadboard before
ordering a circuit board.

## What changed from version 2.0

- A volume knob, R5, sits between the timer and the piezo. It turns the sound
  down to nothing, and does not change the pitch.
- The second leg of the piezo now goes to the positive rail, not to ground.
  Wired that way, the knob uses very little of the coin cell. See "Volume
  knob" below.

## What changed from version 1.0

- One 3 volt coin cell replaces the three AA batteries.
- A push button that you hold replaces the power switch, so the battery is
  disconnected when you let go.
- The three knobs that set the pitch are gone, to save space. Fixed resistors
  set it instead.
- The light sensor is now a TEPT4400. It is 3 mm wide, has two legs, and
  responds to light much like the human eye.
- The timing parts are wired differently. In version 1.0 the light could only
  speed up half of each cycle, so the pitch changed by about one octave. Now
  it changes by about three.

## Parts list

- **U1:** TLC555CP timer, 8-pin DIP. Do not use an ordinary NE555, because it
  needs more than 3 volts.
- **Q1:** Vishay TEPT4400 phototransistor, 3 mm, two legs.
- **R1:** 47 kΩ resistor, 1/4 W. Sets the pitch in darkness.
- **R2:** 2.2 kΩ resistor, 1/4 W. Sets the highest pitch.
- **R3:** 1 kΩ resistor, 1/4 W. Limits the current through Q1.
- **R4:** 330 Ω resistor, 1/4 W. Protects the timer's output.
- **R5:** 10 kΩ potentiometer with a 9 mm body and three legs in a row, 2.5 mm
  apart. This is the volume control. Buy the ordinary "linear" kind, marked
  B10K.
- **Knob for R5:** a pointer knob, with a raised ridge or a pointed end, so
  that you can feel where the volume is set. About 15 to 20 mm wide is easy to
  turn. Its hole must match the size and shape of the shaft on R5.
- **C1:** 100 nF ceramic capacitor. Sets the timing.
- **C2:** 100 nF ceramic capacitor. Steadies the supply next to U1.
- **C3:** 10 nF ceramic capacitor. Steadies U1 pin 5.
- **C4:** 10 µF electrolytic capacitor, rated 10 V or higher. Helps the coin
  cell supply short bursts of current.
- **BZ1:** passive piezo transducer, without its own tone generator. Do not
  use an active buzzer.
- **SW1:** momentary push button, normally open.
- **BAT1:** CR2032 coin cell and holder.

For the breadboard test you also need a breadboard and jumper wires.

## Fritzing parts to use

Press P in the Breadboard Grid, type the search words, and choose the result
with the name given here. Each of these was found with those words, and has
both a breadboard shape and a circuit board shape.

Make the light sensor first, because it does not come with Fritzing. See "Make
the light sensor" below. You only need to do this once.

- **U1:** search "555". Choose "555 Timer, package DIP8 [THT]". It has the
  same pins as the TLC555CP.
- **Q1:** search "phototransistor". Choose "Phototransistor TEPT4400".
- **R1, R2, R3, R4:** search "resistor". Choose "220 Ω Resistor, package THT",
  then press E to set each value: 47k, 2.2k, 1k and 330.
- **R5:** search "rotary potentiometer". Choose "Rotary Potentiometer (Small),
  package THT". It is already 10 kΩ.
- **C1, C2, C3:** search "ceramic capacitor". Choose "Ceramic Capacitor,
  package 100 mil". It starts as 100 nF, so only C3 must be set, to 10 nF.
- **C4:** search "electrolytic capacitor". Choose "Electrolytic Capacitor,
  package 100 mil". Set it to 10 µF.
- **BZ1:** search "buzzer 12mm". Choose "Buzzer 12mm, variant pth, package
  buzzer-12mm". Its board shape is 12 mm across, with pins 6.5 mm apart.
- **SW1:** search "pushbutton". Choose "Pushbutton, package [THT]", with the
  square brackets. It is the one with four legs.
- **BAT1:** search "20pth". Choose "Battery Holders, variant 20pth, package
  battcom_20mm_pth". Do not choose "20pth2". Press O instead of P for this
  one, to put it beside the breadboard, and join it with wires.

Rename each part to its label here, such as Q1, so that the reports match this
file.

### Make the light sensor

In the Breadboard Grid, press Enter and choose Make a new part. It is also in
the Part menu, as Make a Part. Fill in the form with these, which come from
the TEPT4400 datasheet:

- **Name:** Phototransistor TEPT4400
- **Label:** Q
- **Shape:** Round, with legs in one row
- **Pins:** type these two lines:
  - emitter: the longer leg
  - collector: the shorter leg
- **Distance between legs:** 2.54
- **Thickness of a leg:** 0.7. The datasheet says 0.5, plus up to 0.2.
- **Body diameter:** 3.2

Read "What will be made" at the end of the form, then choose Make Part.

### Pin names in Fritzing

Fritzing uses its own names for some pins:

- **U1:** pin 1 is Ground, 2 is Trigger, 3 is Output, 4 is Reset, 5 is Control
  Voltage, 6 is Threshold, 7 is Discharge, and 8 is Vcc Supply Voltage.
- **Q1:** the pins are emitter and collector.
- **SW1:** terminal 1 is Pin 1 or Pin 2, which are joined. Terminal 2 is Pin 3
  or Pin 4, which are joined.
- **BZ1:** the pins are 1 and 2. Either can be the positive one.
- **R1, R2, R3, R4:** Pin 0 is left, and Pin 1 is right.
- **R5:** leg1 is the left leg, wiper is the middle leg, and leg2 is the right
  leg.
- **Ceramic capacitors:** 0 is left, and 1 is right.

### The simulator

The Q1 part has no simulator model, so Fritzing's simulator cannot test how
this circuit responds to light. Test it on a real breadboard.

## Pin assignments

U1, with the notch at the top. Pins 1 to 4 run down the left side, and pins 5
to 8 run up the right side.

- **Pin 1:** ground
- **Pin 2:** trigger
- **Pin 3:** output
- **Pin 4:** reset
- **Pin 5:** control voltage
- **Pin 6:** threshold
- **Pin 7:** discharge
- **Pin 8:** positive supply

Other parts:

- Resistors and ceramic capacitors work either way round. Left and right are
  only labels used in this file.
- C4 has a positive and a negative lead, and must go the right way round.
- R5 has its left and right legs named as you hold it with the shaft pointing
  at you and the three legs pointing down. The middle leg is the wiper. If the
  left and right legs are swapped, nothing is harmed, but the knob works
  backwards.
- Q1 must go the right way round. The longer leg is the emitter, and the
  shorter leg is the collector. The case is round with no flat side, so check
  the legs before trimming them.
- A four-legged push button has two pairs of legs that are always joined. Use
  one leg from each pair.

## Complete connection list

The positive rail is 3 volts, after the button. The ground rail is the
battery negative.

### Power

1. BAT1 negative connects to the ground rail.
2. BAT1 positive connects to SW1 terminal 1.
3. SW1 terminal 2 connects to the positive rail.

### Timer

4. U1 pin 1 connects to the ground rail.
5. U1 pin 8 connects to the positive rail.
6. U1 pin 4 connects to the positive rail.
7. U1 pin 2 connects to U1 pin 6.

### Pitch in darkness

8. R1 (47 kΩ) left lead connects to the positive rail.
9. R1 right lead connects to U1 pin 7.
10. R2 (2.2 kΩ) left lead connects to U1 pin 7.
11. R2 right lead connects to U1 pin 2.
12. C1 (100 nF) left lead connects to U1 pin 2.
13. C1 right lead connects to the ground rail.

### Light sensor

14. R3 (1 kΩ) left lead connects to the positive rail.
15. R3 right lead connects to Q1 collector.
16. Q1 emitter connects to U1 pin 7.

### Sound

17. R4 (330 Ω) left lead connects to U1 pin 3.
18. R4 right lead connects to R5 right leg.
19. R5 middle leg connects to BZ1 positive, or to either terminal if they are
    not marked.
20. R5 left leg connects to the positive rail.
21. BZ1 other terminal connects to the positive rail, not to ground.

### Steadying the supply

22. C2 (100 nF) left lead connects to the positive rail, close to U1 pin 8.
23. C2 right lead connects to the ground rail, close to U1 pin 1.
24. C3 (10 nF) left lead connects to U1 pin 5.
25. C3 right lead connects to the ground rail.
26. C4 (10 µF) positive lead connects to the positive rail.
27. C4 negative lead connects to the ground rail.

## Check of every connection point

Everything named in one line is joined together, and to nothing else.

- **Battery positive:** BAT1 positive, SW1 terminal 1
- **Positive rail:** SW1 terminal 2, U1 pin 4, U1 pin 8, R1 left, R3 left,
  C2 left, C4 positive, R5 left, BZ1 other terminal
- **Ground rail:** BAT1 negative, U1 pin 1, C1 right, C2 right, C3 right,
  C4 negative
- **Timing:** U1 pin 2, U1 pin 6, R2 right, C1 left
- **Discharge:** U1 pin 7, R1 right, R2 left, Q1 emitter
- **Sensor:** R3 right, Q1 collector
- **Output:** U1 pin 3, R4 left
- **Loud end of the knob:** R4 right, R5 right
- **Piezo:** R5 middle, BZ1 positive
- **Control:** U1 pin 5, C3 left

## Expected pitch

These are calculated at 3 volts, for the current flowing through Q1:

- **Darkness, no current:** about 280 Hz
- **20 microamps:** about 450 Hz
- **100 microamps:** about 1,050 Hz
- **200 microamps:** about 1,650 Hz
- **400 microamps or more:** about 2,400 to 2,600 Hz, the highest pitch

The TEPT4400 datasheet gives about 200 microamps at 100 lux from a filament
bulb, or about 2 microamps for each lux. A dim room should therefore sit in
the low to middle part of the range, and a brightly lit room near the top. The
top is reached at roughly 200 lux. Other kinds of lamp may differ.

Above the highest pitch, more light makes no difference. Bright daylight and
direct sunlight will therefore sound the same.

## Volume knob

Turn R5 clockwise for louder. These are calculated, compared with version 2.0,
which had no knob:

- **All the way up:** the same loudness, less a difference too small to hear
- **Three quarters:** about 3 to 5 decibels quieter
- **Half way:** about 7 to 9 decibels quieter, or a little over half as loud
- **One quarter:** about 13 to 14 decibels quieter
- **All the way down:** silent

R5 turns about 300 degrees and stops at each end. Before you push the pointer
knob on, turn the shaft all the way counterclockwise. If the shaft lets you
choose, point the knob to about 7 o'clock. Then straight up is half way, and
about 5 o'clock is the loudest.

If you hear nothing, turn the knob up before you suspect the battery.

The knob goes to the positive rail to save the battery. In darkness the
timer's output is high for about 96 percent of the time. A knob wired to
ground would use current all that time, about 0.28 milliamps, and would double
the drain. Wired to the positive rail, it uses current only while the output
is low. That is about 0.01 milliamps in darkness, and about 0.11 in bright
light. The piezo hears the same signal either way.

Turning the volume down does not make the battery last longer.

## Battery life

The whole circuit should use about 0.26 milliamps in darkness and up to about
1.1 milliamps in bright light. A CR2032 holds about 220 milliamp hours, so
expect roughly 200 to 850 hours of holding the button down. The knob takes
only a small part of that. Nothing is used when the button is up.

## Breadboard test

1. Check every connection, and the direction of C4 and Q1, before putting in
   the battery.
2. Turn R5 all the way clockwise.
3. Cover Q1 and hold the button. You should hear a steady low tone.
4. Turn R5 the other way. The tone should fade to nothing, at the same pitch.
   Turn it back up.
5. Uncover Q1 in a lit room. The pitch should rise.
6. Shine a flashlight on Q1. The pitch should rise to its highest.
7. Let go of the button. The sound should stop.

If something needs changing:

- **No sound:** turn R5 the other way first.
- **Knob works backwards:** swap the wires to the left and right legs of R5.
- **Low tone, but light changes nothing:** Q1 is probably the wrong way round.
- **Dark pitch too low or too quiet:** use a smaller R1. 33 kΩ gives about
  385 Hz.
- **Room light already gives the highest pitch:** use a smaller R2, such as
  1.5 kΩ, to raise the top.
- **Too quiet with the knob all the way up:** try a larger piezo, or
  one rated for 1,000 to 3,000 Hz.
- **Too loud:** turn R5 down.

## Circuit board notes

- `light_detector_tutorial.md` has every step in Fritzing, from an empty
  sketch to the files for a board maker.
- Arrange Parts got this circuit onto a board of 45 by 52 mm in a test. It was
  39 by 47 mm before the knob was added. The coin cell holder, piezo and knob
  take up most of it.
- The knob's shaft points straight up from the board. A case needs a hole for
  it. The two wide tabs on R5 only hold it to the board.
- Q1 should be at the edge of the board and clear of the button, so that a
  finger does not cover it. Choose Q1 in the list of parts that belong at an
  edge, and check the PCB Report.
- C2 works best close to U1. Arrange Parts cannot be told that yet, so C2
  may end up away from U1. This circuit is slow, so that should not stop it
  from working.
- The coin cell holder, button, piezo and knob you buy must match the shapes
  used on the board. Choose the real parts before ordering.
- Coin cells are dangerous if swallowed. Use a holder or case that a child
  cannot open.

## Datasheets

- TLC555: https://www.ti.com/product/TLC555
- TEPT4400: https://www.vishay.com/en/product/81341/
