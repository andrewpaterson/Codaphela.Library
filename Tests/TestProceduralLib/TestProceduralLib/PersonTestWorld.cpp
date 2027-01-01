#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"


#define TEST_MEAL_PRICE	9


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPersonTestWorld> MakePersonTestWorld(uint32 uiSeed)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = OPMalloc<CPersonTestWorld>(uiSeed);
	ORoot()->Add(pWorld);
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Init(uint32 uiSeed)
{
	static const uint8				auiAges[TEST_PEOPLE] = { CAG_Grown, CAG_Grown, CAG_Child, CAG_Baby, CAG_Grown, CAG_Grown };
	static const STimetableEntry	sWork = { 8 * 60 + 30, 17 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 5 };
	static const STimetableEntry	sSchool = { 9 * 60, 15 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CItemStore>					pItems;
	Ptr<COfferTable>				pOffers;
	SPlace							sPlace;
	uint16							ui;
	uint16							uiOther;
	uint8							uiClothes;

	pItems = OPMalloc<CItemStore>(TEST_PEOPLE, 3, 16);
	pOffers = OPMalloc<COfferTable>(TEST_PEOPLE, TEST_DWELLINGS + 1);

	PreInit();
	CPersonWorld::Init(TEST_PEOPLE, uiSeed, TEST_DWELLINGS, pItems, pOffers);
	muiDiary = 0;
	muiOffice = ITEM_NONE;
	mbServed = true;
	mbCell = true;
	mbPrison = false;
	mbPrisonFar = false;
	mbShotBlocked = false;
	mbSmuggled = false;
	muiWitness = BEHAVIOUR_NONE;
	muiFetcher = BEHAVIOUR_NONE;
	mbOfficeNear = true;
	muiLetByBed = BEHAVIOUR_NONE;
	muiHomeWidth = TEST_HOME_WIDTH;
	muiShelf = ITEM_NONE;
	muiWayIn = WI_Open;
	muiHears = BEHAVIOUR_NONE;
	muiMadeSafe = 0;
	muiChanges = 0;
	muiLeft = 0;
	muiStop = BEHAVIOUR_NONE;
	miMore = 0;
	muiDelivered = 0;
	muiCarHousehold = BEHAVIOUR_NONE;
	muiCarCost = 0;
	mbCarWanted = false;
	muiHurtOneIn = 0;
	muiBeatenOf = 0;
	muiStation = BEHAVIOUR_NONE;
	muiRest = BEHAVIOUR_NONE;
	for (ui = 0; ui < TEST_PEOPLE * PTA_End; ui++)
	{
		mauiMinutes[ui] = 0;
	}
	AddDwelling(0, 3, 400, 4);
	AddDwelling(1, 2, 200, 1);
	AddDwelling(2, 1, 60, 1);
	AddDwelling(3, 0, 0, 1);
	AddDwelling(4, 1, 60, 1);
	AddDwelling(5, 2, 200, 1);
	AddOffer(PTA_EatFromMachine, TEST_STREET, 45, CN_Hunger, 110);
	SetTime(0, 6 * 60);
	for (ui = 0; ui < TEST_PEOPLE; ui++)
	{
		GetCreature(ui)->uiAge = auiAges[ui];
		MakePersonality(ui, BEHAVIOUR_NONE);
		MakeNature(ui);
		sPlace.Init(0, 0);
		GetPerson(ui)->uiWardrobe = mpItems->AddHolder(sPlace, 3, TEST_CLOTHES);
		for (uiClothes = 0; uiClothes < TEST_CLOTHES; uiClothes++)
		{
			mpItems->AddHeld((uint8)(PIT_Own + uiClothes), 0, GetPerson(ui)->uiWardrobe);
		}
	}
	AddHousehold(0, 0, 4, 900);
	AddHousehold(1, 4, 1, 300);
	AddHousehold(3, 5, 1, 50);
	for (ui = 0; ui < 3; ui++)
	{
		Settle(ui);
	}
	for (ui = 0; ui < TEST_PEOPLE; ui++)
	{
		SetPlace(ui, GetCreature(ui)->sHome);
	}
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
	sPlace.Init(TEST_WORK_ALONG, 0);
	GetWork()->Give(0, GetWork()->Add(sPlace, &sWork, 160, PDR_Work, 0));
	GetWork()->Give(5, GetWork()->Add(sPlace, &sWork, 90, PDR_Office, 0));
	sPlace.Init(TEST_SCHOOL_ALONG, 0);
	GetWork()->Give(2, GetWork()->Add(sPlace, &sSchool, 0, PDR_Office, 0));
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::NewTopics(void)
{
	NewTopic<CPersonTestHurt>(PTO_Hurt);
	NewTopic<CPersonTestGrief>(PTO_Grief);
	NewTopic<CPersonTestWork>(PTO_Work);
	NewTopic<CPersonTestCases>(PTO_Cases);
	NewTopic<CPersonTestBurglaries>(PTO_Burglaries);
	NewTopic<CPersonTestWeapons>(PTO_Weapons);
	NewTopic<CPersonTestBelongings>(PTO_Belongings);
	NewTopic<CPersonTestEstate>(PTO_Estate);
	CPersonWorld::NewTopics();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::AddDwelling(uint16 uiDwelling, uint8 uiRung, uint16 uiRent, uint8 uiBeds)
{
	SDwelling*	psDwelling;
	SPlace		sPlace;
	uint16		uiAlong;
	uint16		uiFirst;

	uiAlong = (uint16)(uiDwelling * TEST_HOME_WIDTH);
	psDwelling = mpHouseholds->GetDwelling(uiDwelling);
	psDwelling->uiRung = uiRung;
	psDwelling->uiRent = uiRent;
	psDwelling->uiBeds = uiBeds;
	sPlace.Init(uiAlong, 0);
	mauiLarders[uiDwelling] = mpItems->AddHolder(sPlace, 1, LARDER_ROOM);
	mauiBins[uiDwelling] = mpItems->AddHolder(sPlace, 2, BIN_FULL + 3);

	uiFirst = (uint16)mpOffers->NumOffers();
	AddOffer(PTA_EatAtHome, uiDwelling, uiAlong, CN_Hunger, 160);
	mpOffers->Get(uiFirst)->uiHolder = mauiLarders[uiDwelling];
	mpOffers->Get(uiFirst)->uiItemKind = PIT_Food;
	AddOffer(PTA_Toilet, uiDwelling, uiAlong, CN_Toilet, 255);
	AddOffer(PTA_Shower, uiDwelling, uiAlong, CN_Dirt, 255);
	AddOffer(PTA_Television, uiDwelling, uiAlong, CN_Fun, 90);
	AddOffer(PTA_PlayOnFloor, uiDwelling, uiAlong, CN_Fun, 70);
	for (; uiBeds > 0; uiBeds--)
	{
		AddOffer(PTA_GoToBed, uiDwelling, uiAlong, CN_Tiredness, 240);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonTestWorld::AddOffer(uint16 uiTask, uint16 uiArea, uint16 uiAlong, uint8 uiNeed, uint8 uiAmount)
{
	SOffer	sOffer;
	SPlace	sPlace;

	sPlace.Init(uiAlong, 0);
	sOffer.Init(uiTask, uiArea, sPlace, uiNeed, uiAmount);
	return mpOffers->Add(&sOffer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Class(void)
{
	CPersonWorld::Class();

	U_UInt32Array(mauiLarders, TEST_DWELLINGS);
	U_UInt32Array(mauiBins, TEST_DWELLINGS);
	U_UInt16Array(mauiMinutes, TEST_PEOPLE * PTA_End);
	U_UInt32(muiDiary);
	U_UInt32(muiOffice);
	U_Bool(mbServed);
	U_Bool(mbCell);
	U_Bool(mbPrison);
	U_Bool(mbPrisonFar);
	U_Bool(mbShotBlocked);
	U_Bool(mbSmuggled);
	U_UInt16(muiWitness);
	U_UInt16(muiFetcher);
	U_Bool(mbOfficeNear);
	U_UInt16(muiLetByBed);
	U_UInt32(muiShelf);
	U_UInt8(muiWayIn);
	U_UInt16(muiHears);
	U_UInt16(muiMadeSafe);
	U_UInt16(muiChanges);
	U_UInt32(muiLeft);
	U_UInt16(muiCarHousehold);
	U_UInt16(muiCarCost);
	U_Bool(mbCarWanted);
	U_UInt32(muiHurtOneIn);
	U_UInt8(muiBeatenOf);
	U_UInt16(muiStation);
	U_UInt16(muiRest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Free(void)
{
	CPersonWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonTestWorld::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	return (sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - sTo.uiLow) : (uint16)(sTo.uiLow - sFrom.uiLow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPlace CPersonTestWorld::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	SPlace	sPlace;

	uiMinutes = (uiMinutes > uiAll) ? uiAll : uiMinutes;
	sPlace.Init((sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - uiMinutes) : (uint16)(sFrom.uiLow + uiMinutes), 0);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::IsHome(uint16 uiWho)
{
	return GetPlace(uiWho).Is(GetCreature(uiWho)->sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// Those at work see to themselves there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::LookAround(uint16 uiWho, CChooser* pcChooser)
{
	if (mbServed || !GetWork()->IsDue(uiWho, 0) || (GetDistance(uiWho, GetPlace(uiWho), GetWork()->Get(GetPerson(uiWho)->uiPost)->sPlace) > TEST_HOME_WIDTH))
	{
		CPersonWorld::LookAround(uiWho, pcChooser);
	}
	pcChooser->LookIn(TEST_STREET);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	switch (uiAt)
	{
	case PAT_Shop:
	case PAT_Goods:
		psAt->sPlace.Init(TEST_SHOP_ALONG, 0);
		return true;
	case PAT_Larder:
	case PAT_Wardrobe:
	case PAT_Bin:
	case PAT_Bins:
	case PAT_Washer:
	case PAT_Outside:
		psAt->sPlace = GetCreature(uiWho)->sHome;
		return true;
	case PAT_PrisonSeat:
	case PAT_PrisonYard:
	case PAT_Booth:
	case PAT_BoothInside:
		psAt->sPlace.Init(TEST_PRISON_ALONG, 0);
		return true;
	case PAT_Back:
		psAt->sPlace = GetPlace(uiWho);
		psAt->sPlace.uiLow = (uint16)(psAt->sPlace.uiLow + ((psAt->sPlace.uiLow == GetPlace(GetThem(uiWho)).uiLow) ? TEST_BACK_FAR : 0));
		return true;
	case PAT_Stop:
		psAt->sPlace.Init(muiStop, 0);
		return muiStop != BEHAVIOUR_NONE;
	default:
		return CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Deliver(uint16 uiWho)
{
	CPersonWorld::Deliver(uiWho);
	muiDelivered++;
}
bool CPersonTestWorld::IsMore(uint16 uiWho) { return miMore-- > 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonTestWorld::GetPrice(uint32 uiOffer)
{
	switch (mpOffers->Get(uiOffer)->uiTask)
	{
	case PTA_EatFromMachine:
		return TEST_MEAL_PRICE;
	case PTA_Drink:
	case PTA_PlayCards:
	case PTA_PlayRoulette:
	case PTA_PlayBandit:
	case PTA_BatheOut:
		return TEST_TREAT_PRICE;
	case PTA_SeeMedic:
	case PTA_LieInWard:
		return TEST_MEDIC_PRICE;
	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::IsServed(uint16 uiWho)
{
	return mbServed && GetWork()->IsAtPost(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What they go out in is one more thing to wash.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::DressFor(uint16 uiWho, uint8 uiDress)
{
	uint32	uiItem;

	if (IsDressForOut(uiDress))
	{
		for (uiItem = mpItems->GetFirstHeld(GetPerson(uiWho)->uiWardrobe); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
		{
			if ((mpItems->GetState(uiItem) & CLOTHES_DIRTY) == 0)
			{
				mpItems->SetState(uiItem, CLOTHES_DIRTY);
				break;
			}
		}
	}
	return CPersonWorld::DressFor(uiWho, uiDress);
}


//////////////////////////////////////////////////////////////////////////
//
// By day.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonTestWork::FindOffice(uint16 uiWho)
{
	return ((mpcWorld->GetMinuteOfDay() > 9 * 60) && (mpcWorld->GetMinuteOfDay() < 16 * 60)) ? ((CPersonTestWorld*)mpcWorld)->muiOffice : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWork::IsOfficeNear(uint16 uiWho) { return ((CPersonTestWorld*)mpcWorld)->mbOfficeNear; }


//////////////////////////////////////////////////////////////////////////
//
// The first there is along the street.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonTestWorld::FindOffer(uint16 uiWho, uint16 uiTask)
{
	uint32	uiOffer;

	for (uiOffer = mpOffers->GetFirst(TEST_STREET); uiOffer != ITEM_NONE; uiOffer = mpOffers->GetNext(uiOffer))
	{
		if ((mpOffers->Get(uiOffer)->uiTask == GetTaskOffered(uiTask)) && MayTake(uiWho, uiOffer))
		{
			return uiOffer;
		}
	}
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonTestWorld::FindCompanion(uint16 uiWho)
{
	uint16	ui;

	for (ui = 0; ui < TEST_PEOPLE; ui++)
	{
		if ((ui != uiWho) && (GetTaskOf(ui) == GetTaskOf(uiWho)) && GetPlace(ui).Is(GetPlace(uiWho)))
		{
			return ui;
		}
	}
	return BEHAVIOUR_NONE;
}


bool CPersonTestCases::FindCell(uint16 uiWho, SPlace* psDest, bool bPrison)
{
	psDest->Init(bPrison ? TEST_PRISON_ALONG : TEST_CELL_ALONG, 0);
	return bPrison ? ((CPersonTestWorld*)mpcWorld)->mbPrison : ((CPersonTestWorld*)mpcWorld)->mbCell;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestCases::CanBringThere(uint16, SPlace) { return !((CPersonTestWorld*)mpcWorld)->mbPrisonFar; }
bool CPersonTestWeapons::IsShotClear(uint16, uint16) { return !((CPersonTestWorld*)mpcWorld)->mbShotBlocked; }
bool CPersonTestWeapons::IsRegistered(uint32) { return !((CPersonTestWorld*)mpcWorld)->mbSmuggled; }
uint16 CPersonTestCases::FindWitness(uint16 uiWho, uint16 uiAgainst) { return ((uiWho != ((CPersonTestWorld*)mpcWorld)->muiWitness) && (uiAgainst != ((CPersonTestWorld*)mpcWorld)->muiWitness)) ? ((CPersonTestWorld*)mpcWorld)->muiWitness : (uint16)BEHAVIOUR_NONE; }
uint16 CPersonTestCases::FindFetcher(SPlace) { return ((CPersonTestWorld*)mpcWorld)->muiFetcher; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::IsLetByBed(uint16 uiDwelling) { return uiDwelling == muiLetByBed; }


bool CPersonTestWorld::FindDwellingPlace(uint16 uiDwelling, SPlace* psDest)
{
	psDest->Init((uint16)(uiDwelling * muiHomeWidth), 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The larder and the bin are the home's.
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Settle(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psHousehold->uiLarder = mauiLarders[psHousehold->uiDwelling];
	psHousehold->uiBin = mauiBins[psHousehold->uiDwelling];
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		GetCreature(uiWho)->sHome.Init((uint16)(psHousehold->uiDwelling * TEST_HOME_WIDTH), 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTestWorld::Pass(uint16 uiMinutes)
{
	uint16	ui;
	int		iTask;

	for (; uiMinutes > 0; uiMinutes--)
	{
		NextMinute();
		for (ui = 0; ui < TEST_PEOPLE; ui++)
		{
			TakeTurn(ui);
			iTask = GetTaskOf(ui);
			muiDiary = muiDiary * 1664525 + (uint32)(iTask + 1) * 7 + GetPlace(ui).uiLow;
			if ((iTask >= 0) && (iTask < PTA_End))
			{
				mauiMinutes[ui * PTA_End + iTask]++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// -1 if they're free.
//
//////////////////////////////////////////////////////////////////////////
int CPersonTestWorld::GetTaskOf(uint16 uiWho)
{
	return mcSteps.IsFree(uiWho) ? -1 : (int)mcSteps.Get(uiWho)->sWant.uiTask;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonTestWorld::GetMinutes(uint16 uiWho, uint16 uiTask)
{
	return mauiMinutes[uiWho * PTA_End + uiTask];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestBelongings::GetTerms(uint8 uiThing, SThingTerms* psDest)
{
	static const SThingTerms	asTerms[TEST_THINGS] =
	{
		{120, TZ_Pocket, true, WE_None}, {240, TZ_Armful, false, WE_None}, {4000, TZ_Vanload, false, WE_None}, {480, TZ_Armful, false, WE_None}, {100, TZ_Pocket, false, WE_None},
		{20, TZ_Pocket, true, WE_Pipe}, {40, TZ_Pocket, true, WE_Knife}, {400, TZ_Pocket, true, WE_Pistol}, {900, TZ_Armful, true, WE_Shotgun}, {2500, TZ_Armful, true, WE_Automatic},
	};

	if (uiThing >= TEST_THINGS)
	{
		return false;
	}
	*psDest = asTerms[uiThing];
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestBelongings::IsFor(uint16 uiWho, uint8 uiThing) { return uiThing < TEST_CROWN; }
uint32 CPersonTestBelongings::FindShelf(SPlace sPlace) { return ((CPersonTestWorld*)mpcWorld)->muiShelf; }
uint32 CPersonTestBelongings::FindShelfOf(uint16) { return ((CPersonTestWorld*)mpcWorld)->muiShelf; }
uint8 CPersonTestBurglaries::FindWayIn(SCrime*) { return ((CPersonTestWorld*)mpcWorld)->muiWayIn; }
uint16 CPersonTestBurglaries::FindWhoHears(SCrime*) { return ((CPersonTestWorld*)mpcWorld)->muiHears; }
void CPersonTestBurglaries::MakeSafe(uint16, uint16) { ((CPersonTestWorld*)mpcWorld)->muiMadeSafe++; }
void CPersonTestBelongings::Changed(uint16 uiHousehold) { ((CPersonTestWorld*)mpcWorld)->muiChanges++; }
void CPersonTestBelongings::HomeLeft(uint16 uiDwelling) { ((CPersonTestWorld*)mpcWorld)->muiLeft |= (uint32)1 << uiDwelling; }


//////////////////////////////////////////////////////////////////////////
//
// One car, which whoever has it has to sell once they've no money.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonTestWorld::GetCarCost(uint16 uiHousehold) { return (uiHousehold == muiCarHousehold) ? muiCarCost : (uint16)0; }
bool CPersonTestWorld::IsCarToSell(uint16 uiHousehold) { return (uiHousehold == muiCarHousehold) && (GetHouseholds()->Get(uiHousehold)->iMoney < TEST_CAR_PRICE); }
bool CPersonTestWorld::IsTimeToBuyCar(uint16 uiHousehold) { return mbCarWanted && (muiCarHousehold == BEHAVIOUR_NONE) && (GetHouseholds()->Get(uiHousehold)->iMoney >= TEST_CAR_PRICE); }
bool CPersonTestWorld::SellCar(uint16 uiWho)
{
	if (muiCarHousehold != GetPerson(uiWho)->uiHousehold)
	{
		return false;
	}
	muiCarHousehold = BEHAVIOUR_NONE;
	GetHouseholds()->Earn(GetPerson(uiWho)->uiHousehold, TEST_CAR_PRICE / 2);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestWorld::BuyCar(uint16 uiWho)
{
	if ((muiCarHousehold != BEHAVIOUR_NONE) || !GetHouseholds()->Spend(GetPerson(uiWho)->uiHousehold, TEST_CAR_PRICE))
	{
		return false;
	}
	muiCarHousehold = GetPerson(uiWho)->uiHousehold;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool BeginTask(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiTask, uint32 uiOffer)
{
	SWant	sWant;

	sWant.Init(uiTask, 50, uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	return pcWorld->GetSteps()->Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Until they've finished what they're at, or uiMost minutes have gone by.  Whether they have.
//
//////////////////////////////////////////////////////////////////////////
bool PassUntilDone(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiMost)
{
	uint16	ui;

	for (ui = 0; ui < uiMost; ui++)
	{
		pcWorld->NextMinute();
		if (pcWorld->GetSteps()->TakeTurn(uiWho) != ST_Doing)
		{
			return pcWorld->GetSteps()->IsFree(uiWho);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonTestHurt::GetOneIn(uint16) { return ((CPersonTestWorld*)mpcWorld)->muiHurtOneIn; }
uint8 CPersonTestWeapons::GetBeatenOf(void) { return ((CPersonTestWorld*)mpcWorld)->muiBeatenOf; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestEstate::FindOutside(uint16 uiDwelling, SPlace* psDest)
{
	psDest->Init((uint16)(uiDwelling * TEST_HOME_WIDTH + 1), 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestEstate::FindStation(uint16, SPlace* psDest)
{
	psDest->Init(((CPersonTestWorld*)mpcWorld)->muiStation, 0);
	return ((CPersonTestWorld*)mpcWorld)->muiStation != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTestGrief::FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest)
{
	CPersonTestWorld*	pcWorld;

	pcWorld = (CPersonTestWorld*)mpcWorld;
	psDest->Init(pcWorld->muiRest, 0);
	return pcWorld->muiRest != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that's done about somebody else.
//
//////////////////////////////////////////////////////////////////////////
bool BeginAbout(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiTask, uint16 uiThem)
{
	SWant	sWant;

	sWant.Init(uiTask, 200, ITEM_NONE, BL_Duty, PDU_Chance, uiThem);
	return pcWorld->GetSteps()->Begin(uiWho, &sWant);
}
