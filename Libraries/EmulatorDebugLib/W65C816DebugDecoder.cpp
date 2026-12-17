/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorDebugLib

Codaphela EmulatorDebugLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorDebugLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorDebugLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "MicroprocessorLib/W65C816InstructionCodes.h"
#include "MicroprocessorLib/W65C816InstructionFactory.h"
#include "W65C816DebugRegisters.h"
#include "W65C816DebugDecoder.h"


#define W65C816_DECODER_M_FLAG	0x20
#define W65C816_DECODER_X_FLAG	0x10


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816DebugDecoder::Init(void)
{
	CW65C816InstructionFactory::GetInstance()->Init();
}


void CW65C816DebugDecoder::Kill(void)
{
	CW65C816InstructionFactory::GetInstance()->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Stops where memory ends (an instruction must be all there).
//
//////////////////////////////////////////////////////////////////////////
size CW65C816DebugDecoder::Decode(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest)
{
	uint8				uiP;
	bool				bEmulation;
	uint8				auiBytes[4];
	size				uiAvailable;
	size				uiLength;
	uint32				uiOperand;
	size				i;
	size				j;

	uiP = (uint8)pcTarget->GetRegisterValue(DW65C816R_P);
	bEmulation = pcTarget->GetRegisterValue(DW65C816R_E) != 0;
	for (i = 0; i < uiCount; i++)
	{
		if (bEmulation)
		{
			uiP |= W65C816_DECODER_M_FLAG | W65C816_DECODER_X_FLAG;
		}
		uiAvailable = pcTarget->PeekMemory(uiAddress, auiBytes, sizeof(auiBytes));
		if (uiAvailable == 0)
		{
			break;
		}
		uiLength = GetLength(auiBytes[0], (uiP & W65C816_DECODER_M_FLAG) != 0, (uiP & W65C816_DECODER_X_FLAG) != 0);
		if (uiLength > uiAvailable)
		{
			break;
		}

		uiOperand = 0;
		for (j = 1; j < uiLength; j++)
		{
			uiOperand |= (uint32)auiBytes[j] << (8 * (j - 1));
		}
		StartDebugInstruction(&asDest[i], pcTarget, uiAddress, uiLength);
		SetFlow(&asDest[i], uiOperand);
		SetText(&asDest[i], uiOperand);
		if (auiBytes[0] == REP_Immediate)
		{
			uiP &= ~uiOperand;
		}
		else if (auiBytes[0] == SEP_Immediate)
		{
			uiP |= uiOperand;
		}
		uiAddress += (uint32)uiLength;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The factory's, but for those whose operand isn't where they get their
// data: PER's is an address, and WDM's a byte as BRK's and COP's are.
//
//////////////////////////////////////////////////////////////////////////
EAddressingMode CW65C816DebugDecoder::GetMode(uint8 uiOpcode)
{
	switch (uiOpcode)
	{
	case PER_StackProgramCounterRelativeLong:
		return AM_RelativeLong;
	case WDM_Implied:
		return AM_StackInterruptSoftware;
	default:
		return CW65C816InstructionFactory::GetInstance()->GetInstruction(uiOpcode)->GetCycles()->GetAddressingMode();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The factory's, but for the long jumps, which it has as JMPs.
//
//////////////////////////////////////////////////////////////////////////
const char* CW65C816DebugDecoder::GetName(uint8 uiOpcode)
{
	if ((uiOpcode == JML_AbsoluteLong) || (uiOpcode == JML_AbsoluteIndirectLong))
	{
		return "JML";
	}
	return CW65C816InstructionFactory::GetInstance()->GetInstruction(uiOpcode)->GetName();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CW65C816DebugDecoder::GetLength(uint8 uiOpcode, bool bMemory8, bool bIndex8)
{
	switch (GetMode(uiOpcode))
	{
	case AM_Accumulator:
	case AM_Implied:
	case AM_StackImplied:
	case AM_StopTheClock:
	case AM_WaitForInterrupt:
		return 1;

	case AM_Immediate:
		switch (uiOpcode)
		{
		case REP_Immediate:
		case SEP_Immediate:
			return 2;
		case LDX_Immediate:
		case LDY_Immediate:
		case CPX_Immediate:
		case CPY_Immediate:
			return bIndex8 ? 2 : 3;
		default:
			return bMemory8 ? 2 : 3;
		}

	case AM_AbsoluteLong:
	case AM_AbsoluteLongIndexedWithX:
		return 4;

	case AM_Absolute:
	case AM_AbsoluteIndexedWithX:
	case AM_AbsoluteIndexedWithY:
	case AM_AbsoluteIndirect:
	case AM_AbsoluteIndirectLong:
	case AM_AbsoluteIndexedIndirectWithX:
	case AM_BlockMove:
	case AM_StackImmediate:
	case AM_RelativeLong:
		return 3;

	default:
		return 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it does to the flow and, if the instruction itself says, where it
// goes.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816DebugDecoder::SetFlow(SDebugInstruction* psInstruction, uint32 uiOperand)
{
	uint32	uiBank;
	uint32	uiNext;

	uiBank = psInstruction->uiAddress & 0xFF0000;
	uiNext = psInstruction->uiAddress + psInstruction->uiLength;
	psInstruction->uiHasTarget = true;
	switch (psInstruction->auiBytes[0])
	{
	case BPL_ProgramCounterRelative:
	case BMI_ProgramCounterRelative:
	case BVC_ProgramCounterRelative:
	case BVS_ProgramCounterRelative:
	case BCC_ProgramCounterRelative:
	case BCS_ProgramCounterRelative:
	case BNE_ProgramCounterRelative:
	case BEQ_ProgramCounterRelative:
		psInstruction->uiKind = DI_Branch;
		psInstruction->uiTarget = uiBank | ((uiNext + (uint32)(int32)(int8)uiOperand) & 0xFFFF);
		break;
	case BRA_ProgramCounterRelative:
		psInstruction->uiKind = DI_Jump;
		psInstruction->uiTarget = uiBank | ((uiNext + (uint32)(int32)(int8)uiOperand) & 0xFFFF);
		break;
	case BRL_ProgramCounterRelativeLong:
		psInstruction->uiKind = DI_Jump;
		psInstruction->uiTarget = uiBank | ((uiNext + uiOperand) & 0xFFFF);
		break;
	case JMP_Absolute:
		psInstruction->uiKind = DI_Jump;
		psInstruction->uiTarget = uiBank | uiOperand;
		break;
	case JML_AbsoluteLong:
		psInstruction->uiKind = DI_Jump;
		psInstruction->uiTarget = uiOperand;
		break;
	case JSR_Absolute:
		psInstruction->uiKind = DI_Call;
		psInstruction->uiTarget = uiBank | uiOperand;
		break;
	case JSL_AbsoluteLong:
		psInstruction->uiKind = DI_Call;
		psInstruction->uiTarget = uiOperand;
		break;
	case JMP_AbsoluteIndirect:
	case JMP_AbsoluteIndexedIndirectWithX:
	case JML_AbsoluteIndirectLong:
		psInstruction->uiKind = DI_Jump;
		psInstruction->uiHasTarget = false;
		break;
	case JSR_AbsoluteIndexedIndirectWithX:
	case BRK_Interrupt:
	case COP_Interrupt:
		psInstruction->uiKind = DI_Call;
		psInstruction->uiHasTarget = false;
		break;
	case RTS_StackImplied:
	case RTL_StackImplied:
	case RTI_StackImplied:
		psInstruction->uiKind = DI_Return;
		psInstruction->uiHasTarget = false;
		break;
	default:
		psInstruction->uiHasTarget = false;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many digits an address has says whether it is direct, absolute or
// long.  A branch's is in the instruction's own bank.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816DebugDecoder::SetText(SDebugInstruction* psInstruction, uint32 uiOperand)
{
	const char*	szName;
	char*		szText;
	uint32		uiNext;

	szName = GetName(psInstruction->auiBytes[0]);
	szText = psInstruction->szText;
	uiNext = psInstruction->uiAddress + psInstruction->uiLength;
	switch (GetMode(psInstruction->auiBytes[0]))
	{
	case AM_Accumulator:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s A", szName);
		break;
	case AM_Immediate:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s #$%0*X", szName, 2 * (psInstruction->uiLength - 1), uiOperand);
		break;
	case AM_StackImmediate:
	case AM_Absolute:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%04X", szName, uiOperand);
		break;
	case AM_AbsoluteIndexedWithX:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%04X,X", szName, uiOperand);
		break;
	case AM_AbsoluteIndexedWithY:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%04X,Y", szName, uiOperand);
		break;
	case AM_AbsoluteLong:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%06X", szName, uiOperand);
		break;
	case AM_AbsoluteLongIndexedWithX:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%06X,X", szName, uiOperand);
		break;
	case AM_AbsoluteIndirect:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%04X)", szName, uiOperand);
		break;
	case AM_AbsoluteIndirectLong:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s [$%04X]", szName, uiOperand);
		break;
	case AM_AbsoluteIndexedIndirectWithX:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%04X,X)", szName, uiOperand);
		break;
	case AM_StackInterruptSoftware:
	case AM_Direct:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%02X", szName, uiOperand);
		break;
	case AM_DirectIndexedWithX:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%02X,X", szName, uiOperand);
		break;
	case AM_DirectIndexedWithY:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%02X,Y", szName, uiOperand);
		break;
	case AM_StackDirectIndirect:
	case AM_DirectIndirect:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%02X)", szName, uiOperand);
		break;
	case AM_DirectIndirectLong:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s [$%02X]", szName, uiOperand);
		break;
	case AM_DirectIndexedIndirectWithX:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%02X,X)", szName, uiOperand);
		break;
	case AM_DirectIndirectIndexedWithY:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%02X),Y", szName, uiOperand);
		break;
	case AM_DirectIndirectLongIndexedWithY:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s [$%02X],Y", szName, uiOperand);
		break;
	case AM_StackRelative:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%02X,S", szName, uiOperand);
		break;
	case AM_StackRelativeIndirectIndexedWithY:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s ($%02X,S),Y", szName, uiOperand);
		break;
	case AM_Relative:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%04X", szName, (uiNext + (uint32)(int32)(int8)uiOperand) & 0xFFFF);
		break;
	case AM_RelativeLong:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%04X", szName, (uiNext + uiOperand) & 0xFFFF);
		break;
	case AM_BlockMove:
		//The destination bank is first in memory and last in the source.
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s $%02X,$%02X", szName, uiOperand >> 8, uiOperand & 0xFF);
		break;
	default:
		snprintf(szText, DEBUG_INSTRUCTION_TEXT, "%s", szName);
		break;
	}
}
