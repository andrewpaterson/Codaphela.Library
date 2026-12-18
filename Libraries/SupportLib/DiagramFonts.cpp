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
#include "DiagramFonts.h"


//The fonts' files in a folder (LoadFolder), and their weights, in EDiagramFont's order: the IDE's Resources and the
//website's fonts/ hold them.
static const char*	gaszDiagramFontFiles[DF_NumFonts] = { "InterVariable.ttf", "InterVariable.ttf", "JetBrainsMonoNL-Regular.ttf", "JetBrainsMonoNL-Bold.ttf" };
static float32		gafDiagramFontWeights[DF_NumFonts] = { 400.0f, 700.0f, 0.0f, 0.0f };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramFonts::Init(void)
{
	int	i;

	for (i = 0; i < DF_NumFonts; i++)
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

	for (i = 0; i < DF_NumFonts; i++)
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

	pcFont = &macFonts[eFont];
	pcFont->Kill();
	pcFont->Init();
	mabLoaded[eFont] = pcFont->Load((char*)szFileName);
	if (mabLoaded[eFont] && (fWeight != 0.0f) && pcFont->IsVariable())
	{
		pcFont->SetAxis("wght", fWeight);
	}
	return mabLoaded[eFont];
}


//////////////////////////////////////////////////////////////////////////
//
// Every font from a folder holding InterVariable.ttf and JetBrains Mono
// NL's Regular and Bold.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramFonts::LoadFolder(const char* szFolder)
{
	CChars	szFile;
	int		i;
	bool	bLoaded;

	bLoaded = true;
	for (i = 0; i < DF_NumFonts; i++)
	{
		szFile.Init(szFolder);
		szFile.Append(FILE_SEPARATOR)->Append(gaszDiagramFontFiles[i]);
		bLoaded &= Load((EDiagramFont)i, szFile.Text(), gafDiagramFontWeights[i]);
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
	return mabLoaded[eFont];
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
	return ToUnits(iTotal, iUnitsPerEm);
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
		return DIAGRAM_UNITS_PER_EM;
	}
	return ToUnits(pcFont->GetAscender(), iUnitsPerEm);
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
		return DIAGRAM_UNITS_PER_EM * 5 / 4;
	}
	iDescender = pcFont->GetDescender();
	iDescender = (iDescender < 0) ? -iDescender : iDescender;
	return ToUnits(pcFont->GetAscender() + iDescender, iUnitsPerEm);
}


//////////////////////////////////////////////////////////////////////////
//
// A font that is loaded, and its units per em; NULL if it isn't.
//
//////////////////////////////////////////////////////////////////////////
CTrueTypeFont* CDiagramFonts::GetLoaded(EDiagramFont eFont, int* piUnitsPerEm)
{
	*piUnitsPerEm = macFonts[eFont].GetUnitsPerEm();
	if (!mabLoaded[eFont] || (*piUnitsPerEm <= 0))
	{
		return NULL;
	}
	return &macFonts[eFont];
}


//////////////////////////////////////////////////////////////////////////
//
// A length in a font's units as diagram units at one em, rounded up.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramFonts::ToUnits(int64 iFontUnits, int iUnitsPerEm)
{
	return (int32)((iFontUnits * DIAGRAM_UNITS_PER_EM + iUnitsPerEm - 1) / iUnitsPerEm);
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
