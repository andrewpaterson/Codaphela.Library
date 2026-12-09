#include "TextUTF16Short.h"
#include "TextUTF16Long.h"
#include "TextUTF16Multi.h"
#include "TextLayout.h"
#include "Font.h"
#include "FontDescription.h"
#include "TextStyle.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Init(void)
{
	Init(-1);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Init(int32 iWidth)
{
	PreInit();

	miWidth = iWidth;
	miTabWidth = 0;
	msSize.Init(0, 0);
	miWordWidth = 0;
	masStops.Init();
	masLines.Init();
	muiLineFirstStop = 0;
	masGaps.Init();
	muiTextLine = 0;
	muiNextGap = 0;
	miLineWidth = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Class(void)
{
	U_Int32(miWidth);
	U_Int32(miTabWidth);
	U_Int16(miRowAscent);
	U_Int16(miRowDescent);
	U_Int16(miFontAscent);
	U_Int16(miFontDescent);
	U_2Int32(msPosition);
	U_2Int32(msSize);
	U_Unknown(CUTF16, mcUTF16);
	U_Pointer(mpcDraw);
	U_Unknown(CArrayTextLayoutGlyph, masWord);
	U_Unknown(CArrayTextLayoutLineGlyph, masLine);
	U_Unknown(STextLayoutRunStyle, msRunStyle);
	U_Int32(miWordWidth);
	U_Unknown(CArrayTextLayoutStop, masStops);
	U_Unknown(CArrayTextLayoutLine, masLines);
	U_Size(muiLineFirstStop);
	U_Unknown(CArrayTextLayoutGap, masGaps);
	U_Size(muiTextLine);
	U_Size(muiNextGap);
	U_Int32(miLineWidth);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Free(void)
{
	masGaps.Kill();
	masLines.Kill();
	masStops.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextLayout::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTextLayout::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs in different fonts share a baseline on each line.  Each line's
// glyphs are drawn when the line ends, once its ascent is known.  The
// gaps (SetLineGaps) go below their lines, before the rows after them.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Layout(Ptr<CBaseFontDraw> pDraw, Ptr<CText> pText)
{
	size				uiNumRuns;
	size				uiRunIndex;
	CTextRun*			pcRun;
	size				uiNumElements;
	size				uiElementIndex;
	CTextElement*		pcTextElement;
	CTextUTF16Multi*	pcUTFMulti;
	CFont*				pcFont;
	Ptr<CGlyph>			pGlyph;

	miRowAscent = 0;
	miRowDescent = 0;
	miFontAscent = 0;
	miFontDescent = 0;
	msPosition.Init(0, 0);
	msSize.Init(0, 0);
	mpcDraw = &pDraw;
	mcUTF16.Init(NULL, 0);
	masWord.Init();
	masLine.Init();
	masStops.ReInit();
	masLines.ReInit();
	muiLineFirstStop = 0;
	muiTextLine = 0;
	muiNextGap = 0;
	miWordWidth = 0;
	miLineWidth = 0;
	pcFont = NULL;
	msRunStyle.pcFont = NULL;
	msRunStyle.iBaselineShift = 0;
	msRunStyle.uiDecorations = 0;
	msRunStyle.sDecorationColour = 0;
	uiNumRuns = pText->NumRuns();
	for (uiRunIndex = 0; uiRunIndex < uiNumRuns; uiRunIndex++)
	{
		pcRun = pText->GetRun(uiRunIndex);
		pcFont = pcRun->GetFont();
		//A run moved up reaches higher above the baseline and less far below it.
		miFontAscent = pcFont->GetAscent() + pcRun->GetBaselineShift();
		miFontDescent = pcFont->GetDescent() - pcRun->GetBaselineShift();
		msRunStyle.pcFont = pcFont;
		msRunStyle.iBaselineShift = pcRun->GetBaselineShift();
		msRunStyle.uiDecorations = pcRun->GetDecorations();
		msRunStyle.sDecorationColour = pcRun->GetDecorationColour();
		uiNumElements = pcRun->NumElements();
		for (uiElementIndex = 0; uiElementIndex < uiNumElements; uiElementIndex++)
		{
			pcTextElement = pcRun->GetElement(uiElementIndex);
			if (pcTextElement->IsUTF16Short())
			{
				Layout(pcFont, (CTextUTF16Short*)pcTextElement);
			}
			else if (pcTextElement->IsUTF16Long())
			{
				Layout(pcFont, (CTextUTF16Long*)pcTextElement);
			}
			else if (pcTextElement->IsUTF16Multi())
			{
				pcUTFMulti = (CTextUTF16Multi*)pcTextElement;
				Layout(pcFont, pcUTFMulti);
			}
			else if (pcTextElement->IsNewLine())
			{
				EndWord();
				AddStop(0);
				NewLine();
				msPosition.y += TakeGap();
				muiTextLine++;
			}
		}
	}
	EndWord();
	AddStop(0);
	EndLine();
	msSize.y = msPosition.y + miRowAscent + miRowDescent + TakeGap();
	masLine.Kill();
	masWord.Kill();
	mcUTF16.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lines from uiLine on (and their stops) are replaced by pcTail's,
// laid out from the top of line uiLine (as text appended to the text from
// the start of that line on is laid out by itself): its lines go below
// those kept, its stops after theirs.  The size is the widest line's and
// to the bottom of pcTail's.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::ReplaceLines(size uiLine, CTextLayout* pcTail)
{
	size				uiFirstStop;
	int32				iTop;
	int32				iWidth;
	size				i;
	STextLayoutLine*	psLine;
	STextLayoutStop*	psStop;

	if (uiLine < masLines.NumElements())
	{
		psLine = masLines.Get(uiLine);
		uiFirstStop = psLine->uiFirstStop;
		iTop = psLine->iTop;
		masLines.RemoveRange(uiLine, masLines.NumElements());
	}
	else
	{
		uiLine = masLines.NumElements();
		uiFirstStop = masStops.NumElements();
		iTop = msSize.y;
	}
	if (uiFirstStop < masStops.NumElements())
	{
		masStops.RemoveRange(uiFirstStop, masStops.NumElements());
	}

	iWidth = pcTail->msSize.x;
	for (i = 0; i < masLines.NumElements(); i++)
	{
		if (masLines.Get(i)->iWidth > iWidth)
		{
			iWidth = masLines.Get(i)->iWidth;
		}
	}
	for (i = 0; i < pcTail->masStops.NumElements(); i++)
	{
		psStop = masStops.Add(pcTail->masStops.Get(i));
		psStop->uiLine += uiLine;
	}
	for (i = 0; i < pcTail->masLines.NumElements(); i++)
	{
		psLine = masLines.Add(pcTail->masLines.Get(i));
		psLine->iTop += iTop;
		psLine->iBaseline += iTop;
		psLine->uiFirstStop += uiFirstStop;
	}
	msSize.Init(iWidth, iTop + pcTail->msSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The width of the widest line and the height of all the lines in the
// text last laid out.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CTextLayout::GetSize(void) const
{
	return msSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Layout(CFont* pcFont, CTextUTF16Short* pcUTFShort)
{
	size				uiCharIndex;
	uint16*				puiInt16;
	size				uiNumChars;
	uint16				uiCodePoint16;
	uint32				uiCodePoint32;
	size				uiCodePointLength;
	Ptr<CGlyph>			pGlyph;

	puiInt16 = pcUTFShort->GetChars();
	uiNumChars = pcUTFShort->NumChars();
	mcUTF16.Reset(puiInt16, uiNumChars);
	for (uiCharIndex = 0; uiCharIndex < uiNumChars; uiCharIndex++)
	{
		uiCodePoint16 = mcUTF16.GetCodePointUint16();
		if (uiCodePoint16 == '\t')
		{
			Tab();
		}
		else if (uiCodePoint16 != 0)
		{
			if (!mcUTF16.IsTooSmall(uiCodePoint16))
			{
				uiCodePointLength = mcUTF16.GetUnicodeCodePointLength(uiCodePoint16);
				pGlyph = pcFont->GetGlyph(uiCodePoint16, uiCodePointLength);
				Glyph(pGlyph, uiCodePoint16 == UNICODE_SPACE);
			}
			else
			{
				uiCodePoint32 = mcUTF16.GetCodePointUint32();
				if (!mcUTF16.IsError(uiCodePoint32))
				{
					uiCodePointLength = mcUTF16.GetUnicodeCodePointLength(uiCodePoint32);
					pGlyph = pcFont->GetGlyph(uiCodePoint32, uiCodePointLength);
					Glyph(pGlyph, uiCodePoint32 == UNICODE_SPACE);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Layout(CFont* pcFont, CTextUTF16Long* pcUTFLong)
{
	size				uiCharIndex;
	uint32*				puiInt32;
	size				uiNumChars;
	uint32				uiCodePoint32;
	size				uiCodePointLength;
	Ptr<CGlyph>			pGlyph;

	puiInt32 = pcUTFLong->GetChars();
	uiNumChars = pcUTFLong->NumChars();
	mcUTF16.Reset(puiInt32, uiNumChars);
	for (uiCharIndex = 0; uiCharIndex < uiNumChars; uiCharIndex++)
	{
		uiCodePoint32 = mcUTF16.GetCodePointUint32();
		if (uiCodePoint32 == '\t')
		{
			Tab();
		}
		else if (!mcUTF16.IsError(uiCodePoint32))
		{
			uiCodePointLength = mcUTF16.GetUnicodeCodePointLength(uiCodePoint32);
			pGlyph = pcFont->GetGlyph(uiCodePoint32, uiCodePointLength);
			Glyph(pGlyph, uiCodePoint32 == UNICODE_SPACE);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Layout(CFont* pcFont, CTextUTF16Multi* pcUTFMulti)
{
	uint8*				puiInt8;
	size				uiByteLength;
	size				uiCodePointLength;
	Ptr<CGlyph>			pGlyph;
	uint8				auiBuffer[20];

	puiInt8 = pcUTFMulti->GetChar();
	uiByteLength = pcUTFMulti->CharByteLength();
	mcUTF16.Reset(puiInt8, uiByteLength);
	uiCodePointLength = mcUTF16.GetCodePointMulti(auiBuffer, 20);
	if (!mcUTF16.IsError((uint32)uiCodePointLength))
	{
		pGlyph = pcFont->GetGlyph(auiBuffer, uiCodePointLength);
		Glyph(pGlyph, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Without a width a glyph is placed straight away.  With a width the
// glyphs of a word are held until the word ends so that the whole word
// can go on the next line if it doesn't fit on this one.  Spaces end words
// and are never moved to the next line.  A character the font has no
// glyph for (pGlyph is NULL) is not drawn but still has a stop.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Glyph(Ptr<CGlyph> pGlyph, bool bSpace)
{
	STextLayoutGlyph*	psWordGlyph;

	if (miWidth < 0)
	{
		if (pGlyph.IsNotNull())
		{
			PlaceGlyph(pGlyph, miFontAscent, miFontDescent, true, bSpace, &msRunStyle);
		}
		else
		{
			AddStop(0);
		}
	}
	else if (bSpace)
	{
		EndWord();

		//Spaces at the end of a line don't make the text any wider.
		if (pGlyph.IsNotNull())
		{
			PlaceGlyph(pGlyph, miFontAscent, miFontDescent, false, true, &msRunStyle);
		}
		else
		{
			AddStop(0);
		}
	}
	else
	{
		psWordGlyph = masWord.Add();
		psWordGlyph->pcGlyph = &pGlyph;
		psWordGlyph->iAscent = miFontAscent;
		psWordGlyph->iDescent = miFontDescent;
		psWordGlyph->sStyle = msRunStyle;
		if (pGlyph.IsNotNull())
		{
			miWordWidth += pGlyph->GetFullWidth();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Places the word being held.  A word that doesn't fit after what is
// already on the line starts the next line.  A word too wide for a line by
// itself is broken between glyphs.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::EndWord(void)
{
	size				uiNumGlyphs;
	size				ui;
	STextLayoutGlyph*	psWordGlyph;
	Ptr<CGlyph>			pGlyph;

	uiNumGlyphs = masWord.NumElements();
	if (uiNumGlyphs == 0)
	{
		return;
	}

	if ((msPosition.x > 0) && (msPosition.x + miWordWidth > miWidth))
	{
		NewLine();
	}

	for (ui = 0; ui < uiNumGlyphs; ui++)
	{
		psWordGlyph = masWord.Get(ui);
		if (psWordGlyph->pcGlyph == NULL)
		{
			AddStop(0);
			continue;
		}
		pGlyph = psWordGlyph->pcGlyph;
		if ((msPosition.x > 0) && (msPosition.x + pGlyph->GetFullWidth() > miWidth))
		{
			NewLine();
		}
		PlaceGlyph(pGlyph, psWordGlyph->iAscent, psWordGlyph->iDescent, true, false, &psWordGlyph->sStyle);
	}

	masWord.ReInit();
	miWordWidth = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::PlaceGlyph(Ptr<CGlyph> pGlyph, int16 iAscent, int16 iDescent, bool bSize, bool bSpace, STextLayoutRunStyle* psStyle)
{
	STextLayoutLineGlyph*	psLineGlyph;

	AddStop(pGlyph->GetFullWidth());
	psLineGlyph = masLine.Add();
	psLineGlyph->pcGlyph = &pGlyph;
	psLineGlyph->x = msPosition.x;
	psLineGlyph->iAscent = iAscent;
	psLineGlyph->bSpace = bSpace;
	psLineGlyph->sStyle = *psStyle;

	msPosition.x += pGlyph->GetFullWidth();
	if (bSize && (msPosition.x > msSize.x))
	{
		msSize.x = msPosition.x;
	}
	if (bSize && (msPosition.x > miLineWidth))
	{
		miLineWidth = msPosition.x;
	}
	if (iAscent > miRowAscent)
	{
		miRowAscent = iAscent;
	}
	if (iDescent > miRowDescent)
	{
		miRowDescent = iDescent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the glyphs on the line with their baselines on the line's
// baseline: the line's ascent below its top.  A line with no glyphs is
// the height of the font it ended in.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::EndLine(void)
{
	size					ui;
	STextLayoutLineGlyph*	psLineGlyph;
	int32					iBaseline;
	Ptr<CGlyph>				pGlyph;
	STextLayoutLine*		psLine;

	if (masLine.NumElements() == 0)
	{
		miRowAscent = miFontAscent;
		miRowDescent = miFontDescent;
	}

	psLine = masLines.Add();
	psLine->iTop = msPosition.y;
	psLine->iHeight = miRowAscent + miRowDescent;
	psLine->iBaseline = msPosition.y + miRowAscent;
	psLine->uiFirstStop = muiLineFirstStop;
	psLine->uiNumStops = masStops.NumElements() - muiLineFirstStop;
	psLine->iWidth = miLineWidth;
	muiLineFirstStop = masStops.NumElements();
	miLineWidth = 0;

	iBaseline = msPosition.y + miRowAscent;
	for (ui = 0; ui < masLine.NumElements(); ui++)
	{
		psLineGlyph = masLine.Get(ui);
		pGlyph = psLineGlyph->pcGlyph;
		mpcDraw->Place(pGlyph, psLineGlyph->x, iBaseline - psLineGlyph->iAscent);
	}
	DecorateLine(iBaseline);
	masLine.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Each underlined, overlined or struck through stretch of glyphs on the
// line gets one line.  Spaces at the end of the line aren't decorated.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::DecorateLine(int32 iBaseline)
{
	uint8	auiDecorations[3] = { TD_Underline, TD_Overline, TD_Strikethrough };
	size	uiEnd;
	size	ui;
	size	uiFirst;
	size	uiDecoration;
	uint8	uiFlag;

	uiEnd = masLine.NumElements();
	while ((uiEnd > 0) && masLine.Get(uiEnd - 1)->bSpace)
	{
		uiEnd--;
	}

	for (uiDecoration = 0; uiDecoration < 3; uiDecoration++)
	{
		uiFlag = auiDecorations[uiDecoration];
		ui = 0;
		while (ui < uiEnd)
		{
			if (masLine.Get(ui)->sStyle.uiDecorations & uiFlag)
			{
				uiFirst = ui;
				while ((ui < uiEnd) && (masLine.Get(ui)->sStyle.uiDecorations & uiFlag))
				{
					ui++;
				}
				DecorateStretch(uiFlag, iBaseline, uiFirst, ui);
			}
			else
			{
				ui++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line along glyphs uiFirst to uiEnd (exclusive) is placed and as
// thick as the largest font among them says, moved with that font's
// baseline shift, so a stretch in mixed sizes has one straight line.  It
// is drawn in each glyph's decoration colour.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::DecorateStretch(uint8 uiDecoration, int32 iBaseline, size uiFirst, size uiEnd)
{
	STextLayoutLineGlyph*	psLargest;
	STextLayoutLineGlyph*	psLineGlyph;
	STextLayoutLineGlyph*	psLast;
	Ptr<CFontDescription>	pDescription;
	size					ui;
	size					uiColourStart;
	int32					iShiftedBaseline;
	int32					y;
	int32					iThickness;
	ARGB32					sColour;

	psLargest = masLine.Get(uiFirst);
	for (ui = uiFirst + 1; ui < uiEnd; ui++)
	{
		psLineGlyph = masLine.Get(ui);
		if (psLineGlyph->sStyle.pcFont->GetLineHeight() > psLargest->sStyle.pcFont->GetLineHeight())
		{
			psLargest = psLineGlyph;
		}
	}

	pDescription = psLargest->sStyle.pcFont->GetDescription();
	iShiftedBaseline = iBaseline - psLargest->sStyle.iBaselineShift;
	if (uiDecoration == TD_Underline)
	{
		y = iShiftedBaseline + pDescription->GetUnderlineTop();
		iThickness = pDescription->GetUnderlineThickness();
	}
	else if (uiDecoration == TD_Overline)
	{
		y = iShiftedBaseline - pDescription->GetAscent();
		iThickness = pDescription->GetUnderlineThickness();
	}
	else
	{
		y = iShiftedBaseline + pDescription->GetStrikeoutTop();
		iThickness = pDescription->GetStrikeoutThickness();
	}

	ui = uiFirst;
	while (ui < uiEnd)
	{
		uiColourStart = ui;
		sColour = masLine.Get(ui)->sStyle.sDecorationColour;
		while ((ui < uiEnd) && (masLine.Get(ui)->sStyle.sDecorationColour == sColour))
		{
			ui++;
		}
		psLineGlyph = masLine.Get(uiColourStart);
		psLast = masLine.Get(ui - 1);
		mpcDraw->Rectangle(psLineGlyph->x, y, psLast->x + psLast->pcGlyph->GetFullWidth() - psLineGlyph->x, iThickness, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line is as high as the largest ascent plus the largest descent of the
// glyphs on it.  An empty line is as high as the font of the run it is in.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::NewLine(void)
{
	EndLine();
	msPosition.y += miRowAscent + miRowDescent;
	msPosition.x = 0;
	miRowAscent = 0;
	miRowDescent = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The width lines are wrapped to, -1 for lines only to end at line feeds.
// Text must be laid out again for a new width to change it.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::SetWidth(int32 iWidth)
{
	miWidth = iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// The space to leave below lines of the text, used from the next time it
// is laid out.  pasGaps is copied; it must be sorted by line with at most
// one gap a line.  NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::SetLineGaps(CArrayTextLayoutGap* pasGaps)
{
	masGaps.ReInit();
	if (pasGaps)
	{
		masGaps.Copy(pasGaps);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The height of the gap below the line just ended (muiTextLine), 0 if it
// has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CTextLayout::TakeGap(void)
{
	STextLayoutGap*	psGap;

	while (muiNextGap < masGaps.NumElements())
	{
		psGap = masGaps.Get(muiNextGap);
		if (psGap->uiLine > muiTextLine)
		{
			return 0;
		}
		muiNextGap++;
		if (psGap->uiLine == muiTextLine)
		{
			return psGap->iHeight;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A stop on the line being laid out, where the next glyph goes.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::AddStop(int32 iWidth)
{
	STextLayoutStop*	psStop;

	psStop = masStops.Add();
	psStop->x = msPosition.x;
	psStop->iWidth = iWidth;
	psStop->uiLine = masLines.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The stops and lines of the text last laid out.  There is a stop for
// each character read from the text, in order, and one more after the
// last, so there is always at least one stop and one line.
//
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//
// A tab ends a word, as a space does, and moves to the next tab stop: a
// whole number of tab widths from the line's start.  Like a space, one in
// wrapped text doesn't make the text any wider.  With no tab width it has
// no width.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::Tab(void)
{
	int32	iWidth;

	EndWord();
	iWidth = 0;
	if (miTabWidth > 0)
	{
		iWidth = (msPosition.x / miTabWidth + 1) * miTabWidth - msPosition.x;
	}
	AddStop(iWidth);
	msPosition.x += iWidth;
	if ((miWidth < 0) && (msPosition.x > msSize.x))
	{
		msSize.x = msPosition.x;
	}
	if ((miWidth < 0) && (msPosition.x > miLineWidth))
	{
		miLineWidth = msPosition.x;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iTabWidth pixels between tab stops; 0 for tabs with no width.
//
//////////////////////////////////////////////////////////////////////////
void CTextLayout::SetTabWidth(int32 iTabWidth)
{
	miTabWidth = (iTabWidth > 0) ? iTabWidth : 0;
}


int32 CTextLayout::GetTabWidth(void) const { return miTabWidth; }
int32 CTextLayout::GetWidth(void) const { return miWidth; }
size CTextLayout::NumStops(void) const { return masStops.NumElements(); }
STextLayoutStop* CTextLayout::GetStop(size uiIndex) { return masStops.Get(uiIndex); }
size CTextLayout::NumLines(void) const { return masLines.NumElements(); }
STextLayoutLine* CTextLayout::GetLine(size uiIndex) { return masLines.Get(uiIndex); }

