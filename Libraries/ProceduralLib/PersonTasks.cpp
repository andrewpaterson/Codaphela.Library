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
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	11,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	11,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	11,	TS_MEETS,	15 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Wrapping,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_LitterBin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ PAC_Throw,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	TS_LAST,	0 },
};


//Whoever has a stool keeps it until they're done.  The others take it to a table, if there's one near.
static const STaskStep gasPersonEatAtStall[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	25 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_Serve,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Find,	PAT_Table,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	11,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	11,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	11,	TS_MEETS,	10 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Wrapping,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_LitterBin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ PAC_Throw,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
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
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ PAC_Serve,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Find,	PAT_Table,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	10,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	10,	TS_MEETS,	8 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Wrapping,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_LitterBin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Throw,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Food,	0,	TIDY_NONE,	TS_LAST,	0 },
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
	{ TA_Go,	PAT_Trolley,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Goods,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Goods,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Goods,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Shop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Buy,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	4 },
	{ TA_Go,	PAT_Trolley,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	14,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	1 },
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Unpack,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	14,	TS_LAST,	3 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonRubbish[] =
{
	{ TA_Go,	PAT_Bin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_EmptyBin,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Go,	PAT_Bins,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	5,	0,	0 },
	{ PAC_Throw,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	5,	TS_LAST,	1 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ PAC_Drop,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


//Into a washer and out of it, and then into a dryer where there's one: whoever finds none has done.
static const STaskStep gasPersonLaundry[] =
{
	{ TA_Go,	PAT_Wardrobe,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Gather,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Washer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_FillMachine,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	3 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	17,	TS_LONG,	30 },
	{ TA_Go,	PAT_Washer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_EmptyMachine,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ PAC_Washed,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	17,	0,	1 },
	{ TA_Go,	PAT_Dryer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_FillMachine,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ TA_Find,	PAT_Seat,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	17,	TS_LONG,	20 },
	{ TA_Go,	PAT_Dryer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	17,	0,	0 },
	{ PAC_EmptyMachine,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	17,	0,	2 },
	{ PAC_PutAwayWashing,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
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


static const STaskStep gasPersonPlayPool[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	20 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	20 },
};


//A few spins of the wheel.
static const STaskStep gasPersonPlayRoulette[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	12 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	12 },
	{ PAC_Cards,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonPlayBandit[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Pay,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_MEETS,	15 },
	{ PAC_Cards,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonSeeAboutLoan[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Wait,	AT_Offer,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	40 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	12 },
	{ PAC_PayLoan,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
};


static const STaskStep gasPersonCarryCash[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Counter,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_TakeCash,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	3 },
	{ TA_Go,	PAT_Vault,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	10,	0,	4 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	25 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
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
	{ TA_Go,	PAT_Slip,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	2 },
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
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	90 },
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
	{ TA_Find,	PAT_Table,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	9 },
	{ PAC_Lunch,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	1 },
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
static const STaskStep gasPersonPlayChess[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	1,	TIDY_NONE,	TS_LONG | TS_UNTIL,	25 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_InPockets),	PIT_None,	2,	TIDY_NONE,	TS_LONG | TS_UNTIL,	25 },	//Only while somebody's on their way.
	{ PAC_BeginGame,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_UNTIL,	25 },
	{ PAC_Mix,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	1 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_UNTIL | TS_LAST,	20 },
};
static const STaskStep gasPersonPlayOn[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	10 },
	{ TA_Find,	PAT_Plaything,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	9 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_Plaything,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Running, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	8 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonGarden[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	15 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	12 },
	{ PAC_Amused,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonKeepPark[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ PAC_Lunch,	AT_Found,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ TA_Find,	PAT_NextPlant,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Crouching, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	5 },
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


const STaskKind gsPersonSeekOut = { "with someone", TASK_STEPS(gasPersonSeekOut), FOR_ALL, 0 };


//The crate's full on the way out, and empty on the way back.
static const STaskStep gasPersonDeliver[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Round,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_Load,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	8 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Deliver,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	8 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	4,	14,	TS_AGAIN,	6 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	4 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	9 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatNear,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	14 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonCollect[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Collect,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	14,	0,	3 },
	{ TA_Go,	PAT_Vehicle,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	2 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	2,	14,	TS_AGAIN,	1 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	14,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	14,	0,	4 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	9 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Find,	PAT_SeatNear,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	14 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasPersonCollectWith[] =
{
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_ClockOn,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	480 },
	{ TA_Go,	PAT_Stop,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Collect,	AT_Here,	PERSON_POSE(CPO_Crouching, PAR_Reaching),	PIT_None,	0,	9,	0,	3 },
	{ TA_Go,	PAT_Vehicle,	PERSON_POSE(CPO_Walking, PAR_Forward),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Unload,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	9,	0,	2 },
	{ PAC_Lunch,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_ToHead),	PIT_None,	2,	9,	TS_AGAIN,	1 },
	{ TA_Go,	PAT_Post,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	TS_LAST,	0 },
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
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	9 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	8 },
	{ TA_Find,	PAT_SeatNear,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	14 },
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
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	9 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	8 },
	{ TA_Find,	PAT_SeatNear,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL,	14 },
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
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	15 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	10 },
	{ TA_Find,	PAT_SeatNear,	PERSON_POSE(CPO_Standing, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	AT_Found,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_LONG,	20 },
	{ PAC_Lunch,	AT_Found,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	0,	6 },
	{ TA_Go,	PAT_NearPost,	PERSON_POSE(CPO_Dawdling, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	PERSON_POSE(CPO_Leaning, PAR_InPockets),	PIT_None,	0,	TIDY_NONE,	TS_LONG | TS_UNTIL | TS_LAST,	20 },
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


static const STaskStep gasPersonLiftWeights[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	20 },
};


//The bag's on the table while they eat.
static const STaskStep gasPersonPicnic[] =
{
	{ TA_Go,	PAT_Larder,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ PAC_PackPicnic,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	0,	4 },
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	10,	0,	0 },
	{ TA_Use,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_Bag,	0,	10,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	25 },
	{ PAC_EatPicnic,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	20 },
	{ PAC_Wrapping,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Go,	PAT_LitterBin,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	9,	0,	0 },
	{ PAC_Throw,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Reaching),	PIT_None,	0,	TIDY_NONE,	TS_LAST,	0 },
	{ TA_Use,	AT_Here,	PERSON_POSE(CPO_Standing, PAR_Forward),	PIT_Bag,	0,	TIDY_NONE,	TS_LAST,	0 },
};
static const STaskStep gasPersonJoinPicnic[] =
{
	{ TA_Go,	AT_Offer,	PERSON_POSE(CPO_Walking, PAR_Down),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	6 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_ToHead),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG,	25 },
	{ PAC_EatPicnic,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Forward),	PIT_None,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	PERSON_POSE(CPO_Sitting, PAR_Down),	PIT_None,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_LAST,	20 },
};


const STaskKind gasPersonTasks[PTA_Num] =
{
	{ "eating at home",								TASK_STEPS(gasPersonEatAtHome),			FOR_ALL,			0 },
	{ "eating out",									TASK_STEPS(gasPersonEatOut),			FOR_ALL,			TL_OUTDOORS },
	{ "eating from a machine",						TASK_STEPS(gasPersonEatFromMachine),	FOR_ALL,			0 },
	{ "in bed",										TASK_STEPS(gasPersonGoToBed),			FOR_ALL,			TL_UNDRESSED },
	{ "on the toilet",								TASK_STEPS(gasPersonToilet),			FOR_ALL,			TL_UNDRESSED },
	{ "in the shower",								TASK_STEPS(gasPersonShower),			FOR_ALL,			TL_UNDRESSED },
	{ "in the bath",								TASK_STEPS(gasPersonBathe),				FOR_ALL,			TL_UNDRESSED },
	{ "washing",									TASK_STEPS(gasPersonWashDressed),		FOR_ALL,			0 },
	{ "watching television",						TASK_STEPS(gasPersonTelevision),		FOR_ALL,			0 },
	{ "reading",									TASK_STEPS(gasPersonRead),				FOR_ALL,			0 },
	{ "listening to music",							TASK_STEPS(gasPersonMusic),				FOR_ALL,			0 },
	{ "at the terminal",							TASK_STEPS(gasPersonTerminal),			FOR_ALL,			0 },
	{ "playing on the floor",						TASK_STEPS(gasPersonPlayOnFloor),		FOR_CHILDREN,		0 },
	{ "sitting about",								TASK_STEPS(gasPersonSitAbout),			FOR_ALL,			TL_IDLE | TL_REST },
	{ "having a smoke",								TASK_STEPS(gasPersonSmoke),				FOR_ALL,			0 },
	{ "changing",									TASK_STEPS(gasPersonDressForHome),		FOR_ALL,			TL_UNDRESSED | TL_DRESS },
	{ "dressing to go out",							TASK_STEPS(gasPersonDressForStreet),	FOR_ALL,			TL_UNDRESSED | TL_DRESS },
	{ "getting ready to go",						TASK_STEPS(gasPersonDressForPost),		FOR_ALL,			TL_UNDRESSED | TL_DRESS },
	{ "at work",									TASK_STEPS(gasPersonWork),				FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "at school",									TASK_STEPS(gasPersonStudy),				FOR_ALL,			TL_OUTDOORS },
	{ "taking someone to school",					TASK_STEPS(gasPersonEscort),			FOR_ALL,			TL_OUTDOORS },
	{ "fetching someone from school",				TASK_STEPS(gasPersonFetch),				FOR_ALL,			TL_OUTDOORS },
	{ "shopping for food",							TASK_STEPS(gasPersonShop),				FOR_ALL,			TL_OUTDOORS },
	{ "taking the rubbish out",						TASK_STEPS(gasPersonRubbish),			FOR_ALL,			0 },
	{ "doing the washing",							TASK_STEPS(gasPersonLaundry),			FOR_ALL,			TL_OUTDOORS },
	{ "tidying up",									TASK_STEPS(gasPersonTidy),				FOR_ALL,			0 },
	{ "at their desk",								TASK_STEPS(gasPersonWorkAtDesk),		FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "doing the rounds",							TASK_STEPS(gasPersonRounds),			FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "napping at work",							TASK_STEPS(gasPersonNapAtPost),			FOR_ALL,			0 },
	{ "looking for work",							TASK_STEPS(gasPersonFindWork),			FOR_ALL,			TL_OUTDOORS },
	{ "having a drink",								TASK_STEPS(gasPersonDrink),				FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "playing cards",								TASK_STEPS(gasPersonPlayCards),			FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "at a games machine",							TASK_STEPS(gasPersonPlayMachine),		FOR_TEENS_UP,		TL_OUTDOORS | TL_SOCIAL },
	{ "dancing",									TASK_STEPS(gasPersonDance),				FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "singing",									TASK_STEPS(gasPersonSing),				FOR_TEENS_UP,		TL_OUTDOORS | TL_SOCIAL },
	{ "at the bathhouse",							TASK_STEPS(gasPersonBatheOut),			FOR_GROWN,			TL_OUTDOORS },
	{ "showering at the bathhouse",					TASK_STEPS(gasPersonShowerOut),			FOR_GROWN,			TL_OUTDOORS },
	{ "having their hair cut",						TASK_STEPS(gasPersonHaircut),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "seeing a medic",								TASK_STEPS(gasPersonSeeMedic),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "buying medicine",							TASK_STEPS(gasPersonBuyMedicine),		FOR_TEENS_UP,		TL_OUTDOORS },
	{ "pawning something",							TASK_STEPS(gasPersonPawn),				FOR_GROWN,			TL_OUTDOORS },
	{ "borrowing money",							TASK_STEPS(gasPersonBorrowMoney),		FOR_GROWN,			TL_OUTDOORS },
	{ "hanging about",								TASK_STEPS(gasPersonHangAbout),			FOR_TEENS,			TL_OUTDOORS | TL_SOCIAL },
	{ "in a hospital bed",							TASK_STEPS(gasPersonLieInWard),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "at prayer",									TASK_STEPS(gasPersonPray),				FOR_TEENS_UP,		TL_OUTDOORS | TL_SACRED },
	{ "taking a baby to the nursery",				TASK_STEPS(gasPersonTakeBaby),			FOR_ALL,			TL_OUTDOORS },
	{ "fetching a baby from the nursery",			TASK_STEPS(gasPersonFetchBaby),			FOR_ALL,			TL_OUTDOORS },
	{ "on patrol",									TASK_STEPS(gasPersonPatrol),			FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "picking somebody's pocket",					TASK_STEPS(gasPersonPickPocket),		FOR_ALL,			TL_CRIME },
	{ "fighting",									TASK_STEPS(gasPersonFight),				FOR_ALL,			0 },
	{ "fighting back",								TASK_STEPS(gasPersonFightBack),			FOR_ALL,			0 },
	{ "telling the police",							TASK_STEPS(gasPersonTellPolice),		FOR_ALL,			0 },
	{ "after somebody who's wanted",				TASK_STEPS(gasPersonArrest),			FOR_ALL,			TL_OUTDOORS | TL_ARREST },
	{ "held by the police",							TASK_STEPS(gasPersonBeHeld),			FOR_ALL,			TL_OUTDOORS },
	{ "after somebody who's wanted, in no hurry",	TASK_STEPS(gasPersonArrestIdly),		FOR_ALL,			TL_OUTDOORS | TL_ARREST },
	{ "in bed with a book",							TASK_STEPS(gasPersonRestInBed),			FOR_ALL,			TL_UNDRESSED | TL_REST },
	{ "with someone",								TASK_STEPS(gasPersonKeepCompany),		FOR_ALL,			0 },
	{ "visiting",									TASK_STEPS(gasPersonVisit),				FOR_ALL,			0 },
	{ "eating at home",								TASK_STEPS(gasPersonJoinMeal),			FOR_ALL,			0 },
	{ "playing",									TASK_STEPS(gasPersonPlayWith),			FOR_ALL,			0 },
	{ "putting someone to bed",						TASK_STEPS(gasPersonSeeToBed),			FOR_ALL,			0 },
	{ "sitting on a bench",							TASK_STEPS(gasPersonSitOutside),		FOR_ALL,			TL_OUTDOORS },
	{ "out for a walk",								TASK_STEPS(gasPersonStroll),			FOR_ALL,			TL_OUTDOORS },
	{ "playing outside",							TASK_STEPS(gasPersonPlayOutside),		FOR_CHILDREN,		TL_OUTDOORS },
	{ "pulling them apart",							TASK_STEPS(gasPersonPart),				FOR_ALL,			0 },
	{ "eating at a stall",							TASK_STEPS(gasPersonEatAtStall),		FOR_ALL,			TL_OUTDOORS },
	{ "eating at work",								TASK_STEPS(gasPersonEatAtPost),			FOR_ALL,			0 },
	{ "moving house",								TASK_STEPS(gasPersonMoveHome),			FOR_ALL,			TL_OUTDOORS },
	{ "waiting to start work",						TASK_STEPS(gasPersonAwaitWork),			FOR_ALL,			TL_OUTDOORS },
	{ "meeting up",									TASK_STEPS(gasPersonMeetUp),			FOR_ALL,			TL_OUTDOORS },
	{ "getting back what they pawned",				TASK_STEPS(gasPersonRedeem),			FOR_GROWN,			TL_OUTDOORS },
	{ "out buying something",						TASK_STEPS(gasPersonBuyThing),			FOR_GROWN,			TL_OUTDOORS },
	{ "going to the bank",							TASK_STEPS(gasPersonBank),				FOR_GROWN,			TL_OUTDOORS },
	{ "delivering",									TASK_STEPS(gasPersonDeliver),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER },
	{ "collecting rubbish",							TASK_STEPS(gasPersonCollect),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER },
	{ "patrolling by car",							TASK_STEPS(gasPersonPatrolFar),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER },
	{ "driving a taxi",								TASK_STEPS(gasPersonDriveFares),		FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER | TL_FARE },
	{ "driving an ambulance",						TASK_STEPS(gasPersonDriveAmbulance),	FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER | TL_FARE },
	{ "waiting for a lift",							TASK_STEPS(gasPersonAwaitLift),			FOR_ALL,			TL_OUTDOORS },
	{ "selling a car",								TASK_STEPS(gasPersonSellCar),			FOR_GROWN,			TL_OUTDOORS | TL_CAR },
	{ "buying a car",								TASK_STEPS(gasPersonBuyCar),			FOR_GROWN,			TL_OUTDOORS | TL_CAR },
	{ "taking what they found",						TASK_STEPS(gasPersonTakeFind),			FOR_ALL,			TL_OUTDOORS | TL_FIND },
	{ "handing in what they found",					TASK_STEPS(gasPersonHandIn),			FOR_ALL,			TL_OUTDOORS | TL_FIND },
	{ "getting back what they lost",				TASK_STEPS(gasPersonFetchLost),			FOR_ALL,			TL_OUTDOORS },
	{ "throwing something out",						TASK_STEPS(gasPersonThrowOut),			FOR_ALL,			TL_OUTDOORS },
	{ "taking something to somebody",				TASK_STEPS(gasPersonTakeThing),			FOR_ALL,			TL_OUTDOORS },
	{ "borrowing something",						TASK_STEPS(gasPersonBorrowThing),		FOR_ALL,			TL_OUTDOORS },
	{ "mending something",							TASK_STEPS(gasPersonMend),				FOR_ALL,			TL_OUTDOORS },
	{ "waiting for an ambulance",					TASK_STEPS(gasPersonAwaitAmbulance),	FOR_ALL,			TL_UNDRESSED | TL_AMBULANCE },
	{ "carried on a stretcher",						TASK_STEPS(gasPersonBeCarried),			FOR_ALL,			TL_UNDRESSED },
	{ "calling an ambulance for somebody",			TASK_STEPS(gasPersonCallAmbulance),		FOR_ALL,			TL_UNDRESSED },
	{ "calling an ambulance",						TASK_STEPS(gasPersonCallAndAwait),		FOR_ALL,			TL_UNDRESSED | TL_AMBULANCE },
	{ "ready to help",								TASK_STEPS(gasPersonStandReady),		FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "badly hurt",									TASK_STEPS(gasPersonLieHurt),			FOR_ALL,			TL_UNDRESSED },
	{ "giving first aid",							TASK_STEPS(gasPersonGiveAid),			FOR_ALL,			TL_OUTDOORS },
	{ "healing in a tank",							TASK_STEPS(gasPersonBeHealed),			FOR_ALL,			TL_UNDRESSED },
	{ "dead",										TASK_STEPS(gasPersonBeDead),			FOR_ALL,			TL_UNDRESSED },
	{ "seeing to somebody who has died",			TASK_STEPS(gasPersonStandBy),			FOR_ALL,			TL_OUTDOORS },
	{ "leaving the city",							TASK_STEPS(gasPersonLeaveTown),			FOR_ALL,			TL_UNDRESSED },
	{ "seeing somebody off",						TASK_STEPS(gasPersonSeeOff),			FOR_ALL,			TL_OUTDOORS },
	{ "coming to live here",						TASK_STEPS(gasPersonComeToLive),		FOR_ALL,			TL_OUTDOORS },
	{ "with somebody who has died",					TASK_STEPS(gasPersonMourn),				FOR_ALL,			TL_OUTDOORS | TL_SACRED },
	{ "holding somebody",							TASK_STEPS(gasPersonHold),				FOR_ALL,			TL_UNDRESSED | TL_SACRED },
	{ "being held",									TASK_STEPS(gasPersonBeComforted),		FOR_ALL,			TL_UNDRESSED | TL_SACRED },
	{ "grieving",									TASK_STEPS(gasPersonGrieve),			FOR_ALL,			0 },
	{ "bringing somebody a meal",					TASK_STEPS(gasPersonBringMeal),			FOR_ALL,			TL_OUTDOORS },
	{ "dressing to mourn",							TASK_STEPS(gasPersonDressToMourn),		FOR_ALL,			TL_UNDRESSED | TL_DRESS },
	{ "saying farewell",							TASK_STEPS(gasPersonFarewell),			FOR_ALL,			TL_OUTDOORS | TL_SACRED },
	{ "laying flowers",								TASK_STEPS(gasPersonLayFlowers),		FOR_ALL,			TL_OUTDOORS | TL_SACRED },
	{ "remembering somebody",						TASK_STEPS(gasPersonRemember),			FOR_ALL,			TL_OUTDOORS | TL_SACRED },
	{ "driving a bus",								TASK_STEPS(gasPersonDriveBus),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER },
	{ "moving goods",								TASK_STEPS(gasPersonHaul),				FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "selling tickets",							TASK_STEPS(gasPersonAtStation),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_STATION },
	{ "minding a platform",							TASK_STEPS(gasPersonAtStation),			FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_STATION },
	{ "going home by train",						TASK_STEPS(gasPersonTakeTrain),			FOR_ALL,			TL_OUTDOORS },
	{ "singing for coins",							TASK_STEPS(gasPersonBusk),				FOR_ALL,			TL_OUTDOORS },
	{ "robbing somebody",							TASK_STEPS(gasPersonMug),				FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "being robbed",								TASK_STEPS(gasPersonHandOver),			FOR_ALL,			0 },
	{ "taking something from a shop",				TASK_STEPS(gasPersonShopTheft),			FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "running after a thief",						TASK_STEPS(gasPersonRunAfter),			FOR_ALL,			TL_OUTDOORS },
	{ "breaking in somewhere",						TASK_STEPS(gasPersonBurgle),			FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "on the look-out",							TASK_STEPS(gasPersonLookOut),			FOR_ALL,			TL_OUTDOORS },
	{ "selling what they stole",					TASK_STEPS(gasPersonSellStolen),		FOR_GROWN,			TL_OUTDOORS },
	{ "asleep in prison",							TASK_STEPS(gasPersonPrisonSleep),		FOR_ALL,			TL_OUTDOORS },
	{ "in their cell in prison",					TASK_STEPS(gasPersonInPrisonCell),		FOR_ALL,			TL_OUTDOORS },
	{ "eating in prison",							TASK_STEPS(gasPersonPrisonEat),			FOR_ALL,			TL_OUTDOORS },
	{ "in the prison yard",							TASK_STEPS(gasPersonPrisonYard),		FOR_ALL,			TL_OUTDOORS },
	{ "talking with a visitor in prison",			TASK_STEPS(gasPersonPrisonVisited),		FOR_ALL,			TL_OUTDOORS },
	{ "visiting somebody in prison",				TASK_STEPS(gasPersonVisitPrison),		FOR_ALL,			TL_OUTDOORS },
	{ "stealing a car",								TASK_STEPS(gasPersonStealCar),			FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "fetching their car",							TASK_STEPS(gasPersonFetchCar),			FOR_ALL,			TL_OUTDOORS },
	{ "down, while somebody shoots",				TASK_STEPS(gasPersonGetDown),			FOR_ALL,			TL_UNDRESSED },
	{ "pointing a gun at somebody",					TASK_STEPS(gasPersonAim),				FOR_ALL,			TL_UNDRESSED },
	{ "knocked down",								TASK_STEPS(gasPersonStunned),			FOR_ALL,			TL_UNDRESSED },
	{ "holding out against the police",				TASK_STEPS(gasPersonHoldOut),			FOR_ALL,			TL_UNDRESSED | TL_STAND },
	{ "giving up to the police",					TASK_STEPS(gasPersonGiveUp),			FOR_ALL,			TL_UNDRESSED | TL_STAND },
	{ "keeping back from somebody with a gun",		TASK_STEPS(gasPersonKeepBack),			FOR_ALL,			TL_OUTDOORS | TL_STAND },
	{ "coming for somebody with a gun",				TASK_STEPS(gasPersonEnforce),			FOR_ALL,			TL_OUTDOORS | TL_STAND },
	{ "about with their gang",						TASK_STEPS(gasPersonKeepStreets),		FOR_ALL,			TL_OUTDOORS },
	{ "asking a shop for money",					TASK_STEPS(gasPersonProtection),		FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "paying somebody back",						TASK_STEPS(gasPersonAvenge),			FOR_ALL,			TL_OUTDOORS | TL_CRIME },
	{ "asking round",								TASK_STEPS(gasPersonAskRound),			FOR_ALL,			TL_OUTDOORS },
	{ "robbing somewhere with others",				TASK_STEPS(gasPersonJob),				FOR_ALL,			TL_OUTDOORS | TL_CRIME | TL_JOB },
	{ "looking out for the others",					TASK_STEPS(gasPersonJobOutside),		FOR_ALL,			TL_OUTDOORS | TL_CRIME | TL_JOB },
	{ "waiting with a car",							TASK_STEPS(gasPersonJobDrive),			FOR_ALL,			TL_OUTDOORS | TL_CRIME | TL_JOB },
	{ "held up",									TASK_STEPS(gasPersonHeldUp),			FOR_ALL,			TL_OUTDOORS },
	{ "watching a bank",							TASK_STEPS(gasPersonJobWatch),			FOR_ALL,			TL_OUTDOORS },
	{ "out with a parent",							TASK_STEPS(gasPersonGoAlong),			FOR_CHILDREN,		TL_OUTDOORS },
	{ "eating what they sent for",					TASK_STEPS(gasPersonEatSent),			FOR_ALL,			0 },
	{ "sitting with a parent",						TASK_STEPS(gasPersonSitAlong),			FOR_CHILDREN,		TL_OUTDOORS },
	{ "eating lunch",								TASK_STEPS(gasPersonEatLunch),			FOR_ALL,			TL_OUTDOORS },
	{ "playing chess",								TASK_STEPS(gasPersonPlayChess),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "playing in a playground",					TASK_STEPS(gasPersonPlayOn),			FOR_CHILDREN | FOR_TEENS,	TL_OUTDOORS },
	{ "gardening",									TASK_STEPS(gasPersonGarden),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "keeping a park",								TASK_STEPS(gasPersonKeepPark),			FOR_ALL,			TL_OUTDOORS | TL_WORK },
	{ "collecting rubbish with a driver",			TASK_STEPS(gasPersonCollectWith),		FOR_ALL,			TL_OUTDOORS | TL_WORK | TL_DRIVER },
	{ "lifting weights",							TASK_STEPS(gasPersonLiftWeights),		FOR_TEENS_UP,		0 },
	{ "having a picnic",							TASK_STEPS(gasPersonPicnic),			FOR_TEENS_UP,		TL_OUTDOORS },
	{ "at a picnic",								TASK_STEPS(gasPersonJoinPicnic),		FOR_ALL,			TL_OUTDOORS },
	{ "playing pool",								TASK_STEPS(gasPersonPlayPool),			FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "playing pinball",							TASK_STEPS(gasPersonPlayMachine),		FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "at roulette",								TASK_STEPS(gasPersonPlayRoulette),		FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "at a one-armed bandit",						TASK_STEPS(gasPersonPlayBandit),		FOR_GROWN,			TL_OUTDOORS | TL_SOCIAL },
	{ "seeing about a loan",						TASK_STEPS(gasPersonSeeAboutLoan),		FOR_GROWN,			TL_OUTDOORS },
	{ "guarding a bank",							TASK_STEPS(gasPersonCarryCash),			FOR_ALL,			TL_OUTDOORS | TL_WORK },
};


//////////////////////////////////////////////////////////////////////////
//
// What it's like.  One that isn't a person's or an animal's, such as a later layer's or none at all, is like nothing and for everybody.
//
//////////////////////////////////////////////////////////////////////////
static const STaskKind* GetLikeOf(uint16 uiTask)
{
	static const STaskKind	sNone = { "", NULL, 0, FOR_ALL, 0 };

	if (uiTask < CTA_Num)
	{
		return &gasCreatureTasks[uiTask];
	}
	return ((uiTask >= CTA_Own) && (uiTask < PTA_End)) ? &gasPersonTasks[uiTask - CTA_Own] : &sNone;
}


//////////////////////////////////////////////////////////////////////////
//
// Each is a bit of what the tables of tasks say that it's like.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskOutdoors(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_OUTDOORS) != 0; }
bool IsTaskUndressed(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_UNDRESSED) != 0; }
bool IsTaskSocial(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_SOCIAL) != 0; }
bool IsTaskSacred(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_SACRED) != 0; }
bool IsTaskIdle(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_IDLE) != 0; }
bool IsTaskAtRest(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_REST) != 0; }
bool IsDressTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_DRESS) != 0; }
bool IsRoundsTask(uint16 uiTask) { return (uiTask == PTA_Rounds) || (uiTask == PTA_CarryCash); }
bool IsWorkTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_WORK) != 0; }
bool IsDriverTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_DRIVER) != 0; }
bool IsFareTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_FARE) != 0; }
bool IsStationTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_STATION) != 0; }
bool IsArrestTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_ARREST) != 0; }
bool IsStandTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_STAND) != 0; }
bool IsAwaitingAmbulanceTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_AMBULANCE) != 0; }
bool IsCrimeTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_CRIME) != 0; }
bool IsJobTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_JOB) != 0; }
bool IsCarTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_CAR) != 0; }
bool IsFindTask(uint16 uiTask) { return (GetLikeOf(uiTask)->uiLike & TL_FIND) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's for someone as old as that.  Whoever's younger is seen to by those
// they live with.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskForAge(uint16 uiTask, uint8 uiAge) { return ((GetLikeOf(uiTask)->uiAges >> uiAge) & 1) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// The task that offers of it are of, where one offer's for more than one.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetTaskOffered(uint16 uiTask) { return (uint16)(((uiTask == PTA_Redeem) || (uiTask == PTA_SellStolen)) ? (uint16)PTA_Pawn : ((uiTask == PTA_SellCar) ? (uint16)PTA_BuyCar : uiTask)); }


//////////////////////////////////////////////////////////////////////////
//
// What's worn by whoever the law sends, and what's worn out of doors or at work, and not at home, for bed or for washing.
//
//////////////////////////////////////////////////////////////////////////
bool IsDressOfLaw(uint8 uiDress) { return (uiDress == PDR_Police) || (uiDress == PDR_Enforcer); }
bool IsDressForOut(uint8 uiDress) { return (uiDress < PDR_Home) || (uiDress >= PDR_Prisoner); }

