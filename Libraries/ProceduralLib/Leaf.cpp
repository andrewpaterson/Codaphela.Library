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
#include "MeshGenerator.h"
#include "Leaf.h"


#define LEAF_STALK			0.02f	//Half the stalk leaflets are on is across, at its foot.
#define LEAF_STALK_BEND		0.35f	//The most a row of it bends.
#define LEAF_FIRST			0.12f	//Where along it the first leaflets are.
#define LEAF_FORWARD		0.35f	//How far along a leaflet goes for each unit it goes out.
#define LEAF_LEAFLET_WIDE	0.8f	//Half of how much of the room each leaflet has it fills, on either side,
#define LEAF_SHORTEST		0.35f	//and at most this share of how far out it goes, so it's longer than wide.
#define LEAF_STRAIGHT		0.001f	//Radians: one bent less is straight.


//What a leaf's random numbers are for.
enum ELeafRandom
{
	LRN_Width = 200,
	LRN_Depth,
	LRN_Fold,
	LRN_Curl,
};


void SLeaf::Init(void)
{
	fWidth = 0.5f;
	fWidest = 0.45f;
	fPoint = 1.0f;
	iLobes = 0;
	fLobeDepth = 0.4f;
	iLeaflets = 0;
	fFold = 0.35f;
	fCurl = 0.6f;
	iRows = 3;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLeaf::Init(SLeaf* psLeaf, uint32 uiSeed, int32 iVariant)
{
	msLeaf = *psLeaf;
	msLeaf.fWidth *= GeneratorRandomBetween(0.85f, 1.0f, uiSeed, LRN_Width, iVariant);
	msLeaf.fLobeDepth *= GeneratorRandomBetween(0.8f, 1.0f, uiSeed, LRN_Depth, iVariant);
	msLeaf.fFold *= GeneratorRandomBetween(0.6f, 1.4f, uiSeed, LRN_Fold, iVariant);
	msLeaf.fCurl *= GeneratorRandomBetween(0.3f, 1.7f, uiSeed, LRN_Curl, iVariant);
	masCorners.Init();
	maiFaces.Init();
	if (msLeaf.iLeaflets > 0)
	{
		MakeLeaflets();
	}
	else
	{
		MakeBlade();
	}
}


void CLeaf::Kill(void)
{
	maiFaces.Kill();
	masCorners.Kill();
}


size CLeaf::NumCorners(void) const { return masCorners.NumElements(); }
SLeafCorner* CLeaf::GetCorner(size uiCorner) { return masCorners.Get(uiCorner); }
size CLeaf::NumFaces(void) const { return maiFaces.NumElements() / 3; }
int* CLeaf::GetFace(size uiFace) { return maiFaces.Get(uiFace * 3); }


void CLeaf::GetExtent(float32* pfReach, float32* pfFrom, float32* pfTo)
{
	SLeafCorner*	psCorner;
	size			i;

	*pfReach = 0.0f;
	*pfFrom = 0.0f;
	*pfTo = 1.0f;
	for (i = 0; i < masCorners.NumElements(); i++)
	{
		psCorner = masCorners.Get(i);
		*pfReach = maxf(*pfReach, fabsf(psCorner->fAcross));
		*pfFrom = minf(*pfFrom, psCorner->fAlong);
		*pfTo = maxf(*pfTo, psCorner->fAlong);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A hump that is 1 at its widest place and nothing at its ends, and
// between lobes less.
//
//////////////////////////////////////////////////////////////////////////
float32 CLeaf::Edge(float32 fAlong)
{
	float32	fEdge;

	if ((fAlong <= 0.0f) || (fAlong >= 1.0f))
	{
		return 0.0f;
	}
	fEdge = powf(fAlong / msLeaf.fWidest, msLeaf.fWidest * 2.0f * msLeaf.fPoint) * powf((1.0f - fAlong) / (1.0f - msLeaf.fWidest), (1.0f - msLeaf.fWidest) * 2.0f * msLeaf.fPoint);
	if (msLeaf.iLobes > 0)
	{
		fEdge *= 1.0f - msLeaf.fLobeDepth * (0.5f + 0.5f * cosf(2.0f * N_PI * msLeaf.iLobes * fAlong));
	}
	return fEdge * msLeaf.fWidth * 0.5f;
}


//////////////////////////////////////////////////////////////////////////
//
// Each half is turned up about the middle, and then the whole bent back
// along an arc.  A half's normal is its own, and the middle's is between
// the two.
//
//////////////////////////////////////////////////////////////////////////
int32 CLeaf::AddCorner(float32 fAcross, float32 fAlong)
{
	SLeafCorner*	psCorner;
	float32			fTurn;
	float32			fUp;
	float32			fOut;

	psCorner = masCorners.Add();
	psCorner->fAcross = fAcross;
	psCorner->fAlong = fAlong;
	fTurn = msLeaf.fCurl * fAlong;
	fUp = fabsf(fAcross) * sinf(msLeaf.fFold);
	psCorner->sPosition.x = fAcross * cosf(msLeaf.fFold);
	if (fabsf(msLeaf.fCurl) < LEAF_STRAIGHT)
	{
		psCorner->sPosition.y = fAlong;
		psCorner->sPosition.z = fUp;
	}
	else
	{
		psCorner->sPosition.y = sinf(fTurn) / msLeaf.fCurl + fUp * sinf(fTurn);
		psCorner->sPosition.z = (cosf(fTurn) - 1.0f) / msLeaf.fCurl + fUp * cosf(fTurn);
	}
	fOut = (fAcross == 0.0f) ? 0.0f : ((fAcross > 0.0f) ? -sinf(msLeaf.fFold) : sinf(msLeaf.fFold));
	fUp = (fAcross == 0.0f) ? 1.0f : cosf(msLeaf.fFold);
	psCorner->sNormal.Init(fOut, fUp * sinf(fTurn), fUp * cosf(fTurn));
	return (int32)masCorners.NumElements() - 1;
}


void CLeaf::AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3)
{
	maiFaces.Add(iCorner1);
	maiFaces.Add(iCorner2);
	maiFaces.Add(iCorner3);
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of a left, a middle and a right corner, between a foot and a tip of
// one each.  With lobes the rows are at their ends and between them.
//
//////////////////////////////////////////////////////////////////////////
void CLeaf::MakeBlade(void)
{
	float32	fAlong;
	float32	fEdge;
	int32	iRows;
	int32	iBelow;
	int32	iFirst;
	int32	i;

	iRows = (msLeaf.iRows < 2) ? 2 : msLeaf.iRows;
	if (msLeaf.iLobes > 0)
	{
		iRows = ((iRows + msLeaf.iLobes * 2 - 1) / (msLeaf.iLobes * 2)) * msLeaf.iLobes * 2;
	}
	AddCorner(0.0f, 0.0f);
	for (i = 1; i < iRows; i++)
	{
		fAlong = (float32)i / iRows;
		fEdge = Edge(fAlong);
		iFirst = AddCorner(-fEdge, fAlong);
		AddCorner(0.0f, fAlong);
		AddCorner(fEdge, fAlong);
		if (i == 1)
		{
			AddFace(0, iFirst + 1, iFirst);
			AddFace(0, iFirst + 2, iFirst + 1);
			continue;
		}
		iBelow = iFirst - 3;
		AddFace(iBelow, iBelow + 1, iFirst + 1);
		AddFace(iBelow, iFirst + 1, iFirst);
		AddFace(iBelow + 1, iBelow + 2, iFirst + 2);
		AddFace(iBelow + 1, iFirst + 2, iFirst + 1);
	}
	iFirst = AddCorner(0.0f, 1.0f);
	AddFace(iFirst - 3, iFirst - 2, iFirst);
	AddFace(iFirst - 2, iFirst - 1, iFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// To a point at fTo, in enough rows to bend as its leaflets do.
//
//////////////////////////////////////////////////////////////////////////
void CLeaf::MakeStalk(float32 fTo)
{
	float32	fShare;
	int32	iRows;
	int32	iFirst;
	int32	i;

	iRows = 1 + (int32)(fabsf(msLeaf.fCurl) / LEAF_STALK_BEND);
	iFirst = 0;
	for (i = 0; i < iRows; i++)
	{
		fShare = (float32)i / iRows;
		iFirst = AddCorner(-LEAF_STALK * (1.0f - fShare), fTo * fShare);
		AddCorner(LEAF_STALK * (1.0f - fShare), fTo * fShare);
		if (i > 0)
		{
			AddFace(iFirst - 2, iFirst - 1, iFirst + 1);
			AddFace(iFirst - 2, iFirst + 1, iFirst);
		}
	}
	AddCorner(0.0f, fTo);
	AddFace(iFirst, iFirst + 1, iFirst + 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A stalk that narrows to its tip, a pair of leaflets at each of its
// places, and one at its end.  Each fills most of the room it has along
// the stalk, so they don't lie over each other.
//
//////////////////////////////////////////////////////////////////////////
void CLeaf::MakeLeaflets(void)
{
	float32	fRoom;
	float32	fFrom;
	float32	fOut;
	float32	fHalf;
	int32	i;

	fRoom = (1.0f - LEAF_FIRST) / (msLeaf.iLeaflets + 1);
	MakeStalk(1.0f - fRoom);
	for (i = 0; i < msLeaf.iLeaflets; i++)
	{
		fFrom = LEAF_FIRST + fRoom * i;
		fOut = maxf(Edge(minf(fFrom + fRoom * 0.5f, 0.95f)), LEAF_STALK * 2.0f);
		fHalf = minf(fRoom * 0.5f * LEAF_LEAFLET_WIDE, fOut * LEAF_SHORTEST);
		MakeLeaflet(fFrom, -fOut, fOut * LEAF_FORWARD, fHalf);
		MakeLeaflet(fFrom, fOut, fOut * LEAF_FORWARD, fHalf);
	}
	MakeLeaflet(1.0f - fRoom, 0.0f, fRoom, minf(fRoom * 0.4f, msLeaf.fWidth * 0.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// A blade of two faces from a place on the stalk to so far across and
// along from it, fHalf wide on either side at its middle.  The one at the
// stalk's end is wide across the stalk and the rest along it.  They all
// lean the same, so none lies over the next.
//
//////////////////////////////////////////////////////////////////////////
void CLeaf::MakeLeaflet(float32 fFrom, float32 fAcross, float32 fAlong, float32 fHalf)
{
	float32	fStalk;
	int32	iFoot;

	if (fAcross == 0.0f)
	{
		iFoot = AddCorner(0.0f, fFrom);
		AddCorner(fHalf, fFrom + fAlong * 0.5f);
		AddCorner(0.0f, fFrom + fAlong);
		AddCorner(-fHalf, fFrom + fAlong * 0.5f);
	}
	else
	{
		fStalk = LEAF_STALK * (1.0f - fFrom);
		iFoot = AddCorner((fAcross > 0.0f) ? fStalk : -fStalk, fFrom);
		AddCorner(fAcross * 0.5f, fFrom + fAlong * 0.5f + ((fAcross > 0.0f) ? -fHalf : fHalf));
		AddCorner(fAcross, fFrom + fAlong);
		AddCorner(fAcross * 0.5f, fFrom + fAlong * 0.5f + ((fAcross > 0.0f) ? fHalf : -fHalf));
	}
	AddFace(iFoot, iFoot + 1, iFoot + 2);
	AddFace(iFoot, iFoot + 2, iFoot + 3);
}
