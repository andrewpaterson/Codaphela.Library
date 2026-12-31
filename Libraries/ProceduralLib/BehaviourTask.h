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
#ifndef __BEHAVIOUR_TASK_H__
#define __BEHAVIOUR_TASK_H__
#include "BaseLib/PrimitiveTypes.h"


//What someone does in a step.  All but the first four are done at the end of the step's minutes.
enum ETaskAct
{
	TA_Do,			//Nothing that changes anything: sit there, sleep, watch.
	TA_Go,			//Get to the step's place, for as long as it takes.
	TA_Wait,		//In the queue, until the offer's theirs or, unless its minutes are 0, they lose patience.
	TA_Find,		//Settle where the steps after it, at AT_Found, are done, such as at a free seat.
	TA_Take,		//An item of the step's kind out of what holds it there.
	TA_PutIn,		//One they carry into what holds items there, or down beside it if it's full.
	TA_PickUp,		//One that lies there.
	TA_PutDown,		//One they carry, there; or, if the step's kind is ITEM_KIND_NONE, all that they carry.
	TA_Make,		//One of the step's kind and state in their hands, where there was none.
	TA_Use,			//One they carry is gone.
	TA_Change,		//One they carry gets the step's state.
	TA_OwnAct = 64,	//The first of the acts that a layer adds (CBehaviourWorld::DoAct).
};


//Where a step is done.
enum ETaskAt
{
	AT_Here,		//Wherever they are.
	AT_Offer,		//At the offer that was taken, and in or out of what it comes from.
	AT_Found,		//Where the step before it was done, which is what TA_Find is for.
	AT_Own = 64,	//The first of the places that a layer adds (CBehaviourWorld::FindAt).
};


#define TS_LAST		0x01	//The task is over after this step.
#define TS_MEETS	0x02	//The offer's need is met bit by bit over the step's minutes.
#define TS_UNTIL	0x04	//It's over before its minutes are if they've had enough (CBehaviourWorld::IsEnough).
#define TS_LONG		0x08	//A stronger want breaks in on it at once, where any other step is finished first.
#define TS_FREES	0x10	//The offer's anyone's after this step, though the task goes on: they've been served, and eat elsewhere.
#define TS_HOLDS	0x20	//They've whoever the task's about in their arms.
#define TS_ARRIVES	0x40	//On a task's first step: the offer isn't kept for them while they're on their way, and they queue for it once they're there (TA_Wait).
#define TS_AGAIN	0x80	//After it comes the step in its uiState, an earlier one, for as long as there's more to do (CBehaviourWorld::IsMore).

#define TIDY_NONE	0xff


struct STaskStep
{
	uint8	uiAct;		//ETaskAct, or a layer's own.
	uint8	uiAt;		//ETaskAt, or a layer's own.
	uint8	uiPose;		//How they stand, sit or lie, by a later layer's numbers.
	uint8	uiItem;		//Kind of item.
	uint8	uiState;	//And its state.
	uint8	uiTidy;		//The step to go on from if the task's broken off at this one, or TIDY_NONE to leave it at that.
	uint8	uiFlags;	//TS_...
	uint16	uiMinutes;
};


//A task is steps in order, up to one that's the last, and after that those that tidy up when it's broken off, in runs that
//end in a last one as well.
struct STaskKind
{
	const char*			szName;
	const STaskStep*	asSteps;
	uint8				uiSteps;
	uint8				uiAges;		//Whom it's for: a bit for each age, by a later layer's numbers.
	uint32				uiLike;		//What it's like, by a later layer's bits.
};


#define TASK_STEPS(asSteps)	asSteps, (uint8)(sizeof(asSteps) / sizeof(STaskStep))
#define FOR_ALL			0xff


bool	IsTaskSound(const STaskKind* psTask);


#endif // __BEHAVIOUR_TASK_H__

