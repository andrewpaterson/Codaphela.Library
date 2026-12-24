/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include "TreeRowDraw.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeRowDraw::Init(void)
{
	PreInit();
	PostInit();
}


void CTreeRowDraw::Class(void)
{
	Transient();  //The UI is built by code: never saved.
}


void CTreeRowDraw::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeRowCanvasDraw::Init(void)
{
	PreInit();
	CCanvasDraw::Init();
	miNode = -1;
	PostInit();
}


void CTreeRowCanvasDraw::Class(void)
{
	CCanvasDraw::Class();
	M_Pointer(mpRowDraw);
	U_Int32(miNode);
}


void CTreeRowCanvasDraw::SetNode(Ptr<CTreeRowDraw> pRowDraw, int32 iNode)
{
	mpRowDraw = pRowDraw;
	miNode = iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas's pixels may only be the part of it that shows, so the
// owner is told where the whole of it would start in them.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeRowCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	Ptr<CImage>	pImage;
	CImageDraw	cDraw;
	CInt32Rect	cArea;
	SInt32Vec2	sNative;

	if (!pCanvas->IsValid() || (miNode == -1))
	{
		return true;
	}
	pImage = pCanvas->BeginPixels(&cArea);
	if (pImage.IsNull())
	{
		return true;
	}
	sNative = pCanvas->GetNativeOrigin();
	cDraw.Init(&pImage);
	cDraw.SetColour(ARGB32(0));
	cDraw.DrawBox(cArea.GetLeft(), cArea.GetTop(), cArea.GetRight() - 1, cArea.GetBottom() - 1, true);
	mpRowDraw->DrawRow(miNode, &cDraw, SInt32Vec2(-sNative.x, -sNative.y), pCanvas->GetActualSize().y);
	cDraw.Kill();
	pCanvas->EndPixels();
	return true;
}

