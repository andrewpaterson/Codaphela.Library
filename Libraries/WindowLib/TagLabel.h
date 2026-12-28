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
#ifndef __TAG_LABEL_H__
#define __TAG_LABEL_H__
#include "SupportLib/Font.h"
#include "FillContainer.h"
#include "Label.h"
#include "RoundedBoxCanvasDraw.h"


//A word or two on a small rounded block of colour, as a label on a GitHub issue is.  It's as big as its text with some room round
//it, and it has a gap after it and under it that's part of its size, so that a CFlowContainer's tags are apart from one another.
class CTagLabel : public CFillContainer
{
CONSTRUCTABLE(CTagLabel);
DESTRUCTABLE(CTagLabel);
protected:
	Ptr<CRoundedBoxCanvasDraw>	mpBox;
	Ptr<CCanvas>				mpBack;
	Ptr<CLabel>					mpLabel;

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, const char* szText, ARGB32 sColour, int32 iGap);
	void			Class(void) override;

	void			SetText(const char* szText);
	const char*		GetText(void);
	void			SetColour(ARGB32 sColour);
	ARGB32			GetColour(void);
	Ptr<CLabel>		GetLabel(void) const;
};


#endif // __TAG_LABEL_H__

