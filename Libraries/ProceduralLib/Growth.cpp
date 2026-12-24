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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::Init(SGrowth* psGrowth)
{
	msGrowth = *psGrowth;
	masPoints.Init();
	masFlows.Init();
	mcShade.Init(msGrowth.fLength, msGrowth.fShade);
	miYear = 0;
	miNumbers = 0;
}


void CGrowth::Kill(void)
{
	mcShade.Kill();
	masFlows.Kill();
	masPoints.Kill();
}


void CGrowth::AddShade(SFloat32Vec3* psPosition, int32 iTimes) { mcShade.Add(psPosition, iTimes); }
lsize CGrowth::NumPoints(void) const { return masPoints.NumElements(); }
SGrowthPoint* CGrowth::GetPoint(lsize uiPoint) { return masPoints.Get(uiPoint); }
int32 CGrowth::GetYear(void) const { return miYear; }
SGrowth* CGrowth::GetGrowth(void) { return &msGrowth; }


//////////////////////////////////////////////////////////////////////////
//
// Another plant, with nothing but an end pointing up.  Those planted
// shade each other.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::Plant(SFloat32Vec3* psPosition)
{
	SGrowthPoint*	psPoint;
	float32			fSide;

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
	miNumbers++;
	mcShade.Add(psPosition, 1);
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
// each is whole when it's added to its parent's.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::GatherLight(void)
{
	SGrowthPoint*	psPoint;
	SGrowthFlow*	psFlow;
	SGrowthFlow*	psParent;
	float32			fLit;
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
		psFlow->fLit = (fLit > 0.0f) ? fLit : 0.0f;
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
		psFlow->iLengths++;
		if (psPoint->iParent != -1)
		{
			psParent = masFlows.Get(psPoint->iParent);
			psParent->fLight += psFlow->fLight;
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
	CArrayGrowthCells	aiMoved;  //Where each point goes, -1 for one shed.
	SGrowthPoint*		psPoint;
	SGrowthPoint*		psParent;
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
		if (psPoint->iParent != -1)
		{
			psParent = masPoints.Get(psPoint->iParent);
			psFlow->bShed = masFlows.Get(psPoint->iParent)->bShed ||
							((psParent->iNext != i) && (psPoint->iYear < miYear - 1) && (psFlow->fLight < msGrowth.fShed * psFlow->iLengths));
		}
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
				mcShade.Add(&psPoint->sPosition, -1);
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
			psFlow->fShare = msGrowth.fVigour * psFlow->fLight;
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
		mcShade.Add(&masPoints.Get(i)->sPosition, 1);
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
// or down, and a little at random.
//
//////////////////////////////////////////////////////////////////////////
void CGrowth::GrowShoot(int32 iFrom, int32 iBud, float32 fShare)
{
	SFloat32Vec3	sDirection;
	SFloat32Vec3	sLighter;
	SFloat32Vec3	sWander;
	SGrowthPoint*	psPoint;
	float32			fRise;
	int32			iLengths;
	int32			iOrder;
	int32			iPoint;
	int32			i;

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

	fRise = (iOrder == 0) ? GROWTH_TRUNK_RISE : msGrowth.fRise;
	iPoint = iFrom;
	for (i = 0; i < iLengths; i++)
	{
		mcShade.Lighter(&sLighter, &masPoints.Get(iPoint)->sPosition);
		sWander.Init(GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderX, miNumbers), GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderY, miNumbers),
			GeneratorRandomBetween(-1.0f, 1.0f, msGrowth.uiSeed, GRN_WanderZ, miNumbers));
		sDirection += sLighter * msGrowth.fLight + sWander * msGrowth.fWander;
		sDirection.y += fRise;
		sDirection.Normalize();
		iPoint = AddPoint(iPoint, iOrder, &sDirection, msGrowth.fLength * fShare / iLengths);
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
// A length of stem on from iFrom, with a bud waiting at each of its
// places.  They're turned from those of the length before.
//
//////////////////////////////////////////////////////////////////////////
int32 CGrowth::AddPoint(int32 iFrom, int32 iOrder, SFloat32Vec3* psDirection, float32 fLength)
{
	SGrowthPoint*	psPoint;
	SGrowthPoint	sFrom;
	SFloat32Vec3	sSide;
	SFloat32Vec3	sOther;

	sFrom = *masPoints.Get(iFrom);
	psPoint = masPoints.Add();
	psPoint->sPosition = sFrom.sPosition + *psDirection * fLength;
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
	psPoint->fRadius = msGrowth.fTwig;
	psPoint->iParent = iFrom;
	psPoint->iNext = -1;
	psPoint->iYear = miYear;
	psPoint->iOrder = iOrder;
	psPoint->iNumber = miNumbers;
	psPoint->iCarried = 0;  //Counted, with those it's carried by, once the shoot is there.
	psPoint->uiBuds = (1u << msGrowth.iBuds) - 1;
	psPoint->bEnd = false;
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
