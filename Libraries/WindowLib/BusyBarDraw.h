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
#ifndef __BUSY_BAR_DRAW_H__
#define __BUSY_BAR_DRAW_H__
#include "SupportLib/ColourARGB32.h"
#include "CanvasDraw.h"


//How long a busy bar's bar takes from one side to the other.
#define BUSY_BAR_ACROSS_MS	1000


//One part in so many of a busy bar's width is its bar.
#define BUSY_BAR_PARTS		4


//Draws a busy bar: the whole canvas in the track colour, then a bar on it where it has got to on its way from side to side.
class CBusyBarDraw : public CCanvasDraw
{
CONSTRUCTABLE(CBusyBarDraw);
DESTRUCTABLE(CBusyBarDraw);
protected:
	ARGB32	msTrack;
	ARGB32	msBar;
	int32	miTime;  //Milliseconds since it last set out from the left, under twice BUSY_BAR_ACROSS_MS.

public:
	void	Init(ARGB32 sTrack, ARGB32 sBar);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;

	void	Advance(int64 iMilliseconds);
	int32	GetBarWidth(int32 iWidth);
	int32	GetBarLeft(int32 iWidth);
};


#endif // __BUSY_BAR_DRAW_H__

