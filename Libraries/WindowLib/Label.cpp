/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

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
#include "BaseLib/UTF8.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/SimpleTextReader.h"
#include "MapsCanvasDraw.h"
#include "Label.h"


//////////////////////////////////////////////////////////////////////////
//
// szText is UTF8.  Line feeds are left out, a label is one line.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, const char* szText)
{
	Ptr<CMapsCanvasDraw>	pDraw;

	PreInit();

	mszText.Init(szText);
	mpFont = pFont;
	mpText = NULL;
	OTMallocHeld<CTextLayout>(mpLayout);
	OTMallocHeld<CSpriteMap>(mpSpriteMap);
	OTMallocHeld<CMapFontDraw>(mpFontDraw, mpSpriteMap);
	OTMallocHeld<CMaps>(mpMaps);
	mpMaps->AddMap(mpSpriteMap);
	mpMaps->SetViewportPosition(0, 0);
	msRequiredSize.Init(0, 0);
	mbShortens = false;
	mbMultiLine = false;
	mszShown.Init();
	miShortenedFor = -1;

	//The text is drawn over whatever is behind the label.
	pDraw = OTMalloc<CMapsCanvasDraw>(mpMaps);
	CCanvas::Init(pWindow, pDraw);
	SetTransparent(true);

	LayoutText();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLabel::Free(void)
{
	mszShown.Kill();
	mszText.Kill();
	CCanvas::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLabel::Class(void)
{
	CCanvas::Class();

	U_String(mszText);
	M_Pointer(mpFont);
	M_Pointer(mpText);
	M_Pointer(mpLayout);
	M_Pointer(mpSpriteMap);
	M_Pointer(mpFontDraw);
	M_Pointer(mpMaps);
	U_2Int32(msRequiredSize);
	U_Bool(mbShortens);
	U_Bool(mbMultiLine);
	U_String(mszShown);
	U_Int32(miShortenedFor);
}


//////////////////////////////////////////////////////////////////////////
//
// The text it has already changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::SetText(const char* szText)
{
	SInt32Vec2	sBefore;
	SInt32Vec2	sAfter;

	if (mszText.Equals(szText))
	{
		return;
	}
	sBefore = GetDesiredSize();
	mszText.Kill();
	mszText.Init(szText);
	LayoutText();

	//The window is laid out again only if what it is laid out from has changed: a label of a fixed width whose text
	//changes is only drawn again (a status line's rate, each second).  One that shortens is fitted again as it is laid out.
	sAfter = GetDesiredSize();
	if (mbShortens || (sAfter.x != sBefore.x) || (sAfter.y != sBefore.y))
	{
		InvalidateLayout();
	}
	else
	{
		Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLabel::SetFont(Ptr<CFont> pFont)
{
	mpFont = pFont;
	mpSpriteMap->Clear();  //The glyphs kept from the last layout (CMapFontDraw::Begin) are the old font's.
	LayoutText();

	//What it is laid out from has changed.
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// Both at once, the text laid out once.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::SetFontAndText(Ptr<CFont> pFont, const char* szText)
{
	mpFont = pFont;
	mpSpriteMap->Clear();
	mszText.Kill();
	mszText.Init(szText);
	LayoutText();

	//What it is laid out from has changed.
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// Places a sprite for each glyph and works out the size they need.  A
// label that shortens fits the text again when it is next laid out.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::LayoutText(void)
{
	size	uiLines;

	msRequiredSize.x = LayoutGlyphs(mszText.Text());
	mszShown.Set(mszText);
	miShortenedFor = -1;

	//Even a label with no text is a line high; a multi-line one is a line high for each.
	uiLines = mbMultiLine ? (size)mszText.Occurrences('\n') + 1 : 1;
	msRequiredSize.y = mpFont->GetLineHeight() * (int32)uiLines;
}


//////////////////////////////////////////////////////////////////////////
//
// Places a sprite for each glyph of szText, which may be the text or a
// shortened one, and returns its width.
//
//////////////////////////////////////////////////////////////////////////
int32 CLabel::LayoutGlyphs(const char* szText)
{
	CSimpleTextReader	cReader;
	CUTF8				cUTF8;
	int32				iWidth;

	cUTF8.Init(szText);
	cReader.Init(&mpFont);
	mpText = cReader.Read(Lifetime(), &cUTF8, mbMultiLine);
	cReader.Kill();
	cUTF8.Kill();

	mpFontDraw->Begin();
	if (mpText.IsNotNull())
	{
		mpLayout->Layout(mpFontDraw, mpText);
		iWidth = mpLayout->GetSize().x;
	}
	else
	{
		iWidth = 0;
	}
	mpFontDraw->End();
	return iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the next character's glyph's step, if it has a glyph.  False at the
// text's end, or a character that can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CLabel::AddGlyphStep(CUTF8* pcUTF8, int32* piWidth)
{
	Ptr<CGlyph>		pGlyph;
	size			uiUTFLength;

	uiUTFLength = pcUTF8->PeekUTFBytes();
	if ((uiUTFLength == 0) || (uiUTFLength == pcUTF8->GetError()))
	{
		return false;
	}
	pGlyph = mpFont->GetGlyph(pcUTF8);
	if (pGlyph.IsNotNull())
	{
		*piWidth += pGlyph->GetStep();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The width of szText's glyphs, each its step; a character the font has
// no glyph for adds nothing.
//
//////////////////////////////////////////////////////////////////////////
int32 CLabel::GlyphsWidth(const char* szText)
{
	CUTF8			cUTF8;
	int32			iWidth;

	cUTF8.Init(szText);
	iWidth = 0;
	while (AddGlyphStep(&cUTF8, &iWidth))
	{
	}
	cUTF8.Kill();
	return iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// Shows as much of the text as fits iWidth, cut at a character with the
// spaces before the cut left off, then an ellipsis: the font's if it has
// one, else three full stops.  Too narrow even for the ellipsis, it shows
// nothing.  Wide enough, it shows the whole text.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::Shorten(int32 iWidth)
{
	CUTF8			cUTF8;
	Ptr<CGlyph>		pGlyph;
	const char*		szEllipsis;
	size			uiCut;
	size			uiPosition;
	int32			iEllipsis;
	int32			iPen;
	bool			bShown;

	if (iWidth == miShortenedFor)
	{
		return;
	}
	miShortenedFor = iWidth;
	if (iWidth >= msRequiredSize.x)
	{
		if (!mszShown.Equals(mszText))
		{
			mszShown.Set(mszText);
			LayoutGlyphs(mszShown.Text());
		}
		return;
	}

	//The font's ellipsis, U+2026, if it has a glyph for it.
	szEllipsis = "\xE2\x80\xA6";
	cUTF8.Init(szEllipsis);
	pGlyph = mpFont->GetGlyph(&cUTF8);
	cUTF8.Kill();
	if (pGlyph.IsNull())
	{
		szEllipsis = "...";
	}
	iEllipsis = GlyphsWidth(szEllipsis);

	//The last character boundary where what is before it and the ellipsis fit.
	uiCut = 0;
	iPen = 0;
	cUTF8.Init(mszText.Text());
	for (;;)
	{
		if (!AddGlyphStep(&cUTF8, &iPen))
		{
			break;
		}
		if (iPen + iEllipsis > iWidth)
		{
			break;
		}
		uiCut = cUTF8.GetPosition();
	}
	cUTF8.Kill();

	//Laid out, the text may be wider than its glyphs' steps: cut back a character at a time until it fits.
	for (;;)
	{
		uiPosition = uiCut;
		while ((uiPosition > 0) && (mszText.GetChar(uiPosition - 1) == ' '))
		{
			uiPosition--;
		}
		bShown = iEllipsis <= iWidth;
		mszShown.Clear();
		if (bShown)
		{
			mszShown.Append(mszText.Text(), uiPosition);
			mszShown.Append(szEllipsis);
		}
		if ((LayoutGlyphs(mszShown.Text()) <= iWidth) || (uiCut == 0))
		{
			break;
		}
		do
		{
			uiCut--;
		}
		while ((uiCut > 0) && ((mszText.GetChar(uiCut) & 0xC0) == 0x80));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CLabel::GetRequiredSize(void) const
{
	return msRequiredSize;
}


//////////////////////////////////////////////////////////////////////////
//
// A desired size overrides the required size on each axis it is set on.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CLabel::GetDesiredSize(void)
{
	SInt32Vec2	sSize;

	sSize = msRequiredSize;
	if (msDesiredSize.x >= 0)
	{
		sSize.x = msDesiredSize.x;
	}
	if (msDesiredSize.y >= 0)
	{
		sSize.y = msDesiredSize.y;
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// A label that shortens fits its text to the width it is laid out at.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	CCanvas::Layout(sPosition, sAreaSize);
	if (mbShortens && !mbMultiLine)
	{
		Shorten(sAreaSize.x);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Off again, the whole text is shown.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::SetShortens(bool bShortens)
{
	mbShortens = bShortens;
	miShortenedFor = -1;
	if (!mbShortens && !mszShown.Equals(mszText))
	{
		mszShown.Set(mszText);
		LayoutGlyphs(mszShown.Text());
	}
	InvalidateLayout();
}


bool CLabel::IsShortens(void) const { return mbShortens; }
bool CLabel::IsMultiLine(void) const { return mbMultiLine; }


//////////////////////////////////////////////////////////////////////////
//
// Multi-line, a line feed starts a new line; otherwise line feeds are
// left out.
//
//////////////////////////////////////////////////////////////////////////
void CLabel::SetMultiLine(bool bMultiLine)
{
	if (mbMultiLine != bMultiLine)
	{
		mbMultiLine = bMultiLine;
		LayoutText();
		InvalidateLayout();
	}
}
const char* CLabel::GetShownText(void) const { return mszShown.Text(); }
const char* CLabel::GetText(void) const { return mszText.Text(); }
Ptr<CFont> CLabel::GetFont(void) const { return mpFont; }
