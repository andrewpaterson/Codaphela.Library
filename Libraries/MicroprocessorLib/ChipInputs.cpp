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
#include "GroupPins.h"
#include "LogicPortBus.h"
#include "LongTime.h"
#include "PartTimes.h"
#include "ChipInputs.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SChipInputTake::Init(CLogicPort* pcTheClock, bool bTheRising)
{
	pcClock = pcTheClock;
	bRising = bTheRising;
	uiConditions = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The pin must be at the level as well.
//
//////////////////////////////////////////////////////////////////////////
void SChipInputTake::OnlyWhile(CLogicPort* pcPort, bool bHigh)
{
	if (uiConditions == CHIP_INPUT_CONDITIONS)
	{
		gcLogger.Error2(__METHOD__, " An input has too many conditions.", NULL);
		return;
	}
	apcConditions[uiConditions] = pcPort;
	abHigh[uiConditions] = bHigh;
	uiConditions++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::Init(void)
{
	mapcControls.Init();
	masTaken.Init();
	masTimes.Init();
	masPulses.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::Kill(void)
{
	masPulses.Kill();
	masTimes.Kill();
	masTaken.Kill();
	mapcControls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The port once, however many groups share it.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddControl(CLogicPort* pcPort)
{
	if (mapcControls.Find(pcPort) == ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcControls.Add(pcPort);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pin of the roles from one to another.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddControls(CGroupPins* pcPins, size uiFirstRole, size uiLastRole)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;

	for (uiRole = uiFirstRole; uiRole <= uiLastRole; uiRole++)
	{
		for (uiGroup = 0; uiGroup < pcPins->GetGroupCount(); uiGroup++)
		{
			for (uiBit = 0; uiBit < pcPins->GetBitCount(uiRole); uiBit++)
			{
				AddControl(pcPins->GetPin(uiRole, uiGroup, uiBit));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CLogicPort* pcPort, SChipInputTake* psTake)
{
	SChipInput*		psInput;

	psInput = masTaken.Add();
	psInput->pcPort = pcPort;
	psInput->sTake = *psTake;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake)
{
	size	i;

	for (i = 0; i < papcPorts->NumElements(); i++)
	{
		AddTaken(papcPorts->GetPtr(i), psTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CLogicPortBus* pcBus, SChipInputTake* psTake)
{
	size	i;

	for (i = 0; i < pcBus->GetWidth(); i++)
	{
		AddTaken(pcBus->GetPort(i), psTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake)
{
	size	i;

	for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
	{
		AddTaken(pcPins->GetPin(uiRole, uiGroup, i), psTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A time in nanoseconds, -1 for one that isn't known.
//
//////////////////////////////////////////////////////////////////////////
static int64 GetChipTime(float64 fNanoseconds) { return (fNanoseconds < 0) ? -1 : NanosecondsToTime(fNanoseconds); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if neither time is known.
//
//////////////////////////////////////////////////////////////////////////
SChipInputTime* CChipInputs::AddTime(CLogicPort* pcPort, ETraceValue eTo, SChipInputTake* psTake, float64 fSetup, float64 fHold)
{
	SChipInputTime*	psTime;

	if ((fSetup < 0) && (fHold < 0))
	{
		return NULL;
	}
	psTime = masTimes.Add();
	psTime->pcPort = pcPort;
	psTime->eTo = eTo;
	psTime->sTake = *psTake;
	psTime->iSetup = GetChipTime(fSetup);
	psTime->iHold = GetChipTime(fHold);
	psTime->bSteady = false;
	return psTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTimes(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake, float64 fSetup, float64 fHold)
{
	size	i;

	for (i = 0; i < papcPorts->NumElements(); i++)
	{
		AddTime(papcPorts->GetPtr(i), TV_Undriven, psTake, fSetup, fHold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTimes(CLogicPortBus* pcBus, SChipInputTake* psTake, float64 fSetup, float64 fHold)
{
	size	i;

	for (i = 0; i < pcBus->GetWidth(); i++)
	{
		AddTime(pcBus->GetPort(i), TV_Undriven, psTake, fSetup, fHold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTimes(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake, float64 fSetup, float64 fHold)
{
	size	i;

	for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
	{
		AddTime(pcPins->GetPin(uiRole, uiGroup, i), TV_Undriven, psTake, fSetup, fHold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role, which mayn't change at all until the clock.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddSteady(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake, float64 fSetup, float64 fHold)
{
	SChipInputTime*	psTime;
	size			i;

	for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
	{
		psTime = AddTime(pcPins->GetPin(uiRole, uiGroup, i), TV_Undriven, psTake, fSetup, fHold);
		if (psTime != NULL)
		{
			psTime->bSteady = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The port staying high, or low.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddPulse(CLogicPort* pcPort, bool bHigh, float64 fLeast)
{
	SChipInputTake	sEnd;

	sEnd.Init(pcPort, !bHigh);
	AddPulse(&sEnd, fLeast);
}


//////////////////////////////////////////////////////////////////////////
//
// The least times a clock is high and low.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddClock(CLogicPort* pcPort, float64 fHigh, float64 fLow)
{
	AddPulse(pcPort, true, fHigh);
	AddPulse(pcPort, false, fLow);
}


//////////////////////////////////////////////////////////////////////////
//
// A reset or set, high or low by bActive: the least time it lasts, and how long
// before the take it must have ended.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddReset(CLogicPort* pcPort, bool bActive, SChipInputTake* psTake, float64 fPulse, float64 fRecovery)
{
	AddPulse(pcPort, bActive, fPulse);
	AddTime(pcPort, bActive ? TV_Low : TV_High, psTake, fRecovery, PART_NO_TIME);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddPulse(SChipInputTake* psEnd, float64 fLeast, CLogicPort* pcWhileLow)
{
	SChipPulse*	psPulse;

	if (fLeast < 0)
	{
		return;
	}
	psPulse = masPulses.Add();
	psPulse->sEnd = *psEnd;
	psPulse->pcWhileLow = pcWhileLow;
	psPulse->iLeast = GetChipTime(fLeast);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChipInputs::NumControls(void) const { return mapcControls.NumElements(); }
CLogicPort* CChipInputs::GetControl(size uiIndex) { return mapcControls.GetPtr(uiIndex); }
size CChipInputs::NumTaken(void) const { return masTaken.NumElements(); }
SChipInput* CChipInputs::GetTaken(size uiIndex) { return masTaken.Get(uiIndex); }
size CChipInputs::NumTimes(void) const { return masTimes.NumElements(); }
SChipInputTime* CChipInputs::GetTime(size uiIndex) { return masTimes.Get(uiIndex); }
size CChipInputs::NumPulses(void) const { return masPulses.NumElements(); }
SChipPulse* CChipInputs::GetPulse(size uiIndex) { return masPulses.Get(uiIndex); }

