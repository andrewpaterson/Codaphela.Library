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
static const char* gaszDiagramLineClasses[DLS_NumStyles] = { "diagram-line diagram-flow", "diagram-line diagram-base", "diagram-line diagram-holds", "diagram-line diagram-uses" };
static const char* gaszDiagramTextClasses[DTK_NumKinds] = { "diagram-title", "diagram-label", "diagram-member", "diagram-separator", "diagram-note" };
static const char* gaszDiagramPartClasses[DP_NumParts] = { "diagram-stroke", "diagram-arrow", "diagram-hollow", "diagram-border", "diagram-fill" };


//A diagram painted as an SVG: a group a line or a box, each path by its part's class and each text by its kind's.
class CDiagramSVGPainter : public CDiagramPainter
{
protected:
	CSVGWriter*		mpcWriter;

public:
	void	Init(CSVGWriter* pcWriter);

	void	BeginLine(SDiagramLine* psLine) override;
	void	EndLine(SDiagramLine* psLine) override;
	void	BeginBox(SDiagramBox* psBox) override;
	void	EndBox(SDiagramBox* psBox) override;
	void	Path(CVectorPath* pcPath, EDiagramPart ePart) override;
	void	Text(int32 iX, int32 iBaseline, SDiagramText* psText, EDiagramAnchor eAnchor) override;
	void	LineLabel(int32 iX, int32 iBaseline, const char* szLabel) override;
};


void CDiagramSVGPainter::Init(CSVGWriter* pcWriter) { mpcWriter = pcWriter; }
void CDiagramSVGPainter::BeginLine(SDiagramLine* psLine) { mpcWriter->BeginGroup(gaszDiagramLineClasses[psLine->uiStyle]); }
void CDiagramSVGPainter::EndLine(SDiagramLine* psLine) { mpcWriter->EndGroup(); }
void CDiagramSVGPainter::BeginBox(SDiagramBox* psBox) { mpcWriter->BeginGroup(gaszDiagramBoxClasses[psBox->uiStyle]); }
void CDiagramSVGPainter::EndBox(SDiagramBox* psBox) { mpcWriter->EndGroup(); }
void CDiagramSVGPainter::Path(CVectorPath* pcPath, EDiagramPart ePart) { mpcWriter->Path(pcPath, gaszDiagramPartClasses[ePart]); }
void CDiagramSVGPainter::LineLabel(int32 iX, int32 iBaseline, const char* szLabel) { mpcWriter->Text(iX, iBaseline, szLabel, "diagram-line-label", SA_Middle); }


//////////////////////////////////////////////////////////////////////////
//
// A box's line of text, its kind's class with diagram-code in the code
// font and diagram-bold in bold.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramSVGPainter::Text(int32 iX, int32 iBaseline, SDiagramText* psText, EDiagramAnchor eAnchor)
{
	CChars	szClass;

	szClass.Init(gaszDiagramTextClasses[psText->uiKind]);
	if ((psText->uiFont == DF_Code) || (psText->uiFont == DF_CodeBold))
	{
		szClass.Append(" diagram-code");
	}
	if ((psText->uiFont == DF_TextBold) || (psText->uiFont == DF_CodeBold))
	{
		szClass.Append(" diagram-bold");
	}
	mpcWriter->Text(iX, iBaseline, psText->szText.Text(), szClass.Text(), (eAnchor == DAN_Start) ? SA_Start : SA_Middle);
	szClass.Kill();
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
