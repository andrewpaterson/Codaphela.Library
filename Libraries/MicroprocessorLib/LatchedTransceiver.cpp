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
#include "StateXMLFields.h"
#include "Timeline.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "LatchedTransceiver.h"


class CSubcircuitSimulation;


//Each way's side its data comes from and the other it drives, and its attributes in the saved state.
struct SLatchedTransceiverWay
{
	size			uiFrom;
	size			uiTo;
	const char*		szValueXMLName;
	const char*		szUnsetXMLName;
};


static SLatchedTransceiverWay gasLatchedTransceiverWays[LTW_NumWays] =
{
	{ LTR_A, LTR_B, "valueAB", "unsetAB" },
	{ LTR_B, LTR_A, "valueBA", "unsetBA" },
};


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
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
void CLatchedTransceiver::Class(void)
{
	CIntegratedCircuit::Class();

	U_Data(uint32[LTW_NumWays], mauiValues);
	U_Data(bool[LTW_NumWays], mabUnset);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of a latched transceiver's pins (see
// ELatchedTransceiverRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CLatchedTransceiver::GetRoles(SGroupPinRole* asRoles, size uiBits)
{
	const char*		aszNames[] = { "A", "B", "CEAB", "CEBA", "LEAB", "LEBA", "OEAB", "OEBA" };
	size			i;

	for (i = 0; i < LTR_NumRoles; i++)
	{
		asRoles[i].Init(aszNames[i], (i < LTR_ChipEnable) ? uiBits : 1, (i < LTR_ChipEnable) ? PT_Bidirectional : PT_Input, false);
	}
	return LTR_NumRoles;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::ResetState(void)
{
	size	i;

	for (i = 0; i < LTW_NumWays; i++)
	{
		mauiValues[i] = PowerUpBits(GetGroupPins()->GetBitCount(LTR_A));
		mabUnset[i] = IsPowerUpUnknown();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::WriteOutputs(CTimeline* pcTimeline)
{
	WriteWay(pcTimeline, LTW_AToB);
	WriteWay(pcTimeline, LTW_BToA);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the way's chip enable and its latch or output enable
// (uiEnable) are both low.
//
//////////////////////////////////////////////////////////////////////////
bool CLatchedTransceiver::IsAsserted(CTimeline* pcTimeline, size uiEnable, size uiWay)
{
	return GetGroupPins()->IsLow(pcTimeline, LTR_ChipEnable + uiWay, 0) && GetGroupPins()->IsLow(pcTimeline, uiEnable + uiWay, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What the way's latch holds, on the side it goes to.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::WriteWay(CTimeline* pcTimeline, size uiWay)
{
	CGroupPins*		pcPins;
	size			uiTo;

	pcPins = GetGroupPins();
	uiTo = gasLatchedTransceiverWays[uiWay].uiTo;
	if (!IsAsserted(pcTimeline, LTR_OutputEnable, uiWay))
	{
		pcPins->WriteImpedance(pcTimeline, uiTo, 0);
	}
	else if (mabUnset[uiWay])
	{
		pcPins->WriteHalf(pcTimeline, uiTo, 0);
	}
	else
	{
		pcPins->WriteBits(pcTimeline, uiTo, 0, mauiValues[uiWay]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each bit of the way's side that's high or low, then its outputs if
// what's held changed.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::TakeData(CTimeline* pcTimeline, size uiWay)
{
	uint32	uiValue;

	uiValue = GetGroupPins()->ReadHeldBits(pcTimeline, gasLatchedTransceiverWays[uiWay].uiFrom, 0, mauiValues[uiWay]);
	if ((uiValue != mauiValues[uiWay]) || mabUnset[uiWay])
	{
		mauiValues[uiWay] = uiValue;
		mabUnset[uiWay] = false;
		WriteWay(pcTimeline, uiWay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each way's data is taken as its latch enable rises.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			i;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, LTR_ChipEnable, LTR_NumRoles - 1);
	for (i = 0; i < LTW_NumWays; i++)
	{
		sTake.Init(pcPins->GetPin(LTR_LatchEnable + i, 0), true);
		pcInputs->AddTaken(pcPins, LTR_A + i, 0, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			i;
	size			j;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	for (i = 0; i < LTW_NumWays; i++)
	{
		for (j = 0; j < 2; j++)
		{
			sTake.Init(pcPins->GetPin(((j == 0) ? LTR_LatchEnable : LTR_ChipEnable) + i, 0), true);
			sTake.OnlyWhile(pcPins->GetPin(((j == 0) ? LTR_ChipEnable : LTR_LatchEnable) + i, 0), false);
			pcInputs->AddTimes(pcPins, LTR_A + i, 0, &sTake, psTimes->fSetup, psTimes->fHold);
			pcInputs->AddPulse(&sTake, psTimes->fClockLow);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A way's data or its enables: its latch takes what it's open to, and
// its chip and output enables turn its outputs on and off.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;
	size	uiWay;

	if (!IsPowered(pcTimeline->GetTime()) || !GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit))
	{
		return;
	}

	//The A side is the first way's data and the B side the second's, as the enables are in order.
	uiWay = uiRole % LTW_NumWays;
	if ((uiRole < LTR_OutputEnable) && IsAsserted(pcTimeline, LTR_LatchEnable, uiWay))
	{
		TakeData(pcTimeline, uiWay);
	}
	if ((uiRole == LTR_ChipEnable + uiWay) || (uiRole == LTR_OutputEnable + uiWay))
	{
		WriteWay(pcTimeline, uiWay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLatchedTransceiver::GetType(void) { return LATCHED_TRANSCEIVER_TYPE; }
CGroupPins* CLatchedTransceiver::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
uint32 CLatchedTransceiver::GetValue(ELatchedTransceiverWay eWay) const { return mauiValues[eWay]; }
const char* CLatchedTransceiver::GetStateXMLName(void) const { return "LatchedTransceiverState"; }


//////////////////////////////////////////////////////////////////////////
//
// Each latch's value.
//
//////////////////////////////////////////////////////////////////////////
void CLatchedTransceiver::SaveXML(CXMLWriter* pcWriter)
{
	size	i;

	for (i = 0; i < LTW_NumWays; i++)
	{
		pcWriter->Attribute(gasLatchedTransceiverWays[i].szValueXMLName, (int64)mauiValues[i]);
		if (mabUnset[i])
		{
			pcWriter->Attribute(gasLatchedTransceiverWays[i].szUnsetXMLName, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLatchedTransceiver::LoadXML(CMarkupTag* pcTag)
{
	size	i;
	int64	iValue;

	for (i = 0; i < LTW_NumWays; i++)
	{
		if (!LoadStateInt64(pcTag, gasLatchedTransceiverWays[i].szValueXMLName, 0, 0xFFFFFFFFLL, &iValue))
		{
			return false;
		}
		mauiValues[i] = (uint32)iValue;
		if (!pcTag->GetBoolAttribute(gasLatchedTransceiverWays[i].szUnsetXMLName, &mabUnset[i]))
		{
			mabUnset[i] = false;
		}
	}
	return true;
}

