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
#include "BehaviourItems.h"
#include "CreatureTasks.h"


//The act, where, the pose, the item and its state, the step that tidies up, the flags, the minutes.
static const STaskStep gasCreatureEat[] =
{
	{ TA_Go,	AT_Offer,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	CPO_Crouching,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LAST,	15 },
};


static const STaskStep gasCreatureSleep[] =
{
	{ TA_Go,	AT_Offer,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	CPO_Lying,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	480 },
};


static const STaskStep gasCreatureDoze[] =
{
	{ TA_Do,	AT_Here,	CPO_Lying,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LONG,	45 },
	{ CAC_Rested,	AT_Here,	CPO_Lying,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasCreatureRelieve[] =
{
	{ TA_Go,	AT_Offer,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	CPO_Crouching,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	4 },
};


static const STaskStep gasCreatureWash[] =
{
	{ TA_Go,	AT_Offer,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_MEETS | TS_LAST,	12 },
};


static const STaskStep gasCreaturePlay[] =
{
	{ TA_Go,	AT_Offer,	CPO_Running,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Offer,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_MEETS | TS_LONG | TS_LAST,	30 },
};


static const STaskStep gasCreatureSeekOut[] =
{
	{ TA_Go,	CAT_Them,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LONG,	15 },
	{ CAC_Together,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasCreatureTend[] =
{
	{ TA_Go,	CAT_Them,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	0 },
	{ TA_Do,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	0,	10 },
	{ CAC_Tended,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasCreatureLeave[] =
{
	{ TA_Go,	CAT_Safe,	CPO_Running,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasCreatureGoHome[] =
{
	{ TA_Go,	CAT_Home,	CPO_Walking,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LAST,	0 },
};


static const STaskStep gasCreatureStayIn[] =
{
	{ TA_Do,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	20 },
};


static const STaskStep gasCreatureLinger[] =
{
	{ TA_Do,	AT_Here,	CPO_Standing,	ITEM_KIND_NONE,	0,	TIDY_NONE,	TS_LONG | TS_LAST,	6 },
};


const STaskKind gasCreatureTasks[CTA_Num] =
{
	{ "eating",					TASK_STEPS(gasCreatureEat),		FOR_ALL,			0 },
	{ "sleeping",				TASK_STEPS(gasCreatureSleep),	FOR_ALL,			0 },
	{ "dozing",					TASK_STEPS(gasCreatureDoze),	FOR_ALL,			TL_UNDRESSED },
	{ "relieving themselves",	TASK_STEPS(gasCreatureRelieve),	FOR_ALL,			0 },
	{ "washing",				TASK_STEPS(gasCreatureWash),	FOR_ALL,			0 },
	{ "playing",				TASK_STEPS(gasCreaturePlay),	FOR_ALL,			0 },
	{ "with someone",			TASK_STEPS(gasCreatureSeekOut),	FOR_ALL,			0 },
	{ "looking after someone",	TASK_STEPS(gasCreatureTend),	FOR_ALL,			TL_UNDRESSED },
	{ "getting away",			TASK_STEPS(gasCreatureLeave),	FOR_ALL,			TL_UNDRESSED },
	{ "going home",				TASK_STEPS(gasCreatureGoHome),	FOR_ALL,			0 },
	{ "staying in",				TASK_STEPS(gasCreatureStayIn),	FOR_ALL,			0 },
	{ "doing nothing",			TASK_STEPS(gasCreatureLinger),	FOR_ALL,			TL_IDLE | TL_REST },
};

