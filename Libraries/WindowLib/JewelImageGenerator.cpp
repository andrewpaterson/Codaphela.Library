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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/VectorShapes.h"
#include "SupportLib/ImageColourConverter.h"
#include "JewelColours.h"
#include "JewelImageGenerator.h"


//The push pin's strokes, upright (x0, y0, x1, y1) on 16x16.
#define NUM_WAND_STROKES	4
//The wand, then the three sparks about its tip (CreateWand): each a stroke from x, y to x, y in a 16 x 16 cel.
static float64 gaafWandStrokes[NUM_WAND_STROKES][4] =
{
	{ 3.0, 13.0, 9.5, 6.5 },
	{ 11.5, 2.0, 11.5, 4.0 },
	{ 12.5, 7.5, 14.0, 9.0 },
	{ 13.5, 4.5, 14.5, 3.5 },
};


#define NUM_PIN_STROKES	5
static float64 gaafPinStrokes[NUM_PIN_STROKES][4] =
{
	{ 5.0, 2.5, 11.0, 2.5 },	//The head.
	{ 6.5, 3.0, 6.5, 9.0 },		//The body's sides.
	{ 9.5, 3.0, 9.5, 9.0 },
	{ 4.0, 9.5, 12.0, 9.5 },	//The base.
	{ 8.0, 10.0, 8.0, 14.5 },	//The needle.
};


//The outlined icons' lines in a 16 x 16 cel: each point's x, then its y.
const float64	gafFolder[] = {1.5, 3.5,  6.5, 3.5,  8.5, 5.5,  14.5, 5.5,  14.5, 12.5,  1.5, 12.5};
const float64	gafPage[] = {3.5, 1.5,  9.5, 1.5,  12.5, 4.5,  12.5, 14.5,  3.5, 14.5};
const float64	gafPageFold[] = {9.5, 1.5,  9.5, 4.5,  12.5, 4.5};
const float64	gafHouse[] = {2.5, 14.5,  2.5, 7.5,  8.0, 2.0,  13.5, 7.5,  13.5, 14.5};
const float64	gafHouseDoor[] = {6.5, 14.5,  6.5, 10.5,  9.5, 10.5,  9.5, 14.5};
const float64	gafOpenFolder[] = {8.5, 12.5,  1.5, 12.5,  1.5, 3.5,  6.5, 3.5,  8.5, 5.5,  14.5, 5.5,  14.5, 8.5};
const float64	gafPlus[] = {12.5, 9.5,  12.5, 15.5,  9.5, 12.5,  15.5, 12.5};
const float64	gafScreen[] = {1.5, 2.5,  14.5, 2.5,  14.5, 11.5,  1.5, 11.5};
const float64	gafStand[] = {7.5, 11.5,  7.5, 13.5,  4.5, 13.5,  11.5, 13.5};


//////////////////////////////////////////////////////////////////////////
//
// An image to draw an icon or a strip on: red, green, blue and opacity,
// every pixel clear.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CJewelImageGenerator::CreateClearImage(int32 iWidth, int32 iHeight)
{
	Ptr<CImage>	pImage;

	pImage = OTMalloc<CImage>(iWidth, iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	pImage->Black();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The icon drawn on pImage, in the window's colour order, as a cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::FinishCel(Ptr<CImage> pImage, CColourFormatHelper* pcFormat)
{
	return OTMalloc<CImageCel>(CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder));
}


//////////////////////////////////////////////////////////////////////////
//
// Draws a corner tile's part of one layer of a Jewel button's border.  The
// layer is a rounded rectangle iInset in from the tile's outside sides
// with corners iRadius round; it runs on to the tile's inside sides.  The
// tiles are iTile square.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::DrawCorner(CImageDraw* pcDraw, int iTile, int iTileTop, bool bRight, bool bBottom, int iInset, int iRadius)
{
	int		iCircle;
	int		iStartAngle;
	int		iLeft;
	int		iRight;
	int		iBeyondLeft;
	int		iBeyondRight;
	int		iBeyondTop;
	int		iBeyondBottom;
	int		iCurveTop;
	int		iCurveBottom;

	//The quarter circle's square is iInset in from the outside sides.
	iCircle = iTile - iInset - iRadius * 2;
	if (bRight)
	{
		iStartAngle = bBottom ? 270 : 0;
	}
	else
	{
		iStartAngle = bBottom ? 180 : 90;
	}
	pcDraw->DrawSemicircle(bRight ? iCircle : iInset, iTileTop + (bBottom ? iCircle : iInset), iRadius * 2, iStartAngle, iStartAngle + 90, true);

	//All of the layer across the tile, and the part beyond the quarter circle, for each axis.
	iLeft = bRight ? 0 : iInset;
	iRight = bRight ? iTile - 1 - iInset : iTile - 1;
	iBeyondLeft = bRight ? 0 : iInset + iRadius;
	iBeyondRight = bRight ? iTile - 1 - iInset - iRadius : iTile - 1;
	iBeyondTop = iTileTop + (bBottom ? 0 : iInset + iRadius);
	iBeyondBottom = iTileTop + (bBottom ? iTile - 1 - iInset - iRadius : iTile - 1);
	iCurveTop = iTileTop + (bBottom ? iTile - iInset - iRadius : iInset);
	iCurveBottom = iTileTop + (bBottom ? iTile - 1 - iInset : iInset + iRadius - 1);

	pcDraw->DrawBox(iLeft, iBeyondTop, iRight, iBeyondBottom, true);
	pcDraw->DrawBox(iBeyondLeft, iCurveTop, iBeyondRight, iCurveBottom, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws one layer of a Jewel button's border on every tile of the strip.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::DrawLayer(CImageDraw* pcDraw, int iTile, int iInset, int iRadius, ARGB32 sColour)
{
	uint	i;

	pcDraw->SetColour(sColour);

	//The edges all have their outside along their top row.
	for (i = 0; i < 4; i++)
	{
		pcDraw->DrawBox(0, i * iTile + iInset, iTile - 1, i * iTile + iTile - 1, true);
	}

	DrawCorner(pcDraw, iTile, iTile * 4, false, false, iInset, iRadius);
	DrawCorner(pcDraw, iTile, iTile * 5, true, false, iInset, iRadius);
	DrawCorner(pcDraw, iTile, iTile * 6, true, true, iInset, iRadius);
	DrawCorner(pcDraw, iTile, iTile * 7, false, true, iInset, iRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// A strip of 8 x 8 tiles for a button from JetBrains' Jewel dark theme.
// From the outside in: a two pixel focus ring with corners six round,
// drawn only if bFocusRing, then a one pixel border with corners four
// round, then the face with corners three round.  The border is drawn
// filled and the face over it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CJewelImageGenerator::DrawStrip(bool bFocusRing, ARGB32 sFocusRing, ARGB32 sBorder, ARGB32 sFace, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;

	pImage = CreateClearImage(8, 64);

	cDraw.Init(&pImage);
	if (bFocusRing)
	{
		DrawLayer(&cDraw, 8, 0, 6, sFocusRing);
	}
	DrawLayer(&cDraw, 8, 2, 4, sBorder);
	DrawLayer(&cDraw, 8, 3, 3, sFace);
	cDraw.Kill();

	return CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder);
}


//////////////////////////////////////////////////////////////////////////
//
// The outlined button from JetBrains' Jewel dark theme.  The outside two
// pixels of every tile are its focus ring, empty except when selected.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButtonImages> CJewelImageGenerator::CreateButtonImages(CColourFormatHelper* pcFormat)
{
	ARGB32			sFace;
	ARGB32			sBlue;
	Ptr<CImage>		pNormal;
	Ptr<CImage>		pMouseOver;
	Ptr<CImage>		pSelected;
	Ptr<CImage>		pPushed;

	sFace = JEWEL_PANEL;
	sBlue = JEWEL_BLUE;
	pNormal = DrawStrip(false, 0, JEWEL_BORDER, sFace, pcFormat);
	pMouseOver = DrawStrip(false, 0, JEWEL_BORDER_HOVER, sFace, pcFormat);
	pSelected = DrawStrip(true, sBlue, sBlue, sFace, pcFormat);
	pPushed = DrawStrip(false, 0, JEWEL_BORDER_PUSHED, sFace, pcFormat);
	return OTMalloc<CButtonImages>(pNormal, pMouseOver, pSelected, pPushed, sFace);
}


//////////////////////////////////////////////////////////////////////////
//
// The default button from JetBrains' Jewel dark theme.  It is filled blue,
// lighter with the pointer over it and darker when pushed.  Selected it has
// a dark line between its face and its focus ring.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButtonImages> CJewelImageGenerator::CreateDefaultButtonImages(CColourFormatHelper* pcFormat)
{
	ARGB32			sDark;
	ARGB32			sBlue;
	ARGB32			sLightBlue;
	ARGB32			sDarkBlue;
	Ptr<CImage>		pNormal;
	Ptr<CImage>		pMouseOver;
	Ptr<CImage>		pSelected;
	Ptr<CImage>		pPushed;

	sDark = JEWEL_PANEL;
	sBlue = JEWEL_BLUE;
	sLightBlue = JEWEL_BLUE_HOVER;
	sDarkBlue = JEWEL_BLUE_PUSHED;
	pNormal = DrawStrip(false, 0, sBlue, sBlue, pcFormat);
	pMouseOver = DrawStrip(false, 0, sLightBlue, sLightBlue, pcFormat);
	pSelected = DrawStrip(true, sBlue, sDark, sBlue, pcFormat);
	pPushed = DrawStrip(false, 0, sDarkBlue, sDarkBlue, pcFormat);
	return OTMalloc<CButtonImages>(pNormal, pMouseOver, pSelected, pPushed, sBlue, sLightBlue, sBlue, sDarkBlue);
}


//////////////////////////////////////////////////////////////////////////
//
// The outlined button made small, for buttons crowded in with text.  Its
// border is at the tiles' edges, not in by the focus ring's two pixels, so
// selected it has a blue border instead.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButtonImages> CJewelImageGenerator::CreateSmallButtonImages(CColourFormatHelper* pcFormat)
{
	ARGB32			sFace;
	Ptr<CImage>		pNormal;
	Ptr<CImage>		pMouseOver;
	Ptr<CImage>		pSelected;
	Ptr<CImage>		pPushed;

	sFace = JEWEL_PANEL;
	pNormal = DrawSmallStrip(JEWEL_BORDER, sFace, pcFormat);
	pMouseOver = DrawSmallStrip(JEWEL_BORDER_HOVER, sFace, pcFormat);
	pSelected = DrawSmallStrip(JEWEL_BLUE, sFace, pcFormat);
	pPushed = DrawSmallStrip(JEWEL_BORDER_PUSHED, sFace, pcFormat);
	return OTMalloc<CButtonImages>(pNormal, pMouseOver, pSelected, pPushed, sFace);
}


//////////////////////////////////////////////////////////////////////////
//
// A strip of 4 x 4 tiles for a small button: a one pixel border with
// corners four round, as the outlined button's, around the face with
// corners three round.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CJewelImageGenerator::DrawSmallStrip(ARGB32 sBorder, ARGB32 sFace, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;

	pImage = CreateClearImage(4, 32);

	cDraw.Init(&pImage);
	DrawLayer(&cDraw, 4, 0, 4, sBorder);
	DrawLayer(&cDraw, 4, 1, 3, sFace);
	cDraw.Kill();

	return CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder);
}


//////////////////////////////////////////////////////////////////////////
//
// A strip of 7 x 7 tiles for a flat button, like the main menu and toolbar
// buttons of IntelliJ IDEA's new UI.  Filled, the tiles are a rectangle
// with corners four round, two pixels in from the outside so neighbouring
// buttons' blocks don't touch; otherwise they are empty.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CJewelImageGenerator::DrawFlatStrip(bool bFilled, ARGB32 sFill, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;

	pImage = CreateClearImage(7, 56);

	if (bFilled)
	{
		cDraw.Init(&pImage);
		DrawLayer(&cDraw, 7, 2, 4, sFill);
		cDraw.Kill();
	}

	return CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder);
}


//////////////////////////////////////////////////////////////////////////
//
// A small flat button: no border and no focus ring, only its face, which
// is the colour of what it sits on.  Under the pointer, and pushed, it is
// a block with rounded corners.  It looks the same with focus as without.
// The border is only seven pixels, two of them empty, so with a little
// padding it is not much bigger than its caption.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButtonImages> CJewelImageGenerator::CreateFlatButtonImages(ARGB32 sBackground, ARGB32 sHover, ARGB32 sPushed, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pNormal;
	Ptr<CImage>		pHover;
	Ptr<CImage>		pPushed;

	pNormal = DrawFlatStrip(false, 0, pcFormat);
	pHover = DrawFlatStrip(true, sHover, pcFormat);
	pPushed = DrawFlatStrip(true, sPushed, pcFormat);
	return OTMalloc<CButtonImages>(pNormal, pHover, pNormal, pPushed, sBackground, sHover, sBackground, sPushed);
}


//////////////////////////////////////////////////////////////////////////
//
// Two one pixel lines, from sStart to sPoint and on to sEnd, on nothing.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateChevronCel(int32 iWidth, int32 iHeight, SInt32Vec2 sStart, SInt32Vec2 sPoint, SInt32Vec2 sEnd, ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;

	pImage = CreateClearImage(iWidth, iHeight);

	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawLine(sStart.x, sStart.y, sPoint.x, sPoint.y);
	cDraw.DrawLine(sPoint.x, sPoint.y, sEnd.x, sEnd.y);
	cDraw.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// The chevron on a menu item that opens another menu.  Two one pixel
// lines meet at a point on the right, with nothing around them.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateChevron(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return CreateChevronCel(8, 9, SInt32Vec2(2, 1), SInt32Vec2(5, 4), SInt32Vec2(2, 7), sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// The chevron of a combo box, 9 x 8.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CreateChevron's call with another chevron's size and points.
Ptr<CImageCel> CJewelImageGenerator::CreateDownChevron(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return CreateChevronCel(9, 8, SInt32Vec2(1, 2), SInt32Vec2(4, 5), SInt32Vec2(7, 2), sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A chevron's two strokes added to a path, for a 16 x 16 cel: its ends
// fAlong across the cel (or down it, bDown) and its point fPoint further
// on, which is back if it is negative.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::AddChevron(CVectorPath* pcPath, float64 fAlong, float64 fPoint, bool bDown)
{
	SFloat64Vec2	asChevron[3];

	if (bDown)
	{
		asChevron[0].Init(4.0, fAlong);
		asChevron[1].Init(8.0, fAlong + fPoint);
		asChevron[2].Init(12.0, fAlong);
	}
	else
	{
		asChevron[0].Init(fAlong, 4.0);
		asChevron[1].Init(fAlong + fPoint, 8.0);
		asChevron[2].Init(fAlong, 12.0);
	}
	AddVectorPolylineStroke(pcPath, asChevron, 3, false, 1.25 / 2, VC_Round, VJ_Round);
}


//////////////////////////////////////////////////////////////////////////
//
// A merge view's buttons that take every change from a side, as
// IntelliJ IDEA's merge tool's: two chevrons pointing right for those from
// the left, two pointing left for those from the right, and one of each,
// pointing at each other, for those from both.  16 x 16, anti-aliased
// strokes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateMergeChevrons(ARGB32 sColour, bool bFromLeft, bool bFromRight, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;

	cPath.Init();
	if (bFromLeft && bFromRight)
	{
		AddChevron(&cPath, 3.0, 3.5, false);
		AddChevron(&cPath, 13.0, -3.5, false);
	}
	else if (bFromLeft)
	{
		AddChevron(&cPath, 4.0, 3.5, false);
		AddChevron(&cPath, 8.5, 3.5, false);
	}
	else
	{
		AddChevron(&cPath, 7.5, -3.5, false);
		AddChevron(&cPath, 12.0, -3.5, false);
	}
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// A merge view's Resolve Simple Conflicts, IntelliJ IDEA's magic wand: a
// wand from the bottom left with three sparks about its tip.  16 x 16,
// anti-aliased strokes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateWand(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;
	SFloat64Vec2	asStroke[2];
	int				i;

	cPath.Init();
	for (i = 0; i < NUM_WAND_STROKES; i++)
	{
		asStroke[0].Init(gaafWandStrokes[i][0], gaafWandStrokes[i][1]);
		asStroke[1].Init(gaafWandStrokes[i][2], gaafWandStrokes[i][3]);
		AddVectorPolylineStroke(&cPath, asStroke, 2, false, (i == 0) ? 1.5 / 2 : 1.25 / 2, VC_Round, VJ_Round);
	}
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ IDEA's more button, on a toolbar whose commands don't all fit:
// two chevrons side by side pointing right (or down, bDown, on a vertical
// toolbar) in a 16 x 16 cel, anti-aliased strokes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateDoubleChevron(ARGB32 sColour, bool bDown, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;

	cPath.Init();
	AddChevron(&cPath, 4.0, 3.5, bDown);
	AddChevron(&cPath, 8.5, 3.5, bDown);
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// The tick of a menu item that is on: the check box's tick (DrawCheckBox)
// moved onto a 16 x 16 cel, so it matches the ticked box.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateTick(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	SFloat64Vec2	asTick[3];

	pImage = CreateClearImage(16, 16);

	asTick[0].Init(4.0, 8.0);
	asTick[1].Init(6.5, 10.5);
	asTick[2].Init(12.0, 5.0);
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPolyline(asTick, 3, false, 1.75, VC_Round, VJ_Round);
	cDraw.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ IDEA's previous and next difference arrows: a stem down the
// middle of a 16 x 16 cel with a head at the top (bUp) or the bottom,
// anti-aliased strokes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateArrow(ARGB32 sColour, bool bUp, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;
	CVectorPath			cPath;
	SFloat64Vec2		asStem[2];
	SFloat64Vec2		asHead[3];
	float64				fTip;
	float64				fBase;
	float64				fHead;

	pImage = CreateClearImage(16, 16);

	//The stem and the head one path, so the tip is blended once.
	fTip = bUp ? 3.0 : 13.0;
	fBase = bUp ? 13.0 : 3.0;
	fHead = bUp ? 7.5 : 8.5;
	asStem[0].Init(8, fBase);
	asStem[1].Init(8, fTip);
	asHead[0].Init(3.5, fHead);
	asHead[1].Init(8, fTip);
	asHead[2].Init(12.5, fHead);
	cPath.Init();
	AddVectorPolylineStroke(&cPath, asStem, 2, false, 1.25 / 2, VC_Round, VJ_Round);
	AddVectorPolylineStroke(&cPath, asHead, 3, false, 1.25 / 2, VC_Round, VJ_Round);
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// CreateArrow's arrow on its side: a stem across the middle of a 16 x 16
// cel with a head at the left.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateBackArrow(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	CVectorPath			cPath;
	Ptr<CImageCel>		pCel;
	SFloat64Vec2		asStem[2];
	SFloat64Vec2		asHead[3];

	asStem[0].Init(13, 8);
	asStem[1].Init(3, 8);
	asHead[0].Init(7.5, 3.5);
	asHead[1].Init(3, 8);
	asHead[2].Init(7.5, 12.5);
	cPath.Init();
	AddVectorPolylineStroke(&cPath, asStem, 2, false, 1.25 / 2, VC_Round, VJ_Round);
	AddVectorPolylineStroke(&cPath, asHead, 3, false, 1.25 / 2, VC_Round, VJ_Round);
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// A tab's close cross, two anti-aliased strokes 8 pixels across in the
// middle of a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateCross(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;
	CVectorPath			cPath;
	SFloat64Vec2		sStart;
	SFloat64Vec2		sEnd;

	pImage = CreateClearImage(16, 16);

	//Both strokes one path, so the middle is blended once.
	cPath.Init();
	sStart.Init(4.5, 4.5);
	sEnd.Init(11.5, 11.5);
	AddVectorStroke(&cPath, &sStart, &sEnd, 1.25 / 2);
	sStart.Init(11.5, 4.5);
	sEnd.Init(4.5, 11.5);
	AddVectorStroke(&cPath, &sStart, &sEnd, 1.25 / 2);
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// An input icon in the style of the New UI's outlined icons: a keyboard
// with a one pixel border, corners two round, around two rows of five
// keys and a space bar, in the middle of a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateKeyboard(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;
	CVectorPath			cPath;
	uint				x;

	pImage = CreateClearImage(16, 16);

	cPath.Init();
	AddBorder(&cPath, 1, 3, 16, 14, 2);

	cPath.BeginPart(true);
	for (x = 4; x <= 12; x += 2)
	{
		AddRectangle(&cPath, x, 6, x + 1, 7);
		AddRectangle(&cPath, x, 8, x + 1, 9);
	}
	AddRectangle(&cPath, 6, 10, 11, 11);

	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A folder in the style of the New UI's outlined icons: a tab on the left
// of its top edge, in a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateFolder(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return DrawOutline(gafFolder, 6, NULL, 0, sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A page in the style of the New UI's outlined icons, its top right
// corner folded over, in a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateFile(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return DrawOutline(gafPage, 5, gafPageFold, 3, sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A house in the style of the New UI's outlined icons, a pitched roof over
// its walls and a door, in a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateHome(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return DrawOutline(gafHouse, 5, gafHouseDoor, 4, sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// CreateFolder's folder, open at the bottom right where a plus is, in a
// 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateNewFolder(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;

	cPath.Init();
	cPath.BeginPart(true);
	AddStrokes(&cPath, gafOpenFolder, 7, false);
	AddStrokes(&cPath, gafPlus, 2, false);
	AddStrokes(&cPath, &gafPlus[4], 2, false);
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// A monitor in the style of the New UI's outlined icons, on a stand, in a
// 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateDesktop(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	return DrawOutline(gafScreen, 4, gafStand, 4, sColour, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// Two arcs of a circle, each with its head where it goes on clockwise:
// the New UI's refresh, in a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateRefresh(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;
	SFloat64Vec2	sTip;
	SFloat64Vec2	sBarb;
	float64			afEnds[2];
	float64			fAngle;
	float64			fCos;
	float64			fSin;
	size			i;
	int				iSide;

	afEnds[0] = 330.0;
	afEnds[1] = 150.0;
	cPath.Init();
	cPath.BeginPart(true);
	AddArc(&cPath, 8.0, 8.0, 5.5, 5.5, 200.0, afEnds[0]);
	AddArc(&cPath, 8.0, 8.0, 5.5, 5.5, 20.0, afEnds[1]);
	for (i = 0; i < 2; i++)
	{
		//The head points along the circle, clockwise: its barbs go back along it, one in and one out.
		fAngle = afEnds[i] * 3.14159265358979 / 180.0;
		fCos = cos(fAngle);
		fSin = sin(fAngle);
		sTip.Init(8.0 + 5.5 * fCos, 8.0 + 5.5 * fSin);
		for (iSide = -1; iSide <= 1; iSide += 2)
		{
			sBarb.Init(sTip.x + 2.5 * fSin + 2.5 * fCos * iSide, sTip.y - 2.5 * fCos + 2.5 * fSin * iSide);
			AddVectorStroke(&cPath, &sTip, &sBarb, 0.5);
		}
	}
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// An eye in the style of the New UI's outlined icons, its lids two arcs
// meeting at its corners and its pupil a circle, in a 16 x 16 cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateEye(ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImageCel>	pCel;
	CVectorPath		cPath;

	cPath.Init();
	cPath.BeginPart(true);
	AddArc(&cPath, 8.0, 12.0, 8.0, 7.5, 210.0, 330.0);
	AddArc(&cPath, 8.0, 4.0, 8.0, 7.5, 30.0, 150.0);
	AddArc(&cPath, 8.0, 8.0, 2.0, 2.0, 0.0, 360.0);
	pCel = DrawPath(&cPath, sColour, pcFormat);
	cPath.Kill();
	return pCel;
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel wide strokes along an ellipse's arc from fFrom to fTo degrees,
// clockwise as the screen has it, y down: 0 is to the right and 90 below.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::AddArc(CVectorPath* pcPath, float64 fCentreX, float64 fCentreY, float64 fRadiusX, float64 fRadiusY, float64 fFrom, float64 fTo)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	float64			fAngle;
	int				iSteps;
	int				i;

	iSteps = (int)((fTo - fFrom) / 10.0) + 1;
	fAngle = fFrom * 3.14159265358979 / 180.0;
	sStart.Init(fCentreX + fRadiusX * cos(fAngle), fCentreY + fRadiusY * sin(fAngle));
	for (i = 1; i <= iSteps; i++)
	{
		fAngle = (fFrom + (fTo - fFrom) * i / iSteps) * 3.14159265358979 / 180.0;
		sEnd.Init(fCentreX + fRadiusX * cos(fAngle), fCentreY + fRadiusY * sin(fAngle));
		AddVectorStroke(pcPath, &sStart, &sEnd, 0.5);
		sStart = sEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A 16 x 16 cel of pcPath filled with sColour.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::DrawPath(CVectorPath* pcPath, ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>	pImage;
	CImageDraw	cDraw;

	pImage = CreateClearImage(16, 16);
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(pcPath);
	cDraw.Kill();
	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a one pixel stroke from each point (its x, then its y) to the next, and
// from the last to the first if bClosed.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::AddStrokes(CVectorPath* pcPath, const float64* afPoints, size uiNumPoints, bool bClosed)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	size			uiEnd;
	size			i;

	for (i = 1; i < uiNumPoints + (bClosed ? 1 : 0); i++)
	{
		uiEnd = i % uiNumPoints;
		sStart.Init(afPoints[(i - 1) * 2], afPoints[(i - 1) * 2 + 1]);
		sEnd.Init(afPoints[uiEnd * 2], afPoints[uiEnd * 2 + 1]);
		AddVectorStroke(pcPath, &sStart, &sEnd, 0.5);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a filled rectangle.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::AddRectangle(CVectorPath* pcPath, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom)
{
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;

	sMinimum.Init(fLeft, fTop);
	sMaximum.Init(fRight, fBottom);
	AddVectorRectangle(pcPath, &sMinimum, &sMaximum);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a rectangle's one pixel border, its corners fRadius round: the outside, then
// the inside, taken out.
//
//////////////////////////////////////////////////////////////////////////
void CJewelImageGenerator::AddBorder(CVectorPath* pcPath, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fRadius)
{
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;

	pcPath->BeginPart(true);
	sMinimum.Init(fLeft, fTop);
	sMaximum.Init(fRight, fBottom);
	AddVectorRoundedRectangle(pcPath, &sMinimum, &sMaximum, fRadius);

	pcPath->BeginPart(false);
	sMinimum.Init(fLeft + 1, fTop + 1);
	sMaximum.Init(fRight - 1, fBottom - 1);
	AddVectorRoundedRectangle(pcPath, &sMinimum, &sMaximum, fRadius - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A 16 x 16 cel of one pixel wide strokes around the closed shape
// asPoints, and along the open line asExtra (which can be NULL).  Points
// on pixel centres keep straight edges sharp.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::DrawOutline(const float64* afPoints, size uiNumPoints, const float64* afExtra, size uiNumExtra, ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;
	CVectorPath			cPath;

	pImage = CreateClearImage(16, 16);

	cPath.Init();
	cPath.BeginPart(true);
	AddStrokes(&cPath, afPoints, uiNumPoints, true);
	AddStrokes(&cPath, afExtra, uiNumExtra, false);

	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A 20 x 20 check box from JetBrains' Jewel dark theme: a focus ring,
// drawn only if bFocusRing, and a dark line inside it around a 16 x 16 box
// with corners three round.  An empty box is a grey border, the outlined
// button's, around the dark face; a ticked box is blue with a white tick.
// Both are lighter with the pointer over them.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::DrawCheckBox(bool bTicked, bool bFocusRing, bool bMouseOver, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>			pImage;
	CImageDraw			cDraw;
	SFloat64Vec2		asTick[3];

	pImage = CreateClearImage(20, 20);

	cDraw.Init(&pImage);
	if (bFocusRing)
	{
		cDraw.SetColour(JEWEL_BLUE);
		cDraw.DrawRoundedRectangle(0, 0, 20, 20, 5);

		//A dark line keeps the ring apart from a ticked box.
		cDraw.SetColour(JEWEL_PANEL);
		cDraw.DrawRoundedRectangle(1.5, 1.5, 18.5, 18.5, 3.5);
	}

	if (bTicked)
	{
		cDraw.SetColour(bMouseOver ? JEWEL_BLUE_HOVER : JEWEL_BLUE);
		cDraw.DrawRoundedRectangle(2, 2, 18, 18, 3);
		asTick[0].Init(6.0, 10.0);
		asTick[1].Init(8.5, 12.5);
		asTick[2].Init(14.0, 7.0);
		cDraw.SetColour(JEWEL_WHITE);
		cDraw.DrawPolyline(asTick, 3, false, 1.75, VC_Round, VJ_Round);
	}
	else
	{
		cDraw.SetColour(bMouseOver ? JEWEL_BORDER_HOVER : JEWEL_BORDER);
		cDraw.DrawRoundedRectangle(2, 2, 18, 18, 3);
		cDraw.SetColour(JEWEL_PANEL);
		cDraw.DrawRoundedRectangle(3, 3, 17, 17, 2);
	}
	cDraw.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A ticked box with a white dash in place of its tick, as Jewel's
// indeterminate one: some of what it stands for is ticked.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::DrawPartlyTickedBox(CColourFormatHelper* pcFormat)
{
	Ptr<CImage>	pImage;
	CImageDraw	cDraw;

	pImage = CreateClearImage(20, 20);
	cDraw.Init(&pImage);
	cDraw.SetColour(JEWEL_BLUE);
	cDraw.DrawRoundedRectangle(2, 2, 18, 18, 3);
	cDraw.SetColour(JEWEL_WHITE);
	cDraw.DrawRoundedRectangle(6, 9, 14, 11, 1);
	cDraw.Kill();
	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A box for each ECheckBoxState, ticked and not, and one partly ticked.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCheckBoxImages> CJewelImageGenerator::CreateCheckBoxImages(CColourFormatHelper* pcFormat)
{
	Ptr<CCheckBoxImages>	pImages;
	uint					i;
	bool					bTicked;

	pImages = OTMalloc<CCheckBoxImages>();
	for (i = 0; i < 2; i++)
	{
		bTicked = i == 1;
		pImages->SetCel(bTicked, CBS_Normal, DrawCheckBox(bTicked, false, false, pcFormat));
		pImages->SetCel(bTicked, CBS_MouseOver, DrawCheckBox(bTicked, false, true, pcFormat));
		pImages->SetCel(bTicked, CBS_Focussed, DrawCheckBox(bTicked, true, false, pcFormat));
		pImages->SetCel(bTicked, CBS_FocussedMouseOver, DrawCheckBox(bTicked, true, true, pcFormat));
	}
	pImages->SetPartlyTickedCel(DrawPartlyTickedBox(pcFormat));
	return pImages;
}


//////////////////////////////////////////////////////////////////////////
//
// Visual Studio's push pin on a tool window's title bar: upright, its
// needle down, while the window is docked, and on its side, the needle to
// the left, while it auto hides.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreatePin(ARGB32 sColour, bool bPinned, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	size			i;
	float64			x0;
	float64			y0;
	float64			x1;
	float64			y1;

	pImage = CreateClearImage(16, 16);

	//Every stroke one path, so where they meet they are blended once.
	cPath.Init();
	for (i = 0; i < NUM_PIN_STROKES; i++)
	{
		x0 = gaafPinStrokes[i][0];
		y0 = gaafPinStrokes[i][1];
		x1 = gaafPinStrokes[i][2];
		y1 = gaafPinStrokes[i][3];
		if (!bPinned)
		{
			//Turned a quarter clockwise about the middle: down becomes left.
			sStart.Init(16.0 - y0, x0);
			sEnd.Init(16.0 - y1, x1);
		}
		else
		{
			sStart.Init(x0, y0);
			sEnd.Init(x1, y1);
		}
		AddVectorStroke(&cPath, &sStart, &sEnd, 0.5);
	}
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A padlock in the style of the New UI's outlined icons: a body with a
// one pixel border, corners round, and a keyhole, under a one pixel
// shackle.  Locked, both of the shackle's legs go into the body;
// unlocked, it is raised and only its left leg does, so it shows open on
// the right.  The shackle's parts and the body only meet edge to edge, so
// none is blended twice.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CJewelImageGenerator::CreateLock(ARGB32 sColour, bool bLocked, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	float64			fTop;

	pImage = CreateClearImage(16, 16);

	cPath.Init();
	AddBorder(&cPath, 3, 7, 13, 14, 1.5);
	cPath.BeginPart(true);
	AddRectangle(&cPath, 7, 10, 9, 11);

	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawPath(&cPath);

	//The shackle: the top half of a ring and its legs down to the body.
	fTop = bLocked ? 5.0 : 3.0;
	cDraw.DrawRing(8, fTop, 3, 2, 0, 180);
	cDraw.DrawRectangle(5, fTop, 6, 7);
	if (bLocked)
	{
		cDraw.DrawRectangle(10, fTop, 11, 7);
	}
	cDraw.Kill();
	cPath.Kill();

	return FinishCel(pImage, pcFormat);
}

