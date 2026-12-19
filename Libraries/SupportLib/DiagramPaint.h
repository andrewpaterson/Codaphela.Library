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
#ifndef __DIAGRAM_PAINT_H__
#define __DIAGRAM_PAINT_H__
#include "VectorPath.h"
#include "Diagram.h"
#include "DiagramFonts.h"


//What a painted path is: what the website's CSS and the IDE's theme colour it by.
enum EDiagramPart
{
	DP_Stroke,		//A line's stroke.
	DP_Arrow,		//An arrowhead, or a hollow one's outline.
	DP_Hollow,		//A hollow arrowhead's inside.
	DP_Border,		//A box's border, and the rules between a class's sections.
	DP_Fill,		//A box's inside.
	DP_Halo,		//Behind a placed line label: the background.
	DP_Underline,	//Under a static member's text: the text's colour.

	DP_NumParts
};


//Where a text's x is: its start (a member's, from the left) or its middle (a title's, a label's, a line's label).
enum EDiagramAnchor
{
	DAN_Start,
	DAN_Middle,
};


//Design page: Docs/libraries/supportlib/diagrams.md
//What a laid out diagram is painted onto: the website's SVG (WriteDiagramSVG) or the IDE's image (WindowLib's
//CRichDiagram).  PaintDiagram calls it for each line, under the boxes, then each placed box, then the labels a
//layout placed and the key, giving each its paths in diagram units (1/64 em, y down) and its text by its baseline;
//so both draw the same shapes.
class CDiagramPainter
{
public:
	virtual void	BeginLine(SDiagramLine* psLine) =0;
	virtual void	EndLine(SDiagramLine* psLine) =0;
	virtual void	BeginBox(SDiagramBox* psBox) =0;
	virtual void	EndBox(SDiagramBox* psBox) =0;
	virtual void	Path(CVectorPath* pcPath, EDiagramPart ePart) =0;
	virtual void	Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) =0;		//A box's text, or a key's.
	virtual void	LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) =0;		//A row of a line's label, centred on iX.
};


void PaintDiagram(CDiagram* pcDiagram, CDiagramFonts* pcFonts, SInt32Vec2 sOffset, CDiagramPainter* pcPainter);


#endif // __DIAGRAM_PAINT_H__
