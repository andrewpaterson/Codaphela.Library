#include "BaseLib/StringHelper.h"
#include "ProceduralLib/PlantPlaces.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TestLib/Assert.h"


#define TEST_PLACE_TREES	64


//////////////////////////////////////////////////////////////////////////
//
// The places go from a region of several countries to a city, each within
// the one before it.  A name is found however it's written.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlacesNested(void)
{
	int32	iRegion;
	int32	iCountry;
	int32	iProvince;
	int32	iCity;
	int32	i;

	iRegion = FindPlantPlace("Southern Africa");
	iCountry = FindPlantPlace("South Africa");
	iProvince = FindPlantPlace("Gauteng");
	iCity = FindPlantPlace("Johannesburg");
	AssertInt(-1, FindPlantPlace("Gaunteng"));
	AssertInt(-1, FindPlantPlace(""));
	AssertString("Johannesburg", GetPlantPlace(iCity)->szName);
	AssertInt(iProvince, GetPlantPlace(iCity)->iWithin);
	AssertInt(iCountry, GetPlantPlace(iProvince)->iWithin);
	AssertInt(iRegion, GetPlantPlace(iCountry)->iWithin);
	AssertInt(-1, GetPlantPlace(iRegion)->iWithin);
	AssertNull((void*)GetPlantPlace(-1));
	AssertNull((void*)GetPlantPlace(NumPlantPlaces()));

	AssertTrue(IsPlaceWithin(iCity, iCity));
	AssertTrue(IsPlaceWithin(iCity, iProvince));
	AssertTrue(IsPlaceWithin(iCity, iRegion));
	AssertFalse(IsPlaceWithin(iProvince, iCity));
	AssertFalse(IsPlaceWithin(-1, iRegion));
	AssertFalse(IsPlaceWithin(-1, -1));

	for (i = 0; i < NumPlantPlaces(); i++)
	{
		AssertTrue(GetPlantPlace(i)->iWithin < i);
		AssertTrue((GetPlantPlace(i)->iWithin == -1) || (GetPlantPlace(i)->eKind > GetPlantPlace(GetPlantPlace(i)->iWithin)->eKind));
		AssertBool(GetPlantPlace(i)->iNumPlants > 0, GetPlantPlace(i)->szSource != NULL);
		AssertInt(i, FindPlantPlace(GetPlantPlace(i)->szName));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A province with a surveyed city in it can be chosen, and a country can't,
// as its trees aren't alike from one end to the other.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlacesChoose(void)
{
	AssertTrue(CanChoosePlace(FindPlantPlace("Johannesburg")));
	AssertTrue(CanChoosePlace(FindPlantPlace("Gauteng")));
	AssertFalse(CanChoosePlace(FindPlantPlace("South Africa")));
	AssertFalse(CanChoosePlace(FindPlantPlace("Southern Africa")));
	AssertFalse(CanChoosePlace(-1));
	AssertFalse(CanChoosePlace(NumPlantPlaces()));
}


//////////////////////////////////////////////////////////////////////////
//
// A survey has each species once, and only those it counted.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlacesSurveys(void)
{
	const SPlantPlace*	psPlace;
	int32				iCounted;
	int32				iPlace;
	int32				iGround;
	int32				i;
	int32				j;

	for (iPlace = 0; iPlace < NumPlantPlaces(); iPlace++)
	{
		psPlace = GetPlantPlace(iPlace);
		for (i = 0; i < psPlace->iNumPlants; i++)
		{
			iCounted = 0;
			for (iGround = 0; iGround < PGR_NumGrounds; iGround++)
			{
				AssertTrue(psPlace->pasPlants[i].aiCounted[iGround] >= 0);
				iCounted += psPlace->pasPlants[i].aiCounted[iGround];
			}
			AssertTrue(iCounted > 0);
			for (j = 0; j < i; j++)
			{
				AssertTrue(StringCompare(psPlace->pasPlants[i].szLatin, psPlace->pasPlants[j].szLatin) != 0);
			}
		}
	}
	AssertInt(187, CountPlaceTrees(FindPlantPlace("Johannesburg"), PGR_Street));
	AssertInt(282, CountPlaceTrees(FindPlantPlace("Johannesburg"), PGR_Park));
	AssertInt(224, CountPlaceTrees(FindPlantPlace("Johannesburg"), PGR_Garden));
	AssertInt(438, CountPlaceTrees(FindPlantPlace("Johannesburg"), PGR_Reserve));
}


//How many of a species are among a place's trees.
static int32 TestPlantPlacesCounted(const char* szPlace, EPlantGround eGround, const char* szSpecies)
{
	SPlaceTree	asTrees[TEST_PLACE_TREES];
	int32		iNumTrees;
	int32		i;

	iNumTrees = GetPlaceTrees(FindPlantPlace(szPlace), eGround, asTrees, TEST_PLACE_TREES);
	for (i = 0; i < iNumTrees; i++)
	{
		if (StringCompare(GetTreeSpecies(asTrees[i].iSpecies)->szName, szSpecies) == 0)
		{
			return asTrees[i].iCounted;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A place has the library's trees that were counted there, on the ground
// they were counted on, and a wider place has those of every one within it.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlacesTrees(void)
{
	SPlaceTree	asTrees[TEST_PLACE_TREES];
	int32		iNumTrees;

	AssertInt(61, TestPlantPlacesCounted("Johannesburg", PGR_Street, "Jacaranda"));
	AssertInt(23, TestPlantPlacesCounted("Johannesburg", PGR_Street, "Plane"));
	AssertInt(0, TestPlantPlacesCounted("Johannesburg", PGR_Reserve, "Jacaranda"));
	AssertInt(0, TestPlantPlacesCounted("Johannesburg", PGR_Street, "Norway spruce"));
	AssertInt(61, TestPlantPlacesCounted("Gauteng", PGR_Street, "Jacaranda"));
	AssertInt(61, TestPlantPlacesCounted("Southern Africa", PGR_Street, "Jacaranda"));

	iNumTrees = GetPlaceTrees(FindPlantPlace("Gauteng"), PGR_Street, asTrees, TEST_PLACE_TREES);
	AssertTrue((iNumTrees > 2) && (iNumTrees < TEST_PLACE_TREES));
	AssertInt(2, GetPlaceTrees(FindPlantPlace("Gauteng"), PGR_Street, asTrees, 2));
	AssertInt(0, GetPlaceTrees(FindPlantPlace("Gauteng"), PGR_Street, asTrees, 0));
	AssertInt(0, GetPlaceTrees(-1, PGR_Street, asTrees, TEST_PLACE_TREES));
}


//////////////////////////////////////////////////////////////////////////
//
// Over every chance there is, each tree is picked as many times as it was
// counted.
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlacesPick(void)
{
	SPlaceTree	asTrees[TEST_PLACE_TREES];
	int32		aiPicked[TEST_PLACE_TREES];
	int32		iNumTrees;
	int32		iCounted;
	int32		iPicked;
	int32		i;
	int32		j;

	iNumTrees = GetPlaceTrees(FindPlantPlace("Johannesburg"), PGR_Garden, asTrees, TEST_PLACE_TREES);
	AssertTrue(iNumTrees > 0);
	iCounted = 0;
	for (i = 0; i < iNumTrees; i++)
	{
		iCounted += asTrees[i].iCounted;
		aiPicked[i] = 0;
	}
	for (j = 0; j < iCounted; j++)
	{
		iPicked = PickPlaceTree(asTrees, iNumTrees, (uint32)j);
		AssertInt(iPicked, PickPlaceTree(asTrees, iNumTrees, (uint32)(j + iCounted * 1000)));
		for (i = 0; i < iNumTrees; i++)
		{
			aiPicked[i] += (asTrees[i].iSpecies == iPicked) ? 1 : 0;
		}
	}
	for (i = 0; i < iNumTrees; i++)
	{
		AssertInt(asTrees[i].iCounted, aiPicked[i]);
	}
	AssertTrue(PickPlaceTree(asTrees, iNumTrees, 0xFFFFFFFF) >= 0);
	AssertInt(-1, PickPlaceTree(asTrees, 0, 5));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPlantPlaces(void)
{
	BeginTests();

	TestPlantPlacesNested();
	TestPlantPlacesChoose();
	TestPlantPlacesSurveys();
	TestPlantPlacesTrees();
	TestPlantPlacesPick();

	TestStatistics();
}

