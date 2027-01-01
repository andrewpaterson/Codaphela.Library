#include <string.h>
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "PersonTestWorld.h"


#define TEST_WEEKS_DAYS		35
#define TEST_AGAIN_DAYS		3
#define TEST_NURSERY_DAYS	20		//Of as many worlds.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonTasks(void)
{
	uint16	ui;

	for (ui = 0; ui < PTA_Num; ui++)
	{
		AssertTrue(IsTaskSound(&gasPersonTasks[ui]));
	}

	//Whoever has nothing to do stands or sits about, or lies on their bed.
	AssertTrue(IsDressTask(PTA_DressForHome));
	AssertTrue(IsDressTask(PTA_DressForPost));
	AssertFalse(IsDressTask(PTA_GoToBed));
	AssertTrue(IsTaskIdle(CTA_Linger));
	AssertTrue(IsTaskIdle(PTA_SitAbout));
	AssertFalse(IsTaskIdle(PTA_RestInBed));
	AssertTrue(IsTaskAtRest(CTA_Linger));
	AssertTrue(IsTaskAtRest(PTA_SitAbout));
	AssertTrue(IsTaskAtRest(PTA_RestInBed));
	AssertFalse(IsTaskAtRest(PTA_GoToBed));
	AssertFalse(IsTaskAtRest(PTA_Television));

	//Some are only for some ages.  What isn't a task is for everybody, and like nothing.
	AssertTrue(IsTaskForAge(PTA_HangAbout, CAG_Teen));
	AssertFalse(IsTaskForAge(PTA_HangAbout, CAG_Grown));
	AssertTrue(IsTaskForAge(PTA_Drink, CAG_Old));
	AssertFalse(IsTaskForAge(PTA_Drink, CAG_Teen));
	AssertTrue(IsTaskForAge(PTA_Haircut, CAG_Teen));
	AssertFalse(IsTaskForAge(PTA_Haircut, CAG_Child));
	AssertTrue(IsTaskForAge(BEHAVIOUR_NONE, CAG_Baby));
	AssertFalse(IsTaskOutdoors(BEHAVIOUR_NONE));
	AssertFalse(IsTaskOutdoors(PTA_End));
	AssertTrue(IsDriverTask(PTA_DriveAmbulance) && IsFareTask(PTA_DriveAmbulance) && IsWorkTask(PTA_DriveAmbulance));
	AssertFalse(IsFareTask(PTA_DriveBus));
}


//////////////////////////////////////////////////////////////////////////
//
// A home that's bought: only for those with the deposit, and paid for a week at a time.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonLoans(void)
{
	Ptr<CHouseholds>	pHouseholds;
	uint16				ui;

	pHouseholds = OPMalloc<CHouseholds>((uint16)3, (uint16)2);
	ORoot()->Add(pHouseholds);
	for (ui = 0; ui < 3; ui++)
	{
		pHouseholds->GetDwelling(ui)->uiRung = (uint8)(ui / 2);
		pHouseholds->GetDwelling(ui)->uiBeds = 1;
	}
	pHouseholds->GetDwelling(2)->uiRent = 10;
	pHouseholds->GetDwelling(2)->iPrice = 80000;
	AssertInt(80000 / 100 * HOME_DEPOSIT, pHouseholds->GetDeposit(2));
	AssertInt(0, pHouseholds->GetDeposit(1));
	AssertInt(0, pHouseholds->Add(0, 0, 1, 0));
	pHouseholds->Earn(0, pHouseholds->GetDeposit(2) - 1);
	AssertInt(BEHAVIOUR_NONE, pHouseholds->FindOnLadder(0, true));
	AssertInt(RW_Paid, pHouseholds->PayRent(0));
	pHouseholds->Earn(0, 1);
	AssertInt(2, pHouseholds->FindOnLadder(0, true));
	AssertInt(RW_Paid, pHouseholds->PayRent(0));
	pHouseholds->Earn(0, 10 * RENT_WEEKS_SAVED);
	AssertInt(RW_CanMoveUp, pHouseholds->PayRent(0));
	pHouseholds->Move(0, 2);
	AssertInt(1, pHouseholds->Add(0, 1, 1, 0));

	//It takes HOME_LOAN_WEEKS weeks, and one that's missed is paid with the next.
	pHouseholds->Get(0)->iMoney = 250;
	pHouseholds->SetLoan(0, HOME_LOAN_WEEKS * 100);
	AssertInt(110, pHouseholds->GetWeeksCost(0));
	AssertTrue(pHouseholds->PayLoan(0));
	AssertTrue(pHouseholds->PayLoan(0));
	AssertInt(50, pHouseholds->Get(0)->iMoney);
	AssertTrue(pHouseholds->PayLoan(0));
	AssertInt(1, pHouseholds->Get(0)->uiLoanMissed);
	pHouseholds->Earn(0, 150);
	AssertTrue(pHouseholds->PayLoan(0));
	AssertInt(0, pHouseholds->Get(0)->uiLoanMissed);
	AssertInt((HOME_LOAN_WEEKS - 4) * 100, pHouseholds->Get(0)->iLoan);
	for (ui = 1; ui < LOAN_WEEKS_MISSED; ui++)
	{
		AssertTrue(pHouseholds->PayLoan(0));
	}
	AssertFalse(pHouseholds->PayLoan(0));
	pHouseholds->Earn(0, HOME_LOAN_WEEKS * 100);
	pHouseholds->SetLoan(0, 150);
	pHouseholds->Get(0)->uiLoanWeek = 100;
	AssertTrue(pHouseholds->PayLoan(0));
	AssertTrue(pHouseholds->PayLoan(0));
	AssertTrue(pHouseholds->PayLoan(0));
	AssertInt(0, pHouseholds->Get(0)->iLoan);
	AssertInt(HOME_LOAN_WEEKS * 100 - 150, pHouseholds->Get(0)->iMoney);
	AssertInt(10, pHouseholds->GetWeeksCost(0));
	pHouseholds = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who lives elsewhere has a household, with no home, and it isn't taken for one that there's nobody in.
//
//////////////////////////////////////////////////////////////////////////
static void TestHouseholdElsewhere(void)
{
	Ptr<CHouseholds>	pHouseholds;

	pHouseholds = OPMalloc<CHouseholds>((uint16)2, (uint16)3);
	ORoot()->Add(pHouseholds);
	pHouseholds->GetDwelling(0)->uiRent = 10;
	pHouseholds->GetDwelling(1)->uiRent = 20;
	AssertInt(0, pHouseholds->Add(0, 0, 1, 100));
	AssertInt(1, pHouseholds->Add(BEHAVIOUR_NONE, 1, 1, 50));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->Get(1)->uiDwelling);
	AssertInt(1, pHouseholds->Get(1)->uiFirst);
	AssertInt(50, pHouseholds->Get(1)->iMoney);
	AssertInt(0, pHouseholds->GetWeeksCost(1));
	AssertInt(10, pHouseholds->GetWeeksCost(0));
	AssertInt(2, pHouseholds->Open(1, 0));

	//Closed, its number's another's.
	pHouseholds->Close(1);
	AssertInt(0, pHouseholds->GetDwelling(0)->uiHousehold);
	pHouseholds->Close(2);
	AssertInt(1, pHouseholds->Open(1, 0));

	//They come to live here.
	AssertInt(3, pHouseholds->Add(BEHAVIOUR_NONE, 2, 1, 50));
	pHouseholds->Close(0);
	pHouseholds->Move(3, 0);
	AssertInt(3, pHouseholds->GetDwelling(0)->uiHousehold);
	AssertInt(10, pHouseholds->GetWeeksCost(3));
	pHouseholds = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Rent, what's owed, and which way they go on the ladder.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonHouseholds(void)
{
	Ptr<CHouseholds>	pHouseholds;
	uint16				ui;

	pHouseholds = OPMalloc<CHouseholds>((uint16)6, (uint16)5);
	ORoot()->Add(pHouseholds);
	for (ui = 0; ui < 6; ui++)
	{
		pHouseholds->GetDwelling(ui)->uiRung = (uint8)(ui / 2);
		pHouseholds->GetDwelling(ui)->uiRent = (uint16)(ui / 2 * 100);
		pHouseholds->GetDwelling(ui)->uiBeds = (uint8)(1 + ui % 2 * 2);
	}
	AssertInt(0, pHouseholds->Add(2, 0, 1, 250));
	AssertInt(0, pHouseholds->GetDwelling(2)->uiHousehold);

	//Two weeks are paid, and four owed is the end of it.
	AssertInt(RW_Paid, pHouseholds->PayRent(0));
	AssertInt(RW_Paid, pHouseholds->PayRent(0));
	AssertInt(50, pHouseholds->Get(0)->iMoney);
	AssertInt(RW_Owed, pHouseholds->PayRent(0));
	AssertInt(RW_Owed, pHouseholds->PayRent(0));
	pHouseholds->Earn(0, 100);
	AssertInt(RW_Owed, pHouseholds->PayRent(0));
	AssertInt(50, pHouseholds->Get(0)->iMoney);
	AssertInt(2, pHouseholds->Get(0)->uiWeeksOwed);
	AssertInt(RW_Owed, pHouseholds->PayRent(0));
	AssertInt(RW_MustGo, pHouseholds->PayRent(0));
	AssertInt(0, pHouseholds->FindOnLadder(0, false));
	pHouseholds->Move(0, 0);
	AssertInt(BEHAVIOUR_NONE, pHouseholds->GetDwelling(2)->uiHousehold);
	AssertInt(0, pHouseholds->GetDwelling(0)->uiHousehold);
	AssertInt(0, pHouseholds->Get(0)->uiWeeksOwed);

	//The free one can always be paid, and they go up once they've saved for it.
	AssertInt(RW_Paid, pHouseholds->PayRent(0));
	pHouseholds->Earn(0, 100 * RENT_WEEKS_SAVED);
	AssertInt(RW_CanMoveUp, pHouseholds->PayRent(0));
	AssertInt(2, pHouseholds->FindOnLadder(0, true));
	AssertFalse(pHouseholds->Spend(0, 0xffff));

	//There have to be beds enough, and nobody there.
	AssertInt(1, pHouseholds->Add(3, 1, 3, 0));
	AssertInt(3, pHouseholds->GetNext(2));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->GetNext(3));
	AssertInt(2, pHouseholds->GetMember(1, 1));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->GetMember(1, 3));
	AssertInt(1, pHouseholds->FindOnLadder(1, false));
	AssertInt(5, pHouseholds->FindOnLadder(1, true));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->FindDwelling(1, 2, 0));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->FindDwelling(2, 4, 0));

	//Whoever's by themselves leaves the bigger one for those who need it, wherever it's looked for from, but has it if it's all there is.
	AssertInt(4, pHouseholds->FindDwelling(2, 1, 5));
	AssertInt(5, pHouseholds->FindDwelling(2, 2, 4));
	AssertInt(2, pHouseholds->Add(4, 4, 1, 0));
	AssertInt(5, pHouseholds->FindDwelling(2, 1, 0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What's in the bank is what isn't at home or in their pockets, and it's never less than nothing.  Somebody pays with what's on
// them first, and only has what's at home if they're there.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonCash(void)
{
	Ptr<CHouseholds>	pHouseholds;
	SHousehold*			psHousehold;

	pHouseholds = OPMalloc<CHouseholds>((uint16)2, (uint16)4);
	ORoot()->Add(pHouseholds);
	pHouseholds->Add(0, 0, 2, 1000);
	psHousehold = pHouseholds->Get(0);
	AssertInt(HOME_CASH_FIRST, psHousehold->uiAtHome);
	AssertInt(1000 - HOME_CASH_FIRST, pHouseholds->GetInBank(0));

	pHouseholds->PutBy(0, 0);
	AssertInt(POCKET_FILLED, pHouseholds->GetPocket(0));
	AssertInt(HOME_CASH_FIRST - POCKET_FILLED, psHousehold->uiAtHome);
	AssertInt(1000 - HOME_CASH_FIRST, pHouseholds->GetInBank(0));

	pHouseholds->EarnCash(0, 1, 300);
	AssertInt(300, pHouseholds->GetPocket(1));
	AssertInt(1300, psHousehold->iMoney);
	AssertInt(1000 - HOME_CASH_FIRST, pHouseholds->GetInBank(0));
	pHouseholds->PutBy(0, 1);
	AssertInt(POCKET_FILLED, pHouseholds->GetPocket(1));
	AssertInt(HOME_CASH_FIRST - POCKET_FILLED + 300 - POCKET_FILLED, psHousehold->uiAtHome);

	//Out of doors the rest is by cheque, and at home it's out of what's there.
	AssertTrue(pHouseholds->Pay(0, 1, 100, false));
	AssertInt(0, pHouseholds->GetPocket(1));
	AssertInt(330, psHousehold->uiAtHome);
	AssertInt(1000 - HOME_CASH_FIRST - 75, pHouseholds->GetInBank(0));
	AssertTrue(pHouseholds->Pay(0, 1, 100, true));
	AssertInt(230, psHousehold->uiAtHome);
	AssertInt(1100, psHousehold->iMoney);
	AssertInt(845, pHouseholds->GetInBank(0));

	//The rent takes what's in the bank first.
	AssertTrue(pHouseholds->Spend(0, 845));
	AssertInt(0, pHouseholds->GetInBank(0));
	AssertInt(230, psHousehold->uiAtHome);
	AssertTrue(pHouseholds->Spend(0, 240));
	AssertInt(0, psHousehold->uiAtHome);
	AssertInt(15, pHouseholds->GetPocket(0));
	AssertFalse(pHouseholds->Pay(0, 0, 16, true));
	AssertInt(15, pHouseholds->GetPocket(0));

	AssertInt(10, pHouseholds->Rob(0, 0, 10));
	AssertInt(5, pHouseholds->Rob(0, 0, 10));
	AssertInt(0, pHouseholds->Rob(0, 0, 10));
	AssertInt(0, psHousehold->iMoney);
	AssertInt(0, pHouseholds->GetInBank(0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Five weeks of the street: they work, go to school and are fetched, shop, wash
// and tidy up, and move up and down.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonWeeks(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	uint32					uiDiary;
	uint16					uiDay;
	uint16					auiHungry[TEST_PEOPLE] = {0, 0, 0, 0, 0, 0};	//How many mornings on end.
	uint16					ui;
	uint16					uiSlept;

	uiDiary = 0;
	pWorld = MakePersonTestWorld(3);
	for (uiDay = 0; uiDay < TEST_WEEKS_DAYS; uiDay++)
	{
		pWorld->Pass(MINUTES_IN_DAY);
		for (ui = 0; ui < TEST_PEOPLE; ui++)
		{
			auiHungry[ui] = (uint16)((pWorld->GetCreature(ui)->auiLevels[CN_Hunger] <= 20) ? auiHungry[ui] + 1 : 0);
			AssertTrue(auiHungry[ui] <= (((ui == 4) && (pWorld->GetHouseholdOf(ui)->iMoney < PRICE_OF_MEAL)) ? 1 : 0));		//4 may have eaten the last of it.
		}
		AssertTrue(pWorld->GetPlace(2).uiLow != TEST_SCHOOL_ALONG);
		AssertInt(0, pWorld->GetPlace(3).uiLow);
		uiDiary = (uiDay == TEST_AGAIN_DAYS - 1) ? pWorld->muiDiary : uiDiary;
	}
	for (ui = 0; ui < TEST_PEOPLE; ui++)
	{
		uiSlept = (uint16)(pWorld->GetMinutes(ui, PTA_GoToBed) / TEST_WEEKS_DAYS);
		if (ui == 3)
		{
			AssertInt(0, uiSlept);
			continue;
		}
		AssertTrue((uiSlept > 5 * 60) && (uiSlept < 12 * 60));
		AssertTrue(pWorld->GetMinutes(ui, PTA_EatAtHome) / TEST_WEEKS_DAYS >= 20);
		AssertTrue(pWorld->GetMinutes(ui, PTA_Shower) > 0);
		AssertTrue(pWorld->GetMinutes(ui, PTA_Toilet) > 0);
	}

	//25 days of 8.5 hours, less any that they were ill.
	AssertTrue((pWorld->GetMinutes(0, PTA_Work) > 9000) && (pWorld->GetMinutes(0, PTA_Work) < 16500));
	AssertTrue((pWorld->GetMinutes(2, PTA_Study) > 6000) && (pWorld->GetMinutes(2, PTA_Study) < 13000));
	AssertInt(0, pWorld->GetMinutes(1, PTA_Work) + pWorld->GetMinutes(2, PTA_Work) + pWorld->GetMinutes(4, PTA_Work));
	AssertTrue(pWorld->GetMinutes(0, PTA_Escort) + pWorld->GetMinutes(1, PTA_Escort) > 0);
	AssertTrue(pWorld->GetMinutes(0, PTA_Fetch) + pWorld->GetMinutes(1, PTA_Fetch) > 0);
	AssertTrue(pWorld->GetMinutes(0, PTA_Shop) + pWorld->GetMinutes(1, PTA_Shop) > 0);
	AssertTrue(pWorld->GetMinutes(0, PTA_Rubbish) + pWorld->GetMinutes(1, PTA_Rubbish) > 0);
	AssertTrue(pWorld->GetMinutes(0, PTA_Laundry) > 0);
	AssertInt(0, pWorld->GetMinutes(2, PTA_Shop) + pWorld->GetMinutes(2, PTA_Rubbish) + pWorld->GetMinutes(2, PTA_Escort));

	//The family stays where it is, 4 couldn't pay and 5 saved.
	psHousehold = pWorld->GetHouseholdOf(0);
	AssertInt(0, psHousehold->uiDwelling);
	AssertInt(0, psHousehold->uiWeeksOwed);
	psHousehold = pWorld->GetHouseholdOf(4);
	AssertInt(1, psHousehold->uiMoves);
	AssertInt(1, pWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRung);
	psHousehold = pWorld->GetHouseholdOf(5);
	AssertTrue(psHousehold->uiMoves >= 1);
	AssertTrue(pWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRung >= 1);
	AssertInt(psHousehold->uiDwelling, pWorld->GetCreature(5)->uiHome);
	ORoot()->RemoveAll();

	pWorld = MakePersonTestWorld(3);
	for (uiDay = 0; uiDay < TEST_AGAIN_DAYS; uiDay++)
	{
		pWorld->Pass(MINUTES_IN_DAY);
	}
	AssertTrue(uiDiary == pWorld->muiDiary);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// They dress for where they're going, and a post has its own hours.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonDress(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetPerson(0)->uiDress = PDR_Home;
	pWorld->GetPerson(0)->uiScales = 0;
	pWorld->GetCreature(0)->uiUnwell = 0;
	pWorld->SetTime(1, 7 * 60 + 50);
	AssertTrue(pWorld->GetWork()->IsDue(0, 60));
	AssertFalse(pWorld->GetWork()->IsDue(0, 0));
	sWant.Init();
	pWorld->FindWant(0, &sWant);
	AssertInt(PTA_DressForPost, sWant.uiTask);
	AssertInt(BL_Duty, sWant.sReason.uiLevel);
	AssertInt(PDU_Work, sWant.sReason.uiWhat);
	AssertTrue(pWorld->DressFor(0, PDR_Work));
	AssertInt(1, pWorld->CountDirty(0));
	sWant.Init();
	pWorld->FindWant(0, &sWant);
	AssertInt(PTA_Work, sWant.uiTask);

	//Not when they're ill, and not at the weekend.
	pWorld->GetCreature(0)->uiUnwell = 1;
	sWant.Init();
	pWorld->FindWant(0, &sWant);
	AssertTrue((sWant.uiTask != PTA_Work) && (sWant.uiTask != PTA_DressForPost));
	pWorld->GetCreature(0)->uiUnwell = 0;
	pWorld->SetTime(5, 9 * 60);
	AssertFalse(pWorld->GetWork()->IsDue(0, 0));

	//An offer can be for one of a household only.
	pWorld->GetOffers()->Get(0)->uiRole = 2;
	AssertTrue(pWorld->MayTake(1, 0));
	AssertFalse(pWorld->MayTake(0, 0));
	pWorld->GetOffers()->Get(0)->uiRole = 0;
	AssertTrue(pWorld->MayTake(0, 0));

	//A post is one person's at a time.
	ui = pWorld->GetPerson(5)->uiPost;
	pWorld->GetWork()->Give(5, BEHAVIOUR_NONE);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetWork()->Get(ui)->uiWho);
	pWorld->GetWork()->Give(4, ui);
	AssertInt(4, pWorld->GetWork()->Get(ui)->uiWho);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(5)->uiPost);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What a meal costs counts for more with the poor and the thrifty.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonMoney(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiMachine;
	int						iLiking;

	pWorld = MakePersonTestWorld(3);
	uiMachine = pWorld->GetOffers()->GetFirst(TEST_DWELLINGS);
	pWorld->GetPerson(4)->uiScales = 0;
	iLiking = pWorld->GetLiking(4, uiMachine);
	AssertTrue(iLiking < 0);
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Thrifty, SS_First);
	AssertTrue(pWorld->GetLiking(4, uiMachine) < iLiking);
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Thrifty, SS_Second);
	AssertTrue(pWorld->GetLiking(4, uiMachine) > iLiking);
	pWorld->GetHouseholdOf(4)->iMoney = 3;
	AssertTrue(pWorld->GetLiking(4, uiMachine) < -500);

	//A friend lends the rent, and likes them less each week that it isn't given back.
	pWorld->GetTies()->Add(4, 0, PTI_Friend, 40, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(0, 4, PTI_Friend, 40, CTR_TimeTogether, 0);
	pWorld->GetHouseholdOf(0)->iMoney = 2000;
	pWorld->GetHouseholdOf(4)->uiWeeksOwed = 1;
	pWorld->SetTime(6, MINUTES_IN_DAY - 1);
	pWorld->NextMinute();
	AssertInt(1600 - (1600 - 400 * PLENTY_RENTS - PLENTY_MONEY) / PLENTY_PART, pWorld->GetHouseholdOf(0)->iMoney);		//Rent, and then some of what's over.
	pWorld->NextMinute();
	AssertInt(1300, pWorld->GetHouseholdOf(0)->iMoney);
	AssertInt(3 + pWorld->GetHomes()->GetFoodMoney(pWorld->GetPerson(4)->uiHousehold), pWorld->GetHouseholdOf(4)->iMoney);
	AssertInt(1, pWorld->GetHouseholdOf(4)->uiWeeksOwed);
	AssertInt(PTI_Owes, pWorld->GetTies()->Find(4, 0)->uiKind);
	AssertInt(PTI_IsOwed, pWorld->GetTies()->Find(0, 4)->uiKind);
	pWorld->SetTime(14, 0);
	pWorld->NextMinute();
	AssertInt(32, pWorld->GetTies()->GetFeeling(0, 4));
	pWorld->GetHouseholdOf(4)->iMoney = 1000;
	pWorld->SetTime(21, 0);
	pWorld->NextMinute();
	AssertInt(PTI_Friend, pWorld->GetTies()->Find(4, 0)->uiKind);
	AssertInt(PTI_Friend, pWorld->GetTies()->Find(0, 4)->uiKind);
	AssertInt(42, pWorld->GetTies()->GetFeeling(0, 4));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who comes in late, stays away too long or leaves early too often is out of work.
//
//////////////////////////////////////////////////////////////////////////
//
// Nothing's lent by a friend who's leaving for good, nor paid back to them, and nobody moves in with them.  Neither the police nor anybody else
// has anything to do with them any more, and whoever has their number later isn't who's grieved for.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonLeaving(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiHousehold;
	uint16					uiLeft;

	pWorld = MakePersonTestWorld(3);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	pWorld->GetTies()->Add(4, 5, PTI_Friend, 40, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(5, 4, PTI_Friend, 40, CTR_TimeTogether, 0);
	pWorld->GetCouples()->AddMove(4, 5, BEHAVIOUR_NONE);
	AssertInt(pWorld->GetHouseholdOf(5)->uiDwelling, pWorld->GetCouples()->GetMoveTo(4));
	pWorld->GetCrimes()->AddRecord(5, CK_Theft);
	AssertTrue(pWorld->GetCases()->Add(5, 0, CK_Theft, true));
	pWorld->GetInquiries()->Add(5, 0, BEHAVIOUR_NONE);
	pWorld->GetGrief()->Add(4, 5, BEHAVIOUR_NONE, SO_Friend);
	pWorld->GetGrief()->Add(5, 4, BEHAVIOUR_NONE, SO_Friend);
	pWorld->GetEstate()->GoForGood(5);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(5)->uiHousehold);
	AssertNull(pWorld->GetCrimes()->FindRecord(5));
	AssertInt(0, pWorld->GetCases()->Num());
	AssertInt(0, (int)pWorld->GetInquiries()->Num());
	AssertInt(CTI_None, pWorld->GetTies()->Get(5, 0)->uiKind);
	AssertInt(1, (int)pWorld->GetGrief()->Num());
	AssertInt(5, pWorld->GetGrief()->Get(0)->uiFor);
	pWorld->BeNew(5);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetGrief()->Get(0)->uiFor);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetCouples()->GetMoveTo(4));
	AssertFalse(pWorld->GetHomes()->Borrow(uiHousehold));

	pWorld->GetTies()->Find(4, 5)->uiKind = PTI_Owes;
	pWorld->GetHouseholdOf(4)->iMoney = 5000;
	pWorld->GetHomes()->Repay(uiHousehold);
	AssertInt(5000, pWorld->GetHouseholdOf(4)->iMoney);
	AssertInt(PTI_Owes, pWorld->GetTies()->Find(4, 5)->uiKind);

	uiLeft = pWorld->GetHouseholdOf(4)->uiDwelling;		//They live alone.
	AssertInt(0, (int32)pWorld->muiLeft);
	pWorld->GetEstate()->Forget(4);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(uiLeft)->uiHousehold);
	AssertInt(1 << uiLeft, (int32)pWorld->muiLeft);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// No more is paid for than there's room for at home, and whoever has no money gets a few meals for nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonShopping(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	CItemStore*				pcItems;
	uint32					uiLarder;
	uint32					uiBag;

	pWorld = MakePersonTestWorld(3);
	pcItems = pWorld->GetItems();
	uiLarder = pWorld->GetHouseholdOf(4)->uiLarder;
	while (pcItems->GetFirstHeld(uiLarder) != ITEM_NONE)
	{
		pcItems->Remove(pcItems->GetFirstHeld(uiLarder));
	}
	AssertInt(LARDER_ROOM, pcItems->GetRoomLeft(uiLarder));
	pWorld->GetHouseholdOf(4)->iMoney = 0;
	AssertTrue(pWorld->Buy(4));
	uiBag = pcItems->FindCarried(4, PIT_Bag);
	AssertInt(MEALS_FOR_NOTHING, pcItems->GetState(uiBag));
	pcItems->Remove(uiBag);

	pWorld->GetHouseholdOf(4)->iMoney = 1000;
	while (pcItems->GetRoomLeft(uiLarder) > 2)
	{
		pcItems->AddHeld(PIT_Food, FOOD_RAW, uiLarder);
	}
	AssertTrue(pWorld->Buy(4));
	uiBag = pcItems->FindCarried(4, PIT_Bag);
	AssertInt(2, pcItems->GetState(uiBag));
	AssertInt(1000 - 2 * PRICE_OF_MEAL, pWorld->GetHouseholdOf(4)->iMoney);
	pcItems->Remove(uiBag);
	pcItems->AddHeld(PIT_Food, FOOD_RAW, uiLarder);
	pcItems->AddHeld(PIT_Food, FOOD_RAW, uiLarder);
	AssertFalse(pWorld->Buy(4));
	AssertInt(1000 - 2 * PRICE_OF_MEAL, pWorld->GetHouseholdOf(4)->iMoney);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
static void TestPersonMarks(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	STaskStep				sStep;
	int32					iMoney;
	uint16					uiPost;

	pWorld = MakePersonTestWorld(3);
	memset(&sStep, 0, sizeof(STaskStep));
	sStep.uiAct = PAC_ClockOn;
	uiPost = pWorld->GetPerson(5)->uiPost;
	iMoney = pWorld->GetHouseholdOf(5)->iMoney;

	//The first day's as it comes, and a wage is for a day however often they come in.
	pWorld->SetTime(0, 11 * 60);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(iMoney + 90, pWorld->GetHouseholdOf(5)->iMoney);
	AssertInt(0, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->SetTime(0, 11 * 60 + 30);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(iMoney + 90, pWorld->GetHouseholdOf(5)->iMoney);
	pWorld->GetPerson(5)->uiAtPost = (uint16)(pWorld->GetNow() + 6 * 60);

	//In time, late, and away for more than three hours and a third.
	pWorld->SetTime(1, 8 * 60 + 20);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(iMoney + 180, pWorld->GetHouseholdOf(5)->iMoney);
	AssertInt(0, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->GetPerson(5)->uiAtPost = (uint16)(pWorld->GetNow() + 9 * 60);
	pWorld->SetTime(2, 9 * 60 + 25);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(1, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->SetTime(2, 11 * 60 + 25);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(1, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->SetTime(2, 15 * 60);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(2, pWorld->GetWork()->Get(uiPost)->uiMarks);
	AssertInt(iMoney + 270, pWorld->GetHouseholdOf(5)->iMoney);

	//Gone since three the day before, and then late once too often.
	pWorld->SetTime(3, 8 * 60 + 30);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(3, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->GetPerson(5)->uiAtPost = (uint16)(pWorld->GetNow() + 9 * 60);
	pWorld->SetTime(4, 10 * 60);
	AssertFalse(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(5)->uiPost);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetWork()->Get(uiPost)->uiWho);
	AssertInt(iMoney + 360, pWorld->GetHouseholdOf(5)->iMoney);
	AssertFalse(pWorld->DoAct(5, &sStep, ITEM_NONE));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// They get up in time for the way there, don't go far from their work or for long before it, and one who's been ill hasn't
// been away.  A mark's forgotten after some days, and where there's nowhere to ask for work it's heard of.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonWorkTimes(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	STaskStep				sStep;
	uint32					uiFar;
	uint32					uiNear;
	uint32					uiFarthest;
	uint32					uiBed;
	uint16					uiPost;
	uint16					uiNearer;
	uint16					uiDay;

	pWorld = MakePersonTestWorld(3);
	uiPost = pWorld->GetPerson(5)->uiPost;
	pWorld->GetPerson(5)->uiScales = 0;
	pWorld->GetCreature(4)->iHours = 0;
	pWorld->GetWork()->Get(uiPost)->sPlace.Init(200, 0);
	uiNear = pWorld->AddOffer(PTA_EatOut, TEST_STREET, 190, CN_Hunger, 160);
	uiFar = pWorld->AddOffer(PTA_EatOut, TEST_STREET, 140, CN_Hunger, 160);
	uiFarthest = pWorld->AddOffer(PTA_EatOut, TEST_STREET, 20, CN_Hunger, 160);
	uiBed = pWorld->AddOffer(PTA_GoToBed, TEST_STREET, 199, CN_Tiredness, 240);

	//It's nearly three hours from where they live, so they go to bed sooner than others do.
	pWorld->GetCreature(5)->iHours = 0;
	pWorld->SetTime(0, 18 * 60);
	AssertFalse(pWorld->IsNight(5));
	pWorld->SetTime(0, 22 * 60 + 30);
	AssertTrue(pWorld->IsNight(5));
	AssertFalse(pWorld->IsNight(4));
	pWorld->SetTime(1, 3 * 60);
	AssertFalse(pWorld->GetWork()->IsTimeToRise(5));
	pWorld->SetTime(1, 5 * 60);
	AssertTrue(pWorld->GetWork()->IsTimeToRise(5));
	pWorld->GetCreature(5)->uiUnwell = 1;
	AssertFalse(pWorld->GetWork()->IsTimeToRise(5));
	pWorld->GetCreature(5)->uiUnwell = 0;

	//They're dressed before they set off, and that's counted.
	pWorld->GetPerson(5)->uiDress = pWorld->GetWork()->Get(uiPost)->uiDress;
	AssertInt(0, pWorld->GetWork()->GetToBeReady(5));
	pWorld->GetPerson(5)->uiDress = PDR_Home;
	AssertTrue(pWorld->GetWork()->GetToBeReady(5) > 0);

	//At work there's time for what's near, and for the rest only by those who've no choice.  Nobody goes to bed, or so far for a meal that
	//they'd lose their work by it.
	pWorld->SetPlace(5, pWorld->GetWork()->Get(uiPost)->sPlace);
	pWorld->SetTime(1, 10 * 60);
	pWorld->GetCreature(5)->auiLevels[CN_Hunger] = 100;
	AssertTrue(pWorld->GetWork()->HasTimeFor(5, uiNear));
	AssertFalse(pWorld->GetWork()->HasTimeFor(5, uiFar));
	AssertFalse(pWorld->GetWork()->HasTimeFor(5, uiBed));
	pWorld->GetCreature(5)->auiLevels[CN_Hunger] = 10;
	AssertTrue(pWorld->GetWork()->HasTimeFor(5, uiFar));
	AssertFalse(pWorld->GetWork()->HasTimeFor(5, uiFarthest));
	pWorld->GetCreature(5)->auiLevels[CN_Hunger] = 100;
	pWorld->SetTime(1, 23 * 60);
	AssertTrue(pWorld->GetWork()->HasTimeFor(5, uiFar));
	AssertTrue(pWorld->GetWork()->HasTimeFor(5, uiBed));

	//Not a mark for whoever comes in as much as an hour early, nor for two days ill.
	memset(&sStep, 0, sizeof(STaskStep));
	sStep.uiAct = PAC_ClockOn;
	pWorld->GetWork()->Get(uiPost)->uiMarks = 0;
	pWorld->SetTime(2, 7 * 60 + 35);
	pWorld->GetPerson(5)->uiAtPost = (uint16)(pWorld->GetNow() - 14 * 60);
	AssertTrue(pWorld->DoAct(5, &sStep, ITEM_NONE));
	AssertInt(0, pWorld->GetWork()->Get(uiPost)->uiMarks);
	pWorld->GetCreature(5)->uiUnwell = 1;
	pWorld->SetTime(4, 10 * 60);
	pWorld->Pass(2);
	AssertTrue((uint16)(pWorld->GetNow() - pWorld->GetPerson(5)->uiAtPost) <= 1);
	pWorld->GetCreature(5)->uiUnwell = 0;

	//Three days in three, whoever they are.
	pWorld->GetWork()->Get(uiPost)->uiMarks = 3;
	for (uiDay = 5; uiDay < 8; uiDay++)
	{
		pWorld->SetTime(uiDay, 10 * 60);
		pWorld->GetPerson(5)->uiAtPost = pWorld->GetNow();
		pWorld->GetWork()->PassDay(5);
	}
	AssertInt(2, pWorld->GetWork()->Get(uiPost)->uiMarks);

	//They change to one that's nearer if it pays about as well, and not from near by or from one that's above others.
	uiNearer = pWorld->GetWork()->Add(pWorld->GetCreature(5)->sHome, &pWorld->GetWork()->Get(uiPost)->sHours, (uint16)(pWorld->GetWork()->Get(uiPost)->uiWage / 2), PDR_Work, 0);
	pWorld->GetWork()->LookNearer(5);
	AssertInt(uiPost, pWorld->GetPerson(5)->uiPost);
	pWorld->GetWork()->Get(uiNearer)->uiWage = pWorld->GetWork()->Get(uiPost)->uiWage;
	pWorld->GetWork()->Get(uiPost)->uiRank = 1;
	pWorld->GetWork()->LookNearer(5);
	AssertInt(uiPost, pWorld->GetPerson(5)->uiPost);
	pWorld->GetWork()->Get(uiPost)->uiRank = 0;
	pWorld->GetWork()->LookNearer(5);
	AssertInt(uiNearer, pWorld->GetPerson(5)->uiPost);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetWork()->Get(uiPost)->uiWho);
	pWorld->GetWork()->Give(5, uiPost);
	pWorld->GetWork()->Get(uiNearer)->uiWage = 0;

	//4 has no work and there's an empty post along the street.
	pWorld->GetWork()->Get(uiPost)->sPlace.Init(TEST_WORK_ALONG, 0);
	pWorld->GetWork()->Lose(5);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(4)->uiPost);
	pWorld->GetPerson(4)->uiAtPost = (uint16)(pWorld->GetNow() - 5 * MINUTES_IN_DAY);
	pWorld->GetWork()->PassDay(4);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(4)->uiPost);
	pWorld->mbOfficeNear = false;
	pWorld->GetWork()->PassDay(4);
	AssertInt(uiPost, pWorld->GetPerson(4)->uiPost);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// How long they ate what they'd brought in a day at work that they came to hungry.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetLunchMinutes(bool bNear, int32 iMoney, uint16* puiMoney)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiMinutes;

	pWorld = MakePersonTestWorld(3);
	pWorld->mbServed = false;	//There's no canteen.
	pWorld->GetWork()->Get(pWorld->GetPerson(5)->uiPost)->sPlace.Init(200, 0);
	if (bNear)
	{
		pWorld->AddOffer(PTA_EatOut, TEST_STREET, 198, CN_Hunger, 160);
	}
	pWorld->SetPlace(5, pWorld->GetWork()->Get(pWorld->GetPerson(5)->uiPost)->sPlace);
	pWorld->SetTime(0, 10 * 60);
	pWorld->Pass(10);			//They're done with what they were at before.
	pWorld->GetCreature(5)->auiLevels[CN_Hunger] = LUNCH_HUNGRY - 30;
	pWorld->GetHouseholdOf(5)->iMoney = iMoney;
	pWorld->Pass(6 * 60);
	uiMinutes = pWorld->GetMinutes(5, PTA_EatLunch);
	*puiMoney = (uint16)pWorld->GetHouseholdOf(5)->iMoney;
	ORoot()->RemoveAll();
	return uiMinutes;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has nowhere to eat near their work brings a meal with them, if they can pay for it.  It's eaten there, once.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonLunch(void)
{
	uint16	uiMinutes;
	uint16	uiMoney;

	uiMinutes = GetLunchMinutes(false, 500, &uiMoney);
	AssertTrue((uiMinutes >= 5) && (uiMinutes <= 8));
	AssertInt(500 - PRICE_OF_MEAL, uiMoney);
	AssertInt(0, GetLunchMinutes(false, PRICE_OF_MEAL - 1, &uiMoney));
	AssertInt(PRICE_OF_MEAL - 1, uiMoney);
	AssertInt(0, GetLunchMinutes(true, 500, &uiMoney));
}


//////////////////////////////////////////////////////////////////////////
//
// One who goes leaves a post for whoever's next below, and only the lowest is left empty.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonRanks(void)
{
	static const STimetableEntry	sHours = { 9 * 60, 17 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>			pWorld;
	SPlace							sPlace;
	uint16							auiPosts[4];
	uint8							ui;

	pWorld = MakePersonTestWorld(3);
	sPlace.Init(TEST_WORK_ALONG, 0);
	for (ui = 0; ui < 4; ui++)
	{
		auiPosts[ui] = pWorld->GetWork()->Add(sPlace, &sHours, (uint16)(50 + ui * 10), PDR_Office, (uint8)(ui / 2 + ui / 3));
		pWorld->GetWork()->Get(auiPosts[ui])->uiWorkplace = 7;
	}
	pWorld->GetWork()->Give(0, auiPosts[0]);
	pWorld->GetWork()->Give(1, auiPosts[1]);
	pWorld->GetWork()->Give(4, auiPosts[2]);
	pWorld->GetWork()->Give(5, auiPosts[3]);
	pWorld->GetPerson(0)->uiScales = SetScaleSide(0, PSC_Driven, SS_Second);
	pWorld->GetPerson(1)->uiScales = SetScaleSide(0, PSC_Driven, SS_First);
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Driven, SS_Second);
	pWorld->GetWork()->Lose(5);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(5)->uiPost);
	AssertInt(auiPosts[3], pWorld->GetPerson(4)->uiPost);
	AssertInt(auiPosts[2], pWorld->GetPerson(1)->uiPost);
	AssertInt(auiPosts[0], pWorld->GetPerson(0)->uiPost);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetWork()->Get(auiPosts[1])->uiWho);

	//What someone's given who asks is the nearest of the lowest there are, and nothing that's too far.
	pWorld->GetWork()->Lose(4);
	AssertInt(auiPosts[3], pWorld->GetPerson(1)->uiPost);
	AssertInt(auiPosts[2], pWorld->GetPerson(0)->uiPost);
	pWorld->GetWork()->Get(auiPosts[1])->sPlace.Init(TEST_WORK_ALONG - 10, 0);
	AssertInt(auiPosts[1], pWorld->GetWork()->Find(4));
	pWorld->GetWork()->Give(4, auiPosts[1]);
	pWorld->GetWork()->Get(pWorld->GetWork()->Add(sPlace, &sHours, 200, PDR_Office, 1))->sPlace.Init(TEST_WORK_ALONG - 20, 0);
	pWorld->GetWork()->Get(auiPosts[0])->sPlace.Init(TEST_WORK_ALONG - 5, 0);
	AssertInt(auiPosts[0], pWorld->GetWork()->Find(5));
	pWorld->GetWork()->Get(auiPosts[0])->sPlace.Init(1000, 0);
	AssertTrue(pWorld->GetWork()->Find(5) != auiPosts[0]);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Two weeks in which one works by day, one by night, and one finds work.  They eat in the middle of it and see to
// themselves there, sleep when they don't work, and keep it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonShifts(void)
{
	static const STimetableEntry	sNight = { 22 * 60, 6 * 60, DAYS_ALL, 0, 0, TIMETABLE_CERTAIN, 5 };
	static const STimetableEntry	sDay = { 8 * 60, 16 * 60 + 30, 0x1f, 0, 0, TIMETABLE_CERTAIN, 5 };
	Ptr<CPersonTestWorld>			pWorld;
	SPlace							sPlace;
	uint16							uiDesk;
	uint16							uiRounds;
	uint16							uiDay;
	uint8							uiWho;

	pWorld = MakePersonTestWorld(3);
	pWorld->mbServed = false;
	pWorld->AddOffer(PTA_EatFromMachine, TEST_STREET, TEST_WORK_ALONG, CN_Hunger, 160);
	pWorld->AddOffer(PTA_Toilet, TEST_STREET, TEST_WORK_ALONG, CN_Toilet, 255);
	pWorld->AddOffer(PTA_Toilet, TEST_STREET, TEST_WORK_ALONG, CN_Toilet, 255);
	pWorld->muiOffice = pWorld->AddOffer(PTA_FindWork, TEST_STREET, TEST_SHOP_ALONG, NEED_NONE, 0);
	pWorld->GetOffers()->Get(pWorld->muiOffice)->uiQueueMost = 4;
	sPlace.Init(TEST_WORK_ALONG - 1, 0);
	uiDesk = pWorld->GetWork()->Add(sPlace, &sDay, 100, PDR_Office, 0);
	pWorld->GetWork()->Get(uiDesk)->uiTask = PTA_WorkAtDesk;
	sPlace.Init(TEST_WORK_ALONG, 0);
	uiRounds = pWorld->GetWork()->Add(sPlace, &sNight, 100, PDR_Work, 1);
	pWorld->GetWork()->Get(uiRounds)->uiTask = PTA_Rounds;
	pWorld->GetWork()->Give(5, uiRounds);
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		pWorld->GetPerson(uiWho)->uiScales = 0;
	}
	AssertTrue(pWorld->GetCreature(5)->iHours > 30);
	for (uiDay = 0; uiDay < 14; uiDay++)
	{
		pWorld->Pass(MINUTES_IN_DAY);
	}

	//Nobody has lost their post, and all have been there most days for most of the time.
	AssertInt(uiRounds, pWorld->GetPerson(5)->uiPost);
	AssertTrue(pWorld->GetWork()->Get(uiRounds)->uiMarks < POST_MARKS_MOST);
	AssertTrue(pWorld->GetMinutes(5, PTA_Rounds) > 9 * 6 * 60);
	AssertTrue(pWorld->GetMinutes(5, PTA_GoToBed) > 14 * 5 * 60);
	AssertTrue(pWorld->GetMinutes(0, PTA_Work) > 7 * 6 * 60);
	AssertTrue(pWorld->GetPerson(0)->uiPost != BEHAVIOUR_NONE);
	AssertTrue((pWorld->GetWork()->Get(pWorld->GetPerson(0)->uiPost)->uiMarks < 2) || (pWorld->GetWork()->Get(pWorld->GetPerson(0)->uiPost)->uiMarks == POST_MARKS_NEW));
	AssertInt(0, pWorld->GetMinutes(0, PTA_WorkAtDesk));
	AssertTrue(pWorld->GetMinutes(0, PTA_EatFromMachine) > 7 * 8);
	AssertTrue(pWorld->GetPerson(4)->uiPost != BEHAVIOUR_NONE);
	AssertTrue(pWorld->GetMinutes(4, PTA_FindWork) >= 8);
	AssertTrue(pWorld->GetMinutes(4, PTA_WorkAtDesk) + pWorld->GetMinutes(4, PTA_Work) > 5 * 6 * 60);
	AssertInt(0, pWorld->GetMinutes(2, PTA_FindWork));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What people do in a town's shops: a drink with somebody, cards, a bath, a medic when they're ill.
//
//////////////////////////////////////////////////////////////////////////
//
// Over some days a gambler plays all there is to play for money, and only what they know of.  A game's played to its end, and its stake's lost or
// won twice over.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonGambles(void)
{
	static const uint16		auiGames[] = {PTA_PlayCards, PTA_PlayRoulette, PTA_PlayBandit, PTA_PlayPool, PTA_PlayPinball};
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint32					auiOffers[5];
	int32					aiWanted[5];
	int32					iMoney;
	int32					iCosts;
	uint16					uiDay;
	size					ui;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetPerson(4)->uiHabits = HABIT_GAMBLES;
	pWorld->GetPerson(4)->uiDress = PDR_Street;
	pWorld->GetHouseholdOf(4)->iMoney = 300;
	auiOffers[0] = pWorld->AddOffer(PTA_PlayCards, TEST_STREET, 48, CN_Fun, 100);
	for (uiDay = 2; uiDay < 40; uiDay++)
	{
		pWorld->SetTime(uiDay, 19 * 60);
		sWant.Init();
		pWorld->FindHabit(4, &sWant);
		AssertTrue((sWant.uiTask == PTA_PlayCards) || (sWant.uiTask == BEHAVIOUR_NONE));
	}
	for (ui = 1; ui < 5; ui++)
	{
		auiOffers[ui] = pWorld->AddOffer(auiGames[ui], TEST_STREET, 48, CN_Fun, 100);
	}
	memset(aiWanted, 0, sizeof(aiWanted));
	for (uiDay = 2; uiDay < 80; uiDay++)
	{
		pWorld->SetTime(uiDay, 19 * 60);
		sWant.Init();
		pWorld->FindHabit(4, &sWant);
		for (ui = 0; ui < 5; ui++)
		{
			aiWanted[ui] += (sWant.uiTask == auiGames[ui]) ? 1 : 0;
		}
	}
	AssertTrue(aiWanted[0] > aiWanted[1]);
	AssertTrue(aiWanted[1] > 2);
	AssertTrue(aiWanted[2] > 2);
	AssertInt(0, aiWanted[3]);		//They don't drink.

	for (ui = 1; ui < 5; ui++)
	{
		pWorld->GetPerson(4)->uiHabits = HABIT_GAMBLES;
		iMoney = pWorld->GetHouseholdOf(4)->iMoney;
		iCosts = (ui < 3) ? TEST_TREAT_PRICE : 0;
		AssertTrue(BeginTask(&pWorld, 4, auiGames[ui], auiOffers[ui]));
		AssertTrue(PassUntilDone(&pWorld, 4, 200));
		AssertTrue((pWorld->GetHouseholdOf(4)->iMoney == iMoney - iCosts) || (pWorld->GetHouseholdOf(4)->iMoney == iMoney + iCosts));
		AssertInt((ui < 3) ? HABIT_GAMBLED : 0, pWorld->GetPerson(4)->uiHabits & HABIT_GAMBLED);
	}

	//Pool's for whoever drinks, at some hour of some days.
	pWorld->GetPerson(4)->uiHabits = HABIT_DRINKS | HABIT_DRANK;
	for (ui = 0; ui < 40 * 24; ui++)
	{
		pWorld->SetTime((uint16)(2 + ui / 24), (uint16)(ui % 24 * 60));
		sWant.Init();
		pWorld->FindHabit(4, &sWant);
		aiWanted[3] += (sWant.uiTask == PTA_PlayPool) ? 1 : 0;
	}
	AssertTrue((aiWanted[3] > 3) && (aiWanted[3] < 30));
	AssertFalse(pWorld->MayTake(2, auiOffers[2]));		//A child.
	AssertFalse(pWorld->MayTake(2, auiOffers[4]));
}


//////////////////////////////////////////////////////////////////////////
static void TestPersonOutings(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint32					uiBar;
	uint32					uiCards;
	uint32					uiBath;
	uint32					uiMedic;
	uint32					uiPharmacy;
	uint32					uiCorner;
	uint32					uiOther;
	int32					iMoney;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	uiBar = pWorld->AddOffer(PTA_Drink, TEST_STREET, 48, CN_Company, 100);
	uiCards = pWorld->AddOffer(PTA_PlayCards, TEST_STREET, 48, CN_Fun, 100);
	uiBath = pWorld->AddOffer(PTA_BatheOut, TEST_STREET, 47, CN_Dirt, 255);
	uiMedic = pWorld->AddOffer(PTA_SeeMedic, TEST_STREET, 46, NEED_NONE, 0);
	uiPharmacy = pWorld->AddOffer(PTA_BuyMedicine, TEST_STREET, 46, NEED_NONE, 0);
	uiCorner = pWorld->AddOffer(PTA_HangAbout, TEST_STREET, 44, CN_Company, 60);

	//By how old they are.
	AssertTrue(pWorld->MayTake(0, uiBar));
	AssertFalse(pWorld->MayTake(2, uiBar));
	AssertFalse(pWorld->MayTake(3, uiMedic));
	AssertFalse(pWorld->MayTake(0, uiCorner));
	pWorld->GetCreature(2)->uiAge = CAG_Teen;
	AssertTrue(pWorld->MayTake(2, uiCorner));
	AssertFalse(pWorld->MayTake(2, uiBath));
	AssertTrue(pWorld->MayTake(2, uiMedic));
	pWorld->GetCreature(2)->uiAge = CAG_Child;

	//Somebody who drinks wants one once a day, if there's time and money for it.
	pWorld->SetTime(5, 19 * 60);
	pWorld->GetPerson(4)->uiHabits = HABIT_DRINKS;
	pWorld->GetPerson(4)->uiDress = PDR_Street;
	pWorld->GetHouseholdOf(4)->iMoney = 300;
	sWant.Init();
	pWorld->FindHabit(4, &sWant);
	AssertInt(PTA_Drink, sWant.uiTask);
	AssertInt((int)uiBar, (int)sWant.uiOffer);
	pWorld->GetHouseholdOf(4)->iMoney = TEST_TREAT_PRICE - 1;
	sWant.Init();
	pWorld->FindHabit(4, &sWant);
	AssertTrue(sWant.uiTask != PTA_Drink);
	pWorld->GetHouseholdOf(4)->iMoney = 300;
	pWorld->SetTime(5, 3 * 60);
	sWant.Init();
	pWorld->FindHabit(4, &sWant);
	AssertTrue(sWant.uiTask != PTA_Drink);

	//They drink it, it's paid for, and the glass is gone.
	pWorld->SetTime(5, 19 * 60);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Drink, uiBar));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(300 - TEST_TREAT_PRICE, pWorld->GetHouseholdOf(4)->iMoney);
	AssertInt(HABIT_DRINKS | HABIT_DRANK, pWorld->GetPerson(4)->uiHabits);
	sWant.Init();
	pWorld->FindHabit(4, &sWant);
	AssertTrue(sWant.uiTask != PTA_Drink);
	AssertInt((int)ITEM_NONE, (int)pWorld->GetItems()->GetFirstCarried(4));

	//Two at the same table know each other from then on.
	uiOther = pWorld->AddOffer(PTA_PlayCards, TEST_STREET, 48, CN_Fun, 100);
	pWorld->SetPlace(4, pWorld->GetOffers()->Get(uiCards)->sPlace);
	pWorld->SetPlace(5, pWorld->GetOffers()->Get(uiCards)->sPlace);
	pWorld->GetTies()->Remove(4, 5);
	pWorld->GetTies()->Remove(5, 4);
	AssertTrue(BeginTask(&pWorld, 4, PTA_PlayCards, uiCards));
	AssertTrue(BeginTask(&pWorld, 5, PTA_PlayCards, uiOther));
	for (ui = 0; ui < 200; ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(4);
		pWorld->GetSteps()->TakeTurn(5);
	}
	AssertNotNull(pWorld->GetTies()->Find(4, 5));
	AssertNotNull(pWorld->GetTies()->Find(5, 4));

	//The stake's lost, or it's won twice over.
	iMoney = pWorld->GetHouseholdOf(4)->iMoney;
	AssertTrue(BeginTask(&pWorld, 4, PTA_PlayCards, uiCards));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertTrue((pWorld->GetHouseholdOf(4)->iMoney == iMoney - TEST_TREAT_PRICE) || (pWorld->GetHouseholdOf(4)->iMoney == iMoney + TEST_TREAT_PRICE));
	AssertInt(HABIT_GAMBLED, pWorld->GetPerson(4)->uiHabits & HABIT_GAMBLED);

	//Out of the bath they're clean and dressed to go.
	pWorld->GetCreature(4)->auiLevels[CN_Dirt] = 20;
	AssertTrue(BeginTask(&pWorld, 4, PTA_BatheOut, uiBath));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(PDR_Street, pWorld->GetPerson(4)->uiDress);
	AssertTrue(pWorld->GetCreature(4)->auiLevels[CN_Dirt] > 200);

	//Whoever's ill sees a medic, or has something for it if they can't pay one.
	pWorld->SetTime(5, 14 * 60);
	pWorld->GetCreature(4)->uiUnwell = 3;
	pWorld->GetHouseholdOf(4)->iMoney = 300;
	sWant.Init();
	pWorld->FindCare(4, &sWant);
	AssertInt(PTA_SeeMedic, sWant.uiTask);
	AssertInt(PDU_Unwell, sWant.sReason.uiWhat);
	pWorld->GetHouseholdOf(4)->iMoney = 1;
	sWant.Init();
	pWorld->FindCare(4, &sWant);
	AssertInt(PTA_BuyMedicine, sWant.uiTask);
	AssertTrue(BeginTask(&pWorld, 4, PTA_BuyMedicine, uiPharmacy));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(1, pWorld->GetCreature(4)->uiUnwell);
	pWorld->GetHouseholdOf(4)->iMoney = 300;
	AssertTrue(BeginTask(&pWorld, 4, PTA_SeeMedic, uiMedic));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(0, pWorld->GetCreature(4)->uiUnwell);
	AssertInt(300 - TEST_MEDIC_PRICE, pWorld->GetHouseholdOf(4)->iMoney);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who prays does it every third day.  Whoever's very ill lies in a hospital's bed until they're well, if there's one.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonWards(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint32					uiShrine;
	uint32					uiBed;
	uint32					uiMedic;
	uint16					uiDay;
	int32					iDays;

	pWorld = MakePersonTestWorld(3);
	uiShrine = pWorld->AddOffer(PTA_Pray, TEST_STREET, 48, CN_Fun, 40);
	uiBed = pWorld->AddOffer(PTA_LieInWard, TEST_STREET, 46, NEED_NONE, 0);
	uiMedic = pWorld->AddOffer(PTA_SeeMedic, TEST_STREET, 46, NEED_NONE, 0);

	pWorld->GetPerson(4)->uiHabits = HABIT_PRAYS;
	pWorld->GetPerson(4)->uiDress = PDR_Street;
	iDays = 0;
	uiDay = 0;
	for (uiDay = 5; uiDay < 11; uiDay++)
	{
		pWorld->SetTime(uiDay, 15 * 60);
		sWant.Init();
		pWorld->FindHabit(4, &sWant);
		iDays += (sWant.uiTask == PTA_Pray) ? 1 : 0;
	}
	AssertInt(2, iDays);
	pWorld->SetTime(5, 15 * 60);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Pray, uiShrine));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(HABIT_PRAYS | HABIT_PRAYED, pWorld->GetPerson(4)->uiHabits);
	sWant.Init();
	pWorld->FindHabit(4, &sWant);
	AssertTrue(sWant.uiTask != PTA_Pray);

	pWorld->GetHouseholdOf(4)->iMoney = 300;
	pWorld->GetCreature(4)->uiUnwell = WARD_UNWELL - 1;
	sWant.Init();
	pWorld->FindCare(4, &sWant);
	AssertInt(PTA_SeeMedic, sWant.uiTask);
	AssertInt((int)uiMedic, (int)sWant.uiOffer);
	pWorld->GetCreature(4)->uiUnwell = WARD_UNWELL;
	sWant.Init();
	pWorld->FindCare(4, &sWant);
	AssertInt(PTA_LieInWard, sWant.uiTask);
	AssertTrue(BeginTask(&pWorld, 4, PTA_LieInWard, uiBed));
	AssertFalse(PassUntilDone(&pWorld, 4, 200));
	AssertInt(PDR_Bed, pWorld->GetPerson(4)->uiDress);
	AssertTrue(PassUntilDone(&pWorld, 4, 300));
	AssertInt(PDR_Street, pWorld->GetPerson(4)->uiDress);
	AssertInt(0, pWorld->GetCreature(4)->uiUnwell);
	AssertInt(300 - TEST_MEDIC_PRICE, pWorld->GetHouseholdOf(4)->iMoney);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A baby whose parents both work is carried to a nursery in the morning, seen to there, and carried home again.  It stays at home
// when one of them is there, as whoever's ill is.
//
//////////////////////////////////////////////////////////////////////////
static bool TestNurseryDay(uint16 uiSeed)
{
	static const STimetableEntry	sWork = { 9 * 60, 17 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 0 };
	static const STimetableEntry	sHours = { 8 * 60 + 15, 17 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sCot;
	uint16					uiMinute;
	uint16					uiWho;
	int32					iThere;
	int32					iHeld;
	int32					iBoth;
	bool					bWell;

	pWorld = MakePersonTestWorld(uiSeed);
	sCot.Init(30, 0);
	pWorld->GetWork()->Give(3, pWorld->GetWork()->Add(sCot, &sHours, 0, PDR_Home, 0));
	pWorld->Pass(MINUTES_IN_DAY);
	AssertInt(0, pWorld->GetMinutes(0, PTA_TakeBaby) + pWorld->GetMinutes(1, PTA_TakeBaby));
	AssertTrue(pWorld->IsHome(3));

	sCot.Init(TEST_WORK_ALONG, 0);
	pWorld->GetWork()->Give(1, pWorld->GetWork()->Add(sCot, &sWork, 90, PDR_Work, 0));
	iThere = 0;
	iHeld = 0;
	iBoth = 0;
	bWell = true;
	for (uiMinute = 0; uiMinute < MINUTES_IN_DAY; uiMinute++)
	{
		pWorld->Pass(1);
		iThere += pWorld->GetWork()->IsAtPost(3) ? 1 : 0;
		for (uiWho = 0; uiWho < 2; uiWho++)
		{
			iHeld += (pWorld->GetHeld(uiWho) == 3) ? 1 : 0;
			bWell = bWell && (pWorld->GetCreature(uiWho)->uiUnwell == 0);
		}
		iBoth += ((pWorld->GetHeld(0) == 3) && (pWorld->GetHeld(1) == 3)) ? 1 : 0;
		AssertTrue(pWorld->GetWork()->IsAtPost(3) || pWorld->IsHome(3));
	}
	AssertInt(0, iBoth);
	AssertTrue(pWorld->IsHome(3));
	if (bWell)
	{
		AssertTrue((iThere > 6 * 60) && (iThere < 11 * 60));
		AssertTrue((iHeld >= 60) && (iHeld < 100));
		AssertTrue(pWorld->GetMinutes(0, PTA_TakeBaby) + pWorld->GetMinutes(1, PTA_TakeBaby) > 0);
		AssertTrue(pWorld->GetMinutes(0, PTA_FetchBaby) + pWorld->GetMinutes(1, PTA_FetchBaby) > 0);
	}
	ORoot()->RemoveAll();
	return bWell;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonNursery(void)
{
	uint16	uiSeed;
	int32	iWell;

	iWell = 0;
	for (uiSeed = 1; uiSeed <= TEST_NURSERY_DAYS; uiSeed++)
	{
		iWell += TestNurseryDay(uiSeed) ? 1 : 0;
	}
	AssertTrue(iWell * 2 > TEST_NURSERY_DAYS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's with a baby while the other works isn't free to work too, unless it has a cot somewhere.
//
//////////////////////////////////////////////////////////////////////////
static void TestNeededAtHome(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiPost;

	pWorld = MakePersonTestWorld(3);
	uiPost = (pWorld->GetPerson(0)->uiPost != BEHAVIOUR_NONE) ? pWorld->GetPerson(0)->uiPost : pWorld->GetPerson(1)->uiPost;
	AssertTrue(uiPost != BEHAVIOUR_NONE);
	pWorld->GetPerson(0)->uiPost = uiPost;
	pWorld->GetPerson(1)->uiPost = BEHAVIOUR_NONE;
	pWorld->GetPerson(3)->uiPost = BEHAVIOUR_NONE;
	AssertTrue(pWorld->GetWork()->IsNeededAtHome(1));

	pWorld->GetPerson(3)->uiPost = uiPost;
	AssertFalse(pWorld->GetWork()->IsNeededAtHome(1));
	pWorld->GetPerson(3)->uiPost = BEHAVIOUR_NONE;
	pWorld->GetPerson(0)->uiPost = BEHAVIOUR_NONE;
	AssertFalse(pWorld->GetWork()->IsNeededAtHome(1));
	AssertFalse(pWorld->GetWork()->IsNeededAtHome(4));		//There's nobody else.
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Where they all are, how they all feel and what they've got.
//
//////////////////////////////////////////////////////////////////////////
static uint16 SumUpPeople(CPersonTestWorld* pcWorld)
{
	uint16	uiSum;
	uint16	ui;
	uint8	uiNeed;

	uiSum = (uint16)pcWorld->GetItems()->NumItems();
	for (ui = 0; ui < TEST_PEOPLE; ui++)
	{
		uiSum = (uint16)(uiSum * 7 + pcWorld->GetPlace(ui).uiLow + (uint16)pcWorld->GetHouseholdOf(ui)->iMoney + pcWorld->GetPerson(ui)->uiDress);
		for (uiNeed = 0; uiNeed < CN_Num; uiNeed++)
		{
			uiSum = (uint16)(uiSum * 7 + pcWorld->GetCreature(ui)->auiLevels[uiNeed]);
		}
	}
	return uiSum;
}


//////////////////////////////////////////////////////////////////////////
//
// 4 picks 0's pocket until it's noticed, and 0 tells the police.
//
//////////////////////////////////////////////////////////////////////////
static void RobAndTell(CPersonTestWorld* pcWorld)
{
	SWant	sWant;
	SCrime	sCrime;
	SPlace	sStreet;
	int32	iTheirs;
	int32	iBoth;
	uint16	ui;

	sStreet.Init(10, 0);
	for (ui = 0; (ui < 50) && (pcWorld->GetCases()->Num() == 0); ui++)
	{
		pcWorld->GetCrimes()->Forget(0);		//Or nobody would rob them again.
		pcWorld->SetPlace(4, sStreet);
		pcWorld->SetPlace(0, sStreet);
		pcWorld->GetHouseholds()->SetPocket(0, 100);
		iTheirs = pcWorld->GetHouseholdOf(0)->iMoney;
		iBoth = iTheirs + pcWorld->GetHouseholdOf(4)->iMoney;
		sCrime.Init(CRM_PickPocket);
		sCrime.uiWho = 4;
		sCrime.uiAgainst = 0;
		pcWorld->GetCrimes()->Begin(&sCrime);
		AssertTrue(BeginAbout(pcWorld, 4, PTA_PickPocket, 0));
		AssertTrue(PassUntilDone(pcWorld, 4, 100));
		AssertTrue(pcWorld->GetHouseholdOf(0)->iMoney < iTheirs);
		AssertInt(iBoth, pcWorld->GetHouseholdOf(0)->iMoney + pcWorld->GetHouseholdOf(4)->iMoney);
		AssertInt(100 - (iTheirs - pcWorld->GetHouseholdOf(0)->iMoney), pcWorld->GetHouseholds()->GetPocket(0));		//Only what was on them.
		AssertTrue(pcWorld->IsHome(4));
	}
	AssertInt(1, pcWorld->GetCases()->Num());
	AssertInt(CS_Seen, pcWorld->GetCases()->Get(0)->uiState);
	AssertInt(0, pcWorld->GetCases()->Get(0)->uiTells);
	AssertTrue(pcWorld->GetTies()->GetFeeling(0, 4) <= TIE_AVOIDED);

	sWant.Init();
	pcWorld->GetCases()->FindWant(0, &sWant);
	AssertInt(PTA_TellPolice, sWant.uiTask);
	AssertTrue(pcWorld->GetSteps()->Begin(0, &sWant));
	AssertTrue(PassUntilDone(pcWorld, 0, 20));
	AssertInt(CS_Told, pcWorld->GetCases()->Get(0)->uiState);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever moves goods has two crates in their arms, one after the other, has put down the second by the time they wait at their post, and puts
// down one that they have if they're called away.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonHauling(void)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sPost;
	SWant					sWant;
	uint16					uiPost;
	uint16					ui;
	int32					iCrates;
	bool					bHas;
	bool					bHad;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 9 * 60);
	sPost.Init(30, 0);
	uiPost = pWorld->GetWork()->Add(sPost, &sAlways, 100, PDR_Work, 0);
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Haul;
	pWorld->GetWork()->Give(5, uiPost);
	AssertTrue(IsWorkTask(PTA_Haul));
	AssertFalse(IsDriverTask(PTA_Haul));

	AssertTrue(BeginTask(&pWorld, 5, PTA_Haul, ITEM_NONE));
	iCrates = 0;
	bHad = false;
	for (ui = 0; (ui < 200) && (iCrates < 2 || bHad); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
		bHas = pWorld->GetItems()->FindCarried(5, PIT_Crate) != ITEM_NONE;
		iCrates += (bHas && !bHad) ? 1 : 0;
		bHad = bHas;
	}
	AssertInt(2, iCrates);
	AssertFalse(bHad);

	pWorld->GetSteps()->Get(5)->Init();
	AssertTrue(BeginTask(&pWorld, 5, PTA_Haul, ITEM_NONE));
	for (ui = 0; (ui < 200) && (pWorld->GetItems()->FindCarried(5, PIT_Crate) == ITEM_NONE); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
	}
	AssertTrue(pWorld->GetItems()->FindCarried(5, PIT_Crate) != ITEM_NONE);
	sWant.Init(CTA_Leave, 255, ITEM_NONE, BL_Reaction, 0, BEHAVIOUR_NONE);
	AssertTrue(pWorld->GetSteps()->BreakIn(5, &sWant) || PassUntilDone(&pWorld, 5, 20));
	AssertInt((int)ITEM_NONE, (int)pWorld->GetItems()->FindCarried(5, PIT_Crate));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever works at a station stays by their post until their hours are over.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonAtStation(void)
{
	static const uint16				auiTasks[] = { PTA_SellTickets, PTA_MindPlatform };
	static const STimetableEntry	sHours = { 9 * 60, 12 * 60, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sPost;
	uint16					uiPost;
	int32					iTask;
	int32					iMinutes;
	int32					iAway;

	for (iTask = 0; iTask < 2; iTask++)
	{
		pWorld = MakePersonTestWorld(3);
		pWorld->SetTime(1, 9 * 60);
		sPost.Init(30, 0);
		uiPost = pWorld->GetWork()->Add(sPost, &sHours, 100, PDR_Work, 0);
		pWorld->GetWork()->Get(uiPost)->uiTask = (uint8)auiTasks[iTask];
		pWorld->GetWork()->Give(5, uiPost);
		AssertTrue(IsWorkTask(auiTasks[iTask]));
		AssertTrue(IsStationTask(auiTasks[iTask]));
		AssertFalse(IsDriverTask(auiTasks[iTask]));
		AssertTrue(IsTaskOutdoors(auiTasks[iTask]));
		AssertTrue(IsTaskOutdoors(PTA_TakeTrain));
		AssertFalse(IsWorkTask(PTA_TakeTrain));
		AssertTrue(IsTaskOutdoors(PTA_Busk));
		AssertFalse(IsWorkTask(PTA_Busk));

		AssertTrue(BeginTask(&pWorld, 5, auiTasks[iTask], ITEM_NONE));
		iAway = 0;
		for (iMinutes = 0; (iMinutes < 5 * 60) && (pWorld->GetTaskOf(5) == auiTasks[iTask]); iMinutes++)
		{
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(5);
			iAway += ((iMinutes < 60) || (iMinutes > 170) || pWorld->GetPlace(5).Is(sPost)) ? 0 : 1;
		}
		AssertInt(0, iAway);
		AssertTrue((iMinutes > 170) && (iMinutes < 200));
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever delivers takes a crate to one stop and then to another for as long as there's more, and goes back without it.  With nowhere to take it they go nowhere, and
// the crate isn't left in their arms.  Nobody marks them for having been away with it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonDeliveries(void)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sPost;
	uint16					uiPost;
	uint16					ui;
	int32					iSacks;
	bool					bHas;
	bool					bHad;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 9 * 60);
	sPost.Init(30, 0);
	uiPost = pWorld->GetWork()->Add(sPost, &sAlways, 100, PDR_Work, 0);
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Deliver;
	pWorld->GetWork()->Give(5, uiPost);
	AssertTrue(IsWorkTask(PTA_Deliver));

	AssertTrue(BeginTask(&pWorld, 5, PTA_Deliver, ITEM_NONE));
	PassUntilDone(&pWorld, 5, 100);
	AssertInt(0, pWorld->muiDelivered);
	AssertInt(30, pWorld->GetPlace(5).uiLow);
	AssertInt((int)ITEM_NONE, (int)pWorld->GetItems()->FindCarried(5, PIT_Crate));

	//Out for hours, they eat what they brought with them.
	pWorld->muiStop = 48;
	pWorld->miMore = 1;
	pWorld->GetHouseholdOf(5)->iMoney = 1000;
	pWorld->GetCreature(5)->auiLevels[CN_Hunger] = 90;
	pWorld->GetSteps()->Get(5)->Init();
	AssertTrue(BeginTask(&pWorld, 5, PTA_Deliver, ITEM_NONE));
	for (ui = 0; (ui < 200) && (pWorld->muiDelivered == 0); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
	}
	AssertInt(1, pWorld->muiDelivered);
	AssertInt(48, pWorld->GetPlace(5).uiLow);
	AssertTrue(pWorld->GetItems()->FindCarried(5, PIT_Crate) != ITEM_NONE);
	pWorld->muiStop = 40;
	for (ui = 0; (ui < 200) && (pWorld->GetItems()->FindCarried(5, PIT_Crate) != ITEM_NONE); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
	}
	AssertInt(2, pWorld->muiDelivered);
	AssertInt(30, pWorld->GetPlace(5).uiLow);
	AssertTrue(pWorld->GetCreature(5)->auiLevels[CN_Hunger] > 150);
	AssertTrue((pWorld->GetWork()->Get(uiPost)->uiMarks == 0) || (pWorld->GetWork()->Get(uiPost)->uiMarks == POST_MARKS_NEW));

	//Three sacks, and none's left in their hands.
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Collect;
	AssertTrue(IsWorkTask(PTA_Collect));
	pWorld->GetSteps()->Get(5)->Init();
	AssertTrue(BeginTask(&pWorld, 5, PTA_Collect, ITEM_NONE));
	pWorld->miMore = 2;
	iSacks = 0;
	bHad = false;
	for (ui = 0; (ui < 300) && (pWorld->GetSteps()->Get(5)->uiStep < 9); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
		bHas = pWorld->GetItems()->FindCarried(5, PIT_Sack) != ITEM_NONE;
		iSacks += (bHas && !bHad) ? 1 : 0;
		bHad = bHas;
	}
	AssertInt(3, iSacks);
	AssertFalse(bHad);
	AssertInt(30, pWorld->GetPlace(5).uiLow);

	//It's no work for whoever has a baby, though any other is.
	AssertInt(pWorld->GetPerson(3)->uiHousehold, pWorld->GetPerson(0)->uiHousehold);
	AssertInt(CAG_Baby, pWorld->GetCreature(3)->uiAge);
	AssertTrue(pWorld->GetWork()->MayTake(5, uiPost));
	AssertFalse(pWorld->GetWork()->MayTake(0, uiPost));
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Work;
	AssertTrue(pWorld->GetWork()->MayTake(0, uiPost));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever robs somebody and is seen is told on, caught, held for some hours and let go.  They're fined if there's no cell.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonThefts(void)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	SPlace					sPost;
	uint16					uiPost;
	uint16					uiTimes;
	uint16					ui;
	int32					iMoney;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 9 * 60);
	pWorld->GetHouseholdOf(0)->iMoney = 5000;
	pWorld->GetPerson(0)->uiScales = 0;
	pWorld->GetPerson(4)->uiDress = PDR_Street;
	sPost.Init(30, 0);
	uiPost = pWorld->GetWork()->Add(sPost, &sAlways, 100, PDR_Police, 0);
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Patrol;

	//Nobody's sent while none of the police are at work, and after a while it's let be.
	pWorld->GetCrimes()->AddRecord(4, CK_Theft);		//The first time's only a fine.
	RobAndTell(&pWorld);
	for (ui = 0; ui < 70; ui++)
	{
		pWorld->NextMinute();
	}
	AssertInt(0, pWorld->GetCases()->Num());

	//One who is goes after them.
	RobAndTell(&pWorld);
	pWorld->GetWork()->Give(5, uiPost);
	AssertTrue(BeginTask(&pWorld, 5, PTA_Patrol, ITEM_NONE));
	for (ui = 0; ui < 40; ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(5);
	}
	AssertInt(CS_Sent, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(5, pWorld->GetCases()->Get(0)->uiOfficer);
	sWant.Init();
	AssertTrue(pWorld->GetCases()->FindPolice(5, &sWant));
	AssertInt(PTA_Arrest, sWant.uiTask);
	AssertInt(4, sWant.sReason.uiWho);
	sWant.Init();
	AssertFalse(pWorld->GetCases()->FindPolice(0, &sWant));
	pWorld->GetSteps()->Get(5)->Init();
	AssertTrue(BeginAbout(&pWorld, 5, PTA_Arrest, 4));
	AssertTrue(PassUntilDone(&pWorld, 5, 100));
	AssertInt(TEST_CELL_ALONG, pWorld->GetPlace(5).uiLow);

	//They're gone after as they move, and not to where they were.
	pWorld->GetCases()->Get(0)->uiState = CS_Sent;
	pWorld->GetSteps()->Get(4)->Init();
	pWorld->SetPlace(4, sPost);
	pWorld->GetSteps()->Get(5)->Init();
	sPost.Init(10, 0);
	pWorld->SetPlace(5, sPost);
	AssertTrue(BeginAbout(&pWorld, 5, PTA_Arrest, 4));
	AssertInt(30, pWorld->GetSteps()->Get(5)->sPlace.uiLow);
	sPost.Init(16, 0);
	pWorld->SetPlace(4, sPost);
	pWorld->GetSteps()->Aim(5);
	AssertInt(16, pWorld->GetSteps()->Get(5)->sPlace.uiLow);
	AssertInt(6, (uint16)(pWorld->GetSteps()->Get(5)->uiEnds - pWorld->GetSteps()->Get(5)->uiBegan));

	//One who's seen has them from where they are, and isn't put down by them.
	pWorld->GetCrimes()->FindRecord(4)->uiTimes = 1;		//Or it'd be prison this time.
	sPost.Init(15, 0);
	pWorld->SetPlace(5, sPost);
	pWorld->GetSteps()->SetSeen(5, true);
	pWorld->NextMinute();
	pWorld->GetCases()->Chase(5);
	pWorld->GetSteps()->TakeTurn(5);
	AssertInt(CS_Caught, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(1, pWorld->GetSteps()->Get(5)->uiStep);
	AssertInt(15, pWorld->GetPlace(5).uiLow);
	pWorld->GetSteps()->SetSeen(5, false);
	AssertTrue(PassUntilDone(&pWorld, 5, 100));

	//They go along with it, and are let go some hours later.
	AssertInt(CS_Caught, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(PTA_BeHeld, pWorld->GetTaskOf(4));
	for (ui = 0; ui < 60; ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(4);
	}
	AssertTrue(pWorld->GetCases()->IsLockedUp(4));
	AssertInt(TEST_CELL_ALONG, pWorld->GetPlace(4).uiLow);

	//Nobody's sent for them again, whatever else they did.
	AssertInt(1, pWorld->GetCases()->Num());
	uiTimes = pWorld->GetCrimes()->FindRecord(4)->uiTimes;
	pWorld->GetCases()->AddReport(4, 0, CK_Theft, 0);
	AssertInt(2, pWorld->GetCases()->Num());
	pWorld->GetCases()->Get(1)->uiState = CS_Told;
	pWorld->NextMinute();
	AssertInt(1, pWorld->GetCases()->Num());
	AssertInt(uiTimes + 1, pWorld->GetCrimes()->FindRecord(4)->uiTimes);
	AssertTrue(pWorld->GetCases()->FindPolice(4, &sWant));
	AssertInt(PTA_BeHeld, sWant.uiTask);
	for (ui = 0; (ui < 14 * 60) && pWorld->GetCases()->IsLockedUp(4); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(4);
	}
	AssertTrue((ui > 4 * 60) && (ui < 13 * 60));
	AssertInt(0, pWorld->GetCases()->Num());

	//A fine, when there's nowhere to hold them.
	pWorld->mbCell = false;
	RobAndTell(&pWorld);
	pWorld->GetCases()->Get(0)->uiOfficer = 5;
	pWorld->GetCases()->Get(0)->uiState = CS_Sent;
	iMoney = pWorld->GetHouseholdOf(4)->iMoney;
	pWorld->GetSteps()->Get(5)->Init();
	AssertTrue(BeginAbout(&pWorld, 5, PTA_Arrest, 4));
	AssertTrue(PassUntilDone(&pWorld, 5, 100));
	AssertInt(iMoney - 40, pWorld->GetHouseholdOf(4)->iMoney);
	pWorld->NextMinute();
	AssertInt(0, pWorld->GetCases()->Num());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Two who fight think the worse of each other, one of them may be hurt, and the police are told unless who saw it is crooked.
// A child's never hit.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonFights(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;
	uint16					ui;
	int32					iHurt;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 14 * 60);
	sStreet.Init(10, 0);
	pWorld->GetPerson(0)->uiScales = 0;
	iHurt = 0;
	for (ui = 0; ui < 12; ui++)
	{
		pWorld->GetCreature(0)->uiUnwell = 0;
		pWorld->GetCreature(4)->uiUnwell = 0;
		pWorld->SetPlace(0, sStreet);
		pWorld->SetPlace(4, sStreet);
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 0));
		AssertTrue(PassUntilDone(&pWorld, 4, 100));
		AssertTrue((pWorld->GetCreature(0)->uiUnwell == 0) || (pWorld->GetCreature(4)->uiUnwell == 0));
		AssertTrue((pWorld->GetTaskOf(0) == PTA_FightBack) || (pWorld->GetTaskOf(0) == CTA_Leave));
		iHurt += ((pWorld->GetCreature(0)->uiUnwell != 0) || (pWorld->GetCreature(4)->uiUnwell != 0)) ? 1 : 0;
		pWorld->GetSteps()->Get(0)->Init();
	}
	AssertTrue((iHurt > 5) && (iHurt <= 12));
	AssertTrue(pWorld->GetCases()->Num() > 0);
	AssertInt(CK_Fight, pWorld->GetCases()->Get(0)->uiKind);
	AssertTrue(pWorld->GetTies()->GetFeeling(0, 4) <= TIE_AVOIDED);
	AssertTrue(pWorld->GetTies()->GetFeeling(4, 0) <= TIE_AVOIDED);

	pWorld->SetPlace(2, sStreet);
	pWorld->SetPlace(4, sStreet);
	AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 2));
	PassUntilDone(&pWorld, 4, 100);
	AssertInt(0, pWorld->GetCreature(2)->uiUnwell);
	ORoot()->RemoveAll();
}




//////////////////////////////////////////////////////////////////////////
//
// 4 goes for 0 in the street, and 5's there too.  How many minutes they fight for, 0 if it's more than there are in half an hour.
//
//////////////////////////////////////////////////////////////////////////
static uint16 PassFight(CPersonTestWorld* pcWorld, bool* pbParted)
{
	SPlace	sStreet;
	uint16	uiMinutes;
	uint16	uiWho;
	uint16	ui;

	*pbParted = false;
	sStreet.Init(10, 0);
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		if ((uiWho == 0) || (uiWho == 4) || (uiWho == 5))
		{
			pcWorld->GetSteps()->Get(uiWho)->Init();
			pcWorld->GetCreature(uiWho)->uiUnwell = 0;
			pcWorld->SetPlace(uiWho, sStreet);
		}
	}
	AssertTrue(BeginAbout(pcWorld, 4, PTA_Fight, 0));
	uiMinutes = 0;
	for (ui = 0; ui < 30; ui++)
	{
		pcWorld->NextMinute();
		pcWorld->GetSteps()->TakeTurn(4);
		pcWorld->GetSteps()->TakeTurn(0);
		pcWorld->GetSteps()->TakeTurn(5);
		if (pcWorld->GetFights()->IsFighting(4))
		{
			AssertTrue(pcWorld->GetFights()->IsFighting(0));
			AssertInt(PTA_FightBack, pcWorld->GetTaskOf(0));
			*pbParted |= pcWorld->GetFights()->FindOf(4)->uiParts == 5;
			uiMinutes++;
		}
		else if (uiMinutes > 0)
		{
			AssertFalse(pcWorld->GetFights()->IsFighting(0));
			AssertSize(0, pcWorld->GetFights()->Num());
			return uiMinutes;
		}
	}
	return 0;
}




//////////////////////////////////////////////////////////////////////////
//
// A fight goes on for 7 to 10 minutes, which is 10 to 15 seconds of somebody watching.  It ends with one of them running, often, unless
// a friend who isn't timid has pulled them apart.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonFightsLast(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SDoing*					psDoing;
	uint16					uiMinutes;
	uint16					uiRan;
	uint16					uiParted;
	uint16					ui;
	bool					bParted;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 14 * 60);
	uiRan = 0;
	for (ui = 0; ui < 20; ui++)
	{
		uiMinutes = PassFight(&pWorld, &bParted);
		AssertTrue((uiMinutes >= 7) && (uiMinutes <= 10));
		AssertFalse(bParted);
		uiRan += ((pWorld->GetTaskOf(0) == CTA_Leave) || (pWorld->GetTaskOf(4) == CTA_Leave)) ? 1 : 0;
	}
	AssertTrue((uiRan > 6) && (uiRan < 20));

	pWorld->GetTies()->Add(0, 5, PTI_Friend, 60, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(5, 0, PTI_Friend, 60, CTR_TimeTogether, 0);
	pWorld->GetCreature(5)->uiScales = 0;
	uiParted = 0;
	for (ui = 0; ui < 5; ui++)
	{
		uiMinutes = PassFight(&pWorld, &bParted);
		AssertTrue((uiMinutes >= 7) && (uiMinutes <= 10));
		uiParted += bParted ? 1 : 0;
		psDoing = pWorld->GetSteps()->Get(0);
		AssertFalse(bParted && !pWorld->GetSteps()->IsFree(0) && (psDoing->sWant.uiTask == CTA_Leave));
	}
	AssertInt(5, uiParted);

	pWorld->GetCreature(5)->uiScales = SetScaleSide(0, CSC_Bold, SS_Second);
	PassFight(&pWorld, &bParted);
	AssertFalse(bParted);
	ORoot()->RemoveAll();
}




//////////////////////////////////////////////////////////////////////////
//
// The hot-tempered go for those they don't like, but not again for some days, and the calm hardly do.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonFightsRest(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;
	SWant					sWant;
	uint16					auiFights[3];
	uint16					uiPass;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	sStreet.Init(10, 0);
	pWorld->SetPlace(0, sStreet);
	pWorld->SetPlace(4, sStreet);
	pWorld->GetPerson(4)->uiScales = 0;
	pWorld->GetTies()->Add(4, 0, PTI_Friend, -30, CTR_Quarrel, 1);
	for (uiPass = 0; uiPass < 3; uiPass++)
	{
		pWorld->SetTime((uint16)((uiPass == 2) ? 8 : 1), 14 * 60);
		pWorld->GetCreature(4)->uiScales = SetScaleSide(0, CSC_Calm, SS_Second);
		if (uiPass == 1)
		{
			pWorld->GetTies()->Change(4, 0, -1, CTR_Fight, 1);
		}
		auiFights[uiPass] = 0;
		for (ui = 0; ui < 200; ui++)
		{
			sWant.Init();
			pWorld->GetCases()->FindWant(4, &sWant);
			auiFights[uiPass] += (sWant.uiTask == PTA_Fight) ? 1 : 0;
		}
	}
	AssertTrue(auiFights[0] > 5);
	AssertInt(0, auiFights[1]);
	AssertTrue(auiFights[2] > 5);

	pWorld->GetCreature(4)->uiScales = 0;
	for (ui = 0; ui < 200; ui++)
	{
		sWant.Init();
		pWorld->GetCases()->FindWant(4, &sWant);
		AssertTrue(sWant.uiTask != PTA_Fight);
	}
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A post is saved as it is in memory: nothing in it is what was there before.
//
//////////////////////////////////////////////////////////////////////////
static void TestPostPadding(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	STimetableEntry			sHours;
	SPlace					sPlace;

	pWorld = MakePersonTestWorld(3);
	memset(&sHours, 0xff, sizeof(STimetableEntry));
	sPlace.Init(TEST_WORK_ALONG, 0);
	AssertInt(0, pWorld->GetWork()->Get(pWorld->GetWork()->Add(sPlace, &sHours, 100, PDR_Office, 0))->sHours.uiPad);
}


//////////////////////////////////////////////////////////////////////////
//
// It goes on from where it was saved as it would have.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleSaved(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiBefore;

	pWorld = OPNMalloc<CPersonTestWorld>(BEHAVIOUR_FILE_NAME, (uint32)3);
	ORoot()->Add(pWorld);
	pWorld->Pass(900);
	AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 0) && pWorld->GetFights()->Begin(4, 0));
	WriteBehaviourFile(pWorld);
	pWorld->Pass(1500);
	AssertSize(0, pWorld->GetFights()->Num());
	uiBefore = SumUpPeople(&pWorld);
	pWorld = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CPersonTestWorld>();
	gcObjects.AddConstructor<CHouseholds>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	gcObjects.AddConstructor<CTieTable>();
	pWorld = ReadBehaviourFile();
	pWorld->GoOn();
	AssertInt(3, pWorld->GetHouseholds()->NumHouseholds());
	AssertSize(1, pWorld->GetFights()->Num());
	AssertTrue(pWorld->GetFights()->IsFighting(0) && pWorld->GetFights()->IsFighting(4));
	pWorld->Pass(1500);
	AssertInt(uiBefore, SumUpPeople(&pWorld));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPeople(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestPersonTasks();
	TestPersonHouseholds();
	TestPersonLoans();
	TestPersonCash();
	TestPersonDress();
	TestPersonMoney();
	TestPersonLeaving();
	TestPersonShopping();
	TestPersonMarks();
	TestPersonWorkTimes();
	TestPersonLunch();
	TestPersonRanks();
	TestPostPadding();
	TestPersonShifts();
	TestPersonOutings();
	TestPersonGambles();
	TestPersonWards();
	TestPersonNursery();
	TestNeededAtHome();
	TestPersonHauling();
	TestHouseholdElsewhere();
	TestPersonAtStation();
	TestPersonDeliveries();
	TestPersonThefts();
	TestPersonFights();
	TestPersonFightsLast();
	TestPersonFightsRest();
	TestPersonWeeks();
	TestPeopleSaved();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

