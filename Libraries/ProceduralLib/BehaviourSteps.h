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
#ifndef __BEHAVIOUR_STEPS_H__
#define __BEHAVIOUR_STEPS_H__
#include "BehaviourWant.h"
#include "BehaviourWorld.h"


#define STEPS_LATE		30		//How many minutes later than they should be someone can come to an offer and still have it.

#define STEP_BRIEF_MOST	35		//Minutes.  A step of no more takes as long to watch however long the world's minutes are: longer ones, such as sleep and work, go by its clock.
#define STEP_BRIEF_TICKS	20		//Of a minute of a brief one.

#define DOING_SEEN		0x01
#define DOING_LEAVING	0x02	//They break it off as soon as this step's done.
#define DOING_TIDYING	0x04	//They have, and this is one that tidies up.
#define DOING_ARRIVED	0x08	//Whoever draws them says they've got there.


//What someone's doing.
struct SDoing
{
	SWant	sWant;		//The task, the offer and the reason: BEHAVIOUR_NONE for a task if they're free.
	SPlace	sPlace;		//Where the step's done,
	uint32	uiHolder;	//what's put into or taken out of there,
	uint32	uiFound;	//and an offer that a step before found and that's held as well, such as a seat.
	uint16	uiBegan;	//The step.
	uint16	uiEnds;		//If nothing ends it before.
	uint8	uiStep;
	uint8	uiFlags;	//DOING_...
	uint8	uiMet;		//How much of the offer's need this step has met so far.
	uint8	uiEndTick;	//Of the minute that it ends in.

	void	Init(void);
};

DATA_OF_FIXED_WIDTH(SDoing, 32);


//How a turn left someone.
enum EStepsTurn
{
	ST_Free,		//Doing nothing.
	ST_Doing,
	ST_Done,		//They've just finished, and are free.
	ST_BrokenOff,	//They've just given up or been broken in on, have tidied up, and are free.
};


//Everyone's task, a step at a time.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CStepQueue : public CObject
{
CONSTRUCTABLE(CStepQueue);
DESTRUCTABLE(CStepQueue);
protected:
	CArrayTemplate<SDoing>	masDoing;

public:
	void				Init(uint16 uiWhos);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	bool				Begin(CBehaviourWorld* pcWorld, uint16 uiWho, const SWant* psWant);
	EStepsTurn			TakeTurn(CBehaviourWorld* pcWorld, uint16 uiWho);
	bool				BreakIn(CBehaviourWorld* pcWorld, uint16 uiWho, const SWant* psWant);
	void				Drop(CBehaviourWorld* pcWorld, uint16 uiWho);
	void				Arrive(uint16 uiWho);
	void				Aim(CBehaviourWorld* pcWorld, uint16 uiWho);
	void				SetSeen(uint16 uiWho, bool bSeen);

	SDoing*				Get(uint16 uiWho);
	bool				IsFree(uint16 uiWho);
	const STaskStep*	GetStep(CBehaviourWorld* pcWorld, uint16 uiWho);

protected:
	bool				StartStep(CBehaviourWorld* pcWorld, uint16 uiWho, uint8 uiStep, int32 iSince);
	bool				KeepOffers(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep, uint16 uiMinutes);
	int32				GetTicksLeft(CBehaviourWorld* pcWorld, uint16 uiWho);
	bool				FindPlace(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep);
	bool				IsStepOver(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep);
	bool				EndStep(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep);
	bool				MoveItems(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep);
	void				MeetSoFar(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep);
	void				SetPlaceOnWay(CBehaviourWorld* pcWorld, uint16 uiWho);
	bool				TidyUp(CBehaviourWorld* pcWorld, uint16 uiWho);
	void				Finish(CBehaviourWorld* pcWorld, uint16 uiWho);
};


int32	GetStepTicks(const STaskStep* psStep);


#endif // __BEHAVIOUR_STEPS_H__

