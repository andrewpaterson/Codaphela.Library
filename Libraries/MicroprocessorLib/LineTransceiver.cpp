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
#include "LongTime.h"
#include "FixedVoltageConfiguration.h"
#include "LineTransceiver.h"


#define LINE_TRANSCEIVER_GROUPS			2
#define LINE_TRANSCEIVER_LINE			7.0f
#define LINE_TRANSCEIVER_LOW_IN			1.2f
#define LINE_TRANSCEIVER_HIGH_IN		1.7f
#define LINE_TRANSCEIVER_RESISTANCE		5000.0f
#define LINE_TRANSCEIVER_SLEW			1400  //Nanoseconds, 14V at 10V/us.
#define LINE_TRANSCEIVER_RECEIVE_TIME	500.0


//The levels of a line, made when first asked for.  It holds no memory, so it is never killed.
CFixedVoltageConfiguration	gcLineTransceiverVoltageConfiguration;
bool						gbLineTransceiverVoltageConfiguration = false;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CVoltageConfigurationSource* GetLineVoltageConfiguration(void)
{
	if (!gbLineTransceiverVoltageConfiguration)
	{
		gcLineTransceiverVoltageConfiguration.Init(5.0f, LINE_TRANSCEIVER_LOW_IN, LINE_TRANSCEIVER_HIGH_IN, -LINE_TRANSCEIVER_LINE, LINE_TRANSCEIVER_LINE, NanosecondsToTime((int64)LINE_TRANSCEIVER_SLEW), NanosecondsToTime((int64)LINE_TRANSCEIVER_SLEW));
		gbLineTransceiverVoltageConfiguration = true;
	}
	return &gcLineTransceiverVoltageConfiguration;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins, whose lines get their own levels.
//
//////////////////////////////////////////////////////////////////////////
void CLineTransceiver::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	size	i;

	PreInit();

	for (i = 0; i < pPins->GetGroupCount(); i++)
	{
		pPins->GetPin(LTR_DriverOut, i)->SetVoltageConfigurationSource(GetLineVoltageConfiguration());
		pPins->GetPin(LTR_ReceiverIn, i)->SetVoltageConfigurationSource(GetLineVoltageConfiguration());
		pPins->GetPin(LTR_ReceiverIn, i)->SetPullDown(LINE_TRANSCEIVER_RESISTANCE);
	}
	pPins->SetOutputDelay(LTR_ReceiverOut, LINE_TRANSCEIVER_RECEIVE_TIME);
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineTransceiver::Class(void)
{
	CIntegratedCircuit::Class();
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ELineTransceiverRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CLineTransceiver::GetRoles(SGroupPinRole* asRoles)
{
	asRoles[LTR_DriverIn].Init("TIN", 1, PT_Input, false);
	asRoles[LTR_ReceiverIn].Init("RIN", 1, PT_Input, false);
	asRoles[LTR_DriverOut].Init("TOUT", 1, PT_Output, false);
	asRoles[LTR_ReceiverOut].Init("ROUT", 1, PT_Output, false);
	return LTR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLineTransceiver::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A driver whose input isn't known drives what isn't known; a receiver's line
// always is, as its resistor holds it.
//
//////////////////////////////////////////////////////////////////////////
void CLineTransceiver::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size			uiRole;
	size			uiGroup;
	size			uiBit;
	CLogicPort*		pcOutput;
	STraceValue		sValue;

	if (!GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit) || (uiRole > LTR_ReceiverIn))
	{
		return;
	}
	pcOutput = GetGroupPins()->GetPin((uiRole == LTR_DriverIn) ? LTR_DriverOut : LTR_ReceiverOut, uiGroup);
	sValue = pcPort->Read(pcTimeline);
	if (sValue.IsHigh() || sValue.IsLow())
	{
		pcOutput->WriteBool(pcTimeline, sValue.IsLow());
	}
	else if (sValue.eValue == TV_Undriven)
	{
		pcOutput->WriteUnknown(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLineTransceiver::GetType(void) { return LINE_TRANSCEIVER_TYPE; }
CGroupPins* CLineTransceiver::GetGroupPins(void) { return (CGroupPins*)&mpPins; }

