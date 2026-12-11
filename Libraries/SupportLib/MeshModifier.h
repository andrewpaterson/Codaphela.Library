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
#ifndef __MESH_MODIFIER_H__
#define __MESH_MODIFIER_H__
#include "BaseLib/GeometricTypes.h"
#include "StandardLib/Object.h"
#include "Mesh.h"


//What CMeshModifier::BuildFromFaces makes a mesh of: corners, and the corners of each of the old mesh's faces.  A detail left
//NULL is the old mesh's own.  A face's details are by its index in the old mesh, and a corner's skin by its index in
//pasCorners, so the old mesh's own skin is only right when pasCorners are its corners.
struct SMeshRebuild
{
	SFloat32Vec3*			pasCorners;
	int						iNumCorners;
	int*					paiFaceCorners;  //NUM_FACE_CORNERS for each old face, indices in pasCorners, the first -1 if it goes.
	CArrayMeshSkinVert*		pacSkinVerts;  //One for each of pasCorners.
	CArrayMeshUVLayer*		pacUVLayers;  //Each layer's UVs and, for each old face, its corners' UVs.
	CArrayLargeFloat32Vec3*	pasNormals;  //What pasNormalFaces' corner normals are indices in.
	CArrayMeshFaceNormal*	pasNormalFaces;  //For each old face, its corner normals; -1 for its flat one.

	void	Init(SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners);
};


//A modifier leaves the mesh it is given as it was and returns the result (see CMeshModifierStack::GetOutput).
class CMeshEditor;
class CMeshModifier : public CObject
{
CONSTRUCTABLE(CMeshModifier);
DESTRUCTABLE(CMeshModifier);
public:
	void				Init(void);
	void				Class(void) override;
	void				Free(void) override;

	virtual Ptr<CMesh>	Modify(Ptr<CMesh> pMesh) = 0;  //Returns pMesh itself if there is nothing to change.


protected:
	//For a Modify that builds a mesh of other faces.  iKeeps is the MESH_DETAIL_ flags of what it keeps: positions, normals
	//and colours always, and UVs, materials and skin when it says so.
	bool			CanRebuild(CMesh* pcMesh, int iKeeps = 0);
	Ptr<CMesh>		CopyWithNormals(CMesh* pcMesh);
	Ptr<CMesh>		BuildFromFaces(CMesh* pcMesh, SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners);
	Ptr<CMesh>		BuildFromFaces(CMesh* pcMesh, SMeshRebuild* psRebuild);
};


#endif // __MESH_MODIFIER_H__

