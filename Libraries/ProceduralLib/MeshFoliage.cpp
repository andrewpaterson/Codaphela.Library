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
#include "Leaf.h"
#include "MeshGenerator.h"
#include "MeshFoliage.h"


#define MESH_FOLIAGE_LARGER	2.5f	//The most a leaf's size is multiplied by when there are fewer.
#define MESH_FOLIAGE_OFF		0.4f	//How far one of a stem that holds something stands off it.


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
	ERN_Shoot,
};


//////////////////////////////////////////////////////////////////////////
//
// The share of iAll leaves to add so they have about iMostFaces faces, and
// how many times larger each is, so as much of the plant is covered.
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshFoliage::ShareKept(int64 iAll, int32 iMostFaces, float32* pfLarger)
{
	float32	fKept;

	*pfLarger = 1.0f;
	if ((iAll <= 0) || (iMostFaces <= 0))
	{
		return 0.0f;
	}
	fKept = minf((float32)iMostFaces / ((float32)iAll * NumLeafFaces()), 1.0f);
	*pfLarger = minf(sqrtf(1.0f / fKept), MESH_FOLIAGE_LARGER);
	return fKept;
}


//////////////////////////////////////////////////////////////////////////
//
// A shoot has them at every joint or at none, by the number of its first.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshFoliage::HasLeaves(CGrowth* pcGrowth, SGrowthPoint* psPoint, SMeshFoliage* psFoliage)
{
	SGrowthPoint*	psFirst;
	SGrowthPoint*	psParent;

	if ((psPoint->iYear == 0) || (psPoint->iYear <= pcGrowth->GetYear() - psFoliage->iYears))
	{
		return false;
	}
	if (psFoliage->fShoots >= 1.0f)
	{
		return true;
	}
	psFirst = psPoint;
	while (psFirst->iParent != -1)
	{
		psParent = pcGrowth->GetPoint(psFirst->iParent);
		if ((psParent->iYear != psPoint->iYear) || (psParent->iNext == -1) || (pcGrowth->GetPoint(psParent->iNext) != psFirst))
		{
			break;
		}
		psFirst = psParent;
	}
	return GeneratorRandom(psFoliage->uiSeed, ERN_Shoot, psFirst->iNumber, 0) < psFoliage->fShoots;
}


//////////////////////////////////////////////////////////////////////////
//
// The last leaf, after those round the joint, is an end's.  A leaf faces
// between up and the way its stem goes, as they do.  One of a stem that
// holds something is on the side away from that, and faces away from it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshFoliage::PlaceLeaf(SMeshLeaf* psDest, SGrowthPoint* psPoint, SMeshFoliage* psFoliage, int32 iLeaf)
{
	SFloat32Vec3	sSide;
	float32			fAngle;
	float32			fIn;

	psDest->iVariant = (int32)(GeneratorRandom(psFoliage->uiSeed, ERN_Variant, psPoint->iNumber, iLeaf) * LEAF_VARIANTS);
	psDest->fSize = psFoliage->fSize * GeneratorRandomBetween(0.7f, 1.1f, psFoliage->uiSeed, ERN_Size, psPoint->iNumber, iLeaf);
	psDest->sFoot = psPoint->sPosition;
	psDest->sAlong = psPoint->sDirection;
	if (iLeaf < psFoliage->iPerJoint)
	{
		fAngle = (iLeaf + GeneratorRandomBetween(-0.15f, 0.15f, psFoliage->uiSeed, ERN_Turn, psPoint->iNumber, iLeaf)) * 2.0f * N_PI / psFoliage->iPerJoint;
		Float32Vec3RotateAboutNormalisedAxis(&sSide, psPoint->sSide, fAngle, psPoint->sDirection);
		fIn = Float32Vec3Dot(&sSide, &psPoint->sOff);
		if (fIn < 0.0f)
		{
			sSide -= psPoint->sOff * (2.0f * fIn);
		}
		psDest->sFoot += sSide * psPoint->fRadius;
		fAngle = psFoliage->fAngle * GeneratorRandomBetween(0.8f, 1.2f, psFoliage->uiSeed, ERN_Angle, psPoint->iNumber, iLeaf);
		psDest->sAlong = psPoint->sDirection * cosf(fAngle) + sSide * sinf(fAngle);
	}
	psDest->sAlong.y -= psFoliage->fDroop * GeneratorRandomBetween(0.5f, 1.5f, psFoliage->uiSeed, ERN_Droop, psPoint->iNumber, iLeaf);
	psDest->sAlong += psPoint->sOff * MESH_FOLIAGE_OFF;
	psDest->sAlong.Normalize();
	psDest->sFace = (psPoint->sOff.SquareMagnitude() > 0.0f) ? psPoint->sOff * 2.0f : psPoint->sDirection;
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
void CMeshFoliage::AddFoliage(CGrowth* pcGrowth, SMeshFoliage* psFoliage, int32* piStop)
{
	SMeshFoliage	sFoliage;
	SMeshLeaf		sLeaf;
	SGrowthPoint*	psPoint;
	float32			fKept;
	float32			fLarger;
	int64			iAll;
	int32			iLeaves;
	int32			iLeaf;
	lsize			u;

	iAll = 0;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		iAll += HasLeaves(pcGrowth, psPoint, psFoliage) ? psFoliage->iPerJoint + ((psPoint->iNext == -1) ? 1 : 0) : 0;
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
		if (!HasLeaves(pcGrowth, psPoint, psFoliage))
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

