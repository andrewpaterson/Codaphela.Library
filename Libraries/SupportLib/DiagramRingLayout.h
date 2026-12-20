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
#ifndef __DIAGRAM_RING_LAYOUT_H__
#define __DIAGRAM_RING_LAYOUT_H__
#include "BaseLib/ArrayInt.h"
#include "Diagram.h"
#include "DiagramFonts.h"


#define DIAGRAM_RING_GAP			280		//Between the rings: ring 1 clear of the centre by half of it, ring 2 of ring 1 by a third.
#define DIAGRAM_RING_BOX_GAP		56		//The least space between two boxes on a ring.
#define DIAGRAM_RING_LABEL_GAP		32		//The least space round a line's label.
#define DIAGRAM_RING_LINE_CLEAR		16		//The least space between a ring 2 line and a box it passes.
#define DIAGRAM_RING_START			320		//Ring 1's first radius across, tried bigger by DIAGRAM_RING_GROW until all fit.
#define DIAGRAM_RING_GROW			16
#define DIAGRAM_RING_RATIO			0.6		//An ellipse's height to its width: names are wider than tall.
#define DIAGRAM_RING2_STEP			48		//How far a ring 2 box may move away from its ring 1 box at a time,
#define DIAGRAM_RING2_STEPS			50		//this many times,
#define DIAGRAM_RING2_TURN			0.04	//and the radians it may turn at a time from facing away from the centre,
#define DIAGRAM_RING2_MOST_TURN		100.0	//up to this many degrees: it stays on its ring 1 box's outer side.
#define DIAGRAM_RING2_TRIES			8		//Ring 2's orders tried, those crossing first.


//A rectangle by its middle and size: a box's or a label's.
struct SDiagramRingRect
{
	float64		x;
	float64		y;
	float64		fWidth;
	float64		fHeight;
};


//A box of a ring diagram as the layout places it: its middle and size, the line joining it inwards, and for ring 2
//the ring 1 box that line is from.
struct SDiagramRingBox
{
	size				uiBox;
	size				uiLine;			//To the centre, or to its ring 1 box; the centre has none (MAX_SIZE).
	size				uiVia;			//Ring 2: its ring 1 box, by its place in the layout's boxes.
	SDiagramRingRect	sRect;
	float64				fSpot;			//Ring 1: how far along its line from the centre its label is.
	float64				fLabelWidth;	//Ring 1: its line's label's size; 0 if it has none.
	float64				fLabelHeight;
};


//A line drawn, from end to end.
struct SDiagramRingSegment
{
	float64		x1;
	float64		y1;
	float64		x2;
	float64		y2;
};


//Where a ring 2 box may go from its ring 1 box: how far, how far turned from facing away from the centre.
struct SDiagramRingSpot
{
	float64		fDistance;
	float64		fTurn;
	float64		fCost;
	int			iOrder;
};


typedef CArrayTemplate<SDiagramRingBox>		CArrayDiagramRingBoxes;
typedef CArrayTemplate<SDiagramRingRect>	CArrayDiagramRingRects;
//Large: its 4,350 spots are 139,200 bytes, more than an array counted in size holds on the W65C816.
typedef CArrayLargeTemplate<SDiagramRingSpot>	CArrayDiagramRingSpots;
typedef CArrayTemplate<SDiagramRingSegment>	CArrayDiagramRingSegments;


//Design page: Docs/libraries/supportlib/diagrams.md
//Lays a diagram out in rings (the class explorer's and the class pages' diagrams): the centre
//box (uiRing 0) in the middle, ring 1 on an ellipse round it, packed by box size and spread evenly, and each ring 1
//line's label sliding along it, from six tenths of the way out, nearer and further in turn, until clear of the boxes
//and the other labels; only if none is free does the ring grow.  Each ring 2 box goes round the ring 1 box its line
//is from, on its outer side, at the nearest spot overlapping no box or label, covering no line and with its own line
//crossing none: the least crossing spot if none is clear, and the order tried again with those crossing first.
//The key, if the diagram has one, goes under it.  The rules are HCP65-IDE's prototype's, reports/Class explorer
//measurements/radial.py, settled by the user class by class.
class CDiagramRingLayout
{
protected:
	CDiagram*				mpcDiagram;
	CDiagramFonts*			mpcFonts;
	CArrayDiagramRingBoxes	masBoxes;		//The centre, ring 1 and ring 2, each in the diagram's order.
	size					muiRing1;		//Ring 1 is from 1 to muiRing1; ring 2 after it.
	CArrayDiagramRingRects	masLabels;		//Ring 1's lines' labels, placed.
	CArrayDiagramRingSpots	masSpots;		//Where a ring 2 box may go, the nearest first.
	size					muiCrossing;	//Ring 2 lines crossing a box, a label or a line: no spot was clear.

public:
	void			Init(void);
	void			Kill(void);

	bool			Layout(CDiagram* pcDiagram, CDiagramFonts* pcFonts);
	//noinspection UnusedLibraryFunction: TestSupportLib's ring tests hold the layout to the prototype's crossings with it.
	size			NumCrossing(void) const;

	static bool		Crosses(const SDiagramRingSegment* psLine, const SDiagramRingRect* psRect, float64 fMargin);
	static bool		LinesCross(SDiagramRingSegment* psFirst, SDiagramRingSegment* psSecond);

protected:
	bool			Gather(void);
	bool			PlaceRing1(float64 fRadius);
	bool			PlaceLabels(void);
	void			LabelRect(SDiagramRingBox* psBox, float64 fSpot, SDiagramRingRect* psRect);
	void			MakeSpots(void);
	void			PlaceRing2(void);
	size			PlaceRing2Order(CArrayInt* paiOrder, CArrayInt* paiCrossed);
	int				CountCrossings(SDiagramRingBox* psBox, CArrayInt* paiPlaced, CArrayDiagramRingSegments* pasDrawn);
	void			Edge(SDiagramRingBox* psBox, float64 fToX, float64 fToY, float64* pfX, float64* pfY);
	void			LineOf(SDiagramRingBox* psFrom, SDiagramRingBox* psTo, SDiagramRingSegment* psLine);
	size			FindRingBox(size uiBox);
	void			Write(void);
	void			PlaceKey(void);

	static bool		Overlaps(const SDiagramRingRect* psFirst, const SDiagramRingRect* psSecond, float64 fGap);
};


#endif // __DIAGRAM_RING_LAYOUT_H__
