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
#include "BaseLib/Float32Triangle.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "Surroundings.h"


#define SURROUNDINGS_RINGS	3
#define SURROUNDINGS_SKY	24			//All the rings' rays.
#define SURROUNDINGS_FAR	1.0e18f		//How far a ray to the sky goes.
#define SURROUNDINGS_PULL	2.0f		//So what hides half the sky, all of one side, pulls by about a half.


//The sky's rays, in rings.  An overcast sky is brighter overhead by the sine of the height.  Its bands of 30 degrees have a quarter, a half and
//a quarter of its light, so with rays in those numbers each ray is of as much as any other.
struct SSurroundingsRing
{
	int32	iRays;
	float32	fHeight;  //Degrees.
	float32	fTurn;  //Of its first ray, a share of the way to its second.
};


static const SSurroundingsRing gasSurroundingsRings[SURROUNDINGS_RINGS] =
{
	{ 6,	15.0f,	0.0f },
	{ 12,	45.0f,	0.25f },
	{ 6,	75.0f,	0.5f },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSurrounding::Init(CMesh* pcMesh, SFloat4x4* psPlace)
{
	int	i;

	PreInit();
	mpcMesh = pcMesh;
	masPositions.Init();
	masPositions.Resize(pcMesh->NumCorners());
	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		Float32Vec3TransformCoord(masPositions.Get(i), pcMesh->GetPosition(i), psPlace);
	}
	mcTree.Init();
	mcTree.Build(pcMesh, masPositions.GetData());
	PostInit();
}


//noinspection RepeatedExpression: the fields described, as each class describes its own.
void CSurrounding::Class(void)
{
	Transient();  //Made for one growth: never saved.
	U_Pointer(mpcMesh);
	U_Unknown(CArraySurroundingPositions, masPositions);
	U_Unknown(CMeshFaceTree, mcTree);
}


void CSurrounding::Free(void)
{
	mcTree.Kill();
	masPositions.Kill();
}


void SSurroundingsSun::Point(float32 fAround, float32 fHeight, float32 fItsShare)
{
	sTowards.Init(cosf(fHeight) * cosf(fAround), sinf(fHeight), cosf(fHeight) * sinf(fAround));
	fShare = fItsShare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSurroundings::Init(void)
{
	PreInit();
	mapMeshes.Init();
	PostInit();
}


//noinspection RepeatedExpression: the fields described, as each class describes its own.
void CSurroundings::Class(void)
{
	Transient();  //Made for one growth: never saved.
	M_Embedded(mapMeshes);
}


void CSurroundings::Free(void) {}
size CSurroundings::NumMeshes(void) { return mapMeshes.NumElements(); }


//One with no faces is in nothing's way.
void CSurroundings::Add(CMesh* pcMesh, SFloat4x4* psPlace)
{
	if (pcMesh->NumFaces() > 0)
	{
		mapMeshes.Add(OLMalloc<CSurrounding>(Lifetime(), pcMesh, psPlace));
	}
}


bool CSurroundings::IsBlocked(SFloat32Vec3* psPosition, float32 fFrom, SFloat32Vec3* psDirection)
{
	SFloat32Ray			sRay;
	SMeshFaceTreeQuery	sQuery;
	SMeshFaceTreeHit	sHit;
	SFloat32Vec3		sOrigin;
	CSurrounding*		pcMesh;
	size				i;

	sOrigin = *psPosition + *psDirection * fFrom;
	if (!sRay.Init(&sOrigin, psDirection))
	{
		return false;
	}
	sQuery.psRay = &sRay;
	sQuery.fFar = SURROUNDINGS_FAR;
	sQuery.bBackFaces = true;
	sQuery.paiTwoSided = NULL;
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pcMesh = &mapMeshes.Get(i);
		if (pcMesh->mcTree.Pick(&sQuery, pcMesh->mpcMesh, pcMesh->masPositions.GetData(), &sHit, NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The pull is only level: what's overhead dims a place and pushes nothing
// down.  It's by the sky alone, as with the sun behind something too it
// would be a pull where it's dark all round.
//
//////////////////////////////////////////////////////////////////////////
void CSurroundings::GetLight(SFloat32Vec3* psPosition, float32 fFrom, SSurroundingsSun* psSun, SSurroundingsLight* psLight)
{
	const SSurroundingsRing*	psRing;
	SFloat32Vec3				sDirection;
	float32						fShare;
	float32						fHeight;
	float32						fAround;
	int32						i;
	int32						j;

	psLight->fOpen = 1.0f;
	psLight->sPull.Zero();
	if (mapMeshes.NumElements() == 0)
	{
		return;
	}
	fShare = (1.0f - psSun->fShare) / SURROUNDINGS_SKY;
	for (i = 0; i < SURROUNDINGS_RINGS; i++)
	{
		psRing = &gasSurroundingsRings[i];
		fHeight = psRing->fHeight * N_PI / 180.0f;
		for (j = 0; j < psRing->iRays; j++)
		{
			fAround = (j + psRing->fTurn) * 2.0f * N_PI / psRing->iRays;
			sDirection.Init(cosf(fHeight) * cosf(fAround), sinf(fHeight), cosf(fHeight) * sinf(fAround));
			if (IsBlocked(psPosition, fFrom, &sDirection))
			{
				psLight->fOpen -= fShare;
				psLight->sPull -= sDirection * (SURROUNDINGS_PULL / SURROUNDINGS_SKY);
			}
		}
	}
	if ((psSun->fShare > 0.0f) && IsBlocked(psPosition, fFrom, &psSun->sTowards))
	{
		psLight->fOpen -= psSun->fShare;
	}
	psLight->fOpen = (psLight->fOpen > 0.001f) ? psLight->fOpen : 0.0f;  //All of it taken away leaves what rounding did.
	psLight->sPull.y = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Without bBackFaces, coming out of something from inside it isn't meeting
// it.
//
//////////////////////////////////////////////////////////////////////////
bool CSurroundings::Meets(SFloat32Vec3* psFrom, SFloat32Vec3* psTo, bool bBackFaces, SFloat32Vec3* psNormal, float32* pfDistance)
{
	SFloat32Ray			sRay;
	SMeshFaceTreeQuery	sQuery;
	SMeshFaceTreeHit	sHit;
	SFloat32Triangle	sTriangle;
	SFloat32Vec3		sAlong;
	SFloat32Vec3*		pasPositions;
	CSurrounding*		pcMesh;
	int*				piCorners;
	bool				bMet;
	size				i;

	sAlong = *psTo - *psFrom;
	sQuery.fFar = (float32)sAlong.Magnitude();
	if (sQuery.fFar <= 0.0f)
	{
		return false;
	}
	sAlong.Normalize();
	sRay.Init(psFrom, &sAlong);
	sQuery.psRay = &sRay;
	sQuery.bBackFaces = bBackFaces;
	sQuery.paiTwoSided = NULL;
	bMet = false;
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pcMesh = &mapMeshes.Get(i);
		pasPositions = pcMesh->masPositions.GetData();
		if (!pcMesh->mcTree.Pick(&sQuery, pcMesh->mpcMesh, pasPositions, &sHit, NULL))
		{
			continue;
		}
		bMet = true;
		sQuery.fFar = sHit.sHit.fDistance;
		piCorners = pcMesh->mpcMesh->GetFaceCorners(sHit.iFace);
		sTriangle.Init(&pasPositions[piCorners[0]], &pasPositions[piCorners[1]], &pasPositions[piCorners[2]]);
		if (!sTriangle.GetNormal(psNormal))
		{
			*psNormal = sAlong * -1.0f;  //A sliver is met end on.
		}
		if (Float32Vec3Dot(psNormal, &sAlong) > 0.0f)
		{
			*psNormal = *psNormal * -1.0f;
		}
	}
	if (bMet && (pfDistance != NULL))
	{
		*pfDistance = sQuery.fFar;
	}
	return bMet;
}


float32 CSurroundings::GetLowest(void)
{
	CSurrounding*	pcMesh;
	float32			fLowest;
	bool			bAny;
	size			i;
	lsize			u;

	fLowest = 0.0f;
	bAny = false;
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pcMesh = &mapMeshes.Get(i);
		for (u = 0; u < pcMesh->masPositions.NumElements(); u++)
		{
			fLowest = (!bAny || (pcMesh->masPositions.Get(u)->y < fLowest)) ? pcMesh->masPositions.Get(u)->y : fLowest;
			bAny = true;
		}
	}
	return fLowest;
}


bool CSurroundings::Nearest(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOn)
{
	SMeshFaceTreeNearest	sNearest;
	CSurrounding*			pcMesh;
	bool					bFound;
	size					i;

	bFound = false;
	for (i = 0; i < mapMeshes.NumElements(); i++)
	{
		pcMesh = &mapMeshes.Get(i);
		if (pcMesh->mcTree.Nearest(psPosition, fWithin, pcMesh->mpcMesh, pcMesh->masPositions.GetData(), &sNearest, NULL))
		{
			bFound = true;
			fWithin = sNearest.fDistance;
			*psOn = sNearest.sPoint;
		}
	}
	return bFound;
}
