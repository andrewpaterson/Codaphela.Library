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
#ifndef __MESH_PART_H__
#define __MESH_PART_H__
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Shape.h"


//What a generator adds to a mesh when it knows each corner's normal: a tree's wood and its leaves.  Corners are added with their normals and
//faces with their UVs in layer 0.
//
//Finish gives the faces their normals once everything is added.  A mesh keeps the corners' normals after the faces' own, so a face added
//after that would move them all.
//Design page: Docs/libraries/procedurallib/leaves.md
class CMeshPart
{
protected:
	CMeshEditor*		mpcMeshEditor;
	CMesh*				mpcMesh;  //The editor's.
	CArrayFloat32Vec3	masNormals;  //Of the corners it adds, in their order.
	int					miFirstCorner;  //What the mesh had before.
	int					miFirstFace;

public:
	void	Init(CMeshEditor* pcMeshEditor);
	void	Kill(void);

	int32	AddCorner(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal);
	void	AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3, int32 iUV1, int32 iUV2, int32 iUV3);
	void	AddNormals(CShape* pcShape);  //For the corners something else has added since the last one added here.
	void	Finish(void);

	CMeshEditor*	GetEditor(void);
	CMesh*			GetMesh(void);
	int32			NumUVs(void);
};


#endif // __MESH_PART_H__

