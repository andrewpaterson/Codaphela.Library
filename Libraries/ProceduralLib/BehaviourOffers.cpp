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
#include "StandardLib/ClassDefines.h"
#include "BehaviourOffers.h"


//////////////////////////////////////////////////////////////////////////
//
// Minutes are counted in 16 bits and begin again after 45 days, so one is
// past if it's in the half of them before now.
//
//////////////////////////////////////////////////////////////////////////
bool IsMinutePast(uint16 uiNow, uint16 uiMinute)
{
	return (uint16)(uiNow - uiMinute) < 0x8000;
}


//////////////////////////////////////////////////////////////////////////
//
// One for anybody that's always on and that nobody queues for.
//
//////////////////////////////////////////////////////////////////////////
void SOffer::Init(uint16 uiSetTask, uint16 uiSetArea, SPlace sSetPlace, uint8 uiSetNeed, uint8 uiSetAmount)
{
	uiNeed = uiSetNeed;
	uiAmount = uiSetAmount;
	uiRole = 0;
	uiFlags = 0;
	uiTask = uiSetTask;
	uiArea = uiSetArea;
	sPlace = sSetPlace;
	uiHolder = ITEM_NONE;
	uiItemKind = ITEM_KIND_NONE;
	uiQueueMost = 0;
	uiQueued = 0;
	uiPad = 0;
	uiQueueFirst = BEHAVIOUR_NONE;
	uiHeldBy = BEHAVIOUR_NONE;
	uiHeldUntil = 0;
	uiPad2 = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::Init(uint16 uiTakers, uint16 uiAreas)
{
	PreInit();
	masOffers.Init();
	mauiNext.Init();
	mauiFirst.Init();
	mauiBehind.Init();
	muiFree = 0;
	muiTakers = uiTakers;
	muiAreas = uiAreas;
	mauiBehind.GrowToAtLeastNumElements(uiTakers, true, 0xff);
	ListAll();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void COfferTable::Class(void)
{
	U_Unknown(CArrayTemplate<SOffer>, masOffers);
	U_Unknown(CArrayTemplate<uint32>, mauiNext);
	U_Unknown(CArrayTemplate<uint32>, mauiFirst);
	U_Unknown(CArrayTemplate<uint16>, mauiBehind);
	U_UInt32(muiFree);
	U_UInt16(muiTakers);
	U_UInt16(muiAreas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::Free(void)
{
	mauiBehind.Kill();
	mauiFirst.Kill();
	mauiNext.Kill();
	masOffers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The areas' lists come from the offers, but the queues are only here.
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(masOffers.Write(pcFile));
	return mauiBehind.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(masOffers.Read(pcFile));
	ReturnOnFalse(mauiBehind.Read(pcFile));
	mauiNext.Init();
	mauiFirst.Init();
	ListAll();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// From the last to the first, so each goes at the start of its list.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::ListAll(void)
{
	uint32	ui;

	mauiNext.GrowToAtLeastNumElements(masOffers.NumElements(), true, 0xff);
	mauiFirst.GrowToAtLeastNumElements(muiAreas, true, 0xff);
	for (ui = NumOffers(); ui > 0; ui--)
	{
		if (Get(ui - 1)->uiTask != BEHAVIOUR_NONE)
		{
			List(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts an offer in its area's list, in its place by its number.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::List(uint32 uiOffer)
{
	uint32*	puiLink;

	for (puiLink = mauiFirst.Get(Get(uiOffer)->uiArea); *puiLink < uiOffer; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*mauiNext.Get((size)uiOffer) = *puiLink;
	*puiLink = uiOffer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SOffer* COfferTable::Get(uint32 uiOffer) { return masOffers.Get((size)uiOffer); }
uint32 COfferTable::NumOffers(void) { return (uint32)masOffers.NumElements(); }
uint32 COfferTable::GetFirst(uint16 uiArea) { return *mauiFirst.Get(uiArea); }
uint32 COfferTable::GetNext(uint32 uiOffer) { return *mauiNext.Get((size)uiOffer); }


//////////////////////////////////////////////////////////////////////////
//
// Its number: the lowest that's free.
//
//////////////////////////////////////////////////////////////////////////
uint32 COfferTable::Add(const SOffer* psOffer)
{
	uint32	uiOffer;

	for (uiOffer = muiFree; (uiOffer < NumOffers()) && (Get(uiOffer)->uiTask != BEHAVIOUR_NONE); uiOffer++)
	{
	}
	if (uiOffer == NumOffers())
	{
		masOffers.Add();
		mauiNext.Add();
	}
	muiFree = uiOffer + 1;
	*Get(uiOffer) = *psOffer;
	List(uiOffer);
	return uiOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever had it or was in its queue finds that they no longer do.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::Remove(uint32 uiOffer)
{
	SOffer*	psOffer;
	uint32*	puiLink;

	psOffer = Get(uiOffer);
	while (psOffer->uiQueued > 0)
	{
		LeaveQueue(psOffer, psOffer->uiQueueFirst);
	}
	for (puiLink = mauiFirst.Get(psOffer->uiArea); *puiLink != uiOffer; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*puiLink = GetNext(uiOffer);
	psOffer->uiTask = BEHAVIOUR_NONE;
	psOffer->uiHeldBy = BEHAVIOUR_NONE;
	muiFree = (uiOffer < muiFree) ? uiOffer : muiFree;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's to be had by anyone: a fridge with nothing in it offers no
// meal.
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::IsOn(uint32 uiOffer, CItemStore* pcItems)
{
	SOffer*	psOffer;

	psOffer = Get(uiOffer);
	if ((psOffer->uiTask == BEHAVIOUR_NONE) || ((psOffer->uiFlags & OFFER_SHUT) != 0))
	{
		return false;
	}
	return (psOffer->uiHolder == ITEM_NONE) || (pcItems->FindHeld(psOffer->uiHolder, psOffer->uiItemKind) != ITEM_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's free, theirs already, or has room in its queue, as there is once
// whoever has it has had their time.  It's only read, as others may be asking.
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::CanTake(uint32 uiOffer, uint16 uiWho, uint16 uiNow)
{
	SOffer*	psOffer;

	psOffer = Get(uiOffer);
	return (psOffer->uiHeldBy == BEHAVIOUR_NONE) || IsMinutePast(uiNow, psOffer->uiHeldUntil) || (psOffer->uiHeldBy == uiWho) || (psOffer->uiQueued < psOffer->uiQueueMost) || (GetPlaceInQueue(uiOffer, uiWho) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// It's held for them for so many minutes, or they're put at the back of its
// queue, which IsHeldBy tells apart.  False if they can't have it.
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::Take(uint32 uiOffer, uint16 uiWho, uint16 uiNow, uint16 uiMinutes)
{
	SOffer*	psOffer;
	uint16*	puiLink;

	if (!CanTake(uiOffer, uiWho, uiNow))
	{
		return false;
	}
	psOffer = Get(uiOffer);
	RunOut(psOffer, uiNow);
	if ((psOffer->uiHeldBy == BEHAVIOUR_NONE) || (psOffer->uiHeldBy == uiWho))
	{
		psOffer->uiHeldBy = uiWho;
		psOffer->uiHeldUntil = (uint16)(uiNow + uiMinutes);
		return true;
	}
	if (GetPlaceInQueue(uiOffer, uiWho) == 0)
	{
		for (puiLink = &psOffer->uiQueueFirst; *puiLink != BEHAVIOUR_NONE; puiLink = mauiBehind.Get(*puiLink))
		{
		}
		*puiLink = uiWho;
		*mauiBehind.Get(uiWho) = BEHAVIOUR_NONE;
		psOffer->uiQueued++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::IsHeldBy(uint32 uiOffer, uint16 uiWho, uint16 uiNow)
{
	RunOut(Get(uiOffer), uiNow);
	return Get(uiOffer)->uiHeldBy == uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// For so many minutes from now, now that they're there or it takes longer.
// False if it isn't theirs any more.
//
//////////////////////////////////////////////////////////////////////////
bool COfferTable::Keep(uint32 uiOffer, uint16 uiWho, uint16 uiNow, uint16 uiMinutes)
{
	ReturnOnFalse(IsHeldBy(uiOffer, uiWho, uiNow));
	Get(uiOffer)->uiHeldUntil = (uint16)(uiNow + uiMinutes);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They've done or given up, whether they had it, were in its queue or
// neither.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::Leave(uint32 uiOffer, uint16 uiWho, uint16 uiNow)
{
	SOffer*	psOffer;

	psOffer = Get(uiOffer);
	if (psOffer->uiHeldBy == uiWho)
	{
		CallNext(psOffer, uiNow);
	}
	else if (GetPlaceInQueue(uiOffer, uiWho) != 0)
	{
		LeaveQueue(psOffer, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 1 for the next to have it, and 0 for one who isn't in its queue.
//
//////////////////////////////////////////////////////////////////////////
uint8 COfferTable::GetPlaceInQueue(uint32 uiOffer, uint16 uiWho)
{
	uint16	uiWaiting;
	uint8	uiPlace;

	uiPlace = 1;
	for (uiWaiting = Get(uiOffer)->uiQueueFirst; uiWaiting != BEHAVIOUR_NONE; uiWaiting = *mauiBehind.Get(uiWaiting))
	{
		if (uiWaiting == uiWho)
		{
			return uiPlace;
		}
		uiPlace++;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who were too long in coming lose it, one after another.  Nobody
// looks at an offer without this first, so it needs no turn of its own.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::RunOut(SOffer* psOffer, uint16 uiNow)
{
	while ((psOffer->uiHeldBy != BEHAVIOUR_NONE) && IsMinutePast(uiNow, psOffer->uiHeldUntil))
	{
		CallNext(psOffer, uiNow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's the next one's in its queue, if they step up soon, or else nobody's.
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::CallNext(SOffer* psOffer, uint16 uiNow)
{
	psOffer->uiHeldBy = psOffer->uiQueueFirst;
	psOffer->uiHeldUntil = (uint16)(uiNow + OFFER_GRACE);
	if (psOffer->uiHeldBy != BEHAVIOUR_NONE)
	{
		LeaveQueue(psOffer, psOffer->uiHeldBy);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COfferTable::LeaveQueue(SOffer* psOffer, uint16 uiWho)
{
	uint16*	puiLink;

	for (puiLink = &psOffer->uiQueueFirst; *puiLink != uiWho; puiLink = mauiBehind.Get(*puiLink))
	{
	}
	*puiLink = *mauiBehind.Get(uiWho);
	*mauiBehind.Get(uiWho) = BEHAVIOUR_NONE;
	psOffer->uiQueued--;
}

