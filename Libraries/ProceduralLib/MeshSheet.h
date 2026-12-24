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
#ifndef __MESH_SHEET_H__
#define __MESH_SHEET_H__
#include "StandardLib/Object.h"
#include "SupportLib/Mesh.h"


//An image many of a generator's faces share, and the mesh it's baked from: a tree's thousands of twigs are of a few strips of bark, and
//its leaves copies of a few.  A twig of its own in an unwrap would have a texel or two.
//
//The mesh is where the texture is read, its UV layer 0 laid out over the whole image, and the generator gives its own faces UVs in
//the same image.  It may be kept in a file, with a mesh that was a generator's.
//Design page: Docs/libraries/procedurallib/generators.md
class CMeshSheet : public CObject
{
CONSTRUCTABLE(CMeshSheet);
DESTRUCTABLE(CMeshSheet);
public:
	Ptr<CMesh>	mpMesh;
	float32		mfWidth;  //What the image is across and down, in the mesh's units.  One is more than that if its texels are finer that way.
	float32		mfHeight;
	float32		mfFiner;  //How many times as many texels to a unit it's worth, as what's seen of it is small and it's seen so often.
	int32		miSlot;  //Which slot's material it's of.  For who keeps one: a generator says it (GetSheetSlot) without making the sheet.
	bool		mbTwoSided;  //Its faces are seen from behind too, whatever the material says.  A generator says it (IsSheetTwoSided), as it does miSlot.

	void	Init(void);
	void	Init(float32 fWidth, float32 fHeight, float32 fFiner);  //An empty mesh, with corner normals and a UV layer in use.
	void	Class(void) override;
	void	Free(void) override;

	Ptr<CMeshSheet>	Copy(ELifetime eLifetime);

	void	AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3);  //Of its mesh, whose corners each have the UV of their number.
	void	GetImageSize(int32* piWidth, int32* piHeight, float32 fTexelsPerUnit, int32 iLargest);  //iLargest texels a side at most, 0 for any.
};


#endif // __MESH_SHEET_H__

