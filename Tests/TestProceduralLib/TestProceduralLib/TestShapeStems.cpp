#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshGenerator.h"
#include "ProceduralLib/ShapeStems.h"
#include "ProceduralLib/SolidStems.h"
#include "TestLib/Assert.h"


//A texture that is how far up a point is, in its red, and across, in its green and blue.
class CTestStemsTexture : public CSolidTexture
{
CONSTRUCTABLE(CTestStemsTexture);
DESTRUCTABLE(CTestStemsTexture);
public:
	void	Class(void) override;

protected:
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
};


void CTestStemsTexture::Class(void)
{
	Transient();
	CSolidTexture::Class();
	M_Class();
}


void CTestStemsTexture::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	psSample->sColour.x = psPosition->y;
	psSample->sColour.y = psPosition->x;
	psSample->sColour.z = psPosition->z;
	psSample->fHeight = psNormal->y;
}


//A trunk straight up two high, and a branch level from halfway up it, two long.
static void TestShapeStemsLevel(CStems* pcStems)
{
	SStem*			psStem;
	SFloat32Vec3	sPosition;
	int32			i;

	pcStems->Init();
	psStem = pcStems->AddStem(-1, 0);
	for (i = 0; i <= 4; i++)
	{
		sPosition.Init(0.0f, i * 0.5f, 0.0f);
		pcStems->AddJoint(psStem, &sPosition, 0.2f);
	}
	psStem = pcStems->AddStem(0, 1);
	for (i = 0; i <= 4; i++)
	{
		sPosition.Init(i * 0.5f, 1.0f, 0.0f);
		pcStems->AddJoint(psStem, &sPosition, 0.1f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's known of a trunk and a branch: distances from each, the blend
// between them, and that a stem too thin isn't there.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeStemsDistance(void)
{
	CStems				cStems;
	Ptr<CShapeStems>	pShape;
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sGradient;
	SFloat32Bounds		sBounds;

	TestShapeStemsLevel(&cStems);
	AssertFloat(2.0f, cStems.GetJoint(4)->fAlong, 5);
	AssertFloat(2.0f, cStems.GetJoint(9)->fAlong, 5);
	pShape = OTMalloc<CShapeStems>(&cStems, 0.05f, 1.0f);
	AssertLSize(8, pShape->NumLengths());
	sPosition.Init(-1.0f, 0.75f, 0.0f);
	AssertFloat(0.8f, pShape->Distance(&sPosition), 5);
	pShape->Gradient(&sGradient, &sPosition);
	AssertFloat(-1.0f, sGradient.x, 5);
	sPosition.Init(1.2f, 1.5f, 0.0f);
	AssertFloat(0.4f, pShape->Distance(&sPosition), 5);
	pShape->Gradient(&sGradient, &sPosition);
	AssertFloat(1.0f, sGradient.y, 5);
	sPosition.Init(0.0f, 0.75f, 0.0f);
	AssertFloat(-0.2f, pShape->Distance(&sPosition), 5);
	AssertTrue(pShape->Contains(&sPosition));

	//In the corner under the branch both are as near, and the blend fills it in by a quarter of how far it reaches.
	sPosition.Init(0.3f, 0.8f, 0.0f);
	AssertFloat(0.1f - 0.025f, pShape->Distance(&sPosition), 5);
	pShape->Gradient(&sGradient, &sPosition);
	AssertFloat(0.5f, sGradient.x, 5);
	AssertFloat(-0.5f, sGradient.y, 5);

	pShape->GetBounds(&sBounds);
	AssertTrue((sBounds.sMinimum.x <= -0.2f) && (sBounds.sMinimum.y <= -0.2f) && (sBounds.sMaximum.x >= 2.1f) && (sBounds.sMaximum.y >= 2.2f));

	pShape = OTMalloc<CShapeStems>(&cStems, 0.15f, 1.0f);
	AssertLSize(4, pShape->NumLengths());
	sPosition.Init(1.2f, 1.0f, 0.0f);
	AssertFloat(1.0f, pShape->Distance(&sPosition), 5);
	cStems.Kill();
}


//How far a point is from the nearest of the stems at least so thick, each length asked, with none of them blended.
static float32 TestShapeStemsNearest(CStems* pcStems, float32 fLeast, SFloat32Vec3* psPosition)
{
	SStemJoint*		psJoint;
	SFloat32Vec3	sCentre;
	SFloat32Vec3	sOffset;
	float32			fNearest;
	float32			fDistance;
	int32			iNum;
	int32			i;
	int32			j;
	lsize			u;

	fNearest = 1e10f;
	for (u = 0; u < pcStems->NumStems(); u++)
	{
		iNum = pcStems->NumThicker(pcStems->GetStem(u), fLeast);
		for (i = 0; i < iNum - 1; i++)
		{
			psJoint = pcStems->GetJoint(pcStems->GetStem(u)->iFirst + i);
			for (j = 0; j <= 50; j++)
			{
				Float32Vec3Lerp(&sCentre, &psJoint[0].sPosition, &psJoint[1].sPosition, j / 50.0f);
				sOffset = *psPosition - sCentre;
				fDistance = (float32)sOffset.Magnitude() - (psJoint[0].fRadius + (psJoint[1].fRadius - psJoint[0].fRadius) * (j / 50.0f));
				fNearest = (fDistance < fNearest) ? fDistance : fNearest;
			}
		}
	}
	return fNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// A grown tree's, at points all about it: never more than the distance to
// the nearest stem, less by no more than blends take, and falling no
// faster than a point nears it, which makes it a bound.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeStemsBound(void)
{
	SGrowth				sGrowth;
	CGrowth				cGrowth;
	SStemRoots			sRoots;
	CStems				cStems;
	Ptr<CShapeStems>	pShape;
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sMoved;
	SFloat32Vec3		sGradient;
	SGrowthPoint*		psPoint;
	float32				fNearest;
	float32				fDistance;
	float32				fSlope;
	float32				fLeast;
	float32				fOver;
	float32				fUnder;
	float32				fSteepest;
	int32				iApart;
	int32				i;
	int32				iAxis;

	sGrowth.Init();
	cGrowth.Init(&sGrowth);
	sPosition.Zero();
	cGrowth.Plant(&sPosition);
	AssertTrue(cGrowth.Grow(20));
	sRoots.iRoots = 5;
	sRoots.fFlare = 0.5f;
	sRoots.fReach = 4.0f;
	sRoots.uiSeed = 1;
	cStems.Init();
	cStems.Make(&cGrowth, &sRoots);
	AssertInt(-1, cStems.GetStem(0)->iParent);
	AssertInt(0, cStems.GetStem(5)->iParent);
	AssertTrue(cStems.GetJoint(0)->fRadius > cGrowth.GetPoint(0)->fRadius * 1.45f);

	fLeast = cGrowth.GetPoint(0)->fRadius * 0.2f;
	pShape = OTMalloc<CShapeStems>(&cStems, fLeast, 1.0f);
	fOver = 0.0f;
	fUnder = 0.0f;
	fSteepest = 0.0f;
	iApart = 0;
	for (i = 0; i < 400; i++)
	{
		psPoint = cGrowth.GetPoint((lsize)(GeneratorRandom(3, 0, i) * GeneratorRandom(3, 1, i) * cGrowth.NumPoints()));
		sPosition.Init(GeneratorRandomBetween(-0.3f, 0.3f, 3, 2, i), GeneratorRandomBetween(-0.3f, 0.3f, 3, 3, i), GeneratorRandomBetween(-0.3f, 0.3f, 3, 4, i));
		sPosition += psPoint->sPosition;
		fNearest = TestShapeStemsNearest(&cStems, fLeast, &sPosition);
		fDistance = pShape->Distance(&sPosition);
		fOver = (fDistance - fNearest > fOver) ? fDistance - fNearest : fOver;
		fUnder = (fNearest - fDistance > fUnder) ? fNearest - fDistance : fUnder;
		pShape->Gradient(&sGradient, &sPosition);
		fSteepest = (sGradient.Magnitude() > fSteepest) ? (float32)sGradient.Magnitude() : fSteepest;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			sMoved = sPosition;
			(&sMoved.x)[iAxis] += 0.0005f;
			fSlope = pShape->Distance(&sMoved);
			(&sMoved.x)[iAxis] -= 0.001f;
			fSlope = (fSlope - pShape->Distance(&sMoved)) / 0.001f;
			iApart += (fabsf(fSlope - (&sGradient.x)[iAxis]) > 0.03f) ? 1 : 0;
		}
	}
	AssertTrue(fOver < 0.001f);  //A length asked in fifty steps is never nearer than it is.
	AssertTrue(fUnder < 0.15f);
	AssertTrue(fSteepest <= 1.001f);
	AssertTrue(iApart <= 12);  //Of 1200, those across a crease.
	cStems.Kill();
	cGrowth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A texture's up goes along a stem, whichever way it points, and round it
// nothing changes but across.  Where two meet both are read.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeStemsGrain(void)
{
	CStems				cStems;
	Ptr<CShapeStems>	pShape;
	Ptr<CSolidStems>	pTexture;
	SSolidSample		sFirst;
	SSolidSample		sSecond;
	SShapeStemPlace		asPlaces[4];
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMoved;
	SFloat32Vec3		sXAxis;
	SFloat32Vec3		sYAxis;
	float32				fAcross;

	TestShapeStemsLevel(&cStems);
	pShape = OTMalloc<CShapeStems>(&cStems, 0.05f, 1.0f);
	pTexture = OTMalloc<CSolidStems>(OTMalloc<CTestStemsTexture>(), pShape);
	sNormal.Init(0.0f, 1.0f, 0.0f);
	sPosition.Init(1.1f, 1.1f, 0.0f);
	pTexture->Sample(&sPosition, &sNormal, 0.0f, &sFirst);
	AssertFloat(0.0f, sFirst.fHeight, 5);  //The normal's up is across the stem, stood up.
	sPosition.Init(1.7f, 1.1f, 0.0f);
	pTexture->Sample(&sPosition, &sNormal, 0.0f, &sSecond);
	AssertFloat(0.6f, sSecond.sColour.x - sFirst.sColour.x, 4);
	AssertFloat(sFirst.sColour.y, sSecond.sColour.y, 4);
	AssertFloat(sFirst.sColour.z, sSecond.sColour.z, 4);
	sPosition.Init(1.7f, 1.0f, 0.1f);
	pTexture->Sample(&sPosition, &sNormal, 0.0f, &sFirst);
	AssertFloat(sFirst.sColour.x, sSecond.sColour.x, 4);
	fAcross = sqrtf((sFirst.sColour.y - sSecond.sColour.y) * (sFirst.sColour.y - sSecond.sColour.y) + (sFirst.sColour.z - sSecond.sColour.z) * (sFirst.sColour.z - sSecond.sColour.z));
	AssertFloat(0.1f * sqrtf(2.0f), fAcross, 4);

	//Placed twice as large and elsewhere it's read on the same stems, which haven't moved, with grain twice as large.
	pTexture->Sample(&sPosition, &sNormal, 0.0f, &sFirst);
	sMoved.Init(3.0f, -1.0f, 2.0f);
	sXAxis.Init(0.0f, 0.0f, 1.0f);
	sYAxis.Init(0.0f, 1.0f, 0.0f);
	pTexture->Place(&sMoved, &sXAxis, &sYAxis, 2.0f);
	pTexture->Sample(&sPosition, &sNormal, 0.0f, &sSecond);
	AssertFloat(sFirst.sColour.x * 0.5f, sSecond.sColour.x, 4);
	AssertFloat(sFirst.sColour.y * 0.5f, sSecond.sColour.y, 4);
	AssertFloat(sFirst.sColour.z * 0.5f, sSecond.sColour.z, 4);

	sPosition.Init(-0.2f, 0.3f, 0.0f);
	AssertInt(1, pShape->FindPlaces(&sPosition, asPlaces, 4));
	AssertInt(0, asPlaces[0].iStem);
	AssertFloat(0.3f, asPlaces[0].fAlong, 5);
	sPosition.Init(0.3f, 0.8f, 0.0f);
	AssertInt(2, pShape->FindPlaces(&sPosition, asPlaces, 4));
	AssertFloat(0.5f, asPlaces[1].fShare, 5);
	sPosition.Init(1.7f, 1.1f, 0.0f);
	AssertInt(1, pShape->FindPlaces(&sPosition, asPlaces, 4));
	AssertInt(1, asPlaces[0].iStem);
	cStems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestShapeStems(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestShapeStemsDistance();
	ObjectsFlush();
	TestShapeStemsBound();
	ObjectsFlush();
	TestShapeStemsGrain();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}
