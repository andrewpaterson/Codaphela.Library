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
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "W65C816InstructionFactory.h"
#include "LongTime.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "W65C816Chip.h"


class CTimeline;
class CSubcircuitSimulation;


#define W65C816_MEASURED_MIN_VCC	4.5f
#define W65C816_MEASURED_READ_HOLD	1.0  //Nanoseconds from PHI2 falling.


//Its times in nanoseconds: from PHI2 to its address and control outputs and to its data pins, and from BE.
struct SW65C816ChipTimes
{
	float64	fAddress;
	float64	fData;
	float64	fBusEnable;
};


static const SW65C816ChipTimes gsW65C816MeasuredTimes =		{ 10, 12, 1 };
static const SW65C816ChipTimes gsW65C816DatasheetTimes =	{ 40, 40, 30 };  //At 3.3V.


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins and wires the processor's signals to them.
// The instruction factory is made ready for the chip (see
// CW65C816InstructionFactory) until it's killed.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CW65C816ChipPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);

	CW65C816InstructionFactory::GetInstance()->Init();
	mcSignals.Init(pPins->GetAddress(), pPins->GetData(), pPins->GetPHI2(), pPins->GetRESB(), pPins->GetRWB());
	mcSignals.SetImportantTraces(pPins->GetVPA(), pPins->GetVDA(), pPins->GetVPB());
	mcSignals.SetOtherTraces(pPins->GetMLB(), pPins->GetMX(), pPins->GetBE(), pPins->GetE(), pPins->GetRDY());
	mcSignals.SetInterruptTraces(pPins->GetABORTB(), pPins->GetIRQB(), pPins->GetNMIB());
	mcMPU.Init(&mcSignals);
	miClockEdge = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(CW65C816, mcMPU);
	U_Unknown(CW65C816Pins, mcSignals);
	U_Int64(miClockEdge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::Free(void)
{
	mcMPU.Kill();
	mcSignals.Kill();
	CW65C816InstructionFactory::GetInstance()->Kill();
	CIntegratedCircuit::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// As Logicim's reset, the processor starts out being reset.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::SimulationStarted(CTimeline* pcTimeline)
{
	miClockEdge = 0;
	mcMPU.ResetPulled();
}


//////////////////////////////////////////////////////////////////////////
//
// PHI2 falling as it reads, by an address that pcValid, VPA or VDA, says is one.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::GetReadTake(SChipInputTake* psTake, CLogicPort* pcValid)
{
	psTake->Init(GetChipPins()->GetPHI2(), false);
	psTake->OnlyWhile(GetChipPins()->GetRWB(), true);
	psTake->OnlyWhile(GetChipPins()->GetRDY(), true);
	psTake->OnlyWhile(pcValid, true);
}


//////////////////////////////////////////////////////////////////////////
//
// It reads its data as PHI2 falls, unless RDY makes it wait or the cycle has
// neither a program nor a data address.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::GetChipInputs(CChipInputs* pcInputs)
{
	CW65C816ChipPins*	pcPins;
	SChipInputTake		sTake;
	size				i;

	pcPins = GetChipPins();
	pcInputs->AddControl(pcPins->GetPHI2());
	pcInputs->AddControl(pcPins->GetRESB());
	pcInputs->AddControl(pcPins->GetBE());
	pcInputs->AddControl(pcPins->GetRDY());
	pcInputs->AddControl(pcPins->GetABORTB());
	pcInputs->AddControl(pcPins->GetIRQB());
	pcInputs->AddControl(pcPins->GetNMIB());
	for (i = 0; i < 2; i++)
	{
		GetReadTake(&sTake, (i == 0) ? pcPins->GetVPA() : pcPins->GetVDA());
		pcInputs->AddTaken(pcPins->GetData(), &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only what was measured: its datasheet's times are far too long.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CW65C816ChipPins*	pcPins;
	SChipInputTake		sTake;
	size				i;

	if (GetVCC(GetTimeline()->GetTime()) < W65C816_MEASURED_MIN_VCC)
	{
		return;
	}
	pcPins = GetChipPins();
	for (i = 0; i < 2; i++)
	{
		GetReadTake(&sTake, (i == 0) ? pcPins->GetVPA() : pcPins->GetVDA());
		pcInputs->AddTimes(pcPins->GetData(), &sTake, PART_NO_TIME, W65C816_MEASURED_READ_HOLD);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	if (mcMPU.IsClockEdge(pcTimeline))
	{
		miClockEdge = pcTimeline->GetTime();
		SetOutputDelays(pcTimeline, false);
	}
	else if (pcPort == GetChipPins()->GetBE())
	{
		SetOutputDelays(pcTimeline, true);
	}
	mcMPU.InputTransition(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// From PHI2, or bBusEnable from BE.  What BE turns on just after PHI2 is
// out no sooner than it would have been; what it turns off is off at once.
// How long after PHI2 it lets go of the bank isn't measured: it's taken to be as
// long as to drive it.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::SetOutputDelays(CTimeline* pcTimeline, bool bBusEnable)
{
	const SW65C816ChipTimes*	psTimes;
	int64						iAddress;
	int64						iData;
	int64						iSinceEdge;
	int64						iBusEnable;

	psTimes = (GetVCC(pcTimeline->GetTime()) >= W65C816_MEASURED_MIN_VCC) ? &gsW65C816MeasuredTimes : &gsW65C816DatasheetTimes;
	iAddress = NanosecondsToTime(psTimes->fAddress);
	iData = NanosecondsToTime(psTimes->fData);
	if (bBusEnable)
	{
		iSinceEdge = GetChipPins()->GetBE()->Read(pcTimeline).IsHigh() ? pcTimeline->GetTime() - miClockEdge : MAX_INT64;
		iBusEnable = NanosecondsToTime(psTimes->fBusEnable);
		iAddress = (iAddress - iSinceEdge > iBusEnable) ? iAddress - iSinceEdge : iBusEnable;
		iData = (iData - iSinceEdge > iBusEnable) ? iData - iSinceEdge : iBusEnable;
	}
	GetChipPins()->SetOutputDelays(iAddress, iData);
	GetChipPins()->GetData()->SetLetGoAssumed(!bBusEnable);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CW65C816Chip::GetType(void) { return W65C816_CHIP_TYPE; }
CW65C816* CW65C816Chip::GetMPU(void) { return &mcMPU; }
CW65C816ChipPins* CW65C816Chip::GetChipPins(void) { return (CW65C816ChipPins*)&mpPins; }


//////////////////////////////////////////////////////////////////////////
//
// Every register, flag and latch of the core but its addresses: the one
// definition saving and loading both use.
//
//////////////////////////////////////////////////////////////////////////
static const SStateXMLField gasW65CCoreStateFields[] =
{
	STATE_XML_FIELD(SW65CCoreState, bEmulationFlag, "emulation", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bZeroFlag, "zero", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bNegativeFlag, "negative", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bDecimalFlag, "decimal", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bInterruptDisableFlag, "interruptDisable", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bAccumulatorWidthFlag, "accumulatorWidth", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bIndexWidthFlag, "indexWidth", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bCarryFlag, "carry", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bOverflowFlag, "overflow", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bBreakFlag, "break", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, uiAccumulator, "accumulator", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiXIndex, "xIndex", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiYIndex, "yIndex", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiDataBank, "dataBank", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiDirectPage, "directPage", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiStackPointer, "stackPointer", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, iCycle, "cycle", SXFT_Signed),
	STATE_XML_FIELD(SW65CCoreState, iNextCycle, "nextCycle", SXFT_Signed),
	STATE_XML_FIELD(SW65CCoreState, uiOpcodeIndex, "opcode", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, bStopped, "stopped", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bWaiting, "waiting", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, uiEmulationStatusBits, "emulationStatusBits", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortProcessRegister, "abortProcessRegister", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortAccumulator, "abortAccumulator", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortXIndex, "abortXIndex", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortYIndex, "abortYIndex", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortDataBank, "abortDataBank", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortDirectPage, "abortDirectPage", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiAbortStackPointer, "abortStackPointer", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiData, "data", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiIOData, "ioData", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, uiDirectOffset, "directOffset", SXFT_Unsigned),
	STATE_XML_FIELD(SW65CCoreState, bBusEnable, "busEnable", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bIrq, "irq", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bAbort, "abort", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bNextInstruction, "nextInstruction", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bNmi, "nmi", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bNmiLow, "nmiLow", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bPreviousClockLow, "previousClockLow", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, bPreviousClockHigh, "previousClockHigh", SXFT_Bool),
	STATE_XML_FIELD(SW65CCoreState, uiResetCount, "resetCount", SXFT_Unsigned),
};


//The core's addresses, each saved as its 24 bits: the bank above the offset.
struct SW65CCoreStateAddress
{
	const char*		szName;
	CW65Address		SW65CCoreState::*pcAddress;
};


static const SW65CCoreStateAddress gasW65CCoreStateAddresses[] =
{
	{ "programCounter", &SW65CCoreState::cProgramCounter },
	{ "abortProgramCounter", &SW65CCoreState::cAbortProgramCounter },
	{ "address", &SW65CCoreState::cAddress },
	{ "newProgramCounter", &SW65CCoreState::cNewProgramCounter },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CW65C816Chip::GetStateXMLName(void) const { return "W65C816State"; }


//////////////////////////////////////////////////////////////////////////
//
// Every register, flag and latch of the core as an attribute.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816Chip::SaveXML(CXMLWriter* pcWriter)
{
	SW65CCoreState	sState;
	CW65Address*	pcAddress;
	size			i;

	GetMPU()->GetState(&sState);
	SaveStateXMLFields(pcWriter, gasW65CCoreStateFields, sizeof(gasW65CCoreStateFields) / sizeof(SStateXMLField), &sState);
	for (i = 0; i < sizeof(gasW65CCoreStateAddresses) / sizeof(SW65CCoreStateAddress); i++)
	{
		pcAddress = &(sState.*gasW65CCoreStateAddresses[i].pcAddress);
		pcWriter->Attribute(gasW65CCoreStateAddresses[i].szName, (int64)(((uint32)pcAddress->GetBank() << 16) | pcAddress->GetOffset()));
	}
	pcWriter->Attribute("clockEdge", miClockEdge);
}


//////////////////////////////////////////////////////////////////////////
//
// Every attribute must be there but the last clock edge's time, which one
// saved before the processor had its own times hasn't; nothing is changed
// if one isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CW65C816Chip::LoadXML(CMarkupTag* pcTag)
{
	SW65CCoreState	sState;
	int64			iValue;
	size			i;
	bool			bResult;

	memset(&sState, 0, sizeof(SW65CCoreState));
	bResult = LoadStateXMLFields(pcTag, gasW65CCoreStateFields, sizeof(gasW65CCoreStateFields) / sizeof(SStateXMLField), &sState);
	for (i = 0; i < sizeof(gasW65CCoreStateAddresses) / sizeof(SW65CCoreStateAddress); i++)
	{
		bResult &= LoadStateInt64(pcTag, gasW65CCoreStateAddresses[i].szName, 0, 0xFFFFFF, &iValue);
		(sState.*gasW65CCoreStateAddresses[i].pcAddress).Init((uint8)(iValue >> 16), (uint16)iValue);
	}
	if (!bResult)
	{
		return false;
	}
	if (!pcTag->GetInt64Attribute("clockEdge", &miClockEdge))
	{
		miClockEdge = 0;
	}
	GetMPU()->SetState(&sState);
	return true;
}

