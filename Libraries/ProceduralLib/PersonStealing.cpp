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
//////////////////////////////////////////////////////////////////////////
//
// What's taken from a shop without being paid for, and whose whatever was stolen still is.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define UNPAID_SEEN			45			//Of 100, how often whoever minds a shop sees it,
#define UNPAID_GUARDED		75			//and how often if that's a guard.
#define UNPAID_MEALS		2			//What's taken where there's only food.
#define UNPAID_WORTH_MOST	600			//What's worth more is kept where nobody gets at it.
#define UNPAID_AWAY			90			//Minutes until they're away with it.
#define RUN_AFTER_MOST		5			//Minutes that whoever minds a shop runs after somebody for.
#define RUN_AFTER_FAR		1			//The same: how near is near enough,
#define RUN_AFTER_CATCHES	45			//and of 100, how often they've got hold of them then.
#define LET_GO				50			//Of 100, how many of those they leave it at that with.
#define SELL_LEAST			1			//Days that somebody has something for before they sell it,
#define SELL_MOST			5			//and by when they've made up their mind to.
#define KEEPS				30			//Of 100 things, how many they'd sooner have themselves.
#define SOLD_FOR			3			//One in so many of what it's worth.
#define FORGOTTEN_DAYS		60			//Until nobody knows any more that something was stolen.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masStolen.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Kill(void)
{
	masStolen.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::Write(CFileWriter* pcFile) { return masStolen.Write(pcFile); }
bool CPersonStealing::Read(CFileReader* pcFile) { return masStolen.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonStealing::Num(void) const { return masStolen.NumElements(); }
SStolenThing* CPersonStealing::Get(size uiStolen) { return masStolen.Get(uiStolen); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if it wasn't.
//
//////////////////////////////////////////////////////////////////////////
SStolenThing* CPersonStealing::Find(uint32 uiItem)
{
	size	ui;

	for (ui = 0; ui < masStolen.NumElements(); ui++)
	{
		if (masStolen.Get(ui)->uiItem == uiItem)
		{
			return masStolen.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// From somebody, or from a shop.  Whoever has it, it's still theirs.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Add(uint32 uiItem, uint16 uiBy, uint16 uiFrom, uint16 uiShop)
{
	SStolenThing*	psStolen;
	SStolenThing	sStolen;

	psStolen = Find(uiItem);
	if (psStolen != NULL)
	{
		psStolen->uiBy = uiBy;		//From a thief, and it's still whose it was.
		psStolen->uiDay = mpcWorld->GetDay();
		return;
	}
	sStolen.uiItem = uiItem;
	sStolen.uiBy = uiBy;
	sStolen.uiFrom = uiFrom;
	sStolen.uiShop = uiShop;
	sStolen.uiDay = mpcWorld->GetDay();
	masStolen.Add(&sStolen);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  What's gone or lies about isn't anybody's loot any more, nor is what was stolen so long ago that it's theirs by now.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Pass(void)
{
	uint32	uiItem;
	size	ui;
	bool	bForgotten;

	for (ui = masStolen.NumElements(); ui > 0; ui--)
	{
		uiItem = masStolen.Get(ui - 1)->uiItem;
		bForgotten = (uint16)(mpcWorld->GetDay() - masStolen.Get(ui - 1)->uiDay) >= FORGOTTEN_DAYS;
		if (bForgotten && mpcWorld->GetItems()->IsItem(uiItem) && (mpcWorld->GetItems()->GetOwner(uiItem) != ITEM_NO_OWNER) && (masStolen.Get(ui - 1)->uiBy != BEHAVIOUR_NONE))
		{
			mpcWorld->GetItems()->SetOwner(uiItem, masStolen.Get(ui - 1)->uiBy);
		}
		if (bForgotten || !mpcWorld->GetItems()->IsItem(uiItem) || (mpcWorld->GetItems()->GetWhere(uiItem) == IW_Lying))
		{
			masStolen.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shop has it for sale, and nobody knows any more that it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Drop(uint32 uiItem)
{
	SStolenThing*	psStolen;

	psStolen = Find(uiItem);
	if (psStolen != NULL)
	{
		masStolen.RemoveAt((size)(psStolen - masStolen.GetData()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something that goes under a coat, whichever comes to hand.  ITEM_NONE if there's nothing like that.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonStealing::FindUnderCoat(uint32 uiShelf)
{
	SThingTerms	sTerms;
	uint32		uiItem;
	uint32		uiFound;
	int16		iSeen;

	uiFound = ITEM_NONE;
	iSeen = 0;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if (mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && (sTerms.uiSize == TZ_Pocket) && (sTerms.uiWorth <= UNPAID_WORTH_MOST))
		{
			iSeen++;
			uiFound = (mpcWorld->Random(1, iSeen) == 1) ? uiItem : uiFound;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Something small, or something to eat where there's nothing else.  Whoever minds the shop runs after them if they see it.  False if
// there's nobody there, as it's shut then, or nothing to take.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::TakeUnpaid(SCrime* psCrime)
{
	SWant	sWant;
	uint32	uiShelf;
	uint32	uiItem;
	uint16	uiKeeper;
	bool	bGuard;
	bool	bSeen;

	psCrime->uiState = CRS_Away;
	uiKeeper = mpcWorld->FindKeeper(psCrime, &bGuard);
	if (uiKeeper == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiShelf = mpcWorld->GetBelongings()->FindShelf(psCrime->sPlace);
	uiItem = (uiShelf != ITEM_NONE) ? FindUnderCoat(uiShelf) : ITEM_NONE;
	if (uiItem != ITEM_NONE)
	{
		if (!mpcWorld->GetItems()->PickUp(uiItem, psCrime->uiWho))
		{
			return false;
		}
		Add(uiItem, psCrime->uiWho, BEHAVIOUR_NONE, psCrime->uiWhat);
	}
	else if ((uiShelf != ITEM_NONE) || (mpcWorld->GetItems()->AddCarried(PIT_Bag, UNPAID_MEALS, psCrime->uiWho) == ITEM_NONE))
	{
		return false;
	}
	psCrime->uiUntil = (uint16)(mpcWorld->GetNow() + UNPAID_AWAY);
	bSeen = mpcWorld->Random(0, 99) < (bGuard ? UNPAID_GUARDED : UNPAID_SEEN);
	mpcWorld->GetCases()->Add(psCrime->uiWho, uiKeeper, CK_ShopTheft, bSeen);
	if (bSeen)
	{
		sWant.Init(PTA_RunAfter, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Thief, psCrime->uiWho);
		if (mpcWorld->GetSteps()->BreakIn(mpcWorld, uiKeeper, &sWant) && mpcWorld->GetSteps()->Begin(mpcWorld, uiKeeper, &sWant))
		{
			psCrime->uiAgainst = uiKeeper;
			psCrime->uiState = CRS_Chased;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody runs after them for what they've taken.  They run too, whatever they were going to do.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::IsRunAfter(uint16 uiWho)
{
	SCrime*	psCrime;

	psCrime = mpcWorld->GetCrimes()->FindBy(uiWho);
	return (psCrime != NULL) && (psCrime->uiWho == uiWho) && (psCrime->uiState == CRS_Chased);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever minds the shop goes on after them for a few minutes, and has what was taken back if they get hold of them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::RunAfter(uint16 uiWho)
{
	SDoing*	psDoing;
	uint16	uiThem;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	uiThem = psDoing->sWant.sReason.uiWho;
	if (uiThem == BEHAVIOUR_NONE)
	{
		return;
	}
	if (psDoing->uiStep != 0)
	{
		GiveUpOn(uiThem);
		return;
	}
	mpcWorld->GetPerson(uiWho)->uiAtPost = mpcWorld->GetNow();		//It isn't counted against them.
	if (!IsRunAfter(uiThem) || ((uint16)(mpcWorld->GetNow() - psDoing->uiBegan) > RUN_AFTER_MOST))
	{
		GiveUpOn(uiThem);
		mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);
		return;
	}
	if ((mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(uiThem)) <= RUN_AFTER_FAR) && (mpcWorld->Random(0, 99) < RUN_AFTER_CATCHES))
	{
		TakeBack(uiWho, uiThem);
		psDoing->sPlace = mpcWorld->GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);
		mpcWorld->GetSteps()->Arrive(uiWho);
		return;
	}
	mpcWorld->GetSteps()->Aim(mpcWorld, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody runs after them any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::GiveUpOn(uint16 uiWho)
{
	SCrime*	psCrime;

	psCrime = mpcWorld->GetCrimes()->FindBy(uiWho);
	if ((psCrime != NULL) && (psCrime->uiState == CRS_Chased))
	{
		psCrime->uiState = CRS_Away;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that they've on them that isn't paid for.  Every other time the police hear nothing of it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::TakeBack(uint16 uiWho, uint16 uiFrom)
{
	uint32	uiItem;

	GiveUpOn(uiFrom);
	GiveBack(uiFrom, true);
	uiItem = mpcWorld->GetItems()->FindCarried(uiFrom, PIT_Bag);
	if (uiItem != ITEM_NONE)
	{
		mpcWorld->GetItems()->Remove(uiItem);
	}
	mpcWorld->GetSteps()->Drop(mpcWorld, uiFrom);
	if (mpcWorld->Random(0, 99) >= LET_GO)
	{
		return;
	}
	mpcWorld->GetCases()->ForgetSeen(uiWho, uiFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// All that somebody stole and still has or that's for sale where they sold it, or only what they've on them, goes back: to the shop that
// it was taken from, or to where whoever it's from can fetch it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::GiveBack(uint16 uiBy, bool bOnThem)
{
	SStolenThing	sStolen;
	size			ui;
	bool			bCarried;

	for (ui = masStolen.NumElements(); ui > 0; ui--)
	{
		sStolen = *masStolen.Get(ui - 1);
		if ((sStolen.uiBy != uiBy) || !mpcWorld->GetItems()->IsItem(sStolen.uiItem))
		{
			continue;
		}
		bCarried = (mpcWorld->GetItems()->GetWhere(sStolen.uiItem) == IW_Carried) && (mpcWorld->GetItems()->GetWhose(sStolen.uiItem) == uiBy);
		if (bCarried || (!bOnThem && (IsAtHomeOf(sStolen.uiItem, uiBy) || IsForSale(sStolen.uiItem))))
		{
			masStolen.RemoveAt(ui - 1);
			PutBack(&sStolen, uiBy);
		}
	}
	if (!bOnThem)
	{
		mpcWorld->GetBelongings()->Changed(mpcWorld->GetPerson(uiBy)->uiHousehold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's among what somebody's household has.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::IsAtHomeOf(uint32 uiItem, uint16 uiWho)
{
	return (mpcWorld->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (mpcWorld->GetItems()->GetWhere(uiItem) == IW_Held) && (mpcWorld->GetItems()->GetWhose(uiItem) == mpcWorld->GetHouseholdOf(uiWho)->uiThings);
}


//////////////////////////////////////////////////////////////////////////
//
// On the shelf of a shop, whoever sold it to them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::IsForSale(uint32 uiItem)
{
	return (mpcWorld->GetItems()->GetWhere(uiItem) == IW_Held) && (mpcWorld->GetItems()->GetHolder(mpcWorld->GetItems()->GetWhose(uiItem))->uiKind < HOLDER_THINGS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever stole it has had it at home for as long as they wait.  Some of it they keep.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::IsToSell(SStolenThing* psStolen)
{
	uint32	uiChance;

	if ((psStolen->uiBy == BEHAVIOUR_NONE) || !mpcWorld->GetItems()->IsItem(psStolen->uiItem) || !IsAtHomeOf(psStolen->uiItem, psStolen->uiBy))
	{
		return false;
	}
	uiChance = HashMix32((psStolen->uiItem * 31 + psStolen->uiBy) * 31 + psStolen->uiDay);
	return (uiChance % 100 >= KEEPS) && ((uint16)(mpcWorld->GetDay() - psStolen->uiDay) >= SELL_LEAST + (uiChance >> 8) % (SELL_MOST - SELL_LEAST));
}


//////////////////////////////////////////////////////////////////////////
//
// The first of what they've at home that they mean to sell, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonStealing::FindLoot(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masStolen.NumElements(); ui++)
	{
		if ((masStolen.Get(ui)->uiBy == uiWho) && IsToSell(masStolen.Get(ui)))
		{
			return masStolen.Get(ui)->uiItem;
		}
	}
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The shop has it for sale, and until somebody buys it the police may still find it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStealing::Sell(uint16 uiWho)
{
	SStolenThing*	psStolen;
	uint32			uiShelf;
	size			ui;
	uint16			uiGets;

	uiShelf = mpcWorld->GetBelongings()->FindShelf(mpcWorld->GetPlace(uiWho));
	for (ui = 0; ui < masStolen.NumElements(); ui++)
	{
		psStolen = masStolen.Get(ui);
		if ((psStolen->uiBy == uiWho) && mpcWorld->GetItems()->IsItem(psStolen->uiItem) && (mpcWorld->GetItems()->GetWhere(psStolen->uiItem) == IW_Carried) && (mpcWorld->GetItems()->GetWhose(psStolen->uiItem) == uiWho))
		{
			uiGets = (uint16)(mpcWorld->GetBelongings()->GetWorth(psStolen->uiItem) / SOLD_FOR);
			if ((uiShelf == ITEM_NONE) || !mpcWorld->GetItems()->PutIn(psStolen->uiItem, uiShelf))
			{
				return false;
			}
			mpcWorld->EarnCash(uiWho, uiGets);
			mpcWorld->GetCrimes()->ShareWithGang(uiWho, uiGets);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What there's no room for, or nobody to give to, is gone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::PutBack(SStolenThing* psStolen, uint16 uiBy)
{
	uint32	uiHolder;
	bool	bShop;

	bShop = psStolen->uiShop != BEHAVIOUR_NONE;
	uiHolder = bShop ? mpcWorld->GetBelongings()->FindShelfOf(psStolen->uiShop) : mpcWorld->GetLosing()->FindLostProperty(uiBy);
	if ((uiHolder == ITEM_NONE) || (!bShop && (psStolen->uiFrom == BEHAVIOUR_NONE)) || !mpcWorld->GetItems()->PutIn(psStolen->uiItem, uiHolder))
	{
		mpcWorld->GetItems()->Remove(psStolen->uiItem);
		return;
	}
	mpcWorld->GetItems()->SetOwner(psStolen->uiItem, bShop ? (uint16)ITEM_NO_OWNER : psStolen->uiFrom);
	if (!bShop)
	{
		mpcWorld->GetLosing()->Add(psStolen->uiItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else may have their number.  What they stole is still whoever's it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStealing::Forget(uint16 uiWho)
{
	SStolenThing*	psStolen;
	size			ui;

	for (ui = 0; ui < masStolen.NumElements(); ui++)
	{
		psStolen = masStolen.Get(ui);
		psStolen->uiBy = (psStolen->uiBy == uiWho) ? (uint16)BEHAVIOUR_NONE : psStolen->uiBy;
		psStolen->uiFrom = (psStolen->uiFrom == uiWho) ? (uint16)BEHAVIOUR_NONE : psStolen->uiFrom;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever took something that day that was somebody's of a household and still has it, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonStealing::FindWhoStoleFrom(uint16 uiHousehold, uint16 uiDay)
{
	SStolenThing*	psStolen;
	size			ui;

	for (ui = 0; ui < masStolen.NumElements(); ui++)
	{
		psStolen = masStolen.Get(ui);
		if ((psStolen->uiDay == uiDay) && (psStolen->uiBy != BEHAVIOUR_NONE) && (psStolen->uiFrom != BEHAVIOUR_NONE) && (mpcWorld->GetPerson(psStolen->uiFrom)->uiHousehold == uiHousehold))
		{
			return psStolen->uiBy;
		}
	}
	return BEHAVIOUR_NONE;
}
