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
#include "BaseLib/PointerFunctions.h"
#include "Voltage.h"
#include "LongTime.h"
#include "Timeline.h"
#include "Trace.h"
#include "Circuit.h"
#include "SignalWatch.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSignalFight::Init(CLogicPort* pcThePort, CPort* pcTheOther)
{
	pcPort = pcThePort;
	pcOther = pcTheOther;
	iStarted = -1;
	iLongest = 0;
	iLongestAt = 0;
	iLongestAssumed = 0;
	iLongestAssumedAt = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps how long it was if that's the longest yet.
//
//////////////////////////////////////////////////////////////////////////
void SSignalFight::Ended(int64 iTime, bool bAssumed)
{
	int64	iFor;

	iFor = iTime - iStarted;
	if (bAssumed && (iFor > iLongestAssumed))
	{
		iLongestAssumed = iFor;
		iLongestAssumedAt = iStarted;
	}
	else if (!bAssumed && (iFor > iLongest))
	{
		iLongest = iFor;
		iLongestAt = iStarted;
	}
	iStarted = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Init(void)
{
	mpcTimeline = NULL;
	mapcOutside.Init();
	mapcOutsideTraces.Init();
	mapsWatched.Init();
	masTaken.Init();
	masFights.Init();
	muiFighting = 0;
	masFloats.Init();
	masTimed.Init();
	masPulses.Init();
	masTimings.Init();
	mapcUntimed.Init();
	mcSwitched.Init();
	miSettled = -1;
	miDriven = -1;
	mbTogether = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Kill(void)
{
	SSignalWatched*	psWatched;
	size			i;

	Stop();
	mcSwitched.Kill();
	mapcUntimed.Kill();
	masTimings.Kill();
	masPulses.Kill();
	masTimed.Kill();
	masFloats.Kill();
	masFights.Kill();
	masTaken.Kill();
	for (i = 0; i < mapsWatched.NumElements(); i++)
	{
		psWatched = mapsWatched.GetPtr(i);
		psWatched->aiPulses.Kill();
		psWatched->aiTimed.Kill();
		psWatched->aiClocked.Kill();
		psWatched->aiTaken.Kill();
		SafeFree(psWatched);
	}
	mapsWatched.Kill();
	mapcOutsideTraces.Kill();
	mapcOutside.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The chip isn't the circuit's: what it drives fights with nothing.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::LeaveOut(CIntegratedCircuit* pcDriver) { mapcOutside.Add(pcDriver->GetPins()); }


//////////////////////////////////////////////////////////////////////////
//
// The trace goes out of the circuit, so what floats on it may not.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::LeaveOut(CTrace* pcTrace) { mapcOutsideTraces.Add(pcTrace); }


//////////////////////////////////////////////////////////////////////////
//
// Watches the circuit from now on, beginning with what is so already.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Start(CCircuit* pcCircuit, CTimeline* pcTimeline)
{
	size	i;

	mpcTimeline = pcTimeline;
	miSettled = pcTimeline->GetTime();
	for (i = 0; i < pcCircuit->NumIntegratedCircuits(); i++)
	{
		AddInputs(pcCircuit->GetIntegratedCircuit(i));
	}
	for (i = 0; i < mapsWatched.NumElements(); i++)
	{
		InputChanged(mapsWatched.GetPtr(i)->pcPort);
	}
	for (i = 0; i < pcCircuit->NumTraces(); i++)
	{
		TraceJoined(pcCircuit->GetTrace(i));
	}
	pcTimeline->SetSignalWatch(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The circuit's inputs are about to be driven from outside it, several of them
// at once or not.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Driven(bool bTogether)
{
	miDriven = (mpcTimeline != NULL) ? mpcTimeline->GetTime() : miDriven;
	mbTogether = bTogether;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing more happens until the circuit's driven again, however long that is,
// so what is still so lasts.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Settled(void)
{
	SSignalFight*	psFight;
	SSignalWatched*	psWatched;
	size			i;

	if (mpcTimeline == NULL)
	{
		return;
	}
	for (i = 0; i < masFights.NumElements(); i++)
	{
		psFight = masFights.Get(i);
		if ((psFight->iStarted >= 0) && (psFight->iLongest < SIGNAL_LASTING))
		{
			psFight->iLongest = SIGNAL_LASTING;
			psFight->iLongestAt = psFight->iStarted;
		}
	}
	for (i = 0; i < mapsWatched.NumElements(); i++)
	{
		psWatched = mapsWatched.GetPtr(i);
		if (psWatched->iFloating >= 0)
		{
			AddFloat(psWatched->pcPort, NULL, SIGNAL_LASTING, psWatched->iFloating);
		}
	}
	miSettled = mpcTimeline->GetTime();
}


//////////////////////////////////////////////////////////////////////////
//
// What is still so ends now, though nothing let go.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::Stop(void)
{
	SSignalWatched*	psWatched;
	int64			iTime;
	size			i;

	if (mpcTimeline == NULL)
	{
		return;
	}
	iTime = mpcTimeline->GetTime();
	for (i = 0; i < masFights.NumElements(); i++)
	{
		if (masFights.Get(i)->iStarted >= 0)
		{
			masFights.Get(i)->Ended(iTime, false);
		}
	}
	muiFighting = 0;
	for (i = 0; i < mapsWatched.NumElements(); i++)
	{
		psWatched = mapsWatched.GetPtr(i);
		if (psWatched->iFloating >= 0)
		{
			AddFloat(psWatched->pcPort, NULL, iTime - psWatched->iFloating, psWatched->iFloating);
			psWatched->iFloating = -1;
		}
	}
	mpcTimeline->SetSignalWatch(NULL);
	mpcTimeline = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The chip's controls and clocks, and what it takes in.  Pins on nothing are
// left out.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddInputs(CIntegratedCircuit* pcChip)
{
	CChipInputs		cInputs;
	SChipInput*		psInput;
	int				iTaken;
	size			i;

	if (mapcOutside.Find(pcChip->GetPins()) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	cInputs.Init();
	pcChip->GetChipInputs(&cInputs);
	for (i = 0; i < cInputs.NumControls(); i++)
	{
		if (cInputs.GetControl(i)->GetTrace() != NULL)
		{
			Watch(cInputs.GetControl(i))->bControl = true;
		}
	}
	for (i = 0; i < cInputs.NumTaken(); i++)
	{
		psInput = cInputs.GetTaken(i);
		if ((psInput->pcPort->GetTrace() == NULL) || (psInput->sTake.pcClock->GetTrace() == NULL))
		{
			continue;
		}
		iTaken = (int)masTaken.NumElements();
		masTaken.Add(psInput);
		WatchTake(&psInput->sTake);
		GetWatched(psInput->sTake.pcClock)->aiTaken.Add(iTaken);
	}
	AddTimes(pcChip, &cInputs);
	cInputs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The port among those whose level is followed, added if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
SSignalWatched* CSignalWatch::Watch(CLogicPort* pcPort)
{
	SSignalWatched*	psWatched;

	psWatched = GetWatched(pcPort);
	if (psWatched == NULL)
	{
		psWatched = NewMalloc<SSignalWatched>();
		psWatched->pcPort = pcPort;
		psWatched->bControl = false;
		psWatched->eLevel = TV_Undriven;
		psWatched->eBefore = TV_Undriven;
		psWatched->iChanged = -1;
		psWatched->iBefore = -1;
		psWatched->iLetGo = -1;
		psWatched->iFloating = -1;
		psWatched->aiTaken.Init();
		psWatched->aiClocked.Init();
		psWatched->aiTimed.Init();
		psWatched->aiPulses.Init();
		pcPort->SetWatched(mapsWatched.NumElements());
		mapsWatched.Add(psWatched);
	}
	return psWatched;
}


//////////////////////////////////////////////////////////////////////////
//
// What is known of a port, where the port says it is (CLogicPort::GetWatched).
// NULL if this isn't watching it: a port says 0 until it's watched, and what
// another watch told it after that, so the record found must be the port's.
//
//////////////////////////////////////////////////////////////////////////
SSignalWatched* CSignalWatch::GetWatched(CLogicPort* pcPort)
{
	SSignalWatched*	psWatched;

	if (pcPort->GetWatched() >= mapsWatched.NumElements())
	{
		return NULL;
	}
	psWatched = mapsWatched.GetPtr(pcPort->GetWatched());
	return (psWatched->pcPort == pcPort) ? psWatched : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the trace, or one joined to it, goes out of the circuit.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the traces joined to one, all it shares with the others that do.
bool CSignalWatch::IsOutside(CTrace* pcTrace)
{
	CArrayTraceReach	asReached;
	bool				bOutside;
	size				i;

	bOutside = mapcOutsideTraces.Find(pcTrace) != ARRAY_ELEMENT_NOT_FOUND;
	if (!bOutside && pcTrace->HasJoins())
	{
		asReached.Init();
		pcTrace->GetReached(&asReached);
		for (i = 0; (i < asReached.NumElements()) && !bOutside; i++)
		{
			bOutside = mapcOutsideTraces.Find(asReached.Get(i)->pcTrace) != ARRAY_ELEMENT_NOT_FOUND;
		}
		asReached.Kill();
	}
	return bOutside;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the port is driving to, no more than fPass, through a series
// resistor or not.  False if it drives nothing, or only pulls, or isn't the
// circuit's.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::GetOutput(CPort* pcPort, float32 fPass, float32* pfVoltage)
{
	float32	fVoltage;
	float32	fResistance;

	if (pcPort->IsLogicPort())
	{
		fVoltage = ((CLogicPort*)pcPort)->GetOutput()->GetEndVoltage();
		fResistance = 0.0f;
	}
	else
	{
		fVoltage = pcPort->GetDrive(mpcTimeline->GetTime(), &fResistance);
	}
	if (!IsVoltage(fVoltage) || (fResistance != 0.0f) || (mapcOutside.Find(pcPort->GetHolder()) != ARRAY_ELEMENT_NOT_FOUND))
	{
		return false;
	}
	*pfVoltage = (fVoltage < fPass) ? fVoltage : fPass;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The most that gets from one trace to the other, 0 if they aren't joined.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the traces joined to one, all it shares with the others that do.
float32 CSignalWatch::GetPass(CTrace* pcFrom, CTrace* pcTo)
{
	CArrayTraceReach	asReached;
	float32				fPass;
	size				i;

	if (pcFrom == pcTo)
	{
		return TRACE_PASS_ALL;
	}
	fPass = 0.0f;
	if ((pcFrom != NULL) && (pcTo != NULL) && pcFrom->HasJoins())
	{
		asReached.Init();
		pcFrom->GetReached(&asReached);
		for (i = 0; i < asReached.NumElements(); i++)
		{
			fPass = (asReached.Get(i)->pcTrace == pcTo) ? asReached.Get(i)->fPass : fPass;
		}
		asReached.Kill();
	}
	return fPass;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two drive what they're both on to different levels.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::IsFighting(CPort* pcPort, CPort* pcOther)
{
	float32		fPass;
	float32		fVoltage;
	float32		fOther;

	if (!GetOutput(pcOther, TRACE_PASS_ALL, &fOther))
	{
		return false;
	}
	fPass = GetPass(pcPort->GetTrace(), pcOther->GetTrace());
	return (fPass > 0.0f) && GetOutput(pcPort, fPass, &fVoltage) && GetOutput(pcOther, fPass, &fOther) && (fabsf(fVoltage - fOther) > SIGNAL_FIGHT_VOLTAGE);
}


//////////////////////////////////////////////////////////////////////////
//
// Those fights that are over end now.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckFights(void)
{
	SSignalFight*	psFight;
	float32			fVoltage;
	bool			bAssumed;
	size			i;

	if (muiFighting == 0)
	{
		return;
	}
	for (i = 0; i < masFights.NumElements(); i++)
	{
		psFight = masFights.Get(i);
		if ((psFight->iStarted >= 0) && !IsFighting(psFight->pcPort, psFight->pcOther))
		{
			bAssumed = psFight->pcPort->IsLetGoAssumed() && !GetOutput(psFight->pcPort, TRACE_PASS_ALL, &fVoltage);
			bAssumed |= psFight->pcOther->IsLogicPort() && ((CLogicPort*)psFight->pcOther)->IsLetGoAssumed() && !GetOutput(psFight->pcOther, TRACE_PASS_ALL, &fVoltage);
			psFight->Ended(mpcTimeline->GetTime(), bAssumed);
			muiFighting--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The port's fights with the others on the trace, which is its own or joined
// to it, that haven't begun already.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddFights(CLogicPort* pcPort, CTrace* pcTrace)
{
	SSignalFight*	psFight;
	CPort*			pcOther;
	size			i;
	size			j;

	for (i = 0; i < pcTrace->NumDrivers(); i++)
	{
		pcOther = pcTrace->GetDriver(i);
		if ((pcOther == pcPort) || !IsFighting(pcPort, pcOther))
		{
			continue;
		}
		psFight = NULL;
		for (j = 0; (j < masFights.NumElements()) && (psFight == NULL); j++)
		{
			psFight = masFights.Get(j);
			if (((psFight->pcPort != pcPort) || (psFight->pcOther != pcOther)) && ((psFight->pcPort != pcOther) || (psFight->pcOther != pcPort)))
			{
				psFight = NULL;
			}
		}
		if (psFight == NULL)
		{
			psFight = masFights.Add();
			psFight->Init(pcPort, pcOther);
		}
		if (psFight->iStarted < 0)
		{
			psFight->iStarted = mpcTimeline->GetTime();
			muiFighting++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddFights(CLogicPort* pcPort)
{
	CArrayTraceReach	asReached;
	float32				fVoltage;
	size				i;

	if ((pcPort->GetTrace() == NULL) || !GetOutput(pcPort, TRACE_PASS_ALL, &fVoltage))
	{
		return;
	}
	AddFights(pcPort, pcPort->GetTrace());
	if (pcPort->GetTrace()->HasJoins())
	{
		asReached.Init();
		pcPort->GetTrace()->GetReached(&asReached);
		for (i = 0; i < asReached.NumElements(); i++)
		{
			AddFights(pcPort, asReached.Get(i)->pcTrace);
		}
		asReached.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The port has begun to drive its trace, somewhere else, or let go of it.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::OutputChanged(CLogicPort* pcPort)
{
	CPins*	pcPins;

	pcPins = pcPort->GetPins();
	mcSwitched.Add(&pcPins);
	CheckFights();
	AddFights(pcPort);
}


//////////////////////////////////////////////////////////////////////////
//
// The trace has been joined to another, or parted from one.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::TraceJoined(CTrace* pcTrace)
{
	size	i;

	CheckFights();
	for (i = 0; i < pcTrace->NumConnectedPorts(); i++)
	{
		if (pcTrace->GetConnectedPort(i)->IsLogicPort())
		{
			AddFights((CLogicPort*)pcTrace->GetConnectedPort(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The port's chip is about to see that its trace has changed.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::InputChanged(CLogicPort* pcPort)
{
	SSignalWatched*	psWatched;
	STraceValue		sValue;
	ETraceValue		eLevel;
	int64			iTime;
	bool			bLost;  //It was let go for longer than its trace held it.

	psWatched = GetWatched(pcPort);
	if (psWatched == NULL)
	{
		return;
	}
	FollowFloating(psWatched);
	iTime = mpcTimeline->GetTime();
	sValue = pcPort->ReadValue(iTime);
	if (!sValue.IsHigh() && !sValue.IsLow())
	{
		psWatched->iLetGo = ((sValue.eValue == TV_Undriven) && (psWatched->iLetGo < 0)) ? iTime : psWatched->iLetGo;
		return;
	}
	eLevel = sValue.IsHigh() ? TV_High : TV_Low;
	bLost = (psWatched->iLetGo >= 0) && (iTime - psWatched->iLetGo > NanosecondsToTime((int64)TRACE_HELD_TIME));
	psWatched->iLetGo = -1;
	if ((eLevel == psWatched->eLevel) && !bLost)
	{
		return;
	}
	psWatched->eBefore = psWatched->eLevel;
	psWatched->eLevel = eLevel;
	psWatched->iBefore = (psWatched->iChanged == iTime) ? psWatched->iBefore : psWatched->iChanged;
	psWatched->iChanged = iTime;
	CheckHolds(psWatched);
	if ((psWatched->eBefore != TV_Undriven) && (psWatched->eBefore != eLevel))
	{
		CheckTaken(psWatched, eLevel == TV_High);
		CheckTimes(psWatched, eLevel == TV_High);
		CheckPulses(psWatched, eLevel == TV_High);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an output is wired to the port's trace, or one joined to it, and
// every one there has let go.  One whose level isn't known hasn't, nor may
// one whose chip has a control that isn't: a test can leave a circuit's
// inputs undriven.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the traces joined to one, all it shares with the others that do.
bool CSignalWatch::IsLetGo(CLogicPort* pcPort)
{
	CArrayTraceReach	asReached;
	size				uiLetGo;
	size				i;
	bool				bLetGo;

	uiLetGo = 0;
	bLetGo = AreLetGo(pcPort, pcPort->GetTrace(), &uiLetGo);
	if (bLetGo && pcPort->GetTrace()->HasJoins())
	{
		asReached.Init();
		pcPort->GetTrace()->GetReached(&asReached);
		for (i = 0; (i < asReached.NumElements()) && bLetGo; i++)
		{
			bLetGo = AreLetGo(pcPort, asReached.Get(i)->pcTrace, &uiLetGo);
		}
		asReached.Kill();
	}
	return bLetGo && (uiLetGo > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the outputs on the trace have all let go, how many there are added
// to *puiLetGo.  A switch's drive nothing, but could join the trace to what
// does.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::AreLetGo(CLogicPort* pcPort, CTrace* pcTrace, size* puiLetGo)
{
	CLogicPort*			pcOther;
	CIntegratedCircuit*	pcChip;
	size				i;

	for (i = 0; i < pcTrace->NumDrivers(); i++)
	{
		pcOther = (CLogicPort*)pcTrace->GetDriver(i);
		if ((pcOther == pcPort) || !pcOther->IsLogicPort() || ((pcOther->GetPortType() != PT_Output) && (pcOther->GetPortType() != PT_Bidirectional)))
		{
			continue;
		}
		pcChip = pcOther->GetPins()->GetIntegratedCircuit();
		if ((!pcChip->IsSwitch() && (pcOther->GetWritten() != PW_Impedance)) || !AreControlsKnown(pcChip))
		{
			return false;
		}
		(*puiLetGo)++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each of the chip's controls that is wired is high or low.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::AreControlsKnown(CIntegratedCircuit* pcChip)
{
	CChipInputs	cInputs;
	STraceValue	sValue;
	bool		bKnown;
	size		i;

	cInputs.Init();
	pcChip->GetChipInputs(&cInputs);
	bKnown = true;
	for (i = 0; (i < cInputs.NumControls()) && bKnown; i++)
	{
		if (cInputs.GetControl(i)->GetTrace() != NULL)
		{
			sValue = cInputs.GetControl(i)->ReadHeld(mpcTimeline);
			bKnown = sValue.IsHigh() || sValue.IsLow();
		}
	}
	cInputs.Kill();
	return bKnown;
}


//////////////////////////////////////////////////////////////////////////
//
// Since when nothing has driven a control, and for how long once something
// does.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::FollowFloating(SSignalWatched* psWatched)
{
	int64	iTime;
	bool	bFloating;

	iTime = mpcTimeline->GetTime();
	bFloating = psWatched->bControl && !IsVoltage(psWatched->pcPort->GetTrace()->GetVoltage(iTime)) && !IsOutside(psWatched->pcPort->GetTrace()) && IsLetGo(psWatched->pcPort);
	if (bFloating && (psWatched->iFloating < 0))
	{
		psWatched->iFloating = iTime;
	}
	else if (!bFloating && (psWatched->iFloating >= 0))
	{
		AddFloat(psWatched->pcPort, NULL, iTime - psWatched->iFloating, psWatched->iFloating);
		psWatched->iFloating = -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A trace's capacitance holds what a control was at for a while.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddFloat(CLogicPort* pcPort, CLogicPort* pcClock, int64 iLongest, int64 iAt)
{
	SSignalFloat*	psFloat;
	size			i;

	if ((pcClock == NULL) && (iLongest <= NanosecondsToTime((int64)TRACE_HELD_TIME)))
	{
		return;
	}
	for (i = 0; i < masFloats.NumElements(); i++)
	{
		psFloat = masFloats.Get(i);
		if ((psFloat->pcPort == pcPort) && (psFloat->pcClock == pcClock))
		{
			if (iLongest > psFloat->iLongest)
			{
				psFloat->iLongest = iLongest;
				psFloat->iAt = iAt;
			}
			return;
		}
	}
	psFloat = masFloats.Add();
	psFloat->pcPort = pcPort;
	psFloat->pcClock = pcClock;
	psFloat->iLongest = iLongest;
	psFloat->iAt = iAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the pin was at the level as the clock changed.  One that changes
// with it still was, whichever the simulation comes to first.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::WasAt(CLogicPort* pcPort, bool bHigh)
{
	SSignalWatched*	psWatched;
	STraceValue		sValue;
	ETraceValue		eLevel;

	psWatched = GetWatched(pcPort);
	if (psWatched->iChanged == mpcTimeline->GetTime())
	{
		return psWatched->eBefore == (bHigh ? TV_High : TV_Low);
	}
	sValue = pcPort->ReadValue(mpcTimeline->GetTime());
	eLevel = sValue.IsHigh() ? TV_High : (sValue.IsLow() ? TV_Low : psWatched->eLevel);
	return eLevel == (bHigh ? TV_High : TV_Low);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the clock going this way takes anything in: the conditions are met.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::IsTaken(SChipInputTake* psTake, bool bRising)
{
	size	i;
	bool	bTaken;

	bTaken = psTake->bRising == bRising;
	for (i = 0; (i < psTake->uiConditions) && bTaken; i++)
	{
		bTaken = WasAt(psTake->apcConditions[i], psTake->abHigh[i]);
	}
	return bTaken;
}


//////////////////////////////////////////////////////////////////////////
//
// The inputs the clock takes in, going this way, are floating if they have
// been for longer than their traces hold what they were at.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckTaken(SSignalWatched* psClock, bool bRising)
{
	SChipInput*		psInput;
	size			i;

	for (i = 0; i < psClock->aiTaken.NumElements(); i++)
	{
		psInput = masTaken.Get(psClock->aiTaken.GetValue(i));
		if (IsTaken(&psInput->sTake, bRising) && !IsVoltage(psInput->pcPort->GetTrace()->GetHeldVoltage(mpcTimeline->GetTime())) && !IsOutside(psInput->pcPort->GetTrace()) && IsLetGo(psInput->pcPort))
		{
			AddFloat(psInput->pcPort, psInput->sTake.pcClock, 0, mpcTimeline->GetTime());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSignalWatch::NumFights(void) const { return masFights.NumElements(); }
SSignalFight* CSignalWatch::GetFight(size uiIndex) { return masFights.Get(uiIndex); }
size CSignalWatch::NumFloats(void) const { return masFloats.NumElements(); }
SSignalFloat* CSignalWatch::GetFloat(size uiIndex) { return masFloats.Get(uiIndex); }
size CSignalWatch::NumTimings(void) const { return masTimings.NumElements(); }
SSignalTiming* CSignalWatch::GetTiming(size uiIndex) { return masTimings.Get(uiIndex); }
size CSignalWatch::NumUntimed(void) const { return mapcUntimed.NumElements(); }
CIntegratedCircuit* CSignalWatch::GetUntimed(size uiIndex) { return mapcUntimed.GetPtr(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// Whether any output of the chip has changed since the watch began, to be let
// go of too.
//
//////////////////////////////////////////////////////////////////////////
bool CSignalWatch::HasSwitched(CIntegratedCircuit* pcChip)
{
	CPins*	pcPins;

	pcPins = pcChip->GetPins();
	return mcSwitched.HasKey(&pcPins);
}

