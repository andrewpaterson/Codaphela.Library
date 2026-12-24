#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TestLib/Assert.h"


#define TEST_TREE_SPECIES			6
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
	{ { 2.12f, 1.18f, 83 }, { 4.19f, 2.90f, 591 }, { 6.43f, 4.27f, 1759 } },  //Oak.
	{ { 2.11f, 0.71f, 29 }, { 4.95f, 1.81f, 268 }, { 8.71f, 3.23f, 1343 } },  //Birch.
	{ { 2.34f, 1.12f, 114 }, { 7.59f, 3.34f, 1476 }, { 16.62f, 6.62f, 10506 } },  //Fir.
	{ { 1.87f, 1.49f, 116 }, { 3.49f, 3.00f, 761 }, { 5.06f, 4.35f, 2153 } },  //Willow.
	{ { 0.48f, 0.36f, 311 }, { 0.96f, 0.66f, 1347 }, { 1.40f, 0.97f, 2906 } },  //Bush.
	{ { 1.52f, 0.89f, 38 }, { 3.36f, 2.34f, 517 }, { 5.12f, 3.47f, 1392 } },  //Cherry.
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
	AssertInt(6, pTree->NumPresets());
	AssertString("Oak", pTree->GetPresetName(0));
	AssertString("Bush", pTree->GetPresetName(4));
	AssertString("Cherry", pTree->GetPresetName(5));
	AssertNull((void*)GetTreeSpecies(6));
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
	pTree->UsePreset(6);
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
// fir is narrow and an oak broad, and a bush is low.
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
// A willow's branches hang to the ground, and none grows under it.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesGround(void)
{
	Ptr<CMeshTree>	pTree;
	float32			fLowest;
	size			i;

	ObjectsInit();
	pTree = TestTreeSpeciesMake(3, 18);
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
// Every species has a bark and a leaf of its own.  Its blossom is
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
		for (iSlot = 0; iSlot <= MTL_Leaf; iSlot++)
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
		AssertTrue(aafGreen[MTL_Leaf][iSpecies] > aafGreen[MTL_Bark][iSpecies]);
		for (i = 0; i < iSpecies; i++)
		{
			AssertFalse(aafGreen[MTL_Leaf][iSpecies] == aafGreen[MTL_Leaf][i]);
			AssertFalse(aafGreen[MTL_Bark][iSpecies] == aafGreen[MTL_Bark][i]);
		}
	}
	pMaterial = NULL;
	pTree = NULL;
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
	TestTreeSpeciesGround();
	TestTreeSpeciesMaterials();
	if (getenv("SPECIES_FILE") != NULL)
	{
		TestTreeSpeciesFile();
	}

	DataIOKill();
	TestStatistics();
}

