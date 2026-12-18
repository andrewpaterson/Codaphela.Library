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
#include <math.h>
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Objects.h"
#include "MeshMergeNormals.h"


//CMeshMergeNormals's parameter, in degrees though it keeps radians: none merges only the normals that are the same.
static const SMeshModifierParameter gasMeshMergeNormalsParameters[] =
{
	{ "Max angle",	MMPK_Float,	MMPU_Degrees,	0.0,	90.0,	0.0,	NULL,	0 },
};


//So that normals exactly the same are still the same after rounding, with a maximum angle of none.
#define MESH_MERGE_NORMALS_ROUNDING	0.000000001


//One normal at one corner, and the normals that are merging into it.
struct SMeshMergedNormal
{
	float64	fFirstX;  //The first of them as a unit normal.  It doesn't change, so the others can't creep away from it.
	float64	fFirstY;
	float64	fFirstZ;
	float64	fSumX;
	float64	fSumY;
	float64	fSumZ;
	int		iFirstNormal;
};


typedef CArrayLargeTemplate<SMeshMergedNormal>	CArrayMeshMergedNormal;  //Large, as are the lists: a mesh of a thousand faces passes 64KB with a 16 bit size.


//What's known about a mesh as its normals merge.  A face corner is the face's index * NUM_FACE_CORNERS + which corner of it.
struct SMeshMergeNormals
{
	CMesh*					pcMesh;
	float64					fMinCosine;

	CArrayLargeInt			aiFirstFaceCorner;	//Of each corner, a list through aiNextFaceCorner, -1 at its end.
	CArrayLargeInt			aiNextFaceCorner;
	CArrayMeshMergedNormal	asMerged;
	CArrayLargeInt			aiFaceCornerMerged;	//The merged normal of each face corner, -1 if it has no normal of its own.
};


//////////////////////////////////////////////////////////////////////////
//
// Each corner's list has its faces in order, as the lists are made backwards.
//
//////////////////////////////////////////////////////////////////////////
static void MeshMergeNormalsMakeLists(SMeshMergeNormals* ps)
{
	int*	piCorners;
	int*	piFirst;
	int		iFace;
	int		i;
	int		iFaceCorner;

	ps->aiFirstFaceCorner.Resize(ps->pcMesh->NumCorners());
	ps->aiFirstFaceCorner.SetArrayValues(-1);
	ps->aiNextFaceCorner.Resize(ps->pcMesh->NumFaces() * NUM_FACE_CORNERS);
	ps->aiFaceCornerMerged.Resize(ps->pcMesh->NumFaces() * NUM_FACE_CORNERS);
	ps->aiFaceCornerMerged.SetArrayValues(-1);

	for (iFace = ps->pcMesh->NumFaces() - 1; iFace >= 0; iFace--)
	{
		piCorners = ps->pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iFaceCorner = iFace * NUM_FACE_CORNERS + i;
			piFirst = ps->aiFirstFaceCorner.Get(piCorners[i]);
			ps->aiNextFaceCorner.SetValue(iFaceCorner, *piFirst);
			*piFirst = iFaceCorner;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of this corner's merged normals, from iFirstMerged on, iNormal belongs
// in.  Returns -1 if it's none of them.
//
//////////////////////////////////////////////////////////////////////////
static int MeshMergeNormalsFind(SMeshMergeNormals* ps, int iFirstMerged, int iNormal, float64 fX, float64 fY, float64 fZ)
{
	SMeshMergedNormal*	psMerged;
	int					iMerged;
	int					iNumMerged;

	iNumMerged = (int)ps->asMerged.NumElements();
	for (iMerged = iFirstMerged; iMerged < iNumMerged; iMerged++)
	{
		psMerged = ps->asMerged.Get(iMerged);
		if ((psMerged->iFirstNormal == iNormal) || (psMerged->fFirstX * fX + psMerged->fFirstY * fY + psMerged->fFirstZ * fZ >= ps->fMinCosine))
		{
			return iMerged;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns whether any normal merged with a different one.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshMergeNormalsMergeCorner(SMeshMergeNormals* ps, int iCorner)
{
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psNormal;
	SMeshMergedNormal*	psMerged;
	float64				fX;
	float64				fY;
	float64				fZ;
	float64				fLength;
	int					iFaceCorner;
	int					iFirstMerged;
	int					iMerged;
	int					iNormal;
	bool				bChanged;

	bChanged = false;
	iFirstMerged = (int)ps->asMerged.NumElements();
	iFaceCorner = ps->aiFirstFaceCorner.GetValue(iCorner);
	while (iFaceCorner >= 0)
	{
		psNormalFace = ps->pcMesh->mcNormals.mcFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		iNormal = psNormalFace->aiCornerNormals[iFaceCorner % NUM_FACE_CORNERS];
		if (iNormal >= 0)
		{
			psNormal = ps->pcMesh->mcNormals.mcNormals.Get(iNormal);
			fX = psNormal->x;
			fY = psNormal->y;
			fZ = psNormal->z;
			fLength = sqrt(fX * fX + fY * fY + fZ * fZ);
			if (fLength > 0.0)
			{
				fX /= fLength;
				fY /= fLength;
				fZ /= fLength;
			}

			iMerged = MeshMergeNormalsFind(ps, iFirstMerged, iNormal, fX, fY, fZ);
			if (iMerged < 0)
			{
				iMerged = (int)ps->asMerged.NumElements();
				psMerged = ps->asMerged.Add();
				psMerged->fFirstX = fX;
				psMerged->fFirstY = fY;
				psMerged->fFirstZ = fZ;
				psMerged->fSumX = 0.0;
				psMerged->fSumY = 0.0;
				psMerged->fSumZ = 0.0;
				psMerged->iFirstNormal = iNormal;
			}
			psMerged = ps->asMerged.Get(iMerged);
			bChanged |= (psMerged->iFirstNormal != iNormal);
			psMerged->fSumX += fX;
			psMerged->fSumY += fY;
			psMerged->fSumZ += fZ;
			ps->aiFaceCornerMerged.SetValue(iFaceCorner, iMerged);
		}
		iFaceCorner = ps->aiNextFaceCorner.GetValue(iFaceCorner);
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// What BuildFromFaces makes the new mesh of: its own corners and faces,
// each face corner's normal the merged one it's in (-1 for one with no
// normal of its own, which keeps its flat one).
//
//////////////////////////////////////////////////////////////////////////
static void MeshMergeNormalsRebuild(SMeshMergeNormals* ps, CArrayInt* paiFaceCorners, CArrayLargeFloat32Vec3* pasNormals, CArrayMeshFaceNormal* pasNormalFaces)
{
	CMesh*				pcMesh;
	SMeshNormalFace*	psNormalFace;
	SMeshMergedNormal*	psMerged;
	SFloat32Vec3*		psNormal;
	int*				piCorners;
	float64				fLength;
	int					iNumFaces;
	int					iFace;
	int					k;
	size				u;

	pcMesh = ps->pcMesh;
	iNumFaces = pcMesh->NumFaces();
	pasNormalFaces->Resize(iNumFaces);
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		psNormalFace = pasNormalFaces->Get(iFace);
		psNormalFace->iFaceNormal = -1;
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			paiFaceCorners->Add(piCorners[k]);
			psNormalFace->aiCornerNormals[k] = ps->aiFaceCornerMerged.GetValue(iFace * NUM_FACE_CORNERS + k);
		}
	}

	for (u = 0; u < ps->asMerged.NumElements(); u++)
	{
		psMerged = ps->asMerged.Get(u);
		psNormal = pasNormals->Add();
		fLength = sqrt(psMerged->fSumX * psMerged->fSumX + psMerged->fSumY * psMerged->fSumY + psMerged->fSumZ * psMerged->fSumZ);
		if (fLength > 0.0)
		{
			psNormal->Init((float32)(psMerged->fSumX / fLength), (float32)(psMerged->fSumY / fLength), (float32)(psMerged->fSumZ / fLength));
		}
		else
		{
			psNormal->Init(0.0f, 0.0f, 0.0f);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshMergeNormals::Init(float32 fMaxAngle)
{
	PreInit();

	mfMaxAngle = fMaxAngle;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshMergeNormals::Class(void)
{
	CMeshModifier::Class();
	U_Float32(mfMaxAngle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshMergeNormals::Modify(Ptr<CMesh> pMesh)
{
	SMeshMergeNormals		sMerge;
	SMeshRebuild			sRebuild;
	CArrayInt				aiFaceCorners;
	CArrayLargeFloat32Vec3	asNormals;
	CArrayMeshFaceNormal	asNormalFaces;
	Ptr<CMesh>				pOutput;
	int						i;
	int						iNumCorners;
	bool					bChanged;

	if ((pMesh->NumFaces() == 0) || !pMesh->mcNormals.InUse() || (mfMaxAngle < 0.0f) || !CanRebuild(&pMesh, MESH_DETAIL_UVCOORDS | MESH_DETAIL_MATERIALS | MESH_DETAIL_SKIN))
	{
		return pMesh;
	}

	sMerge.pcMesh = &pMesh;
	sMerge.fMinCosine = cos((float64)mfMaxAngle) - MESH_MERGE_NORMALS_ROUNDING;
	sMerge.aiFirstFaceCorner.Init();
	sMerge.aiNextFaceCorner.Init();
	sMerge.asMerged.Init();
	sMerge.aiFaceCornerMerged.Init();

	MeshMergeNormalsMakeLists(&sMerge);
	bChanged = false;
	iNumCorners = pMesh->NumCorners();
	for (i = 0; i < iNumCorners; i++)
	{
		bChanged |= MeshMergeNormalsMergeCorner(&sMerge, i);
	}

	pOutput = pMesh;
	if (bChanged)
	{
		aiFaceCorners.Init();
		asNormals.Init();
		asNormalFaces.Init();
		MeshMergeNormalsRebuild(&sMerge, &aiFaceCorners, &asNormals, &asNormalFaces);
		sRebuild.Init(pMesh->GetPosition(0), pMesh->NumCorners(), aiFaceCorners.GetData());
		sRebuild.pasNormals = &asNormals;
		sRebuild.pasNormalFaces = &asNormalFaces;
		pOutput = BuildFromFaces(&pMesh, &sRebuild);
		asNormalFaces.Kill();
		asNormals.Kill();
		aiFaceCorners.Kill();
	}

	sMerge.aiFaceCornerMerged.Kill();
	sMerge.asMerged.Kill();
	sMerge.aiNextFaceCorner.Kill();
	sMerge.aiFirstFaceCorner.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshMergeNormals::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshMergeNormalsParameters) / sizeof(gasMeshMergeNormalsParameters[0]));
	return gasMeshMergeNormalsParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshMergeNormals::ReadParameter(int32 iIndex)
{
	return mfMaxAngle * MESH_MODIFIER_DEGREES;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshMergeNormals::WriteParameter(int32 iIndex, float64 fValue)
{
	mfMaxAngle = (float32)(fValue / MESH_MODIFIER_DEGREES);
}
