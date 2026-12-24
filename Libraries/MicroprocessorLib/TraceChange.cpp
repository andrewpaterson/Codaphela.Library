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
#include "Timeline.h"
#include "TraceChange.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::Init(int64 iTime)
{
	masTraces.Init();
	miTime = iTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::Kill(void)
{
	masTraces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The trace, if there is one, and those joined to it.
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::Add(CTrace* pcTrace)
{
	if (pcTrace != NULL)
	{
		AddReach(pcTrace, TRACE_PASS_ALL, TRACE_PASS_ALL);
		AddJoined(pcTrace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The traces joined to the trace, but not it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: goes over the joined traces, all it shares with the others that do.
void CTraceChange::AddJoined(CTrace* pcTrace)
{
	CArrayTraceReach	asReached;
	STraceReach*		psReach;
	size				i;

	if ((pcTrace == NULL) || !pcTrace->HasJoins())
	{
		return;
	}
	asReached.Init();
	pcTrace->GetReached(&asReached);
	for (i = 0; i < asReached.NumElements(); i++)
	{
		psReach = asReached.Get(i);
		AddReach(psReach->pcTrace, psReach->fPass, psReach->fHold);
	}
	asReached.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With the voltage it's at.  A trace is only added once.
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::AddReach(CTrace* pcTrace, float32 fPass, float32 fHold)
{
	size			i;
	STraceReach*	psReach;

	for (i = 0; i < masTraces.NumElements(); i++)
	{
		if (masTraces.Get(i)->pcTrace == pcTrace)
		{
			return;
		}
	}
	psReach = masTraces.Add();
	psReach->pcTrace = pcTrace;
	psReach->fPass = fPass;
	psReach->fHold = fHold;
	psReach->fVoltage = pcTrace->GetVoltage(miTime);
}


//////////////////////////////////////////////////////////////////////////
//
// A port on a trace these are joined to is about to slew: their ports see
// as much of the slew as the switches between pass.
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::NotifySlew(CTimeline* pcTimeline, CPortOutput* pcSlew)
{
	size			i;
	STraceReach*	psReach;

	for (i = 0; i < masTraces.NumElements(); i++)
	{
		psReach = masTraces.Get(i);
		psReach->pcTrace->NotifySlew(pcTimeline, pcSlew, !IsVoltage(psReach->fVoltage), NULL, psReach->fPass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With bSlewTold a slew is what changed, NotifySlew told of it, and only
// what it doesn't show is told: a trace left undriven, or to its pulls.
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::Notify(CTimeline* pcTimeline, bool bSlewTold)
{
	size	i;

	for (i = 0; i < masTraces.NumElements(); i++)
	{
		NotifyTrace(pcTimeline, masTraces.Get(i), bSlewTold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTraceChange::NotifyTrace(CTimeline* pcTimeline, STraceReach* psReach, bool bSlewTold)
{
	CTrace*	pcTrace;
	float32	fVoltage;

	pcTrace = psReach->pcTrace;
	pcTrace->EndStaleWeakCurve(miTime);
	fVoltage = pcTrace->GetVoltage(miTime);
	if (!IsVoltage(psReach->fVoltage))
	{
		if (IsVoltage(fVoltage) && !bSlewTold)
		{
			pcTrace->NotifyConnected(pcTimeline, NULL);
		}
	}
	else if (!IsVoltage(fVoltage))
	{
		pcTrace->NotifyUndriven(pcTimeline, psReach->fVoltage, NULL);
	}
	else if ((fVoltage != psReach->fVoltage) && (!bSlewTold || !pcTrace->HasStrongDriver(miTime)))
	{
		pcTrace->NotifyVoltageChanged(pcTimeline, psReach->fVoltage, NULL);
		if (!bSlewTold)
		{
			pcTrace->NotifySlewsInProgress(pcTimeline);
		}
	}
}

