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
#include "Timeline.h"
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "SwitchDebouncer.h"


//////////////////////////////////////////////////////////////////////////
//
// A MAX6816's debounce time.
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CSwitchDebouncerPins> pPins)
{
	PreInit();
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	miDebounceTime = NanosecondsToTime((int64)SWITCH_DEBOUNCER_TIME);
	ResetState();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::Class(void)
{
	CIntegratedCircuit::Class();
	U_Int64(miDebounceTime);
	U_Bool(mbOut);
}


//////////////////////////////////////////////////////////////////////////
//
// As with its switch open.
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::ResetState(void)
{
	mbOut = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::SimulationStarted(CTimeline* pcTimeline)
{
	Follow(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::WriteOutputs(CTimeline* pcTimeline)
{
	GetSwitchDebouncerPins()->GetOut()->WriteBool(pcTimeline, mbOut);
}


//////////////////////////////////////////////////////////////////////////
//
// The output as the input is now.  The pull-up has an open switch high, so only
// a low is one that is closed.
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::Follow(CTimeline* pcTimeline)
{
	Disconnect(pcTimeline);
	mbOut = !GetSwitchDebouncerPins()->GetIn()->Read(pcTimeline).IsLow();
	WriteOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::VccChanged(CTimeline* pcTimeline, float32 fOldVcc)
{
	CIntegratedCircuit::VccChanged(pcTimeline, fOldVcc);
	if (fOldVcc < SWITCH_DEBOUNCER_LOCKOUT_VOLTAGE)
	{
		Follow(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The debounce time starts as the input leaves what is put out, and is given up
// if it comes back.
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	STraceValue	sValue;

	sValue = pcPort->Read(pcTimeline);
	if ((!sValue.IsLow() && !sValue.IsHigh()) || (pcPort != GetSwitchDebouncerPins()->GetIn()))
	{
		return;
	}
	if (sValue.IsHigh() == mbOut)
	{
		Disconnect(pcTimeline);
	}
	else if (NumEvents() == 0)
	{
		CTickEvent::Schedule(miDebounceTime, this, pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::ExecuteTick(CTimeline* pcTimeline)
{
	mbOut = !mbOut;
	WriteOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwitchDebouncer::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("out", mbOut);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSwitchDebouncer::LoadXML(CMarkupTag* pcTag)
{
	return LoadStateBool(pcTag, "out", &mbOut);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwitchDebouncer::GetType(void) { return SWITCH_DEBOUNCER_TYPE; }
const char* CSwitchDebouncer::GetStateXMLName(void) const { return "SwitchDebouncerState"; }
void CSwitchDebouncer::SetDebounceTime(int64 iDebounceTime) { miDebounceTime = iDebounceTime; }
int64 CSwitchDebouncer::GetDebounceTime(void) const { return miDebounceTime; }
CSwitchDebouncerPins* CSwitchDebouncer::GetSwitchDebouncerPins(void) { return (CSwitchDebouncerPins*)&mpPins; }

