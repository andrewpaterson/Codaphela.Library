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
#include "BaseLib/Noise.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "MeshGenerator.h"
#include "ShapeRock.h"


#define SHAPE_ROCK_TILT			0.35f	//The most a side of the block leans, across each axis, of a unit.
#define SHAPE_ROCK_NARROWEST	0.65f	//The block's shorter side across, of its longer, at the least.
#define SHAPE_ROCK_DEEPEST		0.62f	//How far out a cut is, of how far out the block's ellipsoid is that way: from this
#define SHAPE_ROCK_SHALLOWEST	0.97f	//to this.
#define SHAPE_ROCK_BLEND		0.6f	//How far the planes blend at no sharpness, of half its shortest side: more and a slab blends away.
#define SHAPE_ROCK_HEIGHT		0.25f	//How high a bump is at full roughness, of how far across it is.
#define SHAPE_ROCK_SLOPE		4.3f	//The noise's steepest, to a unit across.
#define SHAPE_ROCK_OCTAVES		5
#define SHAPE_ROCK_NEAR			(1e-4f)	//Of a unit block: a corner this far outside a plane is on it.


//What a rock's random numbers are for (GeneratorRandom).
enum EShapeRockRandom
{
	SRR_Narrow,
	SRR_Tilt,
	SRR_Cut,
	SRR_CutDepth,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeRock::Init(SShapeRock* psRock)
{
	int32	i;

	PreInit();
	CShape::Init();
	for (i = 0; i < SHAPE_ROCK_PLANES * 4; i++)
	{
		mafPlanes[i] = 0.0f;
	}
	miPlanes = 0;
	mfBlend = 0.0f;
	mfRoughSize = psRock->fRoughSize * psRock->fRadius;
	mfHeight = psRock->fRoughness * SHAPE_ROCK_HEIGHT * mfRoughSize;
	mfWidth = psRock->fWidth * psRock->fRadius;
	muiSeed = psRock->uiSeed;
	Cut(psRock);
	Fit(psRock);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeRock::Class(void)
{
	CShape::Class();
	U_Float32Array(mafPlanes, SHAPE_ROCK_PLANES * 4);
	U_Int32(miPlanes);
	U_Float32(mfBlend);
	U_Float32(mfHeight);
	U_Float32(mfRoughSize);
	U_Float32(mfWidth);
	U_UInt32(muiSeed);
	U_Unknown(SFloat32Bounds, msBounds);
}


void CShapeRock::Free(void) { CShape::Free(); }


void CShapeRock::AddPlane(SFloat32Vec3* psNormal, float32 fDistance)
{
	float32*	pfPlane;

	pfPlane = &mafPlanes[miPlanes * 4];
	pfPlane[0] = psNormal->x;
	pfPlane[1] = psNormal->y;
	pfPlane[2] = psNormal->z;
	pfPlane[3] = fDistance;
	miPlanes++;
}


//////////////////////////////////////////////////////////////////////////
//
// A block about a unit across each way from its middle, its sides leaning
// a little, and the planes that cut its corners off: each across a way
// even over a sphere, a share of the way out to the block's ellipsoid.
// Its flatness squashes it all.
//
//////////////////////////////////////////////////////////////////////////
void CShapeRock::Cut(SShapeRock* psRock)
{
	SFloat32Vec3	sHalves;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sOut;
	float32			fAround;
	float32			fAcross;
	float32			fDepth;
	int32			iAxis;
	int32			i;

	sHalves.Init(1.0f, 1.0f - psRock->fFlatness, GeneratorRandomBetween(SHAPE_ROCK_NARROWEST, 1.0f, psRock->uiSeed, SRR_Narrow));
	for (i = 0; i < SHAPE_ROCK_SIDES; i++)
	{
		iAxis = i / 2;
		sNormal.Init(GeneratorRandomBetween(-SHAPE_ROCK_TILT, SHAPE_ROCK_TILT, psRock->uiSeed, SRR_Tilt, i, 0),
					 GeneratorRandomBetween(-SHAPE_ROCK_TILT, SHAPE_ROCK_TILT, psRock->uiSeed, SRR_Tilt, i, 1),
					 GeneratorRandomBetween(-SHAPE_ROCK_TILT, SHAPE_ROCK_TILT, psRock->uiSeed, SRR_Tilt, i, 2));
		(&sNormal.x)[iAxis] = (i & 1) ? -1.0f : 1.0f;
		sNormal.Init(sNormal.x / sHalves.x, sNormal.y / sHalves.y, sNormal.z / sHalves.z);  //Leaning in the block before it's squashed.
		sNormal.Normalize();
		sOut.Init(sNormal.x * sHalves.x, sNormal.y * sHalves.y, sNormal.z * sHalves.z);
		AddPlane(&sNormal, (float32)sOut.Magnitude());
	}
	for (i = 0; (i < psRock->iCuts) && (i < SHAPE_ROCK_CUTS); i++)
	{
		sNormal.y = GeneratorRandomBetween(-1.0f, 1.0f, psRock->uiSeed, SRR_Cut, i, 0);
		fAround = GeneratorRandomBetween(0.0f, 2.0f * N_PI, psRock->uiSeed, SRR_Cut, i, 1);
		fAcross = sqrtf(maxf(0.0f, 1.0f - sNormal.y * sNormal.y));
		sNormal.Init(cosf(fAround) * fAcross / sHalves.x, sNormal.y / sHalves.y, sinf(fAround) * fAcross / sHalves.z);
		sNormal.Normalize();
		sOut.Init(sNormal.x * sHalves.x, sNormal.y * sHalves.y, sNormal.z * sHalves.z);
		fDepth = GeneratorRandomBetween(SHAPE_ROCK_DEEPEST, SHAPE_ROCK_SHALLOWEST, psRock->uiSeed, SRR_CutDepth, i);
		AddPlane(&sNormal, (float32)sOut.Magnitude() * fDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bounds of what the planes leave: of each point three of them meet
// at that's outside none of the others.
//
//////////////////////////////////////////////////////////////////////////
void CShapeRock::FindCorners(SFloat32Bounds* psDest)
{
	SFloat32Vec3	asNormals[SHAPE_ROCK_PLANES];
	SFloat32Vec3	sCross;
	SFloat32Vec3	sSecond;
	SFloat32Vec3	sThird;
	SFloat32Vec3	sCorner;
	float32			fAcross;
	int32			i;
	int32			j;
	int32			k;
	int32			iPlane;

	for (i = 0; i < miPlanes; i++)
	{
		asNormals[i].Init(mafPlanes[i * 4], mafPlanes[i * 4 + 1], mafPlanes[i * 4 + 2]);
	}
	psDest->Init();
	for (i = 0; i < miPlanes; i++)
	{
		for (j = i + 1; j < miPlanes; j++)
		{
			Float32Vec3Cross(&sCross, &asNormals[i], &asNormals[j]);
			for (k = j + 1; k < miPlanes; k++)
			{
				fAcross = Float32Vec3Dot(&sCross, &asNormals[k]);
				if (fabsf(fAcross) < SHAPE_ROCK_NEAR)
				{
					continue;
				}
				Float32Vec3Cross(&sSecond, &asNormals[j], &asNormals[k]);
				Float32Vec3Cross(&sThird, &asNormals[k], &asNormals[i]);
				sCorner = (sSecond * mafPlanes[i * 4 + 3] + sThird * mafPlanes[j * 4 + 3] + sCross * mafPlanes[k * 4 + 3]) / fAcross;
				for (iPlane = 0; iPlane < miPlanes; iPlane++)
				{
					if (Float32Vec3Dot(&asNormals[iPlane], &sCorner) > mafPlanes[iPlane * 4 + 3] + SHAPE_ROCK_NEAR)
					{
						break;
					}
				}
				if (iPlane == miPlanes)
				{
					psDest->Add(&sCorner);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the planes leave is moved to stand on its pivot and scaled so its
// longest side is twice the radius.  Its planes blend by a share of its
// shortest.
//
//////////////////////////////////////////////////////////////////////////
void CShapeRock::Fit(SShapeRock* psRock)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	SFloat32Vec3	sFoot;
	SFloat32Vec3	sNormal;
	float32			fScale;
	int32			i;

	FindCorners(&sBounds);
	sBounds.GetSize(&sSize);
	fScale = 2.0f * psRock->fRadius / maxf(maxf(sSize.x, sSize.y), sSize.z);
	mfBlend = (1.0f - psRock->fSharpness) * SHAPE_ROCK_BLEND * 0.5f * minf(minf(sSize.x, sSize.y), sSize.z) * fScale;
	sFoot.Init((sBounds.sMinimum.x + sBounds.sMaximum.x) * 0.5f, sBounds.sMinimum.y, (sBounds.sMinimum.z + sBounds.sMaximum.z) * 0.5f);
	for (i = 0; i < miPlanes; i++)
	{
		sNormal.Init(mafPlanes[i * 4], mafPlanes[i * 4 + 1], mafPlanes[i * 4 + 2]);
		mafPlanes[i * 4 + 3] = (mafPlanes[i * 4 + 3] - Float32Vec3Dot(&sNormal, &sFoot)) * fScale;
	}
	msBounds.sMinimum = (sBounds.sMinimum - sFoot) * fScale;
	msBounds.sMaximum = (sBounds.sMaximum - sFoot) * fScale;
	msBounds.sMinimum -= SFloat32Vec3(mfHeight, mfHeight, mfHeight);
	msBounds.sMaximum += SFloat32Vec3(mfHeight, mfHeight, mfHeight);
}


void CShapeRock::GetBounds(SFloat32Bounds* psDest) { *psDest = msBounds; }
float32 CShapeRock::Distance(SFloat32Vec3* psPosition) { return Find(psPosition, NULL); }
void CShapeRock::Gradient(SFloat32Vec3* psDest, SFloat32Vec3* psPosition) { Find(psPosition, psDest); }


//////////////////////////////////////////////////////////////////////////
//
// The distance, and its gradient if psGradient isn't NULL.  Two planes
// blend as a parabola where their distances are within mfBlend of each
// other, whose gradient is theirs blended by the same share.
//
//////////////////////////////////////////////////////////////////////////
float32 CShapeRock::Find(SFloat32Vec3* psPosition, SFloat32Vec3* psGradient)
{
	SFloat32Vec3	sGradient;
	SFloat32Vec3	sPlane;
	SFloat32Vec3	sNoise;
	SFloat32Vec3	sSlope;
	float32*		pfPlane;
	float32			fDistance;
	float32			fPlane;
	float32			fShare;
	float32			fLeast;
	int32			i;

	pfPlane = mafPlanes;
	fDistance = pfPlane[0] * psPosition->x + pfPlane[1] * psPosition->y + pfPlane[2] * psPosition->z - pfPlane[3];
	sGradient.Init(pfPlane[0], pfPlane[1], pfPlane[2]);
	for (i = 1; i < miPlanes; i++)
	{
		pfPlane += 4;
		fPlane = pfPlane[0] * psPosition->x + pfPlane[1] * psPosition->y + pfPlane[2] * psPosition->z - pfPlane[3];
		if (fPlane <= fDistance - mfBlend)
		{
			continue;
		}
		sPlane.Init(pfPlane[0], pfPlane[1], pfPlane[2]);
		if (fPlane >= fDistance + mfBlend)
		{
			fDistance = fPlane;
			sGradient = sPlane;
			continue;
		}
		fShare = 0.5f + 0.5f * (fPlane - fDistance) / mfBlend;
		fDistance = fDistance + (fPlane - fDistance) * fShare + mfBlend * fShare * (1.0f - fShare);
		if (psGradient != NULL)
		{
			sGradient = sGradient + (sPlane - sGradient) * fShare;
		}
	}

	if (mfHeight > 0.0f)
	{
		sNoise = *psPosition / mfRoughSize;
		fDistance -= mfHeight * FractalNoise(FN_Sum, &sNoise, muiSeed, SHAPE_ROCK_OCTAVES, mfWidth / mfRoughSize, (psGradient == NULL) ? NULL : &sSlope);
		if (psGradient != NULL)
		{
			sGradient = sGradient - sSlope * (mfHeight / mfRoughSize);
		}
		fLeast = 1.0f / (1.0f + mfHeight * SHAPE_ROCK_SLOPE / mfRoughSize);
		fDistance *= fLeast;
		sGradient = sGradient * fLeast;
	}
	if (psGradient != NULL)
	{
		*psGradient = sGradient;
	}
	return fDistance;
}

