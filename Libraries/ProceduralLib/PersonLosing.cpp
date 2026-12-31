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


#define LOSE_MINUTES		288000	//Of one person's life, from one time that they'd lose something if they're out to the next: 200 days.
#define FIND_EACH			5		//Minutes from one look at who's by a thing that lies about to the next.
#define LIES_DAYS			4		//Until it's swept up,
#define KEPT_DAYS			28		//or until the police don't keep it any longer.
#define FIND_STRENGTH		165		//They've seen it, and are there.
#define FETCH_STRENGTH		34		//Of going to the police for what they lost.
#define THROW_OUT_STRENGTH	27
#define THROW_OUT_DAYS		3		//One home in so many looks through what it has on any day.


//////////////////////////////////////////////////////////////////////////
//
// Where something that they lose just then would lie.  False if they couldn't there, or not so that it could be picked up.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindWhereLost(uint16 uiWho, SPlace* psDest)
{
	*psDest = GetPlace(uiWho);
	return !IsHome(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, by something that lies about, and would take it (WouldTake).  Here nobody sees anything.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindPasser(uint32) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// The holder of what's been handed in at the police station that they'd go to.  Here there are none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindLostProperty(uint16) { return ITEM_NONE; }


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
size CPersonWorld::NumLost(void) const { return masLost.NumElements(); }
SLostThing* CPersonWorld::GetLost(size uiLost) { return masLost.Get(uiLost); }


//////////////////////////////////////////////////////////////////////////
//
// How somebody comes to have a thing, or nobody.  It's worked out from where it is and whose, and isn't written down.
//
//////////////////////////////////////////////////////////////////////////
EThingHeld CPersonWorld::GetHeldHow(uint32 uiItem)
{
	uint16	uiOwner;
	uint32	uiWhose;

	uiOwner = mpItems->GetOwner(uiItem);
	if (mpItems->GetWhere(uiItem) == IW_Lying)
	{
		return (uiOwner == ITEM_NO_OWNER) ? THD_Nobodys : THD_Lost;
	}
	uiWhose = mpItems->GetWhose(uiItem);
	if (FindStolen(uiItem) != NULL)
	{
		return THD_Stolen;
	}
	if (mpItems->GetWhere(uiItem) == IW_Carried)
	{
		return ((uiOwner == ITEM_NO_OWNER) || (GetPerson(uiOwner)->uiHousehold == GetPerson((uint16)uiWhose)->uiHousehold)) ? THD_Owned : ((GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	}
	switch (mpItems->GetHolder(uiWhose)->uiKind)
	{
	case HOLDER_LOST:
		return THD_HandedIn;
	case HOLDER_PLEDGED:
		return THD_Pawned;
	case HOLDER_THINGS:
		return ((uiOwner == ITEM_NO_OWNER) || (GetHouseholdOf(uiOwner)->uiThings == uiWhose)) ? THD_Owned : ((GetLending()->Find(uiItem) != NULL) ? THD_Lent : THD_Anothers);
	default:
		return THD_Owned;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something that lies about from now on, or that the police have.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddLost(uint32 uiItem)
{
	SLostThing	sLost;

	sLost.uiItem = uiItem;
	sLost.uiDay = muiDay;
	sLost.uiFinder = BEHAVIOUR_NONE;
	masLost.Add(&sLost);
}


//////////////////////////////////////////////////////////////////////////
//
// Something small of theirs, where they are.  It's still theirs.  False if they've nothing like that, or couldn't lose it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::LoseThing(uint16 uiWho)
{
	SThingTerms	sTerms;
	SPlace		sPlace;
	uint32		uiItem;
	uint16		uiHousehold;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if ((uiHousehold == BEHAVIOUR_NONE) || !FindWhereLost(uiWho, &sPlace))
	{
		return false;
	}
	for (uiItem = mpItems->GetFirstHeld(mpHouseholds->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if ((mpItems->GetOwner(uiItem) == uiWho) && GetThingTerms(mpItems->GetState(uiItem), &sTerms) && (sTerms.uiSize == TZ_Pocket) && mpItems->PutDown(uiItem, sPlace))
		{
			AddLost(uiItem);
			ThingsChanged(uiHousehold);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then somebody who's out loses something.  Who does goes by the minute and not by Random, so that nothing else hangs on it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassLosing(void)
{
	uint32	uiWho;

	uiWho = HashMix32((uint32)muiDay * MINUTES_IN_DAY + muiMinute + NumWhos()) % LOSE_MINUTES;
	if ((uiWho < NumWhos()) && (GetCreature((uint16)uiWho)->uiAge >= CAG_Teen) && !IsAsleep((uint16)uiWho) && !IsAtPost((uint16)uiWho))
	{
		LoseThing((uint16)uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it still lies there, or the police have it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsStillLost(SLostThing* psLost)
{
	if (!mpItems->IsItem(psLost->uiItem) || (mpItems->GetKind(psLost->uiItem) != PIT_Valuable))
	{
		return false;
	}
	return (mpItems->GetWhere(psLost->uiItem) == IW_Lying) || IsHandedIn(psLost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsHandedIn(SLostThing* psLost)
{
	return (mpItems->GetWhere(psLost->uiItem) == IW_Held) && (mpItems->GetHolder(mpItems->GetWhose(psLost->uiItem))->uiKind == HOLDER_LOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's by something that lies about may see it.  If they've something better to do then it's for whoever comes by next.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassLost(void)
{
	SLostThing*	psLost;
	size		ui;
	bool		bIn;

	for (ui = masLost.NumElements(); ui > 0; ui--)
	{
		psLost = masLost.Get(ui - 1);
		if (!IsStillLost(psLost))
		{
			masLost.RemoveAt(ui - 1);
			continue;
		}
		bIn = IsHandedIn(psLost);
		if ((uint16)(muiDay - psLost->uiDay) >= (bIn ? KEPT_DAYS : LIES_DAYS))
		{
			mpItems->Remove(psLost->uiItem);
			masLost.RemoveAt(ui - 1);
			continue;
		}
		if ((psLost->uiFinder != BEHAVIOUR_NONE) && !IsFindTask(mpSteps->Get(psLost->uiFinder)->sWant.uiTask))
		{
			psLost->uiFinder = BEHAVIOUR_NONE;
		}
		if (!bIn && (psLost->uiFinder == BEHAVIOUR_NONE) && ((ui + muiMinute) % FIND_EACH == 0))
		{
			psLost->uiFinder = FindPasser(psLost->uiItem);
			if (psLost->uiFinder != BEHAVIOUR_NONE)
			{
				Decide(psLost->uiFinder);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they've seen lying, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SLostThing* CPersonWorld::FindSeen(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masLost.NumElements(); ui++)
	{
		if (masLost.Get(ui)->uiFinder == uiWho)
		{
			return masLost.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Of theirs, what the police have, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SLostThing* CPersonWorld::FindHandedIn(uint16 uiWho)
{
	SLostThing*	psLost;
	size		ui;

	for (ui = 0; ui < masLost.NumElements(); ui++)
	{
		psLost = masLost.Get(ui);
		if (IsStillLost(psLost) && (mpItems->GetOwner(psLost->uiItem) == uiWho) && IsHandedIn(psLost))
		{
			return psLost;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody lost is picked up by anybody, and what's nobody's by those who haven't one.  A child leaves it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WouldTake(uint16 uiWho, uint32 uiItem)
{
	SThingTerms	sTerms;
	uint64		uiHas;
	uint16		uiHousehold;
	uint8		uiThing;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiThing = mpItems->GetState(uiItem);
	if ((uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiAge < CAG_Teen) || IsAsleep(uiWho) || !GetThingTerms(uiThing, &sTerms) || (sTerms.uiSize > TZ_Armful))
	{
		return false;
	}
	if (mpItems->GetOwner(uiItem) != ITEM_NO_OWNER)
	{
		return true;
	}
	uiHas = GetThingsOf(uiHousehold, ITEM_NO_OWNER) | GetThingsOf(uiHousehold, uiWho);
	return (uiHas & ((uint64)1 << uiThing)) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The honest do, the crooked don't, and of the others every second one.  Nobody hands in what's their own, or nobody's.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WouldHandIn(uint16 uiWho, uint32 uiItem)
{
	EScaleSide	eHonest;
	uint16		uiOwner;

	uiOwner = mpItems->GetOwner(uiItem);
	if ((uiOwner == ITEM_NO_OWNER) || (GetPerson(uiOwner)->uiHousehold == GetPerson(uiWho)->uiHousehold) || (FindLostProperty(uiWho) == ITEM_NONE))
	{
		return false;
	}
	eHonest = GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest);
	return (eHonest == SS_First) || ((eHonest != SS_Second) && ((HashMix32(uiWho) & 1) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// What they've seen lying, what they lost and the police have, and what they've no use for any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindLosing(uint16 uiWho, SWant* psWant)
{
	SLostThing*	psLost;
	SWant		sWant;

	psLost = masLost.IsEmpty() ? NULL : FindSeen(uiWho);
	if (psLost != NULL)
	{
		sWant.Init((uint16)(WouldHandIn(uiWho, psLost->uiItem) ? PTA_HandIn : PTA_TakeFind), FIND_STRENGTH, ITEM_NONE, BL_Duty, PDU_Found, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
		return;
	}
	if (!IsFreeToGo(uiWho))
	{
		return;
	}
	if (!masLost.IsEmpty() && (FindHandedIn(uiWho) != NULL))
	{
		sWant.Init(PTA_FetchLost, FETCH_STRENGTH, ITEM_NONE, BL_Duty, PDU_Lost, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
		return;
	}
	if ((GetHouseholdOf(uiWho)->uiFirst == uiWho) && ((uint16)(muiDay + GetPerson(uiWho)->uiHousehold) % THROW_OUT_DAYS == 0) && (FindToThrowOut(uiWho) != ITEM_NONE))
	{
		sWant.Init(PTA_ThrowOut, THROW_OUT_STRENGTH, ITEM_NONE, BL_Duty, PDU_Useless, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the whole home's things that can be carried, one that they've another of.  ITEM_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindToThrowOut(uint16 uiWho)
{
	SThingTerms	sTerms;
	uint64		uiSeen;
	uint64		uiBit;
	uint32		uiItem;

	uiSeen = 0;
	for (uiItem = mpItems->GetFirstHeld(GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if (mpItems->GetOwner(uiItem) != ITEM_NO_OWNER)
		{
			continue;
		}
		uiBit = (uint64)1 << mpItems->GetState(uiItem);
		if (((uiSeen & uiBit) != 0) && GetThingTerms(mpItems->GetState(uiItem), &sTerms) && (sTerms.uiSize <= TZ_Armful))
		{
			return uiItem;
		}
		uiSeen |= uiBit;
	}
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoLosing(uint16 uiWho, const STaskStep* psStep)
{
	switch (psStep->uiAct)
	{
	case PAC_TakeFind:
		return TakeFind(uiWho);
	case PAC_HandIn:
		return HandIn(uiWho);
	case PAC_FetchLost:
		return FetchLost(uiWho);
	case PAC_FetchOut:
		return FetchOut(uiWho);
	case PAC_ThrowOut:
		return ThrowOut(uiWho);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What nobody owned is theirs from then on, or their home's.  What somebody did is still that one's.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::TakeFind(uint16 uiWho)
{
	SThingTerms	sTerms;
	SLostThing*	psLost;
	uint32		uiItem;

	psLost = FindSeen(uiWho);
	if ((psLost == NULL) || !IsStillLost(psLost) || IsHandedIn(psLost) || !GetThingTerms(mpItems->GetState(psLost->uiItem), &sTerms))
	{
		return false;
	}
	uiItem = psLost->uiItem;
	if (!mpItems->PickUp(uiItem, uiWho))
	{
		return false;
	}
	if ((mpItems->GetOwner(uiItem) == ITEM_NO_OWNER) && sTerms.bOwn)
	{
		mpItems->SetOwner(uiItem, uiWho);
	}
	masLost.RemoveAt((size)(psLost - masLost.GetData()));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HandIn(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiHolder;

	uiItem = mpItems->FindCarried(uiWho, PIT_Valuable);
	uiHolder = FindLostProperty(uiWho);
	if ((uiItem == ITEM_NONE) || (uiHolder == ITEM_NONE) || !mpItems->PutIn(uiItem, uiHolder))
	{
		return false;
	}
	AddLost(uiItem);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever it was handed in, as one station sends it on to another.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FetchLost(uint16 uiWho)
{
	SLostThing*	psLost;

	psLost = FindHandedIn(uiWho);
	if ((psLost == NULL) || !mpItems->PickUp(psLost->uiItem, uiWho))
	{
		return false;
	}
	masLost.RemoveAt((size)(psLost - masLost.GetData()));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FetchOut(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = FindToThrowOut(uiWho);
	if ((uiItem == ITEM_NONE) || !mpItems->PickUp(uiItem, uiWho))
	{
		return false;
	}
	ThingsChanged(GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the bins, for anybody who wants it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::ThrowOut(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = mpItems->FindCarried(uiWho, PIT_Valuable);
	if ((uiItem == ITEM_NONE) || !mpItems->PutDown(uiItem, GetPlace(uiWho)))
	{
		return false;
	}
	mpItems->SetOwner(uiItem, ITEM_NO_OWNER);
	AddLost(uiItem);
	return true;
}
