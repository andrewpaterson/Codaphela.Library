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
#include "Trace.h"
#include "TraceChange.h"
#include "SignalWatch.h"
#include "StateXMLFields.h"
#include "ContactSwitch.h"


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.  uiClosed has a bit for each contact that is closed as it is
// drawn.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CContactSwitchPins> pPins, uint32 uiClosed)
{
	PreInit();

	muiDrawn = uiClosed;
	//noinspection RepeatedExpression: how the Init of every chip that remembers something ends.
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::Class(void)
{
	CIntegratedCircuit::Class();

	U_UInt32(muiClosed);
	U_UInt32(muiDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
// As it is drawn, telling no one.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::ResetState(void)
{
	size	i;

	muiClosed = muiDrawn;
	for (i = 0; i < NumContacts(); i++)
	{
		JoinContact(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its contacts are joined already, before anything drives them.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// It only passes on what is on its pins.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Opens and closes the contacts, and the traces that joins or parts are told.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::SetClosed(CTimeline* pcTimeline, uint32 uiClosed)
{
	CTraceChange	cChange;
	CPort*			pcA;
	CPort*			pcB;
	uint32			uiChanged;
	size			i;

	uiChanged = muiClosed ^ uiClosed;
	muiClosed = uiClosed;
	for (i = 0; i < NumContacts(); i++)
	{
		if (((uiChanged >> i) & 1) == 0)
		{
			continue;
		}
		pcA = GetContactSwitchPins()->GetA(i);
		pcB = GetContactSwitchPins()->GetB(i);
		cChange.Init(pcTimeline->GetTime());
		cChange.Add(pcA->GetTrace());
		cChange.Add(pcB->GetTrace());
		JoinContact(i);
		cChange.Notify(pcTimeline);
		cChange.Kill();
		if ((pcTimeline->GetSignalWatch() != NULL) && (pcB->GetTrace() != NULL))
		{
			pcTimeline->GetSignalWatch()->TraceJoined(pcB->GetTrace());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The contact joined if it is closed, and parted if it is not.
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::JoinContact(size uiContact)
{
	CPort*	pcB;

	pcB = GetContactSwitchPins()->GetB(uiContact);
	pcB->Unjoin();
	if (((muiClosed >> uiContact) & 1) != 0)
	{
		pcB->Join(GetContactSwitchPins()->GetA(uiContact), TRACE_PASS_ALL, TRACE_PASS_ALL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitch::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("closed", (int64)muiClosed);
}


//////////////////////////////////////////////////////////////////////////
//
// Its contacts are joined again without telling their traces' ports, whose own
// state is loaded with them.
//
//////////////////////////////////////////////////////////////////////////
bool CContactSwitch::LoadXML(CMarkupTag* pcTag)
{
	int64	iClosed;
	size	i;

	if (!LoadStateInt64(pcTag, "closed", 0, ((int64)1 << NumContacts()) - 1, &iClosed))
	{
		return false;
	}
	muiClosed = (uint32)iClosed;
	for (i = 0; i < NumContacts(); i++)
	{
		JoinContact(i);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CContactSwitch::NeedsPower(void) const { return false; }
bool CContactSwitch::IsSwitch(void) const { return true; }
const char* CContactSwitch::GetType(void) { return CONTACT_SWITCH_TYPE; }
const char* CContactSwitch::GetStateXMLName(void) const { return "SwitchState"; }
uint32 CContactSwitch::GetClosed(void) const { return muiClosed; }
uint32 CContactSwitch::GetDrawn(void) const { return muiDrawn; }
size CContactSwitch::NumContacts(void) { return GetContactSwitchPins()->NumContacts(); }
CContactSwitchPins* CContactSwitch::GetContactSwitchPins(void) { return (CContactSwitchPins*)&mpPins; }

