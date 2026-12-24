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
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "Timeline.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "UpDownCounter.h"

//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	//noinspection RepeatedExpression: how the Init of every chip that remembers something ends.
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CUpDownCounter::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(SKnownBits, msCount);
	U_Unknown(SKnownBits, msTerminal);
	U_Unknown(CClockEdge, mcUp);
	U_Unknown(CClockEdge, mcDown);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see EUpDownCounterRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CUpDownCounter::GetRoles(SGroupPinRole* asRoles, size uiBits)
{
	asRoles[UDR_Data].Init("D", uiBits, PT_Input, false);
	asRoles[UDR_UpClock].Init("CPU", 1, PT_Input, false);
	asRoles[UDR_DownClock].Init("CPD", 1, PT_Input, false);
	asRoles[UDR_Reset].Init("MR", 1, PT_Input, false);
	asRoles[UDR_Load].Init("PL", 1, PT_Input, false);
	asRoles[UDR_Output].Init("Q", uiBits, PT_Output, false);
	asRoles[UDR_Carry].Init("TCU", 1, PT_Output, false);
	asRoles[UDR_Borrow].Init("TCD", 1, PT_Output, false);
	return UDR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::ResetState(void)
{
	PowerUpKnownBits(&msCount, GetGroupPins()->GetBitCount(UDR_Output));
	msTerminal.Init(3);
	mcUp.Init();
	mcDown.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::WriteOutputs(CTimeline* pcTimeline)
{
	ReadTerminal(pcTimeline, &msTerminal);
	GetGroupPins()->WriteKnownBits(pcTimeline, UDR_Output, 0, &msCount);
	msTerminal.WriteBit(pcTimeline, GetGroupPins()->GetPin(UDR_Carry, 0), 0);
	msTerminal.WriteBit(pcTimeline, GetGroupPins()->GetPin(UDR_Borrow, 0), 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, UDR_UpClock, UDR_Load);
	sTake.Init(pcPins->GetPin(UDR_Load, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(UDR_Reset, 0), false);
	pcInputs->AddTaken(pcPins, UDR_Data, 0, &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			uiRole;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	for (uiRole = UDR_UpClock; uiRole <= UDR_DownClock; uiRole++)
	{
		sTake.Init(pcPins->GetPin(uiRole, 0), true);
		pcInputs->AddPulse(sTake.pcClock, true, psTimes->fClockHigh);
		pcInputs->AddPulse(sTake.pcClock, false, psTimes->fClockLow);
		pcInputs->AddTime(pcPins->GetPin(UDR_Reset, 0), TV_Low, &sTake, psTimes->fRecovery, PART_NO_TIME);
		pcInputs->AddTime(pcPins->GetPin(UDR_Load, 0), TV_High, &sTake, psTimes->fRecovery, PART_NO_TIME);
	}
	pcInputs->AddPulse(pcPins->GetPin(UDR_Reset, 0), true, psTimes->fResetPulse);
	pcInputs->AddPulse(pcPins->GetPin(UDR_Load, 0), false, psTimes->fLoadPulse);
	sTake.Init(pcPins->GetPin(UDR_Load, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(UDR_Reset, 0), false);
	pcInputs->AddTimes(pcPins, UDR_Data, 0, &sTake, psTimes->fSetup, psTimes->fHold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;
	bool			bUp;
	bool			bDown;
	SKnownBits		sCount;
	SKnownBits		sTerminal;
	uint32			uiChanges;

	pcPins = GetGroupPins();
	bUp = (pcPort == pcPins->GetPin(UDR_UpClock, 0)) && mcUp.Rises(pcPort->Read(pcTimeline));
	bDown = (pcPort == pcPins->GetPin(UDR_DownClock, 0)) && mcDown.Rises(pcPort->Read(pcTimeline));
	sCount = msCount;
	ReadCount(pcTimeline, bUp, bDown, &sCount);
	uiChanges = sCount.GetChanges(&msCount);
	msCount = sCount;
	pcPins->WriteKnownBits(pcTimeline, UDR_Output, 0, &msCount, uiChanges);

	ReadTerminal(pcTimeline, &sTerminal);
	uiChanges = sTerminal.GetChanges(&msTerminal);
	msTerminal = sTerminal;
	if ((uiChanges & 1) != 0)
	{
		msTerminal.WriteBit(pcTimeline, pcPins->GetPin(UDR_Carry, 0), 0);
	}
	if ((uiChanges & 2) != 0)
	{
		msTerminal.WriteBit(pcTimeline, pcPins->GetPin(UDR_Borrow, 0), 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the count becomes with the inputs as they are, one of its clocks
// having risen or not.
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::ReadCount(CTimeline* pcTimeline, bool bUp, bool bDown, SKnownBits* psCount)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	if (pcPins->IsHigh(pcTimeline, UDR_Reset, 0))
	{
		psCount->Init();
	}
	else if (pcPins->IsLow(pcTimeline, UDR_Load, 0))
	{
		pcPins->ReadKnownBits(pcTimeline, UDR_Data, 0, psCount);
	}
	else if (psCount->uiUnknown != 0)
	{
		//What an unknown count counts to isn't known either.
		psCount->Init(0, GetMask());
	}
	else if (bUp && pcPins->IsHigh(pcTimeline, UDR_DownClock, 0))
	{
		psCount->Init((psCount->uiValue + 1) & GetMask());
	}
	else if (bDown && pcPins->IsHigh(pcTimeline, UDR_UpClock, 0))
	{
		psCount->Init((psCount->uiValue - 1) & GetMask());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// TCU then TCD, each high unless its clock is low and the count at its end.
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::ReadTerminal(CTimeline* pcTimeline, SKnownBits* psTerminal)
{
	uint32	uiValue;
	uint32	uiUnknown;
	size	i;

	uiValue = 3;
	uiUnknown = 0;
	for (i = 0; i < 2; i++)
	{
		if (GetGroupPins()->IsLow(pcTimeline, UDR_UpClock + i, 0))
		{
			if (msCount.uiUnknown != 0)
			{
				uiUnknown |= 1 << i;
			}
			else if (msCount.uiValue == ((i == 0) ? GetMask() : 0))
			{
				uiValue &= ~(1 << i);
			}
		}
	}
	psTerminal->Init(uiValue, uiUnknown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUpDownCounter::SaveXML(CXMLWriter* pcWriter)
{
	msCount.SaveXML(pcWriter, "count");
	msTerminal.SaveXML(pcWriter, "terminal");
	mcUp.SaveXML(pcWriter, "up");
	mcDown.SaveXML(pcWriter, "down");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUpDownCounter::LoadXML(CMarkupTag* pcTag)
{
	return msCount.LoadXML(pcTag, "count", GetMask()) && msTerminal.LoadXML(pcTag, "terminal", 3) && mcUp.LoadXML(pcTag, "up") && mcDown.LoadXML(pcTag, "down");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUpDownCounter::GetType(void) { return UP_DOWN_COUNTER_TYPE; }
const char* CUpDownCounter::GetStateXMLName(void) const { return "UpDownCounterState"; }
CGroupPins* CUpDownCounter::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
uint32 CUpDownCounter::GetCount(void) const { return msCount.uiValue; }
uint32 CUpDownCounter::GetMask(void) { return GetGroupPins()->GetBitMask(UDR_Output); }

