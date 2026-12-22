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
#include "RichDiagram.h"


//PaintDiagram's shapes onto an image: each path filled in its part's colour, scaled from the diagram's units to
//pixels, and each text as its glyphs' outlines.
class CRichDiagramPainter : public CDiagramPainter
{
protected:
	CImageDraw*				mpcDraw;
	CDiagramFonts*			mpcFonts;
	SRichDiagramColours*	mpsColours;
	SFloat64Vec2			msOrigin;
	float64					mfPixelsPerUnit;
	uint8					muiBoxStyle;		//EDiagramBoxStyle of the box being painted.
	uint8					muiLineStyle;		//EDiagramLineStyle of the line being painted.

public:
	void	Init(CImageDraw* pcDraw, CDiagramFonts* pcFonts, SRichDiagramColours* psColours, SFloat64Vec2 sOrigin, float64 fPixelsPerUnit);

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
void CRichDiagramPainter::Init(CImageDraw* pcDraw, CDiagramFonts* pcFonts, SRichDiagramColours* psColours, SFloat64Vec2 sOrigin, float64 fPixelsPerUnit)
{
	mpcDraw = pcDraw;
	mpcFonts = pcFonts;
	mpsColours = psColours;
	msOrigin = sOrigin;
	mfPixelsPerUnit = fPixelsPerUnit;
	muiBoxStyle = DBS_Box;
	muiLineStyle = DLS_Flow;
}


void CRichDiagramPainter::BeginLine(SDiagramLine* psLine) { muiLineStyle = psLine->uiStyle; }
void CRichDiagramPainter::EndLine(SDiagramLine* psLine) { muiLineStyle = DLS_Flow; }
void CRichDiagramPainter::BeginBox(SDiagramBox* psBox) { muiBoxStyle = psBox->uiStyle; }
void CRichDiagramPainter::EndBox(SDiagramBox* psBox) { muiBoxStyle = DBS_Box; }
void CRichDiagramPainter::LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) { FillText(eFont, szText, iX, iBaseline, DAN_Middle, mpsColours->sLine); }
void CRichDiagramPainter::Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) { FillText(eFont, szText, iX, iBaseline, eAnchor, (eKind == DTK_Note) ? mpsColours->sMinor : mpsColours->sText); }


//////////////////////////////////////////////////////////////////////////
//
// A path in its part's colour, as extra.css colours it on the website.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramPainter::Path(CVectorPath* pcPath, EDiagramPart ePart)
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
	case DP_Underline:
		sColour = mpsColours->sText;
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
void CRichDiagramPainter::FillText(EDiagramFont eFont, const char* szText, int32 iX, int32 iBaseline, EDiagramAnchor eAnchor, ARGB32 sColour)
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
void CRichDiagramDraw::Init(CDiagramFonts* pcFonts, SRichDiagramColours* psColours, float64 fPixelsPerUnit)
{
	PreInit();

	CCelCanvasDraw::Init();
	msColours = *psColours;
	mcDiagram.Init();
	mpcFonts = pcFonts;
	mfPixelsPerUnit = fPixelsPerUnit;
	msOrigin = SInt32Vec2(0, 0);
	miPadding = 0;
	miSelected = -1;
	msSelected = psColours->sBorder;
	miHovered = -1;
	msHovered = psColours->sBorder;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Class(void)
{
	CCelCanvasDraw::Class();
	U_Data(SRichDiagramColours, msColours);
	U_Unknown(CDiagram, mcDiagram);
	U_Pointer(mpcFonts);
	U_Float64(mfPixelsPerUnit);
	U_Data(SInt32Vec2, msOrigin);
	U_Int32(miPadding);
	U_Int32(miSelected);
	U_UInt32(msSelected);
	U_Int32(miHovered);
	U_UInt32(msHovered);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Free(void)
{
	mcDiagram.Kill();
	CCelCanvasDraw::Free();
}


CDiagram* CRichDiagramDraw::GetDiagram(void) { return &mcDiagram; }
CDiagramFonts* CRichDiagramDraw::GetFonts(void) { return mpcFonts; }


//////////////////////////////////////////////////////////////////////////
//
// The diagram's boxes are placed: its picture starts a margin above and
// left of them, as the website's SVG does, and is painted again.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Placed(void)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;

	mcDiagram.GetBounds(&sMinimum, &sMaximum);
	msOrigin = SInt32Vec2(sMinimum.x - DIAGRAM_MARGIN, sMinimum.y - DIAGRAM_MARGIN);
	Repaint();
}


//////////////////////////////////////////////////////////////////////////
//
// The picture's size in pixels: the diagram and its margin, rounded up,
// and its padding.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::GetPixelSize(void)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;

	mcDiagram.GetBounds(&sMinimum, &sMaximum);
	return SInt32Vec2((int32)ceil((sMaximum.x - sMinimum.x + 2 * DIAGRAM_MARGIN) * mfPixelsPerUnit) + 2 * miPadding, (int32)ceil((sMaximum.y - sMinimum.y + 2 * DIAGRAM_MARGIN) * mfPixelsPerUnit) + 2 * miPadding);
}


//////////////////////////////////////////////////////////////////////////
//
// iPixels of background go round the diagram's margin, on every side:
// room for a box drawn round at the edge, and space between the diagram
// and whatever it is in.  It is painted again.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::SetPadding(int32 iPixels)
{
	miPadding = iPixels;
	Repaint();
}


//////////////////////////////////////////////////////////////////////////
//
// A point in the diagram's units as pixels from the canvas's top left.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::ToPixels(SInt32Vec2 sUnits)
{
	return SInt32Vec2((int32)floor((sUnits.x - msOrigin.x) * mfPixelsPerUnit) + miPadding, (int32)floor((sUnits.y - msOrigin.y) * mfPixelsPerUnit) + miPadding);
}


//////////////////////////////////////////////////////////////////////////
//
// A point in pixels from the canvas's top left in the diagram's units.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::ToUnits(SInt32Vec2 sPixels)
{
	return SInt32Vec2((int32)floor((sPixels.x - miPadding) / mfPixelsPerUnit) + msOrigin.x, (int32)floor((sPixels.y - miPadding) / mfPixelsPerUnit) + msOrigin.y);
}


//////////////////////////////////////////////////////////////////////////
//
// What the point, in pixels from the canvas's top left, hits in the
// diagram (CDiagram::HitTest).  False if it hits nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CRichDiagramDraw::HitTest(SInt32Vec2 sPixels, SDiagramHit* psHit)
{
	SInt32Vec2	sUnits;

	sUnits = ToUnits(sPixels);
	return mcDiagram.HitTest(&sUnits, psHit);
}


//////////////////////////////////////////////////////////////////////////
//
// The box iBox is drawn round in sColour, two pixels outside its border;
// -1 draws none.  It is painted again if that changed, and true returned:
// its canvas still has to ask its window to paint (CRichDiagram::Select).
//
//////////////////////////////////////////////////////////////////////////
bool CRichDiagramDraw::SetSelected(int32 iBox, ARGB32 sColour)
{
	if ((miSelected != iBox) || (msSelected != sColour))
	{
		miSelected = iBox;
		msSelected = sColour;
		Repaint();
		return true;
	}
	return false;
}


int32 CRichDiagramDraw::GetSelected(void) { return miSelected; }


//////////////////////////////////////////////////////////////////////////
//
// The box iBox, under the pointer, is drawn round in sColour as the
// selected one is, under it; -1 draws none.  It is painted again if that
// changed, and true returned.
//
//////////////////////////////////////////////////////////////////////////
bool CRichDiagramDraw::SetHovered(int32 iBox, ARGB32 sColour)
{
	if ((miHovered != iBox) || (msHovered != sColour))
	{
		miHovered = iBox;
		msHovered = sColour;
		Repaint();
		return true;
	}
	return false;
}


int32 CRichDiagramDraw::GetHovered(void) { return miHovered; }


//////////////////////////////////////////////////////////////////////////
//
// The background, then the diagram as PaintDiagram gives it: its lines
// under its boxes.  Then the box under the pointer drawn round, and the
// selected one over it.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Paint(CImageDraw* pcDraw, SInt32Vec2 sSize)
{
	CRichDiagramPainter	cPainter;

	pcDraw->SetColour(msColours.sBackground);
	pcDraw->DrawRectangle(0, 0, sSize.x, sSize.y);
	cPainter.Init(pcDraw, mpcFonts, &msColours, SFloat64Vec2(msOrigin.x - miPadding / mfPixelsPerUnit, msOrigin.y - miPadding / mfPixelsPerUnit), mfPixelsPerUnit);
	PaintDiagram(&mcDiagram, mpcFonts, SInt32Vec2(0, 0), &cPainter);
	PaintRound(pcDraw, miHovered, msHovered);
	PaintRound(pcDraw, miSelected, msSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// The box iBox drawn round in sColour, two pixels outside its border and
// two thick; nothing for -1, or a box with no place.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::PaintRound(CImageDraw* pcDraw, int32 iBox, ARGB32 sColour)
{
	SDiagramBox*	psBox;
	SInt32Vec2		sTopLeft;
	SInt32Vec2		sBottomRight;
	int				i;

	if ((iBox < 0) || ((size)iBox >= mcDiagram.NumBoxes()))
	{
		return;
	}
	psBox = mcDiagram.GetBox((size)iBox);
	if (!psBox->bPlaced)
	{
		return;
	}
	sTopLeft = ToPixels(psBox->sPosition);
	sBottomRight = ToPixels(SInt32Vec2(psBox->sPosition.x + psBox->sSize.x, psBox->sPosition.y + psBox->sSize.y));
	pcDraw->SetColour(sColour);
	for (i = 2; i <= 3; i++)
	{
		pcDraw->DrawBox(sTopLeft.x - i, sTopLeft.y - i, sBottomRight.x + i, sBottomRight.y + i, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An empty diagram, to be laid out in eDirection (turned if it doesn't
// fit the website's column and bTurn) and painted in psColours with
// pcFonts, fPixelsPerEm pixels to an em: its page's text's size.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Init(Ptr<CWindow> pWindow, CDiagramFonts* pcFonts, EGraphDirection eDirection, bool bTurn, SRichDiagramColours* psColours, float32 fPixelsPerEm)
{
	PreInit();

	CContainer::Init(pWindow);
	SetSizedByContent(true);
	meDirection = eDirection;
	mbTurn = bTurn;
	mbLaidOut = false;
	mbFits = false;
	meLaidOut = eDirection;
	mbHover = false;
	msHover = psColours->sBorder;
	mbPointerOver = false;
	msPointer.Init(0, 0);
	OTMallocHeld<CRichDiagramDraw>(mpDraw, pcFonts, psColours, (float64)fPixelsPerEm / DIAGRAM_UNITS_PER_EM);
	OTMallocHeld<CCanvas>(mpCanvas, pWindow, mpDraw);
	AddComponent(mpCanvas);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Class(void)
{
	CContainer::Class();

	M_Pointer(mpCanvas);
	M_Pointer(mpDraw);
	U_Enum(meDirection);
	U_Bool(mbTurn);
	U_Bool(mbLaidOut);
	U_Bool(mbFits);
	U_Enum(meLaidOut);
	U_Bool(mbHover);
	U_UInt32(msHover);
	U_Bool(mbPointerOver);
	U_Data(SInt32Vec2, msPointer);
}


void CRichDiagram::Free(void) { CContainer::Free(); }
CDiagram* CRichDiagram::GetDiagram(void) { return mpDraw->GetDiagram(); }
void CRichDiagram::Changed(void) { mbLaidOut = false; }


//////////////////////////////////////////////////////////////////////////
//
// Its diagram was laid out by whatever filled it (a ring diagram, by
// CDiagramRingLayout): it is drawn where its boxes are, and isn't laid
// out again until it changes.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Placed(void)
{
	mbLaidOut = true;
	mbFits = true;
	mpDraw->Placed();
	UpdateHover();
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// The box under the pointer is drawn round in sColour from now on.  The
// diagram is then found under the pointer as a whole, not its canvas, so
// it is told where the pointer is.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::SetHoverColour(ARGB32 sColour)
{
	mbHover = true;
	msHover = sColour;
	SetHitAsWhole(true);
	UpdateHover();
}


//////////////////////////////////////////////////////////////////////////
//
// x and y are relative to the diagram's top left.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::MovedOver(int x, int y)
{
	mbPointerOver = true;
	msPointer.Init(x, y);
	UpdateHover();
}


void CRichDiagram::MovedOutof(void)
{
	mbPointerOver = false;
	UpdateHover();
}


//////////////////////////////////////////////////////////////////////////
//
// The box under the pointer, if hovering is drawn and the pointer is over
// the diagram, drawn round; the pointer may not have moved since the
// diagram changed under it.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::UpdateHover(void)
{
	SDiagramHit	sHit;
	int32		iBox;

	iBox = -1;
	if (mbHover && mbPointerOver && mpDraw->HitTest(msPointer, &sHit) && ((sHit.eKind == DHK_Box) || (sHit.eKind == DHK_Text)))
	{
		iBox = (int32)sHit.uiBox;
	}
	if (mpDraw->SetHovered(iBox, msHover))
	{
		mpCanvas->Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box iBox is drawn round in sColour as selected, -1 for none, and
// the window asked to paint if that changed.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Select(int32 iBox, ARGB32 sColour)
{
	if (mpDraw->SetSelected(iBox, sColour))
	{
		mpCanvas->Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iPixels of the diagram's background go round it (CRichDiagramDraw::
// SetPadding), and it is laid out again for its new size.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::SetPadding(int32 iPixels)
{
	mpDraw->SetPadding(iPixels);
	InvalidateLayout();
}
size CRichDiagram::NumNodes(void) { return mpDraw->GetDiagram()->NumBoxes(); }
bool CRichDiagram::Fits(void) const { return mbFits; }
EGraphDirection CRichDiagram::GetLaidOutDirection(void) const { return meLaidOut; }
Ptr<CRichDiagramDraw> CRichDiagram::GetDraw(void) { return mpDraw; }


//////////////////////////////////////////////////////////////////////////
//
// A node: a box of its label's lines, split at line feeds, as a page's
// flowchart's are (CDiagram::AddLabelBox); its index.
//
//////////////////////////////////////////////////////////////////////////
size CRichDiagram::AddNode(const char* szLabel)
{
	mbLaidOut = false;
	return mpDraw->GetDiagram()->AddLabelBox(NULL, szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// A flow line with a filled arrowhead, as a page's flowchart's.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::AddEdge(size uiFrom, size uiTo)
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
void CRichDiagram::LayoutDiagram(void)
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
void CRichDiagram::SetRequiredSize(void)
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
void CRichDiagram::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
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
