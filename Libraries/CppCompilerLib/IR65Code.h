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
#ifndef __I_R_65_CODE_H__
#define __I_R_65_CODE_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MapStringInt.h"
#include "IRBranchPasses.h"
#include "IRSourceMarkers.h"


#define IR65_CODE_REGISTERS		4		//A, B, X and Y.
#define IR65_CODE_ALL			0x0F	//A use bit per register.
#define IR65_WIDTH_CONFLICT		0xFF	//Widths that differ between the ways a line is reached.
#define IR65_WIDTH_UNKNOWN		0xFE	//A width a call (to a runtime routine) leaves, until it is set.

//The flags, as P's bits.
#define IR65_FLAG_C				0x01
#define IR65_FLAG_Z				0x02
#define IR65_FLAG_V				0x04
#define IR65_FLAG_N				0x08
#define IR65_FLAGS_ALL			0x0F


//What a line of a function's code is.
enum EIR65CodeKind
{
	IR65CK_Other,		//Blank, or anything that isn't run.
	IR65CK_Label,
	IR65CK_Alu,			//cpy, add, sub, and, or, xor, shl, shr, cmp: op first, second.
	IR65CK_Negate,		//neg first {, second}.
	IR65CK_Push,		//psh registers, memory or a value.
	IR65CK_Pull,		//pul registers or memory.
	IR65CK_Width,		//wth and wtth.
	IR65CK_Extend,		//wthx.
	IR65CK_Multiply,	//mul: A x B -> Y.
	IR65CK_Divide,		//div: Y / A -> Y, remainder in B.
	IR65CK_Call,		//jsr.
	IR65CK_Return,		//ret, stp and jmp (a tail call).
	IR65CK_Branch,		//bras, brac, brasa and braso: may fall through.
	IR65CK_Jump,		//bra.
};


//The 65C64 instructions the back end writes (IR65Backend.cpp), in the order of IR65Code.cpp's table of how each
//decodes.
enum EIR65Mnemonic
{
	IR65M_Cpy,
	IR65M_Cpyx,
	IR65M_Add,
	IR65M_Sub,
	IR65M_And,
	IR65M_Or,
	IR65M_Xor,
	IR65M_Shl,
	IR65M_Shr,
	IR65M_Cmp,
	IR65M_Tst,
	IR65M_Neg,
	IR65M_Psh,
	IR65M_Pul,
	IR65M_Wth,
	IR65M_Wtth,
	IR65M_Wthx,
	IR65M_Mul,
	IR65M_Div,
	IR65M_Jsr,
	IR65M_Ret,
	IR65M_Stp,
	IR65M_Jmp,			//A tail call (CIR65Backend::RunTailCalls): it leaves the function, as ret does.
	IR65M_Bra,
	IR65M_Bras,
	IR65M_Brac,
	IR65M_Brasa,
	IR65M_Braso,
	IR65M_Unknown,		//A label, or a line that isn't an instruction.
};


//The registers a line's widths follow, as indexes.
enum EIR65CodeRegister
{
	IR65CR_A,
	IR65CR_B,
	IR65CR_X,
	IR65CR_Y,
};


#define IR65_REGISTER_BIT(eRegister)	(1 << (eRegister))		//SIR65CodeLine's uiRegisters, and the uses of a line.


//A line of a function's code, decoded.  Registers are EIR65CodeRegister, -1 for none (or S, V, W).
struct SIR65CodeLine
{
	uint8	uiKind;
	uint8	uiMnemonic;		//EIR65Mnemonic.
	int8	iFirst;			//The first operand's register.
	int8	iSecond;		//The second operand's register.
	bool	bFirstRegister;	//The first operand is a register (A, B, X, Y, S, V or W): it sets the operation's width.
	bool	bFirstMemory;	//The first operand is memory (an Alu or pul writing it).
	bool	bReadsFirst;	//An Alu reading its first operand (all but cpy).
	bool	bWritesFirst;	//An Alu writing its first operand (all but cmp).
	bool	bShift;			//shl or shr: the second operand is read at its own width.
	bool	bResultFlags;	//n and z are the value written (cpy, and, or, xor, add, sub, neg).
	uint8	uiRegisters;	//A bit per register: psh and pul lists, and wth and wtth.
	uint8	uiAddresses;	//A bit per register used in a memory operand's address.
	uint8	uiBits;			//wth, wtth and wthx.
	uint8	uiFlagsRead;	//IR65_FLAG_ bits a branch reads.
	uint8	uiFlagsWritten;	//IR65_FLAG_ bits the instruction sets.
	int32	iTarget;		//A branch or jump's label's line.
};


typedef CArrayTemplate<SIR65CodeLine>	CArrayIR65CodeLines;


//The register widths (8, 16, 32 or 64 bits; 0 for not known yet) or live bits (CIR65Code::Bands) of A, B, X and Y.
struct SIR65Widths
{
	uint8	auiRegisters[IR65_CODE_REGISTERS];
};


typedef CArrayTemplate<SIR65Widths>	CArrayIR65Widths;


//A function's 65C64 code as the back end wrote it (from its label on), a line at a time (SetText), for the passes
//over it (CIR65Backend's gasIR65Passes); each pass that needs the lines decoded, with the widths each runs at,
//analyses them first (Analyse).  That fails for code with an instruction it doesn't know, a branch out of the
//function, or a register used at a width that depends on the way the line was reached; the passes leave such code
//as it is.  It is a CIRBranchCode for the branch passes both back ends share.
class CIR65Code : public CIRBranchCode
{
protected:
	CArrayChars				maszLines;		//Per line: an instruction's operands ("[8 + W], A"), any other line's text.
	CArrayTemplate<uint8>	mauiWritten;	//Per line: the instruction's mnemonic (EIR65Mnemonic), IR65M_Unknown for text.
	CArrayTemplate<int32>	maiMarkers;		//Per line: the markers before it (CIRLineMarkers), IR_NO_MARKERS for none.
	CIRLineMarkers*			mpcMarkers;		//The markers the lines are given as they are written (SetMarkers), or NULL.
	CArrayIR65CodeLines		masLines;
	CArrayIR65Widths		masWidths;		//Per line: the widths it starts with.
	CArrayTemplate<uint8>	mauiReached;	//Per line: 1 if it can run.
	bool					mbLoaded;		//The last Load could read the code.
	CArrayTemplate<uint8>	mauiJumpedBack;	//Per line: 1 for a label a branch after it goes to.
	CArrayTemplate<uint8>	mauiRemoved;	//Per line: 1 for a line a pass took out (now IR65CK_Other).
	CArrayChars				maszNewLines;	//The lines a pass is writing the code again as (BeginLines)...
	CArrayTemplate<uint8>	mauiNewWritten;
	CArrayTemplate<int32>	maiNewMarkers;
	size					muiNextKept;	//The next line KeepLine may keep: the lines before it it didn't give theirs...
	int32					miCarried;		//...markers, for the next line kept...
	int32					miFirstAdded;	//...or for the first of the lines added just before it (AddLine), -1 for none.
	bool					mbLastKept;		//...and whether the last of them is the code's last line.
	CHashMapString<int32>	mmLabels;		//Label name to line.
	bool					mbReturnReadsCarry;	//A ret reads c: the caller's thrown (a program built with exceptions).

public:
	void			Init(void);
	void			Kill(void);
	void			SetReturnReadsCarry(bool bReads);

	bool			Load(CChars* pszCode, size uiStart, bool bConflicts);
	void			SetText(CChars* pszCode, size uiStart);
	void			Clear(void);
	void			AppendInstruction(uint8 uiMnemonic, const char* szOperands);
	void			AppendText(const char* szText);
	void			Cut(size uiLines);
	void			WriteLines(CChars* pszOut);
	void			SetMarkers(CIRLineMarkers* pcMarkers);
	bool			Analyse(bool bConflicts);
	bool			IsLoaded(void) const;
	void			Write(CChars* pszOut);
	void			BeginLines(void);
	void			KeepLine(size uiLine);
	void			AddLine(uint8 uiMnemonic, const char* szOperands);
	void			EndLines(void);
	void			Drop(size uiLine);

	size			NumLines(void) override;
	EIRCodeFlow		Flow(size uiLine) override;
	size			Target(size uiLine) override;
	bool			IsEntry(size uiLine) override;
	bool			Retarget(size uiLine, size uiLabel) override;
	bool			Invert(size uiLine, size uiLabel) override;
	SIR65CodeLine*	GetLine(size uiLine);
	CChars*			LineText(size uiLine);
	uint8			WrittenMnemonic(size uiLine);
	void			SetLine(size uiLine, uint8 uiMnemonic, const char* szText);
	void			PrintLine(CChars* pszOut, size uiLine);
	SIR65Widths*	GetWidths(size uiLine);
	bool			IsReached(size uiLine);
	bool			IsJumpedBack(size uiLine);
	bool			FallsThrough(size uiLine);
	void			Effect(size uiLine, SIR65Widths* psWidths, SIR65Widths* psReads, SIR65Widths* psWrites, uint8* puiUses);
	void			ComputeFlagDemand(CArrayTemplate<uint8>* pauiDemand);
	void			Remove(size uiLine) override;
	bool			IsRemoved(size uiLine);
	bool			ReplaceInstruction(size uiLine, uint8 uiMnemonic, const char* szOperands);
	bool			Branch(size uiLine, uint8 uiMnemonic, size uiLabel);
	uint8			Mnemonic(size uiLine);
	const char*		OperandsText(size uiLine, size* puiLength);
	bool			OperandsHave(size uiLine, const char* szFind);
	bool			IsWith(size uiLine, uint8 uiMnemonic, const char* szOperands);
	bool			SameInstruction(size uiLine1, size uiLine2);
	static const char*	MnemonicName(uint8 uiMnemonic);
	void			WriteLine(CChars* pszOut, size uiLine);

	static uint8	Bands(uint8 uiBits);
	static char		RegisterName(int iRegister);
	static int		RegisterIndex(const char* sz, size uiLength);
	static bool		IsOwnMemory(const char* szOperand, size uiLength, bool bHomeV, uint8* puiBase, int32* piOffset);
	static bool		IsCopyExtendAddress(CChars* pszOperand);

protected:
	void			Compact(void);
	int32			JoinMarkers(int32 iFirst, int32 iSecond);
	int32			NewMarkers(void);
	void			AddNewLine(const char* szText, uint8 uiMnemonic, int32 iMarkers);
	bool			Decode(void);
	bool			DecodeLine(size uiLine, SIR65CodeLine* psLine);
	bool			DecodeText(CChars* pszLine, SIR65CodeLine* psLine);
	bool			DecodeInstruction(uint8 uiMnemonic, const char* szOperands, SIR65CodeLine* psLine);
	void			AddTextLine(CArrayChars* paszLines, CArrayTemplate<uint8>* pauiWritten, const char* szLine);
	bool			ComputeWidths(void);
};


#endif // __I_R_65_CODE_H__
