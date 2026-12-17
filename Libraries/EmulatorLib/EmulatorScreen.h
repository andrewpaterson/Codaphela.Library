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
#ifndef __EMULATOR_SCREEN_H__
#define __EMULATOR_SCREEN_H__
#include "BaseLib/PrimitiveTypes.h"


//An emulated computer's picture, as a window shows it (CEmulatorScreenDraw).  The computer draws on its own thread and the
//window asks on its, so whatever is one has a lock for these.
class CEmulatorScreen
{
public:
	virtual			~CEmulatorScreen(void) {}

	//The last whole frame into puiDest, uiMaxWidth pixels a row and as much of it as fits, and its size: a uint32 a pixel,
	//blue in its lowest byte, then green and red.  False, with a size of 0, while there is no picture.
	virtual bool	GetFrame(uint32* puiDest, uint32 uiMaxWidth, uint32 uiMaxHeight, uint32* puiWidth, uint32* puiHeight) =0;
	//The frames drawn so far: different when there is a new one to take.
	virtual uint64	NumFrames(void) =0;
	//Whether there is a picture.
	virtual bool	IsSignal(void) =0;
	//How many times across and down the frame shows each of the program's pixels.
	virtual uint32	GetPixelRepeat(void) const =0;
};


#endif // __EMULATOR_SCREEN_H__
