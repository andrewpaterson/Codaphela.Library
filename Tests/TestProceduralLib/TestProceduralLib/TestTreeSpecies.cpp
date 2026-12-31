#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/ClimberKinds.h"
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/PlantKinds.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TestLib/Assert.h"


#define TEST_TREE_SPECIES			57
#define TEST_TREE_SPECIES_SEEDS		6
#define TEST_TREE_SPECIES_AGES		3
#define TEST_TREE_SPECIES_NEAR		0.25f	//How far from what they were, as a share, heights and spreads may be,
#define TEST_TREE_SPECIES_BRANCHES	0.4f	//and numbers of branches.
#define TEST_TREE_SPECIES_WIDE		1.6f	//A species less high than this many times its spread may be wider than high.


static const int32 gaiTestTreeSpeciesAges[TEST_TREE_SPECIES_AGES] = { 6, 12, 18 };


//Those whose leaves are in their autumn colours, or are red anyway.
static const char* gaszTestTreeSpeciesAutumn[] = { "Ginkgo", "Japanese maple", "Sugar maple", "Quaking aspen", "Japanese barberry" };


static bool TestTreeSpeciesIsAutumn(int32 iSpecies)
{
	size	i;

	for (i = 0; i < sizeof(gaszTestTreeSpeciesAutumn) / sizeof(char*); i++)
	{
		if (StringCompare(gaszTestTreeSpeciesAutumn[i], GetTreeSpecies(iSpecies)->szName) == 0)
		{
			return true;
		}
	}
	return false;
}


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
	{ { 2.03f, 0.74f, 27 }, { 6.24f, 2.15f, 186 }, { 13.60f, 4.35f, 1225 } },  //Fir.
	{ { 2.38f, 1.13f, 73 }, { 5.13f, 2.63f, 673 }, { 8.50f, 4.39f, 2604 } },  //Willow.
	{ { 0.49f, 0.38f, 545 }, { 0.97f, 0.73f, 3135 }, { 1.45f, 1.13f, 8330 } },  //Box.
	{ { 1.82f, 0.80f, 32 }, { 3.80f, 1.84f, 313 }, { 5.97f, 2.92f, 950 } },  //Cherry.
	{ { 2.76f, 1.20f, 72 }, { 6.41f, 2.53f, 422 }, { 10.56f, 3.53f, 1227 } },  //Plane.
	{ { 4.22f, 0.96f, 162 }, { 11.76f, 2.02f, 1150 }, { 22.21f, 2.84f, 4994 } },  //Poplar.
	{ { 2.04f, 0.81f, 94 }, { 4.30f, 1.60f, 403 }, { 6.80f, 1.69f, 598 } },  //Pine.
	{ { 2.73f, 0.98f, 55 }, { 7.37f, 2.40f, 452 }, { 13.60f, 3.72f, 1846 } },  //Ginkgo.
	{ { 1.11f, 0.69f, 54 }, { 2.22f, 1.19f, 177 }, { 3.36f, 1.70f, 293 } },  //Baobab.
	{ { 3.36f, 0.46f, 38 }, { 9.28f, 1.39f, 96 }, { 18.95f, 2.66f, 558 } },  //Giant sequoia.
	{ { 1.33f, 0.80f, 26 }, { 2.73f, 1.90f, 360 }, { 4.15f, 2.75f, 835 } },  //Japanese maple.
	{ { 2.51f, 1.08f, 61 }, { 6.23f, 2.81f, 631 }, { 10.78f, 4.23f, 2262 } },  //Sugar maple.
	{ { 1.29f, 0.67f, 122 }, { 2.60f, 1.14f, 215 }, { 3.75f, 1.48f, 482 } },  //Umbrella thorn.
	{ { 1.18f, 0.75f, 164 }, { 2.31f, 1.24f, 574 }, { 3.48f, 1.97f, 945 } },  //Dragon's blood tree.
	{ { 1.79f, 1.10f, 52 }, { 3.54f, 2.03f, 239 }, { 5.37f, 2.93f, 640 } },  //Jacaranda.
	{ { 3.44f, 0.71f, 144 }, { 9.95f, 1.36f, 966 }, { 18.92f, 2.45f, 4593 } },  //Italian cypress.
	{ { 1.53f, 0.91f, 93 }, { 3.10f, 1.46f, 250 }, { 4.64f, 2.10f, 607 } },  //Stone pine.
	{ { 2.80f, 0.88f, 24 }, { 11.42f, 4.04f, 671 }, { 22.16f, 9.35f, 8082 } },  //Norway spruce.
	{ { 2.57f, 1.23f, 89 }, { 5.98f, 3.15f, 1007 }, { 9.94f, 4.87f, 3808 } },  //European beech.
	{ { 2.15f, 1.02f, 60 }, { 4.77f, 2.58f, 558 }, { 7.72f, 3.95f, 2250 } },  //Horse chestnut.
	{ { 1.35f, 0.78f, 26 }, { 2.85f, 1.67f, 278 }, { 4.37f, 2.52f, 525 } },  //Olive.
	{ { 1.76f, 0.80f, 198 }, { 3.65f, 2.23f, 1195 }, { 5.47f, 2.85f, 1658 } },  //Flame tree.
	{ { 1.43f, 0.79f, 165 }, { 3.08f, 1.17f, 434 }, { 4.80f, 1.58f, 537 } },  //Monkey puzzle.
	{ { 2.00f, 1.17f, 76 }, { 3.99f, 2.45f, 635 }, { 5.97f, 3.36f, 903 } },  //River red gum.
	{ { 1.43f, 0.67f, 26 }, { 3.04f, 1.45f, 250 }, { 4.61f, 2.34f, 634 } },  //Saucer magnolia.
	{ { 2.36f, 1.37f, 110 }, { 4.57f, 3.35f, 537 }, { 7.05f, 5.13f, 1539 } },  //Cedar of Lebanon.
	{ { 1.57f, 0.43f, 38 }, { 3.90f, 0.67f, 125 }, { 6.54f, 1.37f, 293 } },  //Quaking aspen.
	{ { 1.46f, 0.54f, 66 }, { 3.16f, 1.52f, 281 }, { 4.81f, 2.44f, 950 } },  //Joshua tree.
	{ { 1.31f, 0.61f, 41 }, { 2.58f, 1.23f, 317 }, { 3.83f, 2.03f, 840 } },  //Quiver tree.
	{ { 0.65f, 0.49f, 271 }, { 1.27f, 0.94f, 1364 }, { 1.90f, 1.38f, 3386 } },  //Rhododendron.
	{ { 0.77f, 0.75f, 161 }, { 1.47f, 1.33f, 1601 }, { 2.31f, 2.00f, 4995 } },  //Bougainvillea.
	{ { 0.79f, 0.58f, 144 }, { 1.62f, 1.16f, 1348 }, { 2.48f, 1.80f, 4265 } },  //Lilac.
	{ { 0.51f, 0.39f, 611 }, { 0.99f, 0.69f, 2494 }, { 1.50f, 0.93f, 6687 } },  //Gorse.
	{ { 0.79f, 0.58f, 144 }, { 1.62f, 1.22f, 1794 }, { 2.37f, 1.96f, 6577 } },  //Hibiscus.
	{ { 2.32f, 1.09f, 60 }, { 5.02f, 2.40f, 437 }, { 8.18f, 4.00f, 1727 } },  //White stinkwood.
	{ { 2.05f, 1.08f, 86 }, { 3.93f, 2.59f, 544 }, { 5.97f, 3.89f, 1898 } },  //Chinese hackberry.
	{ { 1.55f, 0.88f, 26 }, { 3.20f, 2.15f, 372 }, { 4.85f, 3.39f, 1106 } },  //Common hook-thorn.
	{ { 1.58f, 1.24f, 66 }, { 3.12f, 2.58f, 678 }, { 4.70f, 3.98f, 2106 } },  //Karee.
	{ { 2.89f, 0.68f, 77 }, { 7.63f, 1.49f, 234 }, { 16.17f, 2.97f, 1757 } },  //Canary Island pine.
	{ { 1.50f, 0.93f, 30 }, { 2.97f, 2.16f, 482 }, { 4.69f, 3.16f, 1389 } },  //Wild olive.
	{ { 2.13f, 0.94f, 55 }, { 4.44f, 2.18f, 409 }, { 6.99f, 3.39f, 1474 } },  //Ankle thorn.
	{ { 2.59f, 1.09f, 33 }, { 6.57f, 2.61f, 432 }, { 12.16f, 4.20f, 1758 } },  //Red ironbark.
	{ { 2.62f, 0.66f, 25 }, { 8.18f, 2.23f, 329 }, { 17.93f, 4.27f, 2290 } },  //Pink flame tree.
	{ { 1.79f, 1.34f, 79 }, { 3.54f, 2.63f, 647 }, { 5.40f, 3.86f, 1935 } },  //River bushwillow.
	{ { 2.58f, 1.09f, 84 }, { 7.73f, 3.50f, 656 }, { 16.46f, 5.60f, 4166 } },  //River oak.
	{ { 1.62f, 0.86f, 27 }, { 3.26f, 2.05f, 444 }, { 4.89f, 3.07f, 987 } },  //Sweet thorn.
	{ { 2.47f, 0.96f, 39 }, { 7.46f, 3.05f, 626 }, { 15.59f, 5.86f, 4163 } },  //Pin oak.
	{ { 1.85f, 0.94f, 49 }, { 3.58f, 2.09f, 383 }, { 5.40f, 3.13f, 740 } },  //Fever tree.
	{ { 1.47f, 0.85f, 26 }, { 3.04f, 1.96f, 438 }, { 4.55f, 3.09f, 1278 } },  //Glossy privet.
	{ { 0.78f, 0.55f, 477 }, { 1.58f, 1.15f, 5031 }, { 2.37f, 1.71f, 16284 } },  //Sweet viburnum.
	{ { 1.28f, 0.53f, 393 }, { 3.45f, 1.38f, 4602 }, { 6.17f, 2.20f, 21606 } },  //Magenta lilly pilly.
	{ { 1.14f, 0.57f, 172 }, { 3.06f, 1.34f, 2870 }, { 5.38f, 2.39f, 14868 } },  //Bay laurel.
	{ { 0.51f, 0.43f, 1227 }, { 1.01f, 0.75f, 7329 }, { 1.49f, 1.11f, 20379 } },  //Japanese barberry.
	{ { 0.69f, 0.52f, 347 }, { 1.41f, 0.98f, 3494 }, { 2.13f, 1.54f, 10616 } },  //Num-num.
	{ { 0.77f, 0.67f, 480 }, { 1.53f, 1.32f, 5853 }, { 2.34f, 1.91f, 20214 } },  //Cape plumbago.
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
	AssertString("Box", pTree->GetPresetName(4));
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
	AssertDouble(82.7, pTree->GetParameterValue(MTS_Angle), 5);
	AssertDouble(2, pTree->GetParameterValue(MTS_Buds), 6);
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
// poplar is narrow and an oak broad, and a box is low.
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
// branch shed is one of many, not a limb the rest of the tree was on.  It's
// higher than it reaches out, unless its species is about as wide.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesSeeds(void)
{
	Ptr<CMeshTree>		pTree;
	STestTreeSpecies	asMeasure[2];
	int32				iSpecies;
	const STestTreeSpecies*	psAbout;
	int32				iSeed;
	int32				i;

	ObjectsInit();
	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		psAbout = &gaasTestTreeSpecies[iSpecies][1];
		for (iSeed = 1; iSeed <= TEST_TREE_SPECIES_SEEDS; iSeed++)
		{
			for (i = 0; i < 2; i++)
			{
				pTree = TestTreeSpeciesMake(iSpecies, gaiTestTreeSpeciesAges[i]);
				pTree->SetParameterValue(MTS_Seed, iSeed);
				asMeasure[i] = TestTreeSpeciesMeasure(pTree);
			}
			AssertTrue(asMeasure[1].fHeight > asMeasure[0].fHeight * 1.5f);
			AssertTrue((asMeasure[1].fHeight > asMeasure[1].fSpread) || (psAbout->fHeight < psAbout->fSpread * TEST_TREE_SPECIES_WIDE));
			AssertTrue(asMeasure[1].iBranches > asMeasure[0].iBranches * 3 / 2);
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
// than its bark, but for one in its autumn colours.  Its blossom is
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
		AssertBool(!TestTreeSpeciesIsAutumn(iSpecies), aafGreen[PSL_Leaf][iSpecies] > aafGreen[PSL_Stem][iSpecies]);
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
	SSolidBarkForm		sFlatForm = { { 0.6f, 0.06f, 0.2f }, 0.0f, 0.0f, 0.0f, 0.0f };
	SSolidBarkForm		sTallForm = { { 0.06f, 0.6f, 0.2f }, 0.0f, 0.0f, 0.0f, 0.0f };
	SSolidBark			sFlat = { { 200, 200, 200 }, { 40, 40, 40 }, &sFlatForm };
	SSolidBark			sTall = { { 200, 200, 200 }, { 40, 40, 40 }, &sTallForm };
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


//Says whether a plant has a Latin name of at least two words, and every line of a habitat.
static bool TestTreeSpeciesHasHabitat(const SPlantSpecies* psSpecies)
{
	const SPlantHabitat*	psHabitat;

	psHabitat = psSpecies->psHabitat;
	return (psHabitat != NULL) && (psSpecies->szLatin != NULL) && (strchr(psSpecies->szLatin, ' ') != NULL) &&
		(StrLen(psHabitat->szFrom) > 0) && (StrLen(psHabitat->szClimate) > 0) && (StrLen(psHabitat->szGround) > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Every tree is a species: it has a Latin name that no other has, where it
// comes from, the climate and the ground it grows in, and a height no tree
// is outside of.  A plant kind has
// all of them, or it's a general one, like a fern, and has none.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesHabitats(void)
{
	const SPlantSpecies*	psKind;
	int32					iSpecies;
	int32					i;

	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		AssertTrue(TestTreeSpeciesHasHabitat(GetTreeSpecies(iSpecies)));
		AssertTrue((GetTreeSpecies(iSpecies)->fHigh > 1.0f) && (GetTreeSpecies(iSpecies)->fHigh < 95.0f));
		for (i = 0; i < iSpecies; i++)
		{
			AssertTrue(StringCompare(GetTreeSpecies(i)->szLatin, GetTreeSpecies(iSpecies)->szLatin) != 0);
			AssertTrue(StringCompare(GetTreeSpecies(i)->szName, GetTreeSpecies(iSpecies)->szName) != 0);
		}
	}
	AssertString("Buxus sempervirens", GetTreeSpecies(4)->szLatin);

	for (i = 0; i < NumPlantKinds(); i++)
	{
		psKind = GetPlantKind(i);
		AssertBool(psKind->szLatin != NULL, psKind->psHabitat != NULL);
		AssertBool(psKind->szLatin != NULL, TestTreeSpeciesHasHabitat(psKind));
		AssertBool(psKind->szLatin != NULL, psKind->fHigh > 0.0f);
	}
	AssertNull((void*)GetPlantKind(0)->szLatin);
	AssertString("Phragmites australis", GetPlantKind(1)->szLatin);
}


//////////////////////////////////////////////////////////////////////////
//
// One in blossom has its leaves too.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesBlossom(void)
{
	Ptr<CMeshTree>	pTree;
	int32			iSpecies;
	int32			iInBlossom;

	ObjectsInit();
	iInBlossom = 0;
	for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
	{
		pTree = OPMalloc<CMeshTree>();
		pTree->UsePreset(iSpecies);
		if (pTree->GetParameterValue(MTS_Flowers) > 0)
		{
			AssertTrue(pTree->GetParameterValue(MTS_Leaves) > 0);
			iInBlossom++;
		}
	}
	AssertInt(15, iInBlossom);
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
void TestTreeSpeciesFind(void)
{
	int32	iGenerator;
	int32	i;

	for (iGenerator = 0; iGenerator < PGN_NumGenerators; iGenerator++)
	{
		AssertTrue(NumPlantSpecies((EPlantGenerator)iGenerator) > 0);
		for (i = 0; i < NumPlantSpecies((EPlantGenerator)iGenerator); i++)
		{
			AssertInt(i, FindPlantSpecies((EPlantGenerator)iGenerator, GetPlantSpecies((EPlantGenerator)iGenerator, i)->szName));
		}
		AssertNull((void*)GetPlantSpecies((EPlantGenerator)iGenerator, i));
		AssertInt(-1, FindPlantSpecies((EPlantGenerator)iGenerator, "Triffid"));
	}
	AssertPointer((void*)GetTreeSpecies(0), (void*)GetPlantSpecies(PGN_Tree, 0));
	AssertPointer((void*)GetClimberKind(0), (void*)GetPlantSpecies(PGN_Climber, 0));
	AssertPointer((void*)GetPlantKind(0), (void*)GetPlantSpecies(PGN_Plant, 0));
	AssertInt(-1, FindPlantSpecies(PGN_Tree, "Ivy"));
}


//The species of one generator.
template<class M>
static void TestTreeSpeciesValuesOf(EPlantGenerator eGenerator, int32 iCentre)
{
	Ptr<M>							pPlant;
	const SPlantSpecies*			psSpecies;
	const SGeneratorValue*			psValue;
	const SMeshModifierParameter*	psSetting;
	int32							iSpecies;
	int32							iBefore;
	int32							i;

	pPlant = OPMalloc<M>();
	for (iSpecies = 0; iSpecies < NumPlantSpecies(eGenerator); iSpecies++)
	{
		psSpecies = GetPlantSpecies(eGenerator, iSpecies);
		for (i = 0; i < psSpecies->iNumShape; i++)
		{
			psValue = &psSpecies->pasShape[i];
			psSetting = pPlant->GetParameter(psValue->iSetting);
			AssertTrue((psValue->fValue >= psSetting->fMinimum) && (psValue->fValue <= psSetting->fMaximum));
			AssertTrue(psValue->fValue != psSetting->fDefault);
			for (iBefore = 0; iBefore < i; iBefore++)
			{
				AssertTrue(psSpecies->pasShape[iBefore].iSetting != psValue->iSetting);
			}
		}

		pPlant->UsePreset(iSpecies);
		if (psSpecies->psFlower != NULL)
		{
			AssertBool(pPlant->GetParameterValue(iCentre) > 0, psSpecies->psFlower->psCentre != NULL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A species says only what isn't as its generator has it to start with, once,
// and what its setting can be.  Its flower has a centre's material if it has
// a centre.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpeciesValues(void)
{
	ObjectsInit();
	TestTreeSpeciesValuesOf<CMeshTree>(PGN_Tree, MTS_Centre);
	TestTreeSpeciesValuesOf<CMeshClimber>(PGN_Climber, MCS_Centre);
	TestTreeSpeciesValuesOf<CMeshPlant>(PGN_Plant, MPS_Centre);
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
	TestTreeSpeciesHabitats();
	TestTreeSpeciesBlossom();
	TestTreeSpeciesFind();
	TestTreeSpeciesValues();
	if (getenv("SPECIES_FILE") != NULL)
	{
		TestTreeSpeciesFile();
	}

	DataIOKill();
	TestStatistics();
}

