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
#include "MeshPart.h"


//////////////////////////////////////////////////////////////////////////
//
// A mesh with faces already and no normals is left with none.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPart::Init(CMeshEditor* pcMeshEditor)
{
	mpcMeshEditor = pcMeshEditor;
	mpcMesh = &pcMeshEditor->mpMesh;
	masNormals.Init();
	mpcMesh->mcUVs.mbInUse = true;
	mpcMesh->mcUVs.EnsureLayerExists(0, mpcMesh->GetConnectivity());
	mpcMesh->mcNormals.mbInUse = mpcMesh->mcNormals.InUse() || (mpcMesh->NumFaces() == 0);
	miFirstCorner = mpcMesh->NumCorners();
	miFirstFace = mpcMesh->NumFaces();
}


void CMeshPart::Kill(void) { masNormals.Kill(); }
CMeshEditor* CMeshPart::GetEditor(void) { return mpcMeshEditor; }
CMesh* CMeshPart::GetMesh(void) { return mpcMesh; }
int32 CMeshPart::NumUVs(void) { return (int32)mpcMesh->mcUVs.mcLayers.Get(0)->mcUVs.NumElements(); }


int32 CMeshPart::AddCorner(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal)
{
	mpcMeshEditor->AddCorner(psPosition);
	masNormals.Add(psNormal);
	return mpcMesh->NumCorners() - 1;
}


void CMeshPart::AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3, int32 iUV1, int32 iUV2, int32 iUV3)
{
	SMeshUVFace*	psFace;

	mpcMeshEditor->AddFace(iCorner1, iCorner2, iCorner3);
	psFace = mpcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(mpcMesh->NumFaces() - 1);
	psFace->aiUVs[0] = iUV1;
	psFace->aiUVs[1] = iUV2;
	psFace->aiUVs[2] = iUV3;
}


//The way each is out of the shape.
void CMeshPart::AddNormals(CShape* pcShape)
{
	SFloat32Vec3	sNormal;
	int				i;

	for (i = miFirstCorner + (int)masNormals.NumElements(); i < mpcMesh->NumCorners(); i++)
	{
		pcShape->Gradient(&sNormal, mpcMesh->GetPosition(i));
		sNormal.Normalize();
		masNormals.Add(&sNormal);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A corner's normal is its number after the faces' own, which come first.
//
//////////////////////////////////////////////////////////////////////////
void CMeshPart::Finish(void)
{
	SMeshNormalFace*	psFace;
	SFloat32Vec3*		psNormal;
	int*				piCorners;
	int					iFirst;
	int					iFace;
	size				uiNormal;
	int					i;

	if (!mpcMesh->mcNormals.InUse())
	{
		return;
	}
	iFirst = (int)mpcMesh->mcNormals.mcNormals.NumElements();
	for (uiNormal = 0; uiNormal < masNormals.NumElements(); uiNormal++)
	{
		psNormal = masNormals.Get(uiNormal);
		mpcMesh->AddNormal(psNormal->x, psNormal->y, psNormal->z);
	}
	for (iFace = miFirstFace; iFace < mpcMesh->NumFaces(); iFace++)
	{
		psFace = mpcMesh->mcNormals.mcFaces.Get(iFace);
		piCorners = mpcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psFace->aiCornerNormals[i] = piCorners[i] - miFirstCorner + iFirst;
		}
	}
}
