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


#define DUTY_STRENGTH	150		//Of being at work, before what they're like.
#define SCHOOL_STRENGTH	160
#define TRAVEL_MOST		180		//Minutes they'd set off early by.
#define SMOKE_EACH		150		//Minutes.
#define SMOKE_STRENGTH	45
#define FETCH_SOONER	10		//Minutes before a child's out of school that somebody means to be there,
#define FETCH_LATER		45		//and after it that a child comes home alone.
#define EARLY_MOST		30		//Minutes before a post's hours that they'd wait there for them.
#define SERVED_LEVEL	150		//What a place that has everything keeps their needs at.
#define SHORT_OF_MONEY	60


const char* const gaaszPersonScales[PSC_Num][2] =
{
	{ "tidy",		"slovenly" },
	{ "driven",		"idle" },
	{ "thrifty",	"free with money" },
	{ "honest",		"crooked" },
};


const char* const gaszPersonDuties[PDU_Chore + PCH_Num] =
{
	"it's a working day",
	"it's a school day",
	"there's little to eat",
	"the bin's full",
	"there's nothing clean",
	"it's a mess",
	"a child's going to school",
	"a child's coming out of school",
};


const char* const gaszPersonTies[PTI_End] =
{
	"stranger", "family", "partner", "", "", "", "", "", "flatmate", "neighbour", "friend", "workmate", "creditor", "debtor",
};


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
	uiPad = 0;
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

	pHouseholds = OPMalloc<CHouseholds>(uiDwellings);

	PreInit();
	CCreatureWorld::Init(uiWhos, uiSeed, pItems, pOffers);
	mpHouseholds = pHouseholds;
	masPeople.Init();
	masPeople.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		masPeople.Get(ui)->Init();
	}
	masPosts.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Class(void)
{
	CCreatureWorld::Class();

	U_Unknown(CArrayTemplate<SPerson>, masPeople);
	U_Unknown(CArrayTemplate<SPost>, masPosts);
	M_Pointer(mpHouseholds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Free(void)
{
	masPosts.Kill();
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
	ReturnOnFalse(masPeople.Write(pcFile));
	return masPosts.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CCreatureWorld::Load(pcFile));
	ReturnOnFalse(masPeople.Read(pcFile));
	return masPosts.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPerson* CPersonWorld::GetPerson(uint16 uiWho) { return masPeople.Get(uiWho); }
CHouseholds* CPersonWorld::GetHouseholds(void) { return &mpHouseholds; }
SHousehold* CPersonWorld::GetHouseholdOf(uint16 uiWho) { return mpHouseholds->Get(GetPerson(uiWho)->uiHousehold); }
SPost* CPersonWorld::GetPost(uint16 uiPost) { return masPosts.Get(uiPost); }
uint16 CPersonWorld::NumPosts(void) { return (uint16)masPosts.NumElements(); }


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
		psPerson->uiHabits = (uint8)(((Random(0, 99) < 35) ? HABIT_SMOKES : 0) | ((Random(0, 99) < 25) ? HABIT_DRINKS : 0) | ((Random(0, 99) < 12) ? HABIT_GAMBLES : 0));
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
	for (ui = 0; ui < uiPeople; ui++)
	{
		GetPerson((uint16)(uiFirst + ui))->uiHousehold = uiHousehold;
		GetCreature((uint16)(uiFirst + ui))->uiHome = uiDwelling;
	}
	return uiHousehold;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::AddPost(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank)
{
	SPost*	psPost;

	psPost = masPosts.Add();
	psPost->sPlace = sPlace;
	psPost->sHours = *psHours;
	psPost->uiWho = BEHAVIOUR_NONE;
	psPost->uiWage = uiWage;
	psPost->uiDress = uiDress;
	psPost->uiRank = uiRank;
	return (uint16)(NumPosts() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any they had.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GivePost(uint16 uiWho, uint16 uiPost)
{
	if (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
	{
		GetPost(GetPerson(uiWho)->uiPost)->uiWho = BEHAVIOUR_NONE;
	}
	GetPerson(uiWho)->uiPost = uiPost;
	if (uiPost != BEHAVIOUR_NONE)
	{
		GetPost(uiPost)->uiWho = uiWho;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they should be at their post in so many minutes, which is the same
// however often it's asked.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsDue(uint16 uiWho, uint16 uiMinutesSooner)
{
	uint16	uiDay;
	uint16	uiMinute;

	if (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiDay = muiDay;
	uiMinute = (uint16)(muiMinute + uiMinutesSooner);
	if (uiMinute >= MINUTES_IN_DAY)
	{
		uiMinute = (uint16)(uiMinute - MINUTES_IN_DAY);
		uiDay++;
	}
	return FindInTimetable(&GetPost(GetPerson(uiWho)->uiPost)->sHours, 1, uiDay, uiMinute, HashMix32(muiSeed + uiWho)) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsAtPost(uint16 uiWho)
{
	return (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && GetPlace(uiWho).Is(GetPost(GetPerson(uiWho)->uiPost)->sPlace);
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
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::TakeTurn(uint16 uiWho)
{
	CCreatureWorld::TakeTurn(uiWho);
	Claim(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What they owe a friend, the rent, and whether they stay where they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassWeek(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	ERentWeek	eRent;
	uint8		ui;

	psHousehold = mpHouseholds->Get(uiHousehold);
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		if (GetCreature((uint16)(psHousehold->uiFirst + ui))->uiAge == CAG_Old)
		{
			mpHouseholds->Earn(uiHousehold, 260);	//A pension.
		}
	}
	Repay(uiHousehold);
	if ((psHousehold->iMoney < (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent) && (psHousehold->uiWeeksOwed != 0))
	{
		Borrow(uiHousehold);
	}
	eRent = mpHouseholds->PayRent(uiHousehold);
	if (eRent == RW_MustGo)
	{
		MoveHome(uiHousehold, false);
	}
	else if (eRent == RW_CanMoveUp)
	{
		MoveHome(uiHousehold, true);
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
	uint8			ui;
	uint8			uiTie;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiRent = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + ui);
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || (psTie->uiKind == PTI_Owes) || (GetPerson(psTie->uiWho)->uiHousehold == uiHousehold) || (mpTies->GetFeeling(psTie->uiWho, uiWho) < TIE_LIKED))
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
	uint8			ui;
	uint8			uiTie;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiRent = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + ui);
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiKind != PTI_Owes))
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
// Up the ladder or down it, if there's a home for them there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MoveHome(uint16 uiHousehold, bool bUp)
{
	SHousehold*	psHousehold;
	uint16		uiDwelling;
	uint8		ui;

	uiDwelling = mpHouseholds->FindOnLadder(uiHousehold, bUp);
	if (uiDwelling == BEHAVIOUR_NONE)
	{
		return;
	}
	mpHouseholds->Move(uiHousehold, uiDwelling);
	psHousehold = mpHouseholds->Get(uiHousehold);
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		GetCreature((uint16)(psHousehold->uiFirst + ui))->uiHome = uiDwelling;
	}
	Settle(uiHousehold);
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
	if (IsServed(uiWho))
	{
		psCreature = GetCreature(uiWho);
		for (ui = 0; ui < CN_Safety; ui++)
		{
			if ((ui != CN_Tiredness) && (ui != CN_Dirt) && (psCreature->auiLevels[ui] < SERVED_LEVEL))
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
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindWant(uint16 uiWho, SWant* psWant)
{
	CCreatureWorld::FindWant(uiWho, psWant);
	FindDuty(uiWho, psWant);
	FindChild(uiWho, psWant);
	FindChore(uiWho, psWant);
	FindHabit(uiWho, psWant);
	if ((psWant->uiTask == CTA_Linger) && (GetPerson(uiWho)->uiDress <= PDR_Office) && IsHome(uiWho))
	{
		psWant->Init(PTA_DressForHome, 2, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
	}
	else if ((psWant->uiTask == CTA_Linger) && (Random(0, 2) != 0))
	{
		psWant->uiTask = PTA_SitAbout;
	}
	DressFirst(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// To be at their post, unless they're ill.  They set off in time to be there,
// the driven sooner and the idle later, and it's stronger with some than with
// others.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindDuty(uint16 uiWho, SWant* psWant)
{
	SPost*		psPost;
	SWant		sWant;
	EScaleSide	eDriven;
	uint16		uiTravel;
	uint8		uiStrength;
	bool		bSchool;

	if ((GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiUnwell != 0))
	{
		return;
	}
	psPost = GetPost(GetPerson(uiWho)->uiPost);
	eDriven = GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Driven);
	uiTravel = 0;
	if (!IsAtPost(uiWho))
	{
		uiTravel = GetDistance(uiWho, GetPlace(uiWho), psPost->sPlace);
		uiTravel = (uint16)(((uiTravel > TRAVEL_MOST) ? TRAVEL_MOST : uiTravel) + ((eDriven == SS_First) ? 20 : ((eDriven == SS_Second) ? 0 : 8)));
		if (IsDue(uiWho, 0) && !IsDue(uiWho, uiTravel))
		{
			return;  //It'd be over by the time they were there.
		}
	}
	if (!IsDue(uiWho, uiTravel))
	{
		return;
	}
	bSchool = GetCreature(uiWho)->uiAge <= CAG_Teen;
	uiStrength = ScaleAmount((uint8)(bSchool ? SCHOOL_STRENGTH : DUTY_STRENGTH), eDriven, 40);
	uiStrength = (uint8)(uiStrength + (HashMix32(muiSeed + uiWho) & 15));
	sWant.Init((uint16)(bSchool ? PTA_Study : PTA_Work), uiStrength, ITEM_NONE, BL_Duty, (uint8)(bSchool ? PDU_School : PDU_Work), BEHAVIOUR_NONE);
	KeepStronger(psWant, &sWant);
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
	uint8		ui;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiUnwell != 0))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiChild = (uint16)(psHousehold->uiFirst + ui);
		if ((GetCreature(uiChild)->uiAge != CAG_Child) || (GetPerson(uiChild)->uiPost == BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((mpSteps->Get(uiChild)->sWant.uiTask == PTA_Study) && !IsAtPost(uiChild) && IsHome(uiChild) && IsHome(uiWho))
		{
			WantChore(uiWho, PCH_Escort, PTA_Escort, SCHOOL_STRENGTH + 20, uiChild, psWant);
		}
		else if (IsAtPost(uiChild) && (mpSteps->Get(uiChild)->sWant.uiTask == PTA_Study))
		{
			uiTravel = GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiChild));
			if (!IsDue(uiChild, (uint16)(uiTravel + FETCH_SOONER)))
			{
				WantChore(uiWho, PCH_Fetch, PTA_Fetch, SCHOOL_STRENGTH, uiChild, psWant);
			}
		}
	}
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
	if (IsMinutePast(muiNow, psHousehold->auiClaimed[uiChore]) || (psHousehold->uiFirst + psHousehold->auiClaimer[uiChore] == uiWho))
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
		psHousehold->auiClaimer[uiChore] = (uint8)(uiWho - psHousehold->uiFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A smoke, by the door of where they live or of where they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindHabit(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;

	if (((GetPerson(uiWho)->uiHabits & HABIT_SMOKES) != 0) && IsMinutePast(muiNow, (uint16)(GetPerson(uiWho)->uiSmoked + SMOKE_EACH)) && IsHome(uiWho) && !IsNight(uiWho))
	{
		sWant.Init(PTA_Smoke, SMOKE_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it takes them somewhere that isn't home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOutdoors(uint16 uiWho, const SWant* psWant)
{
	if (psWant->uiTask == CTA_SeekOut)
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
	bPost = (psWant->uiTask == PTA_Work) || (psWant->uiTask == PTA_Study);
	if (bPost)
	{
		uiFor = GetPost(psPerson->uiPost)->uiDress;
	}
	else
	{
		uiFor = (uint8)(IsOutdoors(uiWho, psWant) ? PDR_Street : PDR_Home);
	}
	if ((uiFor == psPerson->uiDress) || (!bPost && (psPerson->uiDress <= PDR_Office)))
	{
		return;
	}
	if ((uiFor == PDR_Home) && IsTaskUndressed(psWant->uiTask))
	{
		return;
	}
	psWant->uiTask = (uint16)(bPost ? PTA_DressForPost : ((uiFor == PDR_Street) ? PTA_DressForStreet : PTA_DressForHome));
	psWant->uiOffer = ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// An offer's role is for one of a household, the first being 1, or for anyone if
// it's 0.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayTake(uint16 uiWho, uint32 uiOffer)
{
	SOffer*	psOffer;

	psOffer = mpOffers->Get(uiOffer);
	if ((GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (psOffer->uiRole == 0))
	{
		return psOffer->uiRole == 0;
	}
	return uiWho == (uint16)(GetHouseholdOf(uiWho)->uiFirst + psOffer->uiRole - 1);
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
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CPersonWorld::GetTask(uint16 uiTask)
{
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
	uint16	uiThem;

	switch (uiAt)
	{
	case PAT_Post:
		if (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = GetPost(GetPerson(uiWho)->uiPost)->sPlace;
		return true;
	case PAT_TheirPost:
		uiThem = GetThem(uiWho);
		if ((uiThem == BEHAVIOUR_NONE) || (GetPerson(uiThem)->uiPost == BEHAVIOUR_NONE))
		{
			return false;
		}
		psAt->sPlace = GetPost(GetPerson(uiThem)->uiPost)->sPlace;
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
		return DressFor(uiWho, psStep->uiState);
	case PAC_DressForPost:
		return (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && DressFor(uiWho, GetPost(GetPerson(uiWho)->uiPost)->uiDress);
	case PAC_Pay:
		return (uiOffer != ITEM_NONE) && mpHouseholds->Spend(GetPerson(uiWho)->uiHousehold, GetPrice(uiOffer));
	case PAC_Paid:
		mpHouseholds->Earn(GetPerson(uiWho)->uiHousehold, GetPost(GetPerson(uiWho)->uiPost)->uiWage);
		return true;
	case PAC_Buy:
		return Buy(uiWho);
	case PAC_Unpack:
		return Unpack(uiWho);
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
	case PAC_Smoked:
		GetPerson(uiWho)->uiSmoked = muiNow;
		Meet(uiWho, CN_Fun, CREATURE_FUN);
		return true;
	default:
		return CCreatureWorld::DoAct(uiWho, psStep, uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're at work until its hours are over, and a child is at school until
// somebody has come for them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SHousehold*	psHousehold;
	uint16		uiTask;
	uint16		uiOther;
	uint8		ui;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	if (uiTask == PTA_Fetch)
	{
		return !IsAtPost(GetThem(uiWho)) || (mpSteps->Get(GetThem(uiWho))->sWant.uiTask != PTA_Study);
	}
	if ((uiTask != PTA_Work) && (uiTask != PTA_Study))
	{
		return CCreatureWorld::IsEnough(uiWho, psStep, uiOffer);
	}
	if (IsDue(uiWho, 0) || IsDue(uiWho, EARLY_MOST))
	{
		return false;
	}
	if (GetCreature(uiWho)->uiAge != CAG_Child)
	{
		return true;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiOther = (uint16)(psHousehold->uiFirst + ui);
		if ((uiOther != uiWho) && (GetCreature(uiOther)->uiAge >= CAG_Teen) && GetPlace(uiOther).Is(GetPlace(uiWho)))
		{
			return true;
		}
	}
	return !IsDue(uiWho, (uint16)(MINUTES_IN_DAY - FETCH_LATER));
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
// As much as there's room for at home and money for.  Nobody goes with
// nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Buy(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint8		uiMeals;

	psHousehold = GetHouseholdOf(uiWho);
	uiMeals = 0;
	while ((uiMeals < SHOPPING_MEALS) && mpHouseholds->Spend(GetPerson(uiWho)->uiHousehold, PRICE_OF_MEAL))
	{
		uiMeals++;
	}
	uiMeals = (uiMeals < MEALS_FOR_NOTHING) ? (uint8)MEALS_FOR_NOTHING : uiMeals;
	return (psHousehold->uiLarder != ITEM_NONE) && (mpItems->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE);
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
	for (; (uiMeals > 0) && (mpItems->AddHeld(PIT_Food, FOOD_RAW, GetHouseholdOf(uiWho)->uiLarder) != ITEM_NONE); uiMeals--)
	{
	}
	return true;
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
// What's left at home is somebody's to tidy.  Anywhere else it's gone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Drop(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = GetHouseholdOf(uiWho);
	for (uiItem = mpItems->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = mpItems->GetFirstCarried(uiWho))
	{
		if (IsHome(uiWho) && ((psHousehold->uiLitter == 0) || psHousehold->sLitter.Is(GetPlace(uiWho))))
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
// All of theirs is clean again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WashClothes(uint16 uiWho)
{
	uint32	uiItem;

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

