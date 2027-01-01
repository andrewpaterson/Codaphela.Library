#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "PersonTestWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// Every household has somewhere for them from the first, and what's in it is known by kind.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsOwned(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	for (ui = 0; ui < 3; ui++)
	{
		psHousehold = pWorld->GetHouseholds()->Get(ui);
		AssertTrue((psHousehold->uiThings != ITEM_NONE) && (psHousehold->uiPledged != ITEM_NONE) && (psHousehold->uiThings != psHousehold->uiPledged));
		AssertTrue(pWorld->GetBelongings()->Get(ui) == 0);
	}
	AssertTrue(pWorld->GetBelongings()->Add(1, TEST_RADIO));
	AssertTrue(pWorld->GetBelongings()->Add(1, TEST_TELEVISION));
	AssertTrue(pWorld->GetBelongings()->Add(1, TEST_RADIO));
	AssertInt(3, pWorld->muiChanges);
	AssertTrue(pWorld->GetBelongings()->Get(1) == ((1 << TEST_RADIO) | (1 << TEST_TELEVISION)));
	AssertTrue(pWorld->GetBelongings()->Get(0) == 0);
	AssertInt(3, pWorld->CountHeld(pWorld->GetHouseholds()->Get(1)->uiThings, PIT_Valuable));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd miss least goes to a pawn shop when there's nothing left, then the next, and then there's the moneylender, who's paid before
// anything else is.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsPawned(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SWant					sWant;
	uint32					uiPawn;
	uint32					uiLender;
	uint32					uiItem;
	uint16					uiHousehold;

	pWorld = MakePersonTestWorld(3);
	uiPawn = pWorld->AddOffer(PTA_Pawn, TEST_STREET, 46, NEED_NONE, 0);
	uiLender = pWorld->AddOffer(PTA_BorrowMoney, TEST_STREET, 46, NEED_NONE, 0);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(4);
	pWorld->SetTime(5, 14 * 60);
	pWorld->GetBelongings()->Add(uiHousehold, TEST_TELEVISION);
	pWorld->GetBelongings()->Add(uiHousehold, TEST_PIANO);
	pWorld->GetBelongings()->Add(uiHousehold, TEST_WATCH);

	psHousehold->iMoney = 100;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);

	psHousehold->iMoney = 0;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(PTA_Pawn, sWant.uiTask);
	AssertInt(PDU_Money, sWant.sReason.uiWhat);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Pawn, uiPawn));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(60, psHousehold->iMoney);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == ((1 << TEST_PIANO) | (1 << TEST_TELEVISION)));
	uiItem = pWorld->GetItems()->GetFirstHeld(psHousehold->uiPledged);
	AssertInt(TEST_WATCH, pWorld->GetItems()->GetState(uiItem));
	AssertInt(75, pWorld->GetBelongings()->GetPledgeCost(uiItem));
	AssertInt(5, psHousehold->uiPledgedOn);

	//Nobody carries a piano there.
	psHousehold->iMoney = 0;
	AssertTrue(BeginTask(&pWorld, 4, PTA_Pawn, uiPawn));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(240, psHousehold->iMoney);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == (1 << TEST_PIANO));

	//Nothing's left to pawn.
	psHousehold->iMoney = 0;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(PTA_BorrowMoney, sWant.uiTask);
	AssertTrue(BeginTask(&pWorld, 4, PTA_BorrowMoney, uiLender));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(LOAN, psHousehold->iMoney);
	AssertInt(LOAN_OWED, psHousehold->uiDebt);

	//Nobody's lent more until they've paid.
	psHousehold->iMoney = 0;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);

	//Half of what they have, and a tenth more for the rest.
	psHousehold->iMoney = 100;
	pWorld->GetHomes()->PayDebt(pWorld->GetPerson(4)->uiHousehold);
	AssertInt(50, psHousehold->iMoney);
	AssertInt(209, psHousehold->uiDebt);
	psHousehold->iMoney = 1000;
	pWorld->GetHomes()->PayDebt(pWorld->GetPerson(4)->uiHousehold);
	AssertInt(791, psHousehold->iMoney);
	AssertInt(0, psHousehold->uiDebt);

	//They get back what's theirs once they can well pay for it.
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(PTA_Redeem, sWant.uiTask);
	AssertInt((int)uiPawn, (int)sWant.uiOffer);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Redeem, uiPawn));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(791 - 75, psHousehold->iMoney);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == ((1 << TEST_PIANO) | (1 << TEST_WATCH)));
	AssertInt(1, pWorld->CountHeld(psHousehold->uiPledged, PIT_Valuable));

	//The other's dearer.
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever turns round on the way still has what they set out with.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsBroughtBack(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint32					uiPawn;
	uint16					uiHousehold;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	uiPawn = pWorld->AddOffer(PTA_Pawn, TEST_STREET, 46, NEED_NONE, 0);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	pWorld->GetBelongings()->Add(uiHousehold, TEST_RADIO);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Pawn, uiPawn));
	for (ui = 0; (ui < 60) && (pWorld->GetItems()->FindCarried(4, PIT_Valuable) == ITEM_NONE); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(4);
	}
	AssertTrue(pWorld->GetItems()->FindCarried(4, PIT_Valuable) != ITEM_NONE);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == 0);
	pWorld->NextMinute();
	pWorld->GetSteps()->TakeTurn(4);
	sWant.Init(PTA_SitAbout, 255, ITEM_NONE, BL_Reaction, 0, BEHAVIOUR_NONE);
	AssertFalse(pWorld->GetSteps()->BreakIn(4, &sWant));		//They see to what they've in their hands first.
	PassUntilDone(&pWorld, 4, 200);
	AssertTrue(pWorld->GetItems()->FindCarried(4, PIT_Valuable) == ITEM_NONE);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == (1 << TEST_RADIO));
	AssertInt(300, pWorld->GetHouseholdOf(4)->iMoney);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The dearest there that they'd have and haven't got, for a part of what's to spare.  They don't look again for some days.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsBought(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SWant					sWant;
	SPlace					sPlace;
	uint32					uiShop;
	uint16					uiHousehold;
	uint8					uiThing;

	pWorld = MakePersonTestWorld(3);
	uiShop = pWorld->AddOffer(PTA_BuyThing, TEST_STREET, TEST_SHOP_ALONG, NEED_NONE, 0);
	sPlace.Init(TEST_SHOP_ALONG, 0);
	pWorld->muiShelf = pWorld->GetItems()->AddHolder(sPlace, 9, 20);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(4);
	psHousehold->uiLooked = 0;
	pWorld->SetTime(BUY_DAYS, 14 * 60);
	for (uiThing = 0; uiThing <= TEST_CROWN; uiThing++)
	{
		pWorld->GetItems()->AddHeld(PIT_Valuable, uiThing, pWorld->muiShelf);
	}

	//Not while there's only the rent.
	psHousehold->iMoney = 800;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);

	psHousehold->iMoney = 1400;
	AssertInt(270, pWorld->GetBelongings()->GetToSpend(uiHousehold, false));
	AssertTrue(pWorld->GetBelongings()->GetToSpend(uiHousehold, true) > 270);	//They keep less back for a present.
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(PTA_BuyThing, sWant.uiTask);
	AssertInt(PDU_Thing, sWant.sReason.uiWhat);
	AssertTrue(BeginTask(&pWorld, 4, PTA_BuyThing, uiShop));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(1400 - 240, psHousehold->iMoney);
	AssertTrue(pWorld->GetBelongings()->Get(uiHousehold) == (1 << TEST_RADIO));
	AssertInt(4, pWorld->CountHeld(pWorld->muiShelf, PIT_Valuable));
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);

	pWorld->SetTime(BUY_DAYS * 2, 14 * 60);
	AssertTrue(BeginTask(&pWorld, 4, PTA_BuyThing, uiShop));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(1160 - 120, psHousehold->iMoney);

	//Nothing there that they'd have, and nothing's paid.
	pWorld->SetTime(BUY_DAYS * 3, 14 * 60);
	psHousehold->iMoney = 1400;
	AssertTrue(BeginTask(&pWorld, 4, PTA_BuyThing, uiShop));
	PassUntilDone(&pWorld, 4, 200);
	AssertInt(1400, psHousehold->iMoney);
	AssertInt((uint8)(BUY_DAYS * 3), psHousehold->uiLooked);
	AssertInt(3, pWorld->CountHeld(pWorld->muiShelf, PIT_Valuable));

	//Nor does anybody go for what they can't pay for, or with a debt.
	pWorld->SetTime(BUY_DAYS * 4, 14 * 60);
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	psHousehold->iMoney = 5000;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(PTA_BuyThing, sWant.uiTask);
	psHousehold->uiDebt = 10;
	sWant.Init();
	pWorld->FindMoney(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What nobody comes back for is on the shop's shelves after four weeks, and gone if it has none.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsSold(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SPlace					sPlace;
	uint16					uiHousehold;

	pWorld = MakePersonTestWorld(3);
	sPlace.Init(TEST_SHOP_ALONG, 0);
	pWorld->muiShelf = pWorld->GetItems()->AddHolder(sPlace, 9, 20);
	uiHousehold = pWorld->GetPerson(5)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(5);
	pWorld->GetItems()->AddHeld(PIT_Valuable, TEST_WATCH, psHousehold->uiPledged);
	psHousehold->uiPledgedOn = 10;
	pWorld->SetTime(10 + PLEDGE_DAYS - 1, 0);
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertInt(1, pWorld->CountHeld(psHousehold->uiPledged, PIT_Valuable));
	pWorld->SetTime(10 + PLEDGE_DAYS, 0);
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertInt(0, pWorld->CountHeld(psHousehold->uiPledged, PIT_Valuable));
	AssertInt(1, pWorld->CountHeld(pWorld->muiShelf, PIT_Valuable));

	pWorld->muiShelf = ITEM_NONE;
	pWorld->GetItems()->AddHeld(PIT_Valuable, TEST_RADIO, psHousehold->uiPledged);
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertInt(0, pWorld->CountHeld(psHousehold->uiPledged, PIT_Valuable));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Two who part each have some of it, and two who come to live together have it all.  What's at a pawn shop goes with the last of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsShared(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiOld;
	uint8					uiThing;

	pWorld = MakePersonTestWorld(7);
	uiOld = pWorld->GetPerson(0)->uiHousehold;
	for (uiThing = 0; uiThing < TEST_CROWN; uiThing++)
	{
		pWorld->GetBelongings()->Add(uiOld, uiThing);
	}
	pWorld->GetItems()->AddHeld(PIT_Valuable, TEST_CROWN, pWorld->GetHouseholds()->Get(uiOld)->uiPledged);
	pWorld->GetHouseholds()->Get(uiOld)->uiPledgedOn = 3;
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetTies()->Change(2, 1, 30, CTR_TimeTogether, 0);
	pWorld->GetCouples()->Part(pWorld->GetCouples()->Find(1));
	AssertTrue(pWorld->GetCouples()->MoveIn(0));
	AssertInt(2, pWorld->CountHeld(pWorld->GetHouseholdOf(0)->uiThings, PIT_Valuable));
	AssertInt(2, pWorld->CountHeld(pWorld->GetHouseholdOf(1)->uiThings, PIT_Valuable));
	AssertInt(0, pWorld->CountHeld(pWorld->GetHouseholdOf(0)->uiPledged, PIT_Valuable));
	AssertInt(1, pWorld->CountHeld(pWorld->GetHouseholdOf(1)->uiPledged, PIT_Valuable));

	pWorld->GetHouseholds()->GetDwelling(5)->uiBeds = 4;
	pWorld->GetTies()->Add(1, 0, CTI_Partner, 70, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(0, 1, CTI_Partner, 70, CTR_TimeTogether, 0);
	pWorld->GetCouples()->Add(1, 0, CU_GoingOut);
	pWorld->GetHouseholds()->GetDwelling(0)->uiRung = 1;
	pWorld->GetCouples()->LiveTogether(pWorld->GetCouples()->Find(0));
	AssertTrue(pWorld->GetCouples()->MoveIn(1));
	AssertInt(4, pWorld->CountHeld(pWorld->GetHouseholdOf(0)->uiThings, PIT_Valuable));
	AssertInt(1, pWorld->CountHeld(pWorld->GetHouseholdOf(0)->uiPledged, PIT_Valuable));
	AssertInt(3, pWorld->GetHouseholdOf(0)->uiPledgedOn);

	//Its number's still got somewhere for things, for the next to have it.
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->Get(uiOld)->uiDwelling);
	AssertTrue(pWorld->GetHouseholds()->Get(uiOld)->uiThings != ITEM_NONE);
	AssertTrue(pWorld->GetBelongings()->Get(uiOld) == 0);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A watch goes with whoever it's of, and nobody else pawns it, but they'd have one of their own.  One that was left at a pawn shop is
// whoever's who gets it back.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingsOfOnesOwn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psOld;
	SPlace					sPlace;
	uint32					uiPawn;
	uint32					uiShop;
	uint32					uiItem;
	uint16					uiOld;

	pWorld = MakePersonTestWorld(7);
	uiPawn = pWorld->AddOffer(PTA_Pawn, TEST_STREET, 46, NEED_NONE, 0);
	uiShop = pWorld->AddOffer(PTA_BuyThing, TEST_STREET, TEST_SHOP_ALONG, NEED_NONE, 0);
	uiOld = pWorld->GetPerson(0)->uiHousehold;
	psOld = pWorld->GetHouseholds()->Get(uiOld);
	AssertInt(uiOld, pWorld->GetPerson(1)->uiHousehold);
	pWorld->SetTime(5, 14 * 60);
	AssertTrue(pWorld->GetBelongings()->Add(uiOld, TEST_WATCH, 0));
	AssertTrue(pWorld->GetBelongings()->GetOf(uiOld, 0) == (1 << TEST_WATCH));
	AssertTrue(pWorld->GetBelongings()->GetOf(uiOld, 1) == 0);
	AssertTrue(pWorld->GetBelongings()->GetOf(uiOld, ITEM_NO_OWNER) == 0);
	AssertTrue(pWorld->GetBelongings()->Get(uiOld) == (1 << TEST_WATCH));
	AssertTrue(pWorld->GetBelongings()->FindToPawn(1) == ITEM_NONE);
	AssertTrue(pWorld->GetBelongings()->FindToPawn(0) != ITEM_NONE);

	//There's one in the shop for the other of them.
	sPlace.Init(TEST_SHOP_ALONG, 0);
	pWorld->muiShelf = pWorld->GetItems()->AddHolder(sPlace, 9, 20);
	pWorld->GetItems()->AddHeld(PIT_Valuable, TEST_WATCH, pWorld->muiShelf);
	psOld->iMoney = 5000;
	AssertTrue(BeginTask(&pWorld, 1, PTA_BuyThing, uiShop));
	AssertTrue(PassUntilDone(&pWorld, 1, 200));
	AssertTrue(pWorld->GetBelongings()->GetOf(uiOld, 1) == (1 << TEST_WATCH));
	AssertInt(2, pWorld->CountHeld(psOld->uiThings, PIT_Valuable));
	AssertInt(5000 - 120, psOld->iMoney);

	//One's pawned, and is still its owner's.
	AssertTrue(BeginTask(&pWorld, 0, PTA_Pawn, uiPawn));
	AssertTrue(PassUntilDone(&pWorld, 0, 200));
	uiItem = pWorld->GetItems()->GetFirstHeld(psOld->uiPledged);
	AssertTrue(uiItem != ITEM_NONE);
	AssertInt(0, pWorld->GetItems()->GetOwner(uiItem));

	//They part.  What's at the pawn shop stays with the other, who gets it back.
	pWorld->GetBelongings()->Add(uiOld, TEST_RADIO, 0);
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetTies()->Change(2, 1, 30, CTR_TimeTogether, 0);
	pWorld->GetCouples()->Part(pWorld->GetCouples()->Find(1));
	AssertTrue(pWorld->GetCouples()->MoveIn(0));
	AssertTrue(pWorld->GetBelongings()->Get(pWorld->GetPerson(0)->uiHousehold) == (1 << TEST_RADIO));
	AssertTrue(pWorld->GetBelongings()->Get(uiOld) == (1 << TEST_WATCH));
	psOld->iMoney = 5000;
	AssertTrue(BeginTask(&pWorld, 1, PTA_Redeem, uiPawn));
	AssertTrue(PassUntilDone(&pWorld, 1, 200));
	AssertInt(1, pWorld->GetItems()->GetOwner(uiItem));
	AssertInt(2, pWorld->CountHeld(psOld->uiThings, PIT_Valuable));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A car costs its household something each week.  The first of them takes it to a dealer once they can't keep it, sees that through, and buys one
// when they can.
//
//////////////////////////////////////////////////////////////////////////
static void TestCars(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SWant					sWant;
	uint32					uiDealer;
	uint16					uiHousehold;
	uint16					uiWho;
	uint8					uiStrength;
	int32					iRent;
	int32					iFood;

	pWorld = MakePersonTestWorld(3);
	uiDealer = pWorld->AddOffer(PTA_BuyCar, TEST_STREET, 46, NEED_NONE, 0);
	AssertInt(PTA_BuyCar, GetTaskOffered(PTA_SellCar));
	AssertTrue(IsCarTask(PTA_SellCar) && IsCarTask(PTA_BuyCar) && !IsCarTask(PTA_Bank));
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(4);
	uiWho = psHousehold->uiFirst;
	pWorld->SetTime(5, 14 * 60);

	//What it costs, or as much of that as they have.
	iRent = pWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent;
	pWorld->muiCarHousehold = uiHousehold;
	pWorld->muiCarCost = 15;
	psHousehold->iMoney = 0;
	iFood = pWorld->GetHomes()->GetFoodMoney(uiHousehold);		//It comes last.
	psHousehold->iMoney = iRent + 40;
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertInt(25 + iFood, psHousehold->iMoney);
	psHousehold->iMoney = iRent + 10;
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertInt(iFood, psHousehold->iMoney);
	AssertInt(0, psHousehold->uiWeeksOwed);

	//Nobody sells one that they can keep, or goes there when they're worn out.
	psHousehold->iMoney = TEST_CAR_PRICE;
	pWorld->GetCreature(uiWho)->auiLevels[CN_Tiredness] = 255;
	sWant.Init();
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	psHousehold->iMoney = 0;
	pWorld->GetCreature(uiWho)->auiLevels[CN_Tiredness] = 60;
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	pWorld->GetCreature(uiWho)->auiLevels[CN_Tiredness] = 255;
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(PTA_SellCar, sWant.uiTask);
	AssertInt(PDU_Car, sWant.sReason.uiWhat);
	AssertInt((int)uiDealer, (int)sWant.uiOffer);
	uiStrength = sWant.uiStrength;
	AssertTrue(BeginTask(&pWorld, uiWho, PTA_SellCar, uiDealer));
	sWant.Init();
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(PTA_SellCar, sWant.uiTask);
	AssertTrue(sWant.uiStrength > uiStrength);
	AssertTrue(PassUntilDone(&pWorld, uiWho, 200));
	AssertInt(TEST_CAR_PRICE / 2, psHousehold->iMoney);
	AssertInt(BEHAVIOUR_NONE, pWorld->muiCarHousehold);

	//There's none to sell any more, and none to buy until there's the money for it.
	sWant.Init();
	pWorld->mbCarWanted = true;
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	psHousehold->iMoney = TEST_CAR_PRICE + 5;
	pWorld->FindCar(uiWho, &sWant);
	AssertInt(PTA_BuyCar, sWant.uiTask);
	AssertTrue(BeginTask(&pWorld, uiWho, PTA_BuyCar, uiDealer));
	AssertTrue(PassUntilDone(&pWorld, uiWho, 200));
	AssertInt(5, psHousehold->iMoney);
	AssertInt(uiHousehold, pWorld->muiCarHousehold);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody of a household takes what's too much to have at home to the bank, and fetches some when it's nearly gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestCashBanked(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SWant					sWant;
	uint32					uiBank;
	uint16					uiHousehold;
	uint8					uiStrength;

	pWorld = MakePersonTestWorld(3);
	uiBank = pWorld->AddOffer(PTA_Bank, TEST_STREET, 46, NEED_NONE, 0);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(4);
	pWorld->SetTime(5, 14 * 60);

	psHousehold->iMoney = 1000;
	psHousehold->uiAtHome = HOME_CASH_MOST - POCKET_FILLED;
	pWorld->GetHouseholds()->SetPocket(4, POCKET_FILLED);
	sWant.Init();
	pWorld->FindBank(4, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);

	psHousehold->uiAtHome = 600;
	sWant.Init();
	pWorld->FindBank(4, &sWant);
	AssertInt(PTA_Bank, sWant.uiTask);
	AssertInt(PDU_Bank, sWant.sReason.uiWhat);
	AssertInt((int)uiBank, (int)sWant.uiOffer);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Bank, uiBank));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(1000, psHousehold->iMoney);
	AssertInt(HOME_CASH_FIRST, psHousehold->uiAtHome);
	AssertInt(POCKET_FILLED, pWorld->GetHouseholds()->GetPocket(4));

	//Some of it's fetched again, and none if there's hardly any.
	psHousehold->uiAtHome = 0;
	pWorld->GetHouseholds()->SetPocket(4, 5);
	pWorld->SetPlace(4, pWorld->GetCreature(4)->sHome);
	sWant.Init();
	pWorld->FindBank(4, &sWant);
	AssertInt(PTA_Bank, sWant.uiTask);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Bank, uiBank));
	AssertTrue(PassUntilDone(&pWorld, 4, 200));
	AssertInt(1000, psHousehold->iMoney);
	AssertInt(5 + HOME_CASH_FIRST, psHousehold->uiAtHome + pWorld->GetHouseholds()->GetPocket(4));

	psHousehold->iMoney = 5 + HOME_CASH_FIRST - 1;
	psHousehold->uiAtHome = 0;
	pWorld->GetHouseholds()->SetPocket(4, 5);
	AssertFalse(pWorld->GetHouseholds()->IsTimeToBank(uiHousehold, 4));

	//One of them at a time, who sees it through.
	pWorld->SetTime(6, 11 * 60);
	pWorld->GetHouseholdOf(0)->uiAtHome = 600;
	sWant.Init();
	pWorld->FindBank(0, &sWant);
	AssertInt(PTA_Bank, sWant.uiTask);
	uiStrength = sWant.uiStrength;
	AssertTrue(BeginTask(&pWorld, 1, PTA_Bank, uiBank));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetOffers()->Get(uiBank)->uiHeldBy);		//Nobody's kept waiting for them while they walk there.
	sWant.Init();
	pWorld->FindBank(0, &sWant);
	AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
	pWorld->FindBank(1, &sWant);
	AssertInt(PTA_Bank, sWant.uiTask);
	AssertTrue(sWant.uiStrength > uiStrength);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Their washing's in a washer while they wait, whatever was left in it having been taken out, and in a dryer after that.  None's left when
// they've done, and all of theirs is clean.
//
//////////////////////////////////////////////////////////////////////////
static void TestWashing(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	CItemStore*				pcItems;
	uint32					uiItem;
	uint32					uiLeft;
	uint16					ui;
	uint8					uiStep;
	int32					iLay;
	int32					iCarried;
	int32					iDirty;

	pWorld = MakePersonTestWorld(3);
	pcItems = pWorld->GetItems();
	pWorld->SetTime(5, 14 * 60);
	for (uiItem = pcItems->GetFirstHeld(pWorld->GetPerson(4)->uiWardrobe); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
	{
		pcItems->SetState(uiItem, (uint8)(pcItems->GetState(uiItem) | ((pcItems->GetKind(uiItem) >= PIT_Own) ? CLOTHES_DIRTY : 0)));
	}
	uiLeft = pcItems->AddLying(PIT_Washing, 0, pWorld->GetPlace(4));
	pcItems->SetOwner(uiLeft, 1);
	AssertTrue(BeginTask(&pWorld, 4, PTA_Laundry, ITEM_NONE));
	iLay = 0;
	iCarried = 0;
	uiStep = 0;
	for (ui = 0; (ui < 200) && (pWorld->GetSteps()->Get(4)->sWant.uiTask == PTA_Laundry); ui++)
	{
		pWorld->NextMinute();
		pWorld->GetSteps()->TakeTurn(4);
		if (pWorld->GetSteps()->Get(4)->sWant.uiTask == PTA_Laundry)
		{
			uiStep = pWorld->GetSteps()->Get(4)->uiStep;
			uiItem = pcItems->FindLying(pWorld->GetPlace(4), PIT_Washing);
			iLay += ((uiItem != ITEM_NONE) && (pcItems->GetOwner(uiItem) == 4)) ? 1 : 0;
			iCarried += (pcItems->FindCarried(4, PIT_Washing) != ITEM_NONE) ? 1 : 0;
			AssertTrue((uiItem == ITEM_NONE) || (pcItems->FindCarried(4, PIT_Washing) == ITEM_NONE) || (pcItems->GetOwner(uiItem) == 1));
		}
	}
	AssertTrue(uiStep >= 16);		//Taken out of the dryer.
	AssertTrue(iLay >= 30);		//Brief steps take two thirds of their minutes.
	AssertTrue(iCarried > 0);
	AssertInt((int)ITEM_NONE, (int)pcItems->FindLying(pWorld->GetPlace(4), PIT_Washing));
	AssertInt((int)ITEM_NONE, (int)pcItems->FindCarried(4, PIT_Washing));
	iDirty = 0;
	for (uiItem = pcItems->GetFirstHeld(pWorld->GetPerson(4)->uiWardrobe); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
	{
		iDirty += ((pcItems->GetKind(uiItem) >= PIT_Own) && ((pcItems->GetState(uiItem) & CLOTHES_DIRTY) != 0)) ? 1 : 0;
	}
	AssertInt(0, iDirty);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a household with more than they need to keep pays off some of what was lent for their home, in one hour of one day of the week.
// Whoever's home is let to them only asks what they'd be lent.
//
//////////////////////////////////////////////////////////////////////////
static void TestSeeingAboutLoan(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SWant					sWant;
	uint32					uiDesk;
	uint16					uiWho;
	uint16					uiHousehold;
	uint16					uiHour;
	uint16					uiDay;
	uint16					uiSecond;
	int32					iKept;
	int32					iTimes;
	int32					iPass;

	pWorld = MakePersonTestWorld(3);
	uiDesk = pWorld->AddOffer(PTA_SeeAboutLoan, TEST_STREET, 46, NEED_NONE, 0);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(4);
	uiWho = psHousehold->uiFirst;
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetNext(uiWho));
	uiSecond = pWorld->GetHouseholds()->GetNext(pWorld->GetHouseholdOf(0)->uiFirst);		//Of another home, as they live alone.
	AssertInt(pWorld->GetPerson(0)->uiHousehold, pWorld->GetPerson(uiSecond)->uiHousehold);
	pWorld->GetHouseholds()->SetLoan(pWorld->GetPerson(0)->uiHousehold, HOME_LOAN_WEEKS * 10);
	pWorld->GetHouseholdOf(0)->iMoney = 100000;
	pWorld->GetHouseholds()->SetLoan(uiHousehold, HOME_LOAN_WEEKS * 10);
	iKept = pWorld->GetHouseholds()->GetWeeksCost(uiHousehold) * LOAN_WEEKS_KEPT;
	psHousehold->iMoney = iKept;
	AssertInt(0, pWorld->GetHouseholds()->GetLoanToPayOff(uiHousehold));
	psHousehold->iMoney = iKept + 45;
	AssertInt(45, pWorld->GetHouseholds()->GetLoanToPayOff(uiHousehold));
	psHousehold->iMoney = iKept + 100000;
	AssertInt(HOME_LOAN_WEEKS * 10, pWorld->GetHouseholds()->GetLoanToPayOff(uiHousehold));

	for (iPass = 0; iPass < 2; iPass++)
	{
		iTimes = 0;
		for (uiDay = 1; uiDay <= 21; uiDay++)
		{
			for (uiHour = 8; uiHour < 20; uiHour++)
			{
				pWorld->SetTime(uiDay, uiHour * 60);
				sWant.Init();
				pWorld->FindLoan(uiWho, &sWant);
				iTimes += (sWant.uiTask == PTA_SeeAboutLoan) ? 1 : 0;
				sWant.Init();
				pWorld->FindLoan(uiSecond, &sWant);
				AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
			}
		}
		AssertInt((iPass == 0) ? 3 : 1, iTimes);		//Once a week, or in three of them.
		if (iPass == 0)
		{
			psHousehold->iMoney = iKept + 45;
			AssertTrue(BeginTask(&pWorld, uiWho, PTA_SeeAboutLoan, uiDesk));
			AssertTrue(PassUntilDone(&pWorld, uiWho, 200));
			AssertInt(HOME_LOAN_WEEKS * 10 - 45, psHousehold->iLoan);
			AssertInt(iKept, psHousehold->iMoney);
			pWorld->GetHouseholds()->SetLoan(uiHousehold, 0);
			psHousehold->iMoney = pWorld->GetHouseholds()->GetWeeksCost(uiHousehold) * RENT_WEEKS_SAVED;
		}
	}
	iKept = psHousehold->iMoney;
	AssertTrue(BeginTask(&pWorld, uiWho, PTA_SeeAboutLoan, uiDesk));
	AssertTrue(PassUntilDone(&pWorld, uiWho, 200));
	AssertInt(iKept, psHousehold->iMoney);
	AssertInt(0, psHousehold->iLoan);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A home with next to nothing is given enough for a week's plain food for each who isn't paid, and one that has some put by isn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestFoodMoney(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	uint16					uiHousehold;
	uint16					uiPost;
	uint16					uiWho;
	int32					iUnpaid;

	pWorld = MakePersonTestWorld(3);
	uiHousehold = pWorld->GetPerson(5)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(5);
	uiPost = pWorld->GetPerson(5)->uiPost;
	pWorld->GetPerson(5)->uiPost = BEHAVIOUR_NONE;
	iUnpaid = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pWorld->GetHouseholds()->GetNext(uiWho))
	{
		iUnpaid += ((pWorld->GetCreature(uiWho)->uiAge != CAG_Old) && !pWorld->GetWork()->IsJob(uiWho)) ? 1 : 0;
	}
	AssertTrue(iUnpaid > 0);
	psHousehold->iMoney = 0;
	AssertInt(iUnpaid * FOOD_MONEY, pWorld->GetHomes()->GetFoodMoney(uiHousehold));
	pWorld->GetHomes()->PassWeek(uiHousehold);
	AssertTrue(psHousehold->iMoney >= iUnpaid * FOOD_MONEY);

	psHousehold->iMoney = psHousehold->uiPeople * FOOD_MONEY * FOOD_WEEKS;
	AssertInt(0, pWorld->GetHomes()->GetFoodMoney(uiHousehold));
	psHousehold->iMoney--;
	AssertInt(iUnpaid * FOOD_MONEY, pWorld->GetHomes()->GetFoodMoney(uiHousehold));

	pWorld->GetCreature(5)->uiAge = CAG_Old;		//They have a pension.
	AssertInt((iUnpaid - 1) * FOOD_MONEY, pWorld->GetHomes()->GetFoodMoney(uiHousehold));
	pWorld->GetCreature(5)->uiAge = CAG_Grown;
	pWorld->GetPerson(5)->uiPost = uiPost;
	AssertInt((iUnpaid - (pWorld->GetWork()->IsJob(5) ? 1 : 0)) * FOOD_MONEY, pWorld->GetHomes()->GetFoodMoney(uiHousehold));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonBelongings(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestThingsOwned();
	TestThingsPawned();
	TestThingsBroughtBack();
	TestThingsBought();
	TestThingsSold();
	TestThingsShared();
	TestThingsOfOnesOwn();
	TestCashBanked();
	TestWashing();
	TestSeeingAboutLoan();
	TestFoodMoney();
	TestCars();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

