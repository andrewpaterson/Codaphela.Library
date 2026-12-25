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
#ifndef __BEHAVIOUR_OFFERS_H__
#define __BEHAVIOUR_OFFERS_H__
#include "BehaviourItems.h"


#define OFFER_SHUT			0x01	//Nobody can take it for now.
#define OFFER_GRACE			5		//How many minutes the next in a queue has to step up before it's the turn of the one after.


//Something that can be done somewhere, and which need it answers.  Things and places make offers, so that those who take
//them know nothing of either.
struct SOffer
{
	uint8	uiNeed;			//The kind of need, or NEED_NONE for one that's only gone to because of a duty.
	uint8	uiAmount;		//How much it raises it.
	uint8	uiRole;			//Who it's for, 0 for anyone: what the numbers mean is the world's.
	uint8	uiFlags;		//OFFER_...
	uint16	uiTask;			//What's done to have it.  BEHAVIOUR_NONE in an offer there isn't.
	uint16	uiArea;			//The list it's in: a home's, a street's.
	SPlace	sPlace;
	uint32	uiHolder;		//It's only on while this holds an item of uiItemKind, unless it's ITEM_NONE.
	uint8	uiItemKind;
	uint8	uiQueueMost;	//How many can wait their turn, 0 if nobody does.
	uint8	uiQueued;		//How many are,
	uint8	uiPad;
	uint16	uiQueueFirst;	//and the first of them.
	uint16	uiHeldBy;		//Whoever chose it, from then until they've done,
	uint16	uiHeldUntil;	//or till this minute, if they don't come.
	uint16	uiPad2;

	void	Init(uint16 uiSetTask, uint16 uiSetArea, SPlace sSetPlace, uint8 uiSetNeed, uint8 uiSetAmount);
};

DATA_OF_FIXED_WIDTH(SOffer, 28);


//Every offer there is, in a list for each area.  One that's taken is held for whoever took it, and nobody else is offered
//it until they've done, given up or been too long in coming.
//Design page: Docs/libraries/procedurallib/behaviour.md
class COfferTable : public CObject
{
CONSTRUCTABLE(COfferTable);
DESTRUCTABLE(COfferTable);
protected:
	CArrayTemplate<SOffer>	masOffers;
	CArrayTemplate<uint32>	mauiNext;		//The next in the same area, for each.
	CArrayTemplate<uint32>	mauiFirst;		//For each area.
	CArrayTemplate<uint16>	mauiBehind;		//Who's behind each who might be in a queue.  Nobody's in two.
	uint32					muiFree;		//No offer with a lower number is free.
	uint16					muiTakers;
	uint16					muiAreas;

public:
	void		Init(uint16 uiTakers, uint16 uiAreas);
	void		Class(void) override;
	void		Free(void) override;

	bool		Save(CObjectWriter* pcFile) override;
	bool		Load(CObjectReader* pcFile) override;

	uint32		Add(const SOffer* psOffer);
	void		Remove(uint32 uiOffer);
	SOffer*		Get(uint32 uiOffer);
	uint32		NumOffers(void);
	uint32		GetFirst(uint16 uiArea);
	uint32		GetNext(uint32 uiOffer);

	bool		IsOn(uint32 uiOffer, CItemStore* pcItems);
	bool		CanTake(uint32 uiOffer, uint16 uiWho, uint16 uiNow);
	bool		Take(uint32 uiOffer, uint16 uiWho, uint16 uiNow, uint16 uiMinutes);
	bool		IsHeldBy(uint32 uiOffer, uint16 uiWho, uint16 uiNow);
	bool		Keep(uint32 uiOffer, uint16 uiWho, uint16 uiNow, uint16 uiMinutes);
	void		Leave(uint32 uiOffer, uint16 uiWho, uint16 uiNow);
	uint8		GetPlaceInQueue(uint32 uiOffer, uint16 uiWho);

protected:
	void		ListAll(void);
	void		List(uint32 uiOffer);
	void		RunOut(SOffer* psOffer, uint16 uiNow);
	void		CallNext(SOffer* psOffer, uint16 uiNow);
	void		LeaveQueue(SOffer* psOffer, uint16 uiWho);
};


bool	IsMinutePast(uint16 uiNow, uint16 uiMinute);


#endif // __BEHAVIOUR_OFFERS_H__

