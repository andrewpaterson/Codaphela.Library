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
#include "StandardLib/Objects.h"
#include "Canvas.h"
#include "TagLabel.h"


#define TAG_LABEL_BESIDE	8	//Between the text and the block's ends,
#define TAG_LABEL_ABOVE		2	//and its top and bottom.
#define TAG_LABEL_RADIUS	8


//////////////////////////////////////////////////////////////////////////
//
// iGap is how far it keeps the next one from it, on its right and under it.
//
//////////////////////////////////////////////////////////////////////////
void CTagLabel::Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, const char* szText, ARGB32 sColour, int32 iGap)
{
	Ptr<CFillContainer>	pInside;

	PreInit();

	CFillContainer::Init(pWindow);
	SetInsets(0, iGap, iGap, 0);
	SetSizedByContent(true);
	SetAlignment(CSH_Left, CSV_Top);

	OTMallocHeld<CRoundedBoxCanvasDraw>(mpBox, sColour, TAG_LABEL_RADIUS, (SInsets*)NULL);
	OTMallocHeld<CCanvas>(mpBack, pWindow, mpBox);
	mpBack->SetTransparent(true);
	mpBack->SetAlignment(CSH_Stretch, CSV_Stretch);
	AddComponent(mpBack);

	OTMallocHeld<CLabel>(mpLabel, pWindow, pFont, szText);
	mpLabel->SetAlignment(CSH_Left, CSV_Top);
	pInside = OTMalloc<CFillContainer>(pWindow);
	pInside->SetInsets(TAG_LABEL_ABOVE, TAG_LABEL_BESIDE, TAG_LABEL_ABOVE, TAG_LABEL_BESIDE);
	pInside->AddComponent(mpLabel);
	AddComponent(pInside);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTagLabel::Class(void)
{
	CFillContainer::Class();
	M_Pointer(mpBox);
	M_Pointer(mpBack);
	M_Pointer(mpLabel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTagLabel::SetColour(ARGB32 sColour)
{
	mpBox->SetColour(sColour);
	mpBack->Invalidate();
}


void CTagLabel::SetText(const char* szText) { mpLabel->SetText(szText); }
const char* CTagLabel::GetText(void) { return mpLabel->GetText(); }
ARGB32 CTagLabel::GetColour(void) { return mpBox->GetColour(); }
Ptr<CLabel> CTagLabel::GetLabel(void) const { return mpLabel; }
