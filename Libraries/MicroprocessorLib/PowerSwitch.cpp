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
#include "LongTime.h"
#include "TickEvent.h"
#include "Timeline.h"
#include "Trace.h"
#include "TraceChange.h"
#include "StateXMLFields.h"
#include "PowerSwitch.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CPowerSwitchPins> pPins)
{
	PreInit();
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	miSwitchTime = NanosecondsToTime((int64)POWER_SWITCH_TIME);
	ResetState();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::Class(void)
{
	CIntegratedCircuit::Class();
	U_Int64(miSwitchTime);
	U_Bool(mbOn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::ResetState(void)
{
	mbOn = false;
	Join();
}


//////////////////////////////////////////////////////////////////////////
//
// Its input tells it once it has a voltage.
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// An input no one drives has no voltage, which is no more than the threshold.
//
//////////////////////////////////////////////////////////////////////////
bool CPowerSwitch::IsInputHigh(void)
{
	return GetPowerSwitchPins()->GetIn()->GetTarget() >= POWER_SWITCH_THRESHOLD;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	if (IsInputHigh() == mbOn)
	{
		Disconnect(pcTimeline);
	}
	else if (NumEvents() == 0)
	{
		CTickEvent::Schedule(miSwitchTime, this, pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It switches, and the traces that joins or parts are told.
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::ExecuteTick(CTimeline* pcTimeline)
{
	CTraceChange	cChange;

	mbOn = !mbOn;
	cChange.Init(pcTimeline->GetTime());
	cChange.Add(GetPowerSwitchPins()->GetSource()->GetTrace());
	cChange.Add(GetPowerSwitchPins()->GetDrain()->GetTrace());
	Join();
	cChange.Notify(pcTimeline);
	cChange.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::Join(void)
{
	GetPowerSwitchPins()->GetDrain()->Unjoin();
	if (mbOn)
	{
		GetPowerSwitchPins()->GetDrain()->Join(GetPowerSwitchPins()->GetSource(), TRACE_PASS_ALL, TRACE_PASS_ALL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPowerSwitch::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("on", mbOn);
}


//////////////////////////////////////////////////////////////////////////
//
// Its pins are joined again without telling their traces' ports, whose own state
// is loaded with them.
//
//////////////////////////////////////////////////////////////////////////
bool CPowerSwitch::LoadXML(CMarkupTag* pcTag)
{
	if (!LoadStateBool(pcTag, "on", &mbOn))
	{
		return false;
	}
	Join();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPowerSwitch::NeedsPower(void) const { return false; }
bool CPowerSwitch::IsSwitch(void) const { return true; }
const char* CPowerSwitch::GetType(void) { return POWER_SWITCH_TYPE; }
const char* CPowerSwitch::GetStateXMLName(void) const { return "PowerSwitchState"; }
bool CPowerSwitch::IsOn(void) const { return mbOn; }
CPowerSwitchPins* CPowerSwitch::GetPowerSwitchPins(void) { return (CPowerSwitchPins*)&mpPins; }

