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
#include "ImageCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCanvasDraw::Init(Ptr<CImageCel> pCel, bool bStretch)
{
	PreInit();
	CCanvasDraw::Init();
	mpCel = pCel;
	mbStretch = bStretch;
	meHorizontal = CSH_Left;
	meVertical = CSV_Top;
	mpBacking = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCanvasDraw::Class(void)
{
	CCanvasDraw::Class();
	M_Pointer(mpCel);
	U_Bool(mbStretch);
	U_Enum(meHorizontal);
	U_Enum(meVertical);
	M_Pointer(mpBacking);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCanvasDraw::Save(CObjectWriter* pcFile)
{
	CCanvasDraw::Save(pcFile);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCanvasDraw::Load(CObjectReader* pcFile)
{
	CCanvasDraw::Load(pcFile);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	SInt32Vec2	sSize;
	SInt32Vec2	sCelSize;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	if (mpBacking.IsNotNull())
	{
		if (!mpBacking->Draw(pCanvas))
		{
			return false;
		}
	}
	if (mpCel.IsNull())
	{
		return true;
	}

	sSize = pCanvas->GetActualSize();
	if (mbStretch)
	{
		return pCanvas->DrawCel(0, 0, sSize.x, sSize.y, mpCel);
	}
	sCelSize = GetDesiredSize();
	return pCanvas->DrawCel(AlignComponentHorizontal(meHorizontal, sCelSize.x, sSize.x), AlignComponentVertical(meVertical, sCelSize.y, sSize.y), mpCel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCanvasDraw::SetCel(Ptr<CImageCel> pCel)
{
	mpCel = pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// pBacking is drawn on the canvas before the cel; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CImageCanvasDraw::SetBacking(Ptr<CCanvasDraw> pBacking) { mpBacking = pBacking; }
Ptr<CCanvasDraw> CImageCanvasDraw::GetBacking(void) const { return mpBacking; }


//////////////////////////////////////////////////////////////////////////
//
// Left and top, the default, draw the cel at the canvas's top left.
//
//////////////////////////////////////////////////////////////////////////
void CImageCanvasDraw::SetCelAlignment(EContainerStyleHorizontal eHorizontal, EContainerStyleVertical eVertical)
{
	meHorizontal = eHorizontal;
	meVertical = eVertical;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CImageCanvasDraw::GetCel(void) const
{
	return mpCel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CImageCanvasDraw::GetDesiredSize(void)
{
	SInt32Vec2	sSize;
	CSubImage*	pcSubImage;

	if (mpCel.IsNull())
	{
		return CCanvasDraw::GetDesiredSize();
	}

	pcSubImage = mpCel->GetSubImage();
	sSize.Init(pcSubImage->GetFullWidth(), pcSubImage->GetFullHeight());
	return sSize;
}

