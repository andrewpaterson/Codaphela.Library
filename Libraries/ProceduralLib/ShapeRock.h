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
#ifndef __SHAPE_ROCK_H__
#define __SHAPE_ROCK_H__
#include "SupportLib/Shape.h"


#define SHAPE_ROCK_SIDES	6		//The block's own.
#define SHAPE_ROCK_CUTS		40		//The most cut off it.
#define SHAPE_ROCK_PLANES	(SHAPE_ROCK_SIDES + SHAPE_ROCK_CUTS)


//What a rock is made of.  Its sizes are shares of its radius, so a rock scaled is the same rock.
struct SShapeRock
{
	float32	fRadius;  //Half its longest side, before it's roughened.
	float32	fFlatness;  //0 as high as it's wide, near 1 a slab.
	int32	iCuts;
	float32	fSharpness;  //1 the cuts meet in edges, 0 it's worn round.
	float32	fRoughness;  //0 none, 1 the most.
	float32	fRoughSize;  //Across a bump, a share of the radius.
	float32	fWidth;  //Bumps finer than this, a share of the radius, are averaged away: a mesher's smallest cell.
	uint32	uiSeed;
};


//A block with planes cut off it at random, its edges rounded and its surface roughened by noise, standing on y = 0 about its pivot.
//
//The planes' distances are blended as they meet, by more the less sharp it is, and the noise's height is taken off the distance: one
//sum over the planes and one noise, where the same of half spaces, intersections and a displaced shape asks each of them many
//times over.  The distance is a bound, as the noise's slope is divided out, and the gradient is exact.
//
//The bounds are the block's corners', found once (what the planes leave, as a half space has no end), grown by the furthest the
//noise reaches.
//Design page: Docs/libraries/procedurallib/generators.md
class CShapeRock : public CShape
{
CONSTRUCTABLE(CShapeRock);
DESTRUCTABLE(CShapeRock);
protected:
	float32			mafPlanes[SHAPE_ROCK_PLANES * 4];  //Each plane's normal, outwards, a unit, and how far along it the plane is.
	int32			miPlanes;
	float32			mfBlend;  //How far from where two planes meet they're blended.
	float32			mfHeight;  //The furthest the noise moves the surface.
	float32			mfRoughSize;
	float32			mfWidth;
	uint32			muiSeed;
	SFloat32Bounds	msBounds;

public:
	void			Init(SShapeRock* psRock);
	void			Class(void) override;
	void			Free(void) override;

	float32			Distance(SFloat32Vec3* psPosition) override;
	void			Gradient(SFloat32Vec3* psDest, SFloat32Vec3* psPosition) override;
	void			GetBounds(SFloat32Bounds* psDest) override;

protected:
	void			Cut(SShapeRock* psRock);
	void			AddPlane(SFloat32Vec3* psNormal, float32 fDistance);
	void			FindCorners(SFloat32Bounds* psDest);
	void			Fit(SShapeRock* psRock);
	float32			Find(SFloat32Vec3* psPosition, SFloat32Vec3* psGradient);
};


#endif // __SHAPE_ROCK_H__

