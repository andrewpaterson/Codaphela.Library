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
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define SORROW_HEAVY		100		//Of 255.  They've no mind for much else.
#define SORROW_SHOWS		70		//They sit by themselves when they've nothing to do.
#define SORROW_SLEEPLESS	120
#define STAYS_HOME_DAYS		7		//How long somebody's away from their work or school for,
#define STAYS_HOME_DRIVEN	2		//or whoever would sooner work.
#define MOURN_FAR			180		//Minutes away that they'd come from to whoever has died,
#define HOLD_FAR			15		//and that somebody would come from to hold them.
#define HOLD_DAYS			3
#define HOLD_EACH			10		//Minutes between looking for somebody who would.
#define HOLD_EASES			6
#define MEAL_FAR			120
#define MEALS_BROUGHT		4
#define FAREWELL_DAYS		3		//How many days after somebody died it's the farewell, at least,
#define FAREWELL_SPREAD		3		//and one of how many.
#define FAREWELL_HOUR		10		//The first hour that one can be at.
#define FAREWELL_HOURS		6
#define FAREWELL_BEFORE		240		//Minutes before it that they do nothing that would keep them from it,
#define FAREWELL_EARLY		20		//that they'd be there before it,
#define FAREWELL_LASTS		40		//and that it lasts.
#define FAREWELL_DRESS		15		//To dress for it at home.
#define FLOWERS_DAYS		3		//Within so many after the first.
#define REMEMBER_DAYS		7
#define SORROWS_MINUTE		(4 * 60 + 10)	//When a day more has passed since.
#define SLEEPLESS_FROM		(3 * 60)
#define SLEEPLESS_SPREAD	90
#define SLEEPLESS_LASTS		110
#define STRAIN_DAY			14		//How long after a child of theirs has died two may come to blame each other,
#define STRAIN_ONE_IN		4		//one couple in so many,
#define STRAIN_COSTS		-70		//and how much less they think of each other.
#define CLOSE_FRIEND		40
#define MEAL_PLEASES		8
#define GENERATION			(16 * 365)	//Days between a parent and a child, at least.

#define MOURN_STRENGTH		205		//Before work or a meal.
#define FAREWELL_STRENGTH	195
#define HOLD_STRENGTH		185
#define COMFORTED_STRENGTH	230
#define BRING_STRENGTH		58
#define FLOWERS_STRENGTH	56
#define REMEMBER_STRENGTH	40
#define SLEEPLESS_STRENGTH	110


//By ESorrow, how deep it is at first and how much less each day.
static const uint8 gaauiSorrows[SO_Num][2] =
{
	{ 230, 6 }, { 255, 4 }, { 220, 6 }, { 170, 8 }, { 90, 15 }, { 30, 30 }, { 130, 14 }, { 70, 14 }, { 90, 10 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonWorld::NumSorrows(void) const { return masSorrows.NumElements(); }
SSorrow* CPersonWorld::GetSorrow(size uiSorrow) { return masSorrows.Get(uiSorrow); }
uint8 CPersonWorld::GetSadness(uint16 uiWho) { return *mauiSadness.Get(uiWho); }
bool CPersonWorld::FindSpot(uint16, const SDead* psDead, SPlace* psDest) { *psDest = psDead->sPlace; return true; }
bool CPersonWorld::FindRest(uint16, const SDead*, SPlace*) { return false; }
bool CPersonWorld::MayComeTo(uint16, uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// How sad each is, by the deepest of what they grieve for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SetSadness(void)
{
	SSorrow*	psSorrow;
	uint8*		puiSadness;
	size		ui;

	for (ui = 0; ui < mauiSadness.NumElements(); ui++)
	{
		*mauiSadness.Get(ui) = 0;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		puiSadness = mauiSadness.Get(psSorrow->uiWho);
		*puiSadness = (psSorrow->uiDepth > *puiSadness) ? psSorrow->uiDepth : *puiSadness;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiDead is which of those who've died it's for, or BEHAVIOUR_NONE if nobody has.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddSorrow(uint16 uiWho, uint16 uiFor, uint16 uiDead, uint8 uiKind)
{
	SSorrow	sSorrow;

	if ((GetCreature(uiWho)->uiAge == CAG_Baby) || (GetCreature(uiWho)->uiLife > CLF_Hurt))
	{
		return;
	}
	memset(&sSorrow, 0, sizeof(SSorrow));
	sSorrow.uiWho = uiWho;
	sSorrow.uiFor = uiFor;
	sSorrow.uiDead = uiDead;
	sSorrow.uiBegan = muiDay;
	sSorrow.uiVisited = muiDay;
	sSorrow.uiKind = uiKind;
	sSorrow.uiDepth = gaauiSorrows[uiKind][0];
	masSorrows.Add(&sSorrow);
	*mauiSadness.Get(uiWho) = (sSorrow.uiDepth > GetSadness(uiWho)) ? sSorrow.uiDepth : GetSadness(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody who has died was to somebody who has a tie to them, or SO_Num if they won't be missed.  Family is a parent or a child by how
// much older one is than the other.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetSorrowFor(uint16 uiWho, SCreatureTie* psTie)
{
	int32	iOlder;

	if (psTie->uiKind == CTI_Partner)
	{
		return SO_Partner;
	}
	if (psTie->uiKind == CTI_Family)
	{
		iOlder = (int32)GetCreature(psTie->uiWho)->uiBorn - (int32)GetCreature(uiWho)->uiBorn;
		return (uint8)((iOlder >= GENERATION) ? SO_Parent : ((iOlder <= -GENERATION) ? SO_Child : SO_Family));
	}
	if (psTie->iFeeling >= CLOSE_FRIEND)
	{
		return SO_Friend;
	}
	return (uint8)((psTie->iFeeling > 0) ? SO_Known : SO_Num);
}


//////////////////////////////////////////////////////////////////////////
//
// For the last who died, before anybody's ties to them are gone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GrieveFor(uint16 uiDead)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint8			uiKind;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psTie = (uiWho != uiDead) ? mpTies->Find(uiWho, uiDead) : NULL;
		uiKind = (uint8)((psTie != NULL) ? GetSorrowFor(uiWho, psTie) : SO_Num);
		if (uiKind != SO_Num)
		{
			AddSorrow(uiWho, uiDead, (uint16)(masDead.NumElements() - 1), uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who part.  Whoever still cared the more was left.  Children who lived with both grieve for it as well.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GrieveParting(SCouple* psCouple, uint16 uiGoes)
{
	uint16	uiChild;
	bool	bFirstLeft;

	bFirstLeft = mpTies->GetFeeling(psCouple->uiWho, psCouple->uiOther) >= mpTies->GetFeeling(psCouple->uiOther, psCouple->uiWho);
	AddSorrow(psCouple->uiWho, psCouple->uiOther, BEHAVIOUR_NONE, (uint8)(bFirstLeft ? SO_Left : SO_Parted));
	AddSorrow(psCouple->uiOther, psCouple->uiWho, BEHAVIOUR_NONE, (uint8)(bFirstLeft ? SO_Parted : SO_Left));
	if (uiGoes == BEHAVIOUR_NONE)
	{
		return;
	}
	for (uiChild = GetHouseholdOf(psCouple->uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if (GetCreature(uiChild)->uiAge < CAG_Grown)
		{
			AddSorrow(uiChild, uiGoes, BEHAVIOUR_NONE, SO_ParentsParted);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They aren't here to grieve any more, and if somebody else has their number nobody grieves for that one.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ForgetSorrows(uint16 uiWho, bool bNew)
{
	SSorrow*	psSorrow;
	size		ui;

	for (ui = masSorrows.NumElements(); ui > 0; ui--)
	{
		psSorrow = masSorrows.Get(ui - 1);
		if (psSorrow->uiWho == uiWho)
		{
			masSorrows.RemoveAt(ui - 1);
		}
		else if (bNew && (psSorrow->uiFor == uiWho))
		{
			psSorrow->uiFor = BEHAVIOUR_NONE;
		}
	}
	*mauiSadness.Get(uiWho) = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Being with somebody makes it pass sooner.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EaseSorrow(uint16 uiWho, uint8 uiBy)
{
	SSorrow*	psSorrow;
	uint8		uiSadness;
	size		ui;

	if (GetSadness(uiWho) == 0)
	{
		return;
	}
	uiSadness = 0;
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		if (psSorrow->uiWho == uiWho)
		{
			psSorrow->uiDepth = (uint8)((psSorrow->uiDepth > uiBy) ? psSorrow->uiDepth - uiBy : 1);
			uiSadness = (psSorrow->uiDepth > uiSadness) ? psSorrow->uiDepth : uiSadness;
		}
	}
	*mauiSadness.Get(uiWho) = uiSadness;
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes it is until the farewell to whoever a sorrow's for: less than nothing once it has begun.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetToFarewell(const SSorrow* psSorrow)
{
	int32	iDays;

	iDays = (int16)(masDead.Get(psSorrow->uiDead)->uiDay + FAREWELL_DAYS + psSorrow->uiDead % FAREWELL_SPREAD - muiDay);
	return iDays * MINUTES_IN_DAY + (FAREWELL_HOUR + psSorrow->uiDead % FAREWELL_HOURS) * 60 - (int32)muiMinute;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's time for them to do that for whoever it's for, and they haven't yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsTimeFor(SSorrow* psSorrow, uint16 uiTask)
{
	SHurt*	psHurt;
	int32	iTo;
	int16	iDays;

	if (psSorrow->uiDead == BEHAVIOUR_NONE)
	{
		return false;
	}
	iTo = GetToFarewell(psSorrow);
	iDays = (int16)(muiDay - masDead.Get(psSorrow->uiDead)->uiDay);
	switch (uiTask)
	{
	case PTA_Mourn:
		psHurt = ((psSorrow->uiFor != BEHAVIOUR_NONE) && (psSorrow->uiKind <= SO_Family) && ((psSorrow->uiFlags & SORROW_CAME) == 0)) ? FindHurt(psSorrow->uiFor) : NULL;
		return (psHurt != NULL) && (psHurt->uiState == HS_Dead);
	case PTA_Farewell:
		return (psSorrow->uiKind <= SO_Friend) && ((psSorrow->uiFlags & SORROW_FAREWELL) == 0) && (iTo <= FAREWELL_BEFORE) && (iTo > -FAREWELL_LASTS);
	case PTA_LayFlowers:
		return (psSorrow->uiKind <= SO_Family) && ((psSorrow->uiFlags & SORROW_FLOWERS) == 0) && (iDays >= 1) && (iDays <= FLOWERS_DAYS);
	case PTA_Remember:
		return (psSorrow->uiKind <= SO_Parent) && (iTo <= -FAREWELL_LASTS) && ((int16)(muiDay - psSorrow->uiVisited) >= REMEMBER_DAYS);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of theirs that it's time to do that for.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SSorrow* CPersonWorld::FindSorrow(uint16 uiWho, uint16 uiTask)
{
	size	ui;

	if (GetSadness(uiWho) == 0)
	{
		return NULL;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if ((masSorrows.Get(ui)->uiWho == uiWho) && IsTimeFor(masSorrows.Get(ui), uiTask))
		{
			return masSorrows.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at home in the first days after a partner, a parent or a child has died, or keep the day free for the farewell.  Nobody
// counts it against them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::StaysHome(uint16 uiWho)
{
	SSorrow*	psSorrow;
	int16		iDays;
	size		ui;

	if (GetSadness(uiWho) == 0)
	{
		return false;
	}
	iDays = (int16)((GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Driven) == SS_First) ? STAYS_HOME_DRIVEN : STAYS_HOME_DAYS);
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		if ((psSorrow->uiWho == uiWho) && (((psSorrow->uiKind <= SO_Parent) && ((int16)(muiDay - psSorrow->uiBegan) <= iDays)) || IsTimeFor(psSorrow, PTA_Farewell)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They leave their work, or turn round on the way to it, when they hear of it and when it's time to get ready for a farewell.  Whoever's out
// driving for it brings the vehicle back first.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LeaveToGrieve(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	if (IsWorkTask(uiTask) && !IsDriverTask(uiTask) && StaysHome(uiWho))
	{
		mpSteps->Drop(this, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it does to one is not what it does to another: some drink, and some are angry with everybody.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DrinksItOff(uint16 uiWho) { return (GetSadness(uiWho) >= SORROW_HEAVY) && (HashMix32(muiSeed * 13 + uiWho) % 4 == 0); }
bool CPersonWorld::IsAngryAtIt(uint16 uiWho) { return (GetSadness(uiWho) >= SORROW_HEAVY) && (HashMix32(muiSeed * 13 + uiWho) % 4 == 1); }
bool CPersonWorld::SitsAndGrieves(uint16 uiWho) { return GetSadness(uiWho) >= SORROW_SHOWS; }


//////////////////////////////////////////////////////////////////////////
//
// They wake in the small hours of two nights in three, and are up for a while.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsSleepless(uint16 uiWho)
{
	uint32	uiTonight;
	uint16	uiFrom;

	if ((GetSadness(uiWho) < SORROW_SLEEPLESS) || (GetCreature(uiWho)->uiUnwell != 0))
	{
		return false;
	}
	uiTonight = HashMix32(muiSeed + uiWho * 31u + ((uint32)muiDay << 16));
	uiFrom = (uint16)(SLEEPLESS_FROM + (uiTonight >> 8) % SLEEPLESS_SPREAD);
	return (uiTonight % 3 != 0) && (muiMinute >= uiFrom) && (muiMinute < uiFrom + SLEEPLESS_LASTS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever grieves eats less, and little's any fun.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetUrgency(uint16 uiWho, uint8 uiNeed)
{
	uint8	uiUrgency;

	uiUrgency = CCreatureWorld::GetUrgency(uiWho, uiNeed);
	if ((GetSadness(uiWho) < SORROW_HEAVY) || ((uiNeed != CN_Hunger) && (uiNeed != CN_Fun)))
	{
		return uiUrgency;
	}
	return (uint8)((uiUrgency / 2 < NEED_BOTHER) ? 0 : uiUrgency / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody leaves a farewell for the toilet if they can help it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsHoldingOn(uint16 uiWho) { return mpSteps->Get(uiWho)->sWant.uiTask == PTA_Farewell; }


//////////////////////////////////////////////////////////////////////////
//
// To whoever has just died, to the farewell, to where it was with flowers, or to where they rest.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindGrief(uint16 uiWho, SWant* psWant)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	SPlace		sPlace;

	if (masSorrows.IsEmpty() || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return;
	}
	if ((GetSadness(uiWho) != 0) && IsSleepless(uiWho) && IsHome(uiWho))
	{
		sWant.Init(PTA_Grieve, SLEEPLESS_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	if ((GetSadness(uiWho) != 0) && (GetCreature(uiWho)->uiAge >= CAG_Teen) && (GetCreature(uiWho)->uiUnwell == 0))
	{
		psSorrow = FindSorrow(uiWho, PTA_Mourn);
		if ((psSorrow != NULL) && MayComeTo(uiWho, psSorrow->uiFor) && (GetDistance(uiWho, GetPlace(uiWho), GetPlace(psSorrow->uiFor)) <= MOURN_FAR))
		{
			sWant.Init(PTA_Mourn, MOURN_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, psSorrow->uiFor);
			KeepStronger(psWant, &sWant);
		}
		FindFarewell(uiWho, psWant);
	}
	if (!IsFreeToGo(uiWho))
	{
		return;
	}
	psSorrow = FindSorrow(uiWho, PTA_LayFlowers);
	if ((psSorrow != NULL) && FindSpot(uiWho, masDead.Get(psSorrow->uiDead), &sPlace))
	{
		sWant.Init(PTA_LayFlowers, FLOWERS_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	psSorrow = FindSorrow(uiWho, PTA_Remember);
	if ((psSorrow != NULL) && FindRest(uiWho, masDead.Get(psSorrow->uiDead), &sPlace))
	{
		sWant.Init(PTA_Remember, REMEMBER_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	FindToFeed(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's out and isn't dressed for it goes home first, if there's time for that.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindFarewell(uint16 uiWho, SWant* psWant)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	SPlace		sPlace;
	SPlace		sHome;
	int32		iTo;
	int32		iByHome;
	uint16		uiTask;

	psSorrow = FindSorrow(uiWho, PTA_Farewell);
	if ((psSorrow == NULL) || !FindRest(uiWho, masDead.Get(psSorrow->uiDead), &sPlace))
	{
		return;
	}
	iTo = GetToFarewell(psSorrow);
	uiTask = BEHAVIOUR_NONE;
	if ((mpSteps->Get(uiWho)->sWant.uiTask == PTA_Farewell) || (iTo <= (int32)GetDistance(uiWho, GetPlace(uiWho), sPlace) + FAREWELL_EARLY))
	{
		uiTask = PTA_Farewell;
	}
	else if ((GetPerson(uiWho)->uiDress != PDR_Mourning) && HasHome(uiWho))
	{
		sHome = GetCreature(uiWho)->sHome;
		iByHome = (int32)GetDistance(uiWho, GetPlace(uiWho), sHome) + (int32)GetDistance(uiWho, sHome, sPlace);
		uiTask = (uint16)((iTo <= iByHome + FAREWELL_DRESS + FAREWELL_EARLY) ? PTA_DressToMourn : BEHAVIOUR_NONE);
	}
	if (uiTask != BEHAVIOUR_NONE)
	{
		sWant.Init(uiTask, FAREWELL_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A friend who stays at home in the first days has a meal brought to them, by one friend a day.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindToFeed(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	uint8			ui;
	bool			bAtIt;

	if ((GetSadness(uiWho) >= SORROW_HEAVY) || !HasHome(uiWho) || (GetHouseholdOf(uiWho)->uiLarder == ITEM_NONE))
	{
		return;
	}
	bAtIt = mpSteps->Get(uiWho)->sWant.uiTask == PTA_BringMeal;
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || (GetSadness(psTie->uiWho) < SORROW_HEAVY) || (GetPerson(psTie->uiWho)->uiHousehold == GetPerson(uiWho)->uiHousehold) || (GetCreature(psTie->uiWho)->uiLife != CLF_Well) || !HasHome(psTie->uiWho))
		{
			continue;
		}
		if ((bAtIt && (GetThem(uiWho) == psTie->uiWho)) || (!bAtIt && StaysHome(psTie->uiWho) && !IsFedToday(psTie->uiWho) && IsHome(psTie->uiWho) && (CountHeld(GetHouseholdOf(uiWho)->uiLarder, PIT_Food) > MEALS_BROUGHT) &&
			(GetDistance(uiWho, GetPlace(uiWho), GetCreature(psTie->uiWho)->sHome) <= MEAL_FAR)))
		{
			sWant.Init(PTA_BringMeal, BRING_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, psTie->uiWho);
			KeepStronger(psWant, &sWant);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsFedToday(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if ((masSorrows.Get(ui)->uiWho == uiWho) && (masSorrows.Get(ui)->uiFed == (uint8)(muiDay + 1)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoGrief(uint16 uiWho, const STaskStep* psStep)
{
	SSorrow*	psSorrow;
	size		ui;

	switch (psStep->uiAct)
	{
	case PAC_Mourned:
		psSorrow = FindSorrow(uiWho, PTA_Mourn);
		if (psSorrow == NULL)
		{
			return false;		//They've been fetched.
		}
		psSorrow->uiFlags |= SORROW_CAME;
		return true;
	case PAC_Hold:
		return HoldThem(uiWho);
	case PAC_FetchMeal:
		return FetchMeal(uiWho);
	case PAC_GiveMeal:
		return GiveMeal(uiWho);
	case PAC_SaidFarewell:
		for (ui = 0; ui < masSorrows.NumElements(); ui++)
		{
			psSorrow = masSorrows.Get(ui);
			if ((psSorrow->uiWho == uiWho) && (psSorrow->uiDead != BEHAVIOUR_NONE) && (GetToFarewell(psSorrow) <= 0))
			{
				psSorrow->uiFlags |= SORROW_FAREWELL;
				psSorrow->uiVisited = muiDay;
			}
		}
		return true;
	case PAC_LayFlowers:
		psSorrow = FindSorrow(uiWho, PTA_LayFlowers);
		if (psSorrow == NULL)
		{
			return false;
		}
		psSorrow->uiFlags |= SORROW_FLOWERS;
		masDead.Get(psSorrow->uiDead)->uiFlowers = (uint8)(muiDay - masDead.Get(psSorrow->uiDead)->uiDay);
		return true;
	case PAC_Remembered:
		psSorrow = FindSorrow(uiWho, PTA_Remember);
		if (psSorrow != NULL)
		{
			psSorrow->uiVisited = muiDay;
		}
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's grieving stands there with them for a while, if they're still there and haven't something on their mind that's stronger.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HoldThem(uint16 uiWho)
{
	const STaskStep*	psStep;
	SWant				sWant;
	uint16				uiThem;
	size				ui;

	uiThem = GetThem(uiWho);
	if ((uiThem == BEHAVIOUR_NONE) || !IsNearby(uiWho, uiThem) || IsAsleep(uiThem) || (GetSadness(uiThem) == 0))
	{
		return false;
	}
	psStep = mpSteps->GetStep(this, uiThem);
	sWant.Init(PTA_BeComforted, COMFORTED_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiWho);
	if (((psStep != NULL) && (psStep->uiAct == TA_Go)) || !mpSteps->BreakIn(this, uiThem, &sWant) || !mpSteps->Begin(this, uiThem, &sWant))
	{
		return false;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if (masSorrows.Get(ui)->uiWho == uiThem)
		{
			masSorrows.Get(ui)->uiHeld = (uint8)(muiDay + 1);
		}
	}
	EaseSorrow(uiThem, HOLD_EASES);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of their own larder, as long as there's enough left for those they live with.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FetchMeal(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiNext;
	uint8		uiMeals;

	psHousehold = GetHouseholdOf(uiWho);
	if ((psHousehold->uiLarder == ITEM_NONE) || (CountHeld(psHousehold->uiLarder, PIT_Food) <= MEALS_BROUGHT))
	{
		return false;
	}
	uiMeals = 0;
	for (uiItem = mpItems->GetFirstHeld(psHousehold->uiLarder); (uiItem != ITEM_NONE) && (uiMeals < MEALS_BROUGHT); uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		if (mpItems->GetKind(uiItem) == PIT_Food)
		{
			mpItems->Remove(uiItem);
			uiMeals++;
		}
	}
	return mpItems->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::GiveMeal(uint16 uiWho)
{
	uint32	uiBag;
	uint16	uiThem;
	uint8	uiMeals;
	size	ui;

	uiThem = GetThem(uiWho);
	uiBag = mpItems->FindCarried(uiWho, PIT_Bag);
	if ((uiThem == BEHAVIOUR_NONE) || !HasHome(uiThem) || (uiBag == ITEM_NONE))
	{
		return false;
	}
	uiMeals = mpItems->GetState(uiBag);
	mpItems->Remove(uiBag);
	for (; (uiMeals > 0) && (GetHouseholdOf(uiThem)->uiLarder != ITEM_NONE) && (mpItems->AddHeld(PIT_Food, FOOD_COOKED, GetHouseholdOf(uiThem)->uiLarder) != ITEM_NONE); uiMeals--)
	{
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if (masSorrows.Get(ui)->uiWho == uiThem)
		{
			masSorrows.Get(ui)->uiFed = (uint8)(muiDay + 1);
		}
	}
	mpTies->Change(uiThem, uiWho, MEAL_PLEASES, PTR_Favour, muiDay);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever somebody's closest to of those who are near them, awake and in the middle of nothing: their partner if that's one of them.  Never
// uiFor, who they're sad about.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindHolder(uint16 uiWho, uint16 uiFor)
{
	SCreatureTie*	psTie;
	SWant*			psWant;
	uint16			uiBest;
	int16			iScore;
	int16			iBest;
	uint8			ui;

	uiBest = BEHAVIOUR_NONE;
	iBest = TIE_LIKED - 1;
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiWho == uiFor) || (GetCreature(psTie->uiWho)->uiLife != CLF_Well) || (GetCreature(psTie->uiWho)->uiAge < CAG_Child) || IsAsleep(psTie->uiWho) || (GetDistance(psTie->uiWho, GetPlace(psTie->uiWho), GetPlace(uiWho)) > HOLD_FAR))
		{
			continue;
		}
		psWant = &mpSteps->Get(psTie->uiWho)->sWant;
		if ((psWant->uiTask != BEHAVIOUR_NONE) && (psWant->uiOffer != ITEM_NONE) && !IsTaskAtRest(psWant->uiTask))
		{
			continue;		//At a counter, or washing.  They're asked again.
		}
		iScore = (int16)(psTie->iFeeling + ((psTie->uiKind == CTI_Partner) ? 2 * TIE_MOST : ((psTie->uiKind == CTI_Family) ? TIE_MOST : 0)));
		if (iScore > iBest)
		{
			iBest = iScore;
			uiBest = psTie->uiWho;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day in the first days, whoever's closest comes and holds them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassHolding(void)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	uint16		uiHolder;
	size		ui;

	if (muiMinute % HOLD_EACH != 0)
	{
		return;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		if (((psSorrow->uiKind > SO_Family) && (psSorrow->uiKind != SO_Left) && (psSorrow->uiKind != SO_ParentsParted)) || ((int16)(muiDay - psSorrow->uiBegan) >= HOLD_DAYS) || (psSorrow->uiHeld == (uint8)(muiDay + 1)) || (GetCreature(psSorrow->uiWho)->uiLife != CLF_Well) || IsAsleep(psSorrow->uiWho))
		{
			continue;
		}
		uiHolder = FindHolder(psSorrow->uiWho, psSorrow->uiFor);
		sWant.Init(PTA_Hold, HOLD_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, psSorrow->uiWho);
		if ((uiHolder != BEHAVIOUR_NONE) && (mpSteps->Get(uiHolder)->sWant.uiTask != PTA_Hold) && (mpSteps->Get(uiHolder)->sWant.uiTask != PTA_BeComforted) && mpSteps->BreakIn(this, uiHolder, &sWant))
		{
			mpSteps->Begin(this, uiHolder, &sWant);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two whose child has died may come to blame each other for it, and part.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::StrainCouple(const SSorrow* psSorrow)
{
	uint16	uiPartner;

	if ((psSorrow->uiKind != SO_Child) || ((int16)(muiDay - psSorrow->uiBegan) != STRAIN_DAY))
	{
		return;
	}
	uiPartner = GetPartner(psSorrow->uiWho);
	if ((uiPartner != BEHAVIOUR_NONE) && (psSorrow->uiWho < uiPartner) && (Random(1, STRAIN_ONE_IN) == 1))
	{
		mpTies->Change(psSorrow->uiWho, uiPartner, STRAIN_COSTS, CTR_Quarrel, muiDay);
		mpTies->Change(uiPartner, psSorrow->uiWho, STRAIN_COSTS, CTR_Quarrel, muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A day more has passed.  What's faded altogether is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassSorrows(void)
{
	SSorrow*	psSorrow;
	uint8		uiFades;
	size		ui;

	PassHolding();
	if (muiMinute != SORROWS_MINUTE)
	{
		return;
	}
	for (ui = masSorrows.NumElements(); ui > 0; ui--)
	{
		psSorrow = masSorrows.Get(ui - 1);
		StrainCouple(psSorrow);
		uiFades = gaauiSorrows[psSorrow->uiKind][1];
		if (psSorrow->uiDepth <= uiFades)
		{
			masSorrows.RemoveAt(ui - 1);
			continue;
		}
		psSorrow->uiDepth = (uint8)(psSorrow->uiDepth - uiFades);
	}
	SetSadness();
	for (ui = masKeepsakes.NumElements(); ui > 0; ui--)
	{
		if (!IsStillKept(masKeepsakes.Get(ui - 1)))
		{
			masKeepsakes.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dearest thing that was somebody's own, which whoever has it from them is to keep.  ITEM_NONE if there's none at home.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindKeepsake(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiBest;

	if ((GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (GetHouseholdOf(uiWho)->uiThings == ITEM_NONE))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	for (uiItem = mpItems->GetFirstHeld(GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if ((mpItems->GetOwner(uiItem) == uiWho) && ((uiBest == ITEM_NONE) || (GetWorth(uiItem) > GetWorth(uiBest))))
		{
			uiBest = uiItem;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// It's never pawned or sold while they have it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Keep(uint32 uiItem, uint16 uiWho)
{
	SKeepsake	sKeepsake;

	if ((uiItem == ITEM_NONE) || (uiWho == BEHAVIOUR_NONE) || !mpItems->IsItem(uiItem) || (mpItems->GetOwner(uiItem) != uiWho))
	{
		return;
	}
	sKeepsake.uiItem = uiItem;
	sKeepsake.uiWho = uiWho;
	sKeepsake.uiThing = mpItems->GetState(uiItem);
	masKeepsakes.Add(&sKeepsake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsStillKept(const SKeepsake* psKeepsake)
{
	return mpItems->IsItem(psKeepsake->uiItem) && (mpItems->GetKind(psKeepsake->uiItem) == PIT_Valuable) && (mpItems->GetState(psKeepsake->uiItem) == psKeepsake->uiThing) && (mpItems->GetOwner(psKeepsake->uiItem) == psKeepsake->uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsKeepsake(uint32 uiItem)
{
	size	ui;

	for (ui = 0; ui < masKeepsakes.NumElements(); ui++)
	{
		if ((masKeepsakes.Get(ui)->uiItem == uiItem) && IsStillKept(masKeepsakes.Get(ui)))
		{
			return true;
		}
	}
	return false;
}

