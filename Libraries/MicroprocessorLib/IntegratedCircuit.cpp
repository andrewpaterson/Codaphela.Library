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
#include "BaseLib/Logger.h"
#include "Voltage.h"
#include "Timeline.h"
#include "Trace.h"
#include "PowerInPort.h"
#include "LogicPort.h"
#include "Circuit.h"
#include "CircuitSimulation.h"
#include "IntegratedCircuitEvent.h"
#include "IntegratedCircuit.h"


class CSubcircuitSimulation;
class CMarkupTag;
class CXMLWriter;


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins and adds the chip to its circuit, which keeps it.  The
// state is created by Reset.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CPins> pPins)
{
	PreInit();

	CCircuitComponent::Init(pcContainingSubcircuitSimulation, szName);
	mpPins = pPins;
	mpPins->SetIntegratedCircuit(this);
	mapcEvents.Init();
	mszPartNumber.Init();
	mbPowered = false;
	mfPoweredVcc = NoVoltage();
	mfPoweredSecondVcc = NoVoltage();
	GetCircuit()->Add(this);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Class(void)
{
	CCircuitComponent::Class();

	M_Pointer(mpPins);
	U_Unknown(CArrayEventPtr, mapcEvents);
	U_String(mszPartNumber);
	U_Bool(mbPowered);
	U_Float32(mfPoweredVcc);
	U_Float32(mfPoweredSecondVcc);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the chip's own events off the timeline.  Its pins, which may be
// freed before or after it, take their ports' events off and disconnect
// the ports without telling anyone.  To take a chip out of a running
// simulation call DisconnectPorts first.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Free(void)
{
	Disconnect(GetTimeline());
	mszPartNumber.Kill();
	mapcEvents.Kill();

	CCircuitComponent::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Called by a CTickEvent.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::ExecuteTick(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A power port connected, cut or left undriven may have changed the
// chip's power.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::TraceConnected(CTimeline* pcTimeline, CPort* pcPort)
{
	if (pcPort->IsPowerIn())
	{
		PowerChanged(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the chip if its power has come, stops it if its power has gone,
// and if only its VCC (or its second VCC) has moved has the ports powered
// from it write again at the new VCC and read their traces at its
// thresholds.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::PowerChanged(CTimeline* pcTimeline)
{
	int64	iTime;
	bool	bPowered;
	bool	bWasPowered;
	float32	fVcc;
	float32	fOldVcc;
	float32	fSecondVcc;
	float32	fOldSecondVcc;

	iTime = pcTimeline->GetTime();
	bPowered = IsPowered(iTime);
	fVcc = GetVCC(iTime);
	fOldVcc = mfPoweredVcc;
	fSecondVcc = GetSecondVCC(iTime);
	fOldSecondVcc = mfPoweredSecondVcc;
	bWasPowered = mbPowered;
	if (bPowered && !bWasPowered)
	{
		Start(pcTimeline);
	}
	else if (!bPowered && bWasPowered)
	{
		Stop(pcTimeline);
	}
	mbPowered = bPowered;
	mfPoweredVcc = fVcc;
	mfPoweredSecondVcc = fSecondVcc;
	if (bPowered && bWasPowered && (fVcc != fOldVcc))
	{
		VccChanged(pcTimeline, fOldVcc);
	}
	if (bPowered && bWasPowered && IsVoltage(fSecondVcc) && (fSecondVcc != fOldSecondVcc))
	{
		SupplyChanged(pcTimeline, mpPins->GetSecondVoltageCommon(), fOldSecondVcc);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's VCC has moved from fOldVcc while it has power.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::VccChanged(CTimeline* pcTimeline, float32 fOldVcc)
{
	SupplyChanged(pcTimeline, mpPins->GetVoltageCommon(), fOldVcc);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports powered from pcSupply, which has moved from fOldVcc, write
// again at the new VCC and read their traces at its thresholds.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: both go over the logic ports, all this shares with RemoveAllEvents.
void CIntegratedCircuit::SupplyChanged(CTimeline* pcTimeline, CPowerInPort* pcSupply, float32 fOldVcc)
{
	size	i;
	CPort*	pcPort;

	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		pcPort = mpPins->GetPort(i);
		if (pcPort->IsLogicPort() && (((CLogicPort*)pcPort)->GetSupply() == pcSupply))
		{
			((CLogicPort*)pcPort)->VccChanged(pcTimeline, fOldVcc);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the chip's own events off the timeline, as Logicim's
// IntegratedCircuit.disconnect.  The ports are disconnected separately.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Disconnect(CTimeline* pcTimeline)
{
	CArrayEventPtr	apcEvents;
	size			i;

	apcEvents.Init();
	for (i = 0; i < mapcEvents.NumElements(); i++)
	{
		apcEvents.Add(mapcEvents.GetPtr(i));
	}
	pcTimeline->RemoveAll(&apcEvents);
	apcEvents.Kill();
	mapcEvents.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the chip again with new state, and if it has power drives its
// outputs from it and reads the inputs that only supplies and pulls
// hold, which no slew will tell it about; without power it starts when
// its power comes, see PowerChanged.  Its events must already be off the timeline, as when
// the timeline is new.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Reset(CTimeline* pcTimeline)
{
	int64	iTime;

	ResetEventsAndPorts();
	ResetState();
	iTime = pcTimeline->GetTime();
	mbPowered = IsPowered(iTime);
	mfPoweredVcc = GetVCC(iTime);
	mfPoweredSecondVcc = GetSecondVCC(iTime);
	if (mbPowered)
	{
		SimulationStarted(pcTimeline);
		WriteOutputs(pcTimeline);
		ReadInputs(pcTimeline, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets the chip's events and resets its ports, before it starts again.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::ResetEventsAndPorts(void)
{
	size	i;

	mapcEvents.ReInit();
	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		mpPins->GetPort(i)->Reset();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bit the chip remembers as its power comes, see
// CCircuitSimulation::NextPowerUpBit.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::PowerUpBit(void)
{
	CCircuitSimulation*	pcSimulation;

	pcSimulation = (CCircuitSimulation*)GetTimeline()->GetContext();
	if (pcSimulation != NULL)
	{
		return pcSimulation->NextPowerUpBit();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// uiBits power-up bits, the lowest first.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIntegratedCircuit::PowerUpBits(size uiBits)
{
	size	i;
	uint32	uiValue;

	uiValue = 0;
	for (i = 0; i < uiBits; i++)
	{
		if (PowerUpBit())
		{
			uiValue |= 1 << i;
		}
	}
	return uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the chip remembers isn't known as its power comes, so its
// outputs are driven at VCC/2 until it is reset or clocked.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::IsPowerUpUnknown(void)
{
	CCircuitSimulation*	pcSimulation;

	pcSimulation = (CCircuitSimulation*)GetTimeline()->GetContext();
	return (pcSimulation != NULL) && (pcSimulation->GetPowerUpState() == PUS_HalfSupply);
}


//////////////////////////////////////////////////////////////////////////
//
// What a chip remembers as its power comes: every bit unknown, or from
// PowerUpBits.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::PowerUpKnownBits(SKnownBits* psBits, size uiBits)
{
	psBits->Init(PowerUpBits(uiBits), IsPowerUpUnknown() ? (uint32)((1ULL << uiBits) - 1) : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the chip's events and its ports' events off the timeline.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::RemoveAllEvents(CTimeline* pcTimeline)
{
	size	i;
	CPort*	pcPort;

	Disconnect(pcTimeline);
	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		pcPort = mpPins->GetPort(i);
		if (pcPort->IsLogicPort())
		{
			((CLogicPort*)pcPort)->RemoveEvents(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's power has come while the simulation runs: it starts as from
// power up, and reads the inputs that other chips already drive, which
// no transition will tell it about.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Start(CTimeline* pcTimeline)
{
	RemoveAllEvents(pcTimeline);
	Reset(pcTimeline);
	ReadInputs(pcTimeline, true);
}


//////////////////////////////////////////////////////////////////////////
//
// A transition next tick for each input whose trace is at a level and
// is driven by another chip (bLogicDriven) or only by supplies and pulls.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::ReadInputs(CTimeline* pcTimeline, bool bLogicDriven)
{
	size	i;
	CPort*	pcPort;
	CTrace*	pcTrace;

	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		pcPort = mpPins->GetPort(i);
		pcTrace = pcPort->GetTrace();
		if (pcPort->IsLogicPort() && (pcPort->GetPortType() != PT_Output) && (pcTrace != NULL))
		{
			if (pcTrace->HasLogicDriver(pcTimeline->GetTime()) == bLogicDriven)
			{
				((CLogicPort*)pcPort)->ReadTraceLevel(pcTimeline);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's power has gone: it forgets what it was doing and its
// outputs stop driving, which the ports on their traces are told.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Stop(CTimeline* pcTimeline)
{
	size		i;
	CPort*		pcPort;
	CLogicPort*	pcLogicPort;

	RemoveAllEvents(pcTimeline);
	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		pcPort = mpPins->GetPort(i);
		if (pcPort->IsLogicPort())
		{
			pcLogicPort = (CLogicPort*)pcPort;
			if (!pcLogicPort->GetOutput()->IsNone())
			{
				pcLogicPort->WriteImpedance(pcTimeline);
			}
		}
	}
	PowerGone(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The chip has just stopped.  Chips that do more to their traces than drive
// them, as a switch does, override it.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::PowerGone(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Sets what the chip remembers back to how it starts.  Chips with nothing
// to remember don't override it.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::ResetState(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Drives the outputs from what the chip remembers.  Chips whose outputs
// don't come from what they remember don't override it.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::WriteOutputs(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The element what the chip remembers is saved in, or NULL if it remembers
// nothing beyond its ports and events.
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegratedCircuit::GetStateXMLName(void) const
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes what the chip remembers into its GetStateXMLName element, which
// the caller has begun.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::SaveXML(CXMLWriter* pcWriter)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Sets what the chip remembers from its GetStateXMLName element.  False
// (and an error logged) if the element is bad.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::LoadXML(CMarkupTag* pcTag)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CIntegratedCircuit::GetVCC(int64 iTime)
{
	return mpPins->GetVoltageCommon()->GetVoltageIn(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
// No voltage for a chip with one supply.
//
//////////////////////////////////////////////////////////////////////////
float32 CIntegratedCircuit::GetSecondVCC(int64 iTime)
{
	if (mpPins->GetSecondVoltageCommon() == NULL)
	{
		return NoVoltage();
	}
	return mpPins->GetSecondVoltageCommon()->GetVoltageIn(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CIntegratedCircuit::GetGND(int64 iTime)
{
	return mpPins->GetVoltageGround()->GetVoltageIn(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
// GND is zero and VCC, and a second VCC if it has one, are ones the chip
// works at.  Always for a chip that needs no power.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::IsPowered(int64 iTime)
{
	float32		fGnd;

	if (!NeedsPower())
	{
		return true;
	}
	fGnd = GetGND(iTime);
	if (!IsVoltage(fGnd) || (fGnd != 0.0f))
	{
		return false;
	}
	return IsVccPowered(GetVCC(iTime)) && ((mpPins->GetSecondVoltageCommon() == NULL) || IsVccPowered(GetSecondVCC(iTime)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the chip's family works at fVcc, see
// CVoltageConfigurationSource::IsPowered; any above zero for a chip with
// no family.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::IsVccPowered(float32 fVcc)
{
	CVoltageConfigurationSource*	pcSource;

	pcSource = GetVoltageConfigurationSource();
	if (pcSource != NULL)
	{
		return pcSource->IsPowered(fVcc);
	}
	return IsVoltage(fVcc) && (fVcc > 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// An instrument, as an oscilloscope, runs whether or not the circuit has
// power.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::NeedsPower(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How the chip uses its inputs, added to pcInputs.  None for one whose inputs
// only go through to its outputs, as a gate.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::GetChipInputs(CChipInputs* pcInputs) {}


//////////////////////////////////////////////////////////////////////////
//
// How long its inputs must be there for, from its part's times, NULL if there are
// none.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::SetPartNumber(const char* szPartNumber) { mszPartNumber.Set(szPartNumber); }
const char* CIntegratedCircuit::GetPartNumber(void) { return mszPartNumber.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether its outputs only join what's on them (CBusSwitch).
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::IsSwitch(void) const { return false; }


//////////////////////////////////////////////////////////////////////////
//
// The family of the chip's first logic port that has one, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CVoltageConfigurationSource* CIntegratedCircuit::GetVoltageConfigurationSource(void)
{
	size							i;
	CPort*							pcPort;
	CVoltageConfigurationSource*	pcSource;

	for (i = 0; i < mpPins->NumPorts(); i++)
	{
		pcPort = mpPins->GetPort(i);
		if (pcPort->IsLogicPort())
		{
			pcSource = ((CLogicPort*)pcPort)->GetVoltageConfigurationSource();
			if (pcSource != NULL)
			{
				return pcSource;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Called by CIntegratedCircuitEvent::Init.
//
//////////////////////////////////////////////////////////////////////////
void CIntegratedCircuit::Add(CIntegratedCircuitEvent* pcEvent)
{
	mapcEvents.Add(pcEvent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIntegratedCircuit::Remove(CIntegratedCircuitEvent* pcEvent)
{
	size	i;
	CChars	sz;

	for (i = 0; i < mapcEvents.NumElements(); i++)
	{
		if (mapcEvents.GetPtr(i) == pcEvent)
		{
			mapcEvents.RemoveAt(i, true);
			return true;
		}
	}

	sz.Init(" Cannot remove event on ");
	AppendDescription(&sz);
	sz.Append(".");
	gcLogger.Error2(__METHOD__, sz.Text(), NULL);
	sz.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPins* CIntegratedCircuit::GetPins(void) { return &mpPins; }
CPort* CIntegratedCircuit::GetPort(const char* szName) { return mpPins->GetPort(szName); }
CPort* CIntegratedCircuit::GetPort(size uiIndex) { return mpPins->GetPort(uiIndex); }
size CIntegratedCircuit::NumPorts(void) { return mpPins->NumPorts(); }
size CIntegratedCircuit::NumEvents(void) const { return mapcEvents.NumElements(); }
CEvent* CIntegratedCircuit::GetEvent(size uiIndex) { return mapcEvents.SafeGetPtr(uiIndex); }

