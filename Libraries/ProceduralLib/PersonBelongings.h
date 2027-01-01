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
#ifndef __PERSON_BELONGINGS_H__
#define __PERSON_BELONGINGS_H__
#include "BehaviourOffers.h"
#include "BehaviourTask.h"
#include "PersonTopic.h"


//How somebody comes to have a thing.
enum EThingHeld
{
	THD_Owned,		//They own it, or their home does.
	THD_Anothers,	//They found it and kept it: it's somebody else's.
	THD_Stolen,		//The same, and it was taken from them or from a shop.
	THD_Pawned,		//It's still its owner's.
	THD_Lost,		//It lies somewhere, and somebody owns it.
	THD_HandedIn,	//To the police, who keep it for them.
	THD_Nobodys,	//It lies somewhere for whoever takes it.
	THD_Lent,		//Its owner lent it to them, or it's a present that they haven't given yet.
	THD_Num,
};


struct SThingTerms;


//What people and their households own: buying it, pawning it and getting it back, and where they keep it.  The things are the item store's.
class CPersonBelongings : public CPersonTopic
{
public:
	EThingHeld		GetHeldHow(uint32 uiItem);
	uint64			Get(uint16 uiHousehold);
	uint64			GetOf(uint16 uiHousehold, uint16 uiOwner);
	bool			Add(uint16 uiHousehold, uint8 uiThing, uint16 uiOwner = ITEM_NO_OWNER);
	uint16			GetWorth(uint32 uiItem);
	uint16			GetPledgeCost(uint32 uiItem);
	int32			GetToSpend(uint16 uiHousehold, bool bGift);
	bool			IsWanted(uint16 uiWho, uint8 uiThing, uint64 uiHas, int32 iMost);
	bool			Do(uint16 uiWho, const STaskStep* psStep);
	void			AddHolders(uint16 uiHousehold);
	uint32			FindToPawn(uint16 uiWho);
	uint32			FindToRedeem(uint16 uiHousehold);
	bool			IsTimeToBuy(uint16 uiWho);
	bool			PutAway(uint16 uiWho);
	void			SellPledges(uint16 uiHousehold);
	void			Share(uint16 uiFrom, uint16 uiTo, int32 iSharers);
	virtual uint32	FindShelfOf(uint16 uiShop);
	virtual bool	GetTerms(uint8 uiThing, SThingTerms* psDest);
	virtual bool	IsFor(uint16 uiWho, uint8 uiThing);
	virtual uint32	FindShelf(SPlace sPlace);
	virtual void	Changed(uint16 uiHousehold);
	virtual void	HomeLeft(uint16 uiDwelling);
	virtual bool	IsBroken(uint32 uiItem);
	virtual bool	Mend(uint16 uiWho);
	virtual bool	MayGetHome(uint16 uiWho, uint8 uiThing, uint8 uiSize);
	virtual bool	TakeHome(uint16 uiWho, uint32 uiItem);

protected:
	bool			Fetch(uint16 uiWho);
	bool			Pawn(uint16 uiWho);
	bool			Redeem(uint16 uiWho);
	bool			Buy(uint16 uiWho);
	void			Move(uint32 uiFrom, uint32 uiTo, int32 iEach, uint16 uiToHousehold);
	uint32			FindOnShelf(uint32 uiShelf, uint16 uiFor, int32 iMost, bool bGift);
};


#endif // __PERSON_BELONGINGS_H__

