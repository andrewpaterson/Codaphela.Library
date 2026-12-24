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
#include "BaseLib/FloatHelper.h"
#include "BaseLib/HashMapTemplate.h"
#include "StandardLib/Objects.h"
#include "MeshCharts.h"
#include "MeshDisplace.h"


//CMeshDisplace's parameter: the texture's own height when it's added.  The materials' heights are a thousandth or so.
static const SMeshModifierParameter gasMeshDisplaceParameters[] =
{
	{ "Amount",	MMPK_Float,	MMPU_None,	-50.0,	50.0,	1.0,	NULL,	0 },
};


typedef CHashMapTemplate<int64, int>	CMapMeshDisplaceNormals;  //A corner and one of its old normals, to its new normal.


//What the normals at a corner come to, and the shortest edge of the faces there.
struct SMeshDisplaceCorner
{
	SFloat32Vec3	sNormal;
	float32			fShortest;  //0 until a face is found.
};


typedef CArrayLargeTemplate<SMeshDisplaceCorner>	CArrayMeshDisplaceCorner;


//////////////////////////////////////////////////////////////////////////
//
// The angle a face has at one of its corners, in radians, and the shorter
// of its two edges there in pfShorter; 0 where one has no length.
//
//////////////////////////////////////////////////////////////////////////
static float32 MeshDisplaceAngle(CMesh* pcMesh, int* piCorners, int iCorner, float32* pfShorter)
{
	SFloat32Vec3	sBefore;
	SFloat32Vec3	sAfter;
	SFloat32Vec3*	psCorner;
	float32			fBefore;
	float32			fAfter;
	float32			fCosine;

	psCorner = pcMesh->GetPosition(piCorners[iCorner]);
	sBefore = *pcMesh->GetPosition(piCorners[(iCorner + NUM_FACE_CORNERS - 1) % NUM_FACE_CORNERS]) - *psCorner;
	sAfter = *pcMesh->GetPosition(piCorners[(iCorner + 1) % NUM_FACE_CORNERS]) - *psCorner;
	fBefore = sBefore.Magnitude();
	fAfter = sAfter.Magnitude();
	*pfShorter = minf(fBefore, fAfter);
	if (*pfShorter == 0.0f)
	{
		return 0.0f;
	}
	fCosine = Float32Vec3Dot(&sBefore, &sAfter) / (fBefore * fAfter);
	return acosf(minf(maxf(fCosine, -1.0f), 1.0f));
}


//////////////////////////////////////////////////////////////////////////
//
// Each corner's normal, a unit, and its faces' shortest edge there.
//
//////////////////////////////////////////////////////////////////////////
static void MeshDisplaceMeasure(CArrayMeshDisplaceCorner* pasCorners, CMesh* pcMesh)
{
	SMeshDisplaceCorner*	psCorner;
	SFloat32Vec3			sFaceNormal;
	SFloat32Vec3			sNormal;
	int*					piCorners;
	float32					fAngle;
	float32					fShorter;
	int						iFace;
	int						iNumFaces;
	int						iNumCorners;
	int						iNormal;
	int						i;

	iNumCorners = pcMesh->NumCorners();
	pasCorners->Resize(iNumCorners);
	for (i = 0; i < iNumCorners; i++)
	{
		psCorner = pasCorners->Get(i);
		psCorner->sNormal.Init(0.0f, 0.0f, 0.0f);
		psCorner->fShortest = 0.0f;
	}

	iNumFaces = pcMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		MeshFaceAreaNormal(&sFaceNormal, pcMesh, iFace);
		sFaceNormal.Normalize();
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			fAngle = MeshDisplaceAngle(pcMesh, piCorners, i, &fShorter);
			if (fShorter == 0.0f)
			{
				continue;
			}
			iNormal = pcMesh->mcNormals.InUse() ? pcMesh->mcNormals.mcFaces.Get(iFace)->aiCornerNormals[i] : -1;
			sNormal = (iNormal >= 0) ? *pcMesh->mcNormals.mcNormals.Get(iNormal) : sFaceNormal;
			psCorner = pasCorners->Get(piCorners[i]);
			psCorner->sNormal = psCorner->sNormal + sNormal * fAngle;
			psCorner->fShortest = (psCorner->fShortest == 0.0f) ? fShorter : minf(psCorner->fShortest, fShorter);
		}
	}

	for (i = 0; i < iNumCorners; i++)
	{
		pasCorners->Get(i)->sNormal.Normalize();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The corner normals of a mesh whose corners have moved, from its faces.
// Those that shared one at a corner share the new one there, though the old
// one was used at other corners too.
//
//////////////////////////////////////////////////////////////////////////
static void MeshDisplaceMakeNormals(CMesh* pcOutput, CMesh* pcMesh)
{
	CMapMeshDisplaceNormals	miiNormals;
	CArrayLargeFloat32Vec3	asNormals;
	SFloat32Vec3*			psNormal;
	SFloat32Vec3			sFaceNormal;
	int*					piCorners;
	int*					piNormals;
	int*					piNew;
	int64					iKey;
	float32					fAngle;
	float32					fShorter;
	int						iFace;
	int						iNumFaces;
	int						i;
	lsize					u;
	bool					bNew;

	iNumFaces = pcMesh->NumFaces();
	pcOutput->mcNormals.RemoveCornerNormals(iNumFaces);
	miiNormals.Init();
	asNormals.Init();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pcOutput->GetFaceCorners(iFace);
		piNormals = pcMesh->mcNormals.mcFaces.Get(iFace)->aiCornerNormals;
		MeshFaceAreaNormal(&sFaceNormal, pcOutput, iFace);
		sFaceNormal.Normalize();
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			if (piNormals[i] < 0)
			{
				continue;
			}
			iKey = ((int64)piCorners[i] << 32) | piNormals[i];
			piNew = miiNormals.FindOrAdd(&iKey, &bNew);
			if (bNew)
			{
				*piNew = (int)asNormals.NumElements();
				asNormals.Add()->Init(0.0f, 0.0f, 0.0f);
			}
			fAngle = MeshDisplaceAngle(pcOutput, piCorners, i, &fShorter);
			psNormal = asNormals.Get(*piNew);
			*psNormal = *psNormal + sFaceNormal * fAngle;
			pcOutput->mcNormals.mcFaces.Get(iFace)->aiCornerNormals[i] = iNumFaces + *piNew;
		}
	}

	for (u = 0; u < asNormals.NumElements(); u++)
	{
		psNormal = asNormals.Get(u);
		psNormal->Normalize();
		pcOutput->AddNormal(psNormal->x, psNormal->y, psNormal->z);
	}
	asNormals.Kill();
	miiNormals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDisplace::Init(Ptr<CSolidTexture> pTexture, float32 fAmount)
{
	PreInit();

	mpTexture = pTexture;
	mapSlotTextures.Init();
	mfAmount = fAmount;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDisplace::Class(void)
{
	CMeshModifier::Class();
	M_Pointer(mpTexture);
	M_Embedded(mapSlotTextures);
	U_Float32(mfAmount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDisplace::SetTexture(Ptr<CSolidTexture> pTexture)
{
	mpTexture = pTexture;
}


void CMeshDisplace::AddSlotTexture(Ptr<CSolidTexture> pTexture) { mapSlotTextures.Add(pTexture); }


//////////////////////////////////////////////////////////////////////////
//
// The lowest slot of each corner's faces, a face with none being of the
// first; -1 for a corner of no face.
//
//////////////////////////////////////////////////////////////////////////
void CMeshDisplace::CornerSlots(CArrayLargeInt* paiSlots, CMesh* pcMesh)
{
	int*	piCorners;
	int*	piSlot;
	int		iSlot;
	int		iFace;
	int		i;

	paiSlots->Resize((lsize)pcMesh->NumCorners());
	paiSlots->SetArrayValues(-1);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		iSlot = pcMesh->mcMaterials.InUse() ? pcMesh->mcMaterials.mcFaces.GetValue(iFace) : 0;
		iSlot = (iSlot < 0) ? 0 : iSlot;
		piCorners = pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			piSlot = paiSlots->Get(piCorners[i]);
			if ((*piSlot == -1) || (iSlot < *piSlot))
			{
				*piSlot = iSlot;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshDisplace::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>					pOutput;
	CArrayMeshDisplaceCorner	asCorners;
	CArrayLargeFloat32Vec3		asPositions;
	CArrayLargeInt				aiSlots;
	SMeshDisplaceCorner*		psCorner;
	CSolidTexture*				pcTexture;
	SSolidSample				sSample;
	SFloat32Vec3				sPosition;
	int							i;
	int							iNumCorners;
	int							iSlot;
	bool						bSlots;

	bSlots = (mapSlotTextures.NumElements() > 0);
	if ((mpTexture.IsNull() && !bSlots) || (mfAmount == 0.0f) || (pMesh->NumFaces() == 0))
	{
		return pMesh;
	}

	aiSlots.Init();
	if (bSlots)
	{
		CornerSlots(&aiSlots, &pMesh);
	}
	asCorners.Init();
	MeshDisplaceMeasure(&asCorners, &pMesh);

	iNumCorners = pMesh->NumCorners();
	asPositions.Init();
	asPositions.Resize(iNumCorners);
	for (i = 0; i < iNumCorners; i++)
	{
		psCorner = asCorners.Get(i);
		sPosition = *pMesh->GetPosition(i);
		sSample.Init();
		pcTexture = &mpTexture;
		if (bSlots)
		{
			iSlot = aiSlots.GetValue(i);
			pcTexture = ((iSlot >= 0) && ((size)iSlot < mapSlotTextures.NumElements())) ? mapSlotTextures.GetPlain((size)iSlot) : NULL;
		}
		if (pcTexture != NULL)
		{
			pcTexture->Sample(&sPosition, &psCorner->sNormal, psCorner->fShortest, &sSample);
		}
		*asPositions.Get(i) = sPosition + psCorner->sNormal * (sSample.fHeight * mfAmount);
	}
	asCorners.Kill();
	aiSlots.Kill();

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->CopyFrom(&pMesh);
	pOutput->SetAllPositions(asPositions.GetData());
	asPositions.Kill();
	if (pMesh->mcNormals.InUse())
	{
		MeshDisplaceMakeNormals(&pOutput, &pMesh);
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshDisplace::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshDisplaceParameters) / sizeof(gasMeshDisplaceParameters[0]));
	return gasMeshDisplaceParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshDisplace::ReadParameter(int32 iIndex)
{
	return mfAmount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDisplace::WriteParameter(int32 iIndex, float64 fValue)
{
	mfAmount = (float32)fValue;
}
