/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BUSY_BAR_H__
#define __BUSY_BAR_H__
#include "BusyBarDraw.h"
#include "Canvas.h"


//A thin bar that goes from side to side while something is done that can't say how far it is (CProgressBar is for
//what can).  It is iHeight pixels high and as wide as it is laid out: give it CSH_Stretch in its container to fill
//the width.
//
//It doesn't move by itself: whoever shows it calls Advance from the window's ticks, and asks for the next one.  The
//work has to leave the window ticking, by being done on another thread say.
class CBusyBar : public CCanvas
{
CONSTRUCTABLE(CBusyBar);
DESTRUCTABLE(CBusyBar);
protected:
	Ptr<CBusyBarDraw>	mpDraw;

public:
	void	Init(Ptr<CWindow> pWindow, ARGB32 sTrack, ARGB32 sBar, int32 iHeight);
	void	Class(void) override;
	void	Free(void) override;

	void	Advance(int64 iMilliseconds);
	int32	GetBarLeft(void);
	int32	GetBarWidth(void);
};


#endif // __BUSY_BAR_H__

