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


//Design page: Docs/libraries/supportlib/diagrams.md
//The fonts a diagram's text is measured with, one for each EDiagramFont: the files the website serves and the IDE
//draws with, each at its weight.  A line's width is its glyphs' advance widths at one em, DIAGRAM_UNITS_PER_EM units,
//with no kerning or ligatures (the website's CSS turns them off) and a variable font at its default optical size.
//Measure sets each box's lines' widths and places and the box's size, for the detail it shows.  AddTextPath gives a
//line's glyphs as outlines, for the IDE to paint the same letters the website's fonts show.
class CDiagramFonts
{
protected:
	CTrueTypeFont	macFonts[DF_NumFonts];
	bool			mabLoaded[DF_NumFonts];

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
	void	Measure(CDiagram* pcDiagram);
	void	MeasureBox(CDiagram* pcDiagram, size uiBox);

protected:
	CTrueTypeFont*	GetLoaded(EDiagramFont eFont, int* piUnitsPerEm);
	static int32	ToUnits(int64 iFontUnits, int iUnitsPerEm);
	static void		AddGlyphPath(CVectorPath* pcPath, CTrueTypeOutline* pcOutline, float64 fScale, float64 fX, float64 fBaseline);
};


#endif // __DIAGRAM_FONTS_H__
