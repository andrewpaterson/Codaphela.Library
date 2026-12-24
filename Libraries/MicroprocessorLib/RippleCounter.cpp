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
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "Timeline.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "RippleCounter.h"

//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	//noinspection RepeatedExpression: how the Init of every chip that remembers something ends.
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CRippleCounter::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(SKnownBits, msCount);
	U_Unknown(CClockEdge, mcClock);
	U_Data(int64[RIPPLE_COUNTER_MAX_BITS], maiChangeTimes);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ERippleCounterRole), into asRoles: at most
// RIPPLE_COUNTER_MAX_BITS bits.
//
//////////////////////////////////////////////////////////////////////////
size CRippleCounter::GetRoles(SGroupPinRole* asRoles, size uiBits)
{
	asRoles[RCR_Clock].Init("CP", 1, PT_Input, false);
	asRoles[RCR_Reset].Init("MR", 1, PT_Input, false);
	asRoles[RCR_Output].Init("Q", (uiBits < RIPPLE_COUNTER_MAX_BITS) ? uiBits : RIPPLE_COUNTER_MAX_BITS, PT_Output, false);
	return RCR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::ResetState(void)
{
	PowerUpKnownBits(&msCount, GetGroupPins()->GetBitCount(RCR_Output));
	mcClock.Init();
	ClearChanges();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::ClearChanges(void)
{
	size	i;

	for (i = 0; i < RIPPLE_COUNTER_MAX_BITS; i++)
	{
		maiChangeTimes[i] = -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::WriteOutputs(CTimeline* pcTimeline)
{
	GetGroupPins()->WriteKnownBits(pcTimeline, RCR_Output, 0, &msCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::GetChipInputs(CChipInputs* pcInputs)
{
	pcInputs->AddControls(GetGroupPins(), RCR_Clock, RCR_Reset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	sTake.Init(pcPins->GetPin(RCR_Clock, 0), false);
	pcInputs->AddPulse(sTake.pcClock, true, psTimes->fClockHigh);
	pcInputs->AddPulse(sTake.pcClock, false, psTimes->fClockLow);
	pcInputs->AddPulse(pcPins->GetPin(RCR_Reset, 0), true, psTimes->fResetPulse);
	pcInputs->AddTime(pcPins->GetPin(RCR_Reset, 0), TV_Low, &sTake, psTimes->fRecovery, PART_NO_TIME);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	bool		bFalls;
	SKnownBits	sCleared;
	uint32		uiChanges;

	bFalls = (pcPort == GetGroupPins()->GetPin(RCR_Clock, 0)) && mcClock.Falls(pcPort->Read(pcTimeline));
	if (GetGroupPins()->IsHigh(pcTimeline, RCR_Reset, 0))
	{
		sCleared.Init();
		uiChanges = sCleared.GetChanges(&msCount);
		msCount = sCleared;
		ClearChanges();
		GetGroupPins()->WriteKnownBits(pcTimeline, RCR_Output, 0, &msCount, uiChanges);
	}
	else if (bFalls)
	{
		ChangeBit(pcTimeline, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bit is the other way up, and falling changes the next in a while.
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::ChangeBit(CTimeline* pcTimeline, size uiBit)
{
	int64	iDelay;

	if (((msCount.uiUnknown >> uiBit) & 1) != 0)
	{
		return;
	}
	msCount.uiValue ^= 1 << uiBit;
	msCount.WriteBit(pcTimeline, GetGroupPins()->GetPin(RCR_Output, 0, uiBit), uiBit);
	if ((((msCount.uiValue >> uiBit) & 1) == 0) && (uiBit + 1 < GetGroupPins()->GetBitCount(RCR_Output)))
	{
		iDelay = NanosecondsToTime(RIPPLE_COUNTER_STAGE_TIME);
		maiChangeTimes[uiBit + 1] = pcTimeline->GetTime() + iDelay;
		CTickEvent::Schedule(iDelay, this, pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::ExecuteTick(CTimeline* pcTimeline)
{
	size	i;

	for (i = 0; i < RIPPLE_COUNTER_MAX_BITS; i++)
	{
		if ((maiChangeTimes[i] >= 0) && (maiChangeTimes[i] <= pcTimeline->GetTime()))
		{
			maiChangeTimes[i] = -1;
			ChangeBit(pcTimeline, i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Change for each bit about to.
//
//////////////////////////////////////////////////////////////////////////
void CRippleCounter::SaveXML(CXMLWriter* pcWriter)
{
	size	i;

	msCount.SaveXML(pcWriter, "count");
	mcClock.SaveXML(pcWriter, "clock");
	for (i = 0; i < RIPPLE_COUNTER_MAX_BITS; i++)
	{
		if (maiChangeTimes[i] >= 0)
		{
			pcWriter->Begin("Change");
			pcWriter->Attribute("bit", (int64)i);
			pcWriter->Attribute("time", maiChangeTimes[i]);
			pcWriter->End();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRippleCounter::LoadXML(CMarkupTag* pcTag)
{
	STagIterator	sIter;
	CMarkupTag*		pcChange;
	int64			iBit;
	int64			iTime;

	ClearChanges();
	if (!msCount.LoadXML(pcTag, "count", GetGroupPins()->GetBitMask(RCR_Output)) || !mcClock.LoadXML(pcTag, "clock"))
	{
		return false;
	}
	for (pcChange = pcTag->GetTag("Change", &sIter); pcChange != NULL; pcChange = pcTag->GetNextTag(&sIter))
	{
		if (!LoadStateInt64(pcChange, "bit", 0, RIPPLE_COUNTER_MAX_BITS - 1, &iBit) || !LoadStateInt64(pcChange, "time", 0, MAX_INT64, &iTime))
		{
			return false;
		}
		maiChangeTimes[iBit] = iTime;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRippleCounter::GetType(void) { return RIPPLE_COUNTER_TYPE; }
const char* CRippleCounter::GetStateXMLName(void) const { return "RippleCounterState"; }
CGroupPins* CRippleCounter::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
uint32 CRippleCounter::GetCount(void) const { return msCount.uiValue; }

