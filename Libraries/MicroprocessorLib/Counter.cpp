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
#include "BaseLib/Logger.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "Counter.h"


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CCounter::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CCounterPins> pPins, size uiBitWidth, uint32 uiTerminalValue, bool bSynchronousLoad, bool bSynchronousReset)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	muiBitWidth = uiBitWidth;
	muiTerminalValue = uiTerminalValue;
	mbSynchronousLoad = bSynchronousLoad;
	mbSynchronousReset = bSynchronousReset;
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCounter::Class(void)
{
	CIntegratedCircuit::Class();

	U_Size(muiBitWidth);
	U_UInt32(muiTerminalValue);
	U_UInt32(muiCount);
	U_Bool(mbTerminal);
	U_Bool(mbUnset);
	U_Bool(mbSynchronousLoad);
	U_Bool(mbSynchronousReset);
	//noinspection RepeatedExpression: each class lists its own fields.
	U_Unknown(CClockEdge, mcClock);
}

//////////////////////////////////////////////////////////////////////////
//
// Zero, not terminal.
//
//////////////////////////////////////////////////////////////////////////
void CCounter::ResetState(void)
{
	muiCount = PowerUpBits(muiBitWidth);
	mbTerminal = false;
	mbUnset = IsPowerUpUnknown();
	mcClock.InitLow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCounter::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The count and whether it's at the terminal count.
//
//////////////////////////////////////////////////////////////////////////
void CCounter::WriteOutputs(CTimeline* pcTimeline)
{
	CCounterPins*	pcPins;
	size			i;

	pcPins = GetCounterPins();
	if (mbUnset)
	{
		for (i = 0; i < muiBitWidth; i++)
		{
			pcPins->GetOutput()->GetPtr(i)->WriteHalf(pcTimeline);
		}
		pcPins->GetTerminalOutput()->WriteHalf(pcTimeline);
	}
	else
	{
		pcPins->WriteOutput(pcTimeline, muiCount, muiBitWidth);
		pcPins->GetTerminalOutput()->WriteBool(pcTimeline, mbTerminal);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its data is taken as the clock rises while load is low, or as an
// asynchronous load rises.
//
//////////////////////////////////////////////////////////////////////////
void CCounter::GetChipInputs(CChipInputs* pcInputs)
{
	CCounterPins*	pcPins;
	SChipInputTake	sTake;

	pcPins = GetCounterPins();
	pcInputs->AddControl(pcPins->GetClock());
	pcInputs->AddControl(pcPins->GetReset());
	pcInputs->AddControl(pcPins->GetLoad());
	pcInputs->AddControl(pcPins->GetCountEnable());
	pcInputs->AddControl(pcPins->GetCountEnableTerminal());
	if (mbSynchronousLoad)
	{
		sTake.Init(pcPins->GetClock(), true);
		sTake.OnlyWhile(pcPins->GetLoad(), false);
	}
	else
	{
		sTake.Init(pcPins->GetLoad(), true);
	}
	sTake.OnlyWhile(pcPins->GetReset(), true);
	pcInputs->AddTaken(pcPins->GetData(), &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCounter::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CCounterPins*	pcPins;
	SChipInputTake	sTake;
	SChipInputTake	sLoad;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetCounterPins();
	sTake.Init(pcPins->GetClock(), true);
	pcInputs->AddClock(pcPins->GetClock(), psTimes->fClockHigh, psTimes->fClockLow);
	pcInputs->AddPulse(pcPins->GetReset(), false, psTimes->fResetPulse);
	if (mbSynchronousReset)
	{
		pcInputs->AddTime(pcPins->GetReset(), TV_Undriven, &sTake, psTimes->fLoadSetup, psTimes->fHold);
	}
	else
	{
		pcInputs->AddTime(pcPins->GetReset(), TV_High, &sTake, psTimes->fRecovery, PART_NO_TIME);
	}
	sTake.OnlyWhile(pcPins->GetReset(), true);
	pcInputs->AddTime(pcPins->GetLoad(), TV_Undriven, &sTake, psTimes->fLoadSetup, psTimes->fHold);
	sLoad = sTake;
	sLoad.OnlyWhile(pcPins->GetLoad(), false);
	pcInputs->AddTimes(pcPins->GetData(), &sLoad, psTimes->fSetup, psTimes->fHold);
	sTake.OnlyWhile(pcPins->GetLoad(), true);
	pcInputs->AddTime(pcPins->GetCountEnable(), TV_Undriven, &sTake, psTimes->fEnableSetup, psTimes->fHold);
	pcInputs->AddTime(pcPins->GetCountEnableTerminal(), TV_Undriven, &sTake, psTimes->fEnableSetup, psTimes->fHold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCounter::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CCounterPins*	pcPins;
	bool			bResetLow;
	bool			bLoadLow;
	bool			bCountEnable;
	bool			bCountEnableTerminal;
	bool			bClockRising;
	uint32			uiOldState;
	uint32			uiState;
	bool			bOldTerminal;
	bool			bTerminal;
	bool			bAssigned;

	pcPins = GetCounterPins();
	bResetLow = pcPins->GetReset()->Read(pcTimeline).IsLow();
	bLoadLow = pcPins->GetLoad()->Read(pcTimeline).IsLow();
	bCountEnable = pcPins->GetCountEnable()->Read(pcTimeline).IsHigh();
	bCountEnableTerminal = pcPins->GetCountEnableTerminal()->Read(pcTimeline).IsHigh();
	bClockRising = pcPins->IsClock(pcPort) && mcClock.Rises(pcPort->Read(pcTimeline));
	uiOldState = muiCount;
	bAssigned = true;
	if (bResetLow && (!mbSynchronousReset || bClockRising))
	{
		muiCount = 0;
	}
	else if (bResetLow)
	{
		bAssigned = false;
	}
	else if (bLoadLow && !mbSynchronousLoad)
	{
		muiCount = pcPins->ReadData(pcTimeline, muiBitWidth);
	}
	else if (bLoadLow && bClockRising)
	{
		muiCount = pcPins->ReadData(pcTimeline, muiBitWidth);
	}
	else if (!bLoadLow && bClockRising && bCountEnable && bCountEnableTerminal)
	{
		if (muiCount >= muiTerminalValue)
		{
			muiCount = 0;
		}
		else
		{
			muiCount++;
		}
	}
	else
	{
		bAssigned = false;
	}

	uiState = muiCount;
	bOldTerminal = mbTerminal;
	bTerminal = (uiState == muiTerminalValue) && bCountEnableTerminal;
	mbTerminal = bTerminal;
	if ((uiOldState != uiState) || (bOldTerminal != bTerminal) || (bAssigned && mbUnset))
	{
		mbUnset = false;
		WriteOutputs(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Like "0x0A", the low 8 bits, as Logicim's getByteStringHex.
//
//////////////////////////////////////////////////////////////////////////
void CCounter::AppendCounterValueHex(CChars* psz)
{
	uint8	uiByte;

	uiByte = (uint8)muiCount;
	psz->Append("0x");
	psz->AppendHexHiLo(&uiByte, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCounter::GetType(void) { return COUNTER_TYPE; }
CCounterPins* CCounter::GetCounterPins(void) { return (CCounterPins*)&mpPins; }
uint32 CCounter::GetCount(void) const { return muiCount; }
void CCounter::SetCount(uint32 uiCount) { muiCount = uiCount; mbUnset = false; }
bool CCounter::IsTerminal(void) const { return mbTerminal; }
bool CCounter::IsSynchronousLoad(void) const { return mbSynchronousLoad; }
bool CCounter::IsSynchronousReset(void) const { return mbSynchronousReset; }
void CCounter::SetTerminal(bool bTerminal) { mbTerminal = bTerminal; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCounter::GetStateXMLName(void) const { return "CounterState"; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCounter::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("count", (int64)GetCount());
	pcWriter->Attribute("terminal", IsTerminal());
	mcClock.SaveXML(pcWriter, "clock");
	if (mbUnset)
	{
		pcWriter->Attribute("unset", true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCounter::LoadXML(CMarkupTag* pcTag)
{
	int64	iCount;
	bool	bTerminal;

	if (!pcTag->GetInt64Attribute("count", &iCount) || (iCount < 0) || (iCount > 0xffffffffLL) || !pcTag->GetBoolAttribute("terminal", &bTerminal))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a count from 0 to 4294967295 and a true or false terminal.", NULL);
	}
	SetCount((uint32)iCount);
	SetTerminal(bTerminal);
	if (!pcTag->GetBoolAttribute("unset", &mbUnset))
	{
		mbUnset = false;
	}
	return mcClock.LoadSavedXML(pcTag, "clock");
}

