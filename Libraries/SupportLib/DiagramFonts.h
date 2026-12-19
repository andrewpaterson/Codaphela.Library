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
#ifndef __DIAGRAM_FONTS_H__
#define __DIAGRAM_FONTS_H__
#include "TrueTypeFont.h"
#include "VectorPath.h"
#include "Diagram.h"


#define DIAGRAM_FONT_FACES	6	//The fonts' faces: DF_Text to DF_CodeBold, then the code font's italic and bold italic; the small fonts are DF_Text's and DF_Code's.


//Design page: Docs/libraries/supportlib/diagrams.md
//The fonts a diagram's text is measured with, a face for each of DF_Text to DF_CodeBold, DF_CodeItalic and
//DF_CodeBoldItalic: the files the website serves and the IDE draws with, each at its weight; DF_TextSmall and DF_CodeSmall are DF_Text's and DF_Code's faces smaller.
//A line's width is its glyphs' advance widths at its font's size (one em, DIAGRAM_UNITS_PER_EM units, but the small),
//with no kerning or ligatures (the website's CSS turns them off) and a variable font at its default optical size.
//Measure sets each box's lines' widths and places and the box's size, for the detail it shows.  AddTextPath gives a
//line's glyphs as outlines, for the IDE to paint the same letters the website's fonts show.
class CDiagramFonts
{
protected:
	CTrueTypeFont	macFonts[DIAGRAM_FONT_FACES];
	bool			mabLoaded[DIAGRAM_FONT_FACES];

public:
	void	Init(void);
	void	Kill(void);

	bool	Load(EDiagramFont eFont, const char* szFileName, float32 fWeight);
	bool	LoadFolder(const char* szFolder);
	bool	IsLoaded(EDiagramFont eFont) const;

	int32	MeasureWidth(EDiagramFont eFont, const char* szText);
	int32	GetAscent(EDiagramFont eFont);
	int32	GetLineHeight(EDiagramFont eFont);
	bool	AddTextPath(CVectorPath* pcPath, EDiagramFont eFont, const char* szText, float64 fX, float64 fBaseline);
	SInt32Vec2	MeasureLabel(SDiagramLine* psLine);
	void	Measure(CDiagram* pcDiagram);
	void	MeasureBox(CDiagram* pcDiagram, size uiBox);

protected:
	CTrueTypeFont*	GetLoaded(EDiagramFont eFont, int* piUnitsPerEm);
	static int32	ToUnits(int64 iFontUnits, int iUnitsPerEm, EDiagramFont eFont);
	void			MeasureTypes(SDiagramBox* psBox);
	static int32	GetSize(EDiagramFont eFont);
	static int		GetFace(EDiagramFont eFont);
	static void		AddGlyphPath(CVectorPath* pcPath, CTrueTypeOutline* pcOutline, float64 fScale, float64 fX, float64 fBaseline);
};


#endif // __DIAGRAM_FONTS_H__
