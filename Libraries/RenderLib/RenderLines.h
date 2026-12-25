/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RENDER_LINES_H__
#define __RENDER_LINES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/GeometricTypes.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "SupportLib/Camera.h"
#include "SupportLib/ColourARGB32.h"


class CCookedMesh;
class CRenderLines;


#define RENDER_LINE_NO_HANDLE	-1		//A line that isn't of anything the mouse can take hold of.
#define RENDER_LINE_NARROWEST	1.125f	//Pixels: one narrower is drawn as wide as this, so that it has no gaps once its corners are rounded.


//A line in the world, fWidth pixels wide wherever it is, or a point if it starts where it ends: a square fWidth pixels a side.
//Its colour is drawn as it is, whatever the lights, and solid, whatever its alpha.  iHandle is a number whoever added it gave
//what it's a line of (a gizmo's axis, a light's icon), for when it's hit.
struct SRenderLine
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	ARGB32			uiColour;
	float32			fWidth;
	int32			iHandle;
};


typedef CArrayTemplate<SRenderLine>			CArrayRenderLine;
typedef CArrayTemplatePrimitive<ARGB32>		CArrayRenderColour;


//How a camera sees lines on a picture iWidth by iHeight: where its eye is, its axes (units), and how many pixels a unit is at a
//depth of one, or at any depth in a flat view, an orthographic camera's.  Init is false for a camera that isn't placed, or is
//orthographic and isn't told how wide it sees (CCamera::mfWidth), which draws no lines.
//
//Spread is how many times wider a pixel is at a depth than at a depth of one: the depth itself, or 1 in a flat view.  Whatever
//turns pixels into units, or units into pixels, goes by it, and so is right in both.  ToEye is the way from a point of the world to
//the eye, a unit: in a flat view the same from everywhere.
//
//Clip cuts a line to what's between the near and far planes and just past the picture's sides: what goes behind the eye has no
//place on the screen, and what goes on for ever has no place in the rasteriser's integers.  It gives the ends across, up and
//in front of the eye, and is false for a line that's all out of view.  Corners are the four of the ribbon a line is drawn as,
//in the world, anticlockwise as the eye sees them; false for a line out of view.  Ray is the line of sight through a point of the
//picture, from the eye, or in a flat view from the point of the eye's plane there, and the way it goes, a unit.  Screen is where a point across, up and in
//front of the eye is on the picture, in pixels, x right and y down.  Place is the point of the world that's there on the picture,
//fDepth in front of the eye.
struct SRenderLinesView
{
	SFloat32Vec3	sEye;
	SFloat32Vec3	sRight;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sForward;
	float32			fPixels;
	float32			fNear;
	float32			fFar;
	int32			iWidth;
	int32			iHeight;
	bool			bFlat;

	bool	Init(CCamera* pcCamera, int32 iPictureWidth, int32 iPictureHeight);
	float32	Spread(float32 fDepth);
	void	ToEye(SFloat32Vec3* psDest, SFloat32Vec3* psWorld);
	void	ToView(SFloat32Vec3* psDest, SFloat32Vec3* psWorld);
	void	ToWorld(SFloat32Vec3* psDest, SFloat32Vec3* psView);
	void	Screen(float32* pfX, float32* pfY, SFloat32Vec3* psView);
	void	Place(SFloat32Vec3* psWorld, float32 fX, float32 fY, float32 fDepth);
	void	Ray(float32 fX, float32 fY, SFloat32Vec3* psFrom, SFloat32Vec3* psAlong);
	bool	Clip(SFloat32Vec3* psStart, SFloat32Vec3* psEnd, SRenderLine* psLine);
	bool	Corners(SFloat32Vec3* asCorners, SRenderLine* psLine);
};


//The line of a set the mouse is on: how many pixels it is from its edge (0 on it), and how far in front of the eye it is there.
struct SRenderLinesHit
{
	CRenderLines*	pcLines;
	size			uiLine;
	int32			iHandle;
	float32			fPixels;
	float32			fDepth;
};


//Lines and points an editor draws over a scene: its grid, its gizmos, brackets round what's selected.  They're a view's own and
//no part of its scene, so a scene's file, its bounds and a pick know nothing of them.  A frame of either renderer given a list
//of these (SetLines) draws them after the scene: those of a set that isn't on top hidden by what's in front of them, and
//those of one that is over everything, hidden only by others on top.
//
//Each is drawn as a ribbon facing the eye, two triangles whose ends are as many pixels wide as the line at the depths they're
//at, so neither renderer draws anything but triangles.  The ribbons are found again for every frame drawn.
//
//Hit finds the line nearest a pixel, no more than fWithin pixels from its edge, and of those the pixel is on the one nearest
//the eye.  It looks only at lines with a handle.
//
//FarthestFrom is how far the farthest end of a line is from a point, 0 with no lines: what a far plane has to reach.
//
//Design page: Docs/libraries/supportlib/scenes.md
class CRenderLines : public CObject
{
CONSTRUCTABLE(CRenderLines);
DESTRUCTABLE(CRenderLines);
protected:
	CArrayRenderLine	masLines;
	bool				mbOnTop;
	bool				mbShown;

public:
	void			Init(bool bOnTop);
	void			Class(void) override;
	void			Free(void) override;

	void			Clear(void);
	void			AddLine(SFloat32Vec3* psStart, SFloat32Vec3* psEnd, ARGB32 uiColour, float32 fWidth, int32 iHandle = RENDER_LINE_NO_HANDLE);
	void			AddPoint(SFloat32Vec3* psWhere, ARGB32 uiColour, float32 fWidth, int32 iHandle = RENDER_LINE_NO_HANDLE);
	void			SetShown(bool bShown);

	bool			IsShown(void) const;
	bool			IsOnTop(void) const;
	size			NumLines(void) const;
	SRenderLine*	GetLine(size uiLine);
	float32			FarthestFrom(SFloat32Vec3* psWhere);

	bool			Hit(SRenderLinesView* psView, int32 x, int32 y, float32 fWithin, SRenderLinesHit* psHit);
	size			MakeRibbons(CArrayFloat32Vec3* pasCorners, CArrayRenderColour* pauiColours, SRenderLinesView* psView);
};


typedef CArray<CRenderLines>	CArrayRenderLines;


//The two triangles of a ribbon, by its corners.
extern const int32	gaaiRibbonFaces[2][3];


//The cooked mesh of uiNumLines ribbons, four corners each and two triangles, unlit, its corners all at the origin and white: a
//renderer that keeps what it made puts its corners where MakeRibbons finds them, frame by frame.
void	CookLineRibbons(CCookedMesh* pcCooked, size uiNumLines);


#endif // __RENDER_LINES_H__

