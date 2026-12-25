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
#ifndef __BEHAVIOUR_NEEDS_H__
#define __BEHAVIOUR_NEEDS_H__
#include "BaseLib/PrimitiveTypes.h"


#define NEED_MET			255		//A need's level when nothing's wanted, down to 0.
#define NEED_NONE			0xff
#define NEED_MINUTES		60		//That uiFall is of.


//What a need is like.  One who chooses has a level of 8 bits for each kind, which says how well it's met.
struct SNeedKind
{
	const char*		szName;
	uint8			uiFall;		//How much its level falls in an hour, 0 for one that's set from outside.
	uint8			uiSteep;	//How its urgency grows as its level falls: 1 evenly, 2 as the square of what's missing, 3 as the cube.
	uint8			uiWeight;	//Its urgency at level 0.
};


//Someone is one way, the other or neither on a scale.  Four fit in a byte.
enum EScaleSide
{
	SS_Neither,
	SS_First,
	SS_Second,
};


#define SCALES_IN_BYTE		4


uint8		GetNeedFall(uint8 uiRate, uint8 uiMinuteOfHour, uint16 uiMinutes);
uint8		LowerNeed(uint8 uiLevel, uint8 uiAmount);
uint8		RaiseNeed(uint8 uiLevel, uint8 uiAmount);
uint8		GetNeedUrgency(const SNeedKind* psKind, uint8 uiLevel);
uint8		FindUrgentNeed(const uint8* puiUrgencies, uint8 uiNeeds);

EScaleSide	GetScaleSide(uint8 uiScales, uint8 uiScale);
uint8		SetScaleSide(uint8 uiScales, uint8 uiScale, EScaleSide eSide);
uint8		ScaleAmount(uint8 uiAmount, EScaleSide eSide, uint8 uiMuch);


#endif // __BEHAVIOUR_NEEDS_H__

