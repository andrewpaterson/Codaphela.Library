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
#include "BaseLib/Logger.h"
#include "LongTime.h"
#include "Timeline.h"
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "ClockOscillator.h"


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.  fFrequency is in hertz.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CClockOscillatorPins> pPins, float32 fFrequency)
{
	Init(pcContainingSubcircuitSimulation, szName, pPins, fFrequency, FrequencyToTime(fFrequency) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CClockOscillatorPins> pPins, float32 fFrequency, int64 iInitialisationTime)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	miHalfCycleTime = FrequencyToTime(fFrequency) / 2;
	miInitialisationTime = iInitialisationTime;
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::Class(void)
{
	CIntegratedCircuit::Class();

	U_Int64(miHalfCycleTime);
	U_Int64(miInitialisationTime);
	U_Int64(miFullTicks);
	U_Bool(mbHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// Low, with no full ticks.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::ResetState(void)
{
	mbHigh = false;
	miFullTicks = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::SimulationStarted(CTimeline* pcTimeline)
{
	CreateTickEvent(pcTimeline, miInitialisationTime);
}


//////////////////////////////////////////////////////////////////////////
// Its only input is its enable.  Before its first tick it drives nothing.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CClockOscillatorPins*	pcPins;

	pcPins = GetClockOscillatorPins();
	if (IsEnabled(pcTimeline))
	{
		if (miFullTicks != 0)
		{
			WriteLevel(pcTimeline);
		}
		return;
	}
	pcPins->GetOutput()->WriteImpedance(pcTimeline);
	if (pcPins->GetOutputInverse() != NULL)
	{
		pcPins->GetOutputInverse()->WriteImpedance(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockOscillator::IsEnabled(CTimeline* pcTimeline)
{
	CLogicPort*		pcEnable;

	pcEnable = GetClockOscillatorPins()->GetEnable();
	return (pcEnable == NULL) || !pcEnable->Read(pcTimeline).IsLow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::WriteLevel(CTimeline* pcTimeline)
{
	CClockOscillatorPins*	pcPins;

	pcPins = GetClockOscillatorPins();
	pcPins->GetOutput()->WriteBool(pcTimeline, mbHigh);
	if (pcPins->GetOutputInverse() != NULL)
	{
		pcPins->GetOutputInverse()->WriteBool(pcTimeline, !mbHigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Toggles the output and schedules the next tick.  An unpowered clock
// stops ticking.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::ExecuteTick(CTimeline* pcTimeline)
{
	if (IsPowered(pcTimeline->GetTime()))
	{
		mbHigh = !mbHigh;
		if (mbHigh)
		{
			miFullTicks++;
		}

		CreateTickEvent(pcTimeline, miHalfCycleTime);
		if (IsEnabled(pcTimeline))
		{
			WriteLevel(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::CreateTickEvent(CTimeline* pcTimeline, int64 iDelay)
{
	CTickEvent::Schedule(iDelay, this, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The voltage the clock is driving towards; low until its first tick.
//
//////////////////////////////////////////////////////////////////////////
float32 CClockOscillator::GetInternalVoltage(int64 iTime)
{
	return GetClockOscillatorPins()->GetOutput()->GetVoltageConfigurationSource()->GetVoltageOut(mbHigh, GetVCC(iTime));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClockOscillator::GetType(void) { return CLOCK_OSCILLATOR_TYPE; }
int64 CClockOscillator::GetFullTicks(void) const { return miFullTicks; }
int64 CClockOscillator::GetHalfCycleTime(void) const { return miHalfCycleTime; }
CClockOscillatorPins* CClockOscillator::GetClockOscillatorPins(void) { return (CClockOscillatorPins*)&mpPins; }
void CClockOscillator::SetFullTicks(int64 iFullTicks) { miFullTicks = iFullTicks; }
bool CClockOscillator::IsHigh(void) const { return mbHigh; }
void CClockOscillator::SetHigh(bool bHigh) { mbHigh = bHigh; }


//////////////////////////////////////////////////////////////////////////
//
// In hertz, from its next tick on: one that is already scheduled stays at
// its time.  Its initialisation time is half a cycle again.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::SetFrequency(float32 fFrequency)
{
	miHalfCycleTime = FrequencyToTime(fFrequency) / 2;
	miInitialisationTime = miHalfCycleTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClockOscillator::GetStateXMLName(void) const { return "ClockOscillatorState"; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillator::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("high", IsHigh());
	pcWriter->Attribute("fullTicks", GetFullTicks());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockOscillator::LoadXML(CMarkupTag* pcTag)
{
	bool	bHigh;
	int64	iFullTicks;

	if (!pcTag->GetBoolAttribute("high", &bHigh) || !pcTag->GetInt64Attribute("fullTicks", &iFullTicks))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a true or false high and a whole number fullTicks.", NULL);
	}
	SetHigh(bHigh);
	SetFullTicks(iFullTicks);
	return true;
}

