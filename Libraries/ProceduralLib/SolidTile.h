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
#ifndef __SOLID_TILE_H__
#define __SOLID_TILE_H__
#include "SupportLib/SolidTexture.h"


//Which way a tile faces, and so which way it's cut through its material.
enum ESolidTileFacing
{
	STF_Up,		//Seen from above, the front at its bottom.
	STF_Front,
	STF_Side,	//Seen from the right, the front at its left.

	STF_NumFacings,
};


//The slice of a material a tile shows.  In its own space the tile is a square about the origin that faces z, x to the right and y up; the
//material is read where that square, turned to face eFacing, is fDepth out from the material's origin.
//
//Its opposite edges are the same.  Within fBlend of its right edge what's left of it is blended with what's left of its left edge, all of the
//second at the edge itself, and so with its top and its bottom.  A material that repeats after the tile's size
//(GetPeriod) is the same in both, so nothing of it changes.  With no blend a material that doesn't repeat shows a seam.
//Never saved.
//Design page: Docs/libraries/procedurallib/tiles.md
class CSolidTile : public CSolidTexture
{
CONSTRUCTABLE(CSolidTile);
DESTRUCTABLE(CSolidTile);
protected:
	Ptr<CSolidTexture>	mpMaterial;
	SFloat32Vec3		masWays[3];  //The tile's right, up and out, in the material's space.
	float32				mfSize;
	float32				mfDepth;
	float32				mfBlend;  //How wide a strip of it is blended.

public:
	void		Init(Ptr<CSolidTexture> pMaterial, ESolidTileFacing eFacing, float32 fSize, float32 fDepth, float32 fBlend);
	void		Class(void) override;

	static void	GetWays(ESolidTileFacing eFacing, SFloat32Vec3* asWays);
	static void	GetPeriod(ESolidTileFacing eFacing, float32 fSize, SSolidPeriod* psDest);  //What the material is to repeat after.

protected:
	void		TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
	float32		GetShare(float32 fAlong);
	void		ReadMaterial(float32 x, float32 y, float32 z, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample);
	void		ReadRow(SFloat32Vec3* psPosition, float32 y, float32 fShare, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample);
};


#endif // __SOLID_TILE_H__

