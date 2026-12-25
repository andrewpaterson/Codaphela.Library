#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CreatureTestWorld.h"


//What's in a home, and how far along it.
struct STestThing
{
	uint8	uiTask;
	uint8	uiNeed;
	uint8	uiAmount;
	uint8	uiAlong;
};


static const STestThing gasTestThings[] =
{
	{ CTA_Eat,		CN_Hunger,	160,	2 },
	{ CTA_Relieve,	CN_Toilet,	255,	4 },
	{ CTA_Wash,		CN_Dirt,	255,	4 },
	{ CTA_Play,		CN_Fun,		70,		1 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCreatureTestWorld> MakeCreatureTestWorld(uint32 uiSeed)
{
	Ptr<CCreatureTestWorld>	pWorld;

	pWorld = OPMalloc<CCreatureTestWorld>(uiSeed);
	ORoot()->Add(pWorld);
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureTestWorld::Init(uint32 uiSeed)
{
	static const uint8	auiAges[TEST_CREATURES] = { CAG_Grown, CAG_Grown, CAG_Baby, CAG_Child, CAG_Old, CAG_Teen };
	Ptr<CItemStore>		pItems;
	Ptr<COfferTable>	pOffers;
	uint16				ui;
	uint16				uiOther;
	uint16				uiTask;

	pItems = OPMalloc<CItemStore>(TEST_CREATURES, 2, 8);
	pOffers = OPMalloc<COfferTable>(TEST_CREATURES, 4);

	PreInit();
	CCreatureWorld::Init(TEST_CREATURES, uiSeed, pItems, pOffers);
	muiDiary = 0;
	for (ui = 0; ui < TEST_CREATURES; ui++)
	{
		for (uiTask = 0; uiTask < CTA_Num; uiTask++)
		{
			mauiMinutes[ui * CTA_Num + uiTask] = 0;
		}
		GetCreature(ui)->uiAge = auiAges[ui];
		GetCreature(ui)->uiHome = (uint16)((ui < 4) ? 0 : ui - 3);
		GetCreature(ui)->sHome.Init((uint16)((ui < 4) ? 0 : (ui - 3) * 10), 0);
		SetPlace(ui, GetCreature(ui)->sHome);
		MakePersonality(ui, (ui == 3) ? (uint16)0 : (uint16)BEHAVIOUR_NONE);
	}
	AddHome(0, 0, 3);
	AddHome(1, 10, 1);
	AddHome(2, 20, 1);
	for (ui = 0; ui < 4; ui++)
	{
		for (uiOther = 0; uiOther < 4; uiOther++)
		{
			if (ui != uiOther)
			{
				mpTies->Add(ui, uiOther, (uint8)((ui + uiOther == 1) ? CTI_Partner : CTI_Family), 60, CTR_TimeTogether, 0);
			}
		}
	}
	mpTies->Add(0, 4, CTI_Own, 30, CTR_TimeTogether, 0);
	mpTies->Add(4, 0, CTI_Own, 50, CTR_TimeTogether, 0);
	mpTies->Add(0, 5, CTI_Own, -70, CTR_Fight, 0);
	SetTime(0, 7 * 60);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureTestWorld::AddHome(uint16 uiArea, uint16 uiAlong, uint8 uiBeds)
{
	SOffer	sOffer;
	SPlace	sPlace;
	size	ui;

	for (ui = 0; ui < sizeof(gasTestThings) / sizeof(STestThing); ui++)
	{
		sPlace.Init((uint16)(uiAlong + gasTestThings[ui].uiAlong), 0);
		sOffer.Init(gasTestThings[ui].uiTask, uiArea, sPlace, gasTestThings[ui].uiNeed, gasTestThings[ui].uiAmount);
		mpOffers->Add(&sOffer);
	}
	for (; uiBeds > 0; uiBeds--)
	{
		sPlace.Init((uint16)(uiAlong + 3), uiBeds);
		sOffer.Init(CTA_Sleep, uiArea, sPlace, CN_Tiredness, 240);
		mpOffers->Add(&sOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureTestWorld::Class(void)
{
	CCreatureWorld::Class();

	U_UInt32(muiDiary);
	U_UInt16Array(mauiMinutes, TEST_CREATURES * CTA_Num);
}


void CCreatureTestWorld::Free(void)
{
	CCreatureWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes along the street.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCreatureTestWorld::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	return (sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - sTo.uiLow) : (uint16)(sTo.uiLow - sFrom.uiLow);
}


SPlace CCreatureTestWorld::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	SPlace	sPlace;

	uiMinutes = (uiMinutes > uiAll) ? uiAll : uiMinutes;
	sPlace.Init((sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - uiMinutes) : (uint16)(sFrom.uiLow + uiMinutes), 0);
	return sPlace;
}


uint8 CCreatureTestWorld::GetPlaceSafety(uint16 uiWho)
{
	return ((GetPlace(uiWho).uiLow >= TEST_CREATURE_DARK) && IsNight(uiWho)) ? (uint8)90 : (uint8)NEED_MET;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone's turns for so many minutes, and what they were doing in each.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureTestWorld::Pass(uint16 uiMinutes)
{
	uint16	ui;
	int		iTask;

	for (; uiMinutes > 0; uiMinutes--)
	{
		NextMinute();
		for (ui = 0; ui < TEST_CREATURES; ui++)
		{
			TakeTurn(ui);
			iTask = GetTaskOf(ui);
			muiDiary = muiDiary * 1664525 + (uint32)(iTask + 1) * 7 + GetPlace(ui).uiLow;
			if ((iTask >= 0) && (iTask < CTA_Num))
			{
				mauiMinutes[ui * CTA_Num + iTask]++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// -1 if they're free.
//
//////////////////////////////////////////////////////////////////////////
int CCreatureTestWorld::GetTaskOf(uint16 uiWho)
{
	return mpSteps->IsFree(uiWho) ? -1 : (int)mpSteps->Get(uiWho)->sWant.uiTask;
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've spent on something.
//
//////////////////////////////////////////////////////////////////////////
int CCreatureTestWorld::GetMinutes(uint16 uiWho, uint16 uiTask)
{
	return mauiMinutes[uiWho * CTA_Num + uiTask];
}

