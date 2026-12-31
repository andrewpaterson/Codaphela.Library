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
void CPersonGrief::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masSorrows.Init();
	masKeepsakes.Init();
	mauiSadness.Init();
	mauiSadness.GrowToAtLeastNumElements(pcWorld->NumWhos());
	mauiSadness.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::Kill(void)
{
	mauiSadness.Kill();
	masKeepsakes.Kill();
	masSorrows.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::Write(CFileWriter* pcFile) { return masSorrows.Write(pcFile) && masKeepsakes.Write(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::Read(CFileReader* pcFile)
{
	if (!masSorrows.Read(pcFile) || !masKeepsakes.Read(pcFile))
	{
		return false;
	}
	mauiSadness.GrowToAtLeastNumElements(mpcWorld->NumWhos());
	SetSadness();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonGrief::Num(void) const { return masSorrows.NumElements(); }
SSorrow* CPersonGrief::Get(size uiSorrow) { return masSorrows.Get(uiSorrow); }
uint8 CPersonGrief::GetSadness(uint16 uiWho) { return *mauiSadness.Get(uiWho); }
bool CPersonGrief::FindSpot(uint16, const SDead* psDead, SPlace* psDest) { *psDest = psDead->sPlace; return true; }
bool CPersonGrief::FindRest(uint16, const SDead*, SPlace*) { return false; }
bool CPersonGrief::MayComeTo(uint16, uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// How sad each is, by the deepest of what they grieve for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::SetSadness(void)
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
void CPersonGrief::Add(uint16 uiWho, uint16 uiFor, uint16 uiDead, uint8 uiKind)
{
	SSorrow	sSorrow;

	if ((mpcWorld->GetCreature(uiWho)->uiAge == CAG_Baby) || (mpcWorld->GetCreature(uiWho)->uiLife > CLF_Hurt))
	{
		return;
	}
	memset(&sSorrow, 0, sizeof(SSorrow));
	sSorrow.uiWho = uiWho;
	sSorrow.uiFor = uiFor;
	sSorrow.uiDead = uiDead;
	sSorrow.uiBegan = mpcWorld->GetDay();
	sSorrow.uiVisited = mpcWorld->GetDay();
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
uint8 CPersonGrief::GetSorrowFor(uint16 uiWho, SCreatureTie* psTie)
{
	int32	iOlder;

	if (psTie->uiKind == CTI_Partner)
	{
		return SO_Partner;
	}
	if (psTie->uiKind == CTI_Family)
	{
		iOlder = (int32)mpcWorld->GetCreature(psTie->uiWho)->uiBorn - (int32)mpcWorld->GetCreature(uiWho)->uiBorn;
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
void CPersonGrief::GrieveFor(uint16 uiDead)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint8			uiKind;

	for (uiWho = 0; uiWho < mpcWorld->NumWhos(); uiWho++)
	{
		psTie = (uiWho != uiDead) ? mpcWorld->GetTies()->Find(uiWho, uiDead) : NULL;
		uiKind = (psTie != NULL) ? GetSorrowFor(uiWho, psTie) : (uint8)SO_Num;
		if (uiKind != SO_Num)
		{
			Add(uiWho, uiDead, (uint16)(mpcWorld->GetEstate()->NumDead() - 1), uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who part.  Whoever still cared the more was left.  Children who lived with both grieve for it as well.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::GrieveParting(SCouple* psCouple, uint16 uiGoes)
{
	uint16	uiChild;
	bool	bFirstLeft;

	bFirstLeft = mpcWorld->GetTies()->GetFeeling(psCouple->uiWho, psCouple->uiOther) >= mpcWorld->GetTies()->GetFeeling(psCouple->uiOther, psCouple->uiWho);
	Add(psCouple->uiWho, psCouple->uiOther, BEHAVIOUR_NONE, (uint8)(bFirstLeft ? SO_Left : SO_Parted));
	Add(psCouple->uiOther, psCouple->uiWho, BEHAVIOUR_NONE, (uint8)(bFirstLeft ? SO_Parted : SO_Left));
	if (uiGoes == BEHAVIOUR_NONE)
	{
		return;
	}
	for (uiChild = mpcWorld->GetHouseholdOf(psCouple->uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcWorld->GetHouseholds()->GetNext(uiChild))
	{
		if (mpcWorld->GetCreature(uiChild)->uiAge < CAG_Grown)
		{
			Add(uiChild, uiGoes, BEHAVIOUR_NONE, SO_ParentsParted);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They aren't here to grieve any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::Forget(uint16 uiWho)
{
	size	ui;

	for (ui = masSorrows.NumElements(); ui > 0; ui--)
	{
		if (masSorrows.Get(ui - 1)->uiWho == uiWho)
		{
			masSorrows.RemoveAt(ui - 1);
		}
	}
	*mauiSadness.Get(uiWho) = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody grieves for the one who has their number now.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::BeNew(uint16 uiWho)
{
	size	ui;

	Forget(uiWho);
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if (masSorrows.Get(ui)->uiFor == uiWho)
		{
			masSorrows.Get(ui)->uiFor = BEHAVIOUR_NONE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Being with somebody makes it pass sooner.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::Ease(uint16 uiWho, uint8 uiBy)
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
int32 CPersonGrief::GetToFarewell(const SSorrow* psSorrow)
{
	int32	iDays;

	iDays = (int16)(mpcWorld->GetEstate()->GetDead(psSorrow->uiDead)->uiDay + FAREWELL_DAYS + psSorrow->uiDead % FAREWELL_SPREAD - mpcWorld->GetDay());
	return iDays * MINUTES_IN_DAY + (FAREWELL_HOUR + psSorrow->uiDead % FAREWELL_HOURS) * 60 - (int32)mpcWorld->GetMinuteOfDay();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's time for them to do that for whoever it's for, and they haven't yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::IsTimeFor(SSorrow* psSorrow, uint16 uiTask)
{
	SHurt*	psHurt;
	int32	iTo;
	int16	iDays;

	if (psSorrow->uiDead == BEHAVIOUR_NONE)
	{
		return false;
	}
	iTo = GetToFarewell(psSorrow);
	iDays = (int16)(mpcWorld->GetDay() - mpcWorld->GetEstate()->GetDead(psSorrow->uiDead)->uiDay);
	switch (uiTask)
	{
	case PTA_Mourn:
		psHurt = ((psSorrow->uiFor != BEHAVIOUR_NONE) && (psSorrow->uiKind <= SO_Family) && ((psSorrow->uiFlags & SORROW_CAME) == 0)) ? mpcWorld->GetHurt()->Find(psSorrow->uiFor) : NULL;
		return (psHurt != NULL) && (psHurt->uiState == HS_Dead);
	case PTA_Farewell:
		return (psSorrow->uiKind <= SO_Friend) && ((psSorrow->uiFlags & SORROW_FAREWELL) == 0) && (iTo <= FAREWELL_BEFORE) && (iTo > -FAREWELL_LASTS);
	case PTA_LayFlowers:
		return (psSorrow->uiKind <= SO_Family) && ((psSorrow->uiFlags & SORROW_FLOWERS) == 0) && (iDays >= 1) && (iDays <= FLOWERS_DAYS);
	case PTA_Remember:
		return (psSorrow->uiKind <= SO_Parent) && (iTo <= -FAREWELL_LASTS) && ((int16)(mpcWorld->GetDay() - psSorrow->uiVisited) >= REMEMBER_DAYS);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of theirs that it's time to do that for.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SSorrow* CPersonGrief::Find(uint16 uiWho, uint16 uiTask)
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
bool CPersonGrief::StaysHome(uint16 uiWho)
{
	SSorrow*	psSorrow;
	int16		iDays;
	size		ui;

	if (GetSadness(uiWho) == 0)
	{
		return false;
	}
	iDays = (int16)((GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Driven) == SS_First) ? STAYS_HOME_DRIVEN : STAYS_HOME_DAYS);
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		if ((psSorrow->uiWho == uiWho) && (((psSorrow->uiKind <= SO_Parent) && ((int16)(mpcWorld->GetDay() - psSorrow->uiBegan) <= iDays)) || IsTimeFor(psSorrow, PTA_Farewell)))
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
void CPersonGrief::LeaveToGrieve(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask;
	if (IsWorkTask(uiTask) && !IsDriverTask(uiTask) && StaysHome(uiWho))
	{
		mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it does to one is not what it does to another: some drink, and some are angry with everybody.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::IsHeavy(uint16 uiWho) { return GetSadness(uiWho) >= SORROW_HEAVY; }
bool CPersonGrief::DrinksItOff(uint16 uiWho) { return IsHeavy(uiWho) && (HashMix32(mpcWorld->GetSeed() * 13 + uiWho) % 4 == 0); }
bool CPersonGrief::IsAngryAtIt(uint16 uiWho) { return IsHeavy(uiWho) && (HashMix32(mpcWorld->GetSeed() * 13 + uiWho) % 4 == 1); }
bool CPersonGrief::SitsAndGrieves(uint16 uiWho) { return GetSadness(uiWho) >= SORROW_SHOWS; }


//////////////////////////////////////////////////////////////////////////
//
// They wake in the small hours of two nights in three, and are up for a while.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::IsSleepless(uint16 uiWho)
{
	uint32	uiTonight;
	uint16	uiFrom;

	if ((GetSadness(uiWho) < SORROW_SLEEPLESS) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0))
	{
		return false;
	}
	uiTonight = HashMix32(mpcWorld->GetSeed() + uiWho * 31u + ((uint32)mpcWorld->GetDay() << 16));
	uiFrom = (uint16)(SLEEPLESS_FROM + (uiTonight >> 8) % SLEEPLESS_SPREAD);
	return (uiTonight % 3 != 0) && (mpcWorld->GetMinuteOfDay() >= uiFrom) && (mpcWorld->GetMinuteOfDay() < uiFrom + SLEEPLESS_LASTS);
}


//////////////////////////////////////////////////////////////////////////
//
// To whoever has just died, to the farewell, to where it was with flowers, or to where they rest.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::FindWant(uint16 uiWho, SWant* psWant)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	SPlace		sPlace;

	if (masSorrows.IsEmpty() || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return;
	}
	if ((GetSadness(uiWho) != 0) && IsSleepless(uiWho) && mpcWorld->IsHome(uiWho))
	{
		sWant.Init(PTA_Grieve, SLEEPLESS_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	if ((GetSadness(uiWho) != 0) && (mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Teen) && (mpcWorld->GetCreature(uiWho)->uiUnwell == 0))
	{
		psSorrow = Find(uiWho, PTA_Mourn);
		if ((psSorrow != NULL) && MayComeTo(uiWho, psSorrow->uiFor) && (mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(psSorrow->uiFor)) <= MOURN_FAR))
		{
			sWant.Init(PTA_Mourn, MOURN_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, psSorrow->uiFor);
			KeepStronger(psWant, &sWant);
		}
		FindFarewell(uiWho, psWant);
	}
	if (!mpcWorld->IsFreeToGo(uiWho))
	{
		return;
	}
	psSorrow = Find(uiWho, PTA_LayFlowers);
	if ((psSorrow != NULL) && FindSpot(uiWho, mpcWorld->GetEstate()->GetDead(psSorrow->uiDead), &sPlace))
	{
		sWant.Init(PTA_LayFlowers, FLOWERS_STRENGTH, ITEM_NONE, BL_Duty, PDU_Grief, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	psSorrow = Find(uiWho, PTA_Remember);
	if ((psSorrow != NULL) && FindRest(uiWho, mpcWorld->GetEstate()->GetDead(psSorrow->uiDead), &sPlace))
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
void CPersonGrief::FindFarewell(uint16 uiWho, SWant* psWant)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	SPlace		sPlace;
	SPlace		sHome;
	int32		iTo;
	int32		iByHome;
	uint16		uiTask;

	psSorrow = Find(uiWho, PTA_Farewell);
	if ((psSorrow == NULL) || !FindRest(uiWho, mpcWorld->GetEstate()->GetDead(psSorrow->uiDead), &sPlace))
	{
		return;
	}
	iTo = GetToFarewell(psSorrow);
	uiTask = BEHAVIOUR_NONE;
	if ((mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_Farewell) || (iTo <= (int32)mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), sPlace) + FAREWELL_EARLY))
	{
		uiTask = PTA_Farewell;
	}
	else if ((mpcWorld->GetPerson(uiWho)->uiDress != PDR_Mourning) && mpcWorld->HasHome(uiWho))
	{
		sHome = mpcWorld->GetCreature(uiWho)->sHome;
		iByHome = (int32)mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), sHome) + (int32)mpcWorld->GetDistance(uiWho, sHome, sPlace);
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
void CPersonGrief::FindToFeed(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	uint8			ui;
	bool			bAtIt;

	if (IsHeavy(uiWho) || !mpcWorld->HasHome(uiWho) || (mpcWorld->GetHouseholdOf(uiWho)->uiLarder == ITEM_NONE))
	{
		return;
	}
	bAtIt = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_BringMeal;
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpcWorld->GetTies()->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || !IsHeavy(psTie->uiWho) || (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == mpcWorld->GetPerson(uiWho)->uiHousehold) || (mpcWorld->GetCreature(psTie->uiWho)->uiLife != CLF_Well) || !mpcWorld->HasHome(psTie->uiWho))
		{
			continue;
		}
		if ((bAtIt && (mpcWorld->GetThem(uiWho) == psTie->uiWho)) || (!bAtIt && StaysHome(psTie->uiWho) && !IsFedToday(psTie->uiWho) && mpcWorld->IsHome(psTie->uiWho) && (mpcWorld->CountHeld(mpcWorld->GetHouseholdOf(uiWho)->uiLarder, PIT_Food) > MEALS_BROUGHT) &&
			(mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetCreature(psTie->uiWho)->sHome) <= MEAL_FAR)))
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
bool CPersonGrief::IsFedToday(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if ((masSorrows.Get(ui)->uiWho == uiWho) && (masSorrows.Get(ui)->uiFed == (uint8)(mpcWorld->GetDay() + 1)))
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
bool CPersonGrief::Do(uint16 uiWho, const STaskStep* psStep)
{
	SSorrow*	psSorrow;
	size		ui;

	switch (psStep->uiAct)
	{
	case PAC_Mourned:
		psSorrow = Find(uiWho, PTA_Mourn);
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
				psSorrow->uiVisited = mpcWorld->GetDay();
			}
		}
		return true;
	case PAC_LayFlowers:
		psSorrow = Find(uiWho, PTA_LayFlowers);
		if (psSorrow == NULL)
		{
			return false;
		}
		psSorrow->uiFlags |= SORROW_FLOWERS;
		mpcWorld->GetEstate()->GetDead(psSorrow->uiDead)->uiFlowers = (uint8)(mpcWorld->GetDay() - mpcWorld->GetEstate()->GetDead(psSorrow->uiDead)->uiDay);
		return true;
	case PAC_Remembered:
		psSorrow = Find(uiWho, PTA_Remember);
		if (psSorrow != NULL)
		{
			psSorrow->uiVisited = mpcWorld->GetDay();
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
bool CPersonGrief::HoldThem(uint16 uiWho)
{
	const STaskStep*	psStep;
	SWant				sWant;
	uint16				uiThem;
	size				ui;

	uiThem = mpcWorld->GetThem(uiWho);
	if ((uiThem == BEHAVIOUR_NONE) || !mpcWorld->IsNearby(uiWho, uiThem) || mpcWorld->IsAsleep(uiThem) || (GetSadness(uiThem) == 0))
	{
		return false;
	}
	psStep = mpcWorld->GetSteps()->GetStep(mpcWorld, uiThem);
	sWant.Init(PTA_BeComforted, COMFORTED_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiWho);
	if (((psStep != NULL) && (psStep->uiAct == TA_Go)) || !mpcWorld->GetSteps()->BreakIn(mpcWorld, uiThem, &sWant) || !mpcWorld->GetSteps()->Begin(mpcWorld, uiThem, &sWant))
	{
		return false;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if (masSorrows.Get(ui)->uiWho == uiThem)
		{
			masSorrows.Get(ui)->uiHeld = (uint8)(mpcWorld->GetDay() + 1);
		}
	}
	Ease(uiThem, HOLD_EASES);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of their own larder, as long as there's enough left for those they live with.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::FetchMeal(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint32		uiNext;
	uint8		uiMeals;

	psHousehold = mpcWorld->GetHouseholdOf(uiWho);
	if ((psHousehold->uiLarder == ITEM_NONE) || (mpcWorld->CountHeld(psHousehold->uiLarder, PIT_Food) <= MEALS_BROUGHT))
	{
		return false;
	}
	uiMeals = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiLarder); (uiItem != ITEM_NONE) && (uiMeals < MEALS_BROUGHT); uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		if (mpcWorld->GetItems()->GetKind(uiItem) == PIT_Food)
		{
			mpcWorld->GetItems()->Remove(uiItem);
			uiMeals++;
		}
	}
	return mpcWorld->GetItems()->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::GiveMeal(uint16 uiWho)
{
	uint32	uiBag;
	uint16	uiThem;
	uint8	uiMeals;
	size	ui;

	uiThem = mpcWorld->GetThem(uiWho);
	uiBag = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Bag);
	if ((uiThem == BEHAVIOUR_NONE) || !mpcWorld->HasHome(uiThem) || (uiBag == ITEM_NONE))
	{
		return false;
	}
	uiMeals = mpcWorld->GetItems()->GetState(uiBag);
	mpcWorld->GetItems()->Remove(uiBag);
	for (; (uiMeals > 0) && (mpcWorld->GetHouseholdOf(uiThem)->uiLarder != ITEM_NONE) && (mpcWorld->GetItems()->AddHeld(PIT_Food, FOOD_COOKED, mpcWorld->GetHouseholdOf(uiThem)->uiLarder) != ITEM_NONE); uiMeals--)
	{
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		if (masSorrows.Get(ui)->uiWho == uiThem)
		{
			masSorrows.Get(ui)->uiFed = (uint8)(mpcWorld->GetDay() + 1);
		}
	}
	mpcWorld->GetTies()->Change(uiThem, uiWho, MEAL_PLEASES, PTR_Favour, mpcWorld->GetDay());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever somebody's closest to of those who are near them, awake and in the middle of nothing: their partner if that's one of them.  Never
// uiFor, who they're sad about.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonGrief::FindHolder(uint16 uiWho, uint16 uiFor)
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
		psTie = mpcWorld->GetTies()->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiWho == uiFor) || (mpcWorld->GetCreature(psTie->uiWho)->uiLife != CLF_Well) || (mpcWorld->GetCreature(psTie->uiWho)->uiAge < CAG_Child) || mpcWorld->IsAsleep(psTie->uiWho) || (mpcWorld->GetDistance(psTie->uiWho, mpcWorld->GetPlace(psTie->uiWho), mpcWorld->GetPlace(uiWho)) > HOLD_FAR))
		{
			continue;
		}
		psWant = &mpcWorld->GetSteps()->Get(psTie->uiWho)->sWant;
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
void CPersonGrief::PassHolding(void)
{
	SSorrow*	psSorrow;
	SWant		sWant;
	uint16		uiHolder;
	size		ui;

	if (mpcWorld->GetMinuteOfDay() % HOLD_EACH != 0)
	{
		return;
	}
	for (ui = 0; ui < masSorrows.NumElements(); ui++)
	{
		psSorrow = masSorrows.Get(ui);
		if (((psSorrow->uiKind > SO_Family) && (psSorrow->uiKind != SO_Left) && (psSorrow->uiKind != SO_ParentsParted)) || ((int16)(mpcWorld->GetDay() - psSorrow->uiBegan) >= HOLD_DAYS) || (psSorrow->uiHeld == (uint8)(mpcWorld->GetDay() + 1)) || (mpcWorld->GetCreature(psSorrow->uiWho)->uiLife != CLF_Well) || mpcWorld->IsAsleep(psSorrow->uiWho))
		{
			continue;
		}
		uiHolder = FindHolder(psSorrow->uiWho, psSorrow->uiFor);
		sWant.Init(PTA_Hold, HOLD_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, psSorrow->uiWho);
		if ((uiHolder != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(uiHolder)->sWant.uiTask != PTA_Hold) && (mpcWorld->GetSteps()->Get(uiHolder)->sWant.uiTask != PTA_BeComforted) && mpcWorld->GetSteps()->BreakIn(mpcWorld, uiHolder, &sWant))
		{
			mpcWorld->GetSteps()->Begin(mpcWorld, uiHolder, &sWant);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two whose child has died may come to blame each other for it, and part.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::StrainCouple(const SSorrow* psSorrow)
{
	uint16	uiPartner;

	if ((psSorrow->uiKind != SO_Child) || ((int16)(mpcWorld->GetDay() - psSorrow->uiBegan) != STRAIN_DAY))
	{
		return;
	}
	uiPartner = mpcWorld->GetCouples()->GetPartner(psSorrow->uiWho);
	if ((uiPartner != BEHAVIOUR_NONE) && (psSorrow->uiWho < uiPartner) && (mpcWorld->Random(1, STRAIN_ONE_IN) == 1))
	{
		mpcWorld->GetTies()->Change(psSorrow->uiWho, uiPartner, STRAIN_COSTS, CTR_Quarrel, mpcWorld->GetDay());
		mpcWorld->GetTies()->Change(uiPartner, psSorrow->uiWho, STRAIN_COSTS, CTR_Quarrel, mpcWorld->GetDay());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A day more has passed.  What's faded altogether is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CPersonGrief::Pass(void)
{
	SSorrow*	psSorrow;
	uint8		uiFades;
	size		ui;

	PassHolding();
	if (mpcWorld->GetMinuteOfDay() != SORROWS_MINUTE)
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
uint32 CPersonGrief::FindKeepsake(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiBest;

	if ((mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetHouseholdOf(uiWho)->uiThings == ITEM_NONE))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiWho) && ((uiBest == ITEM_NONE) || (mpcWorld->GetBelongings()->GetWorth(uiItem) > mpcWorld->GetBelongings()->GetWorth(uiBest))))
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
void CPersonGrief::Keep(uint32 uiItem, uint16 uiWho)
{
	SKeepsake	sKeepsake;

	if ((uiItem == ITEM_NONE) || (uiWho == BEHAVIOUR_NONE) || !mpcWorld->GetItems()->IsItem(uiItem) || (mpcWorld->GetItems()->GetOwner(uiItem) != uiWho))
	{
		return;
	}
	sKeepsake.uiItem = uiItem;
	sKeepsake.uiWho = uiWho;
	sKeepsake.uiThing = mpcWorld->GetItems()->GetState(uiItem);
	masKeepsakes.Add(&sKeepsake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::IsStillKept(const SKeepsake* psKeepsake)
{
	return mpcWorld->GetItems()->IsItem(psKeepsake->uiItem) && (mpcWorld->GetItems()->GetKind(psKeepsake->uiItem) == PIT_Valuable) && (mpcWorld->GetItems()->GetState(psKeepsake->uiItem) == psKeepsake->uiThing) && (mpcWorld->GetItems()->GetOwner(psKeepsake->uiItem) == psKeepsake->uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonGrief::IsKeepsake(uint32 uiItem)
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
