#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TestLib/Assert.h"


#define TEST_TREE_SPECIES			10
#define TEST_TREE_SPECIES_SEEDS		6
#define TEST_TREE_SPECIES_GINKGO	9
#define TEST_TREE_SPECIES_AGES		3
#define TEST_TREE_SPECIES_NEAR		0.25f	//How far from what they were, as a share, heights and spreads may be,
#define TEST_TREE_SPECIES_BRANCHES	0.4f	//and numbers of branches.


static const int32 gaiTestTreeSpeciesAges[TEST_TREE_SPECIES_AGES] = { 6, 12, 18 };


static Ptr<CMeshTree> TestTreeSpeciesMake(int32 iSpecies, int32 iAge)
{
	Ptr<CMeshTree>	pTree;

	pTree = OPMalloc<CMeshTree>();
	pTree->SetParameterValue(MTS_Age, iAge);
	pTree->UsePreset(iSpecies);
	return pTree;
}


//What's measured of a grown tree.
struct STestTreeSpecies
{
	float32	fHeight;
	float32	fSpread;  //The furthest from the trunk's foot, along the ground.
	int32	iBranches;  //Stems from a trunk or from another.
};


//About what each is at those ages, by which a change that makes one another kind of tree is seen.
static const STestTreeSpecies gaasTestTreeSpecies[TEST_TREE_SPECIES][TEST_TREE_SPECIES_AGES] =
{
	{ { 2.32f, 1.13f, 63 }, { 5.12f, 2.20f, 232 }, { 8.18f, 3.85f, 1016 } },  //Oak.
	{ { 2.32f, 0.49f, 24 }, { 5.91f, 1.79f, 143 }, { 11.12f, 3.32f, 854 } },  //Birch.
	{ { 2.34f, 1.12f, 114 }, { 7.59f, 3.34f, 1476 }, { 16.62f, 6.62f, 10506 } },  //Fir.
	{ { 2.38f, 1.13f, 73 }, { 5.13f, 2.63f, 673 }, { 8.50f, 4.39f, 2604 } },  //Willow.
	{ { 0.47f, 0.41f, 213 }, { 0.95f, 0.81f, 1998 }, { 1.42f, 1.16f, 6357 } },  //Bush.
	{ { 1.82f, 0.80f, 32 }, { 3.80f, 1.84f, 313 }, { 5.97f, 2.92f, 950 } },  //Cherry.
	{ { 2.76f, 1.20f, 72 }, { 6.41f, 2.53f, 422 }, { 10.56f, 3.53f, 1227 } },  //Plane.
	{ { 4.22f, 0.96f, 162 }, { 11.76f, 2.02f, 1150 }, { 22.21f, 2.84f, 4994 } },  //Poplar.
	{ { 2.23f, 0.88f, 57 }, { 7.51f, 2.19f, 484 }, { 17.01f, 3.81f, 3084 } },  //Pine.
	{ { 2.73f, 0.98f, 55 }, { 7.37f, 2.40f, 452 }, { 13.60f, 3.72f, 1846 } },  //Ginkgo.
};


static STestTreeSpecies TestTreeSpeciesMeasure(Ptr<CMeshTree> pTree)
{
	STestTreeSpecies	sMeasure;
	SGrowthPoint*		psPoint;
	SGrowthPoint*		psParent;
	CGrowth*			pcGrowth;
	float32				fOut;
	size				i;

	pTree->Grow();
	pcGrowth = pTree->GetGrowth();
	sMeasure.fHeight = 0.0f;
	sMeasure.fSpread = 0.0f;
	sMeasure.iBranches = 0;
	for (i = 0; i < pcGrowth->NumPoints(); i++)
	{
		psPoint = pcGrowth->GetPoint(i);
		fOut = sqrtf(psPoint->sPosition.x * psPoint->sPosition.x + psPoint->sPosition.z * psPoint->sPosition.z);
		sMeasure.fHeight = (psPoint->sPosition.y > sMeasure.fHeight) ? psPoint->sPosition.y : sMeasure.fHeight;
		sMeasure.fSpread = (fOut > sMeasure.fSpread) ? fOut : sMeasure.fSpread;
		if (psPoint->iParent != -1)
		{
			psParent = pcGrowth->GetPoint(psPoint->iParent);
			sMeasure.iBranches += (psParent->iNext != (int32)i) ? 1 : 0;
		}
	}
	return sMeasure;
}


//////////////////////////////////////////////////////////////////////////
//
// A species gives its shape and what light it needs, and leaves what says
// which tree this is.  Which one there was before makes no difference.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesPreset(void)
{
	Ptr<CMeshTree>	pTree;
	Ptr<CMeshTree>	pOther;
	int32			i;

	ObjectsInit();
	pTree = OPMalloc<CMeshTree>();
	AssertString("Species", pTree->GetPresetsName());
	AssertInt(TEST_TREE_SPECIES, pTree->NumPresets());
	AssertString("Oak", pTree->GetPresetName(0));
	AssertString("Bush", pTree->GetPresetName(4));
	AssertString("Cherry", pTree->GetPresetName(5));
	AssertString("Plane", pTree->GetPresetName(6));
	AssertString("Ginkgo", pTree->GetPresetName(9));
	AssertNull((void*)GetTreeSpecies(TEST_TREE_SPECIES));
	AssertNull((void*)GetTreeSpecies(-1));

	pTree->SetParameterValue(MTS_Age, 9);
	pTree->SetParameterValue(MTS_Seed, 77);
	pTree->SetParameterValue(MTS_Trees, 3);
	pTree->SetParameterValue(MTS_SunHeight, 20);
	pTree->SetParameterValue(MTS_LeafFaces, 500);
	pTree->UsePreset(2);
	AssertDouble(9, pTree->GetParameterValue(MTS_Age), 6);
	AssertDouble(77, pTree->GetParameterValue(MTS_Seed), 6);
	AssertDouble(3, pTree->GetParameterValue(MTS_Trees), 6);
	AssertDouble(20, pTree->GetParameterValue(MTS_SunHeight), 6);
	AssertDouble(500, pTree->GetParameterValue(MTS_LeafFaces), 6);
	AssertDouble(80, pTree->GetParameterValue(MTS_Angle), 6);
	AssertDouble(3, pTree->GetParameterValue(MTS_Buds), 6);
	AssertDouble(GetTreeSpecies(2)->sNeeds.fLight, pTree->GetParameterValue(MTS_Shed), 6);

	pTree->UsePreset(3);
	pOther = TestTreeSpeciesMake(3, 9);
	pOther->SetParameterValue(MTS_Seed, 77);
	pOther->SetParameterValue(MTS_Trees, 3);
	pOther->SetParameterValue(MTS_SunHeight, 20);
	pOther->SetParameterValue(MTS_LeafFaces, 500);
	for (i = 0; i < MTS_NumSettings; i++)
	{
		AssertDouble(pOther->GetParameterValue(i), pTree->GetParameterValue(i), 9);
	}
	pTree->UsePreset(TEST_TREE_SPECIES);
	pTree->UsePreset(-1);
	AssertDouble(pOther->GetParameterValue(MTS_Angle), pTree->GetParameterValue(MTS_Angle), 9);

	pTree = NULL;
	pOther = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each species grows taller and wider with age, within its own range: a
// poplar is narrow and an oak broad, and a bush is low.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesGrown(void)
{
	Ptr<CMeshTree>		pTree;
	STestTreeSpecies	aasMeasure[TEST_TREE_SPECIES][TEST_TREE_SPECIES_AGES];
	STestTreeSpecies*	pasMeasure;
	const STestTreeSpecies*	psAbout;
	int32				iSpecies;
	int32				iAge;

	ObjectsInit();
	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		pasMeasure = aasMeasure[iSpecies];
		for (iAge = 0; iAge < TEST_TREE_SPECIES_AGES; iAge++)
		{
			pTree = TestTreeSpeciesMake(iSpecies, gaiTestTreeSpeciesAges[iAge]);
			pasMeasure[iAge] = TestTreeSpeciesMeasure(pTree);
			if (getenv("SPECIES_REPORT") != NULL)
			{
				printf("%-8s %3d  height %5.2f  spread %5.2f  branches %5d  points %6d\n", GetTreeSpecies(iSpecies)->szName, gaiTestTreeSpeciesAges[iAge],
					pasMeasure[iAge].fHeight, pasMeasure[iAge].fSpread, pasMeasure[iAge].iBranches, (int)pTree->GetGrowth()->NumPoints());
			}
			psAbout = &gaasTestTreeSpecies[iSpecies][iAge];
			AssertTrue(fabsf(pasMeasure[iAge].fHeight - psAbout->fHeight) < psAbout->fHeight * TEST_TREE_SPECIES_NEAR);
			AssertTrue(fabsf(pasMeasure[iAge].fSpread - psAbout->fSpread) < psAbout->fSpread * TEST_TREE_SPECIES_NEAR);
			AssertTrue(fabsf((float32)(pasMeasure[iAge].iBranches - psAbout->iBranches)) < psAbout->iBranches * TEST_TREE_SPECIES_BRANCHES);
			if (iAge > 0)
			{
				AssertTrue(pasMeasure[iAge].fHeight > pasMeasure[iAge - 1].fHeight);
				AssertTrue(pasMeasure[iAge].fSpread > pasMeasure[iAge - 1].fSpread);
				AssertTrue(pasMeasure[iAge].iBranches > pasMeasure[iAge - 1].iBranches);
			}
		}
	}
	pTree = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever its seed is, each species grows on and is never a stump: a
// branch shed is one of many, not a limb the rest of the tree was on.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesSeeds(void)
{
	Ptr<CMeshTree>		pTree;
	STestTreeSpecies	asMeasure[2];
	int32				iSpecies;
	int32				iSeed;
	int32				i;

	ObjectsInit();
	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		for (iSeed = 1; iSeed <= TEST_TREE_SPECIES_SEEDS; iSeed++)
		{
			for (i = 0; i < 2; i++)
			{
				pTree = TestTreeSpeciesMake(iSpecies, gaiTestTreeSpeciesAges[i]);
				pTree->SetParameterValue(MTS_Seed, iSeed);
				asMeasure[i] = TestTreeSpeciesMeasure(pTree);
			}
			AssertTrue(asMeasure[1].fHeight > asMeasure[0].fHeight * 1.5f);
			AssertTrue(asMeasure[1].fHeight > asMeasure[1].fSpread);
			AssertTrue(asMeasure[1].iBranches > asMeasure[0].iBranches * 2);
		}
	}
	pTree = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Branches that hang reach the ground, and none grows under it.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesGround(void)
{
	Ptr<CMeshTree>	pTree;
	float32			fLowest;
	size			i;

	ObjectsInit();
	pTree = TestTreeSpeciesMake(3, 18);
	pTree->SetParameterValue(MTS_Trunk, 0.48);
	pTree->SetParameterValue(MTS_Angle, 50.0);
	pTree->SetParameterValue(MTS_Rise, -0.22);
	pTree->Grow();
	fLowest = 100.0f;
	for (i = 1; i < pTree->GetGrowth()->NumPoints(); i++)
	{
		fLowest = (pTree->GetGrowth()->GetPoint(i)->sPosition.y < fLowest) ? pTree->GetGrowth()->GetPoint(i)->sPosition.y : fLowest;
	}
	AssertTrue(fLowest >= 0.0f);
	AssertTrue(fLowest < 0.15f);
	pTree = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every species has a bark and a leaf of its own, and its leaf is greener
// than its bark, but for a ginkgo's, which is gold.  Its blossom is
// TestMeshFlowers'.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesMaterials(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CSolidTexture>	pMaterial;
	SSolidSample		sSample;
	SFloat32Vec3		sAt;
	SFloat32Vec3		sNormal;
	float32				aafGreen[2][TEST_TREE_SPECIES];
	float32				fSum;
	int32				iSpecies;
	int32				iSlot;
	int32				i;

	ObjectsInit();
	pTree = OPMalloc<CMeshTree>();
	sNormal.Init(0.0f, 0.0f, 1.0f);
	for (iSpecies = 0; iSpecies < pTree->NumPresets(); iSpecies++)
	{
		for (iSlot = 0; iSlot <= PSL_Leaf; iSlot++)
		{
			pMaterial = pTree->MakePresetMaterial(LT_Persistent, iSpecies, iSlot);
			AssertTrue(pMaterial.IsNotNull());
			fSum = 0.0f;
			for (i = 0; i < 200; i++)
			{
				sAt.Init(0.1f + 0.0013f * i, 0.0047f * i, 0.0021f * i);
				pMaterial->Sample(&sAt, &sNormal, 0.001f, &sSample);
				fSum += sSample.sColour.y - sSample.sColour.x;
			}
			aafGreen[iSlot][iSpecies] = fSum;
		}
		AssertBool(iSpecies != TEST_TREE_SPECIES_GINKGO, aafGreen[PSL_Leaf][iSpecies] > aafGreen[PSL_Stem][iSpecies]);
		for (i = 0; i < iSpecies; i++)
		{
			AssertFalse(aafGreen[PSL_Leaf][iSpecies] == aafGreen[PSL_Leaf][i]);
			AssertFalse(aafGreen[PSL_Stem][iSpecies] == aafGreen[PSL_Stem][i]);
		}
	}
	pMaterial = NULL;
	pTree = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//The share of a bark's surface that's nearer in colour to a shade than to another.
static float32 TestTreeSpeciesShare(Ptr<CSolidTexture> pBark, const SSolidShade* psShade, const SSolidShade* psOther)
{
	SSolidSample	sSample;
	SFloat32Vec3	sAt;
	SFloat32Vec3	sNormal;
	float32			fBetween;
	int32			iNear;
	int32			i;

	sNormal.Init(0.0f, 0.0f, 1.0f);
	fBetween = (psShade->uiRed + psOther->uiRed) / 510.0f;
	iNear = 0;
	for (i = 0; i < 4000; i++)
	{
		sAt.Init(0.0137f * (i % 63), 0.0071f * i, 0.3f);
		pBark->Sample(&sAt, &sNormal, 0.0f, &sSample);
		iNear += ((sSample.sColour.x > fBetween) == (psShade->uiRed > psOther->uiRed)) ? 1 : 0;
	}
	return iNear / 4000.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// A birch is mostly white with some dark marks, and a cherry is mostly its
// own colour.  A flat plate has a middle that's its own colour, as a tall
// one has.  A plane has some of the oldest of its bark and more that's
// fresher.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesBarks(void)
{
	const SSolidBark*	psBark;
	SSolidBark			sFlat = { { 200, 200, 200 }, { 40, 40, 40 }, { 0.6f, 0.06f, 0.2f }, 0.0f, 0.0f, 0.0f, 0.0f };
	SSolidBark			sTall = { { 200, 200, 200 }, { 40, 40, 40 }, { 0.06f, 0.6f, 0.2f }, 0.0f, 0.0f, 0.0f, 0.0f };
	float32				fShare;

	ObjectsInit();
	psBark = &GetTreeSpecies(1)->sStem;
	fShare = TestTreeSpeciesShare(MakeSolidBark(LT_Transient, psBark, 1), &psBark->sPlate, &psBark->sFurrow);
	AssertTrue((fShare > 0.6f) && (fShare < 0.95f));
	psBark = &GetTreeSpecies(5)->sStem;
	fShare = TestTreeSpeciesShare(MakeSolidBark(LT_Transient, psBark, 1), &psBark->sPlate, &psBark->sFurrow);
	AssertTrue((fShare > 0.6f) && (fShare < 0.95f));

	AssertTrue(TestTreeSpeciesShare(MakeSolidBark(LT_Transient, &sFlat, 1), &sFlat.sPlate, &sFlat.sFurrow) > 0.5f);
	AssertTrue(TestTreeSpeciesShare(MakeSolidBark(LT_Transient, &sTall, 1), &sTall.sPlate, &sTall.sFurrow) > 0.5f);

	psBark = &GetTreeSpecies(6)->sStem;
	fShare = TestTreeSpeciesShare(MakeSolidBark(LT_Transient, psBark, 1), &psBark->sPlate, &psBark->sFurrow);
	AssertTrue((fShare > 0.35f) && (fShare < 0.8f));
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The triangles of each species at 16 years, to a file SPECIES_FILE names.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a file to make a picture from, for a person to look at
void TestTreeSpeciesFile(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	FILE*				pvFile;
	int32				iSpecies;
	int					i;
	int					j;

	ObjectsInit();
	pvFile = fopen(getenv("SPECIES_FILE"), "wb");
	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		pEditor->mcModifiers.InsertModifier(0, TestTreeSpeciesMake(iSpecies, 16));
		pMesh = pEditor->GetOutput();
		i = pMesh->NumFaces();
		fwrite(&i, sizeof(int), 1, pvFile);
		for (i = 0; i < pMesh->NumFaces(); i++)
		{
			for (j = 0; j < NUM_FACE_CORNERS; j++)
			{
				fwrite(pMesh->GetPosition(pMesh->GetFaceCorners(i)[j]), sizeof(SFloat32Vec3), 1, pvFile);
			}
		}
	}
	fclose(pvFile);
	pMesh = NULL;
	pEditor = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpecies(void)
{
	BeginTests();
	DataIOInit();

	TestTreeSpeciesPreset();
	TestTreeSpeciesGrown();
	TestTreeSpeciesSeeds();
	TestTreeSpeciesGround();
	TestTreeSpeciesMaterials();
	TestTreeSpeciesBarks();
	if (getenv("SPECIES_FILE") != NULL)
	{
		TestTreeSpeciesFile();
	}

	DataIOKill();
	TestStatistics();
}

