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
#include "BaseLib/Numbers.h"
#include "MeshGenerator.h"
#include "Growth.h"


#define GROWTH_LONGEST_SHOOT	12		//The most lengths a bud grows in a year.
#define GROWTH_TRUNK_RISE		0.15f	//How strongly a trunk goes up, whatever its branches do.
#define GROWTH_CLEAR			0.5f	//How near a surface a joint may be, in lengths of stem.
#define GROWTH_TURNS			4		//How many times a length is turned from what's in its way before it stops.
#define GROWTH_TURN_AWAY		0.3f	//How far off the surface each turns it, a share of the length.
#define GROWTH_CLIP_BACK		2.0f	//How far inside its shape a plant's cut back to, in lengths of stem,
#define GROWTH_CLIP_MOST_BACK	0.25f	//but no more than this share of the shape.

#define GROWTH_CLIP_LIGHT		0.9f	//The light at a clipped plant's sides, a share of what's on top of it.
#define GROWTH_CLIP_SHED		0.1f	//What it sheds at least, as SGrowth's fShed: dead wood's cleared out of it.
#define GROWTH_CLIP_VIGOUR		1.6f	//How much more a plant grows in a year that it's cut.

//A climber's.
#define GROWTH_CREEPS			0.65f	//How much a stem on the ground grows by its light,
#define GROWTH_ON_GROUND		0.35f	//and how much that counts against those that climb, when there's something to.
#define GROWTH_TURN_TO			1.0f	//How strongly a shoot turns to what it can hold.
#define GROWTH_LET_GO			0.6f	//How strongly one that lets go turns off what its stem holds.
#define GROWTH_LOOKS			8		//The ways it looks along the ground for something to hold.
#define GROWTH_LEVEL			0.7f	//A surface that faces up more than this is ground.
#define GROWTH_HOLD				1.5f	//How near a length has to end to what it holds, in its own length.
#define GROWTH_LEAST_ALONG		0.3f	//With less of its direction left along a surface than this, it has come over an edge.
#define GROWTH_LEAST_STEP		0.2f	//The shortest a length may be, in lengths of stem.


//What a random number is for (GeneratorRandom).
enum EGrowthRandom
{
	GRN_Side = 1000,
	GRN_Angle,
	GRN_Turn,
	GRN_WanderX,
	GRN_WanderY,
	GRN_WanderZ,
	GRN_Fork,
	GRN_Cling,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SGrowth::Init(void)
{
	uiSeed = 1;
	fLength = 0.15f;
	fTwig = 0.003f;
	fThicken = 2.4f;
	fVigour = 2.0f;
	fTrunk = 0.52f;
	iBuds = 1;
	fTurn = 2.4f;  //The golden angle, nearly.
	fAngle = 0.8f;
	fLight = 0.3f;
	fRise = 0.05f;
	fWander = 0.08f;
	fForks = 0.05f;
	fShade = 0.2f;
	fShed = 0.2f;
	iBudYears = 3;
	sSun.sTowards.Init(0.0f, 1.0f, 0.0f);
	sSun.fShare = 0.4f;
	sClimb.bClimbs = false;
	sClimb.fCling = 0.9f;
	sClimb.fRise = 0.3f;
	sClimb.fHang = 0.3f;
	sClimb.fReach = 8.0f;
	sClip.fHigh = 0.0f;
	sClip.fOut = 0.0f;
	sClip.fTaper = 0.0f;
	sClip.fRound = 0.0f;
}


//The position with up out of one of the sides, as macSides has it.
static SFloat32Vec3 GrowthFromSide(SFloat32Vec3* psPosition, int32 iSide)
{
	switch (iSide)
	{
	case 0:
		return SFloat32Vec3(psPosition->z, psPosition->x, psPosition->y);
	case 1:
		return SFloat32Vec3(psPosition->z, -psPosition->x, psPosition->y);
	case 2:
		return SFloat32Vec3(psPosition->x, psPosition->z, psPosition->y);
	default:
		return SFloat32Vec3(psPosition->x, -psPosition->z, psPosition->y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A block with its edges and corners rounded: past where the rounding
// begins it has to be near enough to where that's round.
//
//////////////////////////////////////////////////////////////////////////
bool SGrowthClip::IsInside(SFloat32Vec3* psOut, float32 fBack) const
{
	float32	fSide;
	float32	fTop;
	float32	fEdge;
	float32	x;
	float32	y;
	float32	z;

	fTop = fHigh - fBack;
	fSide = fOut * (1.0f - fTaper * psOut->y / fHigh) - fBack;
	if ((psOut->y > fTop) || (psOut->x > fSide) || (psOut->z > fSide))
	{
		return false;
	}
	fEdge = fRound * minf(fTop, fSide);
	x = maxf(psOut->x - (fSide - fEdge), 0.0f);
	y = maxf(psOut->y - (fTop - fEdge), 0.0f);
	z = maxf(psOut->z - (fSide - fEdge), 0.0f);
	return x * x + y * y + z * z <= fEdge * fEdge;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::Init(SGrowth* psGrowth)
{
	int32	i;

	msGrowth = *psGrowth;
	masPoints.Init();
	masFlows.Init();
	mcShade.Init(msGrowth.fLength, msGrowth.fShade);
	for (i = 0; i < GROWTH_SIDES; i++)
	{
		macSides[i].Init(msGrowth.fLength, msGrowth.fShade);
	}
	miYear = 0;
	miNumbers = 0;
	mfGround = 0.0f;
	msLeast.Zero();
	msMost.Zero();
	mbCut = false;
	mpcSurroundings = NULL;
}


void CGrowth::Kill(void)
{
	int32	i;

	for (i = 0; i < GROWTH_SIDES; i++)
	{
		macSides[i].Kill();
	}
	mcShade.Kill();
	masFlows.Kill();
	masPoints.Kill();
}


void CGrowth::AddShade(SFloat32Vec3* psPosition, int32 iTimes) { Shade(psPosition, iTimes); }
lsize CGrowth::NumPoints(void) const { return masPoints.NumElements(); }
SGrowthPoint* CGrowth::GetPoint(lsize uiPoint) { return masPoints.Get(uiPoint); }
int32 CGrowth::GetYear(void) const { return miYear; }
SGrowth* CGrowth::GetGrowth(void) { return &msGrowth; }
void CGrowth::SetSurroundings(CSurroundings* pcSurroundings) { mpcSurroundings = pcSurroundings; }


//What a climber holds is nearer than what a tree goes round, and is in its light all the same.
void CGrowth::FindLight(SGrowthPoint* psPoint)
{
	float32	fFrom;

	fFrom = msGrowth.sClimb.bClimbs ? msGrowth.fTwig * GROWTH_CLEAR : msGrowth.fLength * GROWTH_CLEAR;
	psPoint->sLight.fOpen = 1.0f;
	psPoint->sLight.sPull.Zero();
	if (mpcSurroundings != NULL)
	{
		mpcSurroundings->GetLight(&psPoint->sPosition, fFrom, &msGrowth.sSun, &psPoint->sLight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another plant, with nothing but an end pointing up.  Those planted
// shade each other, but a climber's stems, which start in one place.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::Plant(SFloat32Vec3* psPosition)
{
	SGrowthPoint*	psPoint;
	float32			fSide;

	if (masPoints.NumElements() == 0)
	{
		msLeast = *psPosition;
		msMost = *psPosition;
	}
	msLeast.Init(minf(msLeast.x, psPosition->x), minf(msLeast.y, psPosition->y), minf(msLeast.z, psPosition->z));
	msMost.Init(maxf(msMost.x, psPosition->x), maxf(msMost.y, psPosition->y), maxf(msMost.z, psPosition->z));
	mfGround = msLeast.y;
	psPoint = masPoints.Add();
	fSide = GeneratorRandom(msGrowth.uiSeed, GRN_Side, miNumbers) * 2.0f * N_PI;
	psPoint->sPosition = *psPosition;
	psPoint->sDirection.Init(0.0f, 1.0f, 0.0f);
	psPoint->sSide.Init(cosf(fSide), 0.0f, sinf(fSide));
	psPoint->fRadius = msGrowth.fTwig;
	psPoint->iParent = -1;
	psPoint->iNext = -1;
	psPoint->iYear = miYear;
	psPoint->iOrder = 0;
	psPoint->iNumber = miNumbers;
	psPoint->iCarried = 1;
	psPoint->uiBuds = 0;
	psPoint->bEnd = true;
	psPoint->sOff.Zero();
	if (msGrowth.sClimb.bClimbs)
	{
		StandOn(psPoint);
	}
	FindLight(psPoint);
	miNumbers++;
	if (!msGrowth.sClimb.bClimbs)
	{
		Shade(&psPoint->sPosition, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A climber's foot holds what it's on: what there is just over it or just
// under, or else the ground.  On something, its ground is the lowest of
// what's about it, so it can go down from there.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::StandOn(SGrowthPoint* psPlanted)
{
	SFloat32Vec3	sAbove;
	SFloat32Vec3	sBelow;
	SFloat32Vec3	sNormal;
	float32			fDistance;
	float32			fLowest;

	sAbove = psPlanted->sPosition;
	sBelow = psPlanted->sPosition;
	sAbove.y += msGrowth.fLength;
	sBelow.y -= msGrowth.fLength;
	if ((mpcSurroundings != NULL) && mpcSurroundings->Meets(&sAbove, &sBelow, false, &sNormal, &fDistance) && (sNormal.y > GROWTH_LEVEL))
	{
		fLowest = mpcSurroundings->GetLowest();
		mfGround = (fLowest < mfGround) ? fLowest : mfGround;
		psPlanted->sPosition.y = sAbove.y - fDistance;
		psPlanted->sOff = sNormal;
	}
	else
	{
		psPlanted->sOff.Init(0.0f, 1.0f, 0.0f);
	}
	psPlanted->sPosition += psPlanted->sOff * msGrowth.fTwig;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::Grow(int32 iYears, int32* piStop)
{
	int32	i;

	for (i = 0; i < iYears; i++)
	{
		if ((piStop != NULL) && (AtomicLoad(piStop) != 0))
		{
			return false;
		}
		GrowYear();
	}
	SetRadii();
	return true;
}


void CGrowth::GrowYear(void)
{
	miYear++;
	if (msGrowth.sClip.fHigh > 0.0f)
	{
		mbCut = Clip();
	}
	GatherLight();
	if (Shed())
	{
		GatherLight();
	}
	ShareGrowth();
	GrowShoots();
}


//////////////////////////////////////////////////////////////////////////
//
// Each point has the light of its buds and its end, and all that's from
// it on.  Its parent is always before it, so going back from the last
// each is whole when it's added to its parent's.  A climber does well in
// half the light, which is all there is on a wall.  Its light on the ground
// is worth less to it, so more of its growth goes to those climbing.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::GatherLight(void)
{
	SGrowthPoint*	psPoint;
	SGrowthFlow*	psFlow;
	SGrowthFlow*	psParent;
	float32			fLit;
	float32			fOpen;
	float32			fAll;
	float32			fKept;
	int32			iBuds;
	int32			i;
	int32			j;

	masFlows.Resize(masPoints.NumElements());
	masFlows.Zero();
	for (i = (int32)masPoints.NumElements() - 1; i >= 0; i--)
	{
		psPoint = masPoints.Get(i);
		psFlow = masFlows.Get(i);
		fLit = 1.0f + msGrowth.fShade - mcShade.Get(&psPoint->sPosition);  //It doesn't shade itself.
		fLit = maxf(fLit, GetSideLight(&psPoint->sPosition));
		fOpen = msGrowth.sClimb.bClimbs ? sqrtf(psPoint->sLight.fOpen) : psPoint->sLight.fOpen;
		psFlow->fLit = (fLit > 0.0f) ? fLit * fOpen : 0.0f;
		if ((psPoint->sOff.y > GROWTH_LEVEL) && (psPoint->iParent != -1))
		{
			psFlow->fLit *= GROWTH_CREEPS;
		}
		fAll = psFlow->fLit;
		if ((psPoint->sOff.y > GROWTH_LEVEL) && (mpcSurroundings != NULL))
		{
			psFlow->fLit *= GROWTH_ON_GROUND;
		}
		iBuds = psPoint->bEnd ? 1 : 0;
		fKept = msGrowth.fTrunk;
		psFlow->fWeights += psPoint->bEnd ? psFlow->fLit * fKept : 0.0f;
		for (j = 0; j < msGrowth.iBuds; j++)
		{
			if ((psPoint->uiBuds & (1u << j)) != 0)
			{
				iBuds++;
				psFlow->fWeights += psFlow->fLit * (1.0f - fKept);
			}
		}
		psFlow->fLight += psFlow->fLit * iBuds;
		psFlow->fAll += fAll * iBuds;
		psFlow->iLengths++;
		if (psPoint->iParent != -1)
		{
			psParent = masFlows.Get(psPoint->iParent);
			psParent->fLight += psFlow->fLight;
			psParent->fAll += psFlow->fAll;
			psParent->iLengths += psFlow->iLengths;
			psParent->fWeights += psFlow->fLight * ((masPoints.Get(psPoint->iParent)->iNext == i) ? fKept : (1.0f - fKept));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each side branch with too little light for its size goes, with all it
// carries and the shade it made.  What's below it stays as thick.  True
// if any did.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::Shed(void)
{
	SGrowthPoint*	psPoint;
	SGrowthFlow*	psFlow;
	float32			fShed;
	int32			i;

	fShed = (msGrowth.sClip.fHigh > 0.0f) ? maxf(msGrowth.fShed, GROWTH_CLIP_SHED) : msGrowth.fShed;
	for (i = 0; i < (int32)masPoints.NumElements(); i++)
	{
		psPoint = masPoints.Get(i);
		psFlow = masFlows.Get(i);
		if (psPoint->iParent != -1)
		{
			psFlow->bShed = ((masPoints.Get(psPoint->iParent)->iNext != i) || (msGrowth.sClip.fHigh > 0.0f)) && (psPoint->iYear < miYear - 1) && (psFlow->fAll < fShed * psFlow->iLengths);
		}
	}
	return Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// Cut back by as much as grows in part of a year, so there's new growth
// where it's seen.  A joint that has lost its stem's end or a side has all
// its buds again.  What's cut grows again each year, so it doesn't count to
// how thick what it was on is.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::Clip(void)
{
	SGrowthPoint*	psPoint;
	float32			fBack;
	int32			i;

	masFlows.Resize(masPoints.NumElements());
	masFlows.Zero();
	fBack = minf(msGrowth.fLength * GROWTH_CLIP_BACK, minf(msGrowth.sClip.fHigh, msGrowth.sClip.fOut) * GROWTH_CLIP_MOST_BACK);
	for (i = 0; i < (int32)masPoints.NumElements(); i++)
	{
		psPoint = masPoints.Get(i);
		if ((psPoint->iParent != -1) && !IsClear(&psPoint->sPosition, fBack))
		{
			masFlows.Get(i)->bShed = true;
			psPoint = masPoints.Get(psPoint->iParent);
			psPoint->uiBuds = (1u << msGrowth.iBuds) - 1;
		}
	}
	for (i = 0; i < (int32)masPoints.NumElements(); i++)
	{
		psPoint = masPoints.Get(i);
		masFlows.Get(i)->bShed |= (psPoint->iParent != -1) && masFlows.Get(psPoint->iParent)->bShed;
	}
	for (i = (int32)masPoints.NumElements() - 1; i >= 0; i--)
	{
		psPoint = masPoints.Get(i);
		masFlows.Get(i)->iLengths += masFlows.Get(i)->bShed ? 1 : 0;
		psPoint->iCarried -= masFlows.Get(i)->iLengths;
		if (psPoint->iParent != -1)
		{
			masFlows.Get(psPoint->iParent)->iLengths += masFlows.Get(i)->iLengths;
		}
	}
	return Remove();
}


bool CGrowth::IsClear(SFloat32Vec3* psPosition, float32 fBack)
{
	SFloat32Vec3	sOut;

	if (msGrowth.sClip.fHigh <= 0.0f)
	{
		return true;
	}
	OutOfPlanted(&sOut, psPosition);
	return msGrowth.sClip.IsInside(&sOut, fBack);
}


void CGrowth::OutOfPlanted(SFloat32Vec3* psDest, SFloat32Vec3* psPosition)
{
	psDest->x = maxf(maxf(msLeast.x - psPosition->x, psPosition->x - msMost.x), 0.0f);
	psDest->y = psPosition->y - mfGround;
	psDest->z = maxf(maxf(msLeast.z - psPosition->z, psPosition->z - msMost.z), 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// What comes in at the side of a clipped plant that has least in its way.
// The shade over a joint leaves it out, and low down it's all there is.
//
//////////////////////////////////////////////////////////////////////////
float32 CGrowth::GetSideLight(SFloat32Vec3* psPosition)
{
	SFloat32Vec3	sTurned;
	float32			fLight;
	int32			i;

	fLight = 0.0f;
	if (msGrowth.sClip.fHigh > 0.0f)
	{
		for (i = 0; i < GROWTH_SIDES; i++)
		{
			sTurned = GrowthFromSide(psPosition, i);
			fLight = maxf(fLight, GROWTH_CLIP_LIGHT * (1.0f + msGrowth.fShade - macSides[i].Get(&sTurned)));
		}
	}
	return fLight;
}


void CGrowth::Shade(SFloat32Vec3* psPosition, int32 iTimes)
{
	SFloat32Vec3	sTurned;
	int32			i;

	mcShade.Add(psPosition, iTimes);
	if (msGrowth.sClip.fHigh > 0.0f)
	{
		for (i = 0; i < GROWTH_SIDES; i++)
		{
			sTurned = GrowthFromSide(psPosition, i);
			macSides[i].Add(&sTurned, iTimes);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With all that's on it.  Its parent is always before it.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::Remove(void)
{
	CArrayGrowthCells	aiMoved;  //Where each point goes, -1 for one shed.
	SGrowthPoint*		psPoint;
	SGrowthFlow*		psFlow;
	int32				iKept;
	int32				iNumPoints;
	int32				i;

	iNumPoints = (int32)masPoints.NumElements();
	iKept = 0;
	aiMoved.Init();
	aiMoved.Resize(iNumPoints);
	for (i = 0; i < iNumPoints; i++)
	{
		psPoint = masPoints.Get(i);
		psFlow = masFlows.Get(i);
		psFlow->bShed = psFlow->bShed || ((psPoint->iParent != -1) && masFlows.Get(psPoint->iParent)->bShed);
		*aiMoved.Get(i) = psFlow->bShed ? -1 : iKept;
		iKept += psFlow->bShed ? 0 : 1;
	}

	if (iKept < iNumPoints)
	{
		for (i = 0; i < iNumPoints; i++)
		{
			psPoint = masPoints.Get(i);
			if (*aiMoved.Get(i) == -1)
			{
				Shade(&psPoint->sPosition, -1);
				continue;
			}
			psPoint->iParent = (psPoint->iParent == -1) ? -1 : *aiMoved.Get(psPoint->iParent);
			psPoint->iNext = (psPoint->iNext == -1) ? -1 : *aiMoved.Get(psPoint->iNext);
			*masPoints.Get(*aiMoved.Get(i)) = *psPoint;
		}
		masPoints.Resize(iKept);
	}
	aiMoved.Kill();
	return iKept < iNumPoints;
}


//////////////////////////////////////////////////////////////////////////
//
// The growth each plant's light makes goes up it from the root, shared at
// each point by the light each way and what's kept for the stem.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::ShareGrowth(void)
{
	SGrowthPoint*	psPoint;
	SGrowthFlow*	psFlow;
	SGrowthFlow*	psParent;
	float32			fWeight;
	int32			i;

	for (i = 0; i < (int32)masPoints.NumElements(); i++)
	{
		psPoint = masPoints.Get(i);
		psFlow = masFlows.Get(i);
		if (psPoint->iParent == -1)
		{
			psFlow->fShare = msGrowth.fVigour * psFlow->fAll * (mbCut ? GROWTH_CLIP_VIGOUR : 1.0f);
			continue;
		}
		psParent = masFlows.Get(psPoint->iParent);
		fWeight = (masPoints.Get(psPoint->iParent)->iNext == i) ? msGrowth.fTrunk : 1.0f - msGrowth.fTrunk;
		psFlow->fShare = (psParent->fWeights > 0.0f) ? psParent->fShare * psFlow->fLight * fWeight / psParent->fWeights : 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each end and bud there was at the year's start grows by its share.  All
// of them see the light there was then, so none has more for being first,
// and what's grown shades once it's all there.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::GrowShoots(void)
{
	SGrowthFlow	sFlow;
	uint32		uiBuds;
	bool		bEnd;
	int32		iNumPoints;
	int32		i;
	int32		j;

	iNumPoints = (int32)masPoints.NumElements();
	for (i = 0; i < iNumPoints; i++)
	{
		uiBuds = masPoints.Get(i)->uiBuds;
		bEnd = masPoints.Get(i)->bEnd;
		sFlow = *masFlows.Get(i);
		if (((uiBuds == 0) && !bEnd) || (sFlow.fWeights <= 0.0f))
		{
			continue;
		}
		sFlow.fShare *= sFlow.fLit / sFlow.fWeights;
		if (bEnd)
		{
			GrowShoot(i, -1, sFlow.fShare * msGrowth.fTrunk);
		}
		for (j = 0; j < msGrowth.iBuds; j++)
		{
			if ((uiBuds & (1u << j)) != 0)
			{
				GrowShoot(i, j, sFlow.fShare * (1.0f - msGrowth.fTrunk));
			}
		}
		if (masPoints.Get(i)->iYear + msGrowth.iBudYears <= miYear)
		{
			masPoints.Get(i)->uiBuds = 0;
		}
	}
	for (i = iNumPoints; i < (int32)masPoints.NumElements(); i++)
	{
		Shade(&masPoints.Get(i)->sPosition, 1);
	}
	CountCarried(iNumPoints);
}


//////////////////////////////////////////////////////////////////////////
//
// The points from iFirstNew on are counted in what each point below them
// carries, and in their own.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::CountCarried(int32 iFirstNew)
{
	SGrowthPoint*	psPoint;
	SGrowthFlow*	psFlow;
	int32			i;

	masFlows.Resize(masPoints.NumElements());
	masFlows.Zero();
	for (i = (int32)masPoints.NumElements() - 1; i >= 0; i--)
	{
		psPoint = masPoints.Get(i);
		psFlow = masFlows.Get(i);
		psFlow->iLengths += (i >= iFirstNew) ? 1 : 0;
		psPoint->iCarried += psFlow->iLengths;
		if (psPoint->iParent != -1)
		{
			masFlows.Get(psPoint->iParent)->iLengths += psFlow->iLengths;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bud at iFrom, or its stem's end for -1, grows a shoot of as many
// lengths as it has growth for, each longer by what's over.  With less
// than one it waits.  Each length turns to the light where it starts, up
// or down, and a little at random.  One that could only go into something
// about it, or under the ground, ends the shoot and its stem.  A climber's
// shoot holds on all along, or not at all.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::GrowShoot(int32 iFrom, int32 iBud, float32 fShare)
{
	SFloat32Vec3	sDirection;
	SFloat32Vec3	sLighter;
	SFloat32Vec3	sWander;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sOff;
	SGrowthPoint*	psPoint;
	float32			fRise;
	bool			bClimbs;
	bool			bHolds;
	bool			bGoes;
	int32			iLengths;
	int32			iOrder;
	int32			iPoint;
	int32			i;
	float32			fLength;

	iLengths = (int32)fShare;
	if ((iLengths == 0) || (masPoints.NumElements() >= GROWTH_MOST_POINTS))
	{
		return;
	}
	iLengths = (iLengths > GROWTH_LONGEST_SHOOT) ? GROWTH_LONGEST_SHOOT : iLengths;
	fShare = (fShare > GROWTH_LONGEST_SHOOT) ? GROWTH_LONGEST_SHOOT : fShare;

	psPoint = masPoints.Get(iFrom);
	iOrder = psPoint->iOrder;
	if (iBud == -1)
	{
		sDirection = psPoint->sDirection;
		psPoint->bEnd = false;
	}
	else
	{
		BudDirection(&sDirection, psPoint, iBud);
		psPoint->uiBuds &= ~(1u << iBud);
		iOrder++;
	}

	fLength = msGrowth.fLength * fShare / iLengths;
	bClimbs = msGrowth.sClimb.bClimbs;
	bHolds = bClimbs && (GeneratorRandom(msGrowth.uiSeed, GRN_Cling, masPoints.Get(iFrom)->iNumber, iBud + 1) < msGrowth.sClimb.fCling);
	fRise = (iOrder == 0) ? GROWTH_TRUNK_RISE : msGrowth.fRise;
	fRise = bHolds ? msGrowth.sClimb.fRise : (bClimbs ? 0.0f : fRise);
	iPoint = iFrom;
	for (i = 0; i < iLengths; i++)
	{
		mcShade.Lighter(&sLighter, &masPoints.Get(iPoint)->sPosition);
		sWander.Init(GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderX, miNumbers), GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderY, miNumbers),
			GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderZ, miNumbers));
		sDirection += sLighter * msGrowth.fLight + sWander * msGrowth.fWander;
		sDirection.y += fRise;
		if (mpcSurroundings != NULL)
		{
			sDirection += masPoints.Get(iPoint)->sLight.sPull * msGrowth.fLight;
		}
		sOff.Zero();
		if (bHolds)
		{
			bGoes = StepHeld(&sDirection, iPoint, fLength, &sTo, &sOff);
		}
		else
		{
			if (bClimbs)
			{
				LetGo(&sDirection, masPoints.Get(iPoint));
			}
			bGoes = StepClear(&sDirection, iPoint, fLength, &sTo);
		}
		if (!bGoes)
		{
			return;
		}
		iPoint = AddPoint(iPoint, iOrder, &sDirection, &sTo, &sOff);
		if ((i > 0) || (iBud == -1))
		{
			masPoints.Get(masPoints.Get(iPoint)->iParent)->iNext = iPoint;
		}
	}
	psPoint = masPoints.Get(iPoint);
	psPoint->bEnd = (GeneratorRandom(msGrowth.uiSeed, GRN_Fork, psPoint->iNumber) >= msGrowth.fForks);
}


//////////////////////////////////////////////////////////////////////////
//
// A length on through the air: round what's in the way, and not under the
// ground.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::StepClear(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength, SFloat32Vec3* psTo)
{
	psDirection->Normalize();
	if ((mpcSurroundings != NULL) && !TurnAside(psDirection, iFrom, fLength))
	{
		return false;
	}
	*psTo = masPoints.Get(iFrom)->sPosition + *psDirection * fLength;
	return (psTo->y >= mfGround) && IsClear(psTo, 0.0f);
}


//A climber's shoot that holds nothing goes away from what its stem holds, and bends down.  The light doesn't hold it up.
void CGrowth::LetGo(SFloat32Vec3* psDirection, SGrowthPoint* psFrom)
{
	*psDirection += psFrom->sOff * GROWTH_LET_GO;
	psDirection->y -= msGrowth.sClimb.fHang + msGrowth.fLight;
}


//////////////////////////////////////////////////////////////////////////
//
// A climber's shoot turns to what there is to hold within its reach.  One
// on level ground, or on top of something, looks round it for what stands
// there.  One in the air turns to whatever is nearest.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::TurnToHold(SFloat32Vec3* psDirection, SGrowthPoint* psFrom)
{
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sTowards;
	float32			fDistance;
	float32			fReach;
	int32			i;

	fReach = msGrowth.sClimb.fReach * msGrowth.fLength;
	sTowards.Zero();
	if (psFrom->sOff.SquareMagnitude() == 0.0f)
	{
		if (NearestToHold(&psFrom->sPosition, fReach, &sTo, &sNormal))
		{
			sTowards = sNormal * -1.0f;
		}
		else
		{
			psDirection->y -= msGrowth.sClimb.fHang;
		}
	}
	else if ((psFrom->sOff.y > GROWTH_LEVEL) && (mpcSurroundings != NULL))
	{
		sFrom = psFrom->sPosition;
		sFrom.y += msGrowth.fLength * GROWTH_CLEAR;
		for (i = 0; i < GROWTH_LOOKS; i++)
		{
			sNormal.Init(cosf(i * 2.0f * N_PI / GROWTH_LOOKS), 0.0f, sinf(i * 2.0f * N_PI / GROWTH_LOOKS));
			sTo = sFrom + sNormal * fReach;
			if (mpcSurroundings->Meets(&sFrom, &sTo, true, &sNormal, &fDistance) && (sNormal.y < GROWTH_LEVEL))
			{
				fReach = fDistance;
				sTowards = sTo - sFrom;
				sTowards.Normalize();
			}
		}
	}
	*psDirection += sTowards * GROWTH_TURN_TO;
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of a direction along a surface.  A stem that comes over an
// edge goes on the way it faced, which is into what it held before.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::TurnAlong(SFloat32Vec3* psDirection, SFloat32Vec3* psOff, int32 iFrom)
{
	SGrowthPoint*	psFrom;
	SFloat32Vec3	sOver;

	*psDirection -= *psOff * Float32Vec3Dot(psDirection, psOff);
	if (psDirection->SquareMagnitude() < GROWTH_LEAST_ALONG * GROWTH_LEAST_ALONG)
	{
		psFrom = masPoints.Get(iFrom);
		sOver = (psFrom->iParent == -1) ? psFrom->sSide : masPoints.Get(psFrom->iParent)->sOff * -1.0f;
		sOver -= *psOff * Float32Vec3Dot(&sOver, psOff);
		*psDirection += (sOver.SquareMagnitude() < 0.01f) ? psFrom->sSide : sOver;
		*psDirection -= *psOff * Float32Vec3Dot(psDirection, psOff);
	}
	psDirection->Normalize();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place to hold: the surroundings', or the ground's.  psOff is
// a unit, away from it.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::NearestToHold(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOn, SFloat32Vec3* psOff)
{
	float32	fHeight;
	bool	bFound;

	fHeight = psPosition->y - mfGround;
	bFound = fHeight <= fWithin;
	if (bFound)
	{
		psOn->Init(psPosition->x, mfGround, psPosition->z);
		psOff->Init(0.0f, 1.0f, 0.0f);
		fWithin = (fHeight > 0.0f) ? fHeight : 0.0f;
	}
	if ((mpcSurroundings != NULL) && mpcSurroundings->Nearest(psPosition, fWithin, psOn))
	{
		*psOff = *psPosition - *psOn;
		bFound = psOff->SquareMagnitude() > 0.0f;
		psOff->Normalize();
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Put on the nearest surface, a thin stem's thickness off it.  In a corner
// that may be too near another, which it's put off in turn.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::RestOn(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOff)
{
	SFloat32Vec3	sOn;
	SFloat32Vec3	sOff;
	bool			bRests;
	int32			i;

	bRests = false;
	for (i = 0; i < GROWTH_TURNS; i++)
	{
		if (!NearestToHold(psPosition, bRests ? msGrowth.fTwig * 0.99f : fWithin, &sOn, &sOff))
		{
			break;
		}
		*psPosition = sOn + sOff * msGrowth.fTwig;
		*psOff = sOff;
		bRests = true;
	}
	return bRests;
}


//////////////////////////////////////////////////////////////////////////
//
// A length on that holds what's nearest where it ends.  It goes along what
// it holds now.  One that would go into something turns along that, and up
// it.  One that would cut a corner is shorter.  One that hardly gets
// anywhere, as at an edge it can't go over, ends the shoot.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::StepHeld(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength, SFloat32Vec3* psTo, SFloat32Vec3* psOff)
{
	SGrowthPoint*	psFrom;
	SFloat32Vec3	sNormal;
	bool			bHeld;
	int32			i;

	psFrom = masPoints.Get(iFrom);
	bHeld = psFrom->sOff.SquareMagnitude() > 0.0f;
	TurnToHold(psDirection, psFrom);
	if (bHeld)
	{
		TurnAlong(psDirection, &psFrom->sOff, iFrom);
	}
	psDirection->Normalize();
	for (i = 0; i < GROWTH_TURNS; i++)
	{
		*psTo = psFrom->sPosition + *psDirection * fLength;
		psOff->Zero();
		if ((mpcSurroundings != NULL) && mpcSurroundings->Meets(&psFrom->sPosition, psTo, true, &sNormal))
		{
			psDirection->y += msGrowth.sClimb.fRise;
			TurnAlong(psDirection, &sNormal, iFrom);
			continue;
		}
		if (!RestOn(psTo, fLength * GROWTH_HOLD, psOff))
		{
			break;
		}
		if ((mpcSurroundings == NULL) || !mpcSurroundings->Meets(&psFrom->sPosition, psTo, true, &sNormal))
		{
			break;
		}
		fLength *= 0.5f;
	}
	*psDirection = *psTo - psFrom->sPosition;
	if ((i == GROWTH_TURNS) || (psDirection->SquareMagnitude() < msGrowth.fLength * msGrowth.fLength * GROWTH_LEAST_STEP * GROWTH_LEAST_STEP))
	{
		return false;
	}
	psDirection->Normalize();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A length on from iFrom that would cross a surface, or end nearer to one
// than a stem has room for, is turned to go along it.  One that starts too
// near may go if it's on its way out.  What's planted may stand a little
// under the ground, so it can come out of it.
//
//////////////////////////////////////////////////////////////////////////
bool CGrowth::TurnAside(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength)
{
	SGrowthPoint*	psFrom;
	SFloat32Vec3	sTo;
	SFloat32Vec3	sOn;
	SFloat32Vec3	sOff;
	SFloat32Vec3	sFromOff;
	int32			i;

	psFrom = masPoints.Get(iFrom);
	for (i = 0; i < GROWTH_TURNS; i++)
	{
		sTo = psFrom->sPosition + *psDirection * fLength;
		if (!mpcSurroundings->Meets(&psFrom->sPosition, &sTo, psFrom->iParent != -1, &sOff))
		{
			if (!mpcSurroundings->Nearest(&sTo, msGrowth.fLength * GROWTH_CLEAR, &sOn))
			{
				return true;
			}
			sOff = sTo - sOn;
			sFromOff = psFrom->sPosition - sOn;
			if (sFromOff.SquareMagnitude() < sOff.SquareMagnitude())
			{
				return true;
			}
			sOff.Normalize();
		}
		*psDirection += sOff * (GROWTH_TURN_AWAY - Float32Vec3Dot(psDirection, &sOff));
		if (psDirection->SquareMagnitude() < 1e-4f)
		{
			return false;
		}
		psDirection->Normalize();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A length of stem on from iFrom to psPosition, with a bud waiting at each
// of its places.  They're turned from those of the length before.  Those of
// a stem that holds something are to its left and its right by turns.
//
//////////////////////////////////////////////////////////////////////////
int32 CGrowth::AddPoint(int32 iFrom, int32 iOrder, SFloat32Vec3* psDirection, SFloat32Vec3* psPosition, SFloat32Vec3* psOff)
{
	SGrowthPoint*	psPoint;
	SGrowthPoint	sFrom;
	SFloat32Vec3	sSide;
	SFloat32Vec3	sOther;

	sFrom = *masPoints.Get(iFrom);
	psPoint = masPoints.Add();
	psPoint->sPosition = *psPosition;
	psPoint->sOff = *psOff;
	psPoint->sDirection = *psDirection;
	Float32Vec3Cross(&sOther, psDirection, &sFrom.sSide);
	if (sOther.SquareMagnitude() < 1e-4f)  //It goes off along the side.
	{
		Float32Vec3Cross(&sOther, psDirection, &sFrom.sDirection);
	}
	sOther.Normalize();
	Float32Vec3Cross(&sSide, &sOther, psDirection);
	Float32Vec3RotateAboutNormalisedAxis(&psPoint->sSide, sSide, msGrowth.fTurn + GeneratorRandomBetween(-0.2f, 0.2f, msGrowth.uiSeed, GRN_Turn, miNumbers), *psDirection);
	psPoint->sSide.Normalize();
	Float32Vec3Cross(&sOther, psOff, psDirection);
	if (sOther.SquareMagnitude() > 1e-4f)
	{
		sOther.Normalize();
		psPoint->sSide = (Float32Vec3Dot(&sOther, &sFrom.sSide) > 0.0f) ? sOther * -1.0f : sOther;
	}
	psPoint->fRadius = msGrowth.fTwig;
	psPoint->iParent = iFrom;
	psPoint->iNext = -1;
	psPoint->iYear = miYear;
	psPoint->iOrder = iOrder;
	psPoint->iNumber = miNumbers;
	psPoint->iCarried = 0;  //Counted, with those it's carried by, once the shoot is there.
	psPoint->uiBuds = (1u << msGrowth.iBuds) - 1;
	psPoint->bEnd = false;
	FindLight(psPoint);
	miNumbers++;
	return (int32)masPoints.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way the bud points: from the stem by the angle of a side branch.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::BudDirection(SFloat32Vec3* psDest, SGrowthPoint* psPoint, int32 iBud)
{
	SFloat32Vec3	sSide;
	float32			fAngle;

	Float32Vec3RotateAboutNormalisedAxis(&sSide, psPoint->sSide, iBud * 2.0f * N_PI / msGrowth.iBuds, psPoint->sDirection);
	fAngle = msGrowth.fAngle * GeneratorRandomBetween(0.8f, 1.2f, msGrowth.uiSeed, GRN_Angle, psPoint->iNumber, iBud);
	*psDest = psPoint->sDirection * cosf(fAngle) + sSide * sinf(fAngle);
	psDest->Normalize();
}


//////////////////////////////////////////////////////////////////////////
//
// A stem's thickness is by how many lengths it has ever carried, each a
// leaf's worth: so where a stem forks, the radii to the power fThicken
// add up to the one below's (the pipe model, Shinozaki 1964).
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::SetRadii(void)
{
	SGrowthPoint*	psPoint;
	lsize			u;

	for (u = 0; u < masPoints.NumElements(); u++)
	{
		psPoint = masPoints.Get(u);
		psPoint->fRadius = msGrowth.fTwig * powf((float32)((psPoint->iCarried > 1) ? psPoint->iCarried : 1), 1.0f / msGrowth.fThicken);
	}
}
