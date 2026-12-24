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

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#ifndef __MESH_DISPLACE_H__
#define __MESH_DISPLACE_H__
#include "SolidTexture.h"
#include "MeshModifier.h"


//Moves each corner out along its normal by a texture's height there times mfAmount, a height below 0 moving it in (3ds Max's
//Displace, with a solid texture for its map).  It adds no corners, so a mesh whose corners are further apart than the
//texture's detail is to be divided first (CMeshTessellate).  With no texture or an amount of 0 it changes nothing.
//
//A corner's normal is the mean of those its faces use at it, each by the angle the face has there, so corners on a sharp edge
//move out between its faces and nothing opens.  Corners at one place that aren't one corner (CMeshWeldCorners) may part.  The
//texture is sampled at the corner's place before it moves, over the shortest of its faces' edges there, so detail finer than
//the mesh can show is averaged away.
//
//The normals are then made again from the moved faces: faces that shared one at a corner share the mean of theirs there, by
//the same angles, and a flat face stays flat.
//
//Its parameter is mfAmount alone.  The texture is given by whoever holds the modifier (HCP65-Sculpt gives an object's own
//material's), and isn't to change while the mesh is made.
//
//A mesh of several materials may have a texture for each of its slots (AddSlotTexture, CMeshMaterials' mcFaces), used in place of
//the one texture: a corner is moved by that of the lowest slot of its faces, so where two slots meet they stay joined.  A slot
//with none isn't moved.
//Design page: Docs/libraries/supportlib/scenes.md
class CMeshDisplace : public CMeshModifier
{
CONSTRUCTABLE(CMeshDisplace);
DESTRUCTABLE(CMeshDisplace);
protected:
	Ptr<CSolidTexture>		mpTexture;
	CArray<CSolidTexture>	mapSlotTextures;  //One for each slot, NULL for one with none; empty for mpTexture on every face.
	float32					mfAmount;

public:
	void		Init(Ptr<CSolidTexture> pTexture, float32 fAmount);
	void		Class(void) override;

	void		SetTexture(Ptr<CSolidTexture> pTexture);
	void		AddSlotTexture(Ptr<CSolidTexture> pTexture);  //The next slot's, from 0.

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

protected:
	void							CornerSlots(CArrayLargeInt* paiSlots, CMesh* pcMesh);
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __MESH_DISPLACE_H__
