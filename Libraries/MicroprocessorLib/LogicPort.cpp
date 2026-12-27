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
#include "LongTime.h"
#include "Voltage.h"
#include "Timeline.h"
#include "Trace.h"
#include "TraceChange.h"
#include "Pins.h"
#include "SignalWatch.h"
#include "PowerInPort.h"
#include "DriveEvent.h"
#include "SlewEvent.h"
#include "TransitionEvent.h"
#include "LogicPort.h"


//////////////////////////////////////////////////////////////////////////
//
// Adds the port to pcPins, which owns it.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Init(EPortType eType, CPins* pcPins, const char* szName, CVoltageConfigurationSource* pcVoltageConfigurationSource)
{
	CPort::Init(eType, szName, pcPins);
	mpcVoltageConfigurationSource = pcVoltageConfigurationSource;
	mcEvents.Init();
	mcOutput.Init();
	meWritten = PW_None;
	mfPullUpResistance = 0.0f;
	mbPullDown = false;
	mfSeriesResistance = 0.0f;
	mpcSupply = NULL;
	miOutputDelay = 0;
	mbLetGoAssumed = false;
	muiWatched = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The port's events must already have been taken off the timeline, see
// Disconnect.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Kill(void)
{
	mcEvents.Kill();
	CPort::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// After the events at or before its time, so events at the same time
// stay in the order they were added.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Add(CPortEvent* pcEvent)
{
	CPortEvent*	pcOther;

	for (pcOther = GetFirstEvent(); pcOther != NULL; pcOther = pcOther->GetNextOnPort())
	{
		if (pcOther->GetTime() > pcEvent->GetTime())
		{
			mcEvents.InsertBeforeNode(pcOther->GetPortNode(), pcEvent->GetPortNode());
			return;
		}
	}
	mcEvents.InsertAfterTail(pcEvent->GetPortNode());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Remove(CPortEvent* pcEvent)
{
	mcEvents.SafeRemove(pcEvent->GetPortNode());
}


//////////////////////////////////////////////////////////////////////////
//
// Slews to the family's output voltage for bValue after its hold time.
// Nothing happens when the chip has no power.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteBool(CTimeline* pcTimeline, bool bValue)
{
	meWritten = bValue ? PW_High : PW_Low;
	WriteVoltage(pcTimeline, mpcVoltageConfigurationSource->GetVoltageOut(bValue, GetVCC(pcTimeline->GetTime())));
}


//////////////////////////////////////////////////////////////////////////
//
// Slews to half the chip's VCC, which reads as neither high nor low.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteHalf(CTimeline* pcTimeline)
{
	meWritten = PW_Half;
	WriteVoltage(pcTimeline, GetVCC(pcTimeline->GetTime()) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Slews to fOutVoltage after the family's hold time, or halfway there at
// the port's own output delay if it has one.  Nothing happens when the
// chip has no power.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteVoltage(CTimeline* pcTimeline, float32 fOutVoltage)
{
	int64	iTime;
	float32	fVcc;
	int64	iHoldTime;

	if (!IsVoltage(fOutVoltage))
	{
		return;
	}
	iTime = pcTimeline->GetTime();
	fVcc = GetVCC(iTime);
	iHoldTime = mpcVoltageConfigurationSource->CalculateHoldTime(fOutVoltage, GetVoltageOut(iTime), fVcc);
	if (iHoldTime == MAX_INT64)
	{
		return;
	}
	if (miOutputDelay > 0)
	{
		iHoldTime = miOutputDelay - GetHalfSlewTime(fVcc);
		iHoldTime = (iHoldTime < 0) ? 0 : iHoldTime;
	}
	if (mfSeriesResistance > 0.0f)
	{
		ScheduleDrive(pcTimeline, fOutVoltage, iHoldTime + GetHalfSlewTime(fVcc));
		return;
	}
	CSlewEvent::Schedule(this, fOutVoltage, iHoldTime, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// How long the family takes from the start of a slew to halfway.
//
//////////////////////////////////////////////////////////////////////////
int64 CLogicPort::GetHalfSlewTime(float32 fVcc)
{
	float32	fSwing;

	fSwing = mpcVoltageConfigurationSource->GetVoltageOut(true, fVcc) - mpcVoltageConfigurationSource->GetVoltageOut(false, fVcc);
	return (int64)(fSwing / 2 / mpcVoltageConfigurationSource->GetVoltsPerTimeLowToHigh(fVcc));
}


//////////////////////////////////////////////////////////////////////////
//
// Slews iDelay from now along an RC curve of iTimeConstant towards
// fVoltage, from wherever the port's last curve has got to, as a
// capacitor charging through a resistor.  Nothing happens for no voltage.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteCurve(CTimeline* pcTimeline, float32 fVoltage, int64 iTimeConstant, int64 iDelay)
{
	if (IsVoltage(fVoltage))
	{
		CSlewEvent::Schedule(this, fVoltage, iDelay, pcTimeline, iTimeConstant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Write(CTimeline* pcTimeline, bool bValue)
{
	WriteBool(pcTimeline, bValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Stops driving the trace 0.01ns from now, or its own output delay if it
// has one.  Slews and drives the port has pending after then are dropped, so the last thing written wins;
// Logicim lets an earlier write's slew drive the trace again.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteImpedance(CTimeline* pcTimeline)
{
	meWritten = PW_Impedance;
	WriteNoVoltage(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Its trace is as undriven as if it had let go, so what reads it isn't given
// a level that isn't known, but it isn't off.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteUnknown(CTimeline* pcTimeline)
{
	meWritten = PW_Unknown;
	WriteNoVoltage(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes what was read from an input, or its inverse.  One that isn't driven
// isn't known; one still slewing leaves the output as it was.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteThrough(CTimeline* pcTimeline, STraceValue sInput, bool bInverting)
{
	if (sInput.IsHigh())
	{
		WriteBool(pcTimeline, !bInverting);
	}
	else if (sInput.IsLow())
	{
		WriteBool(pcTimeline, bInverting);
	}
	else if (sInput.eValue == TV_Undriven)
	{
		WriteUnknown(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::WriteNoVoltage(CTimeline* pcTimeline)
{
	ScheduleDrive(pcTimeline, NoVoltage(), (miOutputDelay > 0) ? miOutputDelay : NanosecondsToTime(0.01));
}


//////////////////////////////////////////////////////////////////////////
//
// Drives fVoltage iDelay from now, instead of what's pending after then.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::ScheduleDrive(CTimeline* pcTimeline, float32 fVoltage, int64 iDelay)
{
	CArrayEventPtr	apcLater;

	apcLater.Init();
	GetOutputEventsAfter(pcTimeline->GetTime() + iDelay, &apcLater);
	if (apcLater.NumElements() > 0)
	{
		pcTimeline->RemoveAll(&apcLater);
	}
	apcLater.Kill();

	CDriveEvent::Schedule(this, iDelay, fVoltage, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Undriven when the port isn't connected or nothing drives its trace,
// or it has no voltage configuration to read with, as an oscilloscope's.
//
//////////////////////////////////////////////////////////////////////////
STraceValue CLogicPort::ReadValue(int64 iTime)
{
	return GetValue((mpcTrace != NULL) ? mpcTrace->GetVoltage(iTime) : NoVoltage(), iTime);
}


//////////////////////////////////////////////////////////////////////////
//
// Read, but of a trace only just let go what it was at, which its
// capacitance still holds.
//
//////////////////////////////////////////////////////////////////////////
STraceValue CLogicPort::ReadHeld(CTimeline* pcTimeline)
{
	return GetValue((mpcTrace != NULL) ? mpcTrace->GetHeldVoltage(pcTimeline->GetTime()) : NoVoltage(), pcTimeline->GetTime());
}


//////////////////////////////////////////////////////////////////////////
//
// How the port reads fVoltage.
//
//////////////////////////////////////////////////////////////////////////
STraceValue CLogicPort::GetValue(float32 fVoltage, int64 iTime)
{
	STraceValue	sValue;

	if (IsVoltage(fVoltage) && (mpcVoltageConfigurationSource != NULL))
	{
		sValue.Init(mpcVoltageConfigurationSource->GetValue(fVoltage, GetVCC(iTime)));
	}
	else
	{
		sValue.Init(TV_Undriven);
	}
	return sValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
STraceValue CLogicPort::Read(CTimeline* pcTimeline)
{
	return ReadValue(pcTimeline->GetTime());
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the port's events off the timeline then disconnects from the
// trace, telling the ports that see it go undriven, see CPort.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Disconnect(CTimeline* pcTimeline)
{
	RemoveEvents(pcTimeline);
	CPort::Disconnect(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the port's events off the timeline.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIntegratedCircuit's Disconnect, over a port's events, which are of another class.
void CLogicPort::RemoveEvents(CTimeline* pcTimeline)
{
	CArrayEventPtr	apcEvents;
	CPortEvent*		pcEvent;

	apcEvents.Init();
	for (pcEvent = GetFirstEvent(); pcEvent != NULL; pcEvent = pcEvent->GetNextOnPort())
	{
		apcEvents.Add(pcEvent);
	}
	pcTimeline->RemoveAll(&apcEvents);
	apcEvents.Kill();
	mcEvents.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the output of the drive, which is executing.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::DriveEvent(CTimeline* pcTimeline, CDriveEvent* pcDriveEvent)
{
	float32			fVoltageBefore;
	CTraceChange	cJoined;
	bool			bWeak;

	fVoltageBefore = (mpcTrace != NULL) ? mpcTrace->GetVoltage(pcTimeline->GetTime()) : NoVoltage();
	cJoined.Init(pcTimeline->GetTime());
	cJoined.AddJoined(mpcTrace);
	pcDriveEvent->CopyOutput(&mcOutput);
	OutputChanged();
	bWeak = (mfSeriesResistance > 0.0f) && IsVoltage(mcOutput.GetEndVoltage());
	if ((mpcTrace != NULL) && !bWeak && IsVoltage(mcOutput.GetEndVoltage()))
	{
		mpcTrace->StopWeakCurve();
	}
	if ((mpcTrace != NULL) && bWeak && !IsVoltage(fVoltageBefore))
	{
		mpcTrace->NotifyConnected(pcTimeline, this);
	}
	NotifyTraceChange(pcTimeline, fVoltageBefore);
	cJoined.Notify(pcTimeline, !bWeak && IsVoltage(GetVoltageOut(pcTimeline->GetTime())));
	cJoined.Kill();
	if (pcTimeline->GetSignalWatch() != NULL)
	{
		pcTimeline->GetSignalWatch()->OutputChanged(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If the port's new output has left its trace undriven, as a drive of
// NaN or a slew with no power can, the other ports on it are told; if it
// has left it to its pulls, or let go of it to another driver, at another
// voltage they are told it moved, from wherever a curve it was on had got
// to.  A bidirectional port that let go is told too: what it now reads
// isn't what it drove.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::NotifyTraceChange(CTimeline* pcTimeline, float32 fVoltageBefore)
{
	int64	iTime;
	float32	fVoltage;
	bool	bLetGo;

	if ((mpcTrace != NULL) && IsVoltage(fVoltageBefore))
	{
		iTime = pcTimeline->GetTime();
		mpcTrace->EndStaleWeakCurve(iTime);
		fVoltage = mpcTrace->GetVoltage(iTime);
		if (!IsVoltage(fVoltage))
		{
			mpcTrace->NotifyUndriven(pcTimeline, fVoltageBefore, this);
		}
		else if (fVoltage != fVoltageBefore)
		{
			bLetGo = !IsVoltage(GetVoltageOut(iTime));
			if (bLetGo || !mpcTrace->HasStrongDriver(iTime))
			{
				mpcTrace->NotifyVoltageChanged(pcTimeline, fVoltageBefore, (bLetGo && (meType == PT_Bidirectional)) ? NULL : this);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A transition to undriven next tick, so the chip sees its input go.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::TraceUndriven(CTimeline* pcTimeline)
{
	CTransitionEvent::Schedule(this, NoVoltage(), 1, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Works out the slew, which is executing, tells the other logic ports on
// the trace, and on those joined to it, about it and then drives it.  A
// supply's trace doesn't move, so no port is told.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::SlewEvent(CTimeline* pcTimeline, CSlewEvent* pcSlewEvent)
{
	CPortOutput		cSlew;
	bool			bTraceWasUndriven;
	float32			fVoltageBefore;
	CTraceChange	cJoined;

	fVoltageBefore = (mpcTrace != NULL) ? mpcTrace->GetVoltage(pcTimeline->GetTime()) : NoVoltage();
	bTraceWasUndriven = (mpcTrace != NULL) && !IsVoltage(fVoltageBefore);
	pcSlewEvent->Update(pcTimeline);
	pcSlewEvent->CopyOutput(&cSlew);

	cJoined.Init(pcTimeline->GetTime());
	if ((mpcTrace != NULL) && !mpcTrace->HasSupply())
	{
		mpcTrace->NotifySlew(pcTimeline, &cSlew, bTraceWasUndriven, this);
		cJoined.AddJoined(mpcTrace);
		cJoined.NotifySlew(pcTimeline, &cSlew);
	}

	mcOutput = cSlew;
	OutputChanged();
	if ((mpcTrace != NULL) && (cSlew.GetSlewTime() != MAX_INT64))
	{
		mpcTrace->StopWeakCurve();
	}
	NotifyTraceChange(pcTimeline, fVoltageBefore);
	cJoined.Notify(pcTimeline, IsVoltage(GetVoltageOut(pcTimeline->GetTime())));
	cJoined.Kill();
	if (pcTimeline->GetSignalWatch() != NULL)
	{
		pcTimeline->GetSignalWatch()->OutputChanged(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Schedules a transition for when another port's slew crosses this
// port's input threshold: the low threshold when the slew ends low, the
// high one when it ends high and halfway between them otherwise.  Returns
// true if one was scheduled.  A slew that starts on its end's side of the threshold
// crosses nothing (it starts from a pulled level, or the input's
// thresholds moved with its VCC), so the input's level doesn't change.
//
// A slew that doesn't change the voltage crosses nothing, but if the
// trace was undriven before it the input has still changed, from
// undriven to the slew's level, so it is a transition next tick.  A slew
// onto an undriven trace never changes the voltage, see
// CSlewEvent::Update.  Logicim misses this, so driving low from undriven
// went unseen.
//
// Logicim also tries slews that never end, when the slewing chip has no
// power; working out their transition never ends either, so they are
// skipped here.
//
// A slew on a trace joined to the port's reaches it only up to fPass, at the
// times the slew itself gets there.
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::TraceSlew(CTimeline* pcTimeline, CPortOutput* pcSlew, bool bTraceWasUndriven, float32 fPass)
{
	float32	fSlewStart;
	float32	fStartVoltage;
	int64	iSlewTime;
	float32	fEndVoltage;
	int64	iTime;
	float32	fLowVoltageIn;
	float32	fHighVoltageIn;
	int64	iTransitionTime;
	float32	fTransitionVoltage;

	if (mpcVoltageConfigurationSource == NULL)
	{
		return false;
	}

	fSlewStart = pcSlew->GetStartVoltage();
	pcSlew->GetPassedVoltages(fPass, &fStartVoltage, &fEndVoltage);
	iSlewTime = pcSlew->GetSlewTime();
	if (iSlewTime == MAX_INT64)
	{
		return false;
	}
	if (fStartVoltage == fEndVoltage)
	{
		if (bTraceWasUndriven)
		{
			return CreateTransitionEventFromVoltage(pcTimeline, fEndVoltage);
		}
		return false;
	}

	iTime = pcTimeline->GetTime();
	fLowVoltageIn = mpcVoltageConfigurationSource->GetLowVoltageIn(GetVCC(iTime));
	fHighVoltageIn = mpcVoltageConfigurationSource->GetHighVoltageIn(GetVCC(iTime));
	if (fEndVoltage <= fLowVoltageIn)
	{
		fTransitionVoltage = fLowVoltageIn;
		if (fStartVoltage <= fTransitionVoltage)
		{
			return false;
		}
		iTransitionTime = CalculateLowTransitionTime(pcSlew, fSlewStart, fTransitionVoltage);
	}
	else if (fEndVoltage >= fHighVoltageIn)
	{
		fTransitionVoltage = fHighVoltageIn;
		if (fStartVoltage >= fTransitionVoltage)
		{
			return false;
		}
		iTransitionTime = CalculateHighTransitionTime(pcSlew, fSlewStart, fTransitionVoltage);
	}
	else
	{
		fTransitionVoltage = (fHighVoltageIn + fLowVoltageIn) / 2;
		if ((fStartVoltage < fTransitionVoltage) == (fEndVoltage < fTransitionVoltage))
		{
			return false;
		}
		iTransitionTime = pcSlew->CalculateTimeAtVoltage(fSlewStart, fTransitionVoltage);
	}

	if (iTransitionTime > 0)
	{
		CTransitionEvent::Schedule(this, fTransitionVoltage, iTransitionTime, pcTimeline);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Called once the port's trace is connected.  A slew in progress on the
// trace schedules a transition, otherwise a trace already at a valid
// level does, straight away.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::TraceConnected(CTimeline* pcTimeline)
{
	CPort::TraceConnected(pcTimeline);

	if (!TraceSlewsInProgress(pcTimeline))
	{
		ReadTraceLevel(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The slews in progress on the port's trace and those joined to it.  True
// if one schedules a transition.
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::TraceSlewsInProgress(CTimeline* pcTimeline)
{
	CArrayTraceReach	asReached;
	size				i;
	bool				bSlewInProgress;

	bSlewInProgress = TraceSlewsOn(pcTimeline, mpcTrace, TRACE_PASS_ALL);
	if (mpcTrace->HasJoins())
	{
		asReached.Init();
		mpcTrace->GetReached(&asReached);
		for (i = 0; i < asReached.NumElements(); i++)
		{
			bSlewInProgress |= TraceSlewsOn(pcTimeline, asReached.Get(i)->pcTrace, asReached.Get(i)->fPass);
		}
		asReached.Kill();
	}
	return bSlewInProgress;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::TraceSlewsOn(CTimeline* pcTimeline, CTrace* pcTrace, float32 fPass)
{
	size			i;
	CPort*			pcConnectedPort;
	CPortOutput*	pcOutput;
	bool			bSlewInProgress;

	bSlewInProgress = false;
	if (pcTrace->HasSupply())
	{
		return false;
	}
	for (i = 0; i < pcTrace->NumDrivers(); i++)
	{
		pcConnectedPort = pcTrace->GetDriver(i);
		if (pcConnectedPort->IsLogicPort())
		{
			pcOutput = ((CLogicPort*)pcConnectedPort)->GetOutput();
			if (pcOutput->IsSlew() && pcOutput->ForTime(pcTimeline->GetTime()))
			{
				bSlewInProgress |= TraceSlew(pcTimeline, pcOutput, false, fPass);
			}
		}
	}
	return bSlewInProgress;
}


//////////////////////////////////////////////////////////////////////////
//
// A transition next tick if the port's trace is at a valid level, so its
// chip reads it, as when the chip has just started.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::ReadTraceLevel(CTimeline* pcTimeline)
{
	if (mpcTrace != NULL)
	{
		if (!CreateTransitionEventFromVoltage(pcTimeline, mpcTrace->GetVoltage(pcTimeline->GetTime())))
		{
			FollowWeakCurve(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A transition when the curve the port's trace is on, held only weakly,
// passes the port's threshold as its VCC is now: one worked out before
// the VCC stepped is too early, and reads the trace as unsettled.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::FollowWeakCurve(CTimeline* pcTimeline)
{
	CPortOutput*	pcCurve;
	int64			iTime;
	int64			iDelay;
	float32			fVoltage;
	float32			fLowVoltageIn;
	float32			fHighVoltageIn;

	iTime = pcTimeline->GetTime();
	pcCurve = mpcTrace->GetWeakCurve();
	if ((mpcVoltageConfigurationSource == NULL) || !pcCurve->IsSlew() || !pcCurve->ForTime(iTime) || mpcTrace->HasStrongDriver(iTime))
	{
		return;
	}
	fVoltage = pcCurve->GetVoltage(iTime);
	fLowVoltageIn = mpcVoltageConfigurationSource->GetLowVoltageIn(GetVCC(iTime));
	fHighVoltageIn = mpcVoltageConfigurationSource->GetHighVoltageIn(GetVCC(iTime));
	if ((pcCurve->GetEndVoltage() >= fHighVoltageIn) && (fVoltage < fHighVoltageIn))
	{
		iDelay = CalculateHighTransitionTime(pcCurve, pcCurve->GetStartVoltage(), fHighVoltageIn);
		fVoltage = fHighVoltageIn;
	}
	else if ((pcCurve->GetEndVoltage() <= fLowVoltageIn) && (fVoltage > fLowVoltageIn))
	{
		iDelay = CalculateLowTransitionTime(pcCurve, pcCurve->GetStartVoltage(), fLowVoltageIn);
		fVoltage = fLowVoltageIn;
	}
	else
	{
		return;
	}
	iDelay += pcCurve->GetTime() - iTime;
	CTransitionEvent::Schedule(this, fVoltage, (iDelay < 1) ? 1 : iDelay, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's VCC has changed from fOldVcc, as a supply ramps: what the
// port was told to write is written again at the new VCC, and if the new
// VCC's thresholds read its trace at another level the chip is told.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::VccChanged(CTimeline* pcTimeline, float32 fOldVcc)
{
	int64	iTime;
	float32	fVoltage;

	if (meWritten == PW_Low)
	{
		WriteBool(pcTimeline, false);
	}
	else if (meWritten == PW_High)
	{
		WriteBool(pcTimeline, true);
	}
	else if (meWritten == PW_Half)
	{
		WriteHalf(pcTimeline);
	}

	if ((mpcTrace == NULL) || (mpcVoltageConfigurationSource == NULL) || (meType == PT_Output))
	{
		return;
	}
	iTime = pcTimeline->GetTime();
	fVoltage = mpcTrace->GetVoltage(iTime);
	if (mpcVoltageConfigurationSource->GetValue(fVoltage, fOldVcc) != mpcVoltageConfigurationSource->GetValue(fVoltage, GetVCC(iTime)))
	{
		CreateTransitionEventFromVoltage(pcTimeline, fVoltage);
	}
	else
	{
		FollowWeakCurve(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A supply on the port's trace has stepped from fOldVoltage, as an input
// tied to a rail sees it ramp: the chip is told if it reads another level.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::TraceVoltageChanged(CTimeline* pcTimeline, float32 fOldVoltage)
{
	int64	iTime;
	float32	fVcc;
	float32	fVoltage;

	if ((mpcTrace == NULL) || (mpcVoltageConfigurationSource == NULL))
	{
		return;
	}
	iTime = pcTimeline->GetTime();
	fVcc = GetVCC(iTime);
	fVoltage = mpcTrace->GetVoltage(iTime);
	if (mpcVoltageConfigurationSource->GetValue(fOldVoltage, fVcc) != mpcVoltageConfigurationSource->GetValue(fVoltage, fVcc))
	{
		CreateTransitionEventFromVoltage(pcTimeline, fVoltage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A transition next tick if fVoltage is at a valid level for this port.
// Returns true if one was scheduled.
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::CreateTransitionEventFromVoltage(CTimeline* pcTimeline, float32 fVoltage)
{
	int64	iTime;
	float32	fLowVoltageIn;
	float32	fHighVoltageIn;

	if (mpcVoltageConfigurationSource == NULL)
	{
		return false;
	}

	iTime = pcTimeline->GetTime();
	fLowVoltageIn = mpcVoltageConfigurationSource->GetLowVoltageIn(GetVCC(iTime));
	fHighVoltageIn = mpcVoltageConfigurationSource->GetHighVoltageIn(GetVCC(iTime));

	if (fVoltage <= fLowVoltageIn)
	{
		CTransitionEvent::Schedule(this, fLowVoltageIn, 1, pcTimeline);
		return true;
	}
	else if (fVoltage >= fHighVoltageIn)
	{
		CTransitionEvent::Schedule(this, fHighVoltageIn, 1, pcTimeline);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The slew's estimate, then stepped on until the slew's voltage is really
// at or below the threshold.  A curve never quite arrives, so one to the
// threshold itself is still short of it as it ends, and is at it the tick
// after, once the trace is at the voltage it is held at.
//
//////////////////////////////////////////////////////////////////////////
int64 CLogicPort::CalculateLowTransitionTime(CPortOutput* pcSlew, float32 fStartVoltage, float32 fLowVoltageIn)
{
	int64	iTransitionTime;
	float32	fVoltage;

	iTransitionTime = pcSlew->CalculateTimeAtVoltage(fStartVoltage, fLowVoltageIn);
	while (iTransitionTime < pcSlew->GetSlewTime())
	{
		fVoltage = pcSlew->CalculateVoltageAtTime(pcSlew->GetTime() + iTransitionTime, fStartVoltage);
		if (fVoltage <= fLowVoltageIn)
		{
			break;
		}
		iTransitionTime++;
	}
	if (pcSlew->CalculateVoltageAtTime(pcSlew->GetTime() + pcSlew->GetSlewTime(), fStartVoltage) > fLowVoltageIn)
	{
		return pcSlew->GetSlewTime() + 1;
	}
	return iTransitionTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CLogicPort::CalculateHighTransitionTime(CPortOutput* pcSlew, float32 fStartVoltage, float32 fHighVoltageIn)
{
	int64	iTransitionTime;
	float32	fVoltage;

	iTransitionTime = pcSlew->CalculateTimeAtVoltage(fStartVoltage, fHighVoltageIn);
	while (iTransitionTime < pcSlew->GetSlewTime())
	{
		fVoltage = pcSlew->CalculateVoltageAtTime(pcSlew->GetTime() + iTransitionTime, fStartVoltage);
		if (fVoltage >= fHighVoltageIn)
		{
			break;
		}
		iTransitionTime++;
	}
	if (pcSlew->CalculateVoltageAtTime(pcSlew->GetTime() + pcSlew->GetSlewTime(), fStartVoltage) < fHighVoltageIn)
	{
		return pcSlew->GetSlewTime() + 1;
	}
	return iTransitionTime;
}


//////////////////////////////////////////////////////////////////////////
//
// Tells the chip an input has changed.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::TransitionEvent(CTimeline* pcTimeline, CTransitionEvent* pcEvent)
{
	if (pcTimeline->GetSignalWatch() != NULL)
	{
		pcTimeline->GetSignalWatch()->InputChanged(this);
	}
	GetPins()->InputTransition(pcTimeline, this);
}


//////////////////////////////////////////////////////////////////////////
//
// The pending drives at or after iTime.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::GetFutureDriveEvents(int64 iTime, CArrayEventPtr* papcDriveEvents)
{
	CPortEvent*	pcEvent;

	for (pcEvent = GetFirstEvent(); pcEvent != NULL; pcEvent = pcEvent->GetNextOnPort())
	{
		if (pcEvent->IsDriveEvent() && (pcEvent->GetTime() >= iTime))
		{
			papcDriveEvents->Add(pcEvent);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pending slews and drives after iTime.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::GetOutputEventsAfter(int64 iTime, CArrayEventPtr* papcOutputEvents)
{
	CPortEvent*	pcEvent;

	for (pcEvent = GetFirstEvent(); pcEvent != NULL; pcEvent = pcEvent->GetNextOnPort())
	{
		if (pcEvent->IsOutputEvent() && (pcEvent->GetTime() > iTime))
		{
			papcOutputEvents->Add(pcEvent);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets the output and the events, which the timeline has already
// dropped.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::Reset(void)
{
	mcOutput.Init();
	OutputChanged();
	mcEvents.Init();
	meWritten = PW_None;
	Unjoin();
}


//////////////////////////////////////////////////////////////////////////
//
// The port's output isn't what it was: its trace is told, so that it works out
// its voltage again.  Whatever changes the output calls it, as loading a saved
// one through GetOutput does.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::OutputChanged(void)
{
	if (mpcTrace != NULL)
	{
		mpcTrace->DriveChanged(&mcOutput);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::SetSeriesResistance(float32 fResistance)
{
	mfSeriesResistance = fResistance;
	OutputChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CLogicPort::GetVoltageOut(int64 iTime)
{
	return mcOutput.GetVoltage(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
// What the port drives, strongly or through its series resistor; with a
// pull-up and nothing driven, its chip's VCC through the pull-up, or ground
// through a pull-down.
//
//////////////////////////////////////////////////////////////////////////
float32 CLogicPort::GetDrive(int64 iTime, float32* pfResistance)
{
	float32	fVoltage;

	fVoltage = mcOutput.GetVoltage(iTime);
	if (!IsVoltage(fVoltage) && (mfPullUpResistance > 0.0f))
	{
		*pfResistance = mfPullUpResistance;
		return mbPullDown ? GetGND(iTime) : GetVCC(iTime);
	}
	*pfResistance = mfSeriesResistance;
	return fVoltage;
}


//////////////////////////////////////////////////////////////////////////
//
// A slew that starts or ends below fHoldVoltage holds all the way, so what
// it reaches follows it until the drive at its end lets it go.
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::IsHolding(int64 iTime, float32 fVoltage, float32 fHoldVoltage)
{
	if (mcOutput.IsSlew() && mcOutput.ForTime(iTime))
	{
		return (mcOutput.GetStartVoltage() < fHoldVoltage) || (mcOutput.GetEndVoltage() < fHoldVoltage);
	}
	return CPort::IsHolding(iTime, fVoltage, fHoldVoltage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CLogicPort::GetVCC(int64 iTime)
{
	return GetSupply()->GetVoltageIn(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CLogicPort::GetGND(int64 iTime)
{
	return GetPins()->GetVoltageGround()->GetVoltageIn(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
// Like "Events [2]:  Slew: Time [1024],  Drive: Time [2048],  ".
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::AppendEvents(CChars* psz)
{
	CPortEvent*	pcEvent;

	psz->Append("Events [");
	psz->Append(NumEvents());
	psz->Append("]:  ");
	for (pcEvent = GetFirstEvent(); pcEvent != NULL; pcEvent = pcEvent->GetNextOnPort())
	{
		pcEvent->PrintShort(psz);
		psz->Append(",  ");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The earliest of those pending, NULL for none; CPortEvent::GetNextOnPort gives
// the others.
//
//////////////////////////////////////////////////////////////////////////
CPortEvent* CLogicPort::GetFirstEvent(void) const
{
	SLLNode*	psNode;

	psNode = mcEvents.GetHead();
	return (psNode != NULL) ? (CPortEvent*)((SEventNode*)psNode)->pcEvent : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Counts them.
//
//////////////////////////////////////////////////////////////////////////
size CLogicPort::NumEvents(void) const
{
	CPortEvent*	pcEvent;
	size		uiNumEvents;

	uiNumEvents = 0;
	for (pcEvent = GetFirstEvent(); pcEvent != NULL; pcEvent = pcEvent->GetNextOnPort())
	{
		uiNumEvents++;
	}
	return uiNumEvents;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
CPortEvent* CLogicPort::GetEvent(size uiIndex)
{
	CPortEvent*	pcEvent;

	pcEvent = GetFirstEvent();
	while ((pcEvent != NULL) && (uiIndex > 0))
	{
		pcEvent = pcEvent->GetNextOnPort();
		uiIndex--;
	}
	return pcEvent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogicPort::IsLogicPort(void) const { return true; }
void CLogicPort::SetOutputDelay(int64 iDelay) { miOutputDelay = iDelay; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::SetLetGoAssumed(bool bAssumed) { mbLetGoAssumed = bAssumed; }
bool CLogicPort::IsLetGoAssumed(void) const { return mbLetGoAssumed; }
CVoltageConfigurationSource* CLogicPort::GetVoltageConfigurationSource(void) const { return mpcVoltageConfigurationSource; }
CPortOutput* CLogicPort::GetOutput(void) { return &mcOutput; }
EPortWritten CLogicPort::GetWritten(void) const { return meWritten; }
bool CLogicPort::IsDriving(void) const { return (meWritten != PW_None) && (meWritten != PW_Impedance); }
void CLogicPort::SetPullUp(float32 fResistance) { mfPullUpResistance = fResistance; }
float32 CLogicPort::GetPullUp(void) const { return mfPullUpResistance; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::SetPullDown(float32 fResistance)
{
	mfPullUpResistance = fResistance;
	mbPullDown = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The levels it works at, for a port whose levels aren't its chip's others'.
//
//////////////////////////////////////////////////////////////////////////
void CLogicPort::SetVoltageConfigurationSource(CVoltageConfigurationSource* pcSource) { mpcVoltageConfigurationSource = pcSource; }
void CLogicPort::SetWatched(size uiWatched) { muiWatched = uiWatched; }
size CLogicPort::GetWatched(void) const { return muiWatched; }
float32 CLogicPort::GetSeriesResistance(void) const { return mfSeriesResistance; }
void CLogicPort::SetSupply(CPowerInPort* pcSupply) { mpcSupply = pcSupply; }
CPowerInPort* CLogicPort::GetSupply(void) const { return (mpcSupply != NULL) ? mpcSupply : GetPins()->GetVoltageCommon(); }
bool CLogicPort::IsHalf(void) const { return meWritten == PW_Half; }
CPins* CLogicPort::GetPins(void) const { return (CPins*)mpcHolder; }

