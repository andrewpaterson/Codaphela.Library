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
#include "BehaviourItems.h"


//////////////////////////////////////////////////////////////////////////
//
// uiCarriers: how many there are who could carry an item, uiCarryMost of
// them each.  uiPlaceLists: how many lists what's lying about is shared out
// among, by place; about as many as there'll be places with something there.
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::Init(uint16 uiCarriers, uint8 uiCarryMost, uint16 uiPlaceLists)
{
	PreInit();
	masItems.Init();
	masHolders.Init();
	muiCarriers = uiCarriers;
	muiPlaceLists = uiPlaceLists;
	muiCarryMost = uiCarryMost;
	muiFree = 0;
	muiItems = 0;
	InitLists();
	ListAll();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CItemStore::Class(void)
{
	U_Unknown(CArrayTemplate<SItem>, masItems);
	U_Unknown(CArrayTemplate<SItemHolder>, masHolders);
	U_Unknown(CArrayTemplate<uint32>, mauiNext);
	U_Unknown(CArrayTemplate<uint32>, mauiFirstHeld);
	U_Unknown(CArrayTemplate<uint32>, mauiFirstCarried);
	U_Unknown(CArrayTemplate<uint32>, mauiFirstLying);
	U_UInt32(muiFree);
	U_UInt32(muiItems);
	U_UInt16(muiCarriers);
	U_UInt16(muiPlaceLists);
	U_UInt8(muiCarryMost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::Free(void)
{
	mauiFirstLying.Kill();
	mauiFirstCarried.Kill();
	mauiFirstHeld.Kill();
	mauiNext.Kill();
	masHolders.Kill();
	masItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lists come from the items.
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(masItems.Write(pcFile));
	return masHolders.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(masItems.Read(pcFile));
	ReturnOnFalse(masHolders.Read(pcFile));
	InitLists();
	ListAll();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::InitLists(void)
{
	mauiNext.Init();
	mauiFirstHeld.Init();
	mauiFirstCarried.Init();
	mauiFirstLying.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// From the last item to the first, so each goes at the start of its list.
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::ListAll(void)
{
	uint32*	puiList;
	uint32	ui;

	mauiNext.GrowToAtLeastNumElements((size)masItems.NumElements(), true, 0xff);
	mauiFirstHeld.GrowToAtLeastNumElements((size)masHolders.NumElements(), true, 0xff);
	mauiFirstCarried.GrowToAtLeastNumElements(muiCarriers, true, 0xff);
	mauiFirstLying.GrowToAtLeastNumElements(muiPlaceLists, true, 0xff);
	for (ui = (uint32)masItems.NumElements(); ui > 0; ui--)
	{
		if (IsItem(ui - 1))
		{
			puiList = GetList(ui - 1);
			*mauiNext.Get((size)(ui - 1)) = *puiList;
			*puiList = ui - 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::AddHolder(SPlace sPlace, uint8 uiKind, uint8 uiRoom)
{
	SItemHolder*	psHolder;

	psHolder = masHolders.Add();
	psHolder->sPlace = sPlace;
	psHolder->uiKind = uiKind;
	psHolder->uiRoom = uiRoom;
	psHolder->uiItems = 0;
	psHolder->uiPad = 0;
	*mauiFirstHeld.Add() = ITEM_NONE;
	return (uint32)masHolders.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SItemHolder* CItemStore::GetHolder(uint32 uiHolder) { return masHolders.Get((size)uiHolder); }
uint32 CItemStore::NumHolders(void) { return (uint32)masHolders.NumElements(); }
uint8 CItemStore::GetRoomLeft(uint32 uiHolder) { return (uint8)(GetHolder(uiHolder)->uiRoom - GetHolder(uiHolder)->uiItems); }
uint32 CItemStore::NumItems(void) { return muiItems; }
uint32 CItemStore::GetItemsEnd(void) { return (uint32)masItems.NumElements(); }
uint8 CItemStore::GetKind(uint32 uiItem) { return masItems.Get((size)uiItem)->uiKind; }
uint8 CItemStore::GetState(uint32 uiItem) { return (uint8)(masItems.Get((size)uiItem)->uiWhere & ITEM_STATE_MASK); }
uint16 CItemStore::GetOwner(uint32 uiItem) { return masItems.Get((size)uiItem)->uiOwner; }
void CItemStore::SetOwner(uint32 uiItem, uint16 uiWho) { masItems.Get((size)uiItem)->uiOwner = uiWho; }
EItemWhere CItemStore::GetWhere(uint32 uiItem) { return (EItemWhere)(masItems.Get((size)uiItem)->uiWhere >> ITEM_WHERE_SHIFT); }
uint32 CItemStore::GetNext(uint32 uiItem) { return *mauiNext.Get((size)uiItem); }
uint32 CItemStore::GetFirstHeld(uint32 uiHolder) { return *mauiFirstHeld.Get((size)uiHolder); }
uint32 CItemStore::GetFirstCarried(uint16 uiWho) { return *mauiFirstCarried.Get(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's an item with that number.
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::IsItem(uint32 uiItem)
{
	return (uiItem < (uint32)masItems.NumElements()) && (GetKind(uiItem) != ITEM_KIND_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::SetState(uint32 uiItem, uint8 uiState)
{
	SItem*	psItem;

	psItem = masItems.Get((size)uiItem);
	psItem->uiWhere = (uint8)((psItem->uiWhere & ~ITEM_STATE_MASK) | (uiState & ITEM_STATE_MASK));
}


//////////////////////////////////////////////////////////////////////////
//
// Where it lies, or where what holds it is.  Whoever carries one knows where
// they are.
//
//////////////////////////////////////////////////////////////////////////
SPlace CItemStore::GetPlace(uint32 uiItem)
{
	SItem*	psItem;
	SPlace	sPlace;

	psItem = masItems.Get((size)uiItem);
	sPlace.Init(psItem->auiWhere[0], psItem->auiWhere[1]);
	return (GetWhere(uiItem) == IW_Held) ? GetHolder(GetWhose(uiItem))->sPlace : sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The number of its holder, or of who carries it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::GetWhose(uint32 uiItem)
{
	SItem*	psItem;

	psItem = masItems.Get((size)uiItem);
	return psItem->auiWhere[0] | ((uint32)psItem->auiWhere[1] << 16);
}


//////////////////////////////////////////////////////////////////////////
//
// Those three that make an item give ITEM_NONE if there's no room for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::AddLying(uint8 uiKind, uint8 uiState, SPlace sPlace)
{
	return AddTo(uiKind, uiState, IW_Lying, sPlace.uiLow | ((uint32)sPlace.uiHigh << 16));
}


uint32 CItemStore::AddHeld(uint8 uiKind, uint8 uiState, uint32 uiHolder)
{
	return AddTo(uiKind, uiState, IW_Held, uiHolder);
}


uint32 CItemStore::AddCarried(uint8 uiKind, uint8 uiState, uint16 uiWho)
{
	return AddTo(uiKind, uiState, IW_Carried, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::AddTo(uint8 uiKind, uint8 uiState, EItemWhere eWhere, uint32 uiWhere)
{
	SItem*	psItem;
	uint32	uiItem;

	if (!HasRoom(eWhere, uiWhere))
	{
		return ITEM_NONE;
	}
	for (uiItem = muiFree; IsItem(uiItem); uiItem++)
	{
	}
	if (uiItem == (uint32)masItems.NumElements())
	{
		masItems.Add();
		mauiNext.Add();
	}
	muiFree = uiItem + 1;
	muiItems++;
	psItem = masItems.Get((size)uiItem);
	psItem->uiKind = uiKind;
	psItem->uiWhere = (uint8)(uiState & ITEM_STATE_MASK);
	psItem->uiOwner = ITEM_NO_OWNER;
	Put(uiItem, eWhere, uiWhere);
	return uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
// It's used up, or gone from the world.
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::Remove(uint32 uiItem)
{
	Take(uiItem);
	masItems.Get((size)uiItem)->uiKind = ITEM_KIND_NONE;
	muiFree = (uiItem < muiFree) ? uiItem : muiFree;
	muiItems--;
}


//////////////////////////////////////////////////////////////////////////
//
// Each moves it from wherever it is.  False, and it stays, if there's no
// room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::PutDown(uint32 uiItem, SPlace sPlace) { return Move(uiItem, IW_Lying, sPlace.uiLow | ((uint32)sPlace.uiHigh << 16)); }
bool CItemStore::PutIn(uint32 uiItem, uint32 uiHolder) { return Move(uiItem, IW_Held, uiHolder); }
bool CItemStore::PickUp(uint32 uiItem, uint16 uiWho) { return Move(uiItem, IW_Carried, uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::Move(uint32 uiItem, EItemWhere eWhere, uint32 uiWhere)
{
	if ((GetWhere(uiItem) == eWhere) && (GetWhose(uiItem) == uiWhere))
	{
		return true;
	}
	ReturnOnFalse(HasRoom(eWhere, uiWhere));
	Take(uiItem);
	Put(uiItem, eWhere, uiWhere);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Any number can lie in one place.
//
//////////////////////////////////////////////////////////////////////////
bool CItemStore::HasRoom(EItemWhere eWhere, uint32 uiWhere)
{
	switch (eWhere)
	{
	case IW_Held:		return GetRoomLeft(uiWhere) > 0;
	case IW_Carried:	return NumCarried((uint16)uiWhere) < muiCarryMost;
	default:			return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In its place in the list, by its number.
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::Put(uint32 uiItem, EItemWhere eWhere, uint32 uiWhere)
{
	SItem*	psItem;
	uint32*	puiLink;

	psItem = masItems.Get((size)uiItem);
	psItem->uiWhere = (uint8)((psItem->uiWhere & ITEM_STATE_MASK) | (eWhere << ITEM_WHERE_SHIFT));
	psItem->auiWhere[0] = (uint16)uiWhere;
	psItem->auiWhere[1] = (uint16)(uiWhere >> 16);
	if (eWhere == IW_Held)
	{
		GetHolder(uiWhere)->uiItems++;
	}
	for (puiLink = GetList(uiItem); *puiLink < uiItem; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*mauiNext.Get((size)uiItem) = *puiLink;
	*puiLink = uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the list it's in.
//
//////////////////////////////////////////////////////////////////////////
void CItemStore::Take(uint32 uiItem)
{
	uint32*	puiLink;

	for (puiLink = GetList(uiItem); *puiLink != uiItem; puiLink = mauiNext.Get((size)*puiLink))
	{
	}
	*puiLink = GetNext(uiItem);
	if (GetWhere(uiItem) == IW_Held)
	{
		GetHolder(GetWhose(uiItem))->uiItems--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the first of the list that an item belongs in is kept.
//
//////////////////////////////////////////////////////////////////////////
uint32* CItemStore::GetList(uint32 uiItem)
{
	switch (GetWhere(uiItem))
	{
	case IW_Held:		return mauiFirstHeld.Get((size)GetWhose(uiItem));
	case IW_Carried:	return mauiFirstCarried.Get((size)GetWhose(uiItem));
	default:			return GetPlaceList(GetPlace(uiItem));
	}
}


uint32* CItemStore::GetPlaceList(SPlace sPlace)
{
	return mauiFirstLying.Get((size)(HashMix32(sPlace.uiLow | ((uint32)sPlace.uiHigh << 16)) % muiPlaceLists));
}


//////////////////////////////////////////////////////////////////////////
//
// The first item from uiItem on in a list of places' that lies at this one,
// of a kind or, for ITEM_KIND_NONE, of any.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::SkipTo(uint32 uiItem, uint8 uiKind, SPlace sPlace)
{
	while ((uiItem != ITEM_NONE) && (((uiKind != ITEM_KIND_NONE) && (GetKind(uiItem) != uiKind)) || !GetPlace(uiItem).Is(sPlace)))
	{
		uiItem = GetNext(uiItem);
	}
	return uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
// Its list may have other places' items in it, so what comes after is found
// by GetNext only if where each one lies is looked at too.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::GetFirstLying(SPlace sPlace) { return SkipTo(*GetPlaceList(sPlace), ITEM_KIND_NONE, sPlace); }
uint32 CItemStore::FindLying(SPlace sPlace, uint8 uiKind) { return SkipTo(*GetPlaceList(sPlace), uiKind, sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// The one with the lowest number.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::FindHeld(uint32 uiHolder, uint8 uiKind)
{
	uint32	uiItem;

	for (uiItem = GetFirstHeld(uiHolder); (uiItem != ITEM_NONE) && (GetKind(uiItem) != uiKind); uiItem = GetNext(uiItem))
	{
	}
	return uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
// The one with the lowest number.
//
//////////////////////////////////////////////////////////////////////////
uint32 CItemStore::FindCarried(uint16 uiWho, uint8 uiKind)
{
	uint32	uiItem;

	for (uiItem = GetFirstCarried(uiWho); (uiItem != ITEM_NONE) && (GetKind(uiItem) != uiKind); uiItem = GetNext(uiItem))
	{
	}
	return uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CItemStore::NumCarried(uint16 uiWho)
{
	uint32	uiItem;
	uint8	uiCarried;

	uiCarried = 0;
	for (uiItem = GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = GetNext(uiItem))
	{
		uiCarried++;
	}
	return uiCarried;
}

