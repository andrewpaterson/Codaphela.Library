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
#ifndef __LABEL_H__
#define __LABEL_H__
#include "SupportLib/Font.h"
#include "SupportLib/Text.h"
#include "SupportLib/TextLayout.h"
#include "SupportLib/SpriteMap.h"
#include "SupportLib/MapFontDraw.h"
#include "SupportLib/Maps.h"
#include "Canvas.h"


class CUTF8;
//A line of text drawn in one font with a CMapsCanvasDraw; several lines, one per line feed, if it is multi-line
//(SetMultiLine), as a tool tip is, else its line feeds are left out.  The label is a transparent canvas so the text is
//drawn over whatever is behind it.  Its required size is the size of the laid out text and the line height of the font, times its lines.  The text is always drawn at the top left of the label; a label is aligned by the
//container it is in, so put it in a CFillContainer to place it with its alignment.
//
//A label that shortens (SetShortens) and is laid out narrower than its text shows as much of the text as fits, cut at a
//character, then an ellipsis (the font's, or "..." if it has none), as IntelliJ's labels do; laid out wide enough it
//shows the whole text again.  It still needs its whole text's width, so give it the room by stretching it in its cell.
//A multi-line label doesn't shorten.
class CLabel : public CCanvas
{
CONSTRUCTABLE(CLabel);
DESTRUCTABLE(CLabel);
protected:
	CChars				mszText;
	Ptr<CFont>			mpFont;
	Ptr<CText>			mpText;
	Ptr<CTextLayout>	mpLayout;
	Ptr<CSpriteMap>		mpSpriteMap;
	Ptr<CMapFontDraw>	mpFontDraw;
	Ptr<CMaps>			mpMaps;
	SInt32Vec2			msRequiredSize;
	bool				mbShortens;
	bool				mbMultiLine;
	CChars				mszShown;  //What is laid out: the text, or the text shortened to miShortenedFor.
	int32				miShortenedFor;  //The width the text was last fitted to, -1 if it is to be fitted again.

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, const char* szText);
	void			Class(void) override;
	void			Free(void) override;

	void			SetText(const char* szText);
	const char*		GetText(void) const;
	void			SetFont(Ptr<CFont> pFont);
	void			SetFontAndText(Ptr<CFont> pFont, const char* szText);
	Ptr<CFont>		GetFont(void) const;

	void			SetShortens(bool bShortens);
	bool			IsShortens(void) const;
	const char*		GetShownText(void) const;
	void			SetMultiLine(bool bMultiLine);
	bool			IsMultiLine(void) const;

	SInt32Vec2		GetRequiredSize(void) const;
	SInt32Vec2		GetDesiredSize(void) override;
	void			Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;

protected:
	virtual void	LayoutText(void);
	int32			LayoutGlyphs(const char* szText);
	void			Shorten(int32 iWidth);
	int32			GlyphsWidth(const char* szText);
	bool			AddGlyphStep(CUTF8* pcUTF8, int32* piWidth);
};


#endif // __LABEL_H__
