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
#include "CreatureNeeds.h"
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


//They keep their place at the counter until they're done.
static const STaskStep gasPersonEatAtStall[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_Serve,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	5,	TS_MEETS,	10 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonEatAtPost[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	8 },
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
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	50 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },	//A break.
};


static const STaskStep gasPersonEscort[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFetch[] =
{
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL,	40 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonShop[] =
{
	{ TA_Go,	PAT_Goods,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	7 },
	{ TA_Go,	PAT_Shop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Buy,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	0,	5 },
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ PAC_Unpack,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	3 },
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
	{ TA_Go,	PAT_Washer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	9,	0,	3 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	9,	TS_LONG,	30 },
	{ TA_Go,	PAT_Washer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Washed,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	9,	TS_LAST,	2 },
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


static const STaskStep gasPersonDrink[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	20 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_ServeDrink,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_FREES,	1 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	9,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	9,	TS_MEETS,	18 },
	{ PAC_Mix,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	9,	0,	4 },
	{ PAC_Drank,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	9,	0,	14 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Drink,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonPlayCards[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	25 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	20 },
	{ PAC_Cards,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonPlayMachine[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	16 },
};


static const STaskStep gasPersonDance[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	6 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Leaning, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ PAC_Mix,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	5 },
};


static const STaskStep gasPersonSing[] =
{
	{ TA_Go,	PAT_Till,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	18 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	10 },
};


static const STaskStep gasPersonBatheOut[] =
{
	{ TA_Go,	PAT_Till,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Locker,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	TIDY_NONE,	0,	3 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	8,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bare,	7,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	7,	TS_MEETS,	35 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	8,	TS_FREES,	1 },
	{ TA_Go,	PAT_Locker,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Street,	TIDY_NONE,	TS_LAST,	4 },
};


static const STaskStep gasPersonShowerOut[] =
{
	{ TA_Go,	PAT_Till,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Locker,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	TIDY_NONE,	0,	3 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	8,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bare,	7,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	7,	TS_MEETS,	12 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Wash,	8,	TS_FREES,	1 },
	{ TA_Go,	PAT_Locker,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Street,	TIDY_NONE,	TS_LAST,	4 },
};


static const STaskStep gasPersonHaircut[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	30 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	20 },
};


static const STaskStep gasPersonSeeMedic[] =
{
	{ TA_Go,	PAT_Till,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	60 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	20 },
	{ PAC_Treated,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonBuyMedicine[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_Medicine,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonPawn[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_FetchThing,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	6,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	6,	0,	5 },
	{ PAC_Pawn,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	1 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonSellStolen[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_FetchThing,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	6,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	6,	0,	5 },
	{ PAC_SellStolen,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	1 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonRedeem[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ PAC_Redeem,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_FREES,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBuyThing[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ PAC_BuyThing,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_FREES,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonTakeFind[] =
{
	{ TA_Go,	PAT_Find,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeFind,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	4,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	4,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonHandIn[] =
{
	{ TA_Go,	PAT_Find,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeFind,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Police,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	5,	0,	5 },
	{ PAC_HandIn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	1 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFetchLost[] =
{
	{ TA_Go,	PAT_Police,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ PAC_FetchLost,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonThrowOut[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_FetchOut,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_Bins,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	4,	0,	0 },
	{ PAC_ThrowOut,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	4,	TS_LAST,	1 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonTakeThing[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_FetchTheirs,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_TheirHome,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	5,	0,	3 },
	{ PAC_GiveThing,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	1 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBorrowThing[] =
{
	{ TA_Go,	PAT_TheirHome,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ PAC_BorrowThing,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonMend[] =
{
	{ TA_Go,	PAT_Broken,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	5 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	20 },
	{ PAC_Mend,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonBank[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_ARRIVES,	0 },
	{ PAC_FetchCash,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ PAC_Bank,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonSellCar[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ PAC_SellCar,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonBuyCar[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	12 },
	{ PAC_BuyCar,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_FREES,	2 },
	{ TA_Go,	PAT_Outside,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBorrowMoney[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	12 },
	{ PAC_Borrow,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonHangAbout[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Leaning, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Leaning, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	10 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	6 },
};


static const STaskStep gasPersonLieInWard[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Bed,	TIDY_NONE,	0,	2 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	5,	TS_LONG,	300 },
	{ PAC_Treated,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	5,	0,	2 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Street,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonPray[] =
{
	{ TA_Go,	PAT_Till,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	14 },
	{ PAC_Prayed,	AT_Offer,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonTakeBaby[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeUp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	4,	TS_HOLDS,	0 },
	{ PAC_SetDown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS | TS_LAST,	2 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS,	0 },
	{ PAC_SetDown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS | TS_LAST,	1 },
};


static const STaskStep gasPersonFetchBaby[] =
{
	{ TA_Go,	PAT_TheirPost,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeUp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	4,	TS_HOLDS,	0 },
	{ PAC_SetDown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS | TS_LAST,	1 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS,	0 },
	{ PAC_SetDown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_HOLDS | TS_LAST,	1 },
};


static const STaskStep gasPersonPatrol[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Beat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	3 },
	{ TA_Go,	PAT_Beat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	4 },
	{ TA_Go,	PAT_Beat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	3 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	15 },
};


static const STaskStep gasPersonPickPocket[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_PickPocket,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	CAT_Safe,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonMug[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_HoldUp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ PAC_Rob,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	6,	0,	0 },
	{ PAC_PutAway,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	6,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonHandOver[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	6 },
	{ TA_Go,	CAT_Safe,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonShopTheft[] =
{
	{ TA_Go,	PAT_Crime,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	3 },		//Until nobody looks.
	{ PAC_TakeUnpaid,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	5,	0,	0 },
	{ PAC_Stow,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonRunAfter[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonBurgle[] =
{
	{ TA_Go,	PAT_ByDoor,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL,	25 },		//Until whoever looks out is there,
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	2 },		//and nobody looks.
	{ PAC_OpenUp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_Crime,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ PAC_Ransack,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Stow,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	9,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonStealCar[] =
{
	{ TA_Go,	PAT_Crime,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	2 },		//Until nobody looks.
	{ PAC_TakeCar,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_JoyRide,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_LeaveCar,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonFetchCar[] =
{
	{ TA_Go,	PAT_OwnCar,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeCarBack,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_Outside,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonGetDown[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	8 },
};


static const STaskStep gasPersonAim[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonStunned[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	4 },
};


static const STaskStep gasPersonHoldOut[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	240 },
};


static const STaskStep gasPersonGiveUp[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	240 },
};


static const STaskStep gasPersonKeepBack[] =
{
	{ TA_Go,	PAT_Back,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	240 },
};


static const STaskStep gasPersonKeepStreets[] =
{
	{ TA_Go,	PAT_Corner,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	90 },
};


static const STaskStep gasPersonProtection[] =
{
	{ TA_Go,	PAT_Crime,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ PAC_Protection,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonAvenge[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Avenge,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonJob[] =
{
	{ TA_Go,	PAT_ByJob,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	180 },		//Until they're all there.
	{ TA_Go,	PAT_InJob,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	60 },		//Until they've what they came for.
	{ TA_Go,	PAT_JobCar,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	9,	TS_LONG | TS_UNTIL,	40 },		//Until whoever drives has it open.
	{ TA_Go,	PAT_GetAway,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Stow,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	9,	TS_LAST,	2 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonJobOutside[] =
{
	{ TA_Go,	PAT_ByJob,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	180 },
	{ TA_Go,	PAT_GetAway,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonJobDrive[] =
{
	{ TA_Go,	PAT_JobCar,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_JobCar,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_GetAway,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },		//Near where it's done.
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	180 },
	{ TA_Go,	PAT_GetAway,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonJobWatch[] =
{
	{ TA_Go,	PAT_ByJob,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	50 },
};


static const STaskStep gasPersonGoAlong[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL,	60 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonSitAlong[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatByThem,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_SatAlong,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL,	90 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonEatSent[] =
{
	{ PAC_TakeSent,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	7,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	7,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	7,	TS_LONG,	20 },
	{ PAC_EatenSent,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	7,	0,	0 },
	{ TA_Use,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_Food,	0,	7,	0,	0 },
	{ PAC_Litter,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


//At their desk if that's where they work.
static const STaskStep gasPersonEatLunch[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	9 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonHeldUp[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	30 },
};


static const STaskStep gasPersonAskRound[] =
{
	{ TA_Go,	PAT_Asked,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ PAC_Ask,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonEnforce[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	240 },
};


static const STaskStep gasPersonLookOut[] =
{
	{ TA_Go,	PAT_ByDoor,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	90 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFight[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Hit,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	20 },
	{ TA_Go,	CAT_Safe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonFightBack[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	20 },
};


//They have hold of them until it's over.
static const STaskStep gasPersonPart[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	20 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	2 },
};


static const STaskStep gasPersonTellPolice[] =
{
	{ TA_Go,	PAT_Phone,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ PAC_Tell,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonArrest[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Catch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Cell,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonArrestIdly[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Catch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Cell,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	3 },
};


static const STaskStep gasPersonRestInBed[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Lying, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	45 },
};
static const STaskStep gasPersonSeekOut[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatByThem,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	15 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonKeepCompany[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	15 },
};
static const STaskStep gasPersonVisit[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatByThem,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	25 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonJoinMeal[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Take,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_Food,	0,	TIDY_NONE,	TS_FREES,	0 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	8,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	8,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	8,	TS_LONG,	9 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	8,	TS_MEETS | TS_LONG,	20 },
	{ TA_Use,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_Food,	0,	8,	0,	0 },
	{ PAC_Litter,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonPlayWith[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonSeeToBed[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	10 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonSitOutside[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	20 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_LAST,	15 },
};
static const STaskStep gasPersonMoveHome[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	10 },
	{ PAC_Pack,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_NewHome,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	7,	0,	0 },
	{ PAC_MoveIn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	7,	0,	0 },
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	7,	0,	0 },
	{ PAC_Unpack,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	7,	TS_LAST,	3 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonMeetUp[] =
{
	{ TA_Go,	PAT_Meeting,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	90 },
};
static const STaskStep gasPersonAwaitWork[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	8 },
};
static const STaskStep gasPersonStroll[] =
{
	{ TA_Go,	PAT_Stroll,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	6 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonPlayOutside[] =
{
	{ TA_Go,	PAT_Yard,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	6 },
	{ TA_Go,	PAT_Yard,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	3 },
	{ TA_Go,	PAT_Yard,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	8 },
	{ TA_Go,	PAT_Yard,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	4 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBeHeld[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Cell,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


static const STaskStep gasPersonPrisonSleep[] =
{
	{ TA_Go,	PAT_Cell,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


static const STaskStep gasPersonInPrisonCell[] =
{
	{ TA_Go,	PAT_Cell,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_UNTIL,	15 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	45 },
};


static const STaskStep gasPersonPrisonEat[] =
{
	{ TA_Go,	PAT_PrisonSeat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	40 },
};


static const STaskStep gasPersonPrisonYard[] =
{
	{ TA_Go,	PAT_PrisonYard,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	45 },
};


static const STaskStep gasPersonPrisonVisited[] =
{
	{ TA_Go,	PAT_BoothInside,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	60 },
};


static const STaskStep gasPersonVisitPrison[] =
{
	{ TA_Go,	PAT_Booth,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	30 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	25 },
	{ PAC_EndVisit,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


const STaskKind gsPersonSeekOut = { "with someone", TASK_STEPS(gasPersonSeekOut) };


//The crate's full on the way out, and empty on the way back.
static const STaskStep gasPersonDeliver[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Load,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	13,	0,	0 },
	{ PAC_Deliver,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	13,	0,	8 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	13,	0,	6 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	13,	0,	0 },
	{ PAC_Deliver,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	13,	0,	8 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	13,	0,	6 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	13,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	13,	0,	4 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	30 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonCollect[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Collect,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	6 },
	{ TA_Go,	PAT_Vehicle,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	17,	0,	6 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Collect,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	6 },
	{ TA_Go,	PAT_Vehicle,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Collect,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	6 },
	{ TA_Go,	PAT_Vehicle,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	17,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	30 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonPatrolFar[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_FarBeat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ TA_Go,	PAT_FarBeat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Go,	PAT_FarBeat,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	15 },
};


//They wait until somebody's called for them, state 0, and then for whoever that is to be beside them, state 1.
static const STaskStep gasPersonDriveFares[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	30 },
	{ TA_Go,	PAT_Fare,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	1,	TIDY_NONE,	TS_LONG | TS_UNTIL,	90 },
	{ PAC_TakeFare,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_FareTo,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


//They run there and back, with a stretcher from when they've come to whoever it's for.
static const STaskStep gasPersonDriveAmbulance[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	30 },
	{ TA_Go,	PAT_Fare,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	1,	TIDY_NONE,	TS_LONG | TS_UNTIL,	30 },
	{ PAC_TakeFare,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_FareTo,	PERSON_POSE(CPO_Running, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_PutDown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonAwaitAmbulance[] =
{
	{ TA_Go,	PAT_Lift,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	PAT_Lift,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	360 },
};


static const STaskStep gasPersonCallAmbulance[] =
{
	{ TA_Go,	PAT_Phone,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ PAC_CallHelp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonCallAndAwait[] =
{
	{ TA_Go,	PAT_Phone,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ PAC_CallHelp,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Lift,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	PAT_Lift,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	360 },
};


static const STaskStep gasPersonBeCarried[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


static const STaskStep gasPersonBusk[] =
{
	{ TA_Go,	PAT_Pitch,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	90 },
};


static const STaskStep gasPersonTakeTrain[] =
{
	{ TA_Go,	PAT_Station,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	600 },
};


//On their feet all day, but for something to eat.
static const STaskStep gasPersonAtStation[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


//They wait until there's a bus for them, and whoever knows where that is says when they've it and when they haven't any more.
static const STaskStep gasPersonDriveBus[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_BusStop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


//Two crates, one after the other.  Whoever breaks off puts down what they have.
static const STaskStep gasPersonHaul[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Load,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	12,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	12,	0,	4 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Load,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	12,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	12,	0,	4 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	15 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonAwaitLift[] =
{
	{ TA_Go,	PAT_Lift,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	360 },
};


//They've what they need with them, and run from there to whoever's down.
static const STaskStep gasPersonStandReady[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	40 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Leaning, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	50 },
};


static const STaskStep gasPersonLieHurt[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	600 },
};


static const STaskStep gasPersonGiveAid[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Aid,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	600 },
};


static const STaskStep gasPersonBeHealed[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	1300 },
	{ PAC_Healed,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBeDead[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Lying, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	900 },
};


static const STaskStep gasPersonStandBy[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Cover,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	720 },
};


//They wait for whoever sees them off, and go without if nobody's come.
static const STaskStep gasPersonLeaveTown[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	120 },
	{ TA_Go,	PAT_Station,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ PAC_LeaveTown,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonSeeOff[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Go,	PAT_Station,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	12 },
};


static const STaskStep gasPersonComeToLive[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	2,	TS_LONG,	3 },
	{ TA_Go,	CAT_Home,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	2,	0,	0 },
	{ PAC_Unpack,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	4 },
};


static const STaskStep gasPersonMourn[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Mourned,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	180 },
};


static const STaskStep gasPersonHold[] =
{
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Hold,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Embracing),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Embracing),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonBeComforted[] =
{
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Embracing),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	9 },
};


static const STaskStep gasPersonGrieve[] =
{
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	40 },
};


static const STaskStep gasPersonBringMeal[] =
{
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_FetchMeal,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_TheirHome,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_GiveMeal,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	9,	0,	3 },
	{ TA_Go,	CAT_Them,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatByThem,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	30 },
	{ CAC_Together,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonDressToMourn[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Dress,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	PDR_Mourning,	TIDY_NONE,	TS_LAST,	3 },
};


//They wait for whoever else comes, and go once it's over.
static const STaskStep gasPersonFarewell[] =
{
	{ TA_Go,	PAT_Rest,	PERSON_POSE(CPO_Dawdling, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	240 },
	{ PAC_SaidFarewell,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonLayFlowers[] =
{
	{ TA_Go,	PAT_Spot,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_LayFlowers,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	2 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	12 },
};


static const STaskStep gasPersonRemember[] =
{
	{ TA_Go,	PAT_Rest,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	0,	14 },
	{ PAC_Remembered,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Folded),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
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
	{ "having a drink",	TASK_STEPS(gasPersonDrink) },
	{ "playing cards",	TASK_STEPS(gasPersonPlayCards) },
	{ "at a games machine",	TASK_STEPS(gasPersonPlayMachine) },
	{ "dancing",	TASK_STEPS(gasPersonDance) },
	{ "singing",	TASK_STEPS(gasPersonSing) },
	{ "at the bathhouse",	TASK_STEPS(gasPersonBatheOut) },
	{ "showering at the bathhouse",	TASK_STEPS(gasPersonShowerOut) },
	{ "having their hair cut",	TASK_STEPS(gasPersonHaircut) },
	{ "seeing a medic",	TASK_STEPS(gasPersonSeeMedic) },
	{ "buying medicine",	TASK_STEPS(gasPersonBuyMedicine) },
	{ "pawning something",	TASK_STEPS(gasPersonPawn) },
	{ "borrowing money",	TASK_STEPS(gasPersonBorrowMoney) },
	{ "hanging about",	TASK_STEPS(gasPersonHangAbout) },
	{ "in a hospital bed",	TASK_STEPS(gasPersonLieInWard) },
	{ "at prayer",	TASK_STEPS(gasPersonPray) },
	{ "taking a baby to the nursery",	TASK_STEPS(gasPersonTakeBaby) },
	{ "fetching a baby from the nursery",	TASK_STEPS(gasPersonFetchBaby) },
	{ "on patrol",	TASK_STEPS(gasPersonPatrol) },
	{ "picking somebody's pocket",	TASK_STEPS(gasPersonPickPocket) },
	{ "fighting",	TASK_STEPS(gasPersonFight) },
	{ "fighting back",	TASK_STEPS(gasPersonFightBack) },
	{ "telling the police",	TASK_STEPS(gasPersonTellPolice) },
	{ "after somebody who's wanted",	TASK_STEPS(gasPersonArrest) },
	{ "held by the police",	TASK_STEPS(gasPersonBeHeld) },
	{ "after somebody who's wanted, in no hurry",	TASK_STEPS(gasPersonArrestIdly) },
	{ "in bed with a book",	TASK_STEPS(gasPersonRestInBed) },
	{ "with someone",	TASK_STEPS(gasPersonKeepCompany) },
	{ "visiting",	TASK_STEPS(gasPersonVisit) },
	{ "eating at home",	TASK_STEPS(gasPersonJoinMeal) },
	{ "playing",	TASK_STEPS(gasPersonPlayWith) },
	{ "putting someone to bed",	TASK_STEPS(gasPersonSeeToBed) },
	{ "sitting on a bench",	TASK_STEPS(gasPersonSitOutside) },
	{ "out for a walk",	TASK_STEPS(gasPersonStroll) },
	{ "playing outside",	TASK_STEPS(gasPersonPlayOutside) },
	{ "pulling them apart",	TASK_STEPS(gasPersonPart) },
	{ "eating at a stall",	TASK_STEPS(gasPersonEatAtStall) },
	{ "eating at work",	TASK_STEPS(gasPersonEatAtPost) },
	{ "moving house",	TASK_STEPS(gasPersonMoveHome) },
	{ "waiting to start work",	TASK_STEPS(gasPersonAwaitWork) },
	{ "meeting up",	TASK_STEPS(gasPersonMeetUp) },
	{ "getting back what they pawned",	TASK_STEPS(gasPersonRedeem) },
	{ "out buying something",	TASK_STEPS(gasPersonBuyThing) },
	{ "going to the bank",	TASK_STEPS(gasPersonBank) },
	{ "delivering",	TASK_STEPS(gasPersonDeliver) },
	{ "collecting rubbish",	TASK_STEPS(gasPersonCollect) },
	{ "patrolling by car",	TASK_STEPS(gasPersonPatrolFar) },
	{ "driving a taxi",	TASK_STEPS(gasPersonDriveFares) },
	{ "driving an ambulance",	TASK_STEPS(gasPersonDriveAmbulance) },
	{ "waiting for a lift",	TASK_STEPS(gasPersonAwaitLift) },
	{ "selling a car",	TASK_STEPS(gasPersonSellCar) },
	{ "buying a car",	TASK_STEPS(gasPersonBuyCar) },
	{ "taking what they found",	TASK_STEPS(gasPersonTakeFind) },
	{ "handing in what they found",	TASK_STEPS(gasPersonHandIn) },
	{ "getting back what they lost",	TASK_STEPS(gasPersonFetchLost) },
	{ "throwing something out",	TASK_STEPS(gasPersonThrowOut) },
	{ "taking something to somebody",	TASK_STEPS(gasPersonTakeThing) },
	{ "borrowing something",	TASK_STEPS(gasPersonBorrowThing) },
	{ "mending something",	TASK_STEPS(gasPersonMend) },
	{ "waiting for an ambulance",	TASK_STEPS(gasPersonAwaitAmbulance) },
	{ "carried on a stretcher",	TASK_STEPS(gasPersonBeCarried) },
	{ "calling an ambulance for somebody",	TASK_STEPS(gasPersonCallAmbulance) },
	{ "calling an ambulance",	TASK_STEPS(gasPersonCallAndAwait) },
	{ "ready to help",	TASK_STEPS(gasPersonStandReady) },
	{ "badly hurt",	TASK_STEPS(gasPersonLieHurt) },
	{ "giving first aid",	TASK_STEPS(gasPersonGiveAid) },
	{ "healing in a tank",	TASK_STEPS(gasPersonBeHealed) },
	{ "dead",	TASK_STEPS(gasPersonBeDead) },
	{ "seeing to somebody who has died",	TASK_STEPS(gasPersonStandBy) },
	{ "leaving the city",	TASK_STEPS(gasPersonLeaveTown) },
	{ "seeing somebody off",	TASK_STEPS(gasPersonSeeOff) },
	{ "coming to live here",	TASK_STEPS(gasPersonComeToLive) },
	{ "with somebody who has died",	TASK_STEPS(gasPersonMourn) },
	{ "holding somebody",	TASK_STEPS(gasPersonHold) },
	{ "being held",	TASK_STEPS(gasPersonBeComforted) },
	{ "grieving",	TASK_STEPS(gasPersonGrieve) },
	{ "bringing somebody a meal",	TASK_STEPS(gasPersonBringMeal) },
	{ "dressing to mourn",	TASK_STEPS(gasPersonDressToMourn) },
	{ "saying farewell",	TASK_STEPS(gasPersonFarewell) },
	{ "laying flowers",	TASK_STEPS(gasPersonLayFlowers) },
	{ "remembering somebody",	TASK_STEPS(gasPersonRemember) },
	{ "driving a bus",	TASK_STEPS(gasPersonDriveBus) },
	{ "moving goods",	TASK_STEPS(gasPersonHaul) },
	{ "selling tickets",	TASK_STEPS(gasPersonAtStation) },
	{ "minding a platform",	TASK_STEPS(gasPersonAtStation) },
	{ "going home by train",	TASK_STEPS(gasPersonTakeTrain) },
	{ "singing for coins",	TASK_STEPS(gasPersonBusk) },
	{ "robbing somebody",	TASK_STEPS(gasPersonMug) },
	{ "being robbed",	TASK_STEPS(gasPersonHandOver) },
	{ "taking something from a shop",	TASK_STEPS(gasPersonShopTheft) },
	{ "running after a thief",	TASK_STEPS(gasPersonRunAfter) },
	{ "breaking in somewhere",	TASK_STEPS(gasPersonBurgle) },
	{ "on the look-out",	TASK_STEPS(gasPersonLookOut) },
	{ "selling what they stole",	TASK_STEPS(gasPersonSellStolen) },
	{ "asleep in prison",	TASK_STEPS(gasPersonPrisonSleep) },
	{ "in their cell in prison",	TASK_STEPS(gasPersonInPrisonCell) },
	{ "eating in prison",	TASK_STEPS(gasPersonPrisonEat) },
	{ "in the prison yard",	TASK_STEPS(gasPersonPrisonYard) },
	{ "talking with a visitor in prison",	TASK_STEPS(gasPersonPrisonVisited) },
	{ "visiting somebody in prison",	TASK_STEPS(gasPersonVisitPrison) },
	{ "stealing a car",	TASK_STEPS(gasPersonStealCar) },
	{ "fetching their car",	TASK_STEPS(gasPersonFetchCar) },
	{ "down, while somebody shoots",	TASK_STEPS(gasPersonGetDown) },
	{ "pointing a gun at somebody",	TASK_STEPS(gasPersonAim) },
	{ "knocked down",	TASK_STEPS(gasPersonStunned) },
	{ "holding out against the police",	TASK_STEPS(gasPersonHoldOut) },
	{ "giving up to the police",	TASK_STEPS(gasPersonGiveUp) },
	{ "keeping back from somebody with a gun",	TASK_STEPS(gasPersonKeepBack) },
	{ "coming for somebody with a gun",	TASK_STEPS(gasPersonEnforce) },
	{ "about with their gang",	TASK_STEPS(gasPersonKeepStreets) },
	{ "asking a shop for money",	TASK_STEPS(gasPersonProtection) },
	{ "paying somebody back",	TASK_STEPS(gasPersonAvenge) },
	{ "asking round",	TASK_STEPS(gasPersonAskRound) },
	{ "robbing somewhere with others",	TASK_STEPS(gasPersonJob) },
	{ "looking out for the others",	TASK_STEPS(gasPersonJobOutside) },
	{ "waiting with a car",	TASK_STEPS(gasPersonJobDrive) },
	{ "held up",	TASK_STEPS(gasPersonHeldUp) },
	{ "watching a bank",	TASK_STEPS(gasPersonJobWatch) },
	{ "out with a parent",	TASK_STEPS(gasPersonGoAlong) },
	{ "eating what they sent for",	TASK_STEPS(gasPersonEatSent) },
	{ "sitting with a parent",	TASK_STEPS(gasPersonSitAlong) },
	{ "eating lunch",	TASK_STEPS(gasPersonEatLunch) },
};


//////////////////////////////////////////////////////////////////////////
//
// What a post can be for.
//
//////////////////////////////////////////////////////////////////////////
bool IsWorkTask(uint16 uiTask)
{
	return (uiTask == PTA_Work) || (uiTask == PTA_WorkAtDesk) || (uiTask == PTA_Rounds) || (uiTask == PTA_Haul) || (uiTask == PTA_Patrol) || (uiTask == PTA_StandReady) || IsStationTask(uiTask) || IsDriverTask(uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// Out for most of the day with what they drive for their work.
//
//////////////////////////////////////////////////////////////////////////
bool IsDriverTask(uint16 uiTask) { return (uiTask == PTA_Deliver) || (uiTask == PTA_Collect) || (uiTask == PTA_PatrolFar) || (uiTask == PTA_DriveBus) || IsFareTask(uiTask); }
bool IsFareTask(uint16 uiTask) { return (uiTask == PTA_DriveTaxi) || (uiTask == PTA_DriveAmbulance); }
bool IsStationTask(uint16 uiTask) { return (uiTask == PTA_SellTickets) || (uiTask == PTA_MindPlatform); }


//////////////////////////////////////////////////////////////////////////
//
// At the wardrobe, before they do anything else.
//
//////////////////////////////////////////////////////////////////////////
bool IsDressTask(uint16 uiTask) { return (uiTask == PTA_DressForHome) || (uiTask == PTA_DressForStreet) || (uiTask == PTA_DressForPost) || (uiTask == PTA_DressToMourn); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing to do, on their feet or sitting about.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskIdle(uint16 uiTask) { return (uiTask == CTA_Linger) || (uiTask == PTA_SitAbout); }


//////////////////////////////////////////////////////////////////////////
//
// Or lying on their bed: the three that somebody with nothing to do is given.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskAtRest(uint16 uiTask) { return IsTaskIdle(uiTask) || (uiTask == PTA_RestInBed); }


//////////////////////////////////////////////////////////////////////////
//
// By an officer, whichever way they go about it.
//
//////////////////////////////////////////////////////////////////////////
bool IsAwaitingAmbulanceTask(uint16 uiTask) { return (uiTask == PTA_AwaitAmbulance) || (uiTask == PTA_CallAndAwait); }
bool IsArrestTask(uint16 uiTask) { return (uiTask == PTA_Arrest) || (uiTask == PTA_ArrestIdly); }
bool IsStandTask(uint16 uiTask) { return (uiTask == PTA_HoldOut) || (uiTask == PTA_GiveUp) || (uiTask == PTA_KeepBack) || (uiTask == PTA_Enforce); }
bool IsDressOfLaw(uint8 uiDress) { return (uiDress == PDR_Police) || (uiDress == PDR_Enforcer); }


//////////////////////////////////////////////////////////////////////////
//
// What's worn out of doors or at work, and not at home, for bed or for washing.
//
//////////////////////////////////////////////////////////////////////////
bool IsDressForOut(uint8 uiDress) { return (uiDress < PDR_Home) || (uiDress >= PDR_Prisoner); }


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
	case PTA_EatLunch:
	case PTA_Work:
	case PTA_WorkAtDesk:
	case PTA_Rounds:
	case PTA_Haul:
	case PTA_FindWork:
	case PTA_Study:
	case PTA_Escort:
	case PTA_Fetch:
	case PTA_Shop:
	case PTA_Laundry:
	case PTA_Drink:
	case PTA_PlayCards:
	case PTA_PlayMachine:
	case PTA_Dance:
	case PTA_Sing:
	case PTA_BatheOut:
	case PTA_ShowerOut:
	case PTA_Haircut:
	case PTA_SeeMedic:
	case PTA_BuyMedicine:
	case PTA_Pawn:
	case PTA_SellStolen:
	case PTA_BorrowMoney:
	case PTA_HangAbout:
	case PTA_LieInWard:
	case PTA_Pray:
	case PTA_TakeBaby:
	case PTA_FetchBaby:
	case PTA_Patrol:
	case PTA_Arrest:
	case PTA_ArrestIdly:
	case PTA_BeHeld:
	case PTA_SitOutside:
	case PTA_Stroll:
	case PTA_PlayOutside:
	case PTA_EatAtStall:
	case PTA_MoveHome:
	case PTA_AwaitWork:
	case PTA_MeetUp:
	case PTA_Redeem:
	case PTA_BuyThing:
	case PTA_Bank:
	case PTA_Deliver:
	case PTA_Collect:
	case PTA_PatrolFar:
	case PTA_DriveTaxi:
	case PTA_DriveAmbulance:
	case PTA_AwaitLift:
	case PTA_SellCar:
	case PTA_BuyCar:
	case PTA_TakeFind:
	case PTA_HandIn:
	case PTA_FetchLost:
	case PTA_ThrowOut:
	case PTA_TakeThing:
	case PTA_BorrowThing:
	case PTA_Mend:
	case PTA_StandReady:
	case PTA_GiveAid:
	case PTA_StandBy:
	case PTA_SeeOff:
	case PTA_ComeToLive:
	case PTA_Mourn:
	case PTA_BringMeal:
	case PTA_Farewell:
	case PTA_LayFlowers:
	case PTA_Remember:
	case PTA_DriveBus:
	case PTA_SellTickets:
	case PTA_MindPlatform:
	case PTA_TakeTrain:
	case PTA_Busk:
	case PTA_Mug:
	case PTA_ShopTheft:
	case PTA_RunAfter:
	case PTA_Burgle:
	case PTA_LookOut:
	case PTA_PrisonSleep:
	case PTA_InPrisonCell:
	case PTA_PrisonEat:
	case PTA_PrisonYard:
	case PTA_PrisonVisited:
	case PTA_VisitPrison:
	case PTA_StealCar:
	case PTA_FetchCar:
	case PTA_KeepBack:
	case PTA_Enforce:
	case PTA_KeepStreets:
	case PTA_Protection:
	case PTA_Avenge:
	case PTA_AskRound:
	case PTA_Job:
	case PTA_JobOutside:
	case PTA_JobDrive:
	case PTA_HeldUp:
	case PTA_JobWatch:
	case PTA_GoAlong:
	case PTA_SitAlong:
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
	case PTA_RestInBed:
	case PTA_AwaitAmbulance:
	case PTA_BeCarried:
	case PTA_CallAmbulance:
	case PTA_CallAndAwait:
	case PTA_LieHurt:
	case PTA_GetDown:
	case PTA_Aim:
	case PTA_Stunned:
	case PTA_HoldOut:
	case PTA_GiveUp:
	case PTA_BeHealed:
	case PTA_BeDead:
	case PTA_LeaveTown:
	case PTA_Toilet:
	case PTA_Shower:
	case PTA_Bathe:
	case PTA_DressForHome:
	case PTA_DressForStreet:
	case PTA_DressForPost:
	case PTA_DressToMourn:
	case PTA_Hold:
	case PTA_BeComforted:
	case CTA_Doze:
	case CTA_Leave:
	case CTA_Tend:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's more fun with friends, and for those who like noise.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskSocial(uint16 uiTask)
{
	switch (uiTask)
	{
	case PTA_Drink:
	case PTA_PlayCards:
	case PTA_PlayMachine:
	case PTA_Dance:
	case PTA_Sing:
	case PTA_HangAbout:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's for someone as old as that.  Whoever's younger is seen to by those
// they live with.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskForAge(uint16 uiTask, uint8 uiAge)
{
	switch (uiTask)
	{
	case PTA_HangAbout:
		return uiAge == CAG_Teen;
	case PTA_PlayOnFloor:
	case PTA_PlayOutside:
	case PTA_GoAlong:
	case PTA_SitAlong:
		return uiAge == CAG_Child;
	case PTA_Drink:
	case PTA_PlayCards:
	case PTA_Dance:
	case PTA_BatheOut:
	case PTA_ShowerOut:
	case PTA_Pawn:
	case PTA_SellStolen:
	case PTA_Redeem:
	case PTA_BuyThing:
	case PTA_Bank:
	case PTA_SellCar:
	case PTA_BuyCar:
	case PTA_BorrowMoney:
		return uiAge >= CAG_Grown;
	case PTA_PlayMachine:
	case PTA_Sing:
	case PTA_Haircut:
	case PTA_SeeMedic:
	case PTA_BuyMedicine:
	case PTA_LieInWard:
	case PTA_Pray:
		return uiAge >= CAG_Teen;
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The task that offers of it are of, where one offer's for more than one.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetTaskOffered(uint16 uiTask) { return (uint16)(((uiTask == PTA_Redeem) || (uiTask == PTA_SellStolen)) ? (uint16)PTA_Pawn : ((uiTask == PTA_SellCar) ? (uint16)PTA_BuyCar : uiTask)); }
bool IsCarTask(uint16 uiTask) { return (uiTask == PTA_SellCar) || (uiTask == PTA_BuyCar); }		//At a car dealer's.
bool IsFindTask(uint16 uiTask) { return (uiTask == PTA_TakeFind) || (uiTask == PTA_HandIn); }		//Of something that they've seen lying.


//////////////////////////////////////////////////////////////////////////
//
// By whoever's at something that the police would want them for, until they're away from it.
//
//////////////////////////////////////////////////////////////////////////
bool IsJobTask(uint16 uiTask) { return (uiTask == PTA_Job) || (uiTask == PTA_JobOutside) || (uiTask == PTA_JobDrive); }
bool IsCrimeTask(uint16 uiTask) { return IsJobTask(uiTask) || (uiTask == PTA_Mug) || (uiTask == PTA_PickPocket) || (uiTask == PTA_ShopTheft) || (uiTask == PTA_Burgle) || (uiTask == PTA_StealCar) || (uiTask == PTA_Protection) || (uiTask == PTA_Avenge); }


//////////////////////////////////////////////////////////////////////////
//
// Prayer, and whatever's done for somebody who has died.  Nobody's robbed or hurt at it.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskSacred(uint16 uiTask)
{
	return (uiTask == PTA_Pray) || (uiTask == PTA_Mourn) || (uiTask == PTA_Hold) || (uiTask == PTA_BeComforted) || (uiTask == PTA_Farewell) || (uiTask == PTA_LayFlowers) || (uiTask == PTA_Remember);
}
