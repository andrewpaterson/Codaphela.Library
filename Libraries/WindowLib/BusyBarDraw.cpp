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
#include "Canvas.h"
#include "BusyBarDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// At the left, about to set out.
//
//////////////////////////////////////////////////////////////////////////
void CBusyBarDraw::Init(ARGB32 sTrack, ARGB32 sBar)
{
	PreInit();
	CCanvasDraw::Init();
	msTrack = sTrack;
	msBar = sBar;
	miTime = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBusyBarDraw::Class(void)
{
	CCanvasDraw::Class();
	U_UInt32(msTrack);
	U_UInt32(msBar);
	U_Int32(miTime);
}


//////////////////////////////////////////////////////////////////////////
//
// The track, then the bar over part of it.  DrawBox includes the right and
// bottom edges of its rectangle.
//
//////////////////////////////////////////////////////////////////////////
bool CBusyBarDraw::Draw(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;
	int32		iLeft;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	sSize = pCanvas->GetActualSize();
	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		return true;
	}
	cRect.Init(0, 0, sSize.x - 1, sSize.y - 1);
	pCanvas->DrawBox(&cRect, true, msTrack);

	iLeft = GetBarLeft(sSize.x);
	cRect.Init(iLeft, 0, iLeft + GetBarWidth(sSize.x) - 1, sSize.y - 1);
	pCanvas->DrawBox(&cRect, true, msBar);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// So much later.  However long that is, the bar is where it would have got
// to.
//
//////////////////////////////////////////////////////////////////////////
void CBusyBarDraw::Advance(int64 iMilliseconds)
{
	if (iMilliseconds > 0)
	{
		miTime = (int32)((miTime + iMilliseconds) % (BUSY_BAR_ACROSS_MS * 2));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of iWidth pixels the bar covers, at least one.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusyBarDraw::GetBarWidth(int32 iWidth)
{
	return (iWidth > BUSY_BAR_PARTS) ? iWidth / BUSY_BAR_PARTS : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in iWidth pixels the bar begins: on its way to the right, or on its
// way back.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusyBarDraw::GetBarLeft(int32 iWidth)
{
	int32	iAcross;

	iAcross = (miTime <= BUSY_BAR_ACROSS_MS) ? miTime : BUSY_BAR_ACROSS_MS * 2 - miTime;
	return (int32)((int64)(iWidth - GetBarWidth(iWidth)) * iAcross / BUSY_BAR_ACROSS_MS);
}

