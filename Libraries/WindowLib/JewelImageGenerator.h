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
#ifndef __JEWEL_IMAGE_GENERATOR_H__
#define __JEWEL_IMAGE_GENERATOR_H__
#include "BaseLib/Float64Vec2.h"
#include "SupportLib/ColourFormat.h"
#include "ButtonImages.h"
#include "CheckBoxImages.h"


class CImageDraw;
class CVectorPath;

//Draws the button images of JetBrains' Jewel dark theme with CImageDraw rather than loading them.  Each state's border
//is a strip of 8 x 8 tiles laid out as CButtonImages expects, or 7 x 7 tiles for a flat button.  From the outside in each tile has a two pixel focus
//ring (empty except when selected), a one pixel border and then the face, with corners six, four and three round.
class CJewelImageGenerator
{
public:
	static Ptr<CButtonImages>	CreateButtonImages(CColourFormatHelper* pcFormat);  //The outlined button.
	static Ptr<CButtonImages>	CreateDefaultButtonImages(CColourFormatHelper* pcFormat);  //The blue filled default button.
	static Ptr<CButtonImages>	CreateSmallButtonImages(CColourFormatHelper* pcFormat);  //The outlined button on small tiles, without a focus ring.
	static Ptr<CButtonImages>	CreateFlatButtonImages(ARGB32 sBackground, ARGB32 sHover, ARGB32 sPushed, CColourFormatHelper* pcFormat);  //No border, a small rounded block under the pointer.
	static Ptr<CImageCel>		CreateChevron(ARGB32 sColour, CColourFormatHelper* pcFormat);  //Points right, 8 x 9.
	static Ptr<CImageCel>		CreateDownChevron(ARGB32 sColour, CColourFormatHelper* pcFormat);  //Points down, 9 x 8.
	static Ptr<CImageCel>		CreateCross(ARGB32 sColour, CColourFormatHelper* pcFormat);  //A close cross, 16 x 16.
	static Ptr<CImageCel>		CreateArrow(ARGB32 sColour, bool bUp, CColourFormatHelper* pcFormat);  //An up or down arrow, 16 x 16.
	static Ptr<CImageCel>		CreateBackArrow(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An arrow to the left, 16 x 16.
	static Ptr<CImageCel>		CreateDoubleChevron(ARGB32 sColour, bool bDown, CColourFormatHelper* pcFormat);  //Two chevrons pointing right or down, 16 x 16.
	static Ptr<CImageCel>		CreateMergeChevrons(ARGB32 sColour, bool bFromLeft, bool bFromRight, CColourFormatHelper* pcFormat);  //Chevrons pointing inwards from the left, the right or both, 16 x 16.
	static Ptr<CImageCel>		CreateWand(ARGB32 sColour, CColourFormatHelper* pcFormat);  //A wand with sparks at its tip, 16 x 16.
	static Ptr<CImageCel>		CreateTick(ARGB32 sColour, CColourFormatHelper* pcFormat);  //The check box's tick, 16 x 16.
	static Ptr<CImageCel>		CreateKeyboard(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined keyboard, 16 x 16.
	static Ptr<CImageCel>		CreateFolder(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined folder, 16 x 16.
	static Ptr<CImageCel>		CreateFile(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined page, 16 x 16.
	static Ptr<CImageCel>		CreateHome(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined house, 16 x 16.
	static Ptr<CImageCel>		CreateNewFolder(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined folder with a plus, 16 x 16.
	static Ptr<CImageCel>		CreateDesktop(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined monitor on a stand, 16 x 16.
	static Ptr<CImageCel>		CreateRefresh(ARGB32 sColour, CColourFormatHelper* pcFormat);  //Two curved arrows chasing round, 16 x 16.
	static Ptr<CImageCel>		CreateEye(ARGB32 sColour, CColourFormatHelper* pcFormat);  //An outlined eye, 16 x 16.
	static Ptr<CImageCel>		CreatePin(ARGB32 sColour, bool bPinned, CColourFormatHelper* pcFormat);  //A push pin, upright when pinned, on its side when not, 16 x 16.
	static Ptr<CImageCel>		CreateLock(ARGB32 sColour, bool bLocked, CColourFormatHelper* pcFormat);  //An outlined padlock, its shackle closed when locked, raised and open on the right when not, 16 x 16.
	static Ptr<CCheckBoxImages>	CreateCheckBoxImages(CColourFormatHelper* pcFormat);  //Each box is 20 x 20.

	static Ptr<CImage>			CreateClearImage(int32 iWidth, int32 iHeight);  //Straight (not premultiplied) opacity, like one read from a PNG; starts clear.

protected:
	static Ptr<CImageCel>		CreateChevronCel(int32 iWidth, int32 iHeight, SInt32Vec2 sStart, SInt32Vec2 sPoint, SInt32Vec2 sEnd, ARGB32 sColour, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>		FinishCel(Ptr<CImage> pImage, CColourFormatHelper* pcFormat);
	static void					AddChevron(CVectorPath* pcPath, float64 fAlong, float64 fPoint, bool bDown);
	static Ptr<CImage>			DrawStrip(bool bFocusRing, ARGB32 sFocusRing, ARGB32 sBorder, ARGB32 sFace, CColourFormatHelper* pcFormat);
	static Ptr<CImage>			DrawSmallStrip(ARGB32 sBorder, ARGB32 sFace, CColourFormatHelper* pcFormat);
	static Ptr<CImage>			DrawFlatStrip(bool bFilled, ARGB32 sFill, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>		DrawCheckBox(bool bTicked, bool bFocusRing, bool bMouseOver, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>		DrawPartlyTickedBox(CColourFormatHelper* pcFormat);
	static void					AddArc(CVectorPath* pcPath, float64 fCentreX, float64 fCentreY, float64 fRadiusX, float64 fRadiusY, float64 fFrom, float64 fTo);
	static void					AddStrokes(CVectorPath* pcPath, const float64* afPoints, size uiNumPoints, bool bClosed);
	static void					AddRectangle(CVectorPath* pcPath, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom);
	static void					AddBorder(CVectorPath* pcPath, float64 fLeft, float64 fTop, float64 fRight, float64 fBottom, float64 fRadius);
	static Ptr<CImageCel>		DrawPath(CVectorPath* pcPath, ARGB32 sColour, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>		DrawOutline(const float64* afPoints, size uiNumPoints, const float64* afExtra, size uiNumExtra, ARGB32 sColour, CColourFormatHelper* pcFormat);
	static void					DrawLayer(CImageDraw* pcDraw, int iTile, int iInset, int iRadius, ARGB32 sColour);
	static void					DrawCorner(CImageDraw* pcDraw, int iTile, int iTileTop, bool bRight, bool bBottom, int iInset, int iRadius);
};


#endif // __JEWEL_IMAGE_GENERATOR_H__

