/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "IRW65C816BackendInternal.h"
#include "IRW65C816Code.h"


//The W65C816 back end's assembly text as its passes read it: the lines decoded (IR816Decode), and what A, X and Y
//are known to hold along straight line code (IR816UpdateHeld).


//A mnemonic and its IR816MF_ bits.
struct SIR816Mnemonic
{
	const char*	szName;
	uint32		uiFlags;
};


//Per EIR816Mnemonic.
static const SIR816Mnemonic gasIR816Mnemonics[] =
{
	{ "adc", IR816MF_ZN_FROM_A | IR816MF_READS_A | IR816MF_A_ALU | IR816MF_SETS_CARRY | IR816MF_READS_CARRY },
	{ "and", IR816MF_LOGIC | IR816MF_ZN_FROM_A | IR816MF_READS_A | IR816MF_A_ALU },
	{ "asl", IR816MF_SHIFT_STEP | IR816MF_SETS_CARRY },
	{ "bcc", IR816MF_BRANCH | IR816MF_BRANCH_C | IR816MF_LEAVES | IR816MF_READS_CARRY },
	{ "bcs", IR816MF_BRANCH | IR816MF_BRANCH_C | IR816MF_LEAVES | IR816MF_READS_CARRY },
	{ "beq", IR816MF_BRANCH | IR816MF_BRANCH_ZN | IR816MF_LEAVES },
	{ "bit", IR816MF_READS_A | IR816MF_A_ALU | IR816MF_LEAVES },
	{ "bmi", IR816MF_BRANCH | IR816MF_BRANCH_ZN | IR816MF_LEAVES },
	{ "bne", IR816MF_BRANCH | IR816MF_BRANCH_ZN | IR816MF_LEAVES },
	{ "bpl", IR816MF_BRANCH | IR816MF_BRANCH_ZN | IR816MF_LEAVES },
	{ "bra", IR816MF_BRANCH | IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "brk", IR816MF_LEAVES | IR816MF_INTERRUPT },
	{ "brl", IR816MF_BRANCH | IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "bvc", IR816MF_BRANCH | IR816MF_LEAVES },
	{ "bvs", IR816MF_BRANCH | IR816MF_LEAVES },
	{ "clc", IR816MF_CARRY | IR816MF_SETS_CARRY },
	{ "cld", 0 },
	{ "cli", 0 },
	{ "clv", 0 },
	{ "cmp", IR816MF_COMPARE | IR816MF_READS_A | IR816MF_A_ALU | IR816MF_SETS_CARRY },
	{ "cop", IR816MF_INTERRUPT },
	{ "cpx", IR816MF_COMPARE | IR816MF_READS_X | IR816MF_SETS_CARRY },
	{ "cpy", IR816MF_COMPARE | IR816MF_Y_ALU | IR816MF_USES_Y | IR816MF_SETS_CARRY },
	{ "dec", IR816MF_SHIFT_STEP },
	{ "dex", IR816MF_STEP_INDEX | IR816MF_READS_X },
	{ "dey", IR816MF_STEP_INDEX | IR816MF_Y_ALU | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "eor", IR816MF_LOGIC | IR816MF_ZN_FROM_A | IR816MF_READS_A | IR816MF_A_ALU },
	{ "inc", IR816MF_SHIFT_STEP },
	{ "inx", IR816MF_STEP_INDEX | IR816MF_READS_X },
	{ "iny", IR816MF_STEP_INDEX | IR816MF_Y_ALU | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "jml", IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "jmp", IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "jsl", IR816MF_LEAVES | IR816MF_CALL | IR816MF_USES_Y },
	{ "jsr", IR816MF_LEAVES | IR816MF_CALL | IR816MF_USES_Y },
	{ "lda", IR816MF_LOADS_A | IR816MF_ZN_FROM_A | IR816MF_A_ALU },
	{ "ldx", IR816MF_LOAD_INDEX | IR816MF_WRITES_X },
	{ "ldy", IR816MF_LOAD_INDEX | IR816MF_Y_ALU | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "lsr", IR816MF_SHIFT_STEP | IR816MF_SETS_CARRY },
	{ "mvn", IR816MF_READS_A | IR816MF_BLOCK_MOVE | IR816MF_READS_X | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "mvp", IR816MF_READS_A | IR816MF_BLOCK_MOVE | IR816MF_READS_X | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "nop", 0 },
	{ "ora", IR816MF_LOGIC | IR816MF_ZN_FROM_A | IR816MF_READS_A | IR816MF_A_ALU },
	{ "pea", IR816MF_PUSH_WORD },
	{ "pei", IR816MF_PUSH_WORD },
	{ "per", 0 },
	{ "pha", IR816MF_READS_A | IR816MF_COPIES_A | IR816MF_PUSH_REGISTER },
	{ "phb", 0 },
	{ "phd", 0 },
	{ "phk", IR816MF_PUSH_WORD },
	{ "php", IR816MF_READS_CARRY },
	{ "phx", IR816MF_READS_X | IR816MF_PUSH_REGISTER },
	{ "phy", IR816MF_USES_Y | IR816MF_PUSH_REGISTER },
	{ "pla", IR816MF_LOADS_A | IR816MF_ZN_FROM_A },
	{ "plb", 0 },
	{ "pld", IR816MF_SETS_D },
	{ "plp", 0 },
	{ "plx", IR816MF_WRITES_X },
	{ "ply", IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "rep", IR816MF_WIDTH },
	{ "rol", IR816MF_SHIFT_STEP | IR816MF_SETS_CARRY | IR816MF_READS_CARRY },
	{ "ror", IR816MF_SHIFT_STEP | IR816MF_SETS_CARRY | IR816MF_READS_CARRY },
	{ "rti", IR816MF_LEAVES },
	{ "rtl", IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "rts", IR816MF_ENDS_FLOW | IR816MF_LEAVES },
	{ "sbc", IR816MF_ZN_FROM_A | IR816MF_READS_A | IR816MF_A_ALU | IR816MF_SETS_CARRY | IR816MF_READS_CARRY },
	{ "sec", IR816MF_CARRY | IR816MF_SETS_CARRY },
	{ "sed", 0 },
	{ "sei", 0 },
	{ "sep", IR816MF_WIDTH },
	{ "sta", IR816MF_STORE | IR816MF_READS_A | IR816MF_A_ALU },
	{ "stp", IR816MF_ENDS_FLOW },
	{ "stx", IR816MF_STORE | IR816MF_READS_X },
	{ "sty", IR816MF_STORE | IR816MF_Y_ALU | IR816MF_USES_Y },
	{ "stz", IR816MF_STORE },
	{ "tax", IR816MF_READS_A | IR816MF_COPIES_A | IR816MF_WRITES_X },
	{ "tay", IR816MF_READS_A | IR816MF_Y_ALU | IR816MF_COPIES_A | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "tcd", IR816MF_READS_A | IR816MF_SETS_D },
	{ "tcs", IR816MF_READS_A },
	{ "tdc", IR816MF_LOADS_A | IR816MF_ZN_FROM_A },
	{ "trb", 0 },
	{ "tsb", 0 },
	{ "tsc", IR816MF_LOADS_A },
	{ "tsx", 0 },
	{ "txa", IR816MF_LOADS_A | IR816MF_ZN_FROM_A | IR816MF_READS_X },
	{ "txs", IR816MF_READS_X },
	{ "txy", IR816MF_READS_X | IR816MF_USES_Y | IR816MF_WRITES_Y },
	{ "tya", IR816MF_LOADS_A | IR816MF_ZN_FROM_A | IR816MF_Y_ALU | IR816MF_USES_Y },
	{ "tyx", IR816MF_WRITES_X | IR816MF_USES_Y },
	{ "wai", 0 },
	{ "wdm", 0 },
	{ "xba", IR816MF_READS_A },
	{ "xce", IR816MF_SETS_CARRY | IR816MF_READS_CARRY },
};


//The conditional branches in pairs: each goes when the other doesn't (IR816InvertedBranch).
static const uint16 gauiIR816InvertedBranches[] = { IR816M_Bcc, IR816M_Bcs, IR816M_Beq, IR816M_Bne, IR816M_Bmi, IR816M_Bpl, IR816M_Bvc, IR816M_Bvs };


//////////////////////////////////////////////////////////////////////////
//
// The IR816MF_ bits of a mnemonic the table doesn't have, as the rules
// took any b, j or rt mnemonic to leave straight line code, and any other
// three letter b one (but brk and bit) to branch to a label.
//
//////////////////////////////////////////////////////////////////////////
uint32 IR816UnknownFlags(const char* szMnemonic)
{
	uint32	uiFlags;

	uiFlags = 0;
	if ((szMnemonic[0] == 'b') || (szMnemonic[0] == 'j') || ((szMnemonic[0] == 'r') && (szMnemonic[1] == 't')))
	{
		uiFlags |= IR816MF_LEAVES;
	}
	if ((szMnemonic[0] == 'b') && (StrLen(szMnemonic) == 3))
	{
		uiFlags |= IR816MF_BRANCH;
	}
	return uiFlags;
}


//Every mnemonic is three lower case letters: as a key, five bits a letter (see IR816MnemonicKey).
#define IR816_MNEMONIC_KEYS		(32 * 32 * 32)


//Each EIR816Mnemonic by its key (IR816M_Unknown for the keys of no mnemonic), made when first needed.
static uint8	gauiIR816MnemonicByKey[IR816_MNEMONIC_KEYS];
static bool		gbIR816MnemonicsIndexed = false;


//////////////////////////////////////////////////////////////////////////
//
// The key of a mnemonic of three lower case letters, or -1.
//
//////////////////////////////////////////////////////////////////////////
static int IR816MnemonicKey(const char* szMnemonic)
{
	int		i;
	int		iKey;

	iKey = 0;
	for (i = 0; i < 3; i++)
	{
		if ((szMnemonic[i] < 'a') || (szMnemonic[i] > 'z'))
		{
			return -1;
		}
		iKey = (iKey << 5) | (szMnemonic[i] - 'a');
	}
	return (szMnemonic[3] == '\0') ? iKey : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes gauiIR816MnemonicByKey, if it isn't made already.  Before units are compiled at the same time (it is
// made when first needed otherwise).
//
//////////////////////////////////////////////////////////////////////////
void CIRW65C816Backend::IndexMnemonics(void)
{
	int		i;

	if (gbIR816MnemonicsIndexed)
	{
		return;
	}
	memset(gauiIR816MnemonicByKey, IR816M_Unknown, sizeof(gauiIR816MnemonicByKey));
	for (i = 0; i < IR816M_Unknown; i++)
	{
		gauiIR816MnemonicByKey[IR816MnemonicKey(gasIR816Mnemonics[i].szName)] = (uint8)i;
	}
	gbIR816MnemonicsIndexed = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The EIR816Mnemonic of szMnemonic, IR816M_Unknown for one it doesn't have.
//
//////////////////////////////////////////////////////////////////////////
static uint16 IR816FindMnemonic(const char* szMnemonic)
{
	int		iKey;

	CIRW65C816Backend::IndexMnemonics();
	iKey = IR816MnemonicKey(szMnemonic);
	return (iKey < 0) ? (uint16)IR816M_Unknown : gauiIR816MnemonicByKey[iKey];
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operand is a direct page word, [D + n] (n decimal): n into
// *piOffset.  [D + X], a pointer's [[D + n]:24 ...] and a symbol aren't.
//
//////////////////////////////////////////////////////////////////////////
static bool IR816IsDirect(const char* szOperand, size uiOperand, int32* piOffset)
{
	if ((uiOperand >= 30) || (strncmp(szOperand, "[D + ", 5) != 0) || (szOperand[5] < '0') || (szOperand[5] > '9') || (szOperand[uiOperand - 1] != ']'))
	{
		return false;
	}
	*piOffset = atoi(&szOperand[5]);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line is an instruction: it starts with two tabs and isn't a
// directive (".width").  Labels start in the first column.
//
//////////////////////////////////////////////////////////////////////////
bool IR816IsInstruction(const char* szLine)
{
	return (szLine[0] == '\t') && (szLine[1] == '\t') && (szLine[2] != '.');
}


//////////////////////////////////////////////////////////////////////////
//
// The instruction at szLine (a line starting with two tabs, ending at a new
// line or the end) decoded: its mnemonic, what is known of it and its
// operand (less a IR816_KEEP_IN_A mark).
//
//////////////////////////////////////////////////////////////////////////
void IR816Decode(const char* szLine, SIRW65C816Line* psLine)
{
	const char*	szEnd;
	size		uiLength;
	size		uiMark;
	int			i;

	szEnd = strchr(szLine, '\n');
	uiLength = szEnd ? (size)(szEnd - szLine) : StrLen(szLine);
	uiMark = StrLen(IR816_KEEP_IN_A);
	psLine->bMarked = (uiLength >= uiMark) && (strncmp(szLine + uiLength - uiMark, IR816_KEEP_IN_A, uiMark) == 0);
	if (psLine->bMarked)
	{
		uiLength -= uiMark;
	}
	for (i = 0; (i < 7) && (2 + (size)i < uiLength) && (szLine[2 + i] != ' '); i++)
	{
		psLine->szMnemonic[i] = szLine[2 + i];
	}
	psLine->szMnemonic[i] = '\0';
	psLine->szOperand = szLine + 2 + i + ((2 + (size)i < uiLength) ? 1 : 0);
	psLine->uiOperand = (size)(szLine + uiLength - psLine->szOperand);
	psLine->uiMnemonic = IR816FindMnemonic(psLine->szMnemonic);
	psLine->uiFlags = (psLine->uiMnemonic != IR816M_Unknown) ? gasIR816Mnemonics[psLine->uiMnemonic].uiFlags : IR816UnknownFlags(psLine->szMnemonic);
	psLine->iOffset = 0;
	psLine->bDirect = IR816IsDirect(psLine->szOperand, psLine->uiOperand, &psLine->iOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the instruction's operand is exactly szOperand (uiOperand long).
//
//////////////////////////////////////////////////////////////////////////
bool IR816OperandIs(SIRW65C816Line* psLine, const char* szOperand, size uiOperand)
{
	return (psLine->uiOperand == uiOperand) && (strncmp(psLine->szOperand, szOperand, uiOperand) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the instruction reads neither A nor the N and Z an lda before it
// set, and leaves A as it is: clc, sec, ldx, ldy, inx, iny, dex, dey, stx,
// sty, stz, pea, pei, phk, phx, phy, cpx, cpy, and shifts and steps of
// memory.  An lda followed only by these and then a load of A is dead.
//
//////////////////////////////////////////////////////////////////////////
bool IR816LeavesA(SIRW65C816Line* psLine)
{
	bool	bMemory;

	if (psLine->uiFlags & (IR816MF_CARRY | IR816MF_LOAD_INDEX | IR816MF_STEP_INDEX | IR816MF_PUSH_WORD))
	{
		return true;
	}
	if ((psLine->uiFlags & (IR816MF_STORE | IR816MF_PUSH_REGISTER | IR816MF_COMPARE)) && !(psLine->uiFlags & IR816MF_READS_A))
	{
		return true;
	}
	bMemory = (psLine->uiOperand > 0) && (psLine->szOperand[0] == '[');
	return bMemory && (psLine->uiFlags & IR816MF_SHIFT_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
// The branch that goes when uiMnemonic's doesn't, or IR816M_Unknown.
//
//////////////////////////////////////////////////////////////////////////
uint16 IR816InvertedBranch(uint16 uiMnemonic)
{
	int	i;

	for (i = 0; i < 8; i++)
	{
		if (gauiIR816InvertedBranches[i] == uiMnemonic)
		{
			return gauiIR816InvertedBranches[i ^ 1];
		}
	}
	return IR816M_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
// The decimal number szDigits (uiLength digits) is.
//
//////////////////////////////////////////////////////////////////////////
uint64 IR816DecimalNumber(const char* szDigits, size uiLength)
{
	uint64	ulliNumber;
	size	ui;

	ulliNumber = 0;
	for (ui = 0; ui < uiLength; ui++)
	{
		ulliNumber = ulliNumber * 10 + (uint64)(szDigits[ui] - '0');
	}
	return ulliNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the instruction's operand has szText in it.
//
//////////////////////////////////////////////////////////////////////////
bool IR816OperandHas(SIRW65C816Line* psLine, const char* szText)
{
	return IR816OperandsHave(psLine->szOperand, psLine->uiOperand, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText (uiLength long, an operand or a line's mentions) has
// szFind in it.
//
//////////////////////////////////////////////////////////////////////////
bool IR816OperandsHave(const char* szText, size uiLength, const char* szFind)
{
	size	uiFind;
	size	ui;

	uiFind = StrLen(szFind);
	for (ui = 0; ui + uiFind <= uiLength; ui++)
	{
		if (strncmp(szText + ui, szFind, uiFind) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An instruction's line, two tabs then "mnemonic operand" (szOperand uiOperand long,
// none when 0), appended to psz.
//
//////////////////////////////////////////////////////////////////////////
void IR816AppendInstruction(CChars* psz, uint16 uiMnemonic, const char* szOperand, size uiOperand)
{
	psz->Append("\t\t");
	psz->Append(gasIR816Mnemonics[uiMnemonic].szName);
	if (uiOperand > 0)
	{
		psz->Append(' ');
		psz->AppendSubString(szOperand, uiOperand);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An instruction's line as the printer writes it (IR816AppendInstruction,
// then the IR816_KEEP_IN_A mark if bMarked), appended to psz.
//
//////////////////////////////////////////////////////////////////////////
void IR816AppendLine(CChars* psz, uint16 uiMnemonic, const char* szOperand, size uiOperand, bool bMarked)
{
	IR816AppendInstruction(psz, uiMnemonic, szOperand, uiOperand);
	if (bMarked)
	{
		psz->Append(IR816_KEEP_IN_A);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line's text (psz, decoded as psLine with its operand at
// uiOperand) is exactly the line the printer writes from its fields.
//
//////////////////////////////////////////////////////////////////////////
bool IR816IsPrinted(CChars* psz, SIRW65C816Line* psLine, size uiOperand)
{
	CChars	sz;
	bool	bPrinted;

	sz.Init(CIRW65C816Backend::GetScratch());
	IR816AppendLine(&sz, psLine->uiMnemonic, psz->Text() + uiOperand, psLine->uiOperand, psLine->bMarked);
	bPrinted = sz.Equals(psz->Text());
	sz.Kill();
	return bPrinted;
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of the instruction uiMnemonic with szOperand (uiOperand long)
// and the IR816_KEEP_IN_A mark or not, as IR816Decode makes them from its
// line.
//
//////////////////////////////////////////////////////////////////////////
void IR816MakeLine(SIRW65C816Line* psLine, uint16 uiMnemonic, const char* szOperand, size uiOperand, bool bMarked)
{
	memset(psLine, 0, sizeof(SIRW65C816Line));
	StrCpySafe(psLine->szMnemonic, gasIR816Mnemonics[uiMnemonic].szName, sizeof(psLine->szMnemonic));
	psLine->uiMnemonic = uiMnemonic;
	psLine->uiFlags = gasIR816Mnemonics[uiMnemonic].uiFlags;
	psLine->szOperand = szOperand;
	psLine->uiOperand = uiOperand;
	psLine->bMarked = bMarked;
	psLine->iOffset = 0;
	psLine->bDirect = IR816IsDirect(szOperand, uiOperand, &psLine->iOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// The number of a local label's name ("L12", uiLength long), else -1.
//
//////////////////////////////////////////////////////////////////////////
int64 IR816LocalLabelNumber(const char* szLabel, size uiLength)
{
	size	ui;

	if ((uiLength < 2) || (szLabel[0] != 'L') || (szLabel[1] < '0') || (szLabel[1] > '9') || ((szLabel[1] == '0') && (uiLength > 2)))
	{
		return -1;
	}
	for (ui = 1; (ui < uiLength) && (szLabel[ui] >= '0') && (szLabel[ui] <= '9'); ui++)
	{
	}
	if ((ui != uiLength) || (ui > 10))
	{
		return -1;
	}
	return atoll(&szLabel[1]);
}


//////////////////////////////////////////////////////////////////////////
//
// A decimal constant operand.  The 0x and 0b constants the backend writes
// for masks and sign flips are not taken as plain constants.
//
//////////////////////////////////////////////////////////////////////////
bool IR816IsDecimal(const char* szOperand)
{
	if ((szOperand[0] < '0') || (szOperand[0] > '9'))
	{
		return false;
	}
	return !((szOperand[0] == '0') && ((szOperand[1] == 'x') || (szOperand[1] == 'b')));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether N or Z may be read after line uiLine before an instruction sets
// them again (stores, register pushes, clc and sec don't; a label or the
// end might lead to a read).
//
//////////////////////////////////////////////////////////////////////////
bool IR816ZNReadAfter(CIRW65C816Code* pcCode, size uiLine)
{
	SIRW65C816Line	sLine;
	size		ui;

	for (ui = uiLine + 1; ui < pcCode->NumLines(); ui++)
	{
		if (!pcCode->Instruction(ui, &sLine))
		{
			return true;
		}
		if (sLine.uiFlags & IR816MF_BRANCH_ZN)
		{
			return true;
		}
		if (!(sLine.uiFlags & (IR816MF_STORE | IR816MF_PUSH_REGISTER | IR816MF_CARRY)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing known of what registers iFirst to iLast (0 A, 1 X, 2 Y) hold.
//
//////////////////////////////////////////////////////////////////////////
void IR816ForgetHeld(SIRHeld* psHeld, int iFirst, int iLast)
{
	int	i;
	int	j;

	for (i = iFirst; i <= iLast; i++)
	{
		for (j = 0; j < IR816_HELD; j++)
		{
			psHeld->aaiValues[i][j] = IR_HELD_NONE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What registers hold of a direct page word a 16 bit write at [D + iOffset]
// may change (any word overlapping it), or, for an iOffset of -1 (a write
// through a pointer or an index, which may reach the frame), of any word.
//
//////////////////////////////////////////////////////////////////////////
static void IR816ForgetWritten(SIRHeld* psHeld, int32 iOffset, CIR816HeldValues* pcValues)
{
	int		i;
	int		j;
	int32	iHeld;

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < IR816_HELD; j++)
		{
			if (psHeld->aaiValues[i][j] == IR_HELD_NONE)
			{
				continue;
			}
			iHeld = pcValues->Offset(psHeld->aaiValues[i][j]);
			if ((iHeld >= 0) && ((iOffset < 0) || ((iHeld >= iOffset - 1) && (iHeld <= iOffset + 1))))
			{
				psHeld->aaiValues[i][j] = IR_HELD_NONE;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the instruction's operand is one a register's contents are known
// as: a direct page word or a constant.
//
//////////////////////////////////////////////////////////////////////////
static bool IR816IsHeldOperand(SIRW65C816Line* psLine)
{
	size	ui;

	if (psLine->bDirect)
	{
		return true;
	}
	if ((psLine->uiOperand == 0) || (psLine->uiOperand >= IR816_HELD_CONSTANT) || (psLine->szOperand[0] < '0') || (psLine->szOperand[0] > '9'))
	{
		return false;
	}
	for (ui = 0; ui < psLine->uiOperand; ui++)
	{
		if (psLine->szOperand[ui] == ' ')
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether register iRegister holds the instruction's operand.
//
//////////////////////////////////////////////////////////////////////////
bool IR816Holds(SIRHeld* psHeld, int iRegister, SIRW65C816Line* psLine, CIR816HeldValues* pcValues)
{
	int		j;
	int32	iValue;

	iValue = pcValues->Find(psLine);
	if (iValue == IR_HELD_NONE)
	{
		return false;
	}
	for (j = 0; j < IR816_HELD; j++)
	{
		if (psHeld->aaiValues[iRegister][j] == iValue)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Register iRegister holds the instruction's operand: only it after a load
// (bAlso false), as well as what it held after a store (bAlso).  Nothing
// is known after a load of anything but a direct page word or a constant.
//
//////////////////////////////////////////////////////////////////////////
static void IR816Hold(SIRHeld* psHeld, int iRegister, SIRW65C816Line* psLine, bool bAlso, CIR816HeldValues* pcValues)
{
	if (!bAlso)
	{
		IR816ForgetHeld(psHeld, iRegister, iRegister);
	}
	if (!IR816IsHeldOperand(psLine) || IR816Holds(psHeld, iRegister, psLine, pcValues))
	{
		return;
	}
	//The operand first, what it held second (the oldest is forgotten).
	psHeld->aaiValues[iRegister][1] = psHeld->aaiValues[iRegister][0];
	psHeld->aaiValues[iRegister][0] = pcValues->Add(psLine);
}


//////////////////////////////////////////////////////////////////////////
//
// Register iTo holds what register iFrom holds (a transfer).
//
//////////////////////////////////////////////////////////////////////////
static void IR816CopyHeld(SIRHeld* psHeld, int iTo, int iFrom)
{
	int	j;

	for (j = 0; j < IR816_HELD; j++)
	{
		psHeld->aaiValues[iTo][j] = psHeld->aaiValues[iFrom][j];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What A, X and Y hold after the instruction (PeepholeRegisters).
//
//////////////////////////////////////////////////////////////////////////
void IR816UpdateHeld(SIRHeld* psHeld, SIRW65C816Line* psLine, CIR816HeldValues* pcValues)
{
	bool	bOfA;

	switch (psLine->uiMnemonic)
	{
	case IR816M_Lda:	IR816Hold(psHeld, 0, psLine, false, pcValues);	return;
	case IR816M_Ldx:	IR816Hold(psHeld, 1, psLine, false, pcValues);	return;
	case IR816M_Ldy:	IR816Hold(psHeld, 2, psLine, false, pcValues);	return;
	case IR816M_Sta:
	case IR816M_Stx:
	case IR816M_Sty:
	case IR816M_Stz:
		IR816ForgetWritten(psHeld, psLine->bDirect ? psLine->iOffset : -1, pcValues);
		if (psLine->bDirect && (psLine->uiMnemonic != IR816M_Stz))
		{
			IR816Hold(psHeld, (psLine->uiMnemonic == IR816M_Sta) ? 0 : (psLine->uiMnemonic == IR816M_Stx) ? 1 : 2, psLine, true, pcValues);
		}
		return;
	case IR816M_Tax:	IR816CopyHeld(psHeld, 1, 0);	return;
	case IR816M_Tay:	IR816CopyHeld(psHeld, 2, 0);	return;
	case IR816M_Txa:	IR816CopyHeld(psHeld, 0, 1);	return;
	case IR816M_Tya:	IR816CopyHeld(psHeld, 0, 2);	return;
	case IR816M_Txy:	IR816CopyHeld(psHeld, 2, 1);	return;
	case IR816M_Tyx:	IR816CopyHeld(psHeld, 1, 2);	return;
	case IR816M_Inc:
	case IR816M_Dec:
	case IR816M_Asl:
	case IR816M_Lsr:
	case IR816M_Rol:
	case IR816M_Ror:
	case IR816M_Tsb:
	case IR816M_Trb:
		bOfA = (psLine->uiOperand == 0) || ((psLine->uiOperand == 1) && (psLine->szOperand[0] == 'A'));
		if (bOfA)
		{
			IR816ForgetHeld(psHeld, 0, 0);
		}
		else
		{
			IR816ForgetWritten(psHeld, psLine->bDirect ? psLine->iOffset : -1, pcValues);
		}
		return;
	case IR816M_Inx:
	case IR816M_Dex:
	case IR816M_Plx:
	case IR816M_Tsx:
		IR816ForgetHeld(psHeld, 1, 1);
		return;
	case IR816M_Iny:
	case IR816M_Dey:
	case IR816M_Ply:
		IR816ForgetHeld(psHeld, 2, 2);
		return;
	case IR816M_Bcc:
	case IR816M_Bcs:
	case IR816M_Beq:
	case IR816M_Bmi:
	case IR816M_Bne:
	case IR816M_Bpl:
	case IR816M_Bvc:
	case IR816M_Bvs:
	case IR816M_Cmp:
	case IR816M_Cpx:
	case IR816M_Cpy:
	case IR816M_Bit:
	case IR816M_Clc:
	case IR816M_Sec:
	case IR816M_Clv:
	case IR816M_Nop:
	case IR816M_Pha:
	case IR816M_Phx:
	case IR816M_Phy:
	case IR816M_Php:
	case IR816M_Phb:
	case IR816M_Phd:
	case IR816M_Phk:
	case IR816M_Pea:
	case IR816M_Pei:
	case IR816M_Per:
		return;
	case IR816M_Adc:
	case IR816M_Sbc:
	case IR816M_And:
	case IR816M_Ora:
	case IR816M_Eor:
	case IR816M_Pla:
	case IR816M_Xba:
	case IR816M_Tsc:
	case IR816M_Tdc:
		IR816ForgetHeld(psHeld, 0, 0);
		return;
	default:
		//Calls, jumps, returns, width and mode changes, moves and D or the stack changing: nothing is known after.
		IR816ForgetHeld(psHeld, 0, 2);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIR816HeldValues::Init(CMallocator* pcMalloc)
{
	mmNumbers.Init(pcMalloc);
	maiOffsets.Init(pcMalloc);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIR816HeldValues::Kill(void)
{
	maiOffsets.Kill();
	mmNumbers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The instruction's operand's number, given it the first time.
//
//////////////////////////////////////////////////////////////////////////
int32 CIR816HeldValues::Add(SIRW65C816Line* psLine)
{
	int32*	piNumber;
	bool	bAdded;

	piNumber = mmNumbers.FindOrAdd(psLine->szOperand, psLine->uiOperand, &bAdded);
	if (bAdded)
	{
		*piNumber = (int32)maiOffsets.NumElements();
		maiOffsets.Add()[0] = psLine->bDirect ? psLine->iOffset : -1;
	}
	return *piNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// The instruction's operand's number, IR_HELD_NONE if no register has
// held it.
//
//////////////////////////////////////////////////////////////////////////
int32 CIR816HeldValues::Find(SIRW65C816Line* psLine)
{
	int32*	piNumber;

	piNumber = mmNumbers.Get(psLine->szOperand, psLine->uiOperand);
	return piNumber ? *piNumber : IR_HELD_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A held operand's direct page offset, -1 for a constant.
//
//////////////////////////////////////////////////////////////////////////
int32 CIR816HeldValues::Offset(int32 iValue)
{
	return *maiOffsets.Get((size)iValue);
}
