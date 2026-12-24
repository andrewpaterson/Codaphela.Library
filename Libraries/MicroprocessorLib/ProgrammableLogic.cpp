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
#include "LongTime.h"
#include "Timeline.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "JedecFile.h"
#include "ProgrammableLogic.h"


//Where the fuses that aren't a term's are.
#define PROGRAMMABLE_LOGIC_LITERALS			32
#define PROGRAMMABLE_LOGIC_HIGH_FUSES		2048
#define PROGRAMMABLE_LOGIC_FREE_FUSES		2120
#define PROGRAMMABLE_LOGIC_TERM_FUSES		2128
#define PROGRAMMABLE_LOGIC_SYNCHRONOUS		2192
#define PROGRAMMABLE_LOGIC_SELECT			2193

#define PROGRAMMABLE_LOGIC_CELL_MASK		0xff
#define PROGRAMMABLE_LOGIC_CLOCK			0  //IN0,
#define PROGRAMMABLE_LOGIC_ENABLE			9  //and IN9.

//An ATF16V8BQL-15's times in nanoseconds, its datasheet's most.
#define PROGRAMMABLE_LOGIC_DELAY			15.0
#define PROGRAMMABLE_LOGIC_CLOCK_DELAY		10.0
#define PROGRAMMABLE_LOGIC_SETUP			12.0
#define PROGRAMMABLE_LOGIC_CLOCK_PULSE		8.0


//What each odd pair of literals is in each mode: the bit of the inputs, or that of the cells' pins + PROGRAMMABLE_LOGIC_PIN.
//The even pairs are always IN1 to IN8.
#define PROGRAMMABLE_LOGIC_PIN				16
static const uint8 gaauiProgrammableLogicLiterals[3][PROGRAMMABLE_LOGIC_CELLS] =
{
	{ 0, 23, 22, 21, 18, 17, 16, 9 },
	{ 0, 22, 21, 20, 19, 18, 17, 9 },
	{ 23, 22, 21, 20, 19, 18, 17, 16 },
};


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	mbProgrammed = false;
	meMode = PLM_Simple;
	memset(mauiTerms, 0, sizeof(mauiTerms));
	muiUsedTerms = 0;
	muiHighCells = 0;
	muiFreeCells = 0;
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CProgrammableLogic::Class(void)
{
	CIntegratedCircuit::Class();

	U_Bool(mbProgrammed);
	U_Enum(meMode);
	U_Data(uint32[PROGRAMMABLE_LOGIC_CELLS * PROGRAMMABLE_LOGIC_TERMS], mauiTerms);
	U_UInt64(muiUsedTerms);
	U_UInt8(muiHighCells);
	U_UInt8(muiFreeCells);
	U_Unknown(SKnownBits, msRegisters);
	U_Unknown(SKnownBits, msOutputs);
	U_UInt32(muiDriven);
	U_Unknown(CClockEdge, mcClock);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see EProgrammableLogicRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CProgrammableLogic::GetRoles(SGroupPinRole* asRoles)
{
	asRoles[PLR_Input].Init("IN", 10, PT_Input, false);
	asRoles[PLR_Cell].Init("IO", PROGRAMMABLE_LOGIC_CELLS, PT_Bidirectional, false);
	return PLR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
// A fuse that is 0 is a literal its term is a product of, or a term that is
// never high.  False, and no change, if they aren't a 16V8's fuses.
//
//////////////////////////////////////////////////////////////////////////
bool CProgrammableLogic::SetProgram(CJedecFile* pcProgram)
{
	size	i;
	size	j;
	bool	bSynchronous;
	bool	bSelect;

	if (pcProgram->NumFuses() != PROGRAMMABLE_LOGIC_FUSES)
	{
		return gcLogger.Error2(__METHOD__, " The JEDEC file isn't a 16V8's: it hasn't 2194 fuses.", NULL);
	}
	bSynchronous = !pcProgram->GetFuse(PROGRAMMABLE_LOGIC_SYNCHRONOUS);
	bSelect = pcProgram->GetFuse(PROGRAMMABLE_LOGIC_SELECT);
	if (bSynchronous && !bSelect)
	{
		return gcLogger.Error2(__METHOD__, " A 16V8's JEDEC file has none of its modes.", NULL);
	}

	meMode = bSynchronous ? PLM_Registered : (bSelect ? PLM_Complex : PLM_Simple);
	muiUsedTerms = 0;
	for (i = 0; i < PROGRAMMABLE_LOGIC_CELLS * PROGRAMMABLE_LOGIC_TERMS; i++)
	{
		mauiTerms[i] = 0;
		for (j = 0; j < PROGRAMMABLE_LOGIC_LITERALS; j++)
		{
			mauiTerms[i] |= pcProgram->GetFuse(i * PROGRAMMABLE_LOGIC_LITERALS + j) ? 0 : (1u << j);
		}
		muiUsedTerms |= pcProgram->GetFuse(PROGRAMMABLE_LOGIC_TERM_FUSES + i) ? (1ULL << i) : 0;
	}
	muiHighCells = 0;
	muiFreeCells = 0;
	for (i = 0; i < PROGRAMMABLE_LOGIC_CELLS; i++)
	{
		muiHighCells |= pcProgram->GetFuse(PROGRAMMABLE_LOGIC_HIGH_FUSES + i) ? (1 << i) : 0;
		muiFreeCells |= pcProgram->GetFuse(PROGRAMMABLE_LOGIC_FREE_FUSES + i) ? (1 << i) : 0;
	}
	mbProgrammed = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ResetState(void)
{
	msRegisters.Init();
	msOutputs.Init();
	muiDriven = 0;
	mcClock.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CProgrammableLogic::IsRegistered(size uiCell) const { return (meMode == PLM_Registered) && (((muiFreeCells >> uiCell) & 1) == 0); }
bool CProgrammableLogic::HasEnableTerm(size uiCell) const { return (meMode == PLM_Complex) || ((meMode == PLM_Registered) && !IsRegistered(uiCell)); }


//////////////////////////////////////////////////////////////////////////
//
// Each input, and a cell's register's output or its pin, and after each its
// opposite.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ReadLiterals(CTimeline* pcTimeline, SKnownBits* psLiterals)
{
	SKnownBits	sInputs;
	SKnownBits	sCells;
	SKnownBits	sSources;
	size		uiCell;
	size		uiSource;
	size		i;

	sInputs.Init(0, GetGroupPins()->GetBitMask(PLR_Input));
	GetGroupPins()->ReadKnownBits(pcTimeline, PLR_Input, 0, &sInputs);
	sCells.Init(0, PROGRAMMABLE_LOGIC_CELL_MASK);
	GetGroupPins()->ReadKnownBits(pcTimeline, PLR_Cell, 0, &sCells);
	for (uiCell = 0; uiCell < PROGRAMMABLE_LOGIC_CELLS; uiCell++)
	{
		if (IsRegistered(uiCell))
		{
			i = PROGRAMMABLE_LOGIC_CELLS - 1 - uiCell;
			sCells.uiValue = (sCells.uiValue & ~(1 << i)) | (~msRegisters.uiValue & (1 << i));
			sCells.uiUnknown &= ~(1 << i);
		}
	}
	sSources.Init(sInputs.uiValue | (sCells.uiValue << PROGRAMMABLE_LOGIC_PIN), sInputs.uiUnknown | (sCells.uiUnknown << PROGRAMMABLE_LOGIC_PIN));

	psLiterals->Init();
	for (i = 0; i < PROGRAMMABLE_LOGIC_LITERALS / 2; i++)
	{
		uiSource = ((i & 1) == 0) ? i / 2 + 1 : gaauiProgrammableLogicLiterals[meMode][i / 2];
		if (((sSources.uiUnknown >> uiSource) & 1) != 0)
		{
			psLiterals->uiUnknown |= 3u << (i * 2);
		}
		else
		{
			psLiterals->uiValue |= (((sSources.uiValue >> uiSource) & 1) != 0) ? (1u << (i * 2)) : (2u << (i * 2));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Low if any of its literals is, and otherwise not known if any of them isn't.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ReadTerm(size uiTerm, const SKnownBits* psLiterals, SKnownBits* psBit) const
{
	uint32	uiLiterals;
	bool	bLow;

	uiLiterals = mauiTerms[uiTerm];
	bLow = (((muiUsedTerms >> uiTerm) & 1) == 0) || ((uiLiterals & ~(psLiterals->uiValue | psLiterals->uiUnknown)) != 0);
	if (bLow)
	{
		psBit->Init();
	}
	else if ((uiLiterals & psLiterals->uiUnknown) != 0)
	{
		psBit->Init(0, 1);
	}
	else
	{
		psBit->Init(1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The or of its terms, inverted unless its fuse says not.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ReadCell(size uiCell, const SKnownBits* psLiterals, SKnownBits* psBit) const
{
	SKnownBits	sTerm;
	size		i;

	psBit->Init();
	for (i = HasEnableTerm(uiCell) ? 1 : 0; (i < PROGRAMMABLE_LOGIC_TERMS) && (psBit->uiValue == 0); i++)
	{
		ReadTerm(uiCell * PROGRAMMABLE_LOGIC_TERMS + i, psLiterals, &sTerm);
		psBit->Init(sTerm.uiValue, (sTerm.uiValue != 0) ? 0 : (psBit->uiUnknown | sTerm.uiUnknown));
	}
	if ((((muiHighCells >> uiCell) & 1) == 0) && (psBit->uiUnknown == 0))
	{
		psBit->uiValue ^= 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ReadEnable(CTimeline* pcTimeline, size uiCell, const SKnownBits* psLiterals, SKnownBits* psBit)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	if (HasEnableTerm(uiCell))
	{
		ReadTerm(uiCell * PROGRAMMABLE_LOGIC_TERMS, psLiterals, psBit);
	}
	else if (meMode == PLM_Simple)
	{
		psBit->Init((((muiFreeCells >> uiCell) & 1) == 0) ? 1 : 0);
	}
	else if (pcPins->IsLow(pcTimeline, PLR_Input, 0, PROGRAMMABLE_LOGIC_ENABLE))
	{
		psBit->Init(1);
	}
	else
	{
		psBit->Init(0, pcPins->IsHigh(pcTimeline, PLR_Input, 0, PROGRAMMABLE_LOGIC_ENABLE) ? 0 : 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each register holds the opposite of what its pin becomes.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::Clock(CTimeline* pcTimeline)
{
	SKnownBits	sLiterals;
	SKnownBits	sRegisters;
	SKnownBits	sBit;
	size		uiCell;
	size		uiBit;

	ReadLiterals(pcTimeline, &sLiterals);
	sRegisters.Init();
	for (uiCell = 0; uiCell < PROGRAMMABLE_LOGIC_CELLS; uiCell++)
	{
		if (IsRegistered(uiCell))
		{
			uiBit = PROGRAMMABLE_LOGIC_CELLS - 1 - uiCell;
			ReadCell(uiCell, &sLiterals, &sBit);
			sRegisters.uiUnknown |= sBit.uiUnknown << uiBit;
			sRegisters.uiValue |= ((sBit.uiValue | sBit.uiUnknown) ^ 1) << uiBit;
		}
	}
	msRegisters = sRegisters;
}


//////////////////////////////////////////////////////////////////////////
//
// What each pin is driven to, and which are.  One whose enable isn't known is,
// to what isn't known.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::ReadOutputs(CTimeline* pcTimeline, SKnownBits* psOutputs, uint32* puiDriven)
{
	SKnownBits	sLiterals;
	SKnownBits	sBit;
	SKnownBits	sEnable;
	size		uiCell;
	size		uiBit;

	psOutputs->Init();
	*puiDriven = 0;
	if (!mbProgrammed)
	{
		return;
	}
	ReadLiterals(pcTimeline, &sLiterals);
	for (uiCell = 0; uiCell < PROGRAMMABLE_LOGIC_CELLS; uiCell++)
	{
		uiBit = PROGRAMMABLE_LOGIC_CELLS - 1 - uiCell;
		ReadEnable(pcTimeline, uiCell, &sLiterals, &sEnable);
		if ((sEnable.uiValue | sEnable.uiUnknown) == 0)
		{
			continue;
		}
		*puiDriven |= 1 << uiBit;
		if (IsRegistered(uiCell))
		{
			sBit.uiUnknown = (msRegisters.uiUnknown >> uiBit) & 1;
			sBit.uiValue = ((msRegisters.uiValue >> uiBit) & 1) ^ 1;
		}
		else
		{
			ReadCell(uiCell, &sLiterals, &sBit);
		}
		sBit.uiUnknown |= sEnable.uiUnknown;
		psOutputs->uiUnknown |= sBit.uiUnknown << uiBit;
		psOutputs->uiValue |= (sBit.uiValue & ~sBit.uiUnknown) << uiBit;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::Drive(CTimeline* pcTimeline, uint32 uiWhich, float64 fDelay)
{
	size			i;
	CLogicPort*		pcPin;

	for (i = 0; i < PROGRAMMABLE_LOGIC_CELLS; i++)
	{
		if (((uiWhich >> i) & 1) == 0)
		{
			continue;
		}
		pcPin = GetGroupPins()->GetPin(PLR_Cell, 0, i);
		pcPin->SetOutputDelay(NanosecondsToTime(fDelay));
		if (((muiDriven >> i) & 1) == 0)
		{
			pcPin->WriteImpedance(pcTimeline);
		}
		else if (((msOutputs.uiUnknown >> i) & 1) != 0)
		{
			pcPin->WriteUnknown(pcTimeline);
		}
		else
		{
			pcPin->WriteBool(pcTimeline, ((msOutputs.uiValue >> i) & 1) != 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::WriteOutputs(CTimeline* pcTimeline)
{
	ReadOutputs(pcTimeline, &msOutputs, &muiDriven);
	Drive(pcTimeline, muiDriven, PROGRAMMABLE_LOGIC_DELAY);
}


//////////////////////////////////////////////////////////////////////////
//
// Only the pins that change are written.  What a clock changes is out sooner.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::Update(CTimeline* pcTimeline, bool bClocked)
{
	SKnownBits	sOutputs;
	uint32		uiDriven;
	uint32		uiChanged;
	uint32		uiClocked;
	size		uiCell;

	ReadOutputs(pcTimeline, &sOutputs, &uiDriven);
	uiChanged = (uiDriven ^ muiDriven) | sOutputs.GetChanges(&msOutputs);
	msOutputs = sOutputs;
	muiDriven = uiDriven;
	uiClocked = 0;
	for (uiCell = 0; bClocked && (uiCell < PROGRAMMABLE_LOGIC_CELLS); uiCell++)
	{
		uiClocked |= IsRegistered(uiCell) ? (1 << (PROGRAMMABLE_LOGIC_CELLS - 1 - uiCell)) : 0;
	}
	Drive(pcTimeline, uiChanged & uiClocked, PROGRAMMABLE_LOGIC_CLOCK_DELAY);
	Drive(pcTimeline, uiChanged & ~uiClocked, PROGRAMMABLE_LOGIC_DELAY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	bool	bClocked;

	if (!mbProgrammed)
	{
		return;
	}
	bClocked = false;
	if ((meMode == PLM_Registered) && (pcPort == GetGroupPins()->GetPin(PLR_Input, 0, PROGRAMMABLE_LOGIC_CLOCK)))
	{
		bClocked = mcClock.Rises(pcPort->Read(pcTimeline));
		if (bClocked)
		{
			Clock(pcTimeline);
		}
	}
	Update(pcTimeline, bClocked);
}


//////////////////////////////////////////////////////////////////////////
//
// With registers, its clock and their enable.  Any other input may go through
// to an output.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::GetChipInputs(CChipInputs* pcInputs)
{
	if (meMode == PLM_Registered)
	{
		pcInputs->AddControl(GetGroupPins()->GetPin(PLR_Input, 0, PROGRAMMABLE_LOGIC_CLOCK));
		pcInputs->AddControl(GetGroupPins()->GetPin(PLR_Input, 0, PROGRAMMABLE_LOGIC_ENABLE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	SChipInputTake	sTake;
	size			i;

	if (meMode != PLM_Registered)
	{
		return;
	}
	sTake.Init(GetGroupPins()->GetPin(PLR_Input, 0, PROGRAMMABLE_LOGIC_CLOCK), true);
	pcInputs->AddClock(sTake.pcClock, PROGRAMMABLE_LOGIC_CLOCK_PULSE, PROGRAMMABLE_LOGIC_CLOCK_PULSE);
	for (i = PROGRAMMABLE_LOGIC_CLOCK + 1; i < PROGRAMMABLE_LOGIC_ENABLE; i++)
	{
		pcInputs->AddTime(GetGroupPins()->GetPin(PLR_Input, 0, i), TV_Undriven, &sTake, PROGRAMMABLE_LOGIC_SETUP, 0.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it's programmed with isn't state.
//
//////////////////////////////////////////////////////////////////////////
void CProgrammableLogic::SaveXML(CXMLWriter* pcWriter)
{
	msRegisters.SaveXML(pcWriter, "registers");
	msOutputs.SaveXML(pcWriter, "outputs");
	pcWriter->Attribute("driven", (int64)muiDriven);
	mcClock.SaveXML(pcWriter, "clock");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CProgrammableLogic::LoadXML(CMarkupTag* pcTag)
{
	int64	iDriven;

	if (!msRegisters.LoadXML(pcTag, "registers", PROGRAMMABLE_LOGIC_CELL_MASK) || !msOutputs.LoadXML(pcTag, "outputs", PROGRAMMABLE_LOGIC_CELL_MASK) ||
		!LoadStateInt64(pcTag, "driven", 0, PROGRAMMABLE_LOGIC_CELL_MASK, &iDriven) || !mcClock.LoadXML(pcTag, "clock"))
	{
		return false;
	}
	muiDriven = (uint32)iDriven;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CProgrammableLogic::GetType(void) { return PROGRAMMABLE_LOGIC_TYPE; }
const char* CProgrammableLogic::GetStateXMLName(void) const { return "ProgrammableLogicState"; }
CGroupPins* CProgrammableLogic::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
bool CProgrammableLogic::IsProgrammed(void) const { return mbProgrammed; }
EProgrammableLogicMode CProgrammableLogic::GetMode(void) const { return meMode; }

