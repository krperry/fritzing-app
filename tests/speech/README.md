# Speech test

This test starts the whole program, presses keys, and checks what Fritzing
sends to a screen reader. It fails if a move is read more than once, or if
something extra is read, such as the window title.

It needs no screen reader, but it cannot tell what a particular screen reader
adds itself, such as "19 of 63". Changes still need to be heard in JAWS, NVDA
and Narrator.

On Windows, it runs on a hidden desktop, so it does not take the keyboard or
talk while you work. It uses its own settings and an empty sketch.

At the same time, it starts a second copy as if there were no screen reader.
That one checks that the lists stay closed, the keyboard goes to the picture,
and the window title is as it always was, for people who use the picture.

A third copy runs the simulator with two example circuits. It checks what is
said and which tones are asked for, with tones, words and both. The tones are
not played.

## How to run it

Build it from the main project, in a folder next to `build`:

    qmake ../phoenix.pro CONFIG+=speechtest
    nmake -f Makefile.Release

Then run `release64/SpeechTest`. It says `ok` or `FAILED` for each check, and
`ALL PASSED` at the end if all is well. The exit code is 0 if it passed.
