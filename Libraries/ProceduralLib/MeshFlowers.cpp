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
#include <math.h>
#include "BaseLib/FloatHelper.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "MeshGenerator.h"
#include "MeshFlowers.h"


#define MESH_FLOWERS_SIDES			8	//A centre's.
#define MESH_FLOWERS_CORNERS		(MESH_FLOWERS_SIDES * 2 + 2)	//Its top, a ring, its edge, and its bottom.
#define MESH_FLOWERS_CENTRE_FACES	(MESH_FLOWERS_SIDES * 4)
#define MESH_FLOWERS_RING			0.6f	//How far out the ring is,
#define MESH_FLOWERS_RING_UP		0.38f	//and up, in the centre's radius,
#define MESH_FLOWERS_UP				0.5f	//and its top,
#define MESH_FLOWERS_DOWN			0.35f	//and how far down its bottom is.
#define MESH_FLOWERS_DISC			0.45f	//The disc's radius in its sheet's image, a share of the image's side.
#define MESH_FLOWERS_FINER			0.5f
#define MESH_FLOWERS_ALONG			0.001f	//A face and a way less across each other than this are the same way.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetMeshFlowerSettings(SFlower* psFlower, CMeshGenerator* pcGenerator, int32 iFirst)
{
	psFlower->iPetals = (int32)pcGenerator->GetParameterValue(iFirst + MFS_Petals);
	psFlower->iRings = (int32)pcGenerator->GetParameterValue(iFirst + MFS_Rings);
	psFlower->fOpen = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Open) * GENERATOR_RADIANS;
	psFlower->fInnerOpen = (float32)pcGenerator->GetParameterValue(iFirst + MFS_InnerOpen) * GENERATOR_RADIANS;
	psFlower->fInnerSize = (float32)pcGenerator->GetParameterValue(iFirst + MFS_InnerSize);
	psFlower->fCentre = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Centre);
	psFlower->sPetal.Init();
	psFlower->sPetal.fWidth = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Width);
	psFlower->sPetal.fWidest = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Widest);
	psFlower->sPetal.fPoint = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Point);
	psFlower->sPetal.fFold = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Fold) * GENERATOR_RADIANS;
	psFlower->sPetal.fCurl = (float32)pcGenerator->GetParameterValue(iFirst + MFS_Curl) * GENERATOR_RADIANS;
	psFlower->sPetal.iRows = (int32)pcGenerator->GetParameterValue(iFirst + MFS_Rows);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::Init(CMeshPart* pcPart, SFlower* psFlower, uint32 uiSeed, int32 iPetalSheet, int32 iCentreSheet)
{
	mpcPart = pcPart;
	msFlower = *psFlower;
	mcPetals.Init(pcPart, &psFlower->sPetal, uiSeed);
	miCentreUVs = pcPart->NumUVs();
	AddCentreUVs(pcPart->GetMesh());
	miPetalSheet = iPetalSheet;
	miCentreSheet = iCentreSheet;
}


void CMeshFlowers::Kill(void) { mcPetals.Kill(); }


static int32 NumFacesWith(SFlower* psFlower, int32 iPetalFaces) { return psFlower->iPetals * psFlower->iRings * iPetalFaces + ((psFlower->fCentre > 0.0f) ? MESH_FLOWERS_CENTRE_FACES : 0); }
int32 CMeshFlowers::NumLeafFaces(void) { return NumFacesWith(&msFlower, mcPetals.NumLeafFaces()); }
int32 CMeshFlowers::NumFlowerFaces(SFlower* psFlower, uint32 uiSeed)
{
	CLeaf	cPetal;
	int32	iFaces;

	cPetal.Init(&psFlower->sPetal, uiSeed, 0);
	iFaces = NumFacesWith(psFlower, (int32)cPetal.NumFaces());
	cPetal.Kill();
	return iFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::AddLeaf(SMeshLeaf* psPlace)
{
	SFloat32Vec3	sSide;
	SFloat32Vec3	sOther;
	int32			iRing;
	int				iFace;

	Float32Vec3Cross(&sSide, &psPlace->sAlong, &psPlace->sFace);
	if (sSide.Magnitude() < MESH_FLOWERS_ALONG)
	{
		sOther.Init((fabsf(psPlace->sAlong.x) < 0.7f) ? 1.0f : 0.0f, 0.0f, (fabsf(psPlace->sAlong.x) < 0.7f) ? 0.0f : 1.0f);
		Float32Vec3Cross(&sSide, &psPlace->sAlong, &sOther);
	}
	sSide.Normalize();

	iFace = mpcPart->GetMesh()->NumFaces();
	for (iRing = 0; iRing < msFlower.iRings; iRing++)
	{
		AddRing(psPlace, &sSide, iRing);
	}
	CMeshGenerator::GiveSlot(mpcPart->GetEditor(), iFace, miPetalSheet);
	if (msFlower.fCentre > 0.0f)
	{
		iFace = mpcPart->GetMesh()->NumFaces();
		AddCentre(psPlace, &sSide);
		CMeshGenerator::GiveSlot(mpcPart->GetEditor(), iFace, miCentreSheet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The outer ring is the first, and the rest are within it.  A petal faces the
// way the flower does as far as it can, so one that curls does so outwards.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::AddRing(SMeshLeaf* psPlace, SFloat32Vec3* psSide, int32 iRing)
{
	SMeshLeaf		sPetal;
	SFloat32Vec3	sOut;
	float32			fIn;
	float32			fOpen;
	int32			i;

	fIn = (msFlower.iRings == 1) ? 0.0f : (float32)iRing / (msFlower.iRings - 1);
	fOpen = msFlower.fOpen + (msFlower.fInnerOpen - msFlower.fOpen) * fIn;
	sPetal.fSize = psPlace->fSize * (1.0f + (msFlower.fInnerSize - 1.0f) * fIn);
	for (i = 0; i < msFlower.iPetals; i++)
	{
		Float32Vec3RotateAboutNormalisedAxis(&sOut, *psSide, 2.0f * N_PI * (i + iRing * 0.5f) / msFlower.iPetals, psPlace->sAlong);
		sPetal.sFoot = psPlace->sFoot + sOut * (msFlower.fCentre * psPlace->fSize);
		sPetal.sAlong = psPlace->sAlong * cosf(fOpen) + sOut * sinf(fOpen);
		sPetal.sFace = psPlace->sAlong * sinf(fOpen) - sOut * cosf(fOpen);
		sPetal.iVariant = (psPlace->iVariant + i + iRing) % LEAF_VARIANTS;
		mcPetals.AddLeaf(&sPetal);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A centre's corners, of one 1 across its middle facing z: its top, its
// ring, its edge, and its bottom.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::GetCentreCorner(SFloat32Vec3* psPosition, int32 iCorner)
{
	float32	fAround;
	float32	fOut;

	if ((iCorner == 0) || (iCorner == MESH_FLOWERS_CORNERS - 1))
	{
		psPosition->Init(0.0f, 0.0f, (iCorner == 0) ? MESH_FLOWERS_UP : -MESH_FLOWERS_DOWN);
		return;
	}
	fAround = 2.0f * N_PI * ((iCorner - 1) % MESH_FLOWERS_SIDES) / MESH_FLOWERS_SIDES;
	fOut = (iCorner <= MESH_FLOWERS_SIDES) ? MESH_FLOWERS_RING : 1.0f;
	psPosition->Init(cosf(fAround) * fOut, sinf(fAround) * fOut, (iCorner <= MESH_FLOWERS_SIDES) ? MESH_FLOWERS_RING_UP : 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Anticlockwise from outside: round its top, two a side between its ring
// and its edge, and round its bottom.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::GetCentreFace(int32* piCorners, int32 iFace)
{
	int32	iSide;
	int32	iNext;

	iSide = iFace % MESH_FLOWERS_SIDES;
	iNext = (iSide + 1) % MESH_FLOWERS_SIDES;
	switch (iFace / MESH_FLOWERS_SIDES)
	{
	case 0:
		piCorners[0] = 0;
		piCorners[1] = 1 + iSide;
		piCorners[2] = 1 + iNext;
		break;
	case 1:
		piCorners[0] = 1 + iSide;
		piCorners[1] = 1 + MESH_FLOWERS_SIDES + iSide;
		piCorners[2] = 1 + MESH_FLOWERS_SIDES + iNext;
		break;
	case 2:
		piCorners[0] = 1 + iSide;
		piCorners[1] = 1 + MESH_FLOWERS_SIDES + iNext;
		piCorners[2] = 1 + iNext;
		break;
	default:
		piCorners[0] = MESH_FLOWERS_CORNERS - 1;
		piCorners[1] = 1 + MESH_FLOWERS_SIDES + iNext;
		piCorners[2] = 1 + MESH_FLOWERS_SIDES + iSide;
		break;
	}
}


//Its bottom is seen from under it and has the image's middle, as its top has.
void CMeshFlowers::AddCentreUVs(CMesh* pcMesh)
{
	SFloat32Vec3	sPosition;
	int32			i;

	for (i = 0; i < MESH_FLOWERS_CORNERS; i++)
	{
		GetCentreCorner(&sPosition, i);
		pcMesh->AddUV(0.5f + sPosition.x * MESH_FLOWERS_DISC, 0.5f + sPosition.y * MESH_FLOWERS_DISC);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A corner's normal is the way it is from its middle, near enough for so
// low a dome.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFlowers::AddCentre(SMeshLeaf* psPlace, SFloat32Vec3* psSide)
{
	SFloat32Vec3	sOther;
	SFloat32Vec3	sCorner;
	SFloat32Vec3	sTurned;
	SFloat32Vec3	sPosition;
	int32			aiCorners[NUM_FACE_CORNERS];
	int32			iFirst;
	int32			i;

	Float32Vec3Cross(&sOther, &psPlace->sAlong, psSide);
	iFirst = mpcPart->GetMesh()->NumCorners();
	for (i = 0; i < MESH_FLOWERS_CORNERS; i++)
	{
		GetCentreCorner(&sCorner, i);
		sTurned = *psSide * sCorner.x + sOther * sCorner.y + psPlace->sAlong * sCorner.z;
		sPosition = psPlace->sFoot + sTurned * (msFlower.fCentre * psPlace->fSize);
		sTurned.Normalize();
		mpcPart->AddCorner(&sPosition, &sTurned);
	}
	for (i = 0; i < MESH_FLOWERS_CENTRE_FACES; i++)
	{
		GetCentreFace(aiCorners, i);
		mpcPart->AddFace(iFirst + aiCorners[0], iFirst + aiCorners[1], iFirst + aiCorners[2], miCentreUVs + aiCorners[0], miCentreUVs + aiCorners[1], miCentreUVs + aiCorners[2]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its top alone, pressed flat.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshSheet> CMeshFlowers::MakeCentreSheet(ELifetime eLifetime)
{
	Ptr<CMeshSheet>	pSheet;
	CMesh*			pcMesh;
	SFloat32Vec3	sPosition;
	int32			aiCorners[NUM_FACE_CORNERS];
	int32			i;

	pSheet = OLMalloc<CMeshSheet>(eLifetime, 1.0f / MESH_FLOWERS_DISC, 1.0f / MESH_FLOWERS_DISC, MESH_FLOWERS_FINER);
	pcMesh = &pSheet->mpMesh;
	AddCentreUVs(pcMesh);
	for (i = 0; i < MESH_FLOWERS_CORNERS - 1; i++)
	{
		GetCentreCorner(&sPosition, i);
		sPosition.z = 0.0f;
		pcMesh->AddCorner(&sPosition);
	}
	for (i = 0; i < MESH_FLOWERS_SIDES * 3; i++)
	{
		GetCentreFace(aiCorners, i);
		pSheet->AddFace(aiCorners[0], aiCorners[1], aiCorners[2]);
	}
	return pSheet;
}

