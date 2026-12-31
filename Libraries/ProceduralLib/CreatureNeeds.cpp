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
#include "BehaviourWorld.h"
#include "CreatureNeeds.h"


//How fast each falls is GetCreatureFall's, as it changes with age.  Six hours in an ordinary bed make up for eighteen of getting tired.
const SNeedKind gasCreatureNeeds[CN_Num] =
{
	{ "hungry",		13,	2,	230 },
	{ "tired",		10,	3,	240 },
	{ "bursting",	45,	3,	255 },		//As long to watch from one time to the next as at 20 ticks to a minute and 30 an hour.
	{ "dirty",		10,	3,	130 },
	{ "lonely",		11,	2,	120 },
	{ "bored",		15,	2,	90 },
	{ "afraid",		0,	2,	255 },
};


const char* const gaaszCreatureScales[CSC_Num][2] =
{
	{ "sociable",	"solitary" },
	{ "bold",		"timid" },
	{ "lively",		"quiet" },
	{ "calm",		"hot-tempered" },
};


const char* const gaszCreatureAges[CAG_Num] = { "baby", "child", "teen", "grown", "old" };


//In parts of 16 of a grown one's.
static const uint8 gaauiAgeFalls[CAG_Num][CN_Num] =
{
	{ 32,	42,	16,	24,	20,	0,	0 },		//Somebody else has to see to a baby, so that's by the clock.
	{ 20,	26,	18,	16,	16,	28,	0 },
	{ 20,	16,	16,	16,	26,	20,	0 },
	{ 16,	16,	16,	16,	16,	16,	0 },
	{ 13,	17,	22,	13,	16,	11,	0 },
};


//When a night begins and how long it is.
struct SCreatureNight
{
	uint16	uiFrom;
	uint16	uiMinutes;
};


static const SCreatureNight gasNights[CAG_Num] =
{
	{ 19 * 60,		12 * 60 },
	{ 20 * 60,		10 * 60 + 30 },
	{ 30,			6 * 60 + 30 },
	{ 0,			6 * 60 + 15 },
	{ 23 * 60,		6 * 60 + 15 },
};


//////////////////////////////////////////////////////////////////////////
//
// How much someone's need falls in an hour.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetCreatureFall(uint8 uiNeed, uint8 uiAge, uint8 uiScales)
{
	uint8	uiFall;

	uiFall = (uint8)(((uint16)gasCreatureNeeds[uiNeed].uiFall * gaauiAgeFalls[uiAge][uiNeed]) >> 4);
	if (uiNeed == CN_Company)
	{
		return ScaleAmount(uiFall, GetScaleSide(uiScales, CSC_Sociable), 128);
	}
	return (uiNeed == CN_Fun) ? ScaleAmount(uiFall, GetScaleSide(uiScales, CSC_Lively), 100) : uiFall;
}


//////////////////////////////////////////////////////////////////////////
//
// iHours is how many quarters of an hour later than most their day is.
//
//////////////////////////////////////////////////////////////////////////
bool IsCreaturesNight(uint8 uiAge, int8 iHours, uint16 uiMinuteOfDay)
{
	uint16	uiFrom;
	uint16	uiInto;

	uiFrom = (uint16)((gasNights[uiAge].uiFrom + MINUTES_IN_DAY + iHours * 15) % MINUTES_IN_DAY);
	uiInto = (uint16)((uiMinuteOfDay + MINUTES_IN_DAY - uiFrom) % MINUTES_IN_DAY);
	return uiInto < gasNights[uiAge].uiMinutes;
}


//////////////////////////////////////////////////////////////////////////
//
// At night they're ready for bed, though they aren't worn out.  By day they have
// to be, to lie down.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetTirednessUrgency(uint8 uiUrgency, bool bNight)
{
	if (!bNight)
	{
		return (uint8)(uiUrgency >> 3);
	}
	return (uiUrgency == 0) ? (uint8)0 : RaiseNeed(uiUrgency, (uint8)((uiUrgency >> 1) + 30));
}


//////////////////////////////////////////////////////////////////////////
//
// What's missing of it weighs less for the bold and more for the timid.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetSafetyUrgency(uint8 uiLevel, uint8 uiScales)
{
	EScaleSide	eSide;
	uint8		uiMissing;

	eSide = GetScaleSide(uiScales, CSC_Bold);
	uiMissing = (uint8)(NEED_MET - uiLevel);
	if (eSide == SS_First)
	{
		uiMissing = ScaleAmount(uiMissing, SS_Second, 90);
	}
	else if (eSide == SS_Second)
	{
		uiMissing = ScaleAmount(uiMissing, SS_First, 90);
	}
	return GetNeedUrgency(&gasCreatureNeeds[CN_Safety], (uint8)(NEED_MET - uiMissing));
}

