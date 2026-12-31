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
#ifndef __SOLID_STEMS_H__
#define __SOLID_STEMS_H__
#include "StandardLib/Pointer.h"
#include "SupportLib/SolidTexture.h"
#include "ShapeStems.h"


#define SOLID_STEMS_PLACES	4	//The most stems a point is read on.


//A texture that runs along stems.  A point is read where it would be if its stem stood straight up at the origin, so bark's grain, which
//is up and down in its texture, goes along every branch whichever way it points.
//
//Where stems blend (CShapeStems) it's read on each, and what's read blended by the same shares: so the grain turns from the
//trunk's to the branch's through the join.
//
//The stems are in the space the texture is placed in, as CSolidCavity's shape is.  Placed larger, the grain along them is as much larger.
//Design page: Docs/libraries/procedurallib/wood.md
class CSolidStems : public CSolidTexture
{
CONSTRUCTABLE(CSolidStems);
DESTRUCTABLE(CSolidStems);
protected:
	Ptr<CSolidTexture>	mpTexture;
	Ptr<CShapeStems>	mpStems;

public:
	void	Init(Ptr<CSolidTexture> pTexture, Ptr<CShapeStems> pStems);
	void	Class(void) override;

protected:
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
};


//Where a texture's read for a place along a stem and an offset from its axis there, and the normal turned with it.  Each stem is read
//somewhere of its own, so no two look the same.
void	StandStemUp(SFloat32Vec3* psDest, SFloat32Vec3* psDestNormal, SShapeStemPlace* psPlace, SFloat32Vec3* psPosition, SFloat32Vec3* psNormal);


#endif // __SOLID_STEMS_H__

