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
#include <math.h>
#include "BaseLib/ConstructorCall.h"
#include "LongTime.h"
#include "Timeline.h"
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "LTC6903.h"


#define LTC6903_BASE_FREQUENCY		2078.0
#define LTC6903_DAC_STEPS			1024
#define LTC6903_REGISTER_BITS		16
#define LTC6903_MAX_REGISTER		0xffff

//The least its serial pins need, in nanoseconds.
#define LTC6903_CLOCK_PULSE			25.0
#define LTC6903_LATCH_PULSE			400.0
#define LTC6903_FIRST_CLOCK			20.0
#define LTC6903_DATA_TIME			10.0


//The register's CNF bits.
#define LTC6903_CLOCK_OFF			1
#define LTC6903_INVERSE_OFF			2
#define LTC6903_POWERED_DOWN		3


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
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
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CLTC6903::Class(void)
{
	CIntegratedCircuit::Class();

	U_UInt32(muiRegister);
	U_UInt32(muiShift);
	U_UInt32(muiShifted);
	U_Bool(mbHigh);
	U_Unknown(CClockEdge, mcSerialClock);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ELTC6903Role), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CLTC6903::GetRoles(SGroupPinRole* asRoles)
{
	const char*	aszNames[LTCR_Count] = { "SDI", "SCK", "SEN", "OE", "CLK", "CLKB" };
	size		i;

	for (i = 0; i < LTCR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], 1, (i >= LTCR_Clock) ? PT_Output : PT_Input, false);
	}
	return LTCR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::ResetState(void)
{
	muiRegister = 0;
	muiShift = 0;
	muiShifted = 0;
	mbHigh = false;
	mcSerialClock.InitLow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::SimulationStarted(CTimeline* pcTimeline)
{
	ScheduleHalfCycle(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::WriteOutputs(CTimeline* pcTimeline)
{
	uint32	uiConfiguration;
	bool	bEnabled;

	uiConfiguration = muiRegister & LTC6903_POWERED_DOWN;
	bEnabled = GetGroupPins()->IsHigh(pcTimeline, LTCR_OutputEnable, 0);
	GetGroupPins()->WriteBits(pcTimeline, LTCR_Clock, 0, (bEnabled && mbHigh && ((uiConfiguration & LTC6903_CLOCK_OFF) == 0)) ? 1 : 0);
	GetGroupPins()->WriteBits(pcTimeline, LTCR_ClockInverse, 0, (bEnabled && !mbHigh && ((uiConfiguration & LTC6903_INVERSE_OFF) == 0)) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, LTCR_SerialClock, LTCR_OutputEnable);
	sTake.Init(pcPins->GetPin(LTCR_SerialClock, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(LTCR_SerialEnable, 0), false);
	pcInputs->AddTaken(pcPins, LTCR_SerialData, 0, &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	sTake.Init(pcPins->GetPin(LTCR_SerialClock, 0), true);
	pcInputs->AddClock(sTake.pcClock, LTC6903_CLOCK_PULSE, LTC6903_CLOCK_PULSE);
	pcInputs->AddReset(pcPins->GetPin(LTCR_SerialEnable, 0), true, &sTake, LTC6903_LATCH_PULSE, LTC6903_FIRST_CLOCK);
	sTake.OnlyWhile(pcPins->GetPin(LTCR_SerialEnable, 0), false);
	pcInputs->AddTimes(pcPins, LTCR_SerialData, 0, &sTake, LTC6903_DATA_TIME, LTC6903_DATA_TIME);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	if (pcPort == pcPins->GetPin(LTCR_SerialEnable, 0))
	{
		muiShifted = 0;
	}
	else if (pcPort == pcPins->GetPin(LTCR_SerialClock, 0))
	{
		if (mcSerialClock.Rises(pcPort->Read(pcTimeline)) && pcPins->IsLow(pcTimeline, LTCR_SerialEnable, 0))
		{
			ShiftIn(pcTimeline);
		}
	}
	else if (pcPort == pcPins->GetPin(LTCR_OutputEnable, 0))
	{
		WriteOutputs(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bit on SDI, and the eight it completes into their byte of the
// register.
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::ShiftIn(CTimeline* pcTimeline)
{
	if (muiShifted == LTC6903_REGISTER_BITS)
	{
		return;
	}
	muiShift = ((muiShift << 1) | (GetGroupPins()->IsHigh(pcTimeline, LTCR_SerialData, 0) ? 1 : 0)) & 0xff;
	muiShifted++;
	if (muiShifted == LTC6903_REGISTER_BITS / 2)
	{
		SetRegister(pcTimeline, (muiShift << 8) | (muiRegister & 0xff));
	}
	else if (muiShifted == LTC6903_REGISTER_BITS)
	{
		SetRegister(pcTimeline, (muiRegister & 0xff00) | muiShift);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A half cycle under way is dropped for one of the new length.
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::SetRegister(CTimeline* pcTimeline, uint32 uiRegister)
{
	if (uiRegister == muiRegister)
	{
		return;
	}
	muiRegister = uiRegister;
	CIntegratedCircuit::Disconnect(pcTimeline);
	ScheduleHalfCycle(pcTimeline);
	WriteOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::ScheduleHalfCycle(CTimeline* pcTimeline)
{
	if (IsRunning())
	{
		CTickEvent::Schedule(FrequencyToTime(GetFrequency()) / 2, this, pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::ExecuteTick(CTimeline* pcTimeline)
{
	mbHigh = !mbHigh;
	ScheduleHalfCycle(pcTimeline);
	WriteOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CLTC6903::GetFrequency(void) const
{
	uint32	uiOctave;
	uint32	uiDAC;

	uiOctave = muiRegister >> 12;
	uiDAC = (muiRegister >> 2) & (LTC6903_DAC_STEPS - 1);
	return ldexp(LTC6903_BASE_FREQUENCY, (int)uiOctave) / (2.0 - (float64)uiDAC / LTC6903_DAC_STEPS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLTC6903::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("register", (int64)muiRegister);
	pcWriter->Attribute("shift", (int64)muiShift);
	pcWriter->Attribute("shifted", (int64)muiShifted);
	pcWriter->Attribute("high", mbHigh);
	mcSerialClock.SaveXML(pcWriter, "clock");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLTC6903::LoadXML(CMarkupTag* pcTag)
{
	int64	iRegister;
	int64	iShift;
	int64	iShifted;

	if (!LoadStateInt64(pcTag, "register", 0, LTC6903_MAX_REGISTER, &iRegister) || !LoadStateInt64(pcTag, "shift", 0, 0xff, &iShift) ||
		!LoadStateInt64(pcTag, "shifted", 0, LTC6903_REGISTER_BITS, &iShifted) || !LoadStateBool(pcTag, "high", &mbHigh) ||
		!mcSerialClock.LoadSavedXML(pcTag, "clock"))
	{
		return false;
	}
	muiRegister = (uint32)iRegister;
	muiShift = (uint32)iShift;
	muiShifted = (uint32)iShifted;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLTC6903::GetType(void) { return LTC6903_TYPE; }
const char* CLTC6903::GetStateXMLName(void) const { return "LTC6903State"; }
CGroupPins* CLTC6903::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
uint32 CLTC6903::GetRegister(void) const { return muiRegister; }
bool CLTC6903::IsRunning(void) const { return (muiRegister & LTC6903_POWERED_DOWN) != LTC6903_POWERED_DOWN; }

