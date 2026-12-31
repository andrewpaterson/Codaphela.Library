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
#ifndef __BEHAVIOUR_ITEMS_H__
#define __BEHAVIOUR_ITEMS_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "BehaviourPlace.h"


//Where an item is: in one of these ways and no other.
enum EItemWhere
{
	IW_Lying,		//At a place.
	IW_Held,		//In something that holds items, such as a fridge or a wardrobe.
	IW_Carried,		//By someone.
};


#define ITEM_KIND_NONE		0		//Of an item there isn't: its number is given to the next one made.
#define ITEM_WHERE_SHIFT	6		//Of an EItemWhere in SItem::uiWhere, over the state.
#define ITEM_STATE_MASK		0x3f
#define ITEM_NO_OWNER		0xffff


//Each item is a thing of its own: this meal, that shirt.  There are hundreds of thousands.
struct SItem
{
	uint8	uiKind;
	uint8	uiWhere;		//EItemWhere, and its state: whatever the layer that has the kind makes of it, up to ITEM_STATE_MASK.
	uint16	auiWhere[2];	//The place, or the number of its holder or its carrier.
	uint16	uiOwner;		//Whose it is wherever it is, by their number, or ITEM_NO_OWNER for what goes with whatever it's in.
};

DATA_OF_FIXED_WIDTH(SItem, 8);


//Something with room for so many items.
struct SItemHolder
{
	SPlace	sPlace;
	uint8	uiKind;
	uint8	uiRoom;
	uint8	uiItems;
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SItemHolder, 8);


//Every item there is, and what holds them.  Those in one place are a list, in the order of their numbers, that's made
//again when the store is loaded.  A new item gets the lowest number that's free.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CItemStore : public CObject
{
CONSTRUCTABLE(CItemStore);
DESTRUCTABLE(CItemStore);
protected:
	CArrayTemplate<SItem>		masItems;
	CArrayTemplate<SItemHolder>	masHolders;
	CArrayTemplate<uint32>		mauiNext;		//The next item in the same place, for each.
	CArrayTemplate<uint32>		mauiFirstHeld;	//For each holder,
	CArrayTemplate<uint32>		mauiFirstCarried;	//and for each who might carry some.
	CArrayTemplate<uint32>		mauiFirstLying;	//For each of the lists that places are shared out among.
	uint32						muiFree;		//No item with a lower number is free.
	uint32						muiItems;
	uint16						muiCarriers;
	uint16						muiPlaceLists;
	uint8						muiCarryMost;

public:
	void				Init(uint16 uiCarriers, uint8 uiCarryMost, uint16 uiPlaceLists);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	uint32				AddHolder(SPlace sPlace, uint8 uiKind, uint8 uiRoom);
	SItemHolder*		GetHolder(uint32 uiHolder);
	uint32				NumHolders(void);
	uint8				GetRoomLeft(uint32 uiHolder);

	uint32				AddLying(uint8 uiKind, uint8 uiState, SPlace sPlace);
	uint32				AddHeld(uint8 uiKind, uint8 uiState, uint32 uiHolder);
	uint32				AddCarried(uint8 uiKind, uint8 uiState, uint16 uiWho);
	void				Remove(uint32 uiItem);

	bool				PutDown(uint32 uiItem, SPlace sPlace);
	bool				PutIn(uint32 uiItem, uint32 uiHolder);
	bool				PickUp(uint32 uiItem, uint16 uiWho);

	uint32				NumItems(void);
	uint32				GetItemsEnd(void);
	bool				IsItem(uint32 uiItem);
	uint8				GetKind(uint32 uiItem);
	uint8				GetState(uint32 uiItem);
	void				SetState(uint32 uiItem, uint8 uiState);
	uint16				GetOwner(uint32 uiItem);
	void				SetOwner(uint32 uiItem, uint16 uiWho);
	EItemWhere			GetWhere(uint32 uiItem);
	SPlace				GetPlace(uint32 uiItem);
	uint32				GetWhose(uint32 uiItem);

	uint32				GetFirstLying(SPlace sPlace);
	uint32				GetFirstHeld(uint32 uiHolder);
	uint32				GetFirstCarried(uint16 uiWho);
	uint32				GetNext(uint32 uiItem);
	uint32				FindLying(SPlace sPlace, uint8 uiKind);
	uint32				FindHeld(uint32 uiHolder, uint8 uiKind);
	uint32				FindCarried(uint16 uiWho, uint8 uiKind);
	uint8				NumCarried(uint16 uiWho);

protected:
	void				InitLists(void);
	void				ListAll(void);
	uint32				Add(uint8 uiKind, uint8 uiState);
	uint32*				GetList(uint32 uiItem);
	uint32*				GetPlaceList(SPlace sPlace);
	bool				HasRoom(EItemWhere eWhere, uint32 uiWhere);
	uint32				AddTo(uint8 uiKind, uint8 uiState, EItemWhere eWhere, uint32 uiWhere);
	bool				Move(uint32 uiItem, EItemWhere eWhere, uint32 uiWhere);
	void				Put(uint32 uiItem, EItemWhere eWhere, uint32 uiWhere);
	void				Take(uint32 uiItem);
	uint32				SkipTo(uint32 uiItem, uint8 uiKind, SPlace sPlace);
};


#endif // __BEHAVIOUR_ITEMS_H__

