/*******************************************************************

Part of the Fritzing project - http://fritzing.org
Copyright (c) 2026 Fritzing

Fritzing is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Fritzing is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Fritzing.  If not, see <http://www.gnu.org/licenses/>.

********************************************************************/

#ifndef TONE_H
#define TONE_H

#include <vector>

namespace Accessibility {

/** Play levels from 0 to 1 as a tone that rises and falls with them. */
void playLevels(const std::vector<double> & levels, double seconds);

struct Beeps {
	double pitch = 440;		// Hz
	int count = 1;
	double seconds = 0.08;	// of each beep
	double loudness = 1;	// up to 2
};
/** Play groups of quick beeps, with a gap between groups. Returns how many seconds it takes. */
double playBeeps(const std::vector<Beeps> & groups, double gap);
/** The pitch that playLevels uses for a level. */
double levelPitch(double level);
/** One of several pitches that are easy to tell apart, the first is the lowest. */
double distinctPitch(int index, int count);

/** For tests: keep the groups of beeps here instead of playing them. */
void recordBeeps(std::vector<Beeps> * record);

/** Stop playLevels or playBeeps. */
void stopSound();

}

#endif
