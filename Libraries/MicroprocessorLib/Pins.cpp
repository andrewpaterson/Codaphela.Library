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
#include "PowerInPort.h"
#include "PowerPinNames.h"
#include "LogicPort.h"
#include "LogicPortBus.h"
#include "IntegratedCircuit.h"
#include "Pins.h"


//////////////////////////////////////////////////////////////////////////
//
// Adds the VCC and GND ports.  Subclasses add their logic ports after
// calling this.
//
//////////////////////////////////////////////////////////////////////////
void CPins::Init(void)
{
	PreInit();

	CPortHolder::InitPorts();
	mpcIntegratedCircuit = NULL;

	mpcVCC = NewMalloc<CPowerInPort>();
	mpcVCC->Init(PT_PowerIn, POWER_PIN_VCC, this);
	mpcGND = NewMalloc<CPowerInPort>();
	mpcGND->Init(PT_PowerIn, POWER_PIN_GND, this);
	mpcSecondVCC = NULL;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPins::Class(void)
{
	Transient();  //Built with its component: never saved.
	U_Unknown(CArrayPortPtr, mapcPorts);
	U_Pointer(mpcIntegratedCircuit);
	U_Pointer(mpcVCC);
	U_Pointer(mpcGND);
	U_Pointer(mpcSecondVCC);
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's second VCC, "VCCB", added the first time.
//
//////////////////////////////////////////////////////////////////////////
CPowerInPort* CPins::AddSecondVcc(void)
{
	if (mpcSecondVCC == NULL)
	{
		mpcSecondVCC = NewMalloc<CPowerInPort>();
		mpcSecondVCC->Init(PT_PowerIn, POWER_PIN_VCC_B, this);
	}
	return mpcSecondVCC;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CPins::AddLogicPort(EPortType eType, const char* szName, CVoltageConfigurationSource* pcVoltageConfiguration)
{
	CLogicPort*	pcPort;

	pcPort = NewMalloc<CLogicPort>();
	pcPort->Init(eType, this, szName, pcVoltageConfiguration);
	return pcPort;
}


//////////////////////////////////////////////////////////////////////////
//
// Inits pcBus with uiCount new ports, the least significant first, named
// as CalculatePortName does: "Data 0" up.
//
//////////////////////////////////////////////////////////////////////////
void CPins::AddLogicPorts(CLogicPortBus* pcBus, size uiCount, EPortType eType, const char* szName, CVoltageConfigurationSource* pcVoltageConfiguration)
{
	size	i;
	CChars	szPortName;

	pcBus->Init();
	for (i = 0; i < uiCount; i++)
	{
		szPortName.Init();
		CalculatePortName(&szPortName, szName, i, uiCount);
		pcBus->Add(AddLogicPort(eType, szPortName.Text(), pcVoltageConfiguration));
		szPortName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the logic ports' events off the timeline, then kills and frees
// the ports, which disconnects them from their traces.  The chip may
// already have been freed in the same batch; its memory, and its
// containing subcircuit simulation, are still there.
//
//////////////////////////////////////////////////////////////////////////
void CPins::Free(void)
{
	CTimeline*	pcTimeline;
	size		i;
	CPort*		pcPort;

	if (mpcIntegratedCircuit != NULL)
	{
		pcTimeline = mpcIntegratedCircuit->GetTimeline();
		for (i = 0; i < mapcPorts.NumElements(); i++)
		{
			pcPort = mapcPorts.GetPtr(i);
			if (pcPort->IsLogicPort())
			{
				((CLogicPort*)pcPort)->RemoveEvents(pcTimeline);
			}
		}
	}

	mpcVCC = NULL;
	mpcGND = NULL;
	mpcSecondVCC = NULL;
	mpcIntegratedCircuit = NULL;
	CPortHolder::KillPorts();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPins::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	mpcIntegratedCircuit->InputTransition(pcTimeline, pcPort);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPins::TraceConnected(CTimeline* pcTimeline, CPort* pcPort)
{
	mpcIntegratedCircuit->TraceConnected(pcTimeline, pcPort);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CPins::GetComponentName(void)
{
	return mpcIntegratedCircuit->GetComponentName();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPins::AppendDescription(CChars* psz)
{
	mpcIntegratedCircuit->AppendDescription(psz);
}


//////////////////////////////////////////////////////////////////////////
//
// szName, then " i" if there is more than one buffer, like "In 2".
//
//////////////////////////////////////////////////////////////////////////
void CPins::CalculatePortName(CChars* psz, const char* szName, size i, size uiBufferCount)
{
	psz->Append(szName);
	if (uiBufferCount > 1)
	{
		psz->Append(' ');
		psz->Append(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A port of a chip of groups of bits, named as 74 series parts name them:
// the group's number first if there's more than one group ("1D"), and the
// bit's after if there's more than one bit ("D0", "1D0").  uiGroup and
// uiBit are from 0; groups are numbered from 1 and bits from 0.
//
//////////////////////////////////////////////////////////////////////////
void CPins::CalculateGroupPortName(CChars* psz, size uiGroup, size uiGroupCount, const char* szName, size uiBit, size uiBitCount)
{
	if (uiGroupCount > 1)
	{
		psz->Append((int32)(uiGroup + 1));
	}
	psz->Append(szName);
	if (uiBitCount > 1)
	{
		psz->Append((int32)uiBit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A port with no logic levels, one of a group's, named as those are.
//
//////////////////////////////////////////////////////////////////////////
CPort* CPins::AddGroupPort(size uiGroup, size uiGroupCount, const char* szName, EPortType eType)
{
	CPort*	pcPort;
	CChars	szPin;

	szPin.Init();
	CalculateGroupPortName(&szPin, uiGroup, uiGroupCount, szName, 0, 1);
	pcPort = NewMalloc<CPort>();
	pcPort->Init(eType, szPin.Text(), this);
	szPin.Kill();
	return pcPort;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPins::SetIntegratedCircuit(CIntegratedCircuit* pcIntegratedCircuit) { mpcIntegratedCircuit = pcIntegratedCircuit; }
CIntegratedCircuit* CPins::GetIntegratedCircuit(void) const { return mpcIntegratedCircuit; }
CCircuitComponent* CPins::GetComponent(void) { return mpcIntegratedCircuit; }
const char* CPins::GetType(void) const { return mpcIntegratedCircuit->GetType(); }
CPowerInPort* CPins::GetVoltageCommon(void) const { return mpcVCC; }
CPowerInPort* CPins::GetVoltageGround(void) const { return mpcGND; }
CPowerInPort* CPins::GetSecondVoltageCommon(void) const { return mpcSecondVCC; }

