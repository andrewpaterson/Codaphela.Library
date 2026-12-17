/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SNES_CONTROLLERS_H__
#define __SNES_CONTROLLERS_H__
#include "BaseLib/PrimitiveTypes.h"


//A SNES controller's buttons, each a bit in the order the controller sends them.
#define SNES_B					0x0001
#define SNES_Y					0x0002
#define SNES_SELECT				0x0004
#define SNES_START				0x0008
#define SNES_UP					0x0010
#define SNES_DOWN				0x0020
#define SNES_LEFT				0x0040
#define SNES_RIGHT				0x0080
#define SNES_A					0x0100
#define SNES_X					0x0200
#define SNES_L					0x0400
#define SNES_R					0x0800
#define SNES_BUTTONS			0x0FFF
#define SNES_CONTROLLERS		2


//An emulated computer's two SNES controller ports, as the host's keys drive them (CSNESKeys): the buttons pressed on each
//controller (SetButtons, SNES_* bits), and the name of the key mapping it has, "" for a controller that isn't plugged in.
//The buttons are set on the window's thread while the computer runs on its own.
class CSNESControllers
{
public:
	virtual				~CSNESControllers(void) {}

	virtual void		SetButtons(int iController, uint16 uiButtons) =0;
	virtual void		SetKeys(int iController, const char* szKeys) =0;
	virtual const char*	GetKeys(int iController) =0;
};


#endif // __SNES_CONTROLLERS_H__
