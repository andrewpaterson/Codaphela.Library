#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/Timer.h"
#include "ProceduralLib/Growth.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestGrowthPlant(CGrowth* pcGrowth, SGrowth* psGrowth, int32 iYears)
{
	SFloat32Vec3	sPosition;

	sPosition.Zero();
	pcGrowth->Init(psGrowth);
	pcGrowth->Plant(&sPosition);
	AssertTrue(pcGrowth->Grow(iYears));
}


//How many of the two's points differ in anything there is to a point.
static int32 TestGrowthDifferences(CGrowth* pcOne, CGrowth* pcTwo)
{
	SGrowthPoint*	psOne;
	SGrowthPoint*	psTwo;
	int32			iDifferent;
	lsize			u;

	iDifferent = 0;
	for (u = 0; (u < pcOne->NumPoints()) && (u < pcTwo->NumPoints()); u++)
	{
		psOne = pcOne->GetPoint(u);
		psTwo = pcTwo->GetPoint(u);
		if (!((psOne->sPosition == psTwo->sPosition) && (psOne->sDirection == psTwo->sDirection) && (psOne->sSide == psTwo->sSide) && (psOne->fRadius == psTwo->fRadius) &&
			  (psOne->iParent == psTwo->iParent) && (psOne->iNext == psTwo->iNext) && (psOne->iYear == psTwo->iYear) && (psOne->iOrder == psTwo->iOrder) &&
			  (psOne->iNumber == psTwo->iNumber) && (psOne->uiBuds == psTwo->uiBuds) && (psOne->bEnd == psTwo->bEnd)))
		{
			iDifferent++;
		}
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthShade(void)
{
	CGrowthShade	cShade;
	SFloat32Vec3	sPart;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sLighter;

	cShade.Init(0.5f, 0.25f);
	sPart.Init(-0.1f, 0.1f, 0.1f);
	AssertFloat(0.0f, cShade.Get(&sPart), 6);

	cShade.Add(&sPart, 1);
	AssertFloat(0.25f, cShade.Get(&sPart), 6);
	sPosition.Init(-0.1f, -0.1f, 0.1f);  //A layer down.
	AssertFloat(0.125f, cShade.Get(&sPosition), 6);
	sPosition.Init(0.4f, -0.1f, -0.4f);  //And its corner.
	AssertFloat(0.125f, cShade.Get(&sPosition), 6);
	sPosition.Init(0.6f, -0.1f, 0.1f);  //Past it.
	AssertFloat(0.0f, cShade.Get(&sPosition), 6);
	sPosition.Init(-0.1f, 0.6f, 0.1f);  //Above.
	AssertFloat(0.0f, cShade.Get(&sPosition), 6);
	sPosition.Init(-0.1f, -2.9f, 0.1f);  //The last layer.
	AssertFloat(0.25f / 64.0f, cShade.Get(&sPosition), 6);
	sPosition.Init(-0.1f, -3.1f, 0.1f);
	AssertFloat(0.0f, cShade.Get(&sPosition), 6);

	//Beside the part it's lighter away from it, and up.
	sPosition.Init(0.4f, 0.1f, 0.1f);
	cShade.Lighter(&sLighter, &sPosition);
	AssertTrue(sLighter.x > 0.5f);
	AssertTrue(sLighter.y > 0.0f);
	AssertFloat(0.0f, sLighter.z, 5);
	AssertFloat(1.0f, sLighter.Magnitude(), 5);
	sPosition.Init(50.0f, 50.0f, 50.0f);
	cShade.Lighter(&sLighter, &sPosition);
	AssertFloat(0.0f, sLighter.Magnitude(), 6);

	//A second far off, so the table is made again and the first is still there.
	sPosition.Init(-40.0f, 30.0f, 25.0f);
	cShade.Add(&sPosition, 3);
	AssertFloat(0.75f, cShade.Get(&sPosition), 6);
	AssertFloat(0.25f, cShade.Get(&sPart), 6);
	cShade.Add(&sPosition, -3);
	AssertFloat(0.0f, cShade.Get(&sPosition), 6);
	cShade.Add(&sPart, -1);
	AssertFloat(0.0f, cShade.Get(&sPart), 6);
	cShade.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same twice, the same whichever way its years are had, and another
// for another seed.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthYears(void)
{
	SGrowth	sGrowth;
	CGrowth	cTen;
	CGrowth	cTwenty;
	CGrowth	cGrown;
	int32	iStop;

	sGrowth.Init();
	TestGrowthPlant(&cTen, &sGrowth, 10);
	TestGrowthPlant(&cTwenty, &sGrowth, 20);
	TestGrowthPlant(&cGrown, &sGrowth, 10);
	AssertInt(10, cTen.GetYear());
	AssertTrue(cTen.NumPoints() > 20);
	AssertTrue(cTwenty.NumPoints() > cTen.NumPoints() * 2);
	AssertLSize(cTen.NumPoints(), cGrown.NumPoints());
	AssertInt(0, TestGrowthDifferences(&cTen, &cGrown));
	AssertTrue(cGrown.Grow(10));
	AssertLSize(cTwenty.NumPoints(), cGrown.NumPoints());
	AssertInt(0, TestGrowthDifferences(&cTwenty, &cGrown));
	cGrown.Kill();
	cTwenty.Kill();

	sGrowth.uiSeed = 2;
	TestGrowthPlant(&cGrown, &sGrowth, 10);
	AssertTrue(TestGrowthDifferences(&cTen, &cGrown) > 10);
	iStop = 1;
	AssertFalse(cGrown.Grow(10, &iStop));
	AssertInt(10, cGrown.GetYear());
	cGrown.Kill();
	cTen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every point is after its parent and no thicker, its stem ends where the
// next begins, and its side is across it.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthSkeleton(void)
{
	SGrowth			sGrowth;
	CGrowth			cGrowth;
	SGrowthPoint*	psPoint;
	SGrowthPoint*	psParent;
	SFloat32Vec3	sLength;
	int32			iThicker;
	int32			iDisjoint;
	int32			iWrong;
	int32			iTrunk;
	lsize			u;

	sGrowth.Init();
	TestGrowthPlant(&cGrowth, &sGrowth, 20);
	iThicker = 0;
	iDisjoint = 0;
	iWrong = 0;
	iTrunk = 0;
	for (u = 1; u < cGrowth.NumPoints(); u++)
	{
		psPoint = cGrowth.GetPoint(u);
		AssertTrue((psPoint->iParent >= 0) && (psPoint->iParent < (int32)u));
		psParent = cGrowth.GetPoint(psPoint->iParent);
		iThicker += (psPoint->fRadius > psParent->fRadius) ? 1 : 0;
		sLength = psPoint->sPosition - psParent->sPosition;
		iDisjoint += (fabsf(Float32Vec3Dot(&sLength, &psPoint->sDirection) - sLength.Magnitude()) > 1e-4f) ? 1 : 0;
		iDisjoint += ((sLength.Magnitude() < sGrowth.fLength * 0.99f) || (sLength.Magnitude() > sGrowth.fLength * 2.01f)) ? 1 : 0;
		iWrong += (fabsf(Float32Vec3Dot(&psPoint->sSide, &psPoint->sDirection)) > 1e-4f) ? 1 : 0;
		iWrong += (psPoint->iYear < psParent->iYear) ? 1 : 0;
		iWrong += (psPoint->iOrder != psParent->iOrder + ((psParent->iNext == (int32)u) ? 0 : 1)) ? 1 : 0;
		iTrunk += (psPoint->iOrder == 0) ? 1 : 0;
	}
	AssertInt(0, iThicker);
	AssertInt(0, iDisjoint);
	AssertInt(0, iWrong);
	AssertTrue(iTrunk > 5);
	AssertTrue(cGrowth.GetPoint(0)->fRadius > sGrowth.fTwig * 5.0f);
	AssertFloat(sGrowth.fTwig * powf((float32)cGrowth.GetPoint(0)->iCarried, 1.0f / sGrowth.fThicken), cGrowth.GetPoint(0)->fRadius, 5);
	AssertTrue(cGrowth.GetPoint(0)->iCarried >= (int32)cGrowth.NumPoints());
	cGrowth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What shades one side of it leaves less there.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthShaded(void)
{
	SGrowth			sGrowth;
	CGrowth			cGrowth;
	SFloat32Vec3	sPosition;
	int32			iShaded;
	int32			iLit;
	int32			iPass;
	int32			i;
	int32			j;
	lsize			u;

	for (iPass = 0; iPass < 2; iPass++)
	{
		sGrowth.Init();
		cGrowth.Init(&sGrowth);
		sPosition.Zero();
		cGrowth.Plant(&sPosition);
		if (iPass == 1)
		{
			for (i = 0; i < 60; i++)
			{
				for (j = -30; j <= 30; j++)
				{
					sPosition.Init(1.0f, i * 0.15f, j * 0.15f);
					cGrowth.AddShade(&sPosition, 5);
				}
			}
		}
		AssertTrue(cGrowth.Grow(18));
		iShaded = 0;
		iLit = 0;
		for (u = 0; u < cGrowth.NumPoints(); u++)
		{
			iShaded += (cGrowth.GetPoint(u)->sPosition.x > 0.3f) ? 1 : 0;
			iLit += (cGrowth.GetPoint(u)->sPosition.x < -0.3f) ? 1 : 0;
		}
		if (iPass == 0)
		{
			AssertTrue(iShaded * 2 > iLit);
			AssertTrue(iLit * 2 > iShaded);
		}
		else
		{
			AssertTrue(iShaded * 3 < iLit);
		}
		cGrowth.Kill();
	}
}


//How far up the trunk goes, as a share of the whole height, and how far from straight up its top is, as a share of its own.
static void TestGrowthTrunk(CGrowth* pcGrowth, float32* pfTall, float32* pfLean)
{
	SGrowthPoint*	psPoint;
	float32			fHighest;
	int32			iPoint;
	lsize			u;

	fHighest = 0.0f;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		fHighest = (pcGrowth->GetPoint(u)->sPosition.y > fHighest) ? pcGrowth->GetPoint(u)->sPosition.y : fHighest;
	}
	iPoint = 0;
	while (pcGrowth->GetPoint(iPoint)->iNext != -1)
	{
		iPoint = pcGrowth->GetPoint(iPoint)->iNext;
	}
	psPoint = pcGrowth->GetPoint(iPoint);
	*pfTall = psPoint->sPosition.y / fHighest;
	*pfLean = sqrtf(psPoint->sPosition.x * psPoint->sPosition.x + psPoint->sPosition.z * psPoint->sPosition.z) / psPoint->sPosition.y;
}


//The thickest side branch of the trunk, as a share of the trunk's foot.
static float32 TestGrowthThickest(CGrowth* pcGrowth)
{
	SGrowthPoint*	psPoint;
	float32			fThickest;
	lsize			u;

	fThickest = 0.0f;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		if ((psPoint->iOrder == 1) && (psPoint->fRadius > fThickest))
		{
			fThickest = psPoint->fRadius;
		}
	}
	return fThickest / pcGrowth->GetPoint(0)->fRadius;
}


//////////////////////////////////////////////////////////////////////////
//
// Much kept for the trunk makes one straight stem to the top, with
// everything else thin beside it.  Little doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthStems(void)
{
	SGrowth	sGrowth;
	CGrowth	cGrowth;
	float32	fTall;
	float32	fLean;

	sGrowth.Init();
	sGrowth.fForks = 0.0f;
	sGrowth.fTrunk = 0.65f;
	TestGrowthPlant(&cGrowth, &sGrowth, 15);
	TestGrowthTrunk(&cGrowth, &fTall, &fLean);
	AssertTrue(fTall > 0.95f);
	AssertTrue(fLean < 0.15f);
	AssertTrue(TestGrowthThickest(&cGrowth) < 0.6f);
	cGrowth.Kill();

	sGrowth.fTrunk = 0.4f;
	TestGrowthPlant(&cGrowth, &sGrowth, 15);
	AssertTrue(TestGrowthThickest(&cGrowth) > 0.7f);
	cGrowth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a clipped plant's shape has in it: a block, one that's narrower at
// the top, and one with round edges, with some off each side or none.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthClipShape(void)
{
	SGrowthClip		sClip;
	SFloat32Vec3	sOut;

	sClip.fHigh = 2.0f;
	sClip.fOut = 1.0f;
	sClip.fTaper = 0.0f;
	sClip.fRound = 0.0f;
	sOut.Init(0.95f, 1.95f, 0.95f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	AssertFalse(sClip.IsInside(&sOut, 0.1f));
	sOut.Init(1.05f, 0.0f, 0.0f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 0.0f, 1.05f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 2.05f, 0.0f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));

	sClip.fTaper = 0.5f;
	sOut.Init(0.0f, 0.05f, 0.95f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 1.0f, 0.7f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 1.0f, 0.8f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 1.95f, 0.55f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));

	sClip.fTaper = 0.0f;
	sClip.fRound = 1.0f;
	sOut.Init(0.0f, 1.95f, 0.0f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 0.5f, 0.95f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 1.65f, 0.7f);
	AssertTrue(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.0f, 1.75f, 0.75f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));
	sOut.Init(0.8f, 0.5f, 0.8f);
	AssertFalse(sClip.IsInside(&sOut, 0.0f));
}


static void TestGrowthHedge(CGrowth* pcGrowth, SGrowth* psGrowth, int32 iYears)
{
	SFloat32Vec3	sPosition;
	int32			i;

	pcGrowth->Init(psGrowth);
	for (i = 0; i < 3; i++)
	{
		sPosition.Init((i - 1) * 0.6f, 0.0f, 0.0f);
		pcGrowth->Plant(&sPosition);
	}
	pcGrowth->Grow(iYears);
}


//////////////////////////////////////////////////////////////////////////
//
// Three plants clipped as a hedge stay in its shape and fill it, down to
// the ground, with that year's growth.  They get no denser as they get
// older, and growing on makes the same as growing at once.
//
//////////////////////////////////////////////////////////////////////////
void TestGrowthClipped(void)
{
	SGrowth			sGrowth;
	CGrowth			cGrowth;
	CGrowth			cOther;
	SGrowthPoint*	psPoint;
	float32			fHigh;
	float32			fOut;
	int32			aiNew[2][2];  //This year's at each side, in the lower half and the upper.
	int32			iPoints;
	int32			i;
	lsize			u;

	sGrowth.Init();
	sGrowth.fLength = 0.1f;
	sGrowth.fTrunk = 0.42f;
	sGrowth.fAngle = 1.2f;
	sGrowth.iBuds = 3;
	sGrowth.fShade = 0.06f;
	sGrowth.fVigour = 1.3f;
	sGrowth.sClip.fHigh = 1.0f;
	sGrowth.sClip.fOut = 0.5f;
	TestGrowthHedge(&cGrowth, &sGrowth, 14);
	fHigh = 0.0f;
	fOut = 0.0f;
	memset(aiNew, 0, sizeof(aiNew));
	for (u = 0; u < cGrowth.NumPoints(); u++)
	{
		psPoint = cGrowth.GetPoint(u);
		AssertTrue(psPoint->iParent < (int32)u);
		AssertTrue((psPoint->sPosition.y <= 1.0f) && (fabsf(psPoint->sPosition.z) <= 0.5f) && (fabsf(psPoint->sPosition.x) <= 1.1f));
		fHigh = maxf(fHigh, psPoint->sPosition.y);
		fOut = maxf(fOut, fabsf(psPoint->sPosition.z));
		if ((psPoint->iYear == 14) && (fabsf(psPoint->sPosition.z) > 0.3f))
		{
			aiNew[(psPoint->sPosition.z > 0.0f) ? 1 : 0][(psPoint->sPosition.y > 0.5f) ? 1 : 0]++;
		}
	}
	AssertTrue(fHigh > 0.95f);
	AssertTrue(fOut > 0.47f);
	for (i = 0; i < 2; i++)
	{
		AssertTrue(aiNew[i][0] > 50);
		AssertTrue(aiNew[i][0] * 4 > aiNew[i][1]);
	}

	iPoints = (int32)cGrowth.NumPoints();
	cGrowth.Grow(12);
	AssertTrue((cGrowth.NumPoints() > iPoints / 3) && (cGrowth.NumPoints() < iPoints * 2));
	TestGrowthHedge(&cOther, &sGrowth, 26);
	AssertInt(0, TestGrowthDifferences(&cGrowth, &cOther));
	cOther.Kill();
	cGrowth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Seconds and points for trees of several ages, run when GROWTH_REPORT
// is set.  GROWTH_FILE names a file their stems are written to, as text.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report of times, for a person to read
void TestGrowthReport(void)
{
	SGrowth			sGrowth;
	CGrowth			cGrowth;
	SGrowthPoint*	psPoint;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sPosition;
	CTimer			cTimer;
	FILE*			pvFile;
	int32			iYears;
	int32			iKind;
	lsize			u;

	pvFile = (getenv("GROWTH_FILE") != NULL) ? fopen(getenv("GROWTH_FILE"), "w") : NULL;
	printf("\nTrunk  Years   Points    Radius    Height   Seconds\n");
	cTimer.Init();
	for (iKind = 0; iKind < 3; iKind++)
	{
		for (iYears = 10; iYears <= 40; iYears += 10)
		{
			sGrowth.Init();
			sGrowth.fTrunk = 0.46f + 0.06f * iKind;
			cGrowth.Init(&sGrowth);
			sPosition.Zero();
			cGrowth.Plant(&sPosition);
			cTimer.Update();
			cGrowth.Grow(iYears);
			cTimer.Update();
			for (u = 0; u < cGrowth.NumPoints(); u++)
			{
				psPoint = cGrowth.GetPoint(u);
				Float32Vec3Maximize(&sPosition, &sPosition, &psPoint->sPosition);
				if ((pvFile != NULL) && (psPoint->iParent != -1))
				{
					sFrom = cGrowth.GetPoint(psPoint->iParent)->sPosition;
					fprintf(pvFile, "%d %d %g %g %g %g %g %g %g\n", iKind, iYears, sFrom.x, sFrom.y, sFrom.z, psPoint->sPosition.x, psPoint->sPosition.y, psPoint->sPosition.z, psPoint->fRadius);
				}
			}
			printf("%5.2f %6d %8d %9.3f %9.2f %9.3f\n", sGrowth.fTrunk, iYears, (int)cGrowth.NumPoints(), cGrowth.GetPoint(0)->fRadius, sPosition.y, cTimer.GetUpdateTimeInSeconds());
			cGrowth.Kill();
		}
	}
	cTimer.Kill();
	if (pvFile != NULL)
	{
		fclose(pvFile);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGrowth(void)
{
	BeginTests();

	TestGrowthShade();
	TestGrowthYears();
	TestGrowthSkeleton();
	TestGrowthShaded();
	TestGrowthStems();
	TestGrowthClipShape();
	TestGrowthClipped();
	if (getenv("GROWTH_REPORT") != NULL)
	{
		TestGrowthReport();
	}

	TestStatistics();
}
