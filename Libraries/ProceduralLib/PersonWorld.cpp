/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/HashOf.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "PersonWorld.h"


#define BABY_STRENGTH	215		//Of taking a baby to a nursery: before work or another child's school, as it can't be left by itself.
#define DUE_SOON		150		//Minutes: long enough to take a child to school and not be late.
#define FETCH_SOONER	10		//Minutes before a child's out of school that somebody means to be there,
#define FETCH_LATER		45		//and after it that a child comes home alone.
#define SERVED_LEVEL	150		//What a place that has everything keeps their needs at.
#define SHORT_OF_MONEY	60
#define LIES_AWAKE		8		//Whoever sleeps badly is a little less rested, once in so many minutes.
#define YEAR_DAYS			336		//From one birthday to the next.


const char* const gaszPersonDuties[] =
{
	"it's a working day",
	"it's a school day",
	"they've no work",
	"they're not well",
	"they're short of money",
	"their hair wants cutting",
	"it's their day to pray",
	"it was there for the taking",
	"they saw what was done",
	"the police want them",
	"they've been caught",
	"they're moving house",
	"there's something they'd like to have",
	"there's money to see to",
	"there's a car to see to",
	"there's something lying there",
	"the police have something they lost",
	"there's something they've no use for",
	"it's somebody's birthday",
	"it was only lent to them",
	"a friend has something they'd like to use",
	"there's something to mend",
	"somebody's very ill",
	"they're badly hurt",
	"somebody needs them",
	"somebody has died",
	"they're grieving",
	"they're out to take what isn't theirs",
	"somebody's robbing them",
	"somebody's gone off with something",
	"somebody they're fond of is in prison",
	"there's a fight",
	"there's little to eat",
	"the bin's full",
	"there's nothing clean",
	"it's a mess",
	"a child's to be taken to school or the nursery",
	"a child's to be fetched",
};

static_assert(sizeof(gaszPersonDuties) / sizeof(gaszPersonDuties[0]) == PDU_Chore + PCH_Num, "There's one for each EPersonDuty, and for each EPersonChore after them.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPerson::Init(void)
{
	uiScales = 0;
	uiHabits = 0;
	uiColour = 0;
	uiDress = PDR_Home;
	uiHousehold = BEHAVIOUR_NONE;
	uiPost = BEHAVIOUR_NONE;
	uiWardrobe = ITEM_NONE;
	uiWorn = ITEM_NONE;
	uiSmoked = 0;
	uiAtPost = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The areas of the offers are the dwellings, and then the town's.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Init(uint16 uiWhos, uint32 uiSeed, uint16 uiDwellings, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers)
{
	Ptr<CHouseholds>	pHouseholds;
	uint16				ui;

	pHouseholds = OPMalloc<CHouseholds>(uiDwellings, uiWhos);

	PreInit();
	CCreatureWorld::Init(uiWhos, uiSeed, pItems, pOffers);
	mpHouseholds = pHouseholds;
	MakeTopics();
	masPeople.Init();
	masPeople.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		masPeople.Get(ui)->Init();
	}
	masDead.Init();
	mpcCrimes->Start();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A world that has more to say about one of them makes its own before these, and there's one of each.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::NewTopics(void)
{
	mpcHurt = (mpcHurt == NULL) ? NewMalloc<CPersonHurt>() : mpcHurt;
	mpcLending = (mpcLending == NULL) ? NewMalloc<CPersonLending>() : mpcLending;
	mpcInquiries = (mpcInquiries == NULL) ? NewMalloc<CPersonInquiries>() : mpcInquiries;
	mpcFights = (mpcFights == NULL) ? NewMalloc<CPersonFights>() : mpcFights;
	mpcPrison = (mpcPrison == NULL) ? NewMalloc<CPersonPrison>() : mpcPrison;
	mpcGangs = (mpcGangs == NULL) ? NewMalloc<CPersonGangs>() : mpcGangs;
	mpcFeuds = (mpcFeuds == NULL) ? NewMalloc<CPersonFeuds>() : mpcFeuds;
	mpcGrief = (mpcGrief == NULL) ? NewMalloc<CPersonGrief>() : mpcGrief;
	mpcLosing = (mpcLosing == NULL) ? NewMalloc<CPersonLosing>() : mpcLosing;
	mpcCouples = (mpcCouples == NULL) ? NewMalloc<CPersonCouples>() : mpcCouples;
	mpcBelongings = (mpcBelongings == NULL) ? NewMalloc<CPersonBelongings>() : mpcBelongings;
	mpcWeapons = (mpcWeapons == NULL) ? NewMalloc<CPersonWeapons>() : mpcWeapons;
	mpcWork = (mpcWork == NULL) ? NewMalloc<CPersonWork>() : mpcWork;
	mpcCases = (mpcCases == NULL) ? NewMalloc<CPersonCases>() : mpcCases;
	mpcStandOffs = (mpcStandOffs == NULL) ? NewMalloc<CPersonStandOffs>() : mpcStandOffs;
	mpcCrimes = (mpcCrimes == NULL) ? NewMalloc<CPersonCrimes>() : mpcCrimes;
	mpcStealing = (mpcStealing == NULL) ? NewMalloc<CPersonStealing>() : mpcStealing;
	mpcBurglaries = (mpcBurglaries == NULL) ? NewMalloc<CPersonBurglaries>() : mpcBurglaries;
	mpcJobs = (mpcJobs == NULL) ? NewMalloc<CPersonJobs>() : mpcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MakeTopics(void)
{
	NewTopics();
	mpcHurt->Init(this);
	mpcLending->Init(this);
	mpcInquiries->Init(this);
	mpcFights->Init(this);
	mpcPrison->Init(this);
	mpcGangs->Init(this);
	mpcFeuds->Init(this);
	mpcGrief->Init(this);
	mpcLosing->Init(this);
	mpcCouples->Init(this);
	mpcBelongings->Init(this);
	mpcWeapons->Init(this);
	mpcWork->Init(this);
	mpcCases->Init(this);
	mpcStandOffs->Init(this);
	mpcCrimes->Init(this);
	mpcStealing->Init(this);
	mpcBurglaries->Init(this);
	mpcJobs->Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::KillTopics(void)
{
	SafeKill(mpcJobs);
	SafeKill(mpcBurglaries);
	SafeKill(mpcStealing);
	SafeKill(mpcCrimes);
	SafeKill(mpcStandOffs);
	SafeKill(mpcCases);
	SafeKill(mpcWork);
	SafeKill(mpcWeapons);
	SafeKill(mpcBelongings);
	SafeKill(mpcCouples);
	SafeKill(mpcLosing);
	SafeKill(mpcGrief);
	SafeKill(mpcFeuds);
	SafeKill(mpcGangs);
	SafeKill(mpcPrison);
	SafeKill(mpcFights);
	SafeKill(mpcInquiries);
	SafeKill(mpcLending);
	SafeKill(mpcHurt);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WriteTopics(CFileWriter* pcFile)
{
	ReturnOnFalse(mpcHurt->Write(pcFile));
	ReturnOnFalse(mpcLending->Write(pcFile));
	ReturnOnFalse(mpcInquiries->Write(pcFile));
	ReturnOnFalse(mpcFights->Write(pcFile));
	ReturnOnFalse(mpcPrison->Write(pcFile));
	ReturnOnFalse(mpcGangs->Write(pcFile));
	ReturnOnFalse(mpcFeuds->Write(pcFile));
	ReturnOnFalse(mpcGrief->Write(pcFile));
	ReturnOnFalse(mpcLosing->Write(pcFile));
	ReturnOnFalse(mpcCouples->Write(pcFile));
	ReturnOnFalse(mpcWork->Write(pcFile));
	ReturnOnFalse(mpcCases->Write(pcFile));
	ReturnOnFalse(mpcCrimes->Write(pcFile));
	ReturnOnFalse(mpcStealing->Write(pcFile));
	ReturnOnFalse(mpcJobs->Write(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::ReadTopics(CFileReader* pcFile)
{
	ReturnOnFalse(mpcHurt->Read(pcFile));
	ReturnOnFalse(mpcLending->Read(pcFile));
	ReturnOnFalse(mpcInquiries->Read(pcFile));
	ReturnOnFalse(mpcFights->Read(pcFile));
	ReturnOnFalse(mpcPrison->Read(pcFile));
	ReturnOnFalse(mpcGangs->Read(pcFile));
	ReturnOnFalse(mpcFeuds->Read(pcFile));
	ReturnOnFalse(mpcGrief->Read(pcFile));
	ReturnOnFalse(mpcLosing->Read(pcFile));
	ReturnOnFalse(mpcCouples->Read(pcFile));
	ReturnOnFalse(mpcWork->Read(pcFile));
	ReturnOnFalse(mpcCases->Read(pcFile));
	ReturnOnFalse(mpcCrimes->Read(pcFile));
	ReturnOnFalse(mpcStealing->Read(pcFile));
	ReturnOnFalse(mpcJobs->Read(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Class(void)
{
	CCreatureWorld::Class();

	U_Unknown(CArrayTemplate<SPerson>, masPeople);
	U_Unknown(CArrayTemplate<SDead>, masDead);
	U_Pointer(mpcHurt);
	U_Pointer(mpcLending);
	U_Pointer(mpcInquiries);
	U_Pointer(mpcFights);
	U_Pointer(mpcPrison);
	U_Pointer(mpcGangs);
	U_Pointer(mpcFeuds);
	U_Pointer(mpcGrief);
	U_Pointer(mpcLosing);
	U_Pointer(mpcCouples);
	U_Pointer(mpcBelongings);
	U_Pointer(mpcWeapons);
	U_Pointer(mpcWork);
	U_Pointer(mpcCases);
	U_Pointer(mpcStandOffs);
	U_Pointer(mpcCrimes);
	U_Pointer(mpcStealing);
	U_Pointer(mpcBurglaries);
	U_Pointer(mpcJobs);
	M_Pointer(mpHouseholds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Free(void)
{
	KillTopics();
	masDead.Kill();
	masPeople.Kill();
	CCreatureWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CCreatureWorld::Save(pcFile));
	ReturnOnFalse(WriteTopics(pcFile));
	ReturnOnFalse(masPeople.Write(pcFile));
	return masDead.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Load(CObjectReader* pcFile)
{
	MakeTopics();
	ReturnOnFalse(CCreatureWorld::Load(pcFile));
	ReturnOnFalse(ReadTopics(pcFile));
	ReturnOnFalse(masPeople.Read(pcFile));
	ReturnOnFalse(masDead.Read(pcFile));
	mpcCrimes->Start();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPerson* CPersonWorld::GetPerson(uint16 uiWho) { return masPeople.Get(uiWho); }
CHouseholds* CPersonWorld::GetHouseholds(void) { return &mpHouseholds; }
CPersonJobs* CPersonWorld::GetJobs(void) { return mpcJobs; }
CPersonBurglaries* CPersonWorld::GetBurglaries(void) { return mpcBurglaries; }
CPersonStealing* CPersonWorld::GetStealing(void) { return mpcStealing; }
CPersonCrimes* CPersonWorld::GetCrimes(void) { return mpcCrimes; }
CPersonStandOffs* CPersonWorld::GetStandOffs(void) { return mpcStandOffs; }
CPersonCases* CPersonWorld::GetCases(void) { return mpcCases; }
CPersonWork* CPersonWorld::GetWork(void) { return mpcWork; }
CPersonWeapons* CPersonWorld::GetWeapons(void) { return mpcWeapons; }
CPersonBelongings* CPersonWorld::GetBelongings(void) { return mpcBelongings; }
CPersonCouples* CPersonWorld::GetCouples(void) { return mpcCouples; }
CPersonLosing* CPersonWorld::GetLosing(void) { return mpcLosing; }
CPersonGrief* CPersonWorld::GetGrief(void) { return mpcGrief; }
CPersonFeuds* CPersonWorld::GetFeuds(void) { return mpcFeuds; }
CPersonGangs* CPersonWorld::GetGangs(void) { return mpcGangs; }
CPersonPrison* CPersonWorld::GetPrison(void) { return mpcPrison; }
CPersonFights* CPersonWorld::GetFights(void) { return mpcFights; }
CPersonInquiries* CPersonWorld::GetInquiries(void) { return mpcInquiries; }
CPersonLending* CPersonWorld::GetLending(void) { return mpcLending; }
CPersonHurt* CPersonWorld::GetHurt(void) { return mpcHurt; }
SHousehold* CPersonWorld::GetHouseholdOf(uint16 uiWho) { return mpHouseholds->Get(GetPerson(uiWho)->uiHousehold); }
//////////////////////////////////////////////////////////////////////////
//
// The rest of what they're like, and their habits.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MakeNature(uint16 uiWho)
{
	SPerson*	psPerson;
	int16		iChance;
	uint8		ui;

	psPerson = GetPerson(uiWho);
	psPerson->uiScales = 0;
	for (ui = 0; ui < PSC_Num; ui++)
	{
		iChance = Random(0, 99);
		if (iChance >= 60)
		{
			psPerson->uiScales = SetScaleSide(psPerson->uiScales, ui, (iChance < 80) ? SS_First : SS_Second);
		}
	}
	psPerson->uiHabits = 0;
	if (GetCreature(uiWho)->uiAge >= CAG_Grown)
	{
		//One at a time, as which of a line's calls is made first isn't settled.
		psPerson->uiHabits |= (Random(0, 99) < 35) ? HABIT_SMOKES : 0;
		psPerson->uiHabits |= (Random(0, 99) < 25) ? HABIT_DRINKS : 0;
		psPerson->uiHabits |= (Random(0, 99) < 12) ? HABIT_GAMBLES : 0;
		psPerson->uiHabits |= (Random(0, 99) < ((GetCreature(uiWho)->uiAge == CAG_Old) ? 35 : 10)) ? HABIT_PRAYS : 0;
	}
	psPerson->uiSmoked = (uint16)(muiNow - Random(0, SMOKE_EACH));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::AddHousehold(uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney)
{
	uint16	uiHousehold;
	uint8	ui;

	uiHousehold = mpHouseholds->Add(uiDwelling, uiFirst, uiPeople, iMoney);
	mpHouseholds->Get(uiHousehold)->uiLooked = (uint8)(uiHousehold % BUY_DAYS);
	GetBelongings()->AddHolders(uiHousehold);
	for (ui = 0; ui < uiPeople; ui++)
	{
		GetPerson((uint16)(uiFirst + ui))->uiHousehold = uiHousehold;
		GetCreature((uint16)(uiFirst + ui))->uiHome = uiDwelling;
	}
	return uiHousehold;
}


//////////////////////////////////////////////////////////////////////////
//
// Rent's due at midnight as a week begins, each household's in its own minute so
// that it isn't all at once.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::NextMinute(void)
{
	uint32	ui;

	CCreatureWorld::NextMinute();
	GetStandOffs()->Pass();
	GetCases()->Pass();
	GetJobs()->Pass();
	GetCrimes()->Pass();
	GetPrison()->Pass();
	GetFights()->Pass();
	GetLosing()->PassLosing();
	GetLosing()->PassLost();
	GetLending()->Pass();
	GetHurt()->Pass();
	GetGrief()->Pass();
	PassNewcomers();
	GetGangs()->Pass();
	GetFeuds()->Pass();
	GetInquiries()->Pass();
	if ((muiDay % DAYS_IN_WEEK == 0) && (muiDay != 0))
	{
		for (ui = muiMinute; ui < mpHouseholds->NumHouseholds(); ui += MINUTES_IN_DAY)
		{
			PassWeek((uint16)ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's asked of whoever can't do anything, or isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::StartTurn(uint16 uiWho)
{
	if (GetCreature(uiWho)->uiLife != CLF_Well)
	{
		mpSteps->TakeTurn(this, uiWho);
		GetPerson(uiWho)->uiAtPost = muiNow;		//Nobody counts it against them.
		return false;
	}
	GetHurt()->PassDanger(uiWho);
	if (GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return false;
	}
	GetCases()->Chase(uiWho);
	return CCreatureWorld::StartTurn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's called to a crime, or for one, sees to it at once.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EndTurn(uint16 uiWho)
{
	if (GetCases()->IsCalled(uiWho))
	{
		Decide(uiWho);
	}
	Claim(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What they owe a friend, the rent, what a car costs them, and whether they stay where they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassWeek(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	ERentWeek	eRent;
	int32		iBefore;
	uint16		uiWho;
	uint8		ui;

	psHousehold = mpHouseholds->Get(uiHousehold);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		return;
	}
	for (ui = 0; ui < PCH_Num; ui++)
	{
		if (IsMinutePast(muiNow, psHousehold->auiClaimed[ui]))
		{
			psHousehold->auiClaimed[ui] = muiNow;		//The minutes' numbers go round in some weeks, and it'd be ahead of them.
		}
	}
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (GetCreature(uiWho)->uiAge == CAG_Old)
		{
			mpHouseholds->Earn(uiHousehold, PENSION);
			MoneyMoved(uiHousehold, uiWho, PENSION, MW_City);
		}
	}
	GetBelongings()->SellPledges(uiHousehold);
	Repay(uiHousehold);
	if ((psHousehold->iMoney < (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent) && (psHousehold->uiWeeksOwed != 0))
	{
		Borrow(uiHousehold);
	}
	iBefore = psHousehold->iMoney;
	eRent = mpHouseholds->PayRent(uiHousehold);
	MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Landlord);
	iBefore = psHousehold->iMoney;
	eRent = mpHouseholds->PayLoan(uiHousehold) ? eRent : RW_MustGo;
	MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Bank);
	iBefore = psHousehold->iMoney;
	mpHouseholds->SpendMost(uiHousehold, GetCarCost(uiHousehold));
	MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Repairers);
	PayDebt(uiHousehold);
	GetHurt()->PayCare(uiHousehold);
	if (eRent == RW_MustGo)
	{
		MoveHome(uiHousehold, false);
	}
	else if (eRent == RW_CanMoveUp)
	{
		MoveHome(uiHousehold, true);
	}
	else if (!MoveNearer(uiHousehold))
	{
		LiveWell(uiHousehold);
	}
	GetCouples()->LetBed(uiHousehold);
	iBefore = GetFoodMoney(uiHousehold);		//After the rent, which would have had it.
	if (iBefore > 0)
	{
		mpHouseholds->Earn(uiHousehold, iBefore);
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iBefore, MW_City);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the town gives those who have next to nothing, for each of them that nobody pays: whoever has no work, and the children.
// Prisons feed their own.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetFoodMoney(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;
	int32		iFood;

	psHousehold = mpHouseholds->Get(uiHousehold);
	if (psHousehold->iMoney >= (int32)psHousehold->uiPeople * FOOD_MONEY * FOOD_WEEKS)
	{
		return 0;
	}
	iFood = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		iFood += ((GetCreature(uiWho)->uiAge == CAG_Old) || GetWork()->IsJob(uiWho) || GetPrison()->IsIn(uiWho)) ? 0 : FOOD_MONEY;
	}
	return iFood;
}


//////////////////////////////////////////////////////////////////////////
//
// How much they have over what anybody would want put by.  0 or less for most.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetPlenty(uint16 uiHousehold)
{
	return mpHouseholds->Get(uiHousehold)->iMoney - mpHouseholds->GetWeeksCost(uiHousehold) * PLENTY_RENTS - PLENTY_MONEY;
}


//////////////////////////////////////////////////////////////////////////
//
// The thrifty do, by whoever's first of them, if there's a better one than theirs to be had.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsSavingForHome(uint16 uiHousehold)
{
	uint16	uiFirst;

	uiFirst = mpHouseholds->Get(uiHousehold)->uiFirst;
	return (uiFirst != BEHAVIOUR_NONE) && (GetScaleSide(GetPerson(uiFirst)->uiScales, PSC_Thrifty) == SS_First) && (mpHouseholds->FindOnLadder(uiHousehold, true) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Better food and clothes, and whatever else those with plenty buy, which nobody's seen going for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LiveWell(uint16 uiHousehold)
{
	int32	iSpent;

	if (IsTimeToBuyCar(uiHousehold) || IsSavingForHome(uiHousehold))
	{
		return;		//They keep it for that.
	}
	iSpent = GetPlenty(uiHousehold) / PLENTY_PART;
	if ((iSpent > 0) && mpHouseholds->Spend(uiHousehold, iSpent))
	{
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iSpent, MW_Shops);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A week's rent, from the friend of one of them whose household can best spare
// it.  It's a tie from then on, one way and the other.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Borrow(uint16 uiHousehold)
{
	SHousehold*		psHousehold;
	SHousehold*		psFriends;
	SCreatureTie*	psTie;
	uint16			uiRent;
	uint16			uiWho;
	uint8			uiTie;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiRent = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || (psTie->uiKind == PTI_Owes) || (psTie->uiKind == CTI_Partner) || (psTie->uiKind == CTI_Family) || (GetPerson(psTie->uiWho)->uiHousehold == uiHousehold) || (GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE) || (mpTies->GetFeeling(psTie->uiWho, uiWho) < TIE_LIKED))
			{
				continue;
			}
			psFriends = GetHouseholdOf(psTie->uiWho);
			if ((psFriends->iMoney >= (int32)uiRent * 4) && mpHouseholds->Spend(GetPerson(psTie->uiWho)->uiHousehold, uiRent))
			{
				mpHouseholds->Earn(uiHousehold, uiRent);
				mpTies->Add(psTie->uiWho, uiWho, PTI_IsOwed, mpTies->GetFeeling(psTie->uiWho, uiWho), PTR_Favour, muiDay);
				psTie->uiKind = PTI_Owes;
				mpTies->Change(uiWho, psTie->uiWho, 10, PTR_Favour, muiDay);
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What was borrowed was a week's rent, and is given back when they've two.
// A friend who isn't paid likes them less each week.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Repay(uint16 uiHousehold)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiRent;
	uint16			uiWho;
	uint8			uiTie;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiRent = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiKind != PTI_Owes) || (GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE))		//They may be leaving the town.
			{
				continue;
			}
			if ((psHousehold->iMoney >= (int32)uiRent * 2) && mpHouseholds->Spend(uiHousehold, uiRent))
			{
				mpHouseholds->Earn(GetPerson(psTie->uiWho)->uiHousehold, uiRent);
				psTie->uiKind = PTI_Friend;
				mpTies->Add(psTie->uiWho, uiWho, PTI_Friend, mpTies->GetFeeling(psTie->uiWho, uiWho), PTR_Favour, muiDay);
				mpTies->Change(psTie->uiWho, uiWho, 10, PTR_Favour, muiDay);
			}
			else
			{
				mpTies->Change(psTie->uiWho, uiWho, -8, PTR_Unpaid, muiDay);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up the ladder or down it, if there's a home for them there that nobody's about to move to.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MoveHome(uint16 uiHousehold, bool bUp)
{
	uint16	uiDwelling;

	uiDwelling = mpHouseholds->FindOnLadder(uiHousehold, bUp);
	if ((uiDwelling != BEHAVIOUR_NONE) && !GetCouples()->IsPromised(uiDwelling))
	{
		MoveTo(uiHousehold, uiDwelling);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The town puts what's theirs in the home they have now, and says where it
// is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Settle(uint16 uiHousehold)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere that isn't gone into yet looks after whoever's in it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassMinute(uint16 uiWho)
{
	SCreature*	psCreature;
	uint8		ui;

	CCreatureWorld::PassMinute(uiWho);
	if (GetJobs()->SleepsBadly(uiWho) && IsAsleep(uiWho) && (muiMinute % LIES_AWAKE == uiWho % LIES_AWAKE))
	{
		GetCreature(uiWho)->auiLevels[CN_Tiredness] = LowerNeed(GetCreature(uiWho)->auiLevels[CN_Tiredness], 1);
	}
	GetGrief()->LeaveToGrieve(uiWho);
	if (GetWork()->IsWorking(uiWho) || (GetWork()->IsJob(uiWho) && ((GetCreature(uiWho)->uiUnwell != 0) || GetGrief()->StaysHome(uiWho))))
	{
		GetPerson(uiWho)->uiAtPost = muiNow;		//Nobody counts it against them that they're ill or grieving.
	}
	if ((GetCreature(uiWho)->uiAge >= CAG_Teen) && (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && IsHome(uiWho) && (mpSteps->Get(uiWho)->sWant.uiTask != PTA_Bank))
	{
		mpHouseholds->PutBy(GetPerson(uiWho)->uiHousehold, uiWho);
	}
	if (muiMinute == uiWho % MINUTES_IN_DAY)
	{
		GetWork()->PassDay(uiWho);
		GetCouples()->PassCouple(uiWho);
		if ((muiDay + uiWho) % DAYS_IN_WEEK == 0)
		{
			GetCouples()->MendParted(uiWho);
		}
	}
	if (muiMinute % 60 == uiWho % 60)
	{
		GetCouples()->PassMove(uiWho);
	}
	if (muiMinute == HABITS_ANEW + (uiWho & 0x3f))
	{
		GetPerson(uiWho)->uiHabits &= (uint8)~(HABIT_DRANK | HABIT_GAMBLED | HABIT_PRAYED);
	}
	if (IsServed(uiWho) || GetPrison()->IsIn(uiWho))
	{
		psCreature = GetCreature(uiWho);
		for (ui = 0; ui < CN_Safety; ui++)
		{
			if (((ui != CN_Tiredness) || GetPrison()->IsIn(uiWho)) && ((ui != CN_Dirt) || GetPrison()->IsIn(uiWho)) && (psCreature->auiLevels[ui] < SERVED_LEVEL))
			{
				psCreature->auiLevels[ui] = (uint8)((ui == CN_Fun) ? psCreature->auiLevels[ui] : SERVED_LEVEL + 60);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're somewhere that has a canteen, toilets and company, which
// nobody's shown using.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsServed(uint16 uiWho)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The offer of a bed that somebody with nothing to do would sooner be in than sit about, as it's all the room that they have to
// themselves, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindBedToRest(uint16 uiWho)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindWant(uint16 uiWho, SWant* psWant)
{
	uint32	uiBed;

	if (GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return;
	}
	if (GetCases()->FindPolice(uiWho, psWant) || GetHurt()->FindAid(uiWho, psWant))
	{
		DressFirst(uiWho, psWant);
		return;
	}
	CCreatureWorld::FindWant(uiWho, psWant);
	GetCrimes()->FindWant(uiWho, psWant);
	GetJobs()->FindWant(uiWho, psWant);
	GetCases()->FindWant(uiWho, psWant);
	GetWork()->FindDuty(uiWho, psWant);
	GetWork()->FindWant(uiWho, psWant);
	FindChild(uiWho, psWant);
	FindChore(uiWho, psWant);
	FindHabit(uiWho, psWant);
	FindCare(uiWho, psWant);
	FindMoney(uiWho, psWant);
	FindBank(uiWho, psWant);
	FindCar(uiWho, psWant);
	GetCouples()->FindMoving(uiWho, psWant);
	GetLosing()->FindWant(uiWho, psWant);
	GetLending()->FindWant(uiWho, psWant);
	GetPrison()->FindVisit(uiWho, psWant);
	GetGrief()->FindWant(uiWho, psWant);
	if ((psWant->uiTask == CTA_Linger) && IsDressForOut(GetPerson(uiWho)->uiDress) && IsHome(uiWho))
	{
		psWant->Init(PTA_DressForHome, 2, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	}
	else if (psWant->uiTask == CTA_Linger)
	{
		uiBed = FindBedToRest(uiWho);
		uiBed = ((uiBed != ITEM_NONE) && (Random(0, 7) == 0)) ? ITEM_NONE : uiBed;		//They're about now and then.
		psWant->uiTask = (uint16)((uiBed != ITEM_NONE) ? (uint16)PTA_RestInBed : ((Random(0, 2) != 0) ? (uint16)PTA_SitAbout : (uint16)CTA_Linger));
		psWant->uiOffer = uiBed;
	}
	else if ((psWant->uiTask == CTA_Doze) && GetWork()->IsWorking(uiWho))
	{
		psWant->uiTask = PTA_NapAtPost;
	}
	if (IsTaskAtRest(psWant->uiTask) && GetGrief()->SitsAndGrieves(uiWho) && IsHome(uiWho))
	{
		psWant->uiTask = PTA_Grieve;
		psWant->uiOffer = ITEM_NONE;
	}
	DressFirst(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're to be at work before long and another of the household isn't, who can take a child to school.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOtherFreer(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint16		uiOther;

	if (!GetWork()->IsDue(uiWho, 0) && !GetWork()->IsDue(uiWho, DUE_SOON))
	{
		return false;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && (GetCreature(uiOther)->uiAge >= CAG_Grown) && (GetCreature(uiOther)->uiUnwell == 0) && !GetWork()->IsDue(uiOther, 0) && !GetWork()->IsDue(uiOther, DUE_SOON))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A young child of theirs is about to go to school, or to come out of it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindChild(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	uint16		uiChild;
	uint16		uiTravel;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiUnwell != 0) || IsOtherFreer(uiWho))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiChild = psHousehold->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if ((GetCreature(uiChild)->uiAge == CAG_Baby) && (GetPerson(uiChild)->uiPost != BEHAVIOUR_NONE))
		{
			FindBaby(uiWho, uiChild, psWant);
			continue;
		}
		if ((GetCreature(uiChild)->uiAge != CAG_Child) || (GetPerson(uiChild)->uiPost == BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((mpSteps->Get(uiChild)->sWant.uiTask == PTA_Study) && !GetWork()->IsAtPost(uiChild) && IsHome(uiChild) && IsHome(uiWho) && !IsWorkTask(mpSteps->Get(uiWho)->sWant.uiTask))
		{
			WantChore(uiWho, PCH_Escort, PTA_Escort, SCHOOL_STRENGTH + 20, uiChild, psWant);
		}
		else if (GetWork()->IsAtPost(uiChild) && (mpSteps->Get(uiChild)->sWant.uiTask == PTA_Study))
		{
			uiTravel = GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiChild));
			if (!GetWork()->IsDue(uiChild, (uint16)(uiTravel + FETCH_SOONER)))
			{
				WantChore(uiWho, PCH_Fetch, PTA_Fetch, SCHOOL_STRENGTH, uiChild, psWant);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a household who's grown has no work to go to, or is ill, and so is there for the young.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsAnyoneHome(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;

	psHousehold = mpHouseholds->Get(uiHousehold);
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if ((GetCreature(uiWho)->uiAge >= CAG_Grown) && (!GetWork()->IsJob(uiWho) || (GetCreature(uiWho)->uiUnwell != 0)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another of those it lives with is taking a baby somewhere, or has set out to.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOtherWith(uint16 uiWho, uint16 uiBaby)
{
	SHousehold*	psHousehold;
	uint16		uiOther;
	uint16		uiTask;

	psHousehold = GetHouseholdOf(uiBaby);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		uiTask = mpSteps->Get(uiOther)->sWant.uiTask;
		if ((uiOther != uiWho) && ((uiTask == PTA_TakeBaby) || (uiTask == PTA_FetchBaby)) && (GetThem(uiOther) == uiBaby))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A baby whose post is a cot in a nursery is taken there when all of them work, and fetched when its hours are over.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindBaby(uint16 uiWho, uint16 uiBaby, SWant* psWant)
{
	SWant	sWant;
	uint16	uiTravel;

	if (IsOtherWith(uiWho, uiBaby))
	{
		return;
	}
	uiTravel = GetDistance(uiWho, GetPlace(uiWho), GetWork()->Get(GetPerson(uiBaby)->uiPost)->sPlace);
	if (GetWork()->IsAtPost(uiBaby))
	{
		if (!GetWork()->IsDue(uiBaby, (uint16)(uiTravel + FETCH_SOONER)))
		{
			WantChore(uiWho, PCH_Fetch, PTA_FetchBaby, SCHOOL_STRENGTH + 20, uiBaby, psWant);
		}
	}
	else if (IsHome(uiBaby) && IsHome(uiWho) && GetWork()->IsDue(uiBaby, (uint16)(uiTravel + FETCH_SOONER)) && !IsAnyoneHome(GetPerson(uiWho)->uiHousehold))
	{
		sWant.Init(PTA_TakeBaby, BABY_STRENGTH, ITEM_NONE, BL_Duty, PDU_Chore + PCH_Escort, uiBaby);		//Whoever takes another child to school has claimed that chore, and it isn't this.
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who somebody has in their arms, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetHeld(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	return ((psStep != NULL) && ((psStep->uiFlags & TS_HOLDS) != 0)) ? GetThem(uiWho) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they aren't there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::TakeUp(uint16 uiWho)
{
	uint16	uiThem;

	uiThem = GetThem(uiWho);
	if ((uiThem == BEHAVIOUR_NONE) || !IsNearby(uiWho, uiThem))
	{
		return false;
	}
	GetCreature(uiThem)->uiTended = (uint16)(muiNow + CARRIED_MOST);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In their cot, at home or where their post is.  A nursery has its day's money when it's given one.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SetDown(uint16 uiWho)
{
	SCreature*	psThem;
	uint16		uiThem;

	uiThem = GetThem(uiWho);
	psThem = GetCreature(uiThem);
	if ((GetPerson(uiThem)->uiPost != BEHAVIOUR_NONE) && GetPlace(uiWho).Is(GetWork()->Get(GetPerson(uiThem)->uiPost)->sPlace))
	{
		SetPlace(uiThem, GetPlace(uiWho));
		PayFor(uiWho, NURSERY_PRICE);
	}
	else
	{
		SetPlace(uiThem, psThem->sHome);
	}
	psThem->uiTended = muiNow;
}


//////////////////////////////////////////////////////////////////////////
//
// What the home's run out of, or has too much of.  The tidy see to it sooner,
// and those with nowhere to be.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindChore(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	EScaleSide	eTidy;
	uint8		uiMeals;
	uint8		uiRubbish;
	uint8		uiBase;

	if ((GetCreature(uiWho)->uiAge < CAG_Teen) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !IsHome(uiWho) || (GetCreature(uiWho)->uiUnwell != 0) || IsNight(uiWho))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	eTidy = GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Tidy);
	uiBase = (uint8)((eTidy == SS_First) ? 45 : ((eTidy == SS_Second) ? 22 : 32));
	if ((psHousehold->uiLarder != ITEM_NONE) && (GetCreature(uiWho)->uiAge >= CAG_Grown))
	{
		uiMeals = CountHeld(psHousehold->uiLarder, PIT_Food);
		if (uiMeals < psHousehold->uiPeople * 2)
		{
			WantChore(uiWho, PCH_Food, PTA_Shop, (uint8)((uiMeals == 0) ? 110 : ((uiMeals < psHousehold->uiPeople) ? 60 : 34)), BEHAVIOUR_NONE, psWant);
		}
	}
	if (psHousehold->uiBin != ITEM_NONE)
	{
		uiRubbish = CountHeld(psHousehold->uiBin, PIT_Rubbish);
		if (uiRubbish >= ((eTidy == SS_First) ? BIN_FULL / 2 : BIN_FULL))
		{
			WantChore(uiWho, PCH_Rubbish, PTA_Rubbish, uiBase, BEHAVIOUR_NONE, psWant);
		}
	}
	if ((psHousehold->uiLitter != 0) && (eTidy != SS_Second))
	{
		WantChore(uiWho, PCH_Tidy, PTA_Tidy, uiBase, BEHAVIOUR_NONE, psWant);
	}
	if ((GetPerson(uiWho)->uiWardrobe != ITEM_NONE) && (CountDirty(uiWho) >= WASHING_ENOUGH))
	{
		WantChore(uiWho, PCH_Laundry, PTA_Laundry, uiBase, BEHAVIOUR_NONE, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unless somebody has it in hand already.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WantChore(uint16 uiWho, uint8 uiChore, uint16 uiTask, uint8 uiStrength, uint16 uiThem, SWant* psWant)
{
	SHousehold*	psHousehold;
	SWant		sWant;

	psHousehold = GetHouseholdOf(uiWho);
	if (IsMinutePast(muiNow, psHousehold->auiClaimed[uiChore]) || (psHousehold->auiClaimer[uiChore] == uiWho))
	{
		sWant.Init(uiTask, uiStrength, ITEM_NONE, BL_Duty, (uint8)(PDU_Chore + uiChore), uiThem);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever is at a chore has it in hand, from when they begin until a while after
// they've stopped.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Claim(uint16 uiWho)
{
	const SWant*	psDoing;
	SHousehold*		psHousehold;
	uint8			uiChore;

	if (mpSteps->IsFree(uiWho) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return;
	}
	psDoing = &mpSteps->Get(uiWho)->sWant;
	if ((psDoing->sReason.uiLevel == BL_Duty) && (psDoing->sReason.uiWhat >= PDU_Chore))
	{
		psHousehold = GetHouseholdOf(uiWho);
		uiChore = (uint8)(psDoing->sReason.uiWhat - PDU_Chore);
		psHousehold->auiClaimed[uiChore] = (uint16)(muiNow + CREATURE_THINKS_EACH + 2);
		psHousehold->auiClaimer[uiChore] = uiWho;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it takes them somewhere that isn't home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOutdoors(uint16 uiWho, const SWant* psWant)
{
	if ((psWant->uiTask == CTA_SeekOut) || (psWant->uiTask == PTA_Visit))
	{
		return !IsHome(psWant->sReason.uiWho) || (GetCreature(psWant->sReason.uiWho)->uiHome != GetCreature(uiWho)->uiHome);
	}
	return IsTaskOutdoors(psWant->uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// Before what they'd do, they change if they aren't dressed for it.  It's as
// strong a want and for the same reason, and once they're dressed they want
// the same again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::DressFirst(uint16 uiWho, SWant* psWant)
{
	SPerson*	psPerson;
	uint8		uiFor;
	bool		bPost;

	psPerson = GetPerson(uiWho);
	if ((psWant->uiTask == BEHAVIOUR_NONE) || !IsHome(uiWho))
	{
		return;
	}
	bPost = IsWorkTask(psWant->uiTask) || (psWant->uiTask == PTA_Study);
	bPost = bPost || (((psWant->uiTask == PTA_Escort) || (psWant->uiTask == PTA_TakeBaby)) && GetWork()->IsDue(uiWho, DUE_SOON));	//They go on from there.
	if (bPost)
	{
		uiFor = GetWork()->Get(psPerson->uiPost)->uiDress;
	}
	else
	{
		uiFor = (psWant->uiTask == PTA_Farewell) ? (uint8)PDR_Mourning : (IsOutdoors(uiWho, psWant) ? GetStreetDress(uiWho) : (uint8)PDR_Home);
	}
	if ((uiFor == psPerson->uiDress) || (!bPost && (uiFor != PDR_Mourning) && IsDressForOut(psPerson->uiDress)))
	{
		return;
	}
	if ((uiFor == PDR_Home) && IsTaskUndressed(psWant->uiTask))
	{
		return;
	}
	psWant->uiTask = (uint16)(bPost ? PTA_DressForPost : ((uiFor == PDR_Mourning) ? PTA_DressToMourn : ((uiFor == PDR_Home) ? PTA_DressForHome : PTA_DressForStreet)));
	psWant->uiOffer = ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// An offer's role is for one of a household, the first being 1, or for anyone if
// it's 0, who's of an age for what's done there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayTake(uint16 uiWho, uint32 uiOffer)
{
	SOffer*	psOffer;

	psOffer = mpOffers->Get(uiOffer);
	if (!IsTaskForAge(psOffer->uiTask, GetCreature(uiWho)->uiAge) || !GetWork()->HasTimeFor(uiWho, uiOffer))
	{
		return false;
	}
	if ((GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (psOffer->uiRole == 0))
	{
		return psOffer->uiRole == 0;
	}
	return uiWho == mpHouseholds->GetMember(GetPerson(uiWho)->uiHousehold, (uint8)(psOffer->uiRole - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// What it costs counts against it, more with the thrifty and with those who are
// short, and far more if they can't pay it.
//
//////////////////////////////////////////////////////////////////////////
int16 CPersonWorld::GetLiking(uint16 uiWho, uint32 uiOffer)
{
	int16		iLiking;
	int16		iPrice;
	int32		iMoney;
	EScaleSide	eThrifty;

	iLiking = CCreatureWorld::GetLiking(uiWho, uiOffer);
	if (IsTaskSocial(mpOffers->Get(uiOffer)->uiTask))
	{
		iLiking = (int16)(iLiking + GetSocialLiking(uiWho, uiOffer));
	}
	iPrice = (int16)GetPrice(uiOffer);
	if ((iPrice == 0) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return iLiking;
	}
	iMoney = GetHouseholdOf(uiWho)->iMoney;
	if (iMoney < iPrice)
	{
		return -1000;
	}
	eThrifty = GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Thrifty);
	iPrice = (int16)((eThrifty == SS_First) ? iPrice * 2 : ((eThrifty == SS_Second) ? iPrice / 2 : iPrice));
	iPrice = (int16)((GetPlenty(GetPerson(uiWho)->uiHousehold) > 0) ? iPrice / 2 : iPrice);
	return (int16)(iLiking - ((iMoney < SHORT_OF_MONEY) ? iPrice * 2 : iPrice));
}


//////////////////////////////////////////////////////////////////////////
//
// What an offer costs, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetPrice(uint32 uiOffer)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a ward pays what they have, if it's less.  Nobody's put out of bed for that.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetPriceFor(uint16 uiWho, uint32 uiOffer)
{
	uint16	uiPrice;
	int32	iMoney;

	uiPrice = GetPrice(uiOffer);
	iMoney = mpHouseholds->Get(GetPerson(uiWho)->uiHousehold)->iMoney;
	if ((mpSteps->Get(uiWho)->sWant.uiTask != PTA_LieInWard) || (iMoney >= (int32)uiPrice))
	{
		return uiPrice;
	}
	return (iMoney > 0) ? (uint16)iMoney : (uint16)0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CPersonWorld::GetTask(uint16 uiTask)
{
	if (uiTask == CTA_SeekOut)
	{
		return &gsPersonSeekOut;
	}
	return ((uiTask >= CTA_Own) && (uiTask < PTA_End)) ? &gasPersonTasks[uiTask - CTA_Own] : CCreatureWorld::GetTask(uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// The town says where things are.  By itself all there is, is where a post is
// and where something was left.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SLostThing*	psLost;
	SCase*		psCase;
	SSorrow*	psSorrow;
	uint16		uiThem;

	switch (uiAt)
	{
	case PAT_Post:
		if (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = GetWork()->Get(GetPerson(uiWho)->uiPost)->sPlace;
		return true;
	case PAT_TheirPost:
		uiThem = GetThem(uiWho);
		if ((uiThem == BEHAVIOUR_NONE) || (GetPerson(uiThem)->uiPost == BEHAVIOUR_NONE))
		{
			return false;
		}
		psAt->sPlace = GetWork()->Get(GetPerson(uiThem)->uiPost)->sPlace;
		return true;
	case PAT_Litter:
		psAt->sPlace = GetHouseholdOf(uiWho)->sLitter;
		return GetHouseholdOf(uiWho)->uiLitter != 0;
	case PAT_Wardrobe:
	case PAT_Cooker:
	case PAT_Seat:
	case PAT_Bin:
	case PAT_Bins:
	case PAT_Washer:
	case PAT_Shop:
	case PAT_Outside:
	case PAT_Larder:
	case PAT_Round:
	case PAT_Goods:
	case PAT_Till:
	case PAT_Locker:
	case PAT_Beat:
	case PAT_FarBeat:
	case PAT_Stroll:
	case PAT_Yard:
		return true;
	case PAT_SeatByThem:
	case PAT_Phone:
		psAt->sPlace = GetPlace(uiWho);
		return true;
	case PAT_Stop:
	case PAT_Lift:
	case PAT_Fare:
	case PAT_FareTo:
	case PAT_BusStop:
	case PAT_Pitch:
		return false;
	case PAT_Vehicle:
		psAt->sPlace = GetPlace(uiWho);
		return true;
	case PAT_Find:
		psLost = GetLosing()->FindSeen(uiWho);
		if ((psLost == NULL) || !GetLosing()->IsStillLost(psLost) || GetLosing()->IsHandedIn(psLost))
		{
			return false;
		}
		psAt->sPlace = mpItems->GetPlace(psLost->uiItem);
		return true;
	case PAT_Police:
	case PAT_Broken:
		return false;
	case PAT_Back:
		psAt->sPlace = GetPlace(uiWho);
		return true;
	case PAT_Crime:
	case PAT_ByDoor:
		if (GetCrimes()->FindBy(uiWho) == NULL)
		{
			return false;
		}
		psAt->sPlace = GetCrimes()->FindBy(uiWho)->sPlace;
		return true;
	case PAT_ByJob:
	case PAT_InJob:
	case PAT_JobCar:
		if (GetJobs()->FindOf(uiWho) == NULL)
		{
			return false;
		}
		psAt->sPlace = GetJobs()->FindOf(uiWho)->sPlace;
		return true;
	case PAT_GetAway:
		return FindAt(uiWho, CAT_Home, psStep, psAt);
	case PAT_Asked:
		return GetInquiries()->FindToAsk(uiWho, &psAt->sPlace);
	case PAT_Spot:
		psSorrow = GetGrief()->Find(uiWho, PTA_LayFlowers);
		return (psSorrow != NULL) && GetGrief()->FindSpot(uiWho, masDead.Get(psSorrow->uiDead), &psAt->sPlace);
	case PAT_Rest:
		psSorrow = GetGrief()->Find(uiWho, mpSteps->Get(uiWho)->sWant.uiTask);
		return (psSorrow != NULL) && GetGrief()->FindRest(uiWho, masDead.Get(psSorrow->uiDead), &psAt->sPlace);
	case PAT_Station:
		return FindStation(uiWho, &psAt->sPlace);
	case PAT_TheirHome:
		return (GetThem(uiWho) != BEHAVIOUR_NONE) && HasHome(GetThem(uiWho)) && FindDwellingPlace(GetHouseholdOf(GetThem(uiWho))->uiDwelling, &psAt->sPlace);
	case PAT_NewHome:
		return (GetCouples()->GetMoveTo(uiWho) != BEHAVIOUR_NONE) && FindDwellingPlace(GetCouples()->GetMoveTo(uiWho), &psAt->sPlace);
	case PAT_Cell:
		if (GetPrison()->IsIn(uiWho))
		{
			psAt->sPlace = GetPrison()->Find(uiWho)->sBunk;
			return true;
		}
		psCase = GetCases()->FindOf(IsArrestTask(mpSteps->Get(uiWho)->sWant.uiTask) ? GetThem(uiWho) : uiWho, CS_Caught);
		if (psCase == NULL)
		{
			return false;
		}
		psAt->sPlace = psCase->sPlace;
		return true;
	default:
		return CCreatureWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	switch (psStep->uiAct)
	{
	case PAC_Dress:
		return DressFor(uiWho, (psStep->uiState == PDR_Street) ? GetStreetDress(uiWho) : psStep->uiState);
	case PAC_DressForPost:
		return (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && DressFor(uiWho, GetWork()->Get(GetPerson(uiWho)->uiPost)->uiDress);
	case PAC_Pay:
		return (uiOffer != ITEM_NONE) && PayFor(uiWho, GetPriceFor(uiWho, uiOffer));
	case PAC_ClockOn:
		return GetWork()->ClockOn(uiWho);
	case PAC_AskForWork:
		return GetWork()->AskFor(uiWho);
	case PAC_Serve:
		mpItems->AddCarried(PIT_Food, FOOD_COOKED, uiWho);
		return true;
	case PAC_Buy:
		return Buy(uiWho);
	case PAC_Unpack:
		return Unpack(uiWho);
	case PAC_Pack:
		return GetCouples()->Pack(uiWho);
	case PAC_MoveIn:
		return GetCouples()->MoveIn(uiWho);
	case PAC_Litter:
		AddLitter(uiWho);
		return true;
	case PAC_Drop:
		Drop(uiWho);
		return true;
	case PAC_EmptyBin:
		return EmptyBin(uiWho);
	case PAC_Gather:
		return mpItems->AddCarried(PIT_Washing, 0, uiWho) != ITEM_NONE;
	case PAC_Washed:
		WashClothes(uiWho);
		return true;
	case PAC_PickUp:
		PickUpLitter(uiWho);
		return true;
	case PAC_Load:
		return mpItems->AddCarried(PIT_Crate, 0, uiWho) != ITEM_NONE;
	case PAC_Deliver:
		Deliver(uiWho);
		return true;
	case PAC_Unload:
		Unload(uiWho);
		return true;
	case PAC_Collect:
		return Collect(uiWho);
	case PAC_TakeFare:
		return TakeFare(uiWho);
	case PAC_PutDown:
		PutDownFare(uiWho);
		return true;
	case PAC_Mend:
		return Mend(uiWho);
	case PAC_Lunch:
		EatLunch(uiWho);
		return true;
	case PAC_TakeSent:
		return mpItems->AddCarried(PIT_Food, FOOD_COOKED, uiWho) != ITEM_NONE;
	case PAC_EatenSent:
		EatSent(uiWho);
		return true;
	case PAC_SatAlong:
		SatAlong(uiWho);
		return true;
	case PAC_Smoked:
		GetPerson(uiWho)->uiSmoked = muiNow;
		Meet(uiWho, CN_Fun, CREATURE_FUN);
		return true;
	case PAC_Amused:
		Meet(uiWho, CN_Fun, CREATURE_FUN);
		return true;
	case PAC_TakeUp:
		return TakeUp(uiWho);
	case PAC_SetDown:
		SetDown(uiWho);
		return true;
	case PAC_CallHelp:
		GetHurt()->CallHelp(uiWho);
		return true;
	case PAC_Aid:
	case PAC_Cover:
		return GetHurt()->DoAid(uiWho, psStep);
	case PAC_Healed:
		GetHurt()->Heal(uiWho);
		return true;
	case PAC_LeaveTown:
		GetHurt()->TakeAway(uiWho);
		return true;
	default:
		if ((psStep->uiAct >= PAC_ServeDrink) && (psStep->uiAct <= PAC_Mix))
		{
			return DoOuting(uiWho, psStep, uiOffer);
		}
		if ((psStep->uiAct >= PAC_Hit) && (psStep->uiAct <= PAC_Catch))
		{
			return GetCases()->Do(uiWho, psStep);
		}
		if ((psStep->uiAct >= PAC_FetchThing) && (psStep->uiAct <= PAC_PutAway))
		{
			return GetBelongings()->Do(uiWho, psStep);
		}
		if ((psStep->uiAct >= PAC_TakeFind) && (psStep->uiAct <= PAC_ThrowOut))
		{
			return GetLosing()->Do(uiWho, psStep);
		}
		if ((psStep->uiAct >= PAC_FetchTheirs) && (psStep->uiAct <= PAC_BorrowThing))
		{
			return GetLending()->Do(uiWho, psStep);
		}
		if ((psStep->uiAct >= PAC_Mourned) && (psStep->uiAct <= PAC_Remembered))
		{
			return GetGrief()->Do(uiWho, psStep);
		}
		if ((psStep->uiAct >= PAC_HoldUp) && (psStep->uiAct <= PAC_SellStolen))
		{
			return GetCrimes()->Do(uiWho, psStep);
		}
		if (psStep->uiAct == PAC_EndVisit)
		{
			return GetPrison()->EndVisit(uiWho);
		}
		return CCreatureWorld::DoAct(uiWho, psStep, uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're in bed until they've slept or have to be up, at work until its hours
// are over, and a child is at school until somebody has come for them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SHousehold*	psHousehold;
	uint16		uiTask;
	uint16		uiOther;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	if (uiTask == PTA_BeHeld)
	{
		return GetCases()->FindOf(uiWho, CS_Caught) == NULL;
	}
	if ((uiTask >= PTA_PrisonSleep) && (uiTask <= PTA_VisitPrison))
	{
		return GetPrison()->IsEnough(uiWho);
	}
	if ((uiTask == PTA_Fight) || (uiTask == PTA_FightBack))
	{
		return !GetFights()->IsFighting(uiWho);
	}
	if (uiTask == PTA_Part)
	{
		return !GetFights()->IsFighting(GetThem(uiWho));
	}
	if (IsStandTask(uiTask))
	{
		return !GetStandOffs()->IsStanding(uiWho);
	}
	if (uiTask == PTA_HandOver)
	{
		return (GetCrimes()->FindBy(GetThem(uiWho)) == NULL) || (GetCrimes()->FindBy(GetThem(uiWho))->uiState != CRS_At);
	}
	if (IsJobTask(uiTask) || (uiTask == PTA_HeldUp))
	{
		return GetJobs()->IsEnough(uiWho, uiTask);
	}
	if (uiTask == PTA_Burgle)
	{
		return (GetCrimes()->FindBy(uiWho) == NULL) || (GetCrimes()->FindBy(uiWho)->uiWith == BEHAVIOUR_NONE) || GetBurglaries()->IsLookingOut(GetCrimes()->FindBy(uiWho));
	}
	if (uiTask == PTA_LookOut)
	{
		return (GetCrimes()->FindBy(uiWho) == NULL) || (GetCrimes()->FindBy(uiWho)->uiState > CRS_At);
	}
	if (uiTask == PTA_Fetch)
	{
		return !GetWork()->IsAtPost(GetThem(uiWho)) || (mpSteps->Get(GetThem(uiWho))->sWant.uiTask != PTA_Study);
	}
	if ((uiTask == PTA_GiveAid) || (uiTask == PTA_StandBy) || (uiTask == PTA_Mourn))
	{
		return GetHurt()->IsSeenTo(GetThem(uiWho), uiTask);
	}
	if (uiTask == PTA_Farewell)
	{
		return GetGrief()->Find(uiWho, PTA_Farewell) == NULL;
	}
	if (uiTask == PTA_LeaveTown)
	{
		return GetHurt()->IsSeenOff(uiWho);
	}
	if ((uiTask == PTA_GoToBed) && GetWork()->IsTimeToRise(uiWho))
	{
		return true;
	}
	if (!IsWorkTask(uiTask) && (uiTask != PTA_Study))
	{
		return CCreatureWorld::IsEnough(uiWho, psStep, uiOffer);
	}
	if (GetWork()->IsDue(uiWho, 0) || GetWork()->IsDue(uiWho, EARLY_MOST))
	{
		return false;
	}
	if (GetCreature(uiWho)->uiAge != CAG_Child)
	{
		return true;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && (GetCreature(uiOther)->uiAge >= CAG_Teen) && GetPlace(uiOther).Is(GetPlace(uiWho)))
		{
			return true;
		}
	}
	return !GetWork()->IsDue(uiWho, (uint16)(MINUTES_IN_DAY - FETCH_LATER));
}


//////////////////////////////////////////////////////////////////////////
//
// What they wear from now on.  The town moves the clothes.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DressFor(uint16 uiWho, uint8 uiDress)
{
	GetPerson(uiWho)->uiDress = uiDress;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As much as there's room for at home and money for.  Nobody who has no
// money goes with nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Buy(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint8		uiMost;
	uint8		uiFree;
	uint8		uiMeals;

	psHousehold = GetHouseholdOf(uiWho);
	uiMost = (psHousehold->uiLarder != ITEM_NONE) ? mpItems->GetRoomLeft(psHousehold->uiLarder) : (uint8)0;
	if (uiMost == 0)
	{
		return false;
	}
	uiMost = (uiMost > SHOPPING_MEALS) ? (uint8)SHOPPING_MEALS : uiMost;
	uiFree = (uiMost > MEALS_FOR_NOTHING) ? (uint8)MEALS_FOR_NOTHING : uiMost;
	uiMeals = 0;
	while ((uiMeals < uiMost) && PayFor(uiWho, PRICE_OF_MEAL))
	{
		uiMeals++;
	}
	uiMeals = (uiMeals < uiFree) ? uiFree : uiMeals;
	return mpItems->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// As much of it as fits.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Unpack(uint16 uiWho)
{
	uint32	uiBag;
	uint8	uiMeals;

	uiBag = mpItems->FindCarried(uiWho, PIT_Bag);
	if (uiBag == ITEM_NONE)
	{
		return false;
	}
	uiMeals = mpItems->GetState(uiBag);
	mpItems->Remove(uiBag);
	for (; (uiMeals > 0) && (GetHouseholdOf(uiWho)->uiLarder != ITEM_NONE) && (mpItems->AddHeld(PIT_Food, FOOD_RAW, GetHouseholdOf(uiWho)->uiLarder) != ITEM_NONE); uiMeals--)
	{
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody has brought in a crate for their work to where they are.  Away from their post on such a round nobody counts it against
// them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Deliver(uint16 uiWho) { GetPerson(uiWho)->uiAtPost = muiNow; }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's to be driven is with them.  Nobody is where nobody drives.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::TakeFare(uint16 uiWho) { return false; }
void CPersonWorld::PutDownFare(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Out of the bins where they are, for their work.  Nobody counts it against them that they're away from their post for it either.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Collect(uint16 uiWho)
{
	GetPerson(uiWho)->uiAtPost = muiNow;
	return mpItems->AddCarried(PIT_Sack, 0, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Unload(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = mpItems->FindCarried(uiWho, PIT_Crate);
	uiItem = (uiItem != ITEM_NONE) ? uiItem : mpItems->FindCarried(uiWho, PIT_Sack);
	if (uiItem != ITEM_NONE)
	{
		mpItems->Remove(uiItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Into the bin at home, or beside it if it's full.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddLitter(uint16 uiWho)
{
	SHousehold*	psHousehold;

	psHousehold = GetHouseholdOf(uiWho);
	if ((psHousehold->uiBin != ITEM_NONE) && IsHome(uiWho))
	{
		mpItems->AddHeld(PIT_Rubbish, 0, psHousehold->uiBin);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's left at home is somebody's to tidy.  Anywhere else it's gone, but for what they own.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Drop(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = GetHouseholdOf(uiWho);
	for (uiItem = mpItems->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = mpItems->GetFirstCarried(uiWho))
	{
		if (mpItems->GetKind(uiItem) == PIT_Valuable)
		{
			GetBelongings()->PutAway(uiWho);
		}
		else if (IsHome(uiWho) && ((psHousehold->uiLitter == 0) || psHousehold->sLitter.Is(GetPlace(uiWho))))
		{
			mpItems->PutDown(uiItem, GetPlace(uiWho));
			psHousehold->sLitter = GetPlace(uiWho);
			psHousehold->uiLitter++;
		}
		else
		{
			mpItems->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bag of food that was left lying is put away, and the rest is for the bin.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PickUpLitter(uint16 uiWho)
{
	uint32	uiItem;

	for (uiItem = mpItems->GetFirstLying(GetPlace(uiWho)); uiItem != ITEM_NONE; uiItem = mpItems->GetFirstLying(GetPlace(uiWho)))
	{
		if ((mpItems->GetKind(uiItem) != PIT_Bag) || !mpItems->PickUp(uiItem, uiWho) || !Unpack(uiWho))
		{
			mpItems->Remove(uiItem);
		}
	}
	GetHouseholdOf(uiWho)->uiLitter = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::EmptyBin(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = GetHouseholdOf(uiWho);
	if (psHousehold->uiBin == ITEM_NONE)
	{
		return false;
	}
	for (uiItem = mpItems->GetFirstHeld(psHousehold->uiBin); uiItem != ITEM_NONE; uiItem = mpItems->GetFirstHeld(psHousehold->uiBin))
	{
		mpItems->Remove(uiItem);
	}
	return mpItems->AddCarried(PIT_Sack, 0, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of what their household has, and into their pocket.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::PayFor(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith)
{
	if (!mpHouseholds->Pay(GetPerson(uiWho)->uiHousehold, uiWho, uiMoney, IsHome(uiWho)))
	{
		return false;
	}
	MoneyMoved(GetPerson(uiWho)->uiHousehold, uiWho, -(int32)uiMoney, eWith);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EarnCash(uint16 uiWho, uint16 uiMoney, EMoneyWith eWith)
{
	mpHouseholds->EarnCash(GetPerson(uiWho)->uiHousehold, uiWho, uiMoney);
	MoneyMoved(GetPerson(uiWho)->uiHousehold, uiWho, (int32)uiMoney, eWith);
}


//////////////////////////////////////////////////////////////////////////
//
// The household has so much more now, or less if it's below 0.  uiWho is whoever it was of them, or BEHAVIOUR_NONE.  A town that keeps
// its own books has the other side of it here.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MoneyMoved(uint16, uint16, int32, EMoneyWith)
{
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's out for hours and has it with them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EatLunch(uint16 uiWho)
{
	if ((GetCreature(uiWho)->auiLevels[CN_Hunger] < LUNCH_HUNGRY) && PayFor(uiWho, GetWork()->GetLunchPrice(uiWho), MW_Shops))
	{
		Meet(uiWho, CN_Hunger, LUNCH_FILLS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody brought them, that they'd sent for and paid for when it came.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EatSent(uint16 uiWho) { Meet(uiWho, CN_Hunger, SENT_FILLS); }


//////////////////////////////////////////////////////////////////////////
//
// A child, when whoever it's out with has eaten or been with a friend.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SatAlong(uint16 uiWho) { Meet(uiWho, CN_Company, CREATURE_FUN); }


//////////////////////////////////////////////////////////////////////////
//
// All of theirs is clean again.  Nobody's kept from it for want of money.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WashClothes(uint16 uiWho)
{
	uint32	uiItem;

	PayFor(uiWho, GetWashPrice(uiWho));
	uiItem = mpItems->FindCarried(uiWho, PIT_Washing);
	if (uiItem != ITEM_NONE)
	{
		mpItems->Remove(uiItem);
	}
	for (uiItem = mpItems->GetFirstHeld(GetPerson(uiWho)->uiWardrobe); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if (mpItems->GetKind(uiItem) >= PIT_Own)
		{
			mpItems->SetState(uiItem, (uint8)(mpItems->GetState(uiItem) & ~CLOTHES_DIRTY));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::CountHeld(uint32 uiHolder, uint8 uiKind)
{
	uint32	uiItem;
	uint8	uiItems;

	uiItems = 0;
	for (uiItem = mpItems->GetFirstHeld(uiHolder); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		uiItems = (uint8)(uiItems + ((mpItems->GetKind(uiItem) == uiKind) ? 1 : 0));
	}
	return uiItems;
}


//////////////////////////////////////////////////////////////////////////
//
// What they own that wants washing.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::CountDirty(uint16 uiWho)
{
	uint32	uiItem;
	uint8	uiItems;

	uiItems = 0;
	for (uiItem = mpItems->GetFirstHeld(GetPerson(uiWho)->uiWardrobe); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		uiItems = (uint8)(uiItems + (((mpItems->GetKind(uiItem) >= PIT_Own) && ((mpItems->GetState(uiItem) & CLOTHES_DIRTY) != 0)) ? 1 : 0));
	}
	return uiItems;
}


//////////////////////////////////////////////////////////////////////////
//
// They stop what they're at, there and then.  A baby in their arms is put down where it's looked after.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::DropAll(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	if ((psStep != NULL) && ((psStep->uiFlags & TS_HOLDS) != 0) && (GetThem(uiWho) != BEHAVIOUR_NONE))
	{
		SetPlace(GetThem(uiWho), GetCreature(GetThem(uiWho))->sHome);
	}
	mpSteps->Drop(this, uiWho);
	Stopped(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that shows them on their way.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Stopped(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't do anything else is at that, unless they're being carried.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::KeepTo(uint16 uiWho, uint16 uiTask)
{
	SWant	sWant;
	uint16	uiNow;

	uiNow = mpSteps->Get(uiWho)->sWant.uiTask;
	if ((uiNow == uiTask) || (uiNow == PTA_BeCarried))
	{
		return;
	}
	mpSteps->Drop(this, uiWho);
	sWant.Init(uiTask, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Hurt, BEHAVIOUR_NONE);
	Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// In how many minutes somebody who's sent is there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetRunThere(uint16 uiWho, SPlace sTo) { return GetDistance(uiWho, GetPlace(uiWho), sTo); }


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to put away of whoever isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HasGone(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nobody who has that number.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsGone(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Gone; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsDead(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Dead; }


//////////////////////////////////////////////////////////////////////////
//
// How many days off the next one is, 0 for today.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetDaysToBirthday(uint16 uiWho)
{
	return (uint16)((HashMix32(muiSeed ^ ((uint32)uiWho * 7919)) + YEAR_DAYS - muiDay % YEAR_DAYS) % YEAR_DAYS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasHome(uint16 uiWho) { return (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (GetHouseholdOf(uiWho)->uiDwelling != BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Who in the police asks round and could now, and whether the police come to somewhere for something at all, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindDetective(SPlace) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it could come to a fight with them, as they are now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayFight(uint16 uiWho)
{
	return (GetCreature(uiWho)->uiAge == CAG_Grown) && (GetCreature(uiWho)->uiLife == CLF_Well) && !GetWeapons()->IsLeftAlone(uiWho) && !IsAsleep(uiWho) && !GetCases()->IsLockedUp(uiWho) && !GetFights()->IsFighting(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd stand up to somebody who goes for them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasNerve(uint16 uiWho)
{
	return (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) || (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second);
}


//////////////////////////////////////////////////////////////////////////
//
// Of 100 who come off worse, and aren't parted, how many don't get up, for a world where people are badly hurt.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetBeatenOf(void) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// They've had enough.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::RunFrom(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;

	sWant.Init(CTA_Leave, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, CN_Safety, uiOther);
	if (mpSteps->BreakIn(this, uiWho, &sWant))
	{
		mpSteps->Begin(this, uiWho, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetStreetDress(uint16 uiWho) { return (uint8)(((GetGangs()->GetOf(uiWho) != GANG_NONE) && (GetGangs()->Get(GetGangs()->GetOf(uiWho))->uiKind != GK_Family)) ? PDR_Gang : PDR_Street); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever grieves eats less, and little's any fun.  Nobody leaves a farewell for the toilet.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetUrgency(uint16 uiWho, uint8 uiNeed)
{
	uint8	uiUrgency;

	if ((uiNeed == CN_Toilet) && (mpSteps->Get(uiWho)->sWant.uiTask == PTA_Farewell))
	{
		return 0;
	}
	uiUrgency = CCreatureWorld::GetUrgency(uiWho, uiNeed);
	if (!GetGrief()->IsHeavy(uiWho) || ((uiNeed != CN_Hunger) && (uiNeed != CN_Fun)))
	{
		return uiUrgency;
	}
	return (uint8)((uiUrgency / 2 < NEED_BOTHER) ? 0 : uiUrgency / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's left a household, or has parted from one of it whom they didn't live with.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ShutOut(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayPair(uint16, uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Two who've just been together and like each other well enough may be a couple from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SpendTime(uint16 uiWho, uint16 uiOther)
{
	CCreatureWorld::SpendTime(uiWho, uiOther);
	GetGrief()->Ease(uiWho, 1);
	GetGrief()->Ease(uiOther, 1);
	GetCouples()->ThinkOfAsking(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Of the kinds of thing that the town has.  False if there isn't one of that number.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::GetThingTerms(uint8 uiThing, SThingTerms* psDest)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's something that they'd want for themself, or for their home if it isn't one person's, if they haven't one.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsThingFor(uint16 uiWho, uint8 uiThing)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The holder of what the shop there has to sell, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindShelf(SPlace sPlace)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What a household owns that's at home isn't what it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ThingsChanged(uint16 uiHousehold)
{
}


//////////////////////////////////////////////////////////////////////////
//
// What a household's car costs it each week, whether they'd be better without it, and whether they've the money for one that they need.
// Here nobody has any.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetCarCost(uint16 uiHousehold) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsCarToSell(uint16 uiHousehold) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsTimeToBuyCar(uint16 uiHousehold) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// At the dealer's that they're at.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::SellCar(uint16 uiWho) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsCarToFetch(uint16 uiHousehold) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::TakeCarBack(uint16 uiWho) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BuyCar(uint16 uiWho) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Nobody's left in it, and whoever was the last has taken all there was into the other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HouseholdEmptied(uint16 uiHousehold, uint16 uiInto)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing breaks unless the town says what does.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsBroken(uint32) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Mend(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// What anybody can see that they've in their hands, or WE_None: a robber's while they rob somebody, and whatever anybody else has drawn.  An
// enforcer never puts theirs away.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetInHand(uint16 uiWho)
{
	SCrime*	psCrime;
	uint16	uiTask;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	if (((uiTask == PTA_Avenge) && (mpSteps->Get(uiWho)->uiStep > 0)) || ((uiTask == PTA_Job) && (mpSteps->Get(uiWho)->uiStep > JOB_STEP_WAITS) && (mpSteps->Get(uiWho)->uiStep <= JOB_STEP_WAITS + 2)))
	{
		return GetWeapons()->Get(uiWho);
	}
	if (uiTask == PTA_Mug)
	{
		psCrime = GetCrimes()->FindBy(uiWho);
		return ((psCrime != NULL) && (psCrime->uiState == CRS_At)) ? GetWeapons()->Get(uiWho) : (uint8)WE_None;
	}
	if (GetWeapons()->IsOnDuty(uiWho) && (GetPerson(uiWho)->uiDress == PDR_Enforcer))
	{
		return WE_Enforcer;
	}
	return ((uiTask == PTA_Aim) || (uiTask == PTA_HoldOut) || (uiTask == PTA_KeepBack)) ? GetWeapons()->GetCarried(uiWho) : (uint8)WE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// How many cells there are between them, and whether nothing solid's in the way.  A town has walls.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetShotFar(uint16 uiWho, uint16 uiAt) { return GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiAt)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsShotClear(uint16, uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// That there was a shot, what's left on walls and windows, how far off somebody hears a shot, who could do anything about it, and whether that's somebody who has a
// child with them.  A town says.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Fired(uint16, uint16, uint8) {}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LeaveMarks(uint16, uint16, uint8) {}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetHeardFar(uint16 uiWho, uint16 uiOther) { return GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiOther)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayTakeFright(uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsWithChild(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Those who have to be up early for work go to bed early the night before.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsNight(uint16 uiWho) { return CCreatureWorld::IsNight(uiWho) || GetWork()->IsEarlyNight(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's one where they live.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasBaby(uint16 uiWho)
{
	uint16	uiThem;

	if (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		return false;
	}
	for (uiThem = GetHouseholdOf(uiWho)->uiFirst; uiThem != BEHAVIOUR_NONE; uiThem = mpHouseholds->GetNext(uiThem))
	{
		if (GetCreature(uiThem)->uiAge == CAG_Baby)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They think that much less of somebody, whom they may not have known before.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Resent(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason)
{
	if (mpTies->Find(uiWho, uiOther) == NULL)
	{
		mpTies->Add(uiWho, uiOther, PTI_Neighbour, iBy, uiReason, muiDay);
	}
	else
	{
		mpTies->Change(uiWho, uiOther, iBy, uiReason, muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a gun was bought, so that they know whose it is.  A town says.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsRegistered(uint32) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Who minds the shop that they're to take something from, and whether that's a guard.  BEHAVIOUR_NONE if nobody's there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindKeeper(SCrime* psCrime, bool* pbGuard)
{
	*pbGuard = false;
	return psCrime->uiAgainst;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a shop keeps what it sells, by the town's number for the shop.  ITEM_NONE if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindShelfOf(uint16) { return ITEM_NONE; }
