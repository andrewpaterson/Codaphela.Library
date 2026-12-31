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
#ifndef __CREATURE_WORLD_H__
#define __CREATURE_WORLD_H__
#include "BaseLib/ArrayUint16.h"
#include "BehaviourChooser.h"
#include "BehaviourSteps.h"
#include "CreatureNeeds.h"
#include "CreatureTasks.h"
#include "CreatureTies.h"


#define CREATURE_THINKS_EACH	4		//Minutes: how often someone who's busy looks for something better to do.
#define STRENGTH_IDLE			1		//Of a want to do nothing.
#define CREATURE_COMPANY		70		//What a while with someone does for loneliness,
#define CREATURE_FUN			25		//and for boredom.
#define TIE_NEARBY				3		//Minutes: how near one who's avoided has to be to be minded, or a friend to be joined.
#define CREATURE_TENDED			60		//Minutes one of the young is left alone for, once somebody has gone to them.


//Whether anything's asked of one.
enum ECreatureLife
{
	CLF_Well,		//Or ill, but up and about, or in bed.
	CLF_Hurt,		//So badly that they can't do anything.
	CLF_Leaving,	//They've no home here any more, and are on their way out.
	CLF_Dead,		//And lies there still.
	CLF_Gone,		//There's nobody who has that number.
};


//One who has needs and does something about them.
struct SCreature
{
	uint8	auiLevels[CN_Num];
	uint8	uiAge;			//ECreatureAge.
	uint8	uiScales;		//ECreatureScale.
	int8	iHours;			//How many quarters of an hour later than most their day is.
	uint8	uiUnwell;		//How many more days they're ill or hurt.
	uint8	uiLife;			//ECreatureLife.
	uint16	uiBorn;			//How many days before day 0.  They have their birthdays, but nobody's uiAge changes yet.
	uint16	uiHome;			//The area of offers that is theirs,
	SPlace	sHome;			//and somewhere in it, where they go back to.
	uint16	uiTended;		//Until when somebody has them in hand.

	void	Init(uint16 uiNow);
};

DATA_OF_FIXED_WIDTH(SCreature, 22);


//A turn of one of those who take theirs together, between their deciding and doing it.
struct STurn
{
	SDoing	sDoing;			//What they were doing as they decided.
	SWant	sWant;
	bool	bTaken;			//Not if there was nothing more to it than the minute's going by.
	bool	bDecides;
};


//A world whose creatures have needs, ties and a home, and see to them.  What's around them, and how safe it is, is the next
//layer's to say.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CCreatureWorld : public CBehaviourWorld
{
CONSTRUCTABLE(CCreatureWorld);
DESTRUCTABLE(CCreatureWorld);
protected:
	CArrayTemplate<SCreature>	masCreatures;
	Ptr<CTieTable>				mpTies;
	CStepQueue					mcSteps;
	Ptr<CChooser>				mapChoosers[DECIDERS_MOST];	//By GetDecider.  Made when they're first wanted, as they aren't saved.
	CArrayTemplate<STurn>		masTurns;		//Of those who take theirs together,
	CArrayUint16				mauiBegun;		//and which of them have begun something since they decided.
	uint16						muiTurnsFrom;	//Whose turn masTurns begins with.
	bool						mbTogether;		//Whether they're at it.

public:
	void				Init(uint16 uiWhos, uint32 uiSeed, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	SCreature*			GetCreature(uint16 uiWho);
	CTieTable*			GetTies(void);
	CStepQueue*			GetSteps(void);
	uint16				GetYears(uint16 uiWho);
	uint16				GetDaysToBirthday(uint16 uiWho);
	bool				IsWell(uint16 uiWho);
	bool				IsDead(uint16 uiWho);
	bool				IsGone(uint16 uiWho);
	void				MakePersonality(uint16 uiWho, uint16 uiLike);

	void				TakeTurn(uint16 uiWho) override;
	void				TakeTurns(uint16 uiFrom, uint16 uiEnd) override;
	void				TakeSeenTurn(uint16 uiWho) override;

	int16				GetLiking(uint16 uiWho, uint32 uiOffer) override;
	const STaskKind*	GetTask(uint16 uiTask) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	bool				IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer) override;
	void				Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount) override;

	virtual bool		IsNight(uint16 uiWho);
	bool				IsAsleep(uint16 uiWho);
	uint16				GetThem(uint16 uiWho);
	virtual uint8		GetUrgency(uint16 uiWho, uint8 uiNeed);

	virtual bool		IsHome(uint16 uiWho);
	virtual bool		IsHoldingOn(uint16 uiWho);
	virtual uint8		GetPlaceSafety(uint16 uiWho);
	virtual uint8		GetDaysWell(uint16 uiWho);
	virtual SPlace		GetSafePlace(uint16 uiWho);
	virtual void		LookAround(uint16 uiWho, CChooser* pcChooser);
	virtual bool		CanSeekOut(uint16 uiWho, uint16 uiOther);
	virtual void		FindWant(uint16 uiWho, SWant* psWant);
	void				FindWantOf(uint16 uiWho, SWant* psWant);
	void				Decide(uint16 uiWho);
	bool				Begin(uint16 uiWho, const SWant* psWant);
	bool				BeginNow(uint16 uiWho, const SWant* psWant);
	bool				React(uint16 uiWho, uint16 uiTask, uint8 uiStrength, uint8 uiKind, uint16 uiOther);
	virtual bool		IsNearby(uint16 uiWho, uint16 uiOther);
	virtual bool		IsPutOff(uint16 uiWho, const SWant* psWant);
	bool				ChooseAround(uint16 uiWho, const uint8* puiUrgencies, SWant* psWant);
	bool				Reconsider(uint16 uiWho);
	virtual void		SpendTime(uint16 uiWho, uint16 uiOther);

protected:
	virtual void		PassMinute(uint16 uiWho);
	void				SetSafety(uint16 uiWho);
	virtual bool		StartTurn(uint16 uiWho);
	virtual void		EndTurn(uint16 uiWho);
	bool				IsToDecide(uint16 uiWho);
	virtual void		SettleBefore(uint16 uiWho);
	virtual void		FindWants(uint16 uiFrom, uint16 uiEnd);
	void				FindWantsOf(uint16 uiFrom, uint16 uiEnd);
	bool				IsOutOfDate(uint16 uiWho, const STurn* psTurn);
	void				InitUnsavedTurns(void);
	void				MakeChoosers(void);
	void				Act(uint16 uiWho, SWant* psWant);
	virtual void		PutOff(uint16 uiWho, SWant* psWant);
	void				FindReaction(uint16 uiWho, SWant* psWant);
	void				FindNeed(uint16 uiWho, SWant* psWant);
	void				FindCompany(uint16 uiWho, SWant* psWant);
	void				FindYoung(uint16 uiWho, SWant* psWant);
};


void	KeepStronger(SWant* psBest, const SWant* psOther);


#endif // __CREATURE_WORLD_H__

