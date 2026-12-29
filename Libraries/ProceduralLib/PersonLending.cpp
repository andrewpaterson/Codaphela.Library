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


#define YEAR_DAYS			336		//From one birthday to the next.
#define GIFT_DAYS			6		//Before it that they'd buy something for whoever has it.
#define GIFT_LATE			14		//After it that they keep it themselves.
#define GIFT_LIKED			55		//What somebody who isn't their partner has to be to them.
#define GIFT_PLEASES		12
#define GIFT_PLEASED		4
#define BORROW_DAYS			40		//One day in so many somebody would borrow something.
#define BORROW_FAR			60		//Minutes from where they are.
#define BORROW_FOR			7		//Days.
#define LEND_LIKED			35		//What they have to be to whoever lends it.
#define LEND_MOST			400		//Nobody lends what's worth more.
#define GIVES_BACK_1_IN		3		//Of those who are neither honest nor crooked, on a day.
#define GIVES_BACK_LATE		7		//Days after which it isn't coming back.
#define GIVES_BACK_PLEASES	3
#define KEPT_COSTS			-30		//To whoever lent it,
#define KEPT_SHAME			-10		//and to whoever has it.
#define LENDING_MINUTE		(12 * 60)
#define BORROW_STRENGTH		32
#define TAKE_STRENGTH		60		//It has a day.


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
size CPersonWorld::NumLent(void) const { return masLent.NumElements(); }
SLentThing* CPersonWorld::GetLent(size uiLent) { return masLent.Get(uiLent); }


//////////////////////////////////////////////////////////////////////////
//
// NULL for what's neither lent nor a present.
//
//////////////////////////////////////////////////////////////////////////
SLentThing* CPersonWorld::FindLent(uint32 uiItem)
{
	size	ui;

	for (ui = 0; ui < masLent.NumElements(); ui++)
	{
		if (masLent.Get(ui)->uiItem == uiItem)
		{
			return masLent.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they have something that was lent to them, or a present for somebody, whether or not they've given it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasLent(uint16 uiWho, bool bGift)
{
	size	ui;

	for (ui = 0; ui < masLent.NumElements(); ui++)
	{
		if ((masLent.Get(ui)->uiFrom == uiWho) && ((masLent.Get(ui)->uiKind != LEN_Lent) == bGift))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that somebody has for whoever owns it.  A whole home's thing is one of its people's until it's there again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddLent(uint32 uiItem, uint16 uiFrom, uint16 uiOwner, uint16 uiDay, ELending eKind)
{
	SLentThing	sLent;

	mpItems->SetOwner(uiItem, uiOwner);
	memset(&sLent, 0, sizeof(SLentThing));
	sLent.uiItem = uiItem;
	sLent.uiFrom = uiFrom;
	sLent.uiDay = uiDay;
	sLent.uiKind = (uint16)eKind;
	masLent.Add(&sLent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasHome(uint16 uiWho) { return (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (GetHouseholdOf(uiWho)->uiDwelling != BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Their partner or somebody they're fond of who has a birthday before long, if there's anything that they'd like and it isn't too dear.
// BEHAVIOUR_NONE for nobody, or if they've seen to it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindGiftFor(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint64			uiHas;
	uint8			uiTie;
	uint8			uiThing;
	int32			iMost;

	iMost = GetToSpend(GetPerson(uiWho)->uiHousehold, true);
	if ((iMost <= 0) || HasLent(uiWho, true))
	{
		return BEHAVIOUR_NONE;
	}
	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpTies->Get(uiWho, uiTie);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || ((psTie->uiKind != CTI_Partner) && (psTie->iFeeling < GIFT_LIKED)) || (GetDaysToBirthday(psTie->uiWho) > GIFT_DAYS) || !HasHome(psTie->uiWho))
		{
			continue;
		}
		uiHas = GetThingsOf(GetPerson(psTie->uiWho)->uiHousehold, ITEM_NO_OWNER) | GetThingsOf(GetPerson(psTie->uiWho)->uiHousehold, psTie->uiWho);
		for (uiThing = 0; uiThing < VALUABLES_MOST; uiThing++)
		{
			if (IsThingWanted(psTie->uiWho, uiThing, uiHas, iMost))
			{
				return psTie->uiWho;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The honest do on the day, the crooked don't, and the others some time.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WouldGiveBack(SLentThing* psLent)
{
	EScaleSide	eHonest;

	if ((int16)(muiDay - psLent->uiDay) < 0)
	{
		return false;
	}
	eHonest = GetScaleSide(GetPerson(psLent->uiFrom)->uiScales, PSC_Honest);
	return (eHonest == SS_First) || ((eHonest != SS_Second) && (HashMix32(psLent->uiItem ^ ((uint32)muiDay << 16)) % GIVES_BACK_1_IN == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// What they have at home that it's time to take to whoever owns it, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SLentThing* CPersonWorld::FindToTake(uint16 uiWho)
{
	SLentThing*	psLent;
	uint16		uiOwner;
	size		ui;

	for (ui = 0; ui < masLent.NumElements(); ui++)
	{
		psLent = masLent.Get(ui);
		if ((psLent->uiFrom != uiWho) || !IsStillLent(psLent) || (mpItems->GetWhere(psLent->uiItem) != IW_Held) || (mpItems->GetWhose(psLent->uiItem) != GetHouseholdOf(uiWho)->uiThings))
		{
			continue;
		}
		uiOwner = mpItems->GetOwner(psLent->uiItem);
		if (HasHome(uiOwner) && (GetPerson(uiOwner)->uiHousehold != GetPerson(uiWho)->uiHousehold) &&
			(((psLent->uiKind == LEN_Gift) && ((int16)(muiDay - psLent->uiDay) >= 0)) || ((psLent->uiKind == LEN_Lent) && WouldGiveBack(psLent))))
		{
			return psLent;
		}
	}
	return NULL;
}


bool CPersonWorld::IsStillLent(SLentThing* psLent) { return mpItems->IsItem(psLent->uiItem) && (mpItems->GetKind(psLent->uiItem) == PIT_Valuable) && (mpItems->GetOwner(psLent->uiItem) != ITEM_NO_OWNER); }


//////////////////////////////////////////////////////////////////////////
//
// Something of a friend's who's in, which they'd like and can't pay for.  ITEM_NONE if there isn't any.  uiOf is whose it has to be, or
// BEHAVIOUR_NONE for anybody's, and in puiOf is whose it is.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindToBorrow(uint16 uiWho, uint16 uiOf, uint16* puiOf)
{
	SCreatureTie*	psTie;
	SThingTerms		sTerms;
	uint64			uiHas;
	uint32			uiItem;
	uint16			uiHousehold;
	uint8			uiTie;
	int32			iMost;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiHas = GetThings(uiHousehold);
	iMost = GetToSpend(uiHousehold, false);
	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpTies->Get(uiWho, uiTie);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || ((uiOf != BEHAVIOUR_NONE) && (psTie->uiWho != uiOf)) || !HasHome(psTie->uiWho) || (GetPerson(psTie->uiWho)->uiHousehold == uiHousehold) ||
			(mpTies->GetFeeling(psTie->uiWho, uiWho) < LEND_LIKED) || !IsHome(psTie->uiWho) || IsAsleep(psTie->uiWho) || (GetDistance(uiWho, GetPlace(uiWho), GetPlace(psTie->uiWho)) > BORROW_FAR))
		{
			continue;
		}
		for (uiItem = mpItems->GetFirstHeld(GetHouseholdOf(psTie->uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
		{
			if (((mpItems->GetOwner(uiItem) == ITEM_NO_OWNER) || (mpItems->GetOwner(uiItem) == psTie->uiWho)) && GetThingTerms(mpItems->GetState(uiItem), &sTerms) && (sTerms.uiWorth <= LEND_MOST) && ((int32)sTerms.uiWorth > iMost) &&
				IsThingWanted(uiWho, mpItems->GetState(uiItem), uiHas, LEND_MOST) && (FindLent(uiItem) == NULL) && !IsBroken(uiItem) && !IsKeepsake(uiItem) && (GetWeaponKind(uiItem) == WE_None))
			{
				*puiOf = psTie->uiWho;
				return uiItem;
			}
		}
	}
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Taking a present or what was lent to them to whoever owns it, or asking a friend for the loan of something.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindLending(uint16 uiWho, SWant* psWant)
{
	SLentThing*	psLent;
	SWant		sWant;
	uint16		uiOf;

	if (!IsFreeToGo(uiWho) || !HasHome(uiWho))
	{
		return;
	}
	psLent = masLent.IsEmpty() ? NULL : FindToTake(uiWho);
	if (psLent != NULL)
	{
		sWant.Init(PTA_TakeThing, TAKE_STRENGTH, ITEM_NONE, BL_Duty, (uint8)((psLent->uiKind == LEN_Gift) ? PDU_Gift : PDU_Lent), mpItems->GetOwner(psLent->uiItem));
		KeepStronger(psWant, &sWant);
	}
	else if ((HashMix32(((uint32)muiDay << 16) + uiWho) % BORROW_DAYS == 0) && !HasLent(uiWho, false) && (FindToBorrow(uiWho, BEHAVIOUR_NONE, &uiOf) != ITEM_NONE))
	{
		sWant.Init(PTA_BorrowThing, BORROW_STRENGTH, ITEM_NONE, BL_Duty, PDU_Borrow, uiOf);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoLending(uint16 uiWho, const STaskStep* psStep)
{
	switch (psStep->uiAct)
	{
	case PAC_FetchTheirs:
		return FetchTheirs(uiWho);
	case PAC_GiveThing:
		return GiveThing(uiWho);
	case PAC_BorrowThing:
		return BorrowThing(uiWho);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FetchTheirs(uint16 uiWho)
{
	SLentThing*	psLent;

	psLent = FindToTake(uiWho);
	if ((psLent == NULL) || (mpItems->GetOwner(psLent->uiItem) != GetThem(uiWho)) || !mpItems->PickUp(psLent->uiItem, uiWho))
	{
		return false;
	}
	ThingsChanged(GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in takes it, or it's left there for them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::GiveThing(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiThem;

	uiThem = GetThem(uiWho);
	uiItem = mpItems->FindCarried(uiWho, PIT_Valuable);
	if ((uiThem == BEHAVIOUR_NONE) || !HasHome(uiThem) || (uiItem == ITEM_NONE) || (mpItems->GetOwner(uiItem) != uiThem) || !mpItems->PutIn(uiItem, GetHouseholdOf(uiThem)->uiThings))
	{
		return false;
	}
	SettleLent(uiItem);
	ThingsChanged(GetPerson(uiThem)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BorrowThing(uint16 uiWho)
{
	uint32	uiItem;
	uint16	uiOf;

	if (GetThem(uiWho) == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiItem = FindToBorrow(uiWho, GetThem(uiWho), &uiOf);
	if ((uiItem == ITEM_NONE) || !mpItems->PickUp(uiItem, uiWho))
	{
		return false;
	}
	AddLent(uiItem, uiWho, uiOf, (uint16)(muiDay + BORROW_FOR), LEN_Lent);
	ThingsChanged(GetPerson(uiOf)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's at its owner's home, so it's theirs or that home's as any other.  Whoever was given it is pleased, and it's remembered until the day's
// over that they were.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SettleLent(uint32 uiItem)
{
	SThingTerms	sTerms;
	SLentThing*	psLent;
	uint16		uiOwner;
	bool		bGift;

	psLent = FindLent(uiItem);
	uiOwner = mpItems->GetOwner(uiItem);
	if ((psLent == NULL) || (psLent->uiKind == LEN_Given) || (uiOwner == ITEM_NO_OWNER))
	{
		return;
	}
	bGift = (psLent->uiKind == LEN_Gift);
	mpTies->Change(uiOwner, psLent->uiFrom, bGift ? GIFT_PLEASES : GIVES_BACK_PLEASES, bGift ? PTR_Gift : PTR_Favour, muiDay);
	mpTies->Change(psLent->uiFrom, uiOwner, bGift ? GIFT_PLEASED : GIVES_BACK_PLEASES, bGift ? PTR_Gift : PTR_Favour, muiDay);
	if (GetThingTerms(mpItems->GetState(uiItem), &sTerms) && !sTerms.bOwn)
	{
		mpItems->SetOwner(uiItem, ITEM_NO_OWNER);
	}
	psLent->uiKind = LEN_Given;
	if (!bGift)
	{
		masLent.RemoveAt((size)(psLent - masLent.GetData()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day.  What isn't given back in a week more isn't going to be, and whoever lent it won't forget that.  A present that was never
// given is for whoever bought it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassLending(void)
{
	SThingTerms	sTerms;
	SLentThing*	psLent;
	uint16		uiOwner;
	int16		iLate;
	size		ui;

	if (muiMinute != LENDING_MINUTE)
	{
		return;
	}
	for (ui = masLent.NumElements(); ui > 0; ui--)
	{
		psLent = masLent.Get(ui - 1);
		iLate = (int16)(muiDay - psLent->uiDay);
		if (psLent->uiKind == LEN_Given)
		{
			if (iLate > 0)
			{
				masLent.RemoveAt(ui - 1);
			}
			continue;
		}
		if (!IsStillLent(psLent))
		{
			masLent.RemoveAt(ui - 1);
			continue;
		}
		uiOwner = mpItems->GetOwner(psLent->uiItem);
		if ((GetPerson(uiOwner)->uiHousehold == GetPerson(psLent->uiFrom)->uiHousehold) && (mpItems->GetWhere(psLent->uiItem) == IW_Held))
		{
			if ((psLent->uiKind == LEN_Lent) || (iLate >= 0))
			{
				SettleLent(psLent->uiItem);		//They live together.
			}
		}
		else if ((psLent->uiKind == LEN_Gift) && (iLate >= GIFT_LATE))
		{
			mpItems->SetOwner(psLent->uiItem, (GetThingTerms(mpItems->GetState(psLent->uiItem), &sTerms) && sTerms.bOwn) ? psLent->uiFrom : (uint16)ITEM_NO_OWNER);
			masLent.RemoveAt(ui - 1);
		}
		else if ((psLent->uiKind == LEN_Lent) && (iLate >= GIVES_BACK_LATE))
		{
			Resent(uiOwner, psLent->uiFrom, KEPT_COSTS, PTR_Kept);
			Resent(psLent->uiFrom, uiOwner, KEPT_SHAME, PTR_Kept);
			masLent.RemoveAt(ui - 1);
		}
	}
}
