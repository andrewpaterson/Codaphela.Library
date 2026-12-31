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
#ifndef __CREATURE_TASKS_H__
#define __CREATURE_TASKS_H__
#include "BehaviourTask.h"
#include "CreatureNeeds.h"


//How a body is held.  The arms are a later layer's, over CREATURE_LEGS of a step's pose.
enum ECreaturePose
{
	CPO_Standing,
	CPO_Leaning,
	CPO_Walking,
	CPO_Dawdling,
	CPO_Running,
	CPO_Sitting,
	CPO_Crouching,
	CPO_Lying,
};


#define CREATURE_LEGS		0x0f


//What any animal does.
enum ECreatureTask
{
	CTA_Eat,
	CTA_Sleep,
	CTA_Doze,		//Where they are.
	CTA_Relieve,
	CTA_Wash,
	CTA_Play,
	CTA_SeekOut,	//One who's liked, and stay a while.
	CTA_Tend,		//One of the young who needs it.
	CTA_Leave,		//For somewhere safer, at a run.
	CTA_GoHome,
	CTA_StayIn,
	CTA_Linger,		//Nothing to do.

	CTA_Num,
	CTA_Own = 32,	//The first of those that a layer adds.
};


//What's done at the end of a step.
enum ECreatureAct
{
	CAC_Rested = TA_OwnAct,	//A little less tired.
	CAC_Together,			//Time spent with whom the task's about.
	CAC_Tended,				//They're fed, clean and settled.
	CAC_Own = TA_OwnAct + 16,
};


enum ECreatureAt
{
	CAT_Home = AT_Own,
	CAT_Safe,
	CAT_Them,				//Whom the task's about.
	CAT_Own = AT_Own + 16,
};


//What a task is like: STaskKind's uiLike.
#define TL_UNDRESSED	0x00001	//Done as they are when they've come from bed or from washing.
#define TL_IDLE			0x00002	//Nothing to do, on their feet or sitting about.
#define TL_REST			0x00004	//Or lying on their bed: the three that somebody with nothing to do is given.


//Whom a task is for: STaskKind's uiAges.
#define FOR_CHILDREN	(1 << CAG_Child)
#define FOR_TEENS		(1 << CAG_Teen)
#define FOR_GROWN		((1 << CAG_Grown) | (1 << CAG_Old))
#define FOR_TEENS_UP	(FOR_TEENS | FOR_GROWN)


extern const STaskKind gasCreatureTasks[CTA_Num];


#endif // __CREATURE_TASKS_H__

