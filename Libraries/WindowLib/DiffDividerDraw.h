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
#ifndef __DIFF_DIVIDER_DRAW_H__
#define __DIFF_DIVIDER_DRAW_H__
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/VectorPath.h"
#include "CelCanvasDraw.h"


//A changed block's shape on the divider: where its lines are on the left (at the divider's left edge) and on the right
//(at its right edge), in pixels down from the divider's top.  A side with no lines has its top equal to its bottom.
struct SDiffDividerShape
{
	float64	fLeftTop;
	float64	fLeftBottom;
	float64	fRightTop;
	float64	fRightBottom;
	ARGB32	sFill;
	ARGB32	sOutline;
	bool	bDotted;  //Not filled: its top and bottom edges are dotted lines in sOutline.
};


typedef CArrayTemplate<SDiffDividerShape>	CArrayDiffDividerShape;


#define DIFF_DIVIDER_OUTLINE	1.0		//Pixels of outline above and below a shape.
#define DIFF_DIVIDER_DASH		2.0		//Pixels along a dotted edge of each dash, and of the gap after it.
#define DIFF_DIVIDER_DASH_STEPS	32		//Straight pieces a dotted edge's curve is walked in.


//What a mark on the divider is drawn as.
enum EDiffDividerMark : uint8
{
	DDM_ChevronRight,	//Take what is on the left into what is on the right.
	DDM_ChevronLeft,
	DDM_Cross			//Leave it.
};


//A mark on the divider, beside a shape: a small chevron or cross with its centre at fX, fY, in pixels from the
//divider's top left, that can be pressed (FindMarkAt).  uiData is whatever set it wants back for a press: which change
//the mark is for, say.
struct SDiffDividerMark
{
	float64				fX;
	float64				fY;
	lsize				uiData;
	ARGB32				sColour;
	EDiffDividerMark	eMark;

	void	Init(float64 fX, float64 fY, EDiffDividerMark eMark, lsize uiData, ARGB32 sColour);
};

typedef CArrayTemplate<SDiffDividerMark>	CArrayDiffDividerMark;

#define DIFF_DIVIDER_MARK_SIZE		4.0		//Pixels from a mark's centre to the ends of its strokes.
#define DIFF_DIVIDER_MARK_STROKE	0.75	//Half the width of a mark's strokes.
#define DIFF_DIVIDER_MARK_REACH		8		//A press this many pixels or fewer from a mark's centre, across and down, is on it.


//Draws the strip between a diff view's two sides, as IntelliJ IDEA does: on its background each changed block is a
//shape from its lines on the left to its lines on the right, the top and bottom edges curves (cubic Beziers flat at
//both ends), filled and outlined above and below, or (bDotted) not filled and the two edges dotted, as its merge tool
//draws a change that has been resolved.  A side with no lines pinches the shape to a point there.  Shapes are
//set whenever the sides scroll or are laid out (SetShapes); they are painted into a cel the size of the canvas
//(CCelCanvasDraw), again only when the shapes or the size change.
//
//Marks are drawn over the shapes (SetMarks): chevrons and crosses, as IntelliJ IDEA's merge tool has beside each change
//to take it or leave it.  The draw only paints them and says which a point is on (FindMarkAt); what owns the divider's
//canvas takes its presses.
class CDiffDividerDraw : public CCelCanvasDraw
{
CONSTRUCTABLE(CDiffDividerDraw);
DESTRUCTABLE(CDiffDividerDraw);
protected:
	ARGB32					msBackground;
	CArrayDiffDividerShape	masShapes;
	CArrayDiffDividerMark	masMarks;

public:
	void				Init(ARGB32 sBackground);
	void				Class(void) override;
	void				Free(void) override;


	bool				SetShapes(CArrayDiffDividerShape* pasShapes);
	size				NumShapes(void) const;
	SDiffDividerShape*	GetShape(size uiIndex);
	bool				SetMarks(CArrayDiffDividerMark* pasMarks);
	size				NumMarks(void) const;
	SDiffDividerMark*	GetMark(size uiIndex);
	SDiffDividerMark*	FindMarkAt(int32 x, int32 y);

protected:
	void				Paint(CImageDraw* pcDraw, SInt32Vec2 sSize) override;
	void				MakeShapePath(CVectorPath* pcPath, SDiffDividerShape* psShape, float64 fWidth, float64 fGrow);
	void				AddDottedEdge(CVectorPath* pcPath, float64 fLeftY, float64 fRightY, float64 fWidth);
	void				AddMarkStrokes(CVectorPath* pcPath, SDiffDividerMark* psMark);
};


#endif // __DIFF_DIVIDER_DRAW_H__

