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
#ifndef __MESH_TESSELLATE_H__
#define __MESH_TESSELLATE_H__
#include "MeshModifier.h"


//More faces than this aren't divided again, whatever the iterations: four times as many would be too many to draw.
#define MESH_TESSELLATE_MAX_FACES	1000000


//Divides every face into four, cutting each edge in the middle, miIterations times (3ds Max's Tessellate, by its edges with
//no tension).  The surface doesn't change: it's for a modifier above it that moves corners (CMeshDisplace), which adds none
//itself.  Faces that shared an edge share its new corner, so nothing opens.
//
//The mesh's own corners keep their indices and the new ones follow them.  A new corner's skin, UVs and colour are half way
//between its edge's, and so is its normal, made a unit; two faces with different ones along an edge keep them different.  A
//face's four have its name, material and smoothing groups, and its polygons aren't kept, as in any mesh a modifier rebuilds.
//Design page: Docs/libraries/supportlib/scenes.md
class CMeshTessellate : public CMeshModifier
{
CONSTRUCTABLE(CMeshTessellate);
DESTRUCTABLE(CMeshTessellate);
protected:
	int32		miIterations;

public:
	void		Init(int32 iIterations);
	void		Class(void) override;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

protected:
	Ptr<CMesh>	Divide(ELifetime eLifetime, CMesh* pcMesh);  //A new mesh of its faces, each four, in their order.

	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __MESH_TESSELLATE_H__
