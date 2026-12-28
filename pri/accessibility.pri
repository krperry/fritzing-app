# /*******************************************************************
# Part of the Fritzing project - http://fritzing.org
# Copyright (c) 2007-08 Fritzing
# Fritzing is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
# Fritzing is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
# You should have received a copy of the GNU General Public License
# along with Fritzing. If not, see <http://www.gnu.org/licenses/>.
# ********************************************************************/

HEADERS += \
src/accessibility/announce.h \
src/accessibility/arrangedialog.h \
src/accessibility/boardarranger.h \
src/accessibility/boardfiles.h \
src/accessibility/breadboardgridmodel.h \
src/accessibility/breadboardgridpanel.h \
src/accessibility/breadboardlayout.h \
src/accessibility/circuitlistpanel.h \
src/accessibility/circuitrows.h \
src/accessibility/circuittext.h \
src/accessibility/circuittextdialog.h \
src/accessibility/controlnames.h \
src/accessibility/focusoutline.h \
src/accessibility/quietaccessible.h \
src/accessibility/heldpart.h \
src/accessibility/insidedialog.h \
src/accessibility/keyboardhelpdialog.h \
src/accessibility/partarrangement.h \
src/accessibility/partchooserdialog.h \
src/accessibility/partmaker.h \
src/accessibility/partmakerdialog.h \
src/accessibility/pcbtext.h \
src/accessibility/simulatorreader.h \
src/accessibility/speechsettings.h \
src/accessibility/timedreadings.h \
src/accessibility/timedreadingsdialog.h \
src/accessibility/tone.h

SOURCES += \
src/accessibility/announce.cpp \
src/accessibility/arrangedialog.cpp \
src/accessibility/boardarranger.cpp \
src/accessibility/boardfiles.cpp \
src/accessibility/breadboardgridmodel.cpp \
src/accessibility/breadboardgridpanel.cpp \
src/accessibility/breadboardlayout.cpp \
src/accessibility/circuitlistpanel.cpp \
src/accessibility/circuitrows.cpp \
src/accessibility/circuittext.cpp \
src/accessibility/circuittextdialog.cpp \
src/accessibility/controlnames.cpp \
src/accessibility/focusoutline.cpp \
src/accessibility/quietaccessible.cpp \
src/accessibility/insidedialog.cpp \
src/accessibility/keyboardhelpdialog.cpp \
src/accessibility/partarrangement.cpp \
src/accessibility/partchooserdialog.cpp \
src/accessibility/partmaker.cpp \
src/accessibility/partmakerdialog.cpp \
src/accessibility/pcbtext.cpp \
src/accessibility/simulatorreader.cpp \
src/accessibility/sketchwidget_keyboard.cpp \
src/accessibility/speechsettings.cpp \
src/accessibility/timedreadings.cpp \
src/accessibility/timedreadingsdialog.cpp \
src/accessibility/tone.cpp

win32: LIBS += -luser32 -lwinmm
