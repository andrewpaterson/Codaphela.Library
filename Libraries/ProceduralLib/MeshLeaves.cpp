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
#include "BaseLib/Atomic.h"
#include "BaseLib/FloatHelper.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "MeshGenerator.h"
#include "MeshLeaves.h"


#define MESH_LEAVES_GAP		0.06f	//Round each variant in the sheet, in its length.
#define MESH_LEAVES_APART	3.0f	//How far apart variants are where their texture's read.
#define MESH_LEAVES_FINER	2.0f
#define MESH_LEAVES_NARROWEST	0.15f	//One narrower has as much of the sheet's image across as one this wide, or it would be between its texels.
#define MESH_LEAVES_ALONG	0.001f	//A face and a way less across each other than this are the same way.
#define MESH_LEAVES_LARGER	2.5f	//The most a leaf's size is multiplied by when there are fewer.
#define MESH_LEAVES_DEGREES	(N_PI / 180.0f)


//What a leaf's random numbers are for.
enum EMeshLeavesRandom
{
	ERN_Kept = 2000,
	ERN_Variant,
	ERN_Size,
	ERN_Angle,
	ERN_Turn,
	ERN_Droop,
	ERN_FaceX,
	ERN_FaceZ,
};


//The variants, and how large a cell all of them fit.
void CMeshLeaves::MakeLeaves(CLeaf* pacLeaves, SLeaf* psLeaf, uint32 uiSeed, SMeshLeafCell* psCell)
{
	float32	fReach;
	float32	fFrom;
	float32	fTo;
	float32	fWidest;
	float32	fLowest;
	float32	fHighest;
	int32	i;

	fWidest = 0.0f;
	fLowest = 0.0f;
	fHighest = 1.0f;
	for (i = 0; i < LEAF_VARIANTS; i++)
	{
		pacLeaves[i].Init(psLeaf, uiSeed, i);
		pacLeaves[i].GetExtent(&fReach, &fFrom, &fTo);
		fWidest = maxf(fWidest, fReach);
		fLowest = minf(fLowest, fFrom);
		fHighest = maxf(fHighest, fTo);
	}
	psCell->fWidth = 2.0f * (fWidest + MESH_LEAVES_GAP);
	psCell->fHeight = fHighest - fLowest + 2.0f * MESH_LEAVES_GAP;
	psCell->fFoot = MESH_LEAVES_GAP - fLowest;
	psCell->fFiner = maxf(1.0f, MESH_LEAVES_NARROWEST / (2.0f * fWidest));
}


//A variant's corners, pressed flat, in its cell of the sheet.
void CMeshLeaves::AddUVs(CMesh* pcMesh, CLeaf* pcLeaf, int32 iVariant, SMeshLeafCell* psCell)
{
	SLeafCorner*	psCorner;
	size			i;

	for (i = 0; i < pcLeaf->NumCorners(); i++)
	{
		psCorner = pcLeaf->GetCorner(i);
		pcMesh->AddUV((iVariant + 0.5f + psCorner->fAcross / psCell->fWidth) / LEAF_VARIANTS, (psCorner->fAlong + psCell->fFoot) / psCell->fHeight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshLeaves::Init(CMeshPart* pcPart, SLeaf* psLeaf, uint32 uiSeed)
{
	SMeshLeafCell	sCell;
	int32			i;

	mpcPart = pcPart;
	MakeLeaves(macLeaves, psLeaf, uiSeed, &sCell);
	for (i = 0; i < LEAF_VARIANTS; i++)
	{
		maiUVs[i] = pcPart->NumUVs();
		AddUVs(pcPart->GetMesh(), &macLeaves[i], i, &sCell);
	}
}


void CMeshLeaves::Kill(void)
{
	int32	i;

	for (i = 0; i < LEAF_VARIANTS; i++)
	{
		macLeaves[i].Kill();
	}
}


int32 CMeshLeaves::NumLeafFaces(void) { return (int32)macLeaves[0].NumFaces() * 2; }


//////////////////////////////////////////////////////////////////////////
//
// The share of iAll leaves to add so they have about iMostFaces faces, and
// how many times larger each is, so as much of the plant is covered.
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshLeaves::ShareKept(int64 iAll, int32 iMostFaces, float32* pfLarger)
{
	float32	fKept;

	*pfLarger = 1.0f;
	if ((iAll <= 0) || (iMostFaces <= 0))
	{
		return 0.0f;
	}
	fKept = minf((float32)iMostFaces / ((float32)iAll * NumLeafFaces()), 1.0f);
	*pfLarger = minf(sqrtf(1.0f / fKept), MESH_LEAVES_LARGER);
	return fKept;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetMeshLeafSettings(SLeaf* psLeaf, CMeshGenerator* pcGenerator, int32 iFirst)
{
	psLeaf->fWidth = (float32)pcGenerator->GetParameterValue(iFirst);
	psLeaf->fWidest = (float32)pcGenerator->GetParameterValue(iFirst + 1);
	psLeaf->fPoint = (float32)pcGenerator->GetParameterValue(iFirst + 2);
	psLeaf->iLobes = (int32)pcGenerator->GetParameterValue(iFirst + 3);
	psLeaf->fLobeDepth = (float32)pcGenerator->GetParameterValue(iFirst + 4);
	psLeaf->iLeaflets = (int32)pcGenerator->GetParameterValue(iFirst + 5);
	psLeaf->fFold = (float32)pcGenerator->GetParameterValue(iFirst + 6) * MESH_LEAVES_DEGREES;
	psLeaf->fCurl = (float32)pcGenerator->GetParameterValue(iFirst + 7) * MESH_LEAVES_DEGREES;
	psLeaf->iRows = (int32)pcGenerator->GetParameterValue(iFirst + 8);
}


//////////////////////////////////////////////////////////////////////////
//
// Its face is turned as little as takes it off the way it goes.  One whose
// face is the way it goes has any face across it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshLeaves::AddLeaf(SMeshLeaf* psPlace)
{
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sOut;

	Float32Vec3Cross(&sAcross, &psPlace->sAlong, &psPlace->sFace);
	if (sAcross.Magnitude() < MESH_LEAVES_ALONG)
	{
		sOut.Init((fabsf(psPlace->sAlong.x) < 0.7f) ? 1.0f : 0.0f, 0.0f, (fabsf(psPlace->sAlong.x) < 0.7f) ? 0.0f : 1.0f);
		Float32Vec3Cross(&sAcross, &psPlace->sAlong, &sOut);
	}
	sAcross.Normalize();
	Float32Vec3Cross(&sOut, &sAcross, &psPlace->sAlong);
	AddSide(&macLeaves[psPlace->iVariant], psPlace, &sAcross, &sOut, false);
	AddSide(&macLeaves[psPlace->iVariant], psPlace, &sAcross, &sOut, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The last leaf, after those round the joint, is an end's.  A leaf faces
// between up and the way its stem goes, as they do.
//
//////////////////////////////////////////////////////////////////////////
void CMeshLeaves::PlaceLeaf(SMeshLeaf* psDest, SGrowthPoint* psPoint, SMeshFoliage* psFoliage, int32 iLeaf)
{
	SFloat32Vec3	sSide;
	float32			fAngle;

	psDest->iVariant = (int32)(GeneratorRandom(psFoliage->uiSeed, ERN_Variant, psPoint->iNumber, iLeaf) * LEAF_VARIANTS);
	psDest->fSize = psFoliage->fSize * GeneratorRandomBetween(0.7f, 1.1f, psFoliage->uiSeed, ERN_Size, psPoint->iNumber, iLeaf);
	psDest->sFoot = psPoint->sPosition;
	psDest->sAlong = psPoint->sDirection;
	if (iLeaf < psFoliage->iPerJoint)
	{
		fAngle = (iLeaf + GeneratorRandomBetween(-0.15f, 0.15f, psFoliage->uiSeed, ERN_Turn, psPoint->iNumber, iLeaf)) * 2.0f * N_PI / psFoliage->iPerJoint;
		Float32Vec3RotateAboutNormalisedAxis(&sSide, psPoint->sSide, fAngle, psPoint->sDirection);
		psDest->sFoot += sSide * psPoint->fRadius;
		fAngle = psFoliage->fAngle * GeneratorRandomBetween(0.8f, 1.2f, psFoliage->uiSeed, ERN_Angle, psPoint->iNumber, iLeaf);
		psDest->sAlong = psPoint->sDirection * cosf(fAngle) + sSide * sinf(fAngle);
	}
	psDest->sAlong.y -= psFoliage->fDroop * GeneratorRandomBetween(0.5f, 1.5f, psFoliage->uiSeed, ERN_Droop, psPoint->iNumber, iLeaf);
	psDest->sAlong.Normalize();
	psDest->sFace = psPoint->sDirection;
	psDest->sFace.x += GeneratorRandomBetween(-0.4f, 0.4f, psFoliage->uiSeed, ERN_FaceX, psPoint->iNumber, iLeaf);
	psDest->sFace.y += 1.0f;
	psDest->sFace.z += GeneratorRandomBetween(-0.4f, 0.4f, psFoliage->uiSeed, ERN_FaceZ, psPoint->iNumber, iLeaf);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one is kept where there are too many is by its own number, so
// with fewer allowed the ones there are were among those with more.
//
//////////////////////////////////////////////////////////////////////////
void CMeshLeaves::AddFoliage(CGrowth* pcGrowth, SMeshFoliage* psFoliage, int32* piStop)
{
	SMeshFoliage	sFoliage;
	SMeshLeaf		sLeaf;
	SGrowthPoint*	psPoint;
	float32			fKept;
	float32			fLarger;
	int64			iAll;
	int32			iFrom;
	int32			iLeaves;
	int32			iLeaf;
	lsize			u;

	iFrom = pcGrowth->GetYear() - psFoliage->iYears;
	iFrom = (iFrom < 0) ? 0 : iFrom;
	iAll = 0;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		iAll += (psPoint->iYear > iFrom) ? psFoliage->iPerJoint + ((psPoint->iNext == -1) ? 1 : 0) : 0;
	}
	fKept = (psFoliage->iPerJoint == 0) ? 0.0f : ShareKept(iAll, psFoliage->iMostFaces, &fLarger);
	if (fKept == 0.0f)
	{
		return;
	}
	sFoliage = *psFoliage;
	sFoliage.fSize *= fLarger;

	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		if (psPoint->iYear <= iFrom)
		{
			continue;
		}
		if ((piStop != NULL) && (AtomicLoad(piStop) != 0))
		{
			break;
		}
		iLeaves = sFoliage.iPerJoint + ((psPoint->iNext == -1) ? 1 : 0);
		for (iLeaf = 0; iLeaf < iLeaves; iLeaf++)
		{
			if (GeneratorRandom(sFoliage.uiSeed, ERN_Kept, psPoint->iNumber, iLeaf) < fKept)
			{
				PlaceLeaf(&sLeaf, psPoint, &sFoliage, iLeaf);
				AddLeaf(&sLeaf);
			}
		}
	}
}


void CMeshLeaves::AddSide(CLeaf* pcLeaf, SMeshLeaf* psPlace, SFloat32Vec3* psAcross, SFloat32Vec3* psOut, bool bBack)
{
	SLeafCorner*	psCorner;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	int*			piFace;
	int32			iFirst;
	int32			iUV;
	size			i;

	iFirst = mpcPart->GetMesh()->NumCorners();
	iUV = maiUVs[psPlace->iVariant];
	for (i = 0; i < pcLeaf->NumCorners(); i++)
	{
		psCorner = pcLeaf->GetCorner(i);
		sPosition = *psAcross * psCorner->sPosition.x + psPlace->sAlong * psCorner->sPosition.y + *psOut * psCorner->sPosition.z;
		sPosition = sPosition * psPlace->fSize + psPlace->sFoot;
		sNormal = *psAcross * psCorner->sNormal.x + psPlace->sAlong * psCorner->sNormal.y + *psOut * psCorner->sNormal.z;
		if (bBack)
		{
			sNormal *= -1.0f;
		}
		mpcPart->AddCorner(&sPosition, &sNormal);
	}
	for (i = 0; i < pcLeaf->NumFaces(); i++)
	{
		piFace = pcLeaf->GetFace(i);
		if (bBack)
		{
			mpcPart->AddFace(iFirst + piFace[0], iFirst + piFace[2], iFirst + piFace[1], iUV + piFace[0], iUV + piFace[2], iUV + piFace[1]);
		}
		else
		{
			mpcPart->AddFace(iFirst + piFace[0], iFirst + piFace[1], iFirst + piFace[2], iUV + piFace[0], iUV + piFace[1], iUV + piFace[2]);
		}
	}
}


Ptr<CMeshSheet> CMeshLeaves::MakeSheet(ELifetime eLifetime, SLeaf* psLeaf, uint32 uiSeed)
{
	Ptr<CMeshSheet>		pSheet;
	CLeaf				acLeaves[LEAF_VARIANTS];
	SLeafCorner*		psCorner;
	CMesh*				pcMesh;
	SFloat32Vec3		sPosition;
	int*				piFace;
	SMeshLeafCell		sCell;
	int					iFirst;
	int32				iVariant;
	size				i;
	int					iFace;
	int					j;

	MakeLeaves(acLeaves, psLeaf, uiSeed, &sCell);
	pSheet = OLMalloc<CMeshSheet>(eLifetime, sCell.fWidth * sCell.fFiner * LEAF_VARIANTS, sCell.fHeight, MESH_LEAVES_FINER);
	pcMesh = &pSheet->mpMesh;
	for (iVariant = 0; iVariant < LEAF_VARIANTS; iVariant++)
	{
		iFirst = pcMesh->NumCorners();
		AddUVs(pcMesh, &acLeaves[iVariant], iVariant, &sCell);
		for (i = 0; i < acLeaves[iVariant].NumCorners(); i++)
		{
			psCorner = acLeaves[iVariant].GetCorner(i);
			sPosition.Init(psCorner->fAcross, psCorner->fAlong, iVariant * MESH_LEAVES_APART);
			pcMesh->AddCorner(&sPosition);
		}
		for (i = 0; i < acLeaves[iVariant].NumFaces(); i++)
		{
			piFace = acLeaves[iVariant].GetFace(i);
			pcMesh->AddFace(iFirst + piFace[0], iFirst + piFace[1], iFirst + piFace[2]);
			iFace = pcMesh->NumFaces() - 1;
			for (j = 0; j < NUM_FACE_CORNERS; j++)
			{
				pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace)->aiUVs[j] = iFirst + piFace[j];
			}
		}
		acLeaves[iVariant].Kill();
	}
	return pSheet;
}
