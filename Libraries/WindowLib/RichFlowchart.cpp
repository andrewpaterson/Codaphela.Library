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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/DiagramPaint.h"
#include "RichFlowchart.h"


//PaintDiagram's shapes onto an image: each path filled in its part's colour, scaled from the diagram's units to
//pixels, and each text as its glyphs' outlines.
class CRichFlowchartPainter : public CDiagramPainter
{
protected:
	CImageDraw*				mpcDraw;
	CDiagramFonts*			mpcFonts;
	SRichFlowchartColours*	mpsColours;
	SFloat64Vec2			msOrigin;
	float64					mfPixelsPerUnit;
	uint8					muiBoxStyle;		//EDiagramBoxStyle of the box being painted.
	uint8					muiLineStyle;		//EDiagramLineStyle of the line being painted.

public:
	void	Init(CImageDraw* pcDraw, CDiagramFonts* pcFonts, SRichFlowchartColours* psColours, SInt32Vec2 sOrigin, float64 fPixelsPerUnit);

	void	BeginLine(SDiagramLine* psLine) override;
	void	EndLine(SDiagramLine* psLine) override;
	void	BeginBox(SDiagramBox* psBox) override;
	void	EndBox(SDiagramBox* psBox) override;
	void	Path(CVectorPath* pcPath, EDiagramPart ePart) override;
	void	Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) override;
	void	LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) override;

protected:
	void	FillText(EDiagramFont eFont, const char* szText, int32 iX, int32 iBaseline, EDiagramAnchor eAnchor, ARGB32 sColour);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartPainter::Init(CImageDraw* pcDraw, CDiagramFonts* pcFonts, SRichFlowchartColours* psColours, SInt32Vec2 sOrigin, float64 fPixelsPerUnit)
{
	mpcDraw = pcDraw;
	mpcFonts = pcFonts;
	mpsColours = psColours;
	msOrigin.Init(sOrigin.x, sOrigin.y);
	mfPixelsPerUnit = fPixelsPerUnit;
	muiBoxStyle = DBS_Box;
	muiLineStyle = DLS_Flow;
}


void CRichFlowchartPainter::BeginLine(SDiagramLine* psLine) { muiLineStyle = psLine->uiStyle; }
void CRichFlowchartPainter::EndLine(SDiagramLine* psLine) { muiLineStyle = DLS_Flow; }
void CRichFlowchartPainter::BeginBox(SDiagramBox* psBox) { muiBoxStyle = psBox->uiStyle; }
void CRichFlowchartPainter::EndBox(SDiagramBox* psBox) { muiBoxStyle = DBS_Box; }
void CRichFlowchartPainter::LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) { FillText(eFont, szText, iX, iBaseline, DAN_Middle, mpsColours->sLine); }
void CRichFlowchartPainter::Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) { FillText(eFont, szText, iX, iBaseline, eAnchor, (eKind == DTK_Note) ? mpsColours->sMinor : mpsColours->sText); }


//////////////////////////////////////////////////////////////////////////
//
// A path in its part's colour, as extra.css colours it on the website.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartPainter::Path(CVectorPath* pcPath, EDiagramPart ePart)
{
	ARGB32	sColour;

	switch (ePart)
	{
	case DP_Hollow:
	case DP_Halo:
		sColour = mpsColours->sBackground;
		break;
	case DP_Border:
		sColour = (muiBoxStyle == DBS_Minor) ? mpsColours->sMinor : mpsColours->sBorder;
		break;
	case DP_Fill:
		sColour = (muiBoxStyle == DBS_Centre) ? mpsColours->sCentre : ((muiBoxStyle == DBS_Folded) ? mpsColours->sFolded : mpsColours->sBox);
		break;
	default:
		sColour = (muiLineStyle == DLS_Outer) ? mpsColours->sMinor : mpsColours->sLine;
		break;
	}
	mpcDraw->SetColour(sColour);
	mpcDraw->DrawPath(pcPath, &msOrigin, mfPixelsPerUnit, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A text's glyphs' outlines, from iX or centred on it, filled.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartPainter::FillText(EDiagramFont eFont, const char* szText, int32 iX, int32 iBaseline, EDiagramAnchor eAnchor, ARGB32 sColour)
{
	CVectorPath	cPath;
	int32		iLeft;

	iLeft = (eAnchor == DAN_Middle) ? iX - mpcFonts->MeasureWidth(eFont, szText) / 2 : iX;
	cPath.Init();
	if (mpcFonts->AddTextPath(&cPath, eFont, szText, iLeft, iBaseline) && (cPath.NumSegments() > 0))
	{
		mpcDraw->SetColour(sColour);
		mpcDraw->DrawPath(&cPath, &msOrigin, mfPixelsPerUnit, false);
	}
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty diagram painted in psColours, fPixelsPerUnit pixels to a
// diagram unit, its text measured and drawn with pcFonts.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Init(CDiagramFonts* pcFonts, SRichFlowchartColours* psColours, float64 fPixelsPerUnit)
{
	PreInit();

	CCelCanvasDraw::Init();
	msColours = *psColours;
	mcDiagram.Init();
	mpcFonts = pcFonts;
	mfPixelsPerUnit = fPixelsPerUnit;
	msOrigin = SInt32Vec2(0, 0);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Class(void)
{
	CCelCanvasDraw::Class();
	U_Data(SRichFlowchartColours, msColours);
	U_Unknown(CDiagram, mcDiagram);
	U_Pointer(mpcFonts);
	U_Float64(mfPixelsPerUnit);
	U_Data(SInt32Vec2, msOrigin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Free(void)
{
	mcDiagram.Kill();
	CCelCanvasDraw::Free();
}


CDiagram* CRichFlowchartDraw::GetDiagram(void) { return &mcDiagram; }
CDiagramFonts* CRichFlowchartDraw::GetFonts(void) { return mpcFonts; }


//////////////////////////////////////////////////////////////////////////
//
// The diagram's boxes are placed: its picture starts a margin above and
// left of them, as the website's SVG does, and is painted again.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Placed(void)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;

	mcDiagram.GetBounds(&sMinimum, &sMaximum);
	msOrigin = SInt32Vec2(sMinimum.x - DIAGRAM_MARGIN, sMinimum.y - DIAGRAM_MARGIN);
	Repaint();
}


//////////////////////////////////////////////////////////////////////////
//
// The picture's size in pixels: the diagram and its margin, rounded up.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichFlowchartDraw::GetPixelSize(void)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;

	mcDiagram.GetBounds(&sMinimum, &sMaximum);
	return SInt32Vec2((int32)ceil((sMaximum.x - sMinimum.x + 2 * DIAGRAM_MARGIN) * mfPixelsPerUnit), (int32)ceil((sMaximum.y - sMinimum.y + 2 * DIAGRAM_MARGIN) * mfPixelsPerUnit));
}


//////////////////////////////////////////////////////////////////////////
//
// A point in the diagram's units as pixels from the canvas's top left.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichFlowchartDraw::ToPixels(SInt32Vec2 sUnits)
{
	return SInt32Vec2((int32)floor((sUnits.x - msOrigin.x) * mfPixelsPerUnit), (int32)floor((sUnits.y - msOrigin.y) * mfPixelsPerUnit));
}


//////////////////////////////////////////////////////////////////////////
//
// The background, then the diagram as PaintDiagram gives it: its lines
// under its boxes.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Paint(CImageDraw* pcDraw, SInt32Vec2 sSize)
{
	CRichFlowchartPainter	cPainter;

	pcDraw->SetColour(msColours.sBackground);
	pcDraw->DrawRectangle(0, 0, sSize.x, sSize.y);
	cPainter.Init(pcDraw, mpcFonts, &msColours, msOrigin, mfPixelsPerUnit);
	PaintDiagram(&mcDiagram, mpcFonts, SInt32Vec2(0, 0), &cPainter);
}


//////////////////////////////////////////////////////////////////////////
//
// An empty diagram, to be laid out in eDirection (turned if it doesn't
// fit the website's column and bTurn) and painted in psColours with
// pcFonts, fPixelsPerEm pixels to an em: its page's text's size.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Init(Ptr<CWindow> pWindow, CDiagramFonts* pcFonts, EGraphDirection eDirection, bool bTurn, SRichFlowchartColours* psColours, float32 fPixelsPerEm)
{
	PreInit();

	CContainer::Init(pWindow);
	SetSizedByContent(true);
	meDirection = eDirection;
	mbTurn = bTurn;
	mbLaidOut = false;
	mbFits = false;
	meLaidOut = eDirection;
	OMallocHeld<CRichFlowchartDraw>(mpDraw, pcFonts, psColours, (float64)fPixelsPerEm / DIAGRAM_UNITS_PER_EM);
	OMallocHeld<CCanvas>(mpCanvas, pWindow, mpDraw);
	AddComponent(mpCanvas);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Class(void)
{
	CContainer::Class();

	M_Pointer(mpCanvas);
	M_Pointer(mpDraw);
	U_Enum(meDirection);
	U_Bool(mbTurn);
	U_Bool(mbLaidOut);
	U_Bool(mbFits);
	U_Enum(meLaidOut);
}


void CRichFlowchart::Free(void) { CContainer::Free(); }
bool CRichFlowchart::Save(CObjectWriter* pcFile) { return false; }
bool CRichFlowchart::Load(CObjectReader* pcFile) { return false; }
CDiagram* CRichFlowchart::GetDiagram(void) { return mpDraw->GetDiagram(); }
void CRichFlowchart::Changed(void) { mbLaidOut = false; }
size CRichFlowchart::NumNodes(void) { return mpDraw->GetDiagram()->NumBoxes(); }
bool CRichFlowchart::Fits(void) const { return mbFits; }
EGraphDirection CRichFlowchart::GetLaidOutDirection(void) const { return meLaidOut; }
Ptr<CRichFlowchartDraw> CRichFlowchart::GetDraw(void) { return mpDraw; }


//////////////////////////////////////////////////////////////////////////
//
// A node: a box of its label's lines, split at line feeds, as a page's
// flowchart's are (CDiagram::AddLabelBox); its index.
//
//////////////////////////////////////////////////////////////////////////
size CRichFlowchart::AddNode(const char* szLabel)
{
	mbLaidOut = false;
	return mpDraw->GetDiagram()->AddLabelBox(NULL, szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// A flow line with a filled arrowhead, as a page's flowchart's.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::AddEdge(size uiFrom, size uiTo)
{
	mbLaidOut = false;
	mpDraw->GetDiagram()->AddLine(uiFrom, uiTo, DLS_Flow, DA_Triangle);
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram laid out as the website lays it out, once after each
// change: in the site's column, turned if it may and that fits.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::LayoutDiagram(void)
{
	CDiagramLayout	cLayout;
	SDiagramBudget	sBudget;

	if (mbLaidOut)
	{
		return;
	}
	sBudget.InitSite(meDirection, mbTurn);
	cLayout.Init();
	mbFits = cLayout.Layout(mpDraw->GetDiagram(), mpDraw->GetFonts(), &sBudget);
	meLaidOut = cLayout.GetDirection();
	cLayout.Kill();
	mpDraw->Placed();
	mbLaidOut = true;
}


//////////////////////////////////////////////////////////////////////////
//
// As big as the laid out diagram's picture.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::SetRequiredSize(void)
{
	LayoutDiagram();
	msRequiredSize = mpDraw->GetPixelSize();
	AddInsets(&msRequiredSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas under the whole picture.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sOrigin;
	SInt32Vec2	sArea;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);
	SetContainerBounds(sOrigin, sArea);

	LayoutDiagram();
	mpCanvas->Layout(sOrigin, mpDraw->GetPixelSize());

	SetActualBounds(sPosition, sAreaSize);
}
