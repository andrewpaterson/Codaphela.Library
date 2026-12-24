/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "FlipFlopArray.h"


class CTimeline;
class CSubcircuitSimulation;


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::Class(void)
{
	CIntegratedCircuit::Class();

	U_Data(bool[FLIP_FLOP_ARRAY_MAX], mabStates);
	U_Data(bool[FLIP_FLOP_ARRAY_MAX], mabUnset);
	U_Unknown(CClockEdge[FLIP_FLOP_ARRAY_MAX], macClocks);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of a flip flop array's pins (see EFlipFlopArrayRole), into
// asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CFlipFlopArray::GetRoles(SGroupPinRole* asRoles, bool bClockOnly)
{
	const char*		aszNames[] = { "CP", "D", "Q", "SD", "RD", "QB" };
	size			i;
	size			uiRoles;

	uiRoles = bClockOnly ? FFAR_Q + 1 : FFAR_QB + 1;
	for (i = 0; i < uiRoles; i++)
	{
		asRoles[i].Init(aszNames[i], 1, ((i == FFAR_Q) || (i == FFAR_QB)) ? PT_Output : PT_Input, false);
	}
	return uiRoles;
}


//////////////////////////////////////////////////////////////////////////
//
// Low.
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::ResetState(void)
{
	size	i;

	for (i = 0; i < FLIP_FLOP_ARRAY_MAX; i++)
	{
		mabStates[i] = false;
		mabUnset[i] = false;
		macClocks[i].InitLow();
	}
	for (i = 0; i < GetGroupPins()->GetGroupCount(); i++)
	{
		mabStates[i] = PowerUpBit();
		mabUnset[i] = IsPowerUpUnknown();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::WriteOutputs(CTimeline* pcTimeline)
{
	size	i;

	for (i = 0; i < GetGroupPins()->GetGroupCount(); i++)
	{
		WriteFlipFlop(pcTimeline, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Q is the state and QB, if it has one, its inverse.
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::WriteFlipFlop(CTimeline* pcTimeline, size uiFlipFlop)
{
	CLogicPort*		pcQ;
	CLogicPort*		pcQB;

	pcQ = GetGroupPins()->GetPin(FFAR_Q, uiFlipFlop);
	pcQB = GetGroupPins()->GetPin(FFAR_QB, uiFlipFlop);
	if (mabUnset[uiFlipFlop])
	{
		pcQ->WriteHalf(pcTimeline);
		if (pcQB != NULL)
		{
			pcQB->WriteHalf(pcTimeline);
		}
	}
	else
	{
		pcQ->WriteBool(pcTimeline, mabStates[uiFlipFlop]);
		if (pcQB != NULL)
		{
			pcQB->WriteBool(pcTimeline, !mabStates[uiFlipFlop]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the flip flop has the pin and it's low.
//
//////////////////////////////////////////////////////////////////////////
bool CFlipFlopArray::IsPinLow(CTimeline* pcTimeline, size uiRole, size uiFlipFlop)
{
	return (GetGroupPins()->GetPin(uiRole, uiFlipFlop) != NULL) && GetGroupPins()->IsLow(pcTimeline, uiRole, uiFlipFlop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	bool			bClockOnly;
	size			i;

	pcPins = GetGroupPins();
	bClockOnly = pcPins->GetRoleCount() <= FFAR_Set;
	pcInputs->AddControls(pcPins, FFAR_Clock, FFAR_Clock);
	if (!bClockOnly)
	{
		pcInputs->AddControls(pcPins, FFAR_Set, FFAR_Reset);
	}
	for (i = 0; i < pcPins->GetGroupCount(); i++)
	{
		sTake.Init(pcPins->GetPin(FFAR_Clock, i), true);
		if (!bClockOnly)
		{
			sTake.OnlyWhile(pcPins->GetPin(FFAR_Set, i), true);
			sTake.OnlyWhile(pcPins->GetPin(FFAR_Reset, i), true);
		}
		pcInputs->AddTaken(pcPins, FFAR_Data, i, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each chip's own pins, in the words CChipInputs has for them.
void CFlipFlopArray::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			uiRole;
	size			i;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	for (i = 0; i < pcPins->GetGroupCount(); i++)
	{
		sTake.Init(pcPins->GetPin(FFAR_Clock, i), true);
		pcInputs->AddClock(sTake.pcClock, psTimes->fClockHigh, psTimes->fClockLow);
		for (uiRole = FFAR_Set; (uiRole <= FFAR_Reset) && (uiRole < pcPins->GetRoleCount()); uiRole++)
		{
			pcInputs->AddReset(pcPins->GetPin(uiRole, i), false, &sTake, psTimes->fResetPulse, psTimes->fRecovery);
		}
		for (uiRole = FFAR_Set; (uiRole <= FFAR_Reset) && (uiRole < pcPins->GetRoleCount()); uiRole++)
		{
			sTake.OnlyWhile(pcPins->GetPin(uiRole, i), true);
		}
		pcInputs->AddTimes(pcPins, FFAR_Data, i, &sTake, psTimes->fSetup, psTimes->fHold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As CDTypeFlipFlop: set and reset together set it.
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;
	size			uiRole;
	size			uiFlipFlop;
	size			uiBit;
	bool			bSetLow;
	bool			bResetLow;
	bool			bState;
	bool			bAssigned;
	bool			bClockRises;
	STraceValue		sData;

	pcPins = GetGroupPins();
	if (!pcPins->FindPin(pcPort, &uiRole, &uiFlipFlop, &uiBit) || (uiRole == FFAR_Q) || (uiRole == FFAR_QB))
	{
		return;
	}

	bState = mabStates[uiFlipFlop];
	bAssigned = true;
	bClockRises = (uiRole == FFAR_Clock) && macClocks[uiFlipFlop].Rises(pcPort->Read(pcTimeline));
	bSetLow = IsPinLow(pcTimeline, FFAR_Set, uiFlipFlop);
	bResetLow = IsPinLow(pcTimeline, FFAR_Reset, uiFlipFlop);
	if (bSetLow)
	{
		bState = true;
	}
	else if (bResetLow)
	{
		bState = false;
	}
	else if (bClockRises)
	{
		sData = pcPins->GetPin(FFAR_Data, uiFlipFlop)->ReadHeld(pcTimeline);
		if (sData.IsHigh())
		{
			bState = true;
		}
		else if (sData.IsLow())
		{
			bState = false;
		}
		else
		{
			bAssigned = false;
		}
	}
	else
	{
		bAssigned = false;
	}

	if ((bState != mabStates[uiFlipFlop]) || (bAssigned && mabUnset[uiFlipFlop]))
	{
		mabStates[uiFlipFlop] = bState;
		mabUnset[uiFlipFlop] = false;
		WriteFlipFlop(pcTimeline, uiFlipFlop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFlipFlopArray::GetType(void) { return FLIP_FLOP_ARRAY_TYPE; }
CGroupPins* CFlipFlopArray::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
bool CFlipFlopArray::GetState(size uiFlipFlop) { return (uiFlipFlop < FLIP_FLOP_ARRAY_MAX) ? mabStates[uiFlipFlop] : false; }
void CFlipFlopArray::SetState(size uiFlipFlop, bool bState) { if (uiFlipFlop < FLIP_FLOP_ARRAY_MAX) { mabStates[uiFlipFlop] = bState; mabUnset[uiFlipFlop] = false; } }
const char* CFlipFlopArray::GetStateXMLName(void) const { return "FlipFlopArrayState"; }


//////////////////////////////////////////////////////////////////////////
//
// Each flip flop's state, "state1" up.
//
//////////////////////////////////////////////////////////////////////////
void CFlipFlopArray::SaveXML(CXMLWriter* pcWriter)
{
	size	i;
	CChars	szName;

	for (i = 0; i < GetGroupPins()->GetGroupCount(); i++)
	{
		szName.Init("state");
		szName.Append((int32)(i + 1));
		pcWriter->Attribute(szName.Text(), mabStates[i]);
		szName.Kill();
		if (mabUnset[i])
		{
			szName.Init("unset");
			szName.Append((int32)(i + 1));
			pcWriter->Attribute(szName.Text(), true);
			szName.Kill();
		}
		szName.Init("clock");
		szName.Append((int32)(i + 1));
		macClocks[i].SaveXML(pcWriter, szName.Text());
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFlipFlopArray::LoadXML(CMarkupTag* pcTag)
{
	size	i;
	CChars	szName;
	bool	bLoaded;

	for (i = 0; i < GetGroupPins()->GetGroupCount(); i++)
	{
		szName.Init("state");
		szName.Append((int32)(i + 1));
		bLoaded = LoadStateBool(pcTag, szName.Text(), &mabStates[i]);
		szName.Kill();
		if (!bLoaded)
		{
			return false;
		}
		szName.Init("unset");
		szName.Append((int32)(i + 1));
		if (!pcTag->GetBoolAttribute(szName.Text(), &mabUnset[i]))
		{
			mabUnset[i] = false;
		}
		szName.Kill();
		szName.Init("clock");
		szName.Append((int32)(i + 1));
		bLoaded = macClocks[i].LoadSavedXML(pcTag, szName.Text());
		szName.Kill();
		if (!bLoaded)
		{
			return false;
		}
	}
	return true;
}

