#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define GRIEF_REST_ALONG	120
#define GRIEF_FEELING		60


//What somebody did in the days after.
struct SGriefSeen
{
	int32	iMourned;		//Minutes with whoever died.
	int32	iHeld;
	int32	iGrieved;
	int32	iFarewell;
	int32	iInBlack;		//Minutes of that dressed for it.
	int32	iWorked;
	int32	iFlowers;
	int32	iRemembered;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PassGrief(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiMinutes, SGriefSeen* psSeen)
{
	int32	iTask;

	for (; uiMinutes > 0; uiMinutes--)
	{
		pcWorld->Pass(1);
		iTask = pcWorld->GetTaskOf(uiWho);
		psSeen->iMourned += (iTask == PTA_Mourn) ? 1 : 0;
		psSeen->iHeld += (iTask == PTA_BeComforted) ? 1 : 0;
		psSeen->iGrieved += (iTask == PTA_Grieve) ? 1 : 0;
		psSeen->iFarewell += (iTask == PTA_Farewell) ? 1 : 0;
		psSeen->iInBlack += ((iTask == PTA_Farewell) && (pcWorld->GetPerson(uiWho)->uiDress == PDR_Mourning)) ? 1 : 0;
		psSeen->iWorked += pcWorld->GetWork()->IsWorking(uiWho) ? 1 : 0;
		psSeen->iFlowers += (iTask == PTA_LayFlowers) ? 1 : 0;
		psSeen->iRemembered += (iTask == PTA_Remember) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SSorrow* FindSorrowOf(CPersonTestWorld* pcWorld, uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < pcWorld->GetGrief()->Num(); ui++)
	{
		if (pcWorld->GetGrief()->Get(ui)->uiWho == uiWho)
		{
			return pcWorld->GetGrief()->Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever works, 0, loses their partner.  They're with them, are held, stay at home without losing their work, and go to the farewell in dark
// clothes.  It fades, sooner for a friend, and in between they lay flowers and go to where they rest.
//
//////////////////////////////////////////////////////////////////////////
static void TestLosingPartner(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SGriefSeen				sSeen;
	SSorrow*				psSorrow;
	uint16					uiPost;
	uint8					uiSadness;
	int32					iDays;

	pWorld = MakePersonTestWorld(3);
	pWorld->muiRest = GRIEF_REST_ALONG;
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetTies()->Add(5, 1, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(4, 1, PTI_Neighbour, 10, CTR_TimeTogether, 0);
	uiPost = pWorld->GetPerson(0)->uiPost;
	AssertInt(0, pWorld->GetGrief()->GetSadness(0));
	AssertFalse(pWorld->GetGrief()->StaysHome(0));
	pWorld->GetHurt()->GoDown(1, HB_Illness);
	pWorld->Pass(119);
	AssertInt(0, (int)pWorld->GetGrief()->Num());
	pWorld->Pass(2);
	AssertTrue(pWorld->IsDead(1));
	AssertInt(4, (int)pWorld->GetGrief()->Num());		//Not the baby's.
	AssertInt(SO_Partner, FindSorrowOf(&pWorld, 0)->uiKind);
	AssertInt(SO_Friend, FindSorrowOf(&pWorld, 5)->uiKind);
	AssertInt(SO_Known, FindSorrowOf(&pWorld, 4)->uiKind);
	AssertInt(0, pWorld->GetGrief()->GetSadness(3));
	AssertTrue(pWorld->GetGrief()->GetSadness(0) > pWorld->GetGrief()->GetSadness(5));
	AssertTrue(pWorld->GetGrief()->GetSadness(5) > pWorld->GetGrief()->GetSadness(4));
	AssertTrue(pWorld->GetGrief()->StaysHome(0));
	AssertFalse(pWorld->GetGrief()->StaysHome(5));

	memset(&sSeen, 0, sizeof(SGriefSeen));
	PassGrief(&pWorld, 0, 2 * MINUTES_IN_DAY, &sSeen);
	AssertTrue(sSeen.iMourned > 30);
	AssertTrue(sSeen.iHeld > 5);
	AssertTrue(sSeen.iGrieved > 60);
	AssertInt(0, sSeen.iWorked);
	AssertInt(0, pWorld->GetGrief()->GetSadness(4));
	PassGrief(&pWorld, 0, 5 * MINUTES_IN_DAY, &sSeen);
	psSorrow = FindSorrowOf(&pWorld, 0);
	AssertInt(SORROW_CAME | SORROW_FAREWELL | SORROW_FLOWERS, psSorrow->uiFlags);
	AssertTrue(sSeen.iFarewell > 30);
	AssertTrue(sSeen.iInBlack * 2 > sSeen.iFarewell);
	AssertTrue(sSeen.iFlowers > 0);
	AssertTrue(pWorld->GetEstate()->GetDead(0)->uiFlowers != DEAD_NO_FLOWERS);
	AssertInt(uiPost, pWorld->GetPerson(0)->uiPost);

	uiSadness = pWorld->GetGrief()->GetSadness(0);
	for (iDays = 7; (iDays < 60) && (pWorld->GetGrief()->GetSadness(0) > 0); iDays++)
	{
		PassGrief(&pWorld, 0, MINUTES_IN_DAY, &sSeen);
		AssertTrue(pWorld->GetGrief()->GetSadness(0) < uiSadness);
		uiSadness = pWorld->GetGrief()->GetSadness(0);
	}
	AssertTrue(iDays > 14);
	AssertTrue(iDays < 45);
	AssertTrue(sSeen.iWorked > 0);
	AssertTrue(sSeen.iRemembered > 10);
	AssertPointer(NULL, FindSorrowOf(&pWorld, 0));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever hears of it at work goes home at once, and doesn't come back the next day.
//
//////////////////////////////////////////////////////////////////////////
static void TestHearingAtWork(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	int32					i;

	pWorld = MakePersonTestWorld(3);
	for (i = 0; (i < MINUTES_IN_DAY) && !pWorld->GetWork()->IsWorking(0); i++)
	{
		pWorld->Pass(1);
	}
	AssertTrue(pWorld->GetWork()->IsWorking(0));
	pWorld->GetGrief()->Add(0, 1, BEHAVIOUR_NONE, SO_Partner);
	pWorld->Pass(1);
	AssertTrue(pWorld->GetGrief()->StaysHome(0));
	for (i = 0; i < MINUTES_IN_DAY; i++)
	{
		AssertFalse(pWorld->GetWork()->IsWorking(0));
		pWorld->Pass(1);
	}
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A friend of whoever's grieving brings them something from their own larder.
//
//////////////////////////////////////////////////////////////////////////
static void TestBringingMeal(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SSorrow*				psSorrow;
	int32					iMeals;
	int32					iMinutes;
	int32					i;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetTies()->Add(4, 0, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(0, 4, PTI_Friend, TIE_LIKED, CTR_TimeTogether, 0);
	pWorld->GetGrief()->Add(0, 1, BEHAVIOUR_NONE, SO_Partner);
	psSorrow = FindSorrowOf(&pWorld, 0);
	iMeals = 0;
	for (i = 0; i < 12; i++)
	{
		iMeals += (pWorld->GetItems()->AddHeld(PIT_Food, FOOD_RAW, pWorld->GetHouseholds()->Get(1)->uiLarder) != ITEM_NONE) ? 1 : 0;
	}
	AssertInt(12, iMeals);
	iMinutes = 0;
	for (i = 0; (i < 2 * MINUTES_IN_DAY) && (psSorrow->uiFed == 0); i++)
	{
		pWorld->Pass(1);
		iMinutes += (pWorld->GetTaskOf(4) == PTA_BringMeal) ? 1 : 0;
	}
	AssertTrue(psSorrow->uiFed != 0);
	AssertTrue(iMinutes > 0);
	AssertTrue(pWorld->GetTies()->GetFeeling(0, 4) > TIE_LIKED);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What was dearest of what was somebody's own isn't pawned or lent by whoever has it from them.
//
//////////////////////////////////////////////////////////////////////////
static void TestKeepsake(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiItem;
	uint16					uiOf;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetBelongings()->Add(0, TEST_WATCH, 0);
	pWorld->GetHouseholds()->Get(1)->iMoney = 0;
	pWorld->GetTies()->Add(0, 4, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(1, 4, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(4, 0, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(4, 1, PTI_Friend, GRIEF_FEELING, CTR_TimeTogether, 0);
	uiItem = pWorld->GetBelongings()->FindToPawn(0);
	AssertTrue(uiItem != ITEM_NONE);
	AssertFalse(pWorld->GetGrief()->IsKeepsake(uiItem));
	AssertTrue(pWorld->GetLending()->FindToBorrow(4, 0, &uiOf) == uiItem);
	pWorld->GetHurt()->GoDown(0, HB_Illness);
	pWorld->Pass(122);
	AssertTrue(pWorld->IsDead(0));
	AssertInt(1, pWorld->GetItems()->GetOwner(uiItem));
	AssertTrue(pWorld->GetGrief()->IsKeepsake(uiItem));
	AssertTrue(pWorld->GetBelongings()->FindToPawn(1) == ITEM_NONE);
	AssertTrue(pWorld->GetLending()->FindToBorrow(4, 1, &uiOf) == ITEM_NONE);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Two who part are both sad for some days, the one who still cared the more so, and so is their child.  Nobody stays at home for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestParting(void)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetTies()->Find(0, 1)->iFeeling = 5;
	pWorld->GetTies()->Find(1, 0)->iFeeling = 30;
	pWorld->GetCouples()->Part(pWorld->GetCouples()->Get(0));
	AssertInt(3, (int)pWorld->GetGrief()->Num());
	AssertInt(SO_Parted, FindSorrowOf(&pWorld, 0)->uiKind);
	AssertInt(SO_Left, FindSorrowOf(&pWorld, 1)->uiKind);
	AssertInt(SO_ParentsParted, FindSorrowOf(&pWorld, 2)->uiKind);
	AssertTrue(pWorld->GetGrief()->GetSadness(1) > pWorld->GetGrief()->GetSadness(0));
	AssertFalse(pWorld->GetGrief()->StaysHome(1));
	pWorld->Pass(13 * MINUTES_IN_DAY);
	AssertInt(0, (int)pWorld->GetGrief()->Num());
	AssertInt(0, pWorld->GetGrief()->GetSadness(1));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonGrief(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestLosingPartner();
	TestHearingAtWork();
	TestBringingMeal();
	TestKeepsake();
	TestParting();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

