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
#ifndef __RICH_DIAGRAM_H__
#define __RICH_DIAGRAM_H__
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Float64Vec2.h"
#include "SupportLib/GraphLayout.h"
#include "SupportLib/Diagram.h"
#include "SupportLib/DiagramFonts.h"
#include "SupportLib/DiagramLayout.h"
#include "CelCanvasDraw.h"
#include "Canvas.h"
#include "Container.h"


//The colours a diagram is painted in: the IDE's theme's, each where the website's CSS (extra.css) has its own.
struct SRichDiagramColours
{
	ARGB32	sBackground;	//Behind it, and a hollow arrowhead's inside.
	ARGB32	sText;
	ARGB32	sBox;			//A box's inside.
	ARGB32	sBorder;		//A box's border and its rules.
	ARGB32	sLine;			//A line, its arrowheads and its label.
	ARGB32	sCentre;		//The inside of the box a diagram is around.
	ARGB32	sMinor;			//A less important box's border.
	ARGB32	sFolded;		//A folded group's inside.
};


//Paints a laid out diagram (SupportLib's CDiagram) as the website's SVG has it: PaintDiagram's shapes scaled from
//its units to pixels, each coloured by what it is, and its text as its fonts' glyph outlines.  It holds the diagram.
class CRichDiagramDraw : public CCelCanvasDraw
{
CONSTRUCTABLE(CRichDiagramDraw);
DESTRUCTABLE(CRichDiagramDraw);
protected:
	SRichDiagramColours	msColours;
	CDiagram				mcDiagram;
	CDiagramFonts*			mpcFonts;			//Not held: its view's.
	float64					mfPixelsPerUnit;
	SInt32Vec2				msOrigin;			//The diagram's units at the canvas's top left, inside its padding.
	int32					miPadding;			//Pixels of background round the diagram's margin (SetPadding).
	int32					miSelected;			//The box drawn round, -1 for none (SetSelected).
	ARGB32					msSelected;			//What it is drawn round in.
	int32					miHovered;			//The box under the pointer drawn round, -1 for none (SetHovered).
	ARGB32					msHovered;			//What it is drawn round in.
	SInt32Vec2				msOffset;			//The picture's top left in its canvas: not 0 only while sliding, centred in a canvas holding both pictures.
	CDiagram				mcBefore;			//The diagram shown before, while it slides to mcDiagram (StartSlide).
	bool					mbSliding;
	float64					mfSlide;			//How far the slide has gone, 0 to 1.
	SFloat64Vec2			msBeforeOrigin;		//mcBefore's painter origin, in units, on its canvas where it was.
	SInt32Vec2				msBeforeCanvas;		//Where its canvas was in the window.
	SInt32Vec2				msCanvas;			//Where its canvas is in the window now (PlaceCanvas).

public:
	void			Init(CDiagramFonts* pcFonts, SRichDiagramColours* psColours, float64 fPixelsPerUnit);
	void			Class(void) override;
	void			Free(void) override;

	CDiagram*		GetDiagram(void);
	CDiagramFonts*	GetFonts(void);
	SInt32Vec2		GetPixelSize(void);
	void			Placed(void);
	void			SetPadding(int32 iPixels);
	//noinspection UnusedLibraryFunction: TestWindowLib's flowchart test finds where each box's text is drawn with it.
	SInt32Vec2		ToPixels(SInt32Vec2 sUnits);
	SInt32Vec2		ToUnits(SInt32Vec2 sPixels);
	bool			HitTest(SInt32Vec2 sPixels, SDiagramHit* psHit);
	bool			SetSelected(int32 iBox, ARGB32 sColour);
	int32			GetSelected(void);
	bool			SetHovered(int32 iBox, ARGB32 sColour);
	int32			GetHovered(void);
	void			StartSlide(SInt32Vec2 sCanvas);
	void			SetSlide(float64 fSlide);
	void			PlaceCanvas(SInt32Vec2 sCanvas, SInt32Vec2 sOffset);
	void			EndSlide(void);
	bool			IsSliding(void) const;
	SInt32Vec2		GetBeforePixelSize(void);

protected:
	void			Paint(CImageDraw* pcDraw, SInt32Vec2 sSize) override;
	void			PaintSlide(CImageDraw* pcDraw);
	void			PaintRound(CImageDraw* pcDraw, int32 iBox, ARGB32 sColour);
	SFloat64Vec2	GetPainterOrigin(void);
	SInt32Vec2		GetPixelSize(CDiagram* pcDiagram);
};


//Design page: Docs/libraries/windowlib/rich-view.md
//A diagram, read only: SupportLib's diagram model laid out as the website's page lays it out (CDiagramLayout, its
//column's budget) and painted as its SVG is (CRichDiagramDraw), so the preview and the site match box for box.  A
//flowchart is built with AddNode and AddEdge; any other diagram straight in its model (GetDiagram).  As wide and high
//as its layout: it is sized by its content.  A diagram its maker lays out itself (a ring diagram, CDiagramRingLayout)
//is drawn where its boxes are once it says so (Placed).  One that is pressed on can draw the box under the pointer
//round (SetHoverColour), and its maker selects a box with Select; either asks the window to paint.  Given a slide time
//(SetSlideTime), a diagram replaced after StartSlide slides to its new one: the boxes in both move from their old
//places to their new ones, the others fade out and in, and the lines fade out and in.
class CRichDiagram : public CContainer
{
CONSTRUCTABLE(CRichDiagram);
DESTRUCTABLE(CRichDiagram);
protected:
	Ptr<CCanvas>				mpCanvas;
	Ptr<CRichDiagramDraw>		mpDraw;
	EGraphDirection				meDirection;
	bool						mbTurn;
	bool						mbLaidOut;		//Laid out since its diagram last changed.
	bool						mbFits;
	EGraphDirection				meLaidOut;		//The direction it was laid out in: turned, if that fit and it may.
	bool						mbHover;		//The box under the pointer is drawn round (SetHoverColour),
	ARGB32						msHover;		//in this.
	bool						mbPointerOver;	//The pointer is over it, here from its top left.
	SInt32Vec2					msPointer;
	uint32						muiSlideTime;	//Milliseconds a slide takes (SetSlideTime); 0 for none.
	int64						miSlideStart;	//When the slide started (GetDebugTickCount), -1 while it waits for Placed.
	bool						mbSlidePosted;	//Its next step is posted to the window.

public:
	void					Init(Ptr<CWindow> pWindow, CDiagramFonts* pcFonts, EGraphDirection eDirection, bool bTurn, SRichDiagramColours* psColours, float32 fPixelsPerEm);
	void					Class(void) override;
	void					Free(void) override;

	size					AddNode(const char* szLabel);
	void					AddEdge(size uiFrom, size uiTo);
	CDiagram*				GetDiagram(void);
	void					Changed(void);
	void					Placed(void);
	void					SetHoverColour(ARGB32 sColour);
	void					Select(int32 iBox, ARGB32 sColour);
	void					SetPadding(int32 iPixels);
	void					SetSlideTime(uint32 uiMilliseconds);
	void					StartSlide(void);
	void					FinishSlide(void);
	bool					IsSliding(void);
	size					NumNodes(void);
	bool					Fits(void) const;
	EGraphDirection			GetLaidOutDirection(void) const;
	//noinspection UnusedLibraryFunction: TestWindowLib (TestRichView) finds where the preview drew a box's text through it.
	Ptr<CRichDiagramDraw>	GetDraw(void);

	void					SetRequiredSize(void) override;
	void					Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	void					MovedOver(int x, int y) override;
	void					MovedOutof(void) override;

protected:
	void					LayoutDiagram(void);
	void					UpdateHover(void);
	void					SlideStep(void);
	void					PostSlideStep(void);
};


#endif // __RICH_DIAGRAM_H__
