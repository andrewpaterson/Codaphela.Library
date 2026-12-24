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
#ifndef __MESH_TILE_H__
#define __MESH_TILE_H__
#include "MeshGenerator.h"
#include "SolidTile.h"


//A tile's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshTileSetting
{
	MTL_Size,
	MTL_Facing,  //An ESolidTileFacing.
	MTL_Depth,  //How far out from the material's origin the slice is.
	MTL_Blend,  //How much of the tile, up to a half, its edges are blended over.

	MTL_NumSettings,
};


//A tile: a flat square slice of a material, about its origin, for an image to lay side by side.  Its mesh is a square, and its material is
//read as CSolidTile reads it, so what's seen of it is the image.
//
//The image itself is baked from MakeImageMesh, the same square facing z with the image just covering it, with MakeImageTexture.  So a bake's
//normals are in the image's own space, as a tangent space normal map's are: x to the right of it, y up it and z out of it.
//Design page: Docs/libraries/procedurallib/tiles.md
class CMeshTile : public CMeshGenerator
{
CONSTRUCTABLE(CMeshTile);
public:
	void				Class(void) override;

	void				Generate(CMeshEditor* pcMeshEditor) override;
	Ptr<CSolidTexture>	PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture) override;

	float32				GetSize(void) const;
	bool				IsBlended(void) const;
	void				GetPeriod(SSolidPeriod* psDest) const;
	Ptr<CMesh>			MakeImageMesh(ELifetime eLifetime);
	Ptr<CSolidTexture>	MakeImageTexture(ELifetime eLifetime, Ptr<CSolidTexture> pTexture);

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	ESolidTileFacing	GetFacing(void) const;
};


#endif // __MESH_TILE_H__

