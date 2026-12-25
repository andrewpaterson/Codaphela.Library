/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCENE_GUIDES_H__
#define __SCENE_GUIDES_H__
#include "RenderLib/RenderLines.h"


#define HOME_GRID_SPACING		1.0f	//From one line of the home grid to the next.
#define HOME_GRID_LINES			20		//Each way from the origin.
#define HOME_GRID_HEAVY			10		//Every so many lines from the origin is heavier, the ones through it among them.
#define PLANE_GRID_CLOSEST		8.0f	//Pixels: a flat view's lines are ten times further apart once they'd be nearer each other than this.

#define AXIS_TRIPOD_MIDDLE		44.0f	//Pixels from the picture's left and bottom to where the tripod's axes meet.
#define AXIS_TRIPOD_ARM			28.0f	//How long an axis is, in pixels, across the way the eye looks.
#define AXIS_TRIPOD_LETTER		37.0f	//How far along its axis the middle of its letter is.
#define AXIS_TRIPOD_LEAST		120		//The least picture it's drawn on, pixels a side.


//A grid's lines: how far apart they are, and that every iHeavy of them from the origin is in the heavier colour.
struct SGridLook
{
	float32	fSpacing;
	int32	iHeavy;
	ARGB32	uiLight;
	ARGB32	uiHeavy;
};


//What a view draws to say where things are, as lines (CRenderLines).  Each puts its lines in place of what the set had.
//
//The home grid is 3D Studio Max's: the ground, the plane of x and z through the origin with y up, iEachWay of its lines
//each way from the origin.
//
//The plane grid is a flat view's own that looks along an axis (Top, Front): the plane across the view through the origin, over all of
//the view and behind everything in it.  Its lines are fSpacing apart, or ten times that, or a hundred, whichever is the least that
//has them PLANE_GRID_CLOSEST pixels from each other, which MakePlaneGrid gives.  It's made again whenever the view moves.
//
//The axis tripod says which way x (red), y (green) and z (blue) are, each with its letter, in the picture's bottom left corner.
//It's as it would be seen with no perspective, so where the eye is makes no difference to it.  It's made again whenever the way
//the eye looks changes.  It's put halfway between the near and far planes (their depths' geometric mean), as it's drawn on top.
//
//A picture's rectangle is a rectangle of its pixels, two of its corners given, put at the same depth as the tripod: what's dragged
//round things to select them.
//
//Design page: Docs/libraries/supportlib/scenes.md
void	MakeHomeGrid(CRenderLines* pcLines, SGridLook* psLook, int32 iEachWay);
float32	MakePlaneGrid(CRenderLines* pcLines, SRenderLinesView* psView, SGridLook* psLook);
void	MakeAxisTripod(CRenderLines* pcLines, SRenderLinesView* psView);
ARGB32	GetAxisColour(int32 iAxis);  //0 for x, 1 for y and 2 for z.
void	MakePictureRectangle(CRenderLines* pcLines, SRenderLinesView* psView, SInt32Vec2* psFrom, SInt32Vec2* psTo, ARGB32 uiColour);


#endif // __SCENE_GUIDES_H__

