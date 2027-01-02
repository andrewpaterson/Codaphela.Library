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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "BusyBar.h"


//////////////////////////////////////////////////////////////////////////
//
// At the left, in sTrack with sBar for what moves.  As wide as it is laid
// out (no width of its own) and iHeight pixels high.
//
//////////////////////////////////////////////////////////////////////////
void CBusyBar::Init(Ptr<CWindow> pWindow, ARGB32 sTrack, ARGB32 sBar, int32 iHeight)
{
	PreInit();

	OTMallocHeld<CBusyBarDraw>(mpDraw, sTrack, sBar);
	CCanvas::Init(pWindow, mpDraw);
	SetDesiredSize(0, iHeight);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBusyBar::Class(void)
{
	CCanvas::Class();
	//noinspection RepeatedExpression: each class declares its own fields.
	M_Pointer(mpDraw);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBusyBar::Free(void)
{
	CCanvas::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// So many milliseconds have gone by since the last call.  The bar is drawn
// again if that moved it.
//
//////////////////////////////////////////////////////////////////////////
void CBusyBar::Advance(int64 iMilliseconds)
{
	int32	iOld;

	iOld = GetBarLeft();
	mpDraw->Advance(iMilliseconds);
	if (GetBarLeft() != iOld)
	{
		Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels of its width that the bar is at.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusyBar::GetBarLeft(void) { return mpDraw->GetBarLeft(GetActualSize().x); }
int32 CBusyBar::GetBarWidth(void) { return mpDraw->GetBarWidth(GetActualSize().x); }

