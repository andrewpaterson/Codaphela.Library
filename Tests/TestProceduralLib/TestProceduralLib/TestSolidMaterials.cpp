#include <math.h>
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "StandardLib/NamedObjectFile.h"
#include "ProceduralLib/SolidColour.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidGradient.h"
#include "ProceduralLib/SolidMaterialFile.h"
#include "ProceduralLib/SolidMaterials.h"
#include "ProceduralLib/SolidMerge.h"
#include "ProceduralLib/SolidNoise.h"
#include "ProceduralLib/SolidRamp.h"
#include "ProceduralLib/SolidValue.h"
#include "ProceduralLib/SolidWarp.h"
#include "TestLib/Assert.h"
#include "SolidSampling.h"
#include "TextureGallery.h"


//////////////////////////////////////////////////////////////////////////
//
// An operator's input is sampled at the operator's own point, so the
// input's placement is inside the operator's: a ramp twice the size from
// (1, 0, 0), over a gradient a quarter the size from (0.5, 0, 0) in the
// ramp's space, has the gradient's 0 at the world's x = 2 and its 1 half
// a unit on.
//
//////////////////////////////////////////////////////////////////////////
void TestSolidPlacementInside(void)
{
	Ptr<CSolidRamp>		pRamp;
	Ptr<CSolidGradient>	pGradient;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;

	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	pGradient = OPMalloc<CSolidGradient>(SG_Plane, SR_Once);
	sOrigin.Init(0.5f, 0, 0);
	pGradient->Place(&sOrigin, &sX, &sY, 0.25f);
	pRamp = OPMalloc<CSolidRamp>(pGradient);
	pRamp->AddKey(0.0f, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
	pRamp->AddKey(1.0f, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
	sOrigin.Init(1.0f, 0, 0);
	pRamp->Place(&sOrigin, &sX, &sY, 2.0f);

	AssertFloat(0.0f, TestSolidValueAt(pRamp, 1.9f, 3, 4), 5);
	AssertFloat(0.0f, TestSolidValueAt(pRamp, 2.0f, 3, 4), 5);
	AssertFloat(0.5f, TestSolidValueAt(pRamp, 2.25f, 3, 4), 5);
	AssertFloat(1.0f, TestSolidValueAt(pRamp, 2.5f, 3, 4), 5);

	//Turned a quarter about z, the ramp's x is the world's y.
	sOrigin.Init(0, 0, 0);
	sX.Init(0, 1, 0);
	sY.Init(-1, 0, 0);
	pRamp->Place(&sOrigin, &sX, &sY, 1.0f);
	AssertFloat(0.5f, TestSolidValueAt(pRamp, 7.0f, 0.625f, 4), 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A warp by nothing, by none, or by a half grey is its input.  By white
// it's the input a whole amount on along every axis, by black a whole
// amount back.  By a noise it's the input somewhere within the amount.
//
//////////////////////////////////////////////////////////////////////////
void TestSolidWarp(void)
{
	Ptr<CSolidWarp>		pWarp;
	Ptr<CSolidNoise>	pNoise;
	SSolidSample		sGrey;
	float32				fValue;
	int					i;

	pNoise = OPMalloc<CSolidNoise>(FN_Sum, 3, 5);
	fValue = TestSolidValueAt(pNoise, 0.3f, 0.6f, -1.2f);

	pWarp = OPMalloc<CSolidWarp>(pNoise, Ptr<CSolidTexture>(), 0.5f);
	AssertFloat(fValue, TestSolidValueAt(pWarp, 0.3f, 0.6f, -1.2f), 6);

	pWarp = OPMalloc<CSolidWarp>(pNoise, OPMalloc<CSolidNoise>(FN_Sum, 3, 9), 0.0f);
	AssertFloat(fValue, TestSolidValueAt(pWarp, 0.3f, 0.6f, -1.2f), 6);

	sGrey.InitValue(0.5f);
	pWarp = OPMalloc<CSolidWarp>(pNoise, OPMalloc<CSolidFlat>(&sGrey), 0.5f);
	AssertFloat(fValue, TestSolidValueAt(pWarp, 0.3f, 0.6f, -1.2f), 6);

	pWarp = OPMalloc<CSolidWarp>(pNoise, OPMalloc<CSolidFlat>(Set32BitColour((uint8)255, (uint8)255, (uint8)255)), 0.25f);
	AssertFloat(fValue, TestSolidValueAt(pWarp, 0.05f, 0.35f, -1.45f), 5);

	pWarp = OPMalloc<CSolidWarp>(pNoise, OPMalloc<CSolidFlat>(Set32BitColour((uint8)0, (uint8)0, (uint8)0)), 0.25f);
	AssertFloat(fValue, TestSolidValueAt(pWarp, 0.55f, 0.85f, -0.95f), 5);

	//A gradient along x warped by a noise: each value is the gradient's within the amount either side.
	pWarp = OPMalloc<CSolidWarp>(OPMalloc<CSolidGradient>(SG_Plane, SR_Once), OPMalloc<CSolidNoise>(FN_Sum, 3, 9), 0.1f);
	for (i = 0; i < 20; i++)
	{
		fValue = TestSolidValueAt(pWarp, 0.5f, (float32)i * 0.31f, (float32)i * -0.17f);
		AssertTrue((fValue >= 0.4f) && (fValue <= 0.6f));
	}
	AssertTrue(fabsf(TestSolidValueAt(pWarp, 0.5f, 0.31f, -0.17f) - TestSolidValueAt(pWarp, 0.5f, 2.17f, -1.19f)) > 0.001f);
}


//////////////////////////////////////////////////////////////////////////
//
// A material is drawn for the gallery, is the same for the same seed and
// different for another, and its colours and other channels are within
// what a sample's are.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidMaterial(const char* szName, Ptr<CSolidTexture> (*fMake)(ELifetime eLifetime, uint32 uiSeed))
{
	Ptr<CSolidTexture>	pMaterial;
	Ptr<CSolidTexture>	pSame;
	Ptr<CSolidTexture>	pOther;
	SSolidSample		sSample;
	SFloat32Vec3		sPoint;
	SFloat32Vec3		sNormal;
	float32*			pafChannels;
	float32				fDifferent;
	int					i;
	size				j;

	pMaterial = fMake(LT_Persistent, 1);
	pSame = fMake(LT_Persistent, 1);
	pOther = fMake(LT_Persistent, 2);
	sNormal.Init(0, 0, 1);
	fDifferent = 0.0f;
	for (i = 0; i < 50; i++)
	{
		sPoint.Init(((float32)i * 0.137f) - 3.0f, ((float32)i * 0.071f) + 0.2f, (float32)i * -0.093f);
		pMaterial->Sample(&sPoint, &sNormal, 0.0f, &sSample);
		pafChannels = sSample.Channels();
		for (j = 0; j < SOLID_SAMPLE_CHANNELS; j++)
		{
			AssertTrue((pafChannels[j] >= 0.0f) && (pafChannels[j] <= 1.0f));
		}
		AssertFloat(1.0f, sSample.sColour.w, 6);
		AssertFloat(sSample.Value(), TestSolidValueAt(pSame, sPoint.x, sPoint.y, sPoint.z), 6);
		fDifferent += fabsf(sSample.Value() - TestSolidValueAt(pOther, sPoint.x, sPoint.y, sPoint.z));
	}
	AssertTrue(fDifferent > 0.5f);
	TextureGallery(szName, pMaterial);
}


//////////////////////////////////////////////////////////////////////////
//
// pTexture's sample at the uiPoint'th of some points.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidMaterialFileSample(Ptr<CSolidTexture> pTexture, size uiPoint, SSolidSample* psSample)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;

	sPosition.Init(((float32)uiPoint * 0.37f) - 1.0f, (float32)uiPoint * 0.21f, ((float32)uiPoint * -0.13f) + 0.4f);
	sNormal.Init(0, 0, 1);
	pTexture->Sample(&sPosition, &sNormal, 0.01f, psSample);
}


//////////////////////////////////////////////////////////////////////////
//
// A material written to a file and read back is other textures that
// sample as it did: into the objects it was written from, twice over,
// and into a fresh set, which is how another program has it.  The
// file's name is given with or without its extension.  No file, or a
// file that isn't a material's, is no material; nor is one
// written by another version of its classes, which it says is old.
//
//////////////////////////////////////////////////////////////////////////
void TestSolidMaterialFile(void)
{
	char			szDirectory[] = "Output" _FS_ "TestSolidMaterialFile";
	char			szFile[] = "Output" _FS_ "TestSolidMaterialFile" _FS_ "Rust";
	char			szFileWithExtension[] = "Output" _FS_ "TestSolidMaterialFile" _FS_ "Rust.DRG";
	char			szOldFile[] = "Output" _FS_ "TestSolidMaterialFile" _FS_ "Old";
	SLogConfig		sLogConfig;
	CFileUtil		cFileUtil;
	bool			bOld;
	float32			fDisplacement;
	SSolidSample	asSamples[8];
	SSolidSample	sResult;
	size			i;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	DataIOInit();
	ObjectsInit();
	{
		Ptr<CSolidTexture>	pRust;
		Ptr<CSolidTexture>	pRead;
		Ptr<CSolidTexture>	pAgain;

		pRust = MakeSolidRust(LT_Persistent, 4);
		for (i = 0; i < 8; i++)
		{
			TestSolidMaterialFileSample(pRust, i, &asSamples[i]);
		}

		bOld = true;
		AssertTrue(ReadSolidMaterial(szFile, &bOld).IsNull());
		AssertFalse(bOld);
		AssertTrue(WriteSolidMaterial(pRust, szFile));
		AssertTrue(cFileUtil.Exists(szFileWithExtension));

		bOld = true;
		pRead = ReadSolidMaterial(szFileWithExtension, &bOld);
		AssertTrue(pRead.IsNotNull());
		AssertFalse(bOld);
		AssertTrue(pRead != pRust);
		pAgain = ReadSolidMaterial(szFile);
		AssertTrue(pAgain.IsNotNull());
		AssertTrue(pAgain != pRead);
		for (i = 0; i < 8; i++)
		{
			TestSolidMaterialFileSample(pRead, i, &sResult);
			AssertFloat(asSamples[i].sColour.x, sResult.sColour.x, 6);
			AssertFloat(asSamples[i].fHeight, sResult.fHeight, 6);
			TestSolidMaterialFileSample(pAgain, i, &sResult);
			AssertFloat(asSamples[i].sColour.y, sResult.sColour.y, 6);
			TestSolidMaterialFileSample(pRust, i, &sResult);
			AssertFloat(asSamples[i].sColour.z, sResult.sColour.z, 6);
		}

		//Written again over itself, from what was read, with a displacement.
		AssertTrue(WriteSolidMaterial(pRead, szFileWithExtension, 0.25f));
		fDisplacement = -1.0f;
		pAgain = ReadSolidMaterial(szFile, NULL, &fDisplacement);
		AssertFloat(0.25f, fDisplacement, 6);
		TestSolidMaterialFileSample(pAgain, 3, &sResult);
		AssertFloat(asSamples[3].sColour.x, sResult.sColour.x, 6);
	}
	ObjectsDiscard();
	ObjectsKill(false);

	//A material's file as another version of its classes wrote it: of another major version.
	ObjectsInit();
	gcObjects.SetSchemaIdentity("", 1, 0);
	{
		Ptr<CSolidMaterial>		pMaterial;

		pMaterial = gcObjects.Malloc<CSolidMaterial>(LT_Persistent, SOLID_MATERIAL_NAME);
		pMaterial->Init(MakeSolidRust(LT_Persistent, 4), 0.0f);
		AssertTrue(WriteNamedObjectFile(&pMaterial, szOldFile));
		pMaterial = NULL;
	}
	ObjectsDiscard();
	ObjectsKill(false);

	ObjectsInit();
	{
		Ptr<CSolidTexture>		pRead;

		bOld = false;
		sLogConfig = gcLogger.SetSilent();
		AssertTrue(ReadSolidMaterial(szOldFile, &bOld).IsNull());
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(bOld);

		pRead = ReadSolidMaterial(szFile);
		AssertTrue(pRead.IsNotNull());
		for (i = 0; i < 8; i++)
		{
			TestSolidMaterialFileSample(pRead, i, &sResult);
			AssertFloat(asSamples[i].sColour.x, sResult.sColour.x, 6);
			AssertFloat(asSamples[i].sColour.y, sResult.sColour.y, 6);
			AssertFloat(asSamples[i].fHeight, sResult.fHeight, 6);
		}
	}
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A value is a grey of its brightness raised by it, and a colour its
// colour, opaque and flat, everywhere.  A material of the two multiplied
// is read back from its file with them as they were, of their classes.
//
//////////////////////////////////////////////////////////////////////////
void TestSolidValueAndColour(void)
{
	char			szDirectory[] = "Output" _FS_ "TestSolidValueAndColour";
	char			szFile[] = "Output" _FS_ "TestSolidValueAndColour" _FS_ "Inputs";
	CFileUtil		cFileUtil;
	SSolidSample	sSample;
	size			i;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	DataIOInit();
	ObjectsInit();
	{
		Ptr<CSolidValue>	pValue;
		Ptr<CSolidColour>	pColour;
		Ptr<CSolidMerge>	pMerge;
		Ptr<CSolidMerge>	pRead;

		pValue = OPMalloc<CSolidValue>(0.25f);
		pColour = OPMalloc<CSolidColour>(0.8f, 0.4f, 0.2f);
		for (i = 0; i < 4; i++)
		{
			TestSolidMaterialFileSample(pValue, i, &sSample);
			AssertFloat(0.25f, sSample.sColour.x, 6);
			AssertFloat(0.25f, sSample.sColour.z, 6);
			AssertFloat(1.0f, sSample.sColour.w, 6);
			AssertFloat(0.25f, sSample.fHeight, 6);
			TestSolidMaterialFileSample(pColour, i, &sSample);
			AssertFloat(0.8f, sSample.sColour.x, 6);
			AssertFloat(0.4f, sSample.sColour.y, 6);
			AssertFloat(0.2f, sSample.sColour.z, 6);
			AssertFloat(1.0f, sSample.sColour.w, 6);
			AssertFloat(0.0f, sSample.fHeight, 6);
		}

		pMerge = OPMalloc<CSolidMerge>(SM_Multiply, pValue, pColour);
		AssertTrue(WriteSolidMaterial(pMerge, szFile));
		pRead = ReadSolidMaterial(szFile);
		AssertTrue(pRead.IsNotNull());
		AssertTrue(dynamic_cast<CSolidValue*>(&pRead->mpFirst) != NULL);
		AssertTrue(dynamic_cast<CSolidColour*>(&pRead->mpSecond) != NULL);
		AssertFloat(0.25f, ((CSolidValue*)&pRead->mpFirst)->mfValue, 6);
		AssertFloat(0.4f, ((CSolidColour*)&pRead->mpSecond)->msColour.y, 6);
		TestSolidMaterialFileSample(pRead, 2, &sSample);
		AssertFloat(0.2f, sSample.sColour.x, 5);
		AssertFloat(0.05f, sSample.sColour.z, 5);
	}
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSolidMaterials(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestSolidPlacementInside();
	TestSolidWarp();
	TestSolidMaterial("Marble", MakeSolidMarble);
	TestSolidMaterial("Wood", MakeSolidWood);
	TestSolidMaterial("Stone", MakeSolidStone);
	TestSolidMaterial("Rust", MakeSolidRust);
	TestSolidMaterial("Bark", MakeSolidBark);
	TestSolidMaterial("Leaf", MakeSolidLeaf);
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestSolidMaterialFile();
	TestSolidValueAndColour();

	TestStatistics();
}

