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
#include "StandardLib/ClassDefines.h"
#include "BehaviourStepper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourStepper::Init(void)
{
	PreInit();
	mauiSeen.Init();
	muiTick = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourStepper::Class(void)
{
	U_Unknown(CArrayTemplatePrimitive<uint16>, mauiSeen);
	U_UInt8(muiTick);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourStepper::Free(void)
{
	mauiSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Who's seen isn't kept: that's whoever's watching.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourStepper::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourStepper::Load(CObjectReader* pcFile)
{
	mauiSeen.Init();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A minute begins at the first of its ticks.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourStepper::Tick(CBehaviourWorld* pcWorld)
{
	uint16	uiEnd;
	uint16	ui;

	if (muiTick == 0)
	{
		pcWorld->NextMinute();
	}
	for (ui = 0; ui < NumSeen(); ui++)
	{
		pcWorld->TakeSeenTurn(GetSeen(ui));
	}
	uiEnd = (uint16)((uint32)pcWorld->NumWhos() * (uint16)(muiTick + 1) / TICKS_IN_MINUTE);
	for (ui = (uint16)((uint32)pcWorld->NumWhos() * muiTick / TICKS_IN_MINUTE); ui < uiEnd; ui++)
	{
		pcWorld->TakeTurn(ui);
	}
	muiTick = (muiTick == TICKS_IN_MINUTE - 1) ? (uint8)0 : (uint8)(muiTick + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CBehaviourStepper::GetTick(void) { return muiTick; }
uint16 CBehaviourStepper::NumSeen(void) { return (uint16)mauiSeen.NumElements(); }
uint16 CBehaviourStepper::GetSeen(uint16 uiIndex) { return *mauiSeen.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// False if they were already, or weren't.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourStepper::SetSeen(uint16 uiWho, bool bSeen)
{
	if (IsSeen(uiWho) == bSeen)
	{
		return false;
	}
	if (bSeen)
	{
		mauiSeen.InsertIntoSorted(uiWho, false);
	}
	else
	{
		mauiSeen.RemoveFromSorted(uiWho);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourStepper::IsSeen(uint16 uiWho)
{
	size	uiIndex;

	return mauiSeen.FindInSorted(&uiWho, &ComparePrimitive<uint16>, &uiIndex);
}

