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
#include "PersonTasks.h"


//The act, where, the pose, the item and its state, the step that tidies up, the flags, the minutes.
static const STaskStep gasPersonEatAtHome[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Take,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_Food,	0,	TIDY_NONE,	TS_FREES,	0 },
	{ TA_Go,	PAT_Cooker,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	10,	0,	8 },
	{ TA_Change,	AT_Found,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	FOOD_COOKED,	10,	0,	0 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	10,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	10,	TS_MEETS | TS_LONG,	20 },
	{ TA_Use,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_Food,	0,	10,	0,	0 },
	{ PAC_Litter,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonEatOut[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_Serve,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_FREES,	1 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	7,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	7,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	7,	TS_MEETS,	15 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonEatFromMachine[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	8 },
};


static const STaskStep gasPersonGoToBed[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bed,	TIDY_NONE,	0,	2 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	480 },
};


static const STaskStep gasPersonToilet[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	4 },
};


static const STaskStep gasPersonShower[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bare,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	10 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonBathe[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bare,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	25 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonWashDressed[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	6 },
};


static const STaskStep gasPersonTelevision[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	60 },
};


static const STaskStep gasPersonRead[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_FREES,	1 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	45 },
};


static const STaskStep gasPersonMusic[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_FREES,	1 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	30 },
};


static const STaskStep gasPersonTerminal[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	50 },
};


static const STaskStep gasPersonPlayOnFloor[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_LAST,	30 },
};


static const STaskStep gasPersonSitAbout[] =
{
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	12 },
};


static const STaskStep gasPersonSmoke[] =
{
	{ TA_Go,	PAT_Outside,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Leaning, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	7 },
	{ PAC_Smoked,	AT_Here,	PERSON_POSE(CPO_Leaning, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonDressForHome[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Home,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonDressForStreet[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Street,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonDressForPost[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_DressForPost,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonWork[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	50 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonStudy[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	900 },
};


static const STaskStep gasPersonEscort[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFetch[] =
{
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL | TS_LAST,	40 },
};


static const STaskStep gasPersonShop[] =
{
	{ TA_Go,	PAT_Shop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Buy,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	0,	12 },
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ PAC_Unpack,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	3 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonRubbish[] =
{
	{ TA_Go,	PAT_Bin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_EmptyBin,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Bins,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_Sack,	0,	5,	TS_LAST,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonLaundry[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Gather,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Washer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	6,	0,	3 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	6,	TS_LONG,	30 },
	{ PAC_Washed,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonTidy[] =
{
	{ TA_Go,	PAT_Litter,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_PickUp,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Bin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Litter,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonWorkAtDesk[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	55 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonRounds[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	25 },
};


static const STaskStep gasPersonNapAtPost[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	25 },
	{ CAC_Rested,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFindWork[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	150 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ PAC_AskForWork,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


const STaskKind gasPersonTasks[PTA_Num] =
{
	{ "eating at home",	TASK_STEPS(gasPersonEatAtHome) },
	{ "eating out",	TASK_STEPS(gasPersonEatOut) },
	{ "eating from a machine",	TASK_STEPS(gasPersonEatFromMachine) },
	{ "in bed",	TASK_STEPS(gasPersonGoToBed) },
	{ "on the toilet",	TASK_STEPS(gasPersonToilet) },
	{ "in the shower",	TASK_STEPS(gasPersonShower) },
	{ "in the bath",	TASK_STEPS(gasPersonBathe) },
	{ "washing",	TASK_STEPS(gasPersonWashDressed) },
	{ "watching television",	TASK_STEPS(gasPersonTelevision) },
	{ "reading",	TASK_STEPS(gasPersonRead) },
	{ "listening to music",	TASK_STEPS(gasPersonMusic) },
	{ "at the terminal",	TASK_STEPS(gasPersonTerminal) },
	{ "playing on the floor",	TASK_STEPS(gasPersonPlayOnFloor) },
	{ "sitting about",	TASK_STEPS(gasPersonSitAbout) },
	{ "having a smoke",	TASK_STEPS(gasPersonSmoke) },
	{ "changing",	TASK_STEPS(gasPersonDressForHome) },
	{ "dressing to go out",	TASK_STEPS(gasPersonDressForStreet) },
	{ "getting ready to go",	TASK_STEPS(gasPersonDressForPost) },
	{ "at work",	TASK_STEPS(gasPersonWork) },
	{ "at school",	TASK_STEPS(gasPersonStudy) },
	{ "taking someone to school",	TASK_STEPS(gasPersonEscort) },
	{ "fetching someone from school",	TASK_STEPS(gasPersonFetch) },
	{ "shopping for food",	TASK_STEPS(gasPersonShop) },
	{ "taking the rubbish out",	TASK_STEPS(gasPersonRubbish) },
	{ "doing the washing",	TASK_STEPS(gasPersonLaundry) },
	{ "tidying up",	TASK_STEPS(gasPersonTidy) },
	{ "at their desk",	TASK_STEPS(gasPersonWorkAtDesk) },
	{ "doing the rounds",	TASK_STEPS(gasPersonRounds) },
	{ "napping at work",	TASK_STEPS(gasPersonNapAtPost) },
	{ "looking for work",	TASK_STEPS(gasPersonFindWork) },
};


//////////////////////////////////////////////////////////////////////////
//
// What a post can be for.
//
//////////////////////////////////////////////////////////////////////////
bool IsWorkTask(uint16 uiTask)
{
	return (uiTask == PTA_Work) || (uiTask == PTA_WorkAtDesk) || (uiTask == PTA_Rounds);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it takes them out of doors, so that they dress for it.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskOutdoors(uint16 uiTask)
{
	switch (uiTask)
	{
	case PTA_EatOut:
	case PTA_Work:
	case PTA_WorkAtDesk:
	case PTA_Rounds:
	case PTA_FindWork:
	case PTA_Study:
	case PTA_Escort:
	case PTA_Fetch:
	case PTA_Shop:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's done as they are when they've come from bed or from washing.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskUndressed(uint16 uiTask)
{
	switch (uiTask)
	{
	case PTA_GoToBed:
	case PTA_Toilet:
	case PTA_Shower:
	case PTA_Bathe:
	case PTA_DressForHome:
	case PTA_DressForStreet:
	case PTA_DressForPost:
	case CTA_Doze:
	case CTA_Leave:
	case CTA_Tend:
		return true;
	default:
		return false;
	}
}

