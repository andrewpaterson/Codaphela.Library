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
#include "BaseLib/Timer.h"
#include "BaseLib/ArrayFloat64.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/DiagramPaint.h"
#include "Window.h"
#include "RichDiagram.h"


//The milliseconds between a slide's steps (CRichDiagram::SlideStep).
#define RICH_DIAGRAM_SLIDE_STEP		15


//PaintDiagram's shapes onto an image: each path filled in its part's colour, scaled from the diagram's units to
//pixels, and each text as its glyphs' outlines.  While a diagram slides (SetSlide) each box has a fade, 0 for not
//drawn to 1 for its own colours, and a shift in pixels, and the lines and their labels a fade of their own.
class CRichDiagramPainter : public CDiagramPainter
{
protected:
	CImageDraw*				mpcDraw;
	CDiagramFonts*			mpcFonts;
	SRichDiagramColours*	mpsColours;
	SFloat64Vec2			msOrigin;			//Where the item being painted is drawn from: msBase, shifted for a sliding box.
	SFloat64Vec2			msBase;
	float64					mfPixelsPerUnit;
	uint8					muiBoxStyle;		//EDiagramBoxStyle of the box being painted.
	uint8					muiLineStyle;		//EDiagramLineStyle of the line being painted.
	CDiagram*				mpcDiagram;			//What is painted, while it slides; else NULL.
	CArrayFloat64*			mpafBoxFades;		//Each box's fade, by its index.
	CArrayFloat64*			mpafBoxShifts;		//Each box's shift, x then y, by its index.
	float64					mfLineFade;
	float64					mfFade;				//The item being painted's.

public:
	void	Init(CImageDraw* pcDraw, CDiagramFonts* pcFonts, SRichDiagramColours* psColours, SFloat64Vec2 sOrigin, float64 fPixelsPerUnit);
	void	SetSlide(CDiagram* pcDiagram, CArrayFloat64* pafBoxFades, CArrayFloat64* pafBoxShifts, float64 fLineFade);

	void	BeginLine(SDiagramLine* psLine) override;
	void	EndLine(SDiagramLine* psLine) override;
	void	BeginBox(SDiagramBox* psBox) override;
	void	EndBox(SDiagramBox* psBox) override;
	void	Path(CVectorPath* pcPath, EDiagramPart ePart) override;
	void	Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) override;
	void	LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) override;

protected:
	void	FillText(EDiagramFont eFont, const char* szText, int32 iX, int32 iBaseline, EDiagramAnchor eAnchor, ARGB32 sColour);
	ARGB32	Fade(ARGB32 sColour);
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
	msBase = sOrigin;
	mfPixelsPerUnit = fPixelsPerUnit;
	muiBoxStyle = DBS_Box;
	muiLineStyle = DLS_Flow;
	mpcDiagram = NULL;
	mpafBoxFades = NULL;
	mpafBoxShifts = NULL;
	mfLineFade = 1.0;
	mfFade = 1.0;
}


//////////////////////////////////////////////////////////////////////////
//
// pcDiagram, about to be painted, is sliding: its boxes are faded and
// shifted by the arrays, which hold a value (two for a shift) for each,
// and its lines and their labels faded by fLineFade.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramPainter::SetSlide(CDiagram* pcDiagram, CArrayFloat64* pafBoxFades, CArrayFloat64* pafBoxShifts, float64 fLineFade)
{
	mpcDiagram = pcDiagram;
	mpafBoxFades = pafBoxFades;
	mpafBoxShifts = pafBoxShifts;
	mfLineFade = fLineFade;
	mfFade = fLineFade;
}


void CRichDiagramPainter::BeginLine(SDiagramLine* psLine) { muiLineStyle = psLine->uiStyle; }
void CRichDiagramPainter::EndLine(SDiagramLine* psLine) { muiLineStyle = DLS_Flow; }


//////////////////////////////////////////////////////////////////////////
//
// A sliding box is painted with its fade, shifted.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramPainter::BeginBox(SDiagramBox* psBox)
{
	size	uiBox;

	muiBoxStyle = psBox->uiStyle;
	if (mpcDiagram)
	{
		uiBox = (size)(psBox - mpcDiagram->GetBox(0));
		mfFade = mpafBoxFades->GetValue(uiBox);
		msOrigin.x = msBase.x - mpafBoxShifts->GetValue(uiBox * 2) / mfPixelsPerUnit;
		msOrigin.y = msBase.y - mpafBoxShifts->GetValue(uiBox * 2 + 1) / mfPixelsPerUnit;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramPainter::EndBox(SDiagramBox* psBox)
{
	muiBoxStyle = DBS_Box;
	mfFade = mfLineFade;
	msOrigin = msBase;
}


//////////////////////////////////////////////////////////////////////////
//
// sColour as faded as the item being painted is: towards the background.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CRichDiagramPainter::Fade(ARGB32 sColour)
{
	if (mfFade >= 1.0)
	{
		return sColour;
	}
	return Weight32BitColours(sColour, mpsColours->sBackground, (float32)mfFade);
}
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
	if (mfFade <= 0.0)
	{
		return;
	}
	mpcDraw->SetColour(Fade(sColour));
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

	if (mfFade <= 0.0)
	{
		return;
	}
	iLeft = (eAnchor == DAN_Middle) ? iX - mpcFonts->MeasureWidth(eFont, szText) / 2 : iX;
	cPath.Init();
	if (mpcFonts->AddTextPath(&cPath, eFont, szText, iLeft, iBaseline) && (cPath.NumSegments() > 0))
	{
		mpcDraw->SetColour(Fade(sColour));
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
	msOffset = SInt32Vec2(0, 0);
	mcBefore.Init();
	mbSliding = false;
	mfSlide = 0.0;
	msBeforeOrigin = SFloat64Vec2(0, 0);
	msBeforeCanvas = SInt32Vec2(0, 0);
	msCanvas = SInt32Vec2(0, 0);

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
	U_Data(SInt32Vec2, msOffset);
	U_Unknown(CDiagram, mcBefore);
	U_Bool(mbSliding);
	U_Float64(mfSlide);
	U_Data(SFloat64Vec2, msBeforeOrigin);
	U_Data(SInt32Vec2, msBeforeCanvas);
	U_Data(SInt32Vec2, msCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Free(void)
{
	mcBefore.Kill();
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
	return GetPixelSize(&mcDiagram);
}


//////////////////////////////////////////////////////////////////////////
//
// The picture's size the diagram shown before a slide had.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::GetBeforePixelSize(void)
{
	return GetPixelSize(&mcBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// pcDiagram's picture's size in pixels.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::GetPixelSize(CDiagram* pcDiagram)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;

	pcDiagram->GetBounds(&sMinimum, &sMaximum);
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
	return SInt32Vec2((int32)floor((sUnits.x - msOrigin.x) * mfPixelsPerUnit) + miPadding + msOffset.x, (int32)floor((sUnits.y - msOrigin.y) * mfPixelsPerUnit) + miPadding + msOffset.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A point in pixels from the canvas's top left in the diagram's units.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRichDiagramDraw::ToUnits(SInt32Vec2 sPixels)
{
	return SInt32Vec2((int32)floor((sPixels.x - miPadding - msOffset.x) / mfPixelsPerUnit) + msOrigin.x, (int32)floor((sPixels.y - miPadding - msOffset.y) / mfPixelsPerUnit) + msOrigin.y);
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
// selected one over it.  While sliding, the slide's picture (PaintSlide).
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::Paint(CImageDraw* pcDraw, SInt32Vec2 sSize)
{
	CRichDiagramPainter	cPainter;

	pcDraw->SetColour(msColours.sBackground);
	pcDraw->DrawRectangle(0, 0, sSize.x, sSize.y);
	if (mbSliding)
	{
		PaintSlide(pcDraw);
		return;
	}
	cPainter.Init(pcDraw, mpcFonts, &msColours, GetPainterOrigin(), mfPixelsPerUnit);
	PaintDiagram(&mcDiagram, mpcFonts, SInt32Vec2(0, 0), &cPainter);
	PaintRound(pcDraw, miHovered, msHovered);
	PaintRound(pcDraw, miSelected, msSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the diagram's painter draws from: its units at the canvas's top
// left.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2 CRichDiagramDraw::GetPainterOrigin(void)
{
	return SFloat64Vec2(msOrigin.x - (miPadding + msOffset.x) / mfPixelsPerUnit, msOrigin.y - (miPadding + msOffset.y) / mfPixelsPerUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// The slide mfSlide of the way through: the diagram before, where it was
// in the window, under the diagram now.  A box in both (by its symbol) is
// drawn on its way from its old place to its new one, eased in and out,
// and not in the diagram before; a box only before fades out, and one
// only now fades in.  The lines and their labels before fade out over
// the first four tenths, and those now fade in over the last four, as
// they wouldn't meet the boxes moving.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::PaintSlide(CImageDraw* pcDraw)
{
	CRichDiagramPainter	cPainter;
	CArrayFloat64		afFades;
	CArrayFloat64		afShifts;
	SFloat64Vec2		sBefore;
	SFloat64Vec2		sNow;
	SDiagramBox*		psBox;
	SDiagramBox*		psOld;
	float64				fEased;
	float64				fLineFade;
	size				uiOld;
	size				i;

	fEased = mfSlide * mfSlide * (3.0 - 2.0 * mfSlide);
	sBefore = SFloat64Vec2(msBeforeOrigin.x - (msBeforeCanvas.x - msCanvas.x) / mfPixelsPerUnit, msBeforeOrigin.y - (msBeforeCanvas.y - msCanvas.y) / mfPixelsPerUnit);
	sNow = GetPainterOrigin();

	//The diagram before: only its boxes that aren't in the diagram now, fading out.
	afFades.Init();
	afShifts.Init();
	for (i = 0; i < mcBefore.NumBoxes(); i++)
	{
		afFades.Add((mcDiagram.FindBox(mcBefore.GetBox(i)->szSymbol.Text()) == MAX_SIZE) ? 1.0 - mfSlide : 0.0);
		afShifts.Add(0.0);
		afShifts.Add(0.0);
	}
	fLineFade = 1.0 - mfSlide / 0.4;
	cPainter.Init(pcDraw, mpcFonts, &msColours, sBefore, mfPixelsPerUnit);
	cPainter.SetSlide(&mcBefore, &afFades, &afShifts, (fLineFade > 0.0) ? fLineFade : 0.0);
	if (mcBefore.NumBoxes() > 0)
	{
		PaintDiagram(&mcBefore, mpcFonts, SInt32Vec2(0, 0), &cPainter);
	}

	//The diagram now: its boxes that were before shifted back towards where they were, the others fading in.
	afFades.ReInit();
	afShifts.ReInit();
	for (i = 0; i < mcDiagram.NumBoxes(); i++)
	{
		psBox = mcDiagram.GetBox(i);
		uiOld = mcBefore.FindBox(psBox->szSymbol.Text());
		if ((uiOld == MAX_SIZE) || !psBox->bPlaced || !mcBefore.GetBox(uiOld)->bPlaced)
		{
			afFades.Add(mfSlide);
			afShifts.Add(0.0);
			afShifts.Add(0.0);
		}
		else
		{
			psOld = mcBefore.GetBox(uiOld);
			afFades.Add(1.0);
			afShifts.Add((1.0 - fEased) * (((psOld->sPosition.x - sBefore.x) - (psBox->sPosition.x - sNow.x)) * mfPixelsPerUnit));
			afShifts.Add((1.0 - fEased) * (((psOld->sPosition.y - sBefore.y) - (psBox->sPosition.y - sNow.y)) * mfPixelsPerUnit));
		}
	}
	fLineFade = (mfSlide - 0.6) / 0.4;
	cPainter.Init(pcDraw, mpcFonts, &msColours, sNow, mfPixelsPerUnit);
	cPainter.SetSlide(&mcDiagram, &afFades, &afShifts, (fLineFade > 0.0) ? fLineFade : 0.0);
	if (mcDiagram.NumBoxes() > 0)
	{
		PaintDiagram(&mcDiagram, mpcFonts, SInt32Vec2(0, 0), &cPainter);
	}
	afShifts.Kill();
	afFades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram shown now, its canvas at sCanvas in the window, is kept to
// slide from: its replacement is painted sliding from it until EndSlide.
// One already sliding ends there first.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::StartSlide(SInt32Vec2 sCanvas)
{
	EndSlide();
	mcBefore.Kill();
	mcBefore.Init();
	mcBefore.Copy(&mcDiagram);
	msBeforeOrigin = GetPainterOrigin();
	msBeforeCanvas = sCanvas;
	msCanvas = sCanvas;
	mbSliding = true;
	mfSlide = 0.0;
	Repaint();
}


//////////////////////////////////////////////////////////////////////////
//
// The slide is fSlide of the way through, 0 to 1, and painted again.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::SetSlide(float64 fSlide)
{
	mfSlide = (fSlide < 0.0) ? 0.0 : ((fSlide > 1.0) ? 1.0 : fSlide);
	Repaint();
}


//////////////////////////////////////////////////////////////////////////
//
// Its canvas is at sCanvas in the window, the picture sOffset in from its
// top left (not 0 only while sliding).
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::PlaceCanvas(SInt32Vec2 sCanvas, SInt32Vec2 sOffset)
{
	if ((msCanvas.x != sCanvas.x) || (msCanvas.y != sCanvas.y) || (msOffset.x != sOffset.x) || (msOffset.y != sOffset.y))
	{
		msCanvas = sCanvas;
		msOffset = sOffset;
		Repaint();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The slide is over: the diagram is painted as it is.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagramDraw::EndSlide(void)
{
	if (mbSliding)
	{
		mbSliding = false;
		mcBefore.Kill();
		mcBefore.Init();
		msOffset = SInt32Vec2(0, 0);
		Repaint();
	}
}


bool CRichDiagramDraw::IsSliding(void) const { return mbSliding; }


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
	muiSlideTime = 0;
	miSlideStart = -1;
	mbSlidePosted = false;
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
	U_UInt32(muiSlideTime);
	U_Int64(miSlideStart);
	U_Bool(mbSlidePosted);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Free(void)
{
	if (mbSlidePosted && mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	CContainer::Free();
}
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
	if (mpDraw->IsSliding() && (miSlideStart < 0))
	{
		miSlideStart = GetDebugTickCount();
		mpDraw->SetSlide(0.0);
		PostSlideStep();
	}
	UpdateHover();
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram replaced after StartSlide slides to its new one over
// uiMilliseconds; 0, as it starts, for none.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::SetSlideTime(uint32 uiMilliseconds)
{
	muiSlideTime = uiMilliseconds;
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram shown now is about to be replaced: the new one, once
// Placed, slides from it.  Nothing if it has no slide time or shows
// nothing yet.  One sliding already stops where it is going.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::StartSlide(void)
{
	FinishSlide();
	if ((muiSlideTime == 0) || !mbLaidOut || (mpDraw->GetDiagram()->NumBoxes() == 0))
	{
		return;
	}
	mpDraw->StartSlide(mpCanvas->GetPosition());
	miSlideStart = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A slide going on ends at once, the diagram where it was going.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::FinishSlide(void)
{
	if (mbSlidePosted)
	{
		mpWindow->CancelPosted(this);
		mbSlidePosted = false;
	}
	miSlideStart = -1;
	if (mpDraw->IsSliding())
	{
		mpDraw->EndSlide();
		InvalidateLayout();
	}
}


bool CRichDiagram::IsSliding(void) { return mpDraw->IsSliding(); }


//////////////////////////////////////////////////////////////////////////
//
// The slide's next step, its fraction from the time since it started;
// at its time it ends, and the diagram takes only its own size again.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::SlideStep(void)
{
	float64	fSlide;

	mbSlidePosted = false;
	if (!mpDraw->IsSliding() || (miSlideStart < 0))
	{
		return;
	}
	fSlide = (float64)(GetDebugTickCount() - miSlideStart) / (float64)muiSlideTime;
	if (fSlide >= 1.0)
	{
		FinishSlide();
		return;
	}
	mpDraw->SetSlide(fSlide);
	mpCanvas->Invalidate();
	PostSlideStep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::PostSlideStep(void)
{
	if (!mbSlidePosted && mpWindow.IsNotNull())
	{
		mbSlidePosted = true;
		mpWindow->PostAfter(RICH_DIAGRAM_SLIDE_STEP, this, &CRichDiagram::SlideStep);
	}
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
// As big as the laid out diagram's picture; while sliding, as big as it
// and the picture before.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::SetRequiredSize(void)
{
	SInt32Vec2	sBefore;

	LayoutDiagram();
	msRequiredSize = mpDraw->GetPixelSize();
	if (mpDraw->IsSliding())
	{
		sBefore = mpDraw->GetBeforePixelSize();
		msRequiredSize.x = (sBefore.x > msRequiredSize.x) ? sBefore.x : msRequiredSize.x;
		msRequiredSize.y = (sBefore.y > msRequiredSize.y) ? sBefore.y : msRequiredSize.y;
	}
	AddInsets(&msRequiredSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas under the whole picture.  While sliding it is as big as the
// picture and the one before, the picture centred in it.
//
//////////////////////////////////////////////////////////////////////////
void CRichDiagram::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sOrigin;
	SInt32Vec2	sArea;
	SInt32Vec2	sPicture;
	SInt32Vec2	sCanvas;
	SInt32Vec2	sBefore;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);
	SetContainerBounds(sOrigin, sArea);

	LayoutDiagram();
	sPicture = mpDraw->GetPixelSize();
	sCanvas = sPicture;
	if (mpDraw->IsSliding())
	{
		sBefore = mpDraw->GetBeforePixelSize();
		sCanvas.x = (sBefore.x > sCanvas.x) ? sBefore.x : sCanvas.x;
		sCanvas.y = (sBefore.y > sCanvas.y) ? sBefore.y : sCanvas.y;
	}
	mpCanvas->Layout(sOrigin, sCanvas);
	mpDraw->PlaceCanvas(sOrigin, SInt32Vec2((sCanvas.x - sPicture.x) / 2, (sCanvas.y - sPicture.y) / 2));

	SetActualBounds(sPosition, sAreaSize);
}
