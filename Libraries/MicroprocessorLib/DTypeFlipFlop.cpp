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
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "DTypeFlipFlop.h"


class CTimeline;
class CSubcircuitSimulation;


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CDTypeFlipFlopPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::Class(void)
{
	CIntegratedCircuit::Class();

	U_Bool(mbState);
	U_Bool(mbUnset);
}

//////////////////////////////////////////////////////////////////////////
//
// Low.
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::ResetState(void)
{
	mbState = PowerUpBit();
	mbUnset = IsPowerUpUnknown();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Q is the state and QB its inverse.
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::WriteOutputs(CTimeline* pcTimeline)
{
	CDTypeFlipFlopPins*		pcPins;

	pcPins = GetDTypeFlipFlopPins();
	if (mbUnset)
	{
		pcPins->GetOutputQ()->WriteHalf(pcTimeline);
		pcPins->GetOutputQB()->WriteHalf(pcTimeline);
	}
	else
	{
		pcPins->GetOutputQ()->WriteBool(pcTimeline, mbState);
		pcPins->GetOutputQB()->WriteBool(pcTimeline, !mbState);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::GetChipInputs(CChipInputs* pcInputs)
{
	CDTypeFlipFlopPins*		pcPins;
	SChipInputTake			sTake;

	pcPins = GetDTypeFlipFlopPins();
	pcInputs->AddControl(pcPins->GetClock());
	pcInputs->AddControl(pcPins->GetSet());
	pcInputs->AddControl(pcPins->GetReset());
	sTake.Init(pcPins->GetClock(), true);
	sTake.OnlyWhile(pcPins->GetSet(), true);
	sTake.OnlyWhile(pcPins->GetReset(), true);
	pcInputs->AddTaken(pcPins->GetData(), &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CDTypeFlipFlopPins*	pcPins;
	SChipInputTake		sTake;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetDTypeFlipFlopPins();
	sTake.Init(pcPins->GetClock(), true);
	pcInputs->AddPulse(pcPins->GetClock(), true, psTimes->fClockHigh);
	pcInputs->AddPulse(pcPins->GetClock(), false, psTimes->fClockLow);
	pcInputs->AddPulse(pcPins->GetSet(), false, psTimes->fResetPulse);
	pcInputs->AddPulse(pcPins->GetReset(), false, psTimes->fResetPulse);
	pcInputs->AddTime(pcPins->GetSet(), TV_High, &sTake, psTimes->fRecovery, PART_NO_TIME);
	pcInputs->AddTime(pcPins->GetReset(), TV_High, &sTake, psTimes->fRecovery, PART_NO_TIME);
	sTake.OnlyWhile(pcPins->GetSet(), true);
	sTake.OnlyWhile(pcPins->GetReset(), true);
	pcInputs->AddTime(pcPins->GetData(), TV_Undriven, &sTake, psTimes->fSetup, psTimes->fHold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CDTypeFlipFlopPins*		pcPins;
	bool					bStateChanged;
	bool					bSetLow;
	bool					bResetLow;
	STraceValue				sDataValue;

	pcPins = GetDTypeFlipFlopPins();
	bStateChanged = false;
	bSetLow = pcPins->GetSet()->Read(pcTimeline).IsLow();
	bResetLow = pcPins->GetReset()->Read(pcTimeline).IsLow();
	if (bSetLow && bResetLow)
	{
		//Most likely for LVC.  Could be metastable also.
		bStateChanged = ChangeState(true);
	}
	else if (!bSetLow && !bResetLow)
	{
		if (pcPins->IsClock(pcPort))
		{
			if (pcPort->Read(pcTimeline).IsHigh())
			{
				sDataValue = pcPins->GetData()->Read(pcTimeline);
				if (sDataValue.IsHigh())
				{
					bStateChanged = ChangeState(true);
				}
				else if (sDataValue.IsLow())
				{
					bStateChanged = ChangeState(false);
				}
			}
		}
	}
	else if (bSetLow)
	{
		bStateChanged = ChangeState(true);
	}
	else
	{
		bStateChanged = ChangeState(false);
	}

	if (bStateChanged)
	{
		WriteOutputs(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Sets the state.  Whether the outputs must be written: it changed, or
// wasn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CDTypeFlipFlop::ChangeState(bool bState)
{
	if ((bState != mbState) || mbUnset)
	{
		mbState = bState;
		mbUnset = false;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDTypeFlipFlop::GetType(void) { return D_TYPE_FLIP_FLOP_TYPE; }
CDTypeFlipFlopPins* CDTypeFlipFlop::GetDTypeFlipFlopPins(void) { return (CDTypeFlipFlopPins*)&mpPins; }
bool CDTypeFlipFlop::GetState(void) const { return mbState; }
void CDTypeFlipFlop::SetState(bool bState) { mbState = bState; mbUnset = false; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDTypeFlipFlop::GetStateXMLName(void) const { return "DTypeFlipFlopState"; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDTypeFlipFlop::SaveXML(CXMLWriter* pcWriter)
{
	pcWriter->Attribute("state", GetState());
	if (mbUnset)
	{
		pcWriter->Attribute("unset", true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDTypeFlipFlop::LoadXML(CMarkupTag* pcTag)
{
	bool	bState;

	if (!pcTag->GetBoolAttribute("state", &bState))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a true or false state.", NULL);
	}
	SetState(bState);
	if (!pcTag->GetBoolAttribute("unset", &mbUnset))
	{
		mbUnset = false;
	}
	return true;
}

