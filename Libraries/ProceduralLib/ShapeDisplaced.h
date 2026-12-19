/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SHAPE_DISPLACED_H__
#define __SHAPE_DISPLACED_H__
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"


#define SHAPE_DISPLACED_MEASURES	8		//Points each way across the shape's bounds at which Measure reads the height.
#define SHAPE_DISPLACED_MARGIN		1.5f	//The furthest height measured is grown by this, as the points may miss the highest.


//A shape whose surface is another's moved out along its normal by a texture's height times mfAmount (displacement, as
//Blender's material's "Displacement and Bump"; HCP65-Sculpt's SculptPlan.txt M4): its distance is the shape's less the
//height under the point, the texture sampled where the point's moved onto the shape's surface along the shape's normal
//(its gradient, made a unit), so the height is the same all along the normal and the moved surface doesn't fold over
//where the solid texture changes along it.  It's sampled over mfWidth, so detail finer than that is averaged away (a
//mesher's smallest cell, what's finer left to a bump).  A height is in world units, as a texture gives it, and the
//materials' heights are a thousandth or so, for a bump: an amount of tens shows them.  A height below 0 moves it in.  It's not a bound: where the height changes faster than the distance does it's more than the true distance.  Its
//gradient is CShape's, central differences of the distance, so normals follow the moved surface.
//
//Its bounds are the shape's grown by mfReach, the furthest the height moves it, which Measure finds (Init calls it):
//the height under SHAPE_DISPLACED_MEASURES cubed points across the shape's bounds, the furthest grown by
//SHAPE_DISPLACED_MARGIN.  What would reach further is cut off flat by the bounds.  A shape
//with endless bounds (a half space) isn't measured and isn't grown.
//
//Distance is called on a pool's threads (a mesher's), so it copies, assigns and lets go of no Ptr, reading the shape and
//the texture through its own: neither may change while it's meshed.
//Design page: Docs/libraries/procedurallib/isosurface.md
class CShapeDisplaced : public CShape
{
CONSTRUCTABLE(CShapeDisplaced);
DESTRUCTABLE(CShapeDisplaced);
public:
	Ptr<CShape>			mpShape;
	Ptr<CSolidTexture>	mpTexture;
	float32				mfAmount;
	float32				mfWidth;  //The width the texture is sampled over, in world units.
	float32				mfReach;  //How far the height moves the surface at most, Measure's.

	void	Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fAmount, float32 fWidth);
	void	Class(void) override;
	void	Free(void) override;
	float32	Distance(SFloat32Vec3* psPosition) override;
	void	GetBounds(SFloat32Bounds* psDest) override;
	bool	IsExact(void) override;
	void	Measure(void);  //mfReach, again, after the fields are changed.

protected:
	float32	Height(SFloat32Vec3* psPosition, float32 fDistance);
};


#endif // __SHAPE_DISPLACED_H__

