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
#include "Voltage.h"
#include "LongTime.h"
#include "Timeline.h"
#include "LogicPort.h"
#include "TraceDrives.h"
#include "Trace.h"


//The id the next trace is given.
int64	giNextTraceID = 1;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTrace::Init(void)
{
	Init(giNextTraceID);
}


//////////////////////////////////////////////////////////////////////////
//
// Later traces are given ids after iID.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::Init(int64 iID)
{
	mapcConnectedPorts.Init();
	mapcDrivers.Init();
	mapcSupplies.Init();
	miID = iID;
	mfCapacitance = TRACE_CAPACITANCE;
	mcWeakCurve.Init();
	mfHeldVoltage = NoVoltage();
	miLetGoTime = 0;
	muiJoins = 0;
	mfSteadyVoltage = NoVoltage();
	miSteadyFrom = MAX_INT64;
	miMovingUntil = -1;
	mpcMover = NULL;
	miMoverFrom = MAX_INT64;
	miLastBegan = -1;
	mbReaching = false;
	if (iID >= giNextTraceID)
	{
		giNextTraceID = iID + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Ports still on the trace forget it, without telling anyone, as when
// a circuit is freed before its components.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::Kill(void)
{
	size	i;

	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		mapcConnectedPorts.GetPtr(i)->TraceKilled();
	}
	mapcSupplies.Kill();
	mapcDrivers.Kill();
	mapcConnectedPorts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its supply's, or with none the average of the strong drives, or with none
// the weak drives' voltages weighted by their conductance, or where the
// curve to that has got to; NaN when nothing drives the trace.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetVoltage(int64 iTime)
{
	CTraceDrives	cDrives;
	float32			fVoltage;

	if (HasSupply() && GetSupplyVoltage(iTime, &fVoltage))
	{
		return fVoltage;
	}
	if ((iTime >= miSteadyFrom) && !HasJoins())
	{
		return mfSteadyVoltage;
	}
	if ((mpcMover != NULL) && (iTime >= miMoverFrom) && !HasJoins())
	{
		fVoltage = mpcMover->GetVoltageOut(iTime);
		if (IsVoltage(fVoltage))
		{
			return fVoltage;
		}
	}
	GetDrives(iTime, &cDrives);
	if (!cDrives.HasStrong())
	{
		if (mcWeakCurve.IsSlew() && mcWeakCurve.ForTime(iTime))
		{
			return mcWeakCurve.GetVoltage(iTime);
		}
		return cDrives.GetVoltage();
	}
	fVoltage = cDrives.GetVoltage();
	if ((iTime > miMovingUntil) && !HasJoins())
	{
		mfSteadyVoltage = fVoltage;
		miSteadyFrom = iTime;
	}
	else if ((cDrives.GetOnlyStrong() != NULL) && (iTime >= miLastBegan) && !HasJoins())
	{
		mpcMover = cDrives.GetOnlyStrong();
		miMoverFrom = iTime;
	}
	return fVoltage;
}


//////////////////////////////////////////////////////////////////////////
//
// Its voltage, or if nothing drives it what it was at when it was let go,
// for TRACE_HELD_TIME after; NaN after that.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetHeldVoltage(int64 iTime)
{
	float32	fVoltage;

	fVoltage = GetVoltage(iTime);
	if (!IsVoltage(fVoltage) && (iTime - miLetGoTime <= NanosecondsToTime((int64)TRACE_HELD_TIME)))
	{
		return mfHeldVoltage;
	}
	return fVoltage;
}


//////////////////////////////////////////////////////////////////////////
//
// What its supplies hold it at, whatever else drives it, as CTraceDrives
// adds them up.  Every chip asks for its power's voltage each time it reads
// or writes, so the rest of a rail's ports aren't gone through.  False if
// none of them has a voltage.
//
//////////////////////////////////////////////////////////////////////////
bool CTrace::GetSupplyVoltage(int64 iTime, float32* pfVoltage)
{
	size	i;
	size	uiSupplies;
	float32	fVoltage;
	float32	fSum;

	uiSupplies = 0;
	fSum = 0.0f;
	for (i = 0; i < mapcSupplies.NumElements(); i++)
	{
		fVoltage = mapcSupplies.GetPtr(i)->GetVoltageOut(iTime);
		if (IsVoltage(fVoltage))
		{
			fSum += fVoltage;
			uiSupplies++;
		}
	}
	if (uiSupplies == 0)
	{
		return false;
	}
	*pfVoltage = fSum / uiSupplies;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What drives the trace: its own ports, and those of the traces joined to
// it unless it has a supply.  A pull beyond a switch asks its supply's
// trace what it is at, which can be this one: it is then only what its own
// ports drive it to.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::GetDrives(int64 iTime, CTraceDrives* pcDrives)
{
	size	i;
	CPort*	pcPort;
	float32	fVoltage;
	float32	fResistance;

	pcDrives->Init();
	for (i = 0; i < mapcDrivers.NumElements(); i++)
	{
		pcPort = mapcDrivers.GetPtr(i);
		fVoltage = pcPort->GetDrive(iTime, &fResistance);
		if (!IsVoltage(fVoltage))
		{
			continue;
		}
		if (pcPort->GetPortType() == PT_PowerOut)
		{
			pcDrives->AddSupply(fVoltage);
		}
		else
		{
			pcDrives->AddPort(pcPort, fVoltage, fResistance);
		}
	}
	if (HasJoins() && !HasSupply() && !mbReaching)
	{
		mbReaching = true;
		AddReachedDrives(iTime, pcDrives);
		mbReaching = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The drives of the traces joined to this one, no higher than the switches
// between pass.  Those that only raise (see CPort::IsHolding) are added
// last, and only if they are above where the others have the trace: strong
// ones first, as they win over pulls.  Of a trace with a supply only the
// supply counts.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::AddReachedDrives(int64 iTime, CTraceDrives* pcDrives)
{
	CArrayTraceReach	asReached;
	CArrayTraceDrive	asRaising;
	STraceReach*		psReach;
	STraceDrive			sDrive;
	CPort*				pcPort;
	size				i;
	size				j;
	bool				bHolding;

	asReached.Init();
	asRaising.Init();
	GetReached(&asReached);
	for (i = 0; i < asReached.NumElements(); i++)
	{
		psReach = asReached.Get(i);
		for (j = 0; j < psReach->pcTrace->NumDrivers(); j++)
		{
			pcPort = psReach->pcTrace->GetDriver(j);
			if (psReach->pcTrace->HasSupply() && (pcPort->GetPortType() != PT_PowerOut))
			{
				continue;
			}
			sDrive.fVoltage = pcPort->GetDrive(iTime, &sDrive.fResistance);
			if (!IsVoltage(sDrive.fVoltage))
			{
				continue;
			}
			bHolding = pcPort->IsHolding(iTime, sDrive.fVoltage, psReach->fHold);
			if (sDrive.fVoltage > psReach->fPass)
			{
				sDrive.fVoltage = psReach->fPass;
			}
			if (bHolding)
			{
				pcDrives->Add(sDrive.fVoltage, sDrive.fResistance);
			}
			else
			{
				asRaising.Add(&sDrive);
			}
		}
	}

	for (i = 0; i < asRaising.NumElements(); i++)
	{
		pcDrives->Raise(asRaising.Get(i), true);
	}
	for (i = 0; i < asRaising.NumElements(); i++)
	{
		pcDrives->Raise(asRaising.Get(i), false);
	}
	asRaising.Kill();
	asReached.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The weak drives' voltages weighted by their conductance, and their
// resistance in parallel; NaN with no weak drives.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetWeakVoltage(int64 iTime, float32* pfResistance)
{
	CTraceDrives	cDrives;

	GetDrives(iTime, &cDrives);
	return cDrives.GetWeakVoltage(pfResistance);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a port drives the trace strongly, so its weak drives don't
// count.
//
//////////////////////////////////////////////////////////////////////////
bool CTrace::HasStrongDriver(int64 iTime)
{
	CTraceDrives	cDrives;

	if ((iTime >= miSteadyFrom) && !HasJoins())
	{
		return true;
	}
	GetDrives(iTime, &cDrives);
	return cDrives.HasStrong();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a chip's output drives the trace, or one joined to it, rather
// than only supplies and pulls.  None does a trace a supply holds.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the joined traces, all it shares with the others that do.
bool CTrace::HasLogicDriver(int64 iTime)
{
	CArrayTraceReach	asReached;
	size				i;
	bool				bDriven;

	bDriven = HasOwnLogicDriver(iTime);
	if (bDriven || !HasJoins() || HasSupply())
	{
		return bDriven;
	}
	asReached.Init();
	GetReached(&asReached);
	for (i = 0; (i < asReached.NumElements()) && !bDriven; i++)
	{
		bDriven = asReached.Get(i)->pcTrace->HasOwnLogicDriver(iTime);
	}
	asReached.Kill();
	return bDriven;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrace::HasOwnLogicDriver(int64 iTime)
{
	size	i;
	CPort*	pcPort;

	if (HasSupply())
	{
		return false;
	}
	for (i = 0; i < mapcDrivers.NumElements(); i++)
	{
		pcPort = mapcDrivers.GetPtr(i);
		if (pcPort->IsLogicPort() && IsVoltage(pcPort->GetVoltageOut(iTime)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The difference between the highest and lowest driven voltages, 0 when
// nothing drives the trace.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetShortVoltage(int64 iTime)
{
	float32	fMinimum;
	float32	fMaximum;

	fMinimum = GetMinimumVoltage(iTime);
	if (!IsVoltage(fMinimum))
	{
		return 0;
	}
	fMaximum = GetMaximumVoltage(iTime);
	return fMaximum - fMinimum;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the strong drives, or the weak ones when there are none; NaN when
// nothing drives the trace.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetMinimumVoltage(int64 iTime)
{
	CTraceDrives	cDrives;

	GetDrives(iTime, &cDrives);
	if (!cDrives.HasStrong() && mcWeakCurve.IsSlew() && mcWeakCurve.ForTime(iTime))
	{
		return mcWeakCurve.GetVoltage(iTime);
	}
	return cDrives.GetMinimumVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
// Of the strong drives, or the weak ones when there are none; NaN when
// nothing drives the trace.
//
//////////////////////////////////////////////////////////////////////////
float32 CTrace::GetMaximumVoltage(int64 iTime)
{
	CTraceDrives	cDrives;

	GetDrives(iTime, &cDrives);
	if (!cDrives.HasStrong() && mcWeakCurve.IsSlew() && mcWeakCurve.ForTime(iTime))
	{
		return mcWeakCurve.GetVoltage(iTime);
	}
	return cDrives.GetMaximumVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
// Like "3.3V", or "----" when nothing drives the trace.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::AppendVoltage(CChars* psz, int64 iTime)
{
	::AppendVoltage(psz, GetVoltage(iTime));
}


//////////////////////////////////////////////////////////////////////////
//
// A port is only connected once.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::Connect(CPort* pcPort)
{
	size	i;

	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		if (mapcConnectedPorts.GetPtr(i) == pcPort)
		{
			return;
		}
	}
	mapcConnectedPorts.Add(pcPort);
	if (pcPort->CanDrive())
	{
		mapcDrivers.Add(pcPort);
	}
	if (pcPort->GetPortType() == PT_PowerOut)
	{
		mapcSupplies.Add(pcPort);
	}
	DriveChanged(pcPort->IsLogicPort() ? ((CLogicPort*)pcPort)->GetOutput() : NULL);
	if (pcPort->IsJoined())
	{
		PortJoined(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tells the ports, except pcExcept, that the trace, at fOldVoltage, has
// stopped being driven, see CPort::TraceUndriven.  Logicim doesn't; its
// ports never learn their trace went undriven.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::NotifyUndriven(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept)
{
	size	i;
	CPort*	pcPort;

	mfHeldVoltage = fOldVoltage;
	miLetGoTime = pcTimeline->GetTime();
	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		pcPort = mapcConnectedPorts.GetPtr(i);
		if (pcPort != pcExcept)
		{
			pcPort->TraceUndriven(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The trace's voltage has moved from fOldVoltage without a slew; its
// ports but pcExcept are told, see CPort::TraceVoltageChanged.  Held only
// weakly, it curves from fOldVoltage (or where a curve it is already on
// has got to) to its weak voltage, R x C, R the weak drives' in parallel
// and C its capacitance and that of what's joined to it, and its logic ports are told of the curve as of
// a slew (CLogicPort::TraceSlew).
//
//////////////////////////////////////////////////////////////////////////
void CTrace::NotifyVoltageChanged(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept)
{
	size	i;
	CPort*	pcPort;
	int64	iTime;
	int64	iTimeConstant;
	float32	fWeakVoltage;
	float32	fResistance;
	float32	fStartVoltage;

	iTime = pcTimeline->GetTime();
	iTimeConstant = 0;
	if (!HasStrongDriver(iTime))
	{
		fWeakVoltage = GetWeakVoltage(iTime, &fResistance);
		fStartVoltage = (mcWeakCurve.IsSlew() && mcWeakCurve.ForTime(iTime)) ? mcWeakCurve.GetVoltage(iTime) : fOldVoltage;
		if (IsVoltage(fWeakVoltage) && IsVoltage(fStartVoltage) && (fStartVoltage != fWeakVoltage))
		{
			iTimeConstant = NanosecondsToTime((float64)fResistance * GetWeakCapacitance(fWeakVoltage) * 1e9);
		}
		if (iTimeConstant >= 1)
		{
			mcWeakCurve.InitSlew(iTime, fStartVoltage, fWeakVoltage, RC_CURVE_TIME_CONSTANTS * iTimeConstant, iTimeConstant);
		}
		else
		{
			mcWeakCurve.Init();
		}
	}

	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		pcPort = mapcConnectedPorts.GetPtr(i);
		if (pcPort != pcExcept)
		{
			if ((iTimeConstant >= 1) && pcPort->IsLogicPort())
			{
				((CLogicPort*)pcPort)->TraceSlew(pcTimeline, &mcWeakCurve);
			}
			else
			{
				pcPort->TraceVoltageChanged(pcTimeline, fOldVoltage);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A supply or a pull's supply has stepped from fOldVoltage: the ports of
// the trace, and of those joined to it that it moves, are told.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::NotifySupplyChanged(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept)
{
	CArrayTraceReach	asReached;
	STraceReach*		psReach;
	size				i;
	float32				fOldPassed;
	float32				fVoltage;

	NotifyVoltageChanged(pcTimeline, fOldVoltage, pcExcept);
	if (!HasJoins())
	{
		return;
	}
	asReached.Init();
	GetReached(&asReached);
	for (i = 0; i < asReached.NumElements(); i++)
	{
		psReach = asReached.Get(i);
		fOldPassed = (IsVoltage(fOldVoltage) && (fOldVoltage > psReach->fPass)) ? psReach->fPass : fOldVoltage;
		fVoltage = psReach->pcTrace->GetVoltage(pcTimeline->GetTime());
		if (IsVoltage(fVoltage) && (fVoltage != fOldPassed))
		{
			psReach->pcTrace->NotifyVoltageChanged(pcTimeline, fOldPassed, NULL);
		}
	}
	asReached.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The trace, which was undriven, is driven: its ports but pcExcept see its
// level as if they had just been connected to it.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::NotifyConnected(CTimeline* pcTimeline, CPort* pcExcept)
{
	size	i;
	CPort*	pcPort;

	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		pcPort = mapcConnectedPorts.GetPtr(i);
		if (pcPort != pcExcept)
		{
			pcPort->TraceConnected(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A port of the trace, pcExcept, or of one joined to it that passes no more
// than fPass, is about to slew: the trace's other logic ports are told,
// unless a supply holds it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the ports, all it shares with the others that do.
void CTrace::NotifySlew(CTimeline* pcTimeline, CPortOutput* pcSlew, bool bWasUndriven, CPort* pcExcept, float32 fPass)
{
	size	i;
	CPort*	pcPort;

	if (HasSupply())
	{
		return;
	}
	for (i = 0; i < mapcDrivers.NumElements(); i++)
	{
		pcPort = mapcDrivers.GetPtr(i);
		if ((pcPort != pcExcept) && pcPort->IsLogicPort())
		{
			((CLogicPort*)pcPort)->TraceSlew(pcTimeline, pcSlew, bWasUndriven, fPass);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The trace has just been joined to others: its logic ports see the slews
// already going on on them.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the ports, all it shares with the others that do.
void CTrace::NotifySlewsInProgress(CTimeline* pcTimeline)
{
	size	i;
	CPort*	pcPort;

	for (i = 0; i < mapcDrivers.NumElements(); i++)
	{
		pcPort = mapcDrivers.GetPtr(i);
		if (pcPort->IsLogicPort())
		{
			((CLogicPort*)pcPort)->TraceSlewsInProgress(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a pull has to charge: the trace, and those joined to it that aren't
// cut off at the voltage it charges to.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the joined traces, all it shares with the others that do.
float32 CTrace::GetWeakCapacitance(float32 fWeakVoltage)
{
	CArrayTraceReach	asReached;
	size				i;
	float32				fCapacitance;

	fCapacitance = mfCapacitance;
	if (HasJoins())
	{
		asReached.Init();
		GetReached(&asReached);
		for (i = 0; i < asReached.NumElements(); i++)
		{
			if (fWeakVoltage < asReached.Get(i)->fHold)
			{
				fCapacitance += asReached.Get(i)->pcTrace->GetCapacitance();
			}
		}
		asReached.Kill();
	}
	return fCapacitance;
}


//////////////////////////////////////////////////////////////////////////
//
// A strong driver has taken the trace: the curve to its weak voltage ends.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::StopWeakCurve(void)
{
	mcWeakCurve.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the curve if something now drives the trace strongly, or its weak
// drives no longer hold it at the voltage the curve is going to.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::EndStaleWeakCurve(int64 iTime)
{
	CTraceDrives	cDrives;
	float32			fWeakVoltage;

	if (!mcWeakCurve.IsSlew())
	{
		return;
	}
	GetDrives(iTime, &cDrives);
	fWeakVoltage = cDrives.GetVoltage();
	if (cDrives.HasStrong() || !IsVoltage(fWeakVoltage) || (fWeakVoltage != mcWeakCurve.GetEndVoltage()))
	{
		StopWeakCurve();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The traces joined to this one, straight or through others, each once with
// the most that the switches on the way there pass: the way that passes the
// most, when there is more than one.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::GetReached(CArrayTraceReach* pasReached)
{
	size			i;
	bool			bChanged;
	STraceReach		sFrom;

	do
	{
		bChanged = AddReachedThrough(this, TRACE_PASS_ALL, TRACE_PASS_ALL, pasReached);
		for (i = 0; i < pasReached->NumElements(); i++)
		{
			sFrom = *pasReached->Get(i);
			bChanged |= AddReachedThrough(sFrom.pcTrace, sFrom.fPass, sFrom.fHold, pasReached);
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// The traces joined straight to pcFrom, itself reached passing fPass.  True
// if one is new, or is now reached passing more.  A supply's trace is only
// ever the end of the way.
//
//////////////////////////////////////////////////////////////////////////
bool CTrace::AddReachedThrough(CTrace* pcFrom, float32 fPass, float32 fHold, CArrayTraceReach* pasReached)
{
	size			i;
	size			j;
	CPort*			pcPort;
	CTrace*			pcTo;
	STraceReach*	psReach;
	float32			fToPass;
	float32			fToHold;
	bool			bChanged;

	if ((pcFrom != this) && pcFrom->HasSupply())
	{
		return false;
	}
	bChanged = false;
	for (i = 0; i < pcFrom->NumConnectedPorts(); i++)
	{
		pcPort = pcFrom->GetConnectedPort(i);
		pcTo = pcPort->IsJoined() ? pcPort->GetJoined()->GetTrace() : NULL;
		if ((pcTo == NULL) || (pcTo == this))
		{
			continue;
		}
		fToPass = (pcPort->GetPassVoltage() < fPass) ? pcPort->GetPassVoltage() : fPass;
		fToHold = (pcPort->GetHoldVoltage() < fHold) ? pcPort->GetHoldVoltage() : fHold;
		psReach = NULL;
		for (j = 0; j < pasReached->NumElements(); j++)
		{
			if (pasReached->Get(j)->pcTrace == pcTo)
			{
				psReach = pasReached->Get(j);
				break;
			}
		}
		if (psReach == NULL)
		{
			psReach = pasReached->Add();
			psReach->pcTrace = pcTo;
			psReach->fVoltage = NoVoltage();
		}
		else if (fToPass <= psReach->fPass)
		{
			continue;
		}
		psReach->fPass = fToPass;
		psReach->fHold = fToHold;
		bChanged = true;
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the trace's ports has been joined to another, or no longer is.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::PortJoined(bool bJoined)
{
	muiJoins = bJoined ? muiJoins + 1 : muiJoins - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What drives the trace has changed, to pcOutput if it's a port's output, so
// what it was steady at isn't known.  An output moves by itself until its slew
// ends, and begins at its time.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::DriveChanged(CPortOutput* pcOutput)
{
	int64	iUntil;

	miSteadyFrom = MAX_INT64;
	mpcMover = NULL;
	if ((pcOutput == NULL) || pcOutput->IsNone())
	{
		return;
	}
	miLastBegan = (pcOutput->GetTime() > miLastBegan) ? pcOutput->GetTime() : miLastBegan;
	iUntil = pcOutput->GetTime() - 1;
	if (pcOutput->IsSlew() && (pcOutput->GetSlewTime() != MAX_INT64))
	{
		iUntil = pcOutput->GetEndTime();
	}
	miMovingUntil = (iUntil > miMovingUntil) ? iUntil : miMovingUntil;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the other ports in the order they were connected.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::Disconnect(CPort* pcPort)
{
	size	i;

	for (i = 0; i < mapcConnectedPorts.NumElements(); i++)
	{
		if (mapcConnectedPorts.GetPtr(i) == pcPort)
		{
			mapcConnectedPorts.RemoveAt(i, true);
			RemovePort(&mapcDrivers, pcPort);
			RemovePort(&mapcSupplies, pcPort);
			DriveChanged(NULL);
			if (pcPort->IsJoined())
			{
				PortJoined(false);
			}
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If it's there; the others keep their order.
//
//////////////////////////////////////////////////////////////////////////
void CTrace::RemovePort(CArrayPortPtr* papcPorts, CPort* pcPort)
{
	size	uiIndex;

	uiIndex = papcPorts->Find(pcPort);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		papcPorts->RemoveAt(uiIndex, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for NULL.
//
//////////////////////////////////////////////////////////////////////////
int64 CTrace::GetID(CTrace* pcTrace)
{
	if (pcTrace != NULL)
	{
		return pcTrace->GetID();
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTrace::ResetNextID(void)
{
	giNextTraceID = 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CTrace::NumDrivers(void) const { return mapcDrivers.NumElements(); }
CPort* CTrace::GetDriver(size uiIndex) { return mapcDrivers.SafeGetPtr(uiIndex); }
size CTrace::NumConnectedPorts(void) const { return mapcConnectedPorts.NumElements(); }
CPort* CTrace::GetConnectedPort(size uiIndex) { return mapcConnectedPorts.SafeGetPtr(uiIndex); }
int64 CTrace::GetID(void) const { return miID; }
bool CTrace::HasJoins(void) const { return muiJoins > 0; }
bool CTrace::HasSupply(void) const { return mapcSupplies.NumElements() > 0; }
void CTrace::SetCapacitance(float32 fCapacitance) { mfCapacitance = fCapacitance; }
float32 CTrace::GetCapacitance(void) const { return mfCapacitance; }
CPortOutput* CTrace::GetWeakCurve(void) { return &mcWeakCurve; }

