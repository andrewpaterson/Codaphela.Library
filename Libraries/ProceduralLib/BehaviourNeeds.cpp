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
#include "BaseLib/IntegerHelper.h"
#include "BehaviourNeeds.h"


//////////////////////////////////////////////////////////////////////////
//
// How much falls in some minutes from one of an hour's, at uiRate an hour.
// What falls minute by minute comes to the same as all of it at once, though
// it's in whole numbers, so nobody's needs have to keep a fraction.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetNeedFall(uint8 uiRate, uint8 uiMinuteOfHour, uint16 uiMinutes)
{
	uint16	uiEnd;
	uint16	uiFall;

	uiEnd = (uint16)(uiMinuteOfHour + uiMinutes % NEED_MINUTES);
	uiFall = (uint16)(uiEnd % NEED_MINUTES * uiRate / NEED_MINUTES);
	if (uiEnd >= NEED_MINUTES)
	{
		uiFall = (uint16)(uiFall + uiRate);
	}
	uiFall = (uint16)(uiFall - uiMinuteOfHour * uiRate / NEED_MINUTES);
	uiMinutes = (uint16)(uiMinutes / NEED_MINUTES);
	if ((uiRate != 0) && (uiMinutes > NEED_MET / uiRate))
	{
		return NEED_MET;
	}
	uiFall = (uint16)(uiFall + uiMinutes * uiRate);
	return (uiFall > NEED_MET) ? (uint8)NEED_MET : (uint8)uiFall;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 LowerNeed(uint8 uiLevel, uint8 uiAmount)
{
	return (uiAmount > uiLevel) ? (uint8)0 : (uint8)(uiLevel - uiAmount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 RaiseNeed(uint8 uiLevel, uint8 uiAmount)
{
	return (uiAmount > NEED_MET - uiLevel) ? (uint8)NEED_MET : (uint8)(uiLevel + uiAmount);
}


//////////////////////////////////////////////////////////////////////////
//
// 0 when it's met.  A low one counts for far more than a middling one.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetNeedUrgency(const SNeedKind* psKind, uint8 uiLevel)
{
	uint8	uiMissing;
	uint8	uiUrgency;
	uint8	ui;

	uiMissing = (uint8)(NEED_MET - uiLevel);
	uiUrgency = uiMissing;
	for (ui = 1; ui < psKind->uiSteep; ui++)
	{
		uiUrgency = (uint8)((uint16)((uint16)uiUrgency * uiMissing + NEED_MET) >> 8);
	}
	return (uint8)((uint16)((uint16)uiUrgency * psKind->uiWeight + NEED_MET) >> 8);
}


//////////////////////////////////////////////////////////////////////////
//
// NEED_NONE if all of them are met.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindUrgentNeed(const uint8* puiUrgencies, uint8 uiNeeds)
{
	uint8	uiMost;
	uint8	uiFound;
	uint8	ui;

	uiMost = 0;
	uiFound = NEED_NONE;
	for (ui = 0; ui < uiNeeds; ui++)
	{
		if (puiUrgencies[ui] > uiMost)
		{
			uiMost = puiUrgencies[ui];
			uiFound = ui;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
EScaleSide GetScaleSide(uint8 uiScales, uint8 uiScale)
{
	return (EScaleSide)((uiScales >> (uiScale * 2)) & 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The byte with one of its four scales changed.
//
//////////////////////////////////////////////////////////////////////////
uint8 SetScaleSide(uint8 uiScales, uint8 uiScale, EScaleSide eSide)
{
	return (uint8)((uiScales & ~(3 << (uiScale * 2))) | ((uint8)eSide << (uiScale * 2)));
}


//////////////////////////////////////////////////////////////////////////
//
// More of it for one who's the first way and less for the second, by uiMuch
// parts in 256.
//
//////////////////////////////////////////////////////////////////////////
uint8 ScaleAmount(uint8 uiAmount, EScaleSide eSide, uint8 uiMuch)
{
	uint8	uiChange;

	uiChange = (uint8)((uint16)((uint16)uiAmount * uiMuch + 128) >> 8);
	if (eSide == SS_First)
	{
		return RaiseNeed(uiAmount, uiChange);
	}
	return (eSide == SS_Second) ? LowerNeed(uiAmount, uiChange) : uiAmount;
}

