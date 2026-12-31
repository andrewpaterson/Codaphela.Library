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
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masLost.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::Kill(void)
{
	masLost.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::Write(CFileWriter* pcFile) { return masLost.Write(pcFile); }
bool CPersonLosing::Read(CFileReader* pcFile) { return masLost.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Where something that they lose just then would lie.  False if they couldn't there, or not so that it could be picked up.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::FindWhereLost(uint16 uiWho, SPlace* psDest)
{
	*psDest = mpcWorld->GetPlace(uiWho);
	return !mpcWorld->IsHome(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, by something that lies about, and would take it (WouldTake).  Here nobody sees anything.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonLosing::FindPasser(uint32) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// The holder of what's been handed in at the police station that they'd go to.  Here there are none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonLosing::FindLostProperty(uint16) { return ITEM_NONE; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonLosing::Num(void) const { return masLost.NumElements(); }
SLostThing* CPersonLosing::Get(size uiLost) { return masLost.Get(uiLost); }


//////////////////////////////////////////////////////////////////////////
//
// Something that lies about from now on, or that the police have.
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::Add(uint32 uiItem)
{
	SLostThing	sLost;

	sLost.uiItem = uiItem;
	sLost.uiDay = mpcWorld->GetDay();
	sLost.uiFinder = BEHAVIOUR_NONE;
	masLost.Add(&sLost);
}


//////////////////////////////////////////////////////////////////////////
//
// Something small of theirs, where they are.  It's still theirs.  False if they've nothing like that, or couldn't lose it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::Lose(uint16 uiWho)
{
	SThingTerms	sTerms;
	SPlace		sPlace;
	uint32		uiItem;
	uint16		uiHousehold;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	if ((uiHousehold == BEHAVIOUR_NONE) || !FindWhereLost(uiWho, &sPlace))
	{
		return false;
	}
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiWho) && mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && (sTerms.uiSize == TZ_Pocket) && mpcWorld->GetItems()->PutDown(uiItem, sPlace))
		{
			Add(uiItem);
			mpcWorld->GetBelongings()->Changed(uiHousehold);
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
void CPersonLosing::PassLosing(void)
{
	uint32	uiWho;

	uiWho = HashMix32((uint32)mpcWorld->GetDay() * MINUTES_IN_DAY + mpcWorld->GetMinuteOfDay() + mpcWorld->NumWhos()) % LOSE_MINUTES;
	if ((uiWho < mpcWorld->NumWhos()) && (mpcWorld->GetCreature((uint16)uiWho)->uiAge >= CAG_Teen) && !mpcWorld->IsAsleep((uint16)uiWho) && !mpcWorld->GetWork()->IsAtPost((uint16)uiWho))
	{
		Lose((uint16)uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it still lies there, or the police have it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::IsStillLost(SLostThing* psLost)
{
	if (!mpcWorld->GetItems()->IsItem(psLost->uiItem) || (mpcWorld->GetItems()->GetKind(psLost->uiItem) != PIT_Valuable))
	{
		return false;
	}
	return (mpcWorld->GetItems()->GetWhere(psLost->uiItem) == IW_Lying) || IsHandedIn(psLost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::IsHandedIn(SLostThing* psLost)
{
	return (mpcWorld->GetItems()->GetWhere(psLost->uiItem) == IW_Held) && (mpcWorld->GetItems()->GetHolder(mpcWorld->GetItems()->GetWhose(psLost->uiItem))->uiKind == HOLDER_LOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's by something that lies about may see it.  If they've something better to do then it's for whoever comes by next.
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::PassLost(void)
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
		if ((uint16)(mpcWorld->GetDay() - psLost->uiDay) >= (bIn ? KEPT_DAYS : LIES_DAYS))
		{
			mpcWorld->GetItems()->Remove(psLost->uiItem);
			masLost.RemoveAt(ui - 1);
			continue;
		}
		if ((psLost->uiFinder != BEHAVIOUR_NONE) && !IsFindTask(mpcWorld->GetSteps()->Get(psLost->uiFinder)->sWant.uiTask))
		{
			psLost->uiFinder = BEHAVIOUR_NONE;
		}
		if (!bIn && (psLost->uiFinder == BEHAVIOUR_NONE) && ((ui + mpcWorld->GetMinuteOfDay()) % FIND_EACH == 0))
		{
			psLost->uiFinder = FindPasser(psLost->uiItem);
			if (psLost->uiFinder != BEHAVIOUR_NONE)
			{
				mpcWorld->Decide(psLost->uiFinder);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they've seen lying, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SLostThing* CPersonLosing::FindSeen(uint16 uiWho)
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
SLostThing* CPersonLosing::FindHandedIn(uint16 uiWho)
{
	SLostThing*	psLost;
	size		ui;

	for (ui = 0; ui < masLost.NumElements(); ui++)
	{
		psLost = masLost.Get(ui);
		if (IsStillLost(psLost) && (mpcWorld->GetItems()->GetOwner(psLost->uiItem) == uiWho) && IsHandedIn(psLost))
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
bool CPersonLosing::WouldTake(uint16 uiWho, uint32 uiItem)
{
	SThingTerms	sTerms;
	uint64		uiHas;
	uint16		uiHousehold;
	uint8		uiThing;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	uiThing = mpcWorld->GetItems()->GetState(uiItem);
	if ((uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiWho)->uiAge < CAG_Teen) || mpcWorld->IsAsleep(uiWho) || !mpcWorld->GetBelongings()->GetTerms(uiThing, &sTerms) || (sTerms.uiSize > TZ_Armful))
	{
		return false;
	}
	if (mpcWorld->GetItems()->GetOwner(uiItem) != ITEM_NO_OWNER)
	{
		return true;
	}
	uiHas = mpcWorld->GetBelongings()->GetOf(uiHousehold, ITEM_NO_OWNER) | mpcWorld->GetBelongings()->GetOf(uiHousehold, uiWho);
	return (uiHas & ((uint64)1 << uiThing)) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The honest do, the crooked don't, and of the others every second one.  Nobody hands in what's their own, or nobody's.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::WouldHandIn(uint16 uiWho, uint32 uiItem)
{
	EScaleSide	eHonest;
	uint16		uiOwner;

	uiOwner = mpcWorld->GetItems()->GetOwner(uiItem);
	if ((uiOwner == ITEM_NO_OWNER) || (mpcWorld->GetPerson(uiOwner)->uiHousehold == mpcWorld->GetPerson(uiWho)->uiHousehold) || (FindLostProperty(uiWho) == ITEM_NONE))
	{
		return false;
	}
	eHonest = GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Honest);
	return (eHonest == SS_First) || ((eHonest != SS_Second) && ((HashMix32(uiWho) & 1) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// What they've seen lying, what they lost and the police have, and what they've no use for any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::FindWant(uint16 uiWho, SWant* psWant)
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
	if (!mpcWorld->IsFreeToGo(uiWho))
	{
		return;
	}
	if (!masLost.IsEmpty() && (FindHandedIn(uiWho) != NULL))
	{
		sWant.Init(PTA_FetchLost, FETCH_STRENGTH, ITEM_NONE, BL_Duty, PDU_Lost, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
		return;
	}
	if ((mpcWorld->GetHouseholdOf(uiWho)->uiFirst == uiWho) && ((uint16)(mpcWorld->GetDay() + mpcWorld->GetPerson(uiWho)->uiHousehold) % THROW_OUT_DAYS == 0) && (FindToThrowOut(uiWho) != ITEM_NONE))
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
uint32 CPersonLosing::FindToThrowOut(uint16 uiWho)
{
	SThingTerms	sTerms;
	uint64		uiSeen;
	uint64		uiBit;
	uint32		uiItem;

	uiSeen = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if (mpcWorld->GetItems()->GetOwner(uiItem) != ITEM_NO_OWNER)
		{
			continue;
		}
		uiBit = (uint64)1 << mpcWorld->GetItems()->GetState(uiItem);
		if (((uiSeen & uiBit) != 0) && mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && (sTerms.uiSize <= TZ_Armful))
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
bool CPersonLosing::Do(uint16 uiWho, const STaskStep* psStep)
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
bool CPersonLosing::TakeFind(uint16 uiWho)
{
	SThingTerms	sTerms;
	SLostThing*	psLost;
	uint32		uiItem;

	psLost = FindSeen(uiWho);
	if ((psLost == NULL) || !IsStillLost(psLost) || IsHandedIn(psLost) || !mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(psLost->uiItem), &sTerms))
	{
		return false;
	}
	uiItem = psLost->uiItem;
	if (!mpcWorld->GetItems()->PickUp(uiItem, uiWho))
	{
		return false;
	}
	if ((mpcWorld->GetItems()->GetOwner(uiItem) == ITEM_NO_OWNER) && sTerms.bOwn)
	{
		mpcWorld->GetItems()->SetOwner(uiItem, uiWho);
	}
	masLost.RemoveAt((size)(psLost - masLost.GetData()));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::HandIn(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiHolder;

	uiItem = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Valuable);
	uiHolder = FindLostProperty(uiWho);
	if ((uiItem == ITEM_NONE) || (uiHolder == ITEM_NONE) || !mpcWorld->GetItems()->PutIn(uiItem, uiHolder))
	{
		return false;
	}
	Add(uiItem);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever it was handed in, as one station sends it on to another.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::FetchLost(uint16 uiWho)
{
	SLostThing*	psLost;

	psLost = FindHandedIn(uiWho);
	if ((psLost == NULL) || !mpcWorld->GetItems()->PickUp(psLost->uiItem, uiWho))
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
bool CPersonLosing::FetchOut(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = FindToThrowOut(uiWho);
	if ((uiItem == ITEM_NONE) || !mpcWorld->GetItems()->PickUp(uiItem, uiWho))
	{
		return false;
	}
	mpcWorld->GetBelongings()->Changed(mpcWorld->GetPerson(uiWho)->uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the bins, for anybody who wants it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLosing::ThrowOut(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = mpcWorld->GetItems()->FindCarried(uiWho, PIT_Valuable);
	if ((uiItem == ITEM_NONE) || !mpcWorld->GetItems()->PutDown(uiItem, mpcWorld->GetPlace(uiWho)))
	{
		return false;
	}
	mpcWorld->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
	Add(uiItem);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They won't be coming for what they've seen any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonLosing::Forget(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masLost.NumElements(); ui++)
	{
		masLost.Get(ui)->uiFinder = (masLost.Get(ui)->uiFinder == uiWho) ? (uint16)BEHAVIOUR_NONE : masLost.Get(ui)->uiFinder;
	}
}
