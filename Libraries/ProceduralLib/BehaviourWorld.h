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
#ifndef __BEHAVIOUR_WORLD_H__
#define __BEHAVIOUR_WORLD_H__
#include "BaseLib/StdRandom.h"
#include "StandardLib/Pointer.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"
#include "BehaviourTime.h"


//Where a step of a task is done.
struct SStepAt
{
	SPlace	sPlace;
	uint32	uiHolder;	//What's put into or taken out of there, or ITEM_NONE.
	uint32	uiOffer;	//What has to be held to do it there, such as a seat, or ITEM_NONE.
};


//Chance for one who's deciding: it comes from who they are and the minute, so whoever else is deciding at the same time makes no
//difference to it, and deciding twice comes to the same.
struct SOwnChance
{
	uint32	uiState;
	bool	bOwn;			//Whether anybody's deciding.
	uint8	auiPad[59];		//Each is written by another thread, so none shares a cache line.
};


#define DECIDERS_MOST	8		//How many can decide at the same time.


//What those who decide ask about where they are, and everything they share: the clock, chance, the
//items, the offers and where everyone is.  By itself it's an empty plain where it takes no time to get about and nobody
//minds where they go.  Each layer's world is a class of the one before's, and the last is a town.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CBehaviourWorld : public CObject
{
CONSTRUCTABLE(CBehaviourWorld);
DESTRUCTABLE(CBehaviourWorld);
protected:
	Ptr<CItemStore>			mpItems;
	Ptr<COfferTable>		mpOffers;
	CArrayTemplate<SPlace>	masPlaces;	//Of each of them.
	CRandom					mcRandom;
	SOwnChance				masChances[DECIDERS_MOST];	//By GetDecider.
	uint32					muiSeed;	//What's the same all day long comes from this (GetDaySeed).
	uint16					muiNow;
	uint16					muiMinute;
	uint16					muiDay;
	uint8					muiTick;	//Of the minute, or 0 if they've only a turn a minute.

public:
	void						Init(uint16 uiWhos, uint32 uiSeed, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers);
	void						Class(void) override;
	void						Free(void) override;

	bool						Save(CObjectWriter* pcFile) override;
	bool						Load(CObjectReader* pcFile) override;

	CItemStore*					GetItems(void);
	COfferTable*				GetOffers(void);
	uint16						NumWhos(void);
	SPlace						GetPlace(uint16 uiWho);
	void						SetPlace(uint16 uiWho, SPlace sPlace);

	uint16						GetNow(void);
	uint16						GetMinuteOfDay(void);
	uint16						GetDay(void);
	uint16						GetDaysSince(uint16 uiDay);
	uint8						GetTick(void);
	void						SetTick(uint8 uiTick);
	void						SetTime(uint16 uiDay, uint16 uiMinute);
	int16						Random(int16 iMin, int16 iMaxInclusive);
	uint32						GetSeed(void) const;
	uint32						GetDaySeed(uint16 uiWho);

	virtual void				NextMinute(void);
	virtual void				TakeTurn(uint16 uiWho);
	virtual void				TakeTurns(uint16 uiFrom, uint16 uiEnd);
	virtual void				TakeSeenTurn(uint16 uiWho);

	virtual uint8				GetDecider(void);
	virtual uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo);
	uint16						GetDistanceTo(uint16 uiWho, uint16 uiOther);
	virtual SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll);
	virtual int16				GetLiking(uint16 uiWho, uint32 uiOffer);
	virtual bool				MayTake(uint16 uiWho, uint32 uiOffer);

	virtual const STaskKind*	GetTask(uint16 uiTask);
	virtual bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt);
	virtual bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer);
	virtual bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer);
	virtual void				Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount);
	virtual uint8				GetAmount(uint16 uiWho, SOffer* psOffer);
	virtual bool				IsMore(uint16 uiWho);

protected:
	void						BeginOwnChance(uint16 uiWho);
	void						EndOwnChance(void);
};


#endif // __BEHAVIOUR_WORLD_H__

