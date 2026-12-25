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
#include "BehaviourWant.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SReason::Init(EBehaviourLevel eLevel, uint8 uiSetWhat, uint16 uiSetWho)
{
	uiLevel = (uint8)eLevel;
	uiWhat = uiSetWhat;
	uiWho = uiSetWho;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool SReason::Is(const SReason* psOther) const
{
	return (uiLevel == psOther->uiLevel) && (uiWhat == psOther->uiWhat) && (uiWho == psOther->uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's wanted.
//
//////////////////////////////////////////////////////////////////////////
void SWant::Init(void)
{
	Init(BEHAVIOUR_NONE, 0, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SWant::Init(uint16 uiSetTask, uint8 uiSetStrength, uint32 uiSetOffer, EBehaviourLevel eLevel, uint8 uiWhat, uint16 uiWho)
{
	uiTask = uiSetTask;
	uiStrength = uiSetStrength;
	uiPad = 0;
	uiOffer = uiSetOffer;
	sReason.Init(eLevel, uiWhat, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's being done for psOther is broken off for this.  A reaction
// breaks in on anything but another as strong.
//
//////////////////////////////////////////////////////////////////////////
bool SWant::BreaksIn(const SWant* psOther) const
{
	if ((uiTask == BEHAVIOUR_NONE) || (psOther->uiTask == BEHAVIOUR_NONE))
	{
		return uiTask != BEHAVIOUR_NONE;
	}
	if ((sReason.uiLevel == BL_Reaction) != (psOther->sReason.uiLevel == BL_Reaction))
	{
		return sReason.uiLevel == BL_Reaction;
	}
	return (uint16)uiStrength > (uint16)((uint16)psOther->uiStrength + WANT_STRONGER);
}

