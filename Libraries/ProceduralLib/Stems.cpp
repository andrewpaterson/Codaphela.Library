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
#include "Stems.h"


#define STEMS_FLARE_HEIGHT	2.5f	//How far up a trunk its flare has fallen to a third, in its radii.
#define STEMS_ROOT_JOINTS	7
#define STEMS_ROOT_FROM		1.2f	//How high on a trunk its roots leave it, in its radii.
#define STEMS_ROOT_THICK	0.45f	//A root's thickness where it leaves, a share of the trunk's.


//What a random number is for (GeneratorRandom).
enum EStemsRandom
{
	SRN_RootAround = 1100,
	SRN_RootReach,
	SRN_RootBend,
};


void CStems::Init(void)
{
	masStems.Init();
	masJoints.Init();
}


void CStems::Kill(void)
{
	masJoints.Kill();
	masStems.Kill();
}


lsize CStems::NumStems(void) const { return masStems.NumElements(); }
SStem* CStems::GetStem(lsize uiStem) { return masStems.Get(uiStem); }
lsize CStems::NumJoints(void) const { return masJoints.NumElements(); }
SStemJoint* CStems::GetJoint(lsize uiJoint) { return masJoints.Get(uiJoint); }


int32 CStems::NumThicker(SStem* psStem, float32 fRadius)
{
	int32	i;

	for (i = 0; i < psStem->iNum; i++)
	{
		if (masJoints.Get(psStem->iFirst + i)->fRadius < fRadius)
		{
			break;
		}
	}
	return i;
}


SStem* CStems::AddStem(int32 iParent, int32 iOrder, int32 iNumber)
{
	SStem*	psStem;

	psStem = masStems.Add();
	psStem->iFirst = (int32)masJoints.NumElements();
	psStem->iNum = 0;
	psStem->iParent = iParent;
	psStem->iOrder = iOrder;
	psStem->iNumber = iNumber;
	return psStem;
}


void CStems::AddJoint(SStem* psStem, SFloat32Vec3* psPosition, float32 fRadius, int32 iPoint)
{
	SStemJoint*		psJoint;
	SStemJoint*		psLast;
	SFloat32Vec3	sLength;

	psJoint = masJoints.Add();
	psJoint->sPosition = *psPosition;
	psJoint->fRadius = fRadius;
	psJoint->fAlong = 0.0f;
	psJoint->iPoint = iPoint;
	if (psStem->iNum > 0)
	{
		psLast = masJoints.Get(masJoints.NumElements() - 2);
		sLength = *psPosition - psLast->sPosition;
		psJoint->fAlong = psLast->fAlong + (float32)sLength.Magnitude();
	}
	psStem->iNum++;
}


//////////////////////////////////////////////////////////////////////////
//
// A stem begins at each trunk's foot and at each point its parent's stem
// doesn't go on to.  A branch is as thick from its parent's axis as it is
// at its own first point.
//
//////////////////////////////////////////////////////////////////////////
void CStems::Make(CGrowth* pcGrowth, SStemRoots* psRoots)
{
	CArrayGrowthCells	aiStems;  //The stem each point is in.
	SGrowthPoint*		psPoint;
	SGrowthPoint*		psParent;
	SStem*				psStem;
	int32				iStem;
	int32				iPoint;
	int32				i;

	masStems.Kill();
	masJoints.Kill();
	Init();
	aiStems.Init();
	aiStems.Resize(pcGrowth->NumPoints());
	for (i = 0; i < (int32)pcGrowth->NumPoints(); i++)
	{
		psPoint = pcGrowth->GetPoint(i);
		psParent = (psPoint->iParent == -1) ? NULL : pcGrowth->GetPoint(psPoint->iParent);
		if ((psParent != NULL) && (psParent->iNext == i))
		{
			continue;
		}
		iStem = (int32)masStems.NumElements();
		psStem = AddStem((psParent == NULL) ? -1 : *aiStems.Get(psPoint->iParent), psPoint->iOrder, psPoint->iNumber);
		if (psParent != NULL)
		{
			AddJoint(psStem, &psParent->sPosition, psPoint->fRadius, psPoint->iParent);
		}
		for (iPoint = i; iPoint != -1; iPoint = pcGrowth->GetPoint(iPoint)->iNext)
		{
			AddJoint(psStem, &pcGrowth->GetPoint(iPoint)->sPosition, pcGrowth->GetPoint(iPoint)->fRadius, iPoint);
			*aiStems.Get(iPoint) = iStem;
		}
		if (psParent == NULL)
		{
			AddRoots(iStem, psRoots);
			Flare(masStems.Get(iStem), psRoots);
		}
	}
	aiStems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A trunk is wider towards its foot, falling away smoothly up it.
//
//////////////////////////////////////////////////////////////////////////
void CStems::Flare(SStem* psTrunk, SStemRoots* psRoots)
{
	SStemJoint*	psJoint;
	float32		fRadius;
	int32		i;

	fRadius = masJoints.Get(psTrunk->iFirst)->fRadius;
	for (i = 0; i < psTrunk->iNum; i++)
	{
		psJoint = masJoints.Get(psTrunk->iFirst + i);
		psJoint->fRadius *= 1.0f + psRoots->fFlare * expf(-psJoint->fAlong / (fRadius * STEMS_FLARE_HEIGHT));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Roots go out from low on the trunk, evenly round it but for chance, and
// down into the ground, thinner as they go.
//
//////////////////////////////////////////////////////////////////////////
void CStems::AddRoots(int32 iTrunk, SStemRoots* psRoots)
{
	SStem*			psStem;
	SFloat32Vec3	sFoot;
	SFloat32Vec3	sPosition;
	float32			fRadius;
	float32			fAround;
	float32			fReach;
	float32			fBend;
	float32			fShare;
	int32			iNumber;
	int32			i;
	int32			j;

	sFoot = masJoints.Get(masStems.Get(iTrunk)->iFirst)->sPosition;
	fRadius = masJoints.Get(masStems.Get(iTrunk)->iFirst)->fRadius;
	for (i = 0; i < psRoots->iRoots; i++)
	{
		iNumber = masStems.Get(iTrunk)->iNumber * 64 + i;
		fAround = (i + GeneratorRandomBetween(-0.3f, 0.3f, psRoots->uiSeed, SRN_RootAround, iNumber)) * 2.0f * N_PI / psRoots->iRoots;
		fReach = psRoots->fReach * fRadius * GeneratorRandomBetween(0.7f, 1.3f, psRoots->uiSeed, SRN_RootReach, iNumber);
		fBend = GeneratorRandomBetween(-0.5f, 0.5f, psRoots->uiSeed, SRN_RootBend, iNumber);
		psStem = AddStem(iTrunk, 1, iNumber);
		for (j = 0; j < STEMS_ROOT_JOINTS; j++)
		{
			fShare = (float32)j / (STEMS_ROOT_JOINTS - 1);
			sPosition.Init(cosf(fAround + fBend * fShare) * fReach * fShare, fRadius * (STEMS_ROOT_FROM * (1.0f - fShare) * (1.0f - fShare) - 0.8f * fShare), sinf(fAround + fBend * fShare) * fReach * fShare);
			sPosition += sFoot;
			AddJoint(psStem, &sPosition, fRadius * STEMS_ROOT_THICK * (1.0f - 0.7f * fShare), -1);
		}
	}
}
