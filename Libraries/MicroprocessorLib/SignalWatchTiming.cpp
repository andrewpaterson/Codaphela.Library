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
#include "Timeline.h"
#include "Circuit.h"
#include "PartTimes.h"
#include "SignalWatch.h"


//////////////////////////////////////////////////////////////////////////
//
// What the chip's inputs need, if its part's times are known.  Pins on nothing are
// left out.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddTimes(CIntegratedCircuit* pcChip, CChipInputs* pcInputs)
{
	SSignalTimed	sTimed;
	SChipPulse*		psPulse;
	int				iIndex;
	size			i;

	pcChip->GetChipTimes(pcInputs, FindPartTimes(pcChip->GetPartNumber(), pcChip->GetVCC(mpcTimeline->GetTime())));
	if ((pcInputs->NumTaken() > 0) && (pcInputs->NumTimes() == 0) && (pcInputs->NumPulses() == 0) && pcChip->IsPowered(mpcTimeline->GetTime()))
	{
		mapcUntimed.Add(pcChip);
	}
	for (i = 0; i < pcInputs->NumTimes(); i++)
	{
		sTimed.sTime = *pcInputs->GetTime(i);
		sTimed.iTaken = -1;
		if ((sTimed.sTime.pcPort->GetTrace() != NULL) && (sTimed.sTime.sTake.pcClock->GetTrace() != NULL))
		{
			iIndex = (int)masTimed.NumElements();
			masTimed.Add(&sTimed);
			WatchTake(&sTimed.sTime.sTake);
			GetWatched(sTimed.sTime.sTake.pcClock)->aiClocked.Add(iIndex);
			Watch(sTimed.sTime.pcPort)->aiTimed.Add(iIndex);
		}
	}
	for (i = 0; i < pcInputs->NumPulses(); i++)
	{
		psPulse = pcInputs->GetPulse(i);
		if (psPulse->sEnd.pcClock->GetTrace() != NULL)
		{
			iIndex = (int)masPulses.NumElements();
			masPulses.Add(psPulse);
			WatchTake(&psPulse->sEnd);
			GetWatched(psPulse->sEnd.pcClock)->aiPulses.Add(iIndex);
			if (psPulse->pcWhileLow != NULL)
			{
				Watch(psPulse->pcWhileLow);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The clock and the conditions.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::WatchTake(SChipInputTake* psTake)
{
	size	i;

	Watch(psTake->pcClock);
	for (i = 0; i < psTake->uiConditions; i++)
	{
		Watch(psTake->apcConditions[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When the pin last changed, but for a change now.
//
//////////////////////////////////////////////////////////////////////////
int64 CSignalWatch::GetChangedBefore(CLogicPort* pcPort)
{
	SSignalWatched*	psWatched;

	psWatched = GetWatched(pcPort);
	return (psWatched->iChanged == mpcTimeline->GetTime()) ? psWatched->iBefore : psWatched->iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Since when the clock, which has just changed, was at its other level with the
// conditions met.
//
//////////////////////////////////////////////////////////////////////////
int64 CSignalWatch::GetBegan(SChipInputTake* psTake)
{
	int64	iBegan;
	int64	iChanged;
	size	i;

	iBegan = GetChangedBefore(psTake->pcClock);
	for (i = 0; i < psTake->uiConditions; i++)
	{
		iChanged = GetChangedBefore(psTake->apcConditions[i]);
		iBegan = (iChanged > iBegan) ? iChanged : iBegan;
	}
	return iBegan;
}


//////////////////////////////////////////////////////////////////////////
//
// The clock has gone this way: whether the inputs it takes in were there for long
// enough.  One that changes with it changed after it, as WasAt has it.  One the
// chip itself drives, as an SD card does its data while it's read, isn't taken in.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckTimes(SSignalWatched* psClock, bool bRising)
{
	SSignalTimed*	psTimed;
	int64			iTime;
	size			i;

	iTime = mpcTimeline->GetTime();
	for (i = 0; i < psClock->aiClocked.NumElements(); i++)
	{
		psTimed = masTimed.Get(psClock->aiClocked.GetValue(i));
		if (!IsTaken(&psTimed->sTime.sTake, bRising) || psTimed->sTime.pcPort->IsDriving())
		{
			continue;
		}
		psTimed->iTaken = iTime;
		CheckSetup(psTimed);
		if ((GetWatched(psTimed->sTime.pcPort)->iChanged == iTime) && (psTimed->sTime.iHold > 0))
		{
			AddTiming(STG_Hold, psTimed->sTime.pcPort, &psTimed->sTime.sTake, psTimed->sTime.iHold, 0, iTime);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckSetup(SSignalTimed* psTimed)
{
	SChipInputTime*	psTime;
	SSignalWatched*	psInput;
	ETraceValue		eLevel;
	int64			iTime;
	int64			iChanged;
	int64			iBegan;

	psTime = &psTimed->sTime;
	psInput = GetWatched(psTime->pcPort);
	iTime = mpcTimeline->GetTime();
	iChanged = GetChangedBefore(psTime->pcPort);
	eLevel = (psInput->iChanged == iTime) ? psInput->eBefore : psInput->eLevel;
	if ((iChanged <= miSettled) || ((psTime->eTo != TV_Undriven) && (psTime->eTo != eLevel)))
	{
		return;
	}
	iBegan = psTime->bSteady ? GetBegan(&psTime->sTake) : iTime;
	if (iChanged > iBegan)
	{
		AddTiming(STG_Steady, psTime->pcPort, &psTime->sTake, iTime - iBegan, iTime - iChanged, iBegan);
	}
	else if (iTime - iChanged < psTime->iSetup)
	{
		AddTiming(STG_Setup, psTime->pcPort, &psTime->sTake, psTime->iSetup, iTime - iChanged, iChanged);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The input has just changed: whether its clocks took it in long enough ago.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckHolds(SSignalWatched* psInput)
{
	SSignalTimed*	psTimed;
	int64			iHad;
	size			i;

	for (i = 0; i < psInput->aiTimed.NumElements(); i++)
	{
		psTimed = masTimed.Get(psInput->aiTimed.GetValue(i));
		iHad = mpcTimeline->GetTime() - psTimed->iTaken;
		if ((psTimed->iTaken > miSettled) && (iHad < psTimed->sTime.iHold))
		{
			AddTiming(STG_Hold, psTimed->sTime.pcPort, &psTimed->sTime.sTake, psTimed->sTime.iHold, iHad, psTimed->iTaken);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pin has gone this way, and may have ended a pulse.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::CheckPulses(SSignalWatched* psClock, bool bRising)
{
	SChipPulse*	psPulse;
	int64		iBegan;
	int64		iHad;
	size		i;

	for (i = 0; i < psClock->aiPulses.NumElements(); i++)
	{
		psPulse = masPulses.Get(psClock->aiPulses.GetValue(i));
		if (IsTaken(&psPulse->sEnd, bRising) && ((psPulse->pcWhileLow == NULL) || WasAt(psPulse->pcWhileLow, false)))
		{
			iBegan = GetBegan(&psPulse->sEnd);
			iHad = mpcTimeline->GetTime() - iBegan;
			if ((iBegan > miSettled) && (iHad < psPulse->iLeast))
			{
				AddTiming(STG_Pulse, psPulse->sEnd.pcClock, &psPulse->sEnd, psPulse->iLeast, iHad, iBegan);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The two came too close, the first at iFirst.  What falls shortest is kept, what
// isn't skewed before what is.
//
//////////////////////////////////////////////////////////////////////////
void CSignalWatch::AddTiming(ESignalTiming eTiming, CLogicPort* pcPort, SChipInputTake* psTake, int64 iNeeded, int64 iHad, int64 iFirst)
{
	SSignalTiming*	psTiming;
	CLogicPort*		pcClock;
	bool			bSkewed;
	bool			bWorse;
	size			i;

	pcClock = (eTiming != STG_Pulse) ? psTake->pcClock : NULL;
	bSkewed = mbTogether && (iFirst >= miDriven);
	psTiming = NULL;
	for (i = 0; (i < masTimings.NumElements()) && (psTiming == NULL); i++)
	{
		psTiming = masTimings.Get(i);
		if ((psTiming->eTiming != eTiming) || (psTiming->pcPort != pcPort) || (psTiming->pcClock != pcClock) || (psTiming->bRising != psTake->bRising))
		{
			psTiming = NULL;
		}
	}
	bWorse = (psTiming == NULL) || ((bSkewed == psTiming->bSkewed) ? (iNeeded - iHad > psTiming->iNeeded - psTiming->iHad) : psTiming->bSkewed);
	if (bWorse)
	{
		psTiming = (psTiming != NULL) ? psTiming : masTimings.Add();
		psTiming->eTiming = eTiming;
		psTiming->pcPort = pcPort;
		psTiming->pcClock = pcClock;
		psTiming->bRising = psTake->bRising;
		psTiming->iNeeded = iNeeded;
		psTiming->iHad = iHad;
		psTiming->iAt = mpcTimeline->GetTime();
		psTiming->bSkewed = bSkewed;
	}
}

