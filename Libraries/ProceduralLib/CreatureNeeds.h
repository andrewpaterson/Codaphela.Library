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
#ifndef __CREATURE_NEEDS_H__
#define __CREATURE_NEEDS_H__
#include "BehaviourNeeds.h"


//What every creature has.  All but safety fall with time.
enum ECreatureNeed
{
	CN_Hunger,
	CN_Tiredness,
	CN_Toilet,
	CN_Dirt,
	CN_Company,
	CN_Fun,
	CN_Safety,		//Set by where they are and who's there.

	CN_Num,
};


enum ECreatureAge
{
	CAG_Baby,
	CAG_Child,
	CAG_Teen,
	CAG_Grown,
	CAG_Old,

	CAG_Num,
};


//What a personality is made of: they're the first way, the second or neither on each.
enum ECreatureScale
{
	CSC_Sociable,	//Or solitary.
	CSC_Bold,		//Or timid.
	CSC_Lively,		//Or quiet.
	CSC_Calm,		//Or hot-tempered.

	CSC_Num,
};


#define NEED_BOTHER		20		//Nobody does anything about a need that's less urgent than this.
#define NIGHT_OWL		8		//How many quarters of an hour later an owl's day is than most, or a lark's sooner.


extern const SNeedKind		gasCreatureNeeds[CN_Num];
extern const char* const	gaaszCreatureScales[CSC_Num][2];
extern const char* const	gaszCreatureAges[CAG_Num];


uint8	GetCreatureFall(uint8 uiNeed, uint8 uiAge, uint8 uiScales);
bool	IsCreaturesNight(uint8 uiAge, int8 iHours, uint16 uiMinuteOfDay);
uint8	GetTirednessUrgency(uint8 uiUrgency, bool bNight);
uint8	GetSafetyUrgency(uint8 uiLevel, uint8 uiScales);


#endif // __CREATURE_NEEDS_H__

