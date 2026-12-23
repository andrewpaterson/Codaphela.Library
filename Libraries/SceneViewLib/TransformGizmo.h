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
#ifndef __TRANSFORM_GIZMO_H__
#define __TRANSFORM_GIZMO_H__
#include "BaseLib/Float32Vec3.h"
#include "RenderLib/RenderLines.h"


//What of a gizmo the pointer is on, or is dragging: an axis, or two or all three of them added together, or a part that's no axis's.
#define TRANSFORM_GIZMO_NONE		0
#define TRANSFORM_GIZMO_X			1
#define TRANSFORM_GIZMO_Y			2
#define TRANSFORM_GIZMO_Z			4
#define TRANSFORM_GIZMO_ALL			7		//Scale's middle: the three alike.
#define TRANSFORM_GIZMO_SCREEN		8		//Rotate's outer ring: about the way the eye looks.
#define TRANSFORM_GIZMO_FREE		16		//Inside Rotate's rings: whichever way it's dragged.

#define TRANSFORM_GIZMO_ARM			80.0f	//Pixels: an axis's length, a ring's radius, and the drag that turns by a radian or doubles a size.
#define TRANSFORM_GIZMO_WITHIN		6.0f	//Pixels from a part's line to be on it.


//Which gizmo: what a drag of it does.
enum ETransformGizmo
{
	TG_Move,
	TG_Rotate,
	TG_Scale,
};


//3D Studio Max's transform gizmo: what's dragged in a view to move, turn or scale something, as lines (CRenderLines) meant for a set
//that's on top.  It's as large on the picture however far off it is.  sCentre is where it is and asAxes its three axes, units at right
//angles to each other, which is all it knows of what it's for.  x is red, y green and z blue, and the part that's hot yellow.
//
//Move has an arrow along each axis and a corner between each two.  Rotate has a ring about each axis, only the half nearer the
//eye drawn, and one round them all that faces it.  Scale has a square at each axis's end, a line across each two and a square in
//the middle.
//
//AddLines adds its lines to a set.  HandleAt is the part a pixel is on, and where in the world, NONE for none.  Neither has
//anything of one that isn't in front of the eye.
struct STransformGizmo
{
	ETransformGizmo	eKind;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	asAxes[3];

	void	Init(ETransformGizmo eWhich, SFloat32Vec3* psCentre);  //Its axes the world's.
	void	AddLines(CRenderLines* pcLines, SRenderLinesView* psView, int32 iHot);
	int32	HandleAt(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psWhere = NULL);
	bool	GetArm(SRenderLinesView* psView, float32* pfArm);

private:
	SFloat32Vec3	Along(int32 iAxis, float32 fDistance);

	void	AddLine(CRenderLines* pcLines, SFloat32Vec3 sFrom, SFloat32Vec3 sTo, int32 iAxis, int32 iHandle, int32 iHot);
	void	AddAxis(CRenderLines* pcLines, float32 fArm, int32 iAxis, int32 iHot);
	void	AddMove(CRenderLines* pcLines, float32 fArm, int32 iHot);
	void	AddRotate(CRenderLines* pcLines, SRenderLinesView* psView, float32 fArm, int32 iHot);
	void	AddScale(CRenderLines* pcLines, float32 fArm, int32 iHot);
	void	AddRing(CRenderLines* pcLines, SRenderLinesView* psView, SFloat32Vec3* psAxis, float32 fRadius, bool bHalf, ARGB32 uiColour, int32 iHandle);
};


//A gizmo's part being dragged, from where the pointer was when it was taken hold of.  Each function is how far it has gone altogether,
//so nothing builds up from one movement to the next.
//
//Move is the distance along each axis.  It's false, and that's left as it was, where the pointer says nothing: past the horizon of a
//plane, or along an axis that points at the eye.  Turn is an axis in the world and the angle about it, by the right hand's rule: for a ring,
//how far the pointer has gone along it from where it was taken hold of.  Scale is what each axis's size is multiplied by, never
//nothing or less.
//
//The part needn't be under the pointer, for dragging what the gizmo's for by itself.
//Design page: Docs/libraries/supportlib/scenes.md
struct STransformDrag
{
	STransformGizmo	sGizmo;
	int32			iHandle;
	SInt32Vec2		sFrom;
	SFloat32Vec3	sStart;  //Move's distances where it was taken hold of,
	bool			bStarted;  //if they could be found.
	SFloat32Vec3	sAxis;  //Turn's.
	float32			fAcross;  //The way on the picture that turns or scales up, a unit: x right and y down.
	float32			fDown;

	void	Init(STransformGizmo* psGizmo, SRenderLinesView* psView, int32 iPart, int32 x, int32 y);
	bool	Move(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psDistances);
	void	Turn(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psAxis, float32* pfRadians);
	void	Scale(int32 x, int32 y, SFloat32Vec3* psFactors);

private:
	bool	FindDistances(SRenderLinesView* psView, int32 x, int32 y, SFloat32Vec3* psDistances);
	void	FindTurn(SRenderLinesView* psView, int32 x, int32 y);
	bool	SetWay(SRenderLinesView* psView, SFloat32Vec3* psFrom, SFloat32Vec3* psTo);
	float32	Along(int32 x, int32 y);
};


#endif // __TRANSFORM_GIZMO_H__

