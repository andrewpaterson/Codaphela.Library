/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/UTF8.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayChars.h"
#include "DiagramFonts.h"


//The fonts' files in a folder (LoadFolder), and their weights, in EDiagramFont's order: the IDE's Resources and the
//website's fonts/ hold them.
static const char*	gaszDiagramFontFiles[DIAGRAM_FONT_FACES] = { "InterVariable.ttf", "InterVariable.ttf", "JetBrainsMonoNL-Regular.ttf", "JetBrainsMonoNL-Bold.ttf", "JetBrainsMonoNL-Italic.ttf", "JetBrainsMonoNL-BoldItalic.ttf" };
static float32		gafDiagramFontWeights[DIAGRAM_FONT_FACES] = { 400.0f, 700.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static const EDiagramFont	gaeDiagramFaceFonts[DIAGRAM_FONT_FACES] = { DF_Text, DF_TextBold, DF_Code, DF_CodeBold, DF_CodeItalic, DF_CodeBoldItalic };

//Each font's face and its size in diagram units, in EDiagramFont's order: the small text 12 and the small code 13
//of the website's 16 pixels.
static const int	gaiDiagramFontFaces[DF_NumFonts] = { 0, 1, 2, 3, 0, 2, 4, 5 };
static const int32	gaiDiagramFontSizes[DF_NumFonts] = { DIAGRAM_UNITS_PER_EM, DIAGRAM_UNITS_PER_EM, DIAGRAM_UNITS_PER_EM, DIAGRAM_UNITS_PER_EM, DIAGRAM_UNITS_PER_EM * 3 / 4, DIAGRAM_UNITS_PER_EM * 13 / 16, DIAGRAM_UNITS_PER_EM, DIAGRAM_UNITS_PER_EM };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::Init(void)
{
	int	i;

	for (i = 0; i < DIAGRAM_FONT_FACES; i++)
	{
		macFonts[i].Init();
		mabLoaded[i] = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::Kill(void)
{
	int	i;

	for (i = 0; i < DIAGRAM_FONT_FACES; i++)
	{
		macFonts[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A font from its file, at fWeight if it is variable and fWeight isn't
// 0 (its wght axis).
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramFonts::Load(EDiagramFont eFont, const char* szFileName, float32 fWeight)
{
	CTrueTypeFont*	pcFont;
	int				iFace;

	iFace = GetFace(eFont);
	pcFont = &macFonts[iFace];
	pcFont->Kill();
	pcFont->Init();
	mabLoaded[iFace] = pcFont->Load((char*)szFileName);
	if (mabLoaded[iFace] && (fWeight != 0.0f) && pcFont->IsVariable())
	{
		pcFont->SetAxis("wght", fWeight);
	}
	return mabLoaded[iFace];
}


//////////////////////////////////////////////////////////////////////////
//
// Every font from a folder holding InterVariable.ttf and JetBrains Mono
// NL's Regular, Bold, Italic and BoldItalic.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramFonts::LoadFolder(const char* szFolder)
{
	CChars	szFile;
	int		i;
	bool	bLoaded;

	bLoaded = true;
	for (i = 0; i < DIAGRAM_FONT_FACES; i++)
	{
		szFile.Init(szFolder);
		szFile.Append(FILE_SEPARATOR)->Append(gaszDiagramFontFiles[i]);
		bLoaded &= Load(gaeDiagramFaceFonts[i], szFile.Text(), gafDiagramFontWeights[i]);
		szFile.Kill();
	}
	return bLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramFonts::IsLoaded(EDiagramFont eFont) const
{
	return mabLoaded[GetFace(eFont)];
}


//////////////////////////////////////////////////////////////////////////
//
// The text's width at one em, in diagram units, rounded up: each code
// point's glyph's advance width (the missing glyph's if it has none).
// 0 if the font isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramFonts::MeasureWidth(EDiagramFont eFont, const char* szText)
{
	CTrueTypeFont*	pcFont;
	CUTF8			cReader;
	int64			iTotal;
	uint32			uiCodePoint;
	size			uiPosition;
	int				iAdvance;
	int				iUnitsPerEm;

	pcFont = GetLoaded(eFont, &iUnitsPerEm);
	if (pcFont == NULL)
	{
		return 0;
	}
	iTotal = 0;
	cReader.Init(szText);
	for (;;)
	{
		uiPosition = cReader.GetPosition();
		uiCodePoint = cReader.GetCodePointUint32();
		if ((uiCodePoint == 0) || (cReader.GetPosition() == uiPosition))
		{
			break;
		}
		if (pcFont->GetGlyphAdvanceWidth(pcFont->GetGlyphIndex(uiCodePoint), &iAdvance))
		{
			iTotal += iAdvance;
		}
	}
	cReader.Kill();
	return ToUnits(iTotal, iUnitsPerEm, eFont);
}


//////////////////////////////////////////////////////////////////////////
//
// From a line's top to its baseline, in diagram units: the font's
// ascender at one em.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramFonts::GetAscent(EDiagramFont eFont)
{
	CTrueTypeFont*	pcFont;
	int				iUnitsPerEm;

	pcFont = GetLoaded(eFont, &iUnitsPerEm);
	if (pcFont == NULL)
	{
		return GetSize(eFont);
	}
	return ToUnits(pcFont->GetAscender(), iUnitsPerEm, eFont);
}


//////////////////////////////////////////////////////////////////////////
//
// A line's height in diagram units: the font's ascender and descender at
// one em (no line gap: a box's lines are close).  One and a quarter em
// if the font isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramFonts::GetLineHeight(EDiagramFont eFont)
{
	CTrueTypeFont*	pcFont;
	int				iUnitsPerEm;
	int				iDescender;

	pcFont = GetLoaded(eFont, &iUnitsPerEm);
	if (pcFont == NULL)
	{
		return GetSize(eFont) * 5 / 4;
	}
	iDescender = pcFont->GetDescender();
	iDescender = (iDescender < 0) ? -iDescender : iDescender;
	return ToUnits(pcFont->GetAscender() + iDescender, iUnitsPerEm, eFont);
}


//////////////////////////////////////////////////////////////////////////
//
// A font that is loaded, and its units per em; NULL if it isn't.
//
//////////////////////////////////////////////////////////////////////////
CTrueTypeFont* CDiagramFonts::GetLoaded(EDiagramFont eFont, int* piUnitsPerEm)
{
	int		iFace;

	iFace = GetFace(eFont);
	*piUnitsPerEm = macFonts[iFace].GetUnitsPerEm();
	if (!mabLoaded[iFace] || (*piUnitsPerEm <= 0))
	{
		return NULL;
	}
	return &macFonts[iFace];
}


//////////////////////////////////////////////////////////////////////////
//
// A length in a font's units as diagram units at eFont's size, rounded
// up.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramFonts::ToUnits(int64 iFontUnits, int iUnitsPerEm, EDiagramFont eFont)
{
	return (int32)((iFontUnits * GetSize(eFont) + iUnitsPerEm - 1) / iUnitsPerEm);
}


int32 CDiagramFonts::GetSize(EDiagramFont eFont) { return gaiDiagramFontSizes[eFont]; }
int CDiagramFonts::GetFace(EDiagramFont eFont) { return gaiDiagramFontFaces[eFont]; }


//////////////////////////////////////////////////////////////////////////
//
// A line's label's size: its widest row and its rows' heights, in its
// label font.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CDiagramFonts::MeasureLabel(SDiagramLine* psLine)
{
	CArrayChars	aszRows;
	size		i;
	int32		iWidth;
	int32		iWidest;

	if (psLine->szLabel.Empty())
	{
		return SInt32Vec2(0, 0);
	}
	aszRows.Init();
	psLine->szLabel.Split(&aszRows, '\n');
	iWidest = 0;
	for (i = 0; i < aszRows.NumElements(); i++)
	{
		iWidth = MeasureWidth((EDiagramFont)psLine->uiLabelFont, aszRows.GetText(i));
		iWidest = (iWidth > iWidest) ? iWidth : iWidest;
	}
	i = aszRows.NumElements();
	aszRows.Kill();
	return SInt32Vec2(iWidest, (int32)i * GetLineHeight((EDiagramFont)psLine->uiLabelFont));
}


//////////////////////////////////////////////////////////////////////////
//
// The text's glyphs' outlines added to pcPath in diagram units at one em,
// the pen from (fX, fBaseline), y down, each glyph by its advance width
// as MeasureWidth adds them: filled with the non-zero rule, overlapping
// contours (a variable font's) are filled once.  False if the font isn't
// loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramFonts::AddTextPath(CVectorPath* pcPath, EDiagramFont eFont, const char* szText, float64 fX, float64 fBaseline)
{
	CTrueTypeFont*		pcFont;
	CTrueTypeOutline	cOutline;
	CUTF8				cReader;
	uint32				uiCodePoint;
	size				uiPosition;
	float64				fScale;
	int					iUnitsPerEm;
	int					iGlyph;
	int					iAdvance;

	pcFont = GetLoaded(eFont, &iUnitsPerEm);
	if (pcFont == NULL)
	{
		return false;
	}
	fScale = (float64)GetSize(eFont) / iUnitsPerEm;
	cOutline.Init();
	cReader.Init(szText);
	for (;;)
	{
		uiPosition = cReader.GetPosition();
		uiCodePoint = cReader.GetCodePointUint32();
		if ((uiCodePoint == 0) || (cReader.GetPosition() == uiPosition))
		{
			break;
		}
		iGlyph = pcFont->GetGlyphIndex(uiCodePoint);
		cOutline.Clear();
		if (pcFont->GetGlyphOutline(iGlyph, &cOutline))
		{
			AddGlyphPath(pcPath, &cOutline, fScale, fX, fBaseline);
		}
		if (pcFont->GetGlyphAdvanceWidth(iGlyph, &iAdvance))
		{
			fX += iAdvance * fScale;
		}
	}
	cReader.Kill();
	cOutline.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A glyph's contours, each closed: its quadratic curves as the cubics
// they are, a point between two off curve points being on the curve.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::AddGlyphPath(CVectorPath* pcPath, CTrueTypeOutline* pcOutline, float64 fScale, float64 fX, float64 fBaseline)
{
	STrueTypePoint*	psPoint;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sAt;
	SFloat64Vec2	sControl;
	SFloat64Vec2	sNext;
	SFloat64Vec2	sControl1;
	SFloat64Vec2	sControl2;
	size			uiContour;
	size			uiFirst;
	size			uiLast;
	size			uiCount;
	size			uiStart;
	size			i;
	bool			bControl;

	for (uiContour = 0; uiContour < pcOutline->NumContours(); uiContour++)
	{
		uiFirst = pcOutline->GetContourStart(uiContour);
		uiLast = pcOutline->GetContourEnd(uiContour);
		if (uiLast < uiFirst)
		{
			continue;
		}
		uiCount = uiLast - uiFirst + 1;

		//Start on an on curve point, or between the first two off curve points.
		uiStart = uiCount;
		for (i = 0; i < uiCount; i++)
		{
			if (pcOutline->GetPoint(uiFirst + i)->bOnCurve)
			{
				uiStart = i;
				break;
			}
		}
		if (uiStart == uiCount)
		{
			psPoint = pcOutline->GetPoint(uiFirst);
			sControl.Init(psPoint->x, psPoint->y);
			psPoint = pcOutline->GetPoint(uiFirst + (1 % uiCount));
			sStart.Init((sControl.x + psPoint->x) / 2, (sControl.y + psPoint->y) / 2);
			uiStart = 1 % uiCount;
		}
		else
		{
			psPoint = pcOutline->GetPoint(uiFirst + uiStart);
			sStart.Init(psPoint->x, psPoint->y);
			uiStart = (uiStart + 1) % uiCount;
		}

		sAt = sStart;
		sNext.Init(fX + sAt.x * fScale, fBaseline - sAt.y * fScale);
		pcPath->MoveTo(&sNext);
		bControl = false;
		for (i = 0; i <= uiCount; i++)
		{
			if (i < uiCount)
			{
				psPoint = pcOutline->GetPoint(uiFirst + (uiStart + i) % uiCount);
				sNext.Init(psPoint->x, psPoint->y);
			}
			else
			{
				//Back to the start, through a control point still pending.
				sNext = sStart;
			}
			if ((i < uiCount) && !psPoint->bOnCurve)
			{
				if (bControl)
				{
					//Two off curve points: the curve passes between them.
					sNext.Init((sControl.x + sNext.x) / 2, (sControl.y + sNext.y) / 2);
				}
				else
				{
					sControl = sNext;
					bControl = true;
					continue;
				}
			}
			if (bControl)
			{
				sControl1.Init(fX + (sAt.x + (sControl.x - sAt.x) * 2 / 3) * fScale, fBaseline - (sAt.y + (sControl.y - sAt.y) * 2 / 3) * fScale);
				sControl2.Init(fX + (sNext.x + (sControl.x - sNext.x) * 2 / 3) * fScale, fBaseline - (sNext.y + (sControl.y - sNext.y) * 2 / 3) * fScale);
				sAt = sNext;
				sNext.Init(fX + sAt.x * fScale, fBaseline - sAt.y * fScale);
				pcPath->CubicTo(&sControl1, &sControl2, &sNext);
				if ((i < uiCount) && !psPoint->bOnCurve)
				{
					//The off curve point is the next curve's control.
					sControl.Init(psPoint->x, psPoint->y);
				}
				else
				{
					bControl = false;
				}
			}
			else
			{
				sAt = sNext;
				sNext.Init(fX + sAt.x * fScale, fBaseline - sAt.y * fScale);
				pcPath->LineTo(&sNext);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::Measure(CDiagram* pcDiagram)
{
	size	i;

	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		MeasureBox(pcDiagram, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box's fields' type column: their widest type and a space, in the
// field font; 0 if it shows none.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::MeasureTypes(SDiagramBox* psBox)
{
	SDiagramText*	psText;
	CChars			szType;
	size			i;
	int32			iWidth;

	psBox->iTypeWidth = 0;
	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		psText = psBox->asTexts.Get(i);
		if ((psText->iDetail > psBox->iDetail) || (psText->uiKind != DTK_Field))
		{
			continue;
		}
		if (FindDiagramFieldName(psText->szText.Text()) == psText->szText.Text())
		{
			continue;
		}
		szType.Init(psText->szText.Text(), 0, FindDiagramFieldName(psText->szText.Text()) - psText->szText.Text() - 1);
		szType.Append(' ');
		iWidth = MeasureWidth((EDiagramFont)psText->uiFont, szType.Text());
		szType.Kill();
		psBox->iTypeWidth = (iWidth > psBox->iTypeWidth) ? iWidth : psBox->iTypeWidth;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box's shown lines measured and stacked from its top, padded; its
// size the widest line and the lines' heights, padded.  Lines it doesn't
// show have no height.  A box showing nothing is one line high.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::MeasureBox(CDiagram* pcDiagram, size uiBox)
{
	SDiagramBox*	psBox;
	SDiagramText*	psText;
	size			i;
	int32			iTop;
	int32			iWidest;

	psBox = pcDiagram->GetBox(uiBox);
	MeasureTypes(psBox);
	iTop = DIAGRAM_PADDING_Y;
	iWidest = 0;
	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		psText = psBox->asTexts.Get(i);
		if (psText->iDetail > psBox->iDetail)
		{
			psText->iTop = 0;
			psText->iHeight = 0;
			continue;
		}
		if (psText->uiKind == DTK_Separator)
		{
			psText->iWidth = 0;
			psText->iHeight = DIAGRAM_SEPARATOR;
		}
		else if (psText->uiKind == DTK_Field)
		{
			psText->iWidth = psBox->iTypeWidth + MeasureWidth((EDiagramFont)psText->uiFont, FindDiagramFieldName(psText->szText.Text()));
			psText->iHeight = GetLineHeight((EDiagramFont)psText->uiFont);
		}
		else
		{
			psText->iWidth = MeasureWidth((EDiagramFont)psText->uiFont, psText->szText.Text());
			psText->iHeight = GetLineHeight((EDiagramFont)psText->uiFont);
		}
		psText->iTop = iTop;
		iTop += psText->iHeight;
		iWidest = (psText->iWidth > iWidest) ? psText->iWidth : iWidest;
	}
	if (iTop == DIAGRAM_PADDING_Y)
	{
		iTop += GetLineHeight(DF_Text);
	}
	psBox->sSize = SInt32Vec2(iWidest + 2 * DIAGRAM_PADDING_X, iTop + DIAGRAM_PADDING_Y);
}
