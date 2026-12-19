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
#include "DiagramPaint.h"
#include "DiagramSVG.h"


//The styles' and kinds' CSS class names, in their enums' orders.
static const char* gaszDiagramBoxClasses[DBS_NumStyles] = { "diagram-box diagram-box-box", "diagram-box diagram-box-centre", "diagram-box diagram-box-minor", "diagram-box diagram-box-folded" };
static const char* gaszDiagramLineClasses[DLS_NumStyles] = { "diagram-line diagram-flow", "diagram-line diagram-base", "diagram-line diagram-holds", "diagram-line diagram-uses",
															  "diagram-line diagram-value", "diagram-line diagram-overrides", "diagram-line diagram-body", "diagram-line diagram-outer" };
static const char* gaszDiagramTextClasses[DTK_NumKinds] = { "diagram-title", "diagram-label", "diagram-member", "diagram-separator", "diagram-note", "diagram-field" };
static const char* gaszDiagramPartClasses[DP_NumParts] = { "diagram-stroke", "diagram-arrow", "diagram-hollow", "diagram-border", "diagram-fill", "diagram-halo", "diagram-underline" };

//The fonts' classes after a text's own, in EDiagramFont's order: the text font is the SVG's.
static const char* gaszDiagramFontClasses[DF_NumFonts] = { "", " diagram-bold", " diagram-code", " diagram-code diagram-bold", " diagram-small", " diagram-code diagram-code-small", " diagram-code diagram-italic", " diagram-code diagram-bold diagram-italic" };


//A diagram painted as an SVG: a group a line or a box, each path by its part's class and each text by its kind's.
class CDiagramSVGPainter : public CDiagramPainter
{
protected:
	CSVGWriter*		mpcWriter;
	bool			mbLinked;		//The box being painted is inside an <a> (boxes don't nest).

public:
	void	Init(CSVGWriter* pcWriter);

	void	BeginLine(SDiagramLine* psLine) override;
	void	EndLine(SDiagramLine* psLine) override;
	void	BeginBox(SDiagramBox* psBox) override;
	void	EndBox(SDiagramBox* psBox) override;
	void	Path(CVectorPath* pcPath, EDiagramPart ePart) override;
	//noinspection DataClump: a painter's text is a place and an anchor given once for each text drawn, as CDiagramPainter declares it; a struct would be made only to be taken apart.
	void	Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) override;
	void	LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) override;

protected:
	void	WriteText(int32 iX, int32 iBaseline, const char* szText, const char* szClass, EDiagramFont eFont, EDiagramAnchor eAnchor);
};


void CDiagramSVGPainter::Init(CSVGWriter* pcWriter) { mpcWriter = pcWriter; mbLinked = false; }
void CDiagramSVGPainter::BeginLine(SDiagramLine* psLine) { mpcWriter->BeginGroup(gaszDiagramLineClasses[psLine->uiStyle]); }
void CDiagramSVGPainter::EndLine(SDiagramLine* psLine) { mpcWriter->EndGroup(); }


//////////////////////////////////////////////////////////////////////////
//
// A box with a link (one CSVGWriter finds safe) is inside an <a>.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramSVGPainter::BeginBox(SDiagramBox* psBox)
{
	mbLinked = !psBox->szLink.Empty() && mpcWriter->BeginLink(psBox->szLink.Text());
	mpcWriter->BeginGroup(gaszDiagramBoxClasses[psBox->uiStyle]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramSVGPainter::EndBox(SDiagramBox* psBox)
{
	mpcWriter->EndGroup();
	if (mbLinked)
	{
		mpcWriter->EndLink();
	}
}
void CDiagramSVGPainter::Path(CVectorPath* pcPath, EDiagramPart ePart) { mpcWriter->Path(pcPath, gaszDiagramPartClasses[ePart]); }
void CDiagramSVGPainter::LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) { WriteText(iX, iBaseline, szText, "diagram-line-label", eFont, DAN_Middle); }
void CDiagramSVGPainter::Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) { WriteText(iX, iBaseline, szText, gaszDiagramTextClasses[eKind], eFont, eAnchor); }


//////////////////////////////////////////////////////////////////////////
//
// A text, its class then its font's: diagram-code in the code font,
// diagram-bold in bold, diagram-italic in italic, diagram-small and
// diagram-code-small smaller.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramSVGPainter::WriteText(int32 iX, int32 iBaseline, const char* szText, const char* szClass, EDiagramFont eFont, EDiagramAnchor eAnchor)
{
	CChars	szClasses;

	szClasses.Init(szClass);
	szClasses.Append(gaszDiagramFontClasses[eFont]);
	mpcWriter->Text(iX, iBaseline, szText, szClasses.Text(), (eAnchor == DAN_Start) ? SA_Start : SA_Middle);
	szClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram, laid out (CDiagramLayout), as an SVG with a margin round
// it and its title.
//
//////////////////////////////////////////////////////////////////////////
void WriteDiagramSVG(CDiagram* pcDiagram, CDiagramFonts* pcFonts, const char* szTitle, CSVGWriter* pcWriter)
{
	CDiagramSVGPainter	cPainter;
	SInt32Vec2			sMinimum;
	SInt32Vec2			sMaximum;

	pcDiagram->GetBounds(&sMinimum, &sMaximum);
	pcWriter->Begin(sMaximum.x - sMinimum.x + 2 * DIAGRAM_MARGIN, sMaximum.y - sMinimum.y + 2 * DIAGRAM_MARGIN, "diagram", szTitle);
	cPainter.Init(pcWriter);
	PaintDiagram(pcDiagram, pcFonts, SInt32Vec2(DIAGRAM_MARGIN - sMinimum.x, DIAGRAM_MARGIN - sMinimum.y), &cPainter);
	pcWriter->End();
}
