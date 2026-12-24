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
#include "StandardLib/ClassDefines.h"
#include "ShapeStems.h"


#define SHAPE_STEMS_DEPTH	64		//The deepest its boxes go, which halving their lengths never comes near.
#define SHAPE_STEMS_REACH	1.5f	//How much further than the nearest a length may be and still matter, in the larger's blend.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeStems::Init(CStems* pcStems, float32 fLeast, float32 fBlend)
{
	SStem*				psStem;
	SShapeStemLength*	psLength;
	float32				fStemBlend;
	int32				iNum;
	int32				i;
	lsize				uiFirst;
	lsize				u;

	PreInit();
	CShape::Init();
	masLengths.Init();
	masBoxes.Init();
	for (i = 0; i < (int32)pcStems->NumStems(); i++)
	{
		psStem = pcStems->GetStem(i);
		iNum = pcStems->NumThicker(psStem, fLeast);
		if (iNum < 2)
		{
			continue;
		}
		uiFirst = masLengths.NumElements();
		AddLengths(pcStems, i, iNum);
		TurnEvenly((int32)uiFirst);
		fStemBlend = (psStem->iParent == -1) ? 0.0f : fBlend * pcStems->GetJoint(psStem->iFirst)->fRadius;
		for (u = uiFirst; u < masLengths.NumElements(); u++)
		{
			psLength = masLengths.Get(u);
			psLength->fBlend = fStemBlend;
		}
	}
	MakeBoxes();
	PostInit();
}


void CShapeStems::Class(void)
{
	Transient();  //Made for one mesh: never saved.
	CShape::Class();
	U_Unknown(CArrayShapeStemLength, masLengths);
	U_Unknown(CArrayShapeStemBox, masBoxes);

	U_Unknown(SFloat32Bounds, msBounds);
}


void CShapeStems::Free(void)
{
	masBoxes.Kill();
	masLengths.Kill();
	CShape::Free();
}


lsize CShapeStems::NumLengths(void) const { return masLengths.NumElements(); }
void CShapeStems::GetBounds(SFloat32Bounds* psDest) { *psDest = msBounds; }


//////////////////////////////////////////////////////////////////////////
//
// A length whose radius changes by more than it's long is a ball in
// another, and left out: the length before or after it has the larger.
//
//////////////////////////////////////////////////////////////////////////
void CShapeStems::AddLengths(CStems* pcStems, int32 iStem, int32 iNum)
{
	SStemJoint*			psFrom;
	SStemJoint*			psTo;
	SShapeStemLength*	psLength;
	SFloat32Vec3		sAxis;
	float32				fLength;
	int32				iFirst;
	int32				i;

	iFirst = pcStems->GetStem(iStem)->iFirst;
	for (i = 0; i < iNum - 1; i++)
	{
		psFrom = pcStems->GetJoint(iFirst + i);
		psTo = pcStems->GetJoint(iFirst + i + 1);
		sAxis = psTo->sPosition - psFrom->sPosition;
		fLength = (float32)sAxis.Magnitude();
		if (fLength <= fabsf(psFrom->fRadius - psTo->fRadius) * 1.01f)
		{
			continue;
		}
		psLength = masLengths.Add();
		psLength->sFrom = psFrom->sPosition;
		psLength->fFrom = psFrom->fRadius;
		psLength->sAxis = sAxis / fLength;
		psLength->fLength = fLength;
		psLength->fSlope = (psFrom->fRadius - psTo->fRadius) / fLength;
		psLength->fAlong = psFrom->fAlong;
		psLength->fBlend = 0.0f;
		psLength->iStem = iStem;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where two lengths of a stem meet, it goes the way between theirs.
//
//////////////////////////////////////////////////////////////////////////
void CShapeStems::TurnEvenly(int32 iFirst)
{
	SShapeStemLength*	psLength;
	SShapeStemLength*	psBefore;
	int32				i;

	for (i = iFirst; i < (int32)masLengths.NumElements(); i++)
	{
		psLength = masLengths.Get(i);
		psLength->sFromWay = psLength->sAxis;
		psLength->sToWay = psLength->sAxis;
		if (i > iFirst)
		{
			psBefore = masLengths.Get(i - 1);
			Float32Vec3InterpolateNormal(&psLength->sFromWay, &psBefore->sAxis, &psLength->sAxis, 0.5f);
			psBefore->sToWay = psLength->sFromWay;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a point is from a length, and how far along it the ball is that
// it's nearest to: the one whose surface it would touch first.  With the
// radius falling as it goes, that's a little before the point beside it.
//
//////////////////////////////////////////////////////////////////////////
static float32 ShapeStemDistance(SShapeStemLength* psLength, SFloat32Vec3* psPosition, float32* pfAlong)
{
	SFloat32Vec3	sOffset;
	float32			fAlong;
	float32			fAcross;
	float32			fBeside;

	sOffset = *psPosition - psLength->sFrom;
	fBeside = Float32Vec3Dot(&sOffset, &psLength->sAxis);
	fAcross = sqrtf(maxf(0.0f, Float32Vec3Dot(&sOffset, &sOffset) - fBeside * fBeside));
	fAlong = fBeside - fAcross * psLength->fSlope / sqrtf(1.0f - psLength->fSlope * psLength->fSlope);
	fAlong = minf(maxf(fAlong, 0.0f), psLength->fLength);
	*pfAlong = fAlong;
	return sqrtf((fBeside - fAlong) * (fBeside - fAlong) + fAcross * fAcross) - (psLength->fFrom - fAlong * psLength->fSlope);
}


//How much of a length there is at a point it's fOwn from, over what's fDistance from it: all where it's nearer by its blend or more.
static float32 ShapeStemShare(SShapeStemLength* psLength, float32 fDistance, float32 fOwn)
{
	if (psLength->fBlend <= 0.0f)
	{
		return (fOwn < fDistance) ? 1.0f : 0.0f;
	}
	return minf(maxf(0.5f + 0.5f * (fDistance - fOwn) / psLength->fBlend, 0.0f), 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Each box is halved across the way its lengths' middles are most spread,
// until it has few.
//
//////////////////////////////////////////////////////////////////////////
void CShapeStems::MakeBoxes(void)
{
	SShapeStemBox*	psBox;
	float32			fGrown;
	int32			i;

	msBounds.Init();
	if (masLengths.NumElements() == 0)
	{
		msBounds.sMinimum.Zero();
		msBounds.sMaximum.Zero();
		return;
	}
	psBox = masBoxes.Add();
	psBox->iFirst = 0;
	psBox->iCount = (int32)masLengths.NumElements();
	for (i = 0; i < (int32)masBoxes.NumElements(); i++)
	{
		SplitBox(i);
	}
	msBounds = masBoxes.Get(0)->sBounds;
	fGrown = masBoxes.Get(0)->fBlend;
	msBounds.sMinimum -= SFloat32Vec3(fGrown, fGrown, fGrown);
	msBounds.sMaximum += SFloat32Vec3(fGrown, fGrown, fGrown);
}


void CShapeStems::SplitBox(int32 iBox)
{
	SShapeStemBox*		psBox;
	SShapeStemBox*		psChildren;
	SShapeStemLength*	psLength;
	SShapeStemLength	sSwap;
	SFloat32Bounds		sBounds;
	SFloat32Bounds		sMiddles;
	SFloat32Vec3		sSize;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3		sTo;
	float32				fTo;
	float32				fBlend;
	float32				fSplit;
	int32				iAxis;
	int32				iFirst;
	int32				iCount;
	int32				iLeft;
	int32				i;

	iFirst = masBoxes.Get(iBox)->iFirst;
	iCount = masBoxes.Get(iBox)->iCount;
	sBounds.Init();
	sMiddles.Init();
	fBlend = 0.0f;
	for (i = iFirst; i < iFirst + iCount; i++)
	{
		psLength = masLengths.Get(i);
		fBlend = maxf(fBlend, psLength->fBlend);
		sTo = psLength->sFrom + psLength->sAxis * psLength->fLength;
		fTo = psLength->fFrom - psLength->fSlope * psLength->fLength;
		sMiddle = psLength->sFrom - SFloat32Vec3(psLength->fFrom, psLength->fFrom, psLength->fFrom);
		sBounds.Add(&sMiddle);
		sMiddle = psLength->sFrom + SFloat32Vec3(psLength->fFrom, psLength->fFrom, psLength->fFrom);
		sBounds.Add(&sMiddle);
		sMiddle = sTo - SFloat32Vec3(fTo, fTo, fTo);
		sBounds.Add(&sMiddle);
		sMiddle = sTo + SFloat32Vec3(fTo, fTo, fTo);
		sBounds.Add(&sMiddle);
		sMiddle = (psLength->sFrom + sTo) * 0.5f;
		sMiddles.Add(&sMiddle);
	}
	psBox = masBoxes.Get(iBox);
	psBox->sBounds = sBounds;
	psBox->fBlend = fBlend;
	if (iCount <= SHAPE_STEMS_LEAF)
	{
		return;
	}

	sMiddles.GetSize(&sSize);
	iAxis = (sSize.x >= sSize.y) ? ((sSize.x >= sSize.z) ? 0 : 2) : ((sSize.y >= sSize.z) ? 1 : 2);
	fSplit = (Float32Vec3Axis(&sMiddles.sMinimum, iAxis) + Float32Vec3Axis(&sMiddles.sMaximum, iAxis)) * 0.5f;
	iLeft = iFirst;
	for (i = iFirst; i < iFirst + iCount; i++)
	{
		psLength = masLengths.Get(i);
		sMiddle = psLength->sFrom + psLength->sAxis * (psLength->fLength * 0.5f);
		if (Float32Vec3Axis(&sMiddle, iAxis) < fSplit)
		{
			sSwap = *psLength;
			*psLength = *masLengths.Get(iLeft);
			*masLengths.Get(iLeft) = sSwap;
			iLeft++;
		}
	}
	if ((iLeft == iFirst) || (iLeft == iFirst + iCount))  //All in one place.
	{
		iLeft = iFirst + iCount / 2;
	}

	i = (int32)masBoxes.NumElements();
	masBoxes.Get(iBox)->iFirst = i;
	masBoxes.Get(iBox)->iCount = 0;
	psChildren = masBoxes.Add();
	psChildren->iFirst = iFirst;
	psChildren->iCount = iLeft - iFirst;
	psChildren = masBoxes.Add();
	psChildren->iFirst = iLeft;
	psChildren->iCount = iFirst + iCount - iLeft;
}


//////////////////////////////////////////////////////////////////////////
//
// The lengths that can matter at a point, each stem's nearest only, in the
// stems' order, and how far each is.  The nearer child of a box is looked
// in first, so the nearest length is found early and most boxes are left
// alone.
//
//////////////////////////////////////////////////////////////////////////
int32 CShapeStems::FindNear(SFloat32Vec3* psPosition, int32* aiNear, float32* afNear)
{
	int32				aiBoxes[SHAPE_STEMS_DEPTH];
	float32				afBoxes[SHAPE_STEMS_DEPTH];
	SShapeStemBox*		psBox;
	SShapeStemLength*	psLength;
	float32				fNearest;
	float32				fBlend;
	float32				fDistance;
	float32				fOther;
	float32				fAlong;
	int32				iBoxes;
	int32				iNear;
	int32				iKept;
	int32				i;
	int32				j;

	iNear = 0;
	fNearest = FLOAT32_BOUNDS_LARGEST;
	fBlend = 0.0f;  //The nearest's.
	aiBoxes[0] = 0;
	afBoxes[0] = masBoxes.Get(0)->sBounds.Distance(psPosition);
	iBoxes = 1;
	while (iBoxes > 0)
	{
		iBoxes--;
		psBox = masBoxes.Get(aiBoxes[iBoxes]);
		if (afBoxes[iBoxes] > fNearest + SHAPE_STEMS_REACH * maxf(fBlend, psBox->fBlend))
		{
			continue;
		}
		if (psBox->iCount == 0)
		{
			fDistance = masBoxes.Get(psBox->iFirst)->sBounds.Distance(psPosition);
			fOther = masBoxes.Get(psBox->iFirst + 1)->sBounds.Distance(psPosition);
			i = (fDistance < fOther) ? 1 : 0;  //The further goes on first, to come off last.
			aiBoxes[iBoxes] = psBox->iFirst + i;
			afBoxes[iBoxes] = (i == 1) ? fOther : fDistance;
			aiBoxes[iBoxes + 1] = psBox->iFirst + 1 - i;
			afBoxes[iBoxes + 1] = (i == 1) ? fDistance : fOther;
			iBoxes += 2;
			continue;
		}
		for (i = psBox->iFirst; i < psBox->iFirst + psBox->iCount; i++)
		{
			psLength = masLengths.Get(i);
			fDistance = ShapeStemDistance(psLength, psPosition, &fAlong);
			if (fDistance < fNearest)
			{
				fNearest = fDistance;
				fBlend = psLength->fBlend;
			}
			if (fDistance > fNearest + SHAPE_STEMS_REACH * maxf(fBlend, psLength->fBlend))
			{
				continue;
			}
			for (j = iNear; (j > 0) && (masLengths.Get(aiNear[j - 1])->iStem > psLength->iStem); j--)
			{
			}
			if ((j > 0) && (masLengths.Get(aiNear[j - 1])->iStem == psLength->iStem))
			{
				if (fDistance < afNear[j - 1])
				{
					aiNear[j - 1] = i;
					afNear[j - 1] = fDistance;
				}
				continue;
			}
			if (iNear == SHAPE_STEMS_NEAR)
			{
				continue;
			}
			for (iKept = iNear; iKept > j; iKept--)
			{
				aiNear[iKept] = aiNear[iKept - 1];
				afNear[iKept] = afNear[iKept - 1];
			}
			aiNear[j] = i;
			afNear[j] = fDistance;
			iNear++;
		}
	}

	iKept = 0;
	for (i = 0; i < iNear; i++)
	{
		if (afNear[i] <= fNearest + SHAPE_STEMS_REACH * maxf(fBlend, masLengths.Get(aiNear[i])->fBlend))
		{
			aiNear[iKept] = aiNear[i];
			afNear[iKept] = afNear[i];
			iKept++;
		}
	}
	return iKept;
}


//////////////////////////////////////////////////////////////////////////
//
// The distance, and its gradient if psGradient isn't NULL.  Where a stem
// is within its blend of what those before it make, the two are joined by
// a parabola, whose gradient is theirs mixed by the same share.
//
//////////////////////////////////////////////////////////////////////////
float32 CShapeStems::Find(SFloat32Vec3* psPosition, SFloat32Vec3* psGradient)
{
	int32				aiNear[SHAPE_STEMS_NEAR];
	float32				afNear[SHAPE_STEMS_NEAR];
	SShapeStemLength*	psLength;
	SFloat32Vec3		sGradient;
	SFloat32Vec3		sCentre;
	float32				fDistance;
	float32				fShare;
	float32				fAlong;
	int32				iNear;
	int32				i;

	if (masBoxes.NumElements() == 0)
	{
		if (psGradient != NULL)
		{
			psGradient->Init(0.0f, 1.0f, 0.0f);
		}
		return FLOAT32_BOUNDS_LARGEST;
	}
	iNear = FindNear(psPosition, aiNear, afNear);
	fDistance = 0.0f;
	for (i = 0; i < iNear; i++)
	{
		psLength = masLengths.Get(aiNear[i]);
		fShare = (i == 0) ? 1.0f : ShapeStemShare(psLength, fDistance, afNear[i]);
		fDistance = fDistance + (afNear[i] - fDistance) * fShare - psLength->fBlend * fShare * (1.0f - fShare);
		if ((psGradient != NULL) && (fShare > 0.0f))
		{
			ShapeStemDistance(psLength, psPosition, &fAlong);
			sCentre = psLength->sFrom + psLength->sAxis * fAlong;
			sGradient = *psPosition - sCentre;
			if (sGradient.SquareMagnitude() > 0.0f)
			{
				sGradient.Normalize();
			}
			else
			{
				sGradient = psLength->sAxis;
			}
			*psGradient = (i == 0) ? sGradient : *psGradient * (1.0f - fShare) + sGradient * fShare;
		}
	}
	return fDistance;
}


float32 CShapeStems::Distance(SFloat32Vec3* psPosition) { return Find(psPosition, NULL); }
void CShapeStems::Gradient(SFloat32Vec3* psDest, SFloat32Vec3* psPosition) { Find(psPosition, psDest); }


//////////////////////////////////////////////////////////////////////////
//
// The same stems and shares Find blends the distance by.  One that's all
// there is at the point leaves none of those before it.
//
//////////////////////////////////////////////////////////////////////////
int32 CShapeStems::FindPlaces(SFloat32Vec3* psPosition, SShapeStemPlace* asPlaces, int32 iMost)
{
	int32				aiNear[SHAPE_STEMS_NEAR];
	float32				afNear[SHAPE_STEMS_NEAR];
	SShapeStemLength*	psLength;
	SShapeStemPlace*	psPlace;
	float32				fDistance;
	float32				fShare;
	float32				fAlong;
	int32				iNear;
	int32				iPlaces;
	int32				i;

	if (masBoxes.NumElements() == 0)
	{
		return 0;
	}
	iNear = FindNear(psPosition, aiNear, afNear);
	fDistance = 0.0f;
	iPlaces = 0;
	for (i = 0; i < iNear; i++)
	{
		psLength = masLengths.Get(aiNear[i]);
		fShare = (i == 0) ? 1.0f : ShapeStemShare(psLength, fDistance, afNear[i]);
		fDistance = fDistance + (afNear[i] - fDistance) * fShare - psLength->fBlend * fShare * (1.0f - fShare);
		if (fShare <= 0.0f)
		{
			continue;
		}
		iPlaces = (fShare >= 1.0f) ? 0 : iPlaces;
		if (iPlaces == iMost)
		{
			break;
		}
		ShapeStemDistance(psLength, psPosition, &fAlong);
		psPlace = &asPlaces[iPlaces];
		psPlace->iStem = psLength->iStem;
		psPlace->fAlong = psLength->fAlong + fAlong;
		psPlace->fRadius = psLength->fFrom - fAlong * psLength->fSlope;
		Float32Vec3InterpolateNormal(&psPlace->sWay, &psLength->sFromWay, &psLength->sToWay, fAlong / psLength->fLength);
		psPlace->sCentre = psLength->sFrom + psLength->sAxis * fAlong;
		psPlace->fShare = fShare;
		iPlaces++;
	}
	return iPlaces;
}
