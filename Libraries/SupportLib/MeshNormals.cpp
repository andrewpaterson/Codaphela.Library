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
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "MeshConnectivity.h"
#include "MeshSmoothGroups.h"
#include "MeshPositions.h"
#include "Mesh.h"
#include "MeshNormals.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::Init(void)
{
	PreInit();

	CMeshDetail::Init();
	mcNormals.Init();
	mcFaces.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::Clear(void)
{
	mcNormals.ReInit();
	mcFaces.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::Free(void)
{
	mcFaces.Kill();
	mcNormals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::Class(void)
{
	CMeshDetail::Class();

	U_Unknown(CArrayFloat32Vec3, mcNormals);
	U_Unknown(CArrayMeshFaceNormal, mcFaces);
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshNormals::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshDetail::Load(pcFile));

	ReturnOnFalse(mcNormals.Read(pcFile));
	ReturnOnFalse(mcFaces.Read(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshNormals::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CMeshDetail::Save(pcFile));

	ReturnOnFalse(mcNormals.Write(pcFile));
	ReturnOnFalse(mcFaces.Write(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::GenerateFlatFaceNormals(CMeshPositions* pcPositions, CMeshConnectivity* pcConn)
{
	lsize						iFaceNum;
	SFloat32Vec3				sVec1;
	SFloat32Vec3				sVec2;
	SFloat32Vec3				sNormal;
	lsize						iNumFaces;

	if (mbInUse)
	{
		iNumFaces = pcConn->mcFaces.NumElements();

		mcFaces.Kill();
		mcFaces.Init();

		mcNormals.Kill();
		mcNormals.Init();

		for (iFaceNum = 0; iFaceNum < iNumFaces; iFaceNum++)
		{
			AddFace((int)iFaceNum, pcPositions, pcConn);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::RemoveCornerNormals(int iNumFaces)
{
	SMeshNormalFace*	psNormalFace;
	int					i;
	int					k;

	if ((int)mcNormals.NumElements() > iNumFaces)
	{
		mcNormals.RemoveRange(iNumFaces, mcNormals.NumElements());
	}

	for (i = 0; i < iNumFaces; i++)
	{
		psNormalFace = mcFaces.Get(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psNormalFace->aiCornerNormals[k] = -1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::MoveCornerNormalsUp(int iNumFaces)
{
	SMeshNormalFace*	psNormalFace;
	int					i;
	int					k;

	if ((int)mcNormals.NumElements() > iNumFaces + 1)
	{
		for (i = 0; i < iNumFaces; i++)
		{
			psNormalFace = mcFaces.Get(i);
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				if (psNormalFace->aiCornerNormals[k] >= iNumFaces)
				{
					psNormalFace->aiCornerNormals[k]++;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The unit normal of the triangle at three of the positions.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFlatNormal(SFloat32Vec3* psNormal, CMeshPositions* pcPositions, int* piCorners)
{
	SFloat32Vec3*	psPosA;
	SFloat32Vec3*	psPosB;
	SFloat32Vec3*	psPosC;
	SFloat32Vec3	sVec1;
	SFloat32Vec3	sVec2;

	psPosA = pcPositions->mcPositions.Get(piCorners[0]);
	psPosB = pcPositions->mcPositions.Get(piCorners[1]);
	psPosC = pcPositions->mcPositions.Get(piCorners[2]);

	sVec1 = *psPosA - *psPosB;
	sVec2 = *psPosC - *psPosB;
	Float32Vec3Cross(psNormal, &sVec2, &sVec1);
	psNormal->Normalize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::AddFace(int iFaceNum, CMeshPositions* pcPositions, CMeshConnectivity* pcConn)
{
	int*					piCorners;
	SMeshNormalFace*		psNormalFace;
	SFloat32Vec3*			psNormal;

	if (mbInUse)
	{
		piCorners = pcConn->GetFaceCorners(iFaceNum);
		psNormalFace = mcFaces.InsertAt(iFaceNum);
		psNormal = mcNormals.InsertAt(iFaceNum);
		MoveCornerNormalsUp(iFaceNum);


		MakeFlatNormal(psNormal, pcPositions, piCorners);

		psNormalFace->aiCornerNormals[0] = -1;
		psNormalFace->aiCornerNormals[1] = -1;
		psNormalFace->aiCornerNormals[2] = -1;
		psNormalFace->iFaceNormal = iFaceNum;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The face's flat normal again, as its positions have moved.  Its corner
// normals are left as they are.
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::UpdateFaceNormal(int iFaceNum, CMeshPositions* pcPositions, CMeshConnectivity* pcConn)
{
	if (mbInUse && (iFaceNum < (int)mcFaces.NumElements()))
	{
		MakeFlatNormal(mcNormals.Get(iFaceNum), pcPositions, pcConn->GetFaceCorners(iFaceNum));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The flat normals are the first, one for each face in its order, so a
// removed face's flat normal goes and the corner normals after them move
// down by how many went.  A corner normal that was a removed face's flat
// normal becomes none (-1).
//
//////////////////////////////////////////////////////////////////////////
void CMeshNormals::RemoveFaces(CArrayLargeInt* paiNewFace)
{
	SMeshNormalFace*	psNormalFace;
	lsize				uiOldFaces;
	lsize				uiRemoved;
	lsize				uiKept;
	lsize				uiNumNormals;
	lsize				i;
	int					k;
	int					iNormal;

	uiOldFaces = paiNewFace->NumElements();
	if (!mbInUse || (mcFaces.NumElements() != uiOldFaces) || (mcNormals.NumElements() < uiOldFaces))
	{
		return;
	}

	uiKept = 0;
	uiNumNormals = mcNormals.NumElements();
	for (i = 0; i < uiNumNormals; i++)
	{
		if ((i >= uiOldFaces) || (paiNewFace->GetValue(i) >= 0))
		{
			if (uiKept != i)
			{
				*mcNormals.Get(uiKept) = *mcNormals.Get(i);
			}
			uiKept++;
		}
	}
	uiRemoved = uiNumNormals - uiKept;
	mcNormals.RemoveRange(uiKept, uiNumNormals);

	RemoveMeshFaceElements(&mcFaces, paiNewFace);
	for (i = 0; i < mcFaces.NumElements(); i++)
	{
		psNormalFace = mcFaces.Get(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iNormal = psNormalFace->aiCornerNormals[k];
			if (iNormal >= (int)uiOldFaces)
			{
				psNormalFace->aiCornerNormals[k] = iNormal - (int)uiRemoved;
			}
			else if (iNormal >= 0)
			{
				psNormalFace->aiCornerNormals[k] = paiNewFace->GetValue(iNormal);
			}
		}
		psNormalFace->iFaceNormal = (int)i;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3* CMeshNormals::GetFaceNormal(int iFace)
{
	return mcNormals.Get(iFace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3* CMeshNormals::GetCornerNormal(int iCorner)
{
	return mcNormals.Get(iCorner);
}

