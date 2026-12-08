/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ASM_PROFILE_COUNTER_H__
#define __ASM_PROFILE_COUNTER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "AsmProfile.h"


#define ASM_PROFILE_BANKS				256
#define ASM_PROFILE_ADDRESSES			0x1000000
#define ASM_PROFILE_NO_FUNCTION			0xFFFFFFFF
#define ASM_PROFILE_NO_LINE				0xFFFFFFFF
#define ASM_PROFILE_START				1		//An address that starts a call of its function (a function's start, another global label in it).
#define ASM_PROFILE_REGISTER_ENTRY		2		//A function's register argument entry, after its stack argument stub.


//One instruction run, as a counter is given it: its address, the cycles it took, S and the frame register (the
//W65C816's D) before and after it, and what it does to the flow of the program and the frame, as it was before it
//ran (it may be code that changes), as MicroprocessorLib describes it (CFastW65C816::IsCall and the others,
//CFast65C64::IsCallOrJump and IsReturn).  Addresses are the program's: 24 bits of them are profiled.
struct SAsmProfileStep
{
	uint32	uiAddress;
	uint32	uiCycles;
	uint32	uiS;
	uint32	uiSAfter;
	uint16	uiFrame;
	uint16	uiFrameAfter;
	bool	bCall;			//It calls or jumps (to a function's start: a call of it).
	bool	bReturn;
	bool	bSetsFrame;
	bool	bFrameOperand;	//It reads or writes through the frame register.
};


//A function's code: from its start to before its end.
struct SAsmProfileRange
{
	uint32	uiStart;
	uint32	uiEnd;
};


//An address in a function, other than its start, that starts a call of it: ASM_PROFILE_START (another global
//label: an assembly section's other entries) or ASM_PROFILE_REGISTER_ENTRY.
struct SAsmProfileEntry
{
	uint32	uiAddress;
	uint32	uiKind;
};


//Where a line of the line table starts: its code runs to the next line's.  Code of line 0 (none) isn't counted.
struct SAsmProfileLineStart
{
	uint32	uiAddress;
	uint32	uiCounted;
};


//What a counter is told of a program: its functions' code (in address order: a function is its index), the other
//addresses that start a call of one, and where each line of its line table starts (a line is its index).  Made from
//the linker's map and the line table (Assembler65Lib's CAsm65ProfileRecorder), and sent to an emulator to count the program where it
//runs (Write and Read; Move to where it was loaded).  A program among other code it doesn't own (a driver among the
//kernal's, counted in kernel mode) gives its code's range (msCode): only steps in it are counted.
class CAsmProfileProgram
{
public:
	CArrayTemplate<SAsmProfileRange>		masFunctions;
	CArrayTemplate<SAsmProfileEntry>		masEntries;
	CArrayTemplate<SAsmProfileLineStart>	masLines;
	SAsmProfileRange						msCode;			//The only code counted; both 0 for every step.

	void	Init(void);
	void	Kill(void);

	uint32	Find(uint32 uiAddress);
	void	Move(uint32 uiOffset);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
};


//What a run did in a function (by its index): its calls, the instructions with a direct page operand run on its
//frame, the cycles in its calls with everything they called (one made while it was running is in the call it was
//made in) and whether one was made while it was running.
struct SAsmProfileFunctionCounts
{
	uint64	ulliCalls;
	uint64	ulliDirectPage;
	uint64	ulliTotalCycles;
	uint32	uiRecursive;
};


//A run's calls of a function from a line (its call site) and the cycles in them.
struct SAsmProfileCaller
{
	uint32	uiFunction;
	uint32	uiLine;
	int32	iNext;			//The function's next while counting, or -1.
	uint64	ulliCalls;
	uint64	ulliCycles;
};


//A node of a run's call tree (as CAsmProfile's, by function index): node 0 is the root, no function's; a node's
//parent is before it.
struct SAsmProfileNode
{
	uint32	uiFunction;
	int32	iParent;
	int32	iFirstChild;	//While counting, -1 for none.
	int32	iNext;
	int32	iLastFound;
	uint64	ulliCalls;
	uint64	ulliCycles;
	uint64	ulliOwnCycles;
};


//What a counter counted of a run of a program (CAsmProfileProgram), by its functions' and lines' indices: what an
//emulator sends back to be made into a profile (Assembler65Lib's CAsm65ProfileRecorder::AddCounts).
class CAsmProfileCounts
{
public:
	uint64										mulliCycles;
	CArrayTemplate<SAsmProfileFunctionCounts>	masFunctions;
	CArrayTemplate<SAsmLineProfile>				masLines;
	CArrayTemplate<SAsmProfileCaller>			masCallers;
	CArrayTemplate<SAsmProfileNode>				masNodes;

	void	Init(void);
	void	Init(size uiFunctions, size uiLines);
	void	Kill(void);

	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
	bool	Fits(CAsmProfileProgram* pcProgram);
};


//A function being run: S as it was entered (S is below this while it runs), and which function it is.
struct SAsmProfileCall
{
	uint32	uiS;
	uint32	uiFunction;
	uint64	ulliStart;		//The cycles when it was entered.
	uint32	uiCallerLine;	//The line it was called from, or ASM_PROFILE_NO_LINE.
	uint32	uiNode;			//Its node in the call tree.
	bool	bOuter;			//It wasn't already running: its cycles go to its function's and its node's.
};


//Counts a run of a program (CAsmProfileProgram) an instruction at a time (Record) into its counts
//(CAsmProfileCounts), by function and line: whatever runs the program feeds it, a profiled core's own loop or an
//emulator's, each step described from the processor (MicroprocessorLib).  It knows no processor.  End closes the calls
//still running.
//Design page: Docs/compiler/design/assemblerlib.md
class CAsmProfileCounter
{
protected:
	CAsmProfileProgram*					mpcProgram;
	CAsmProfileCounts*					mpcCounts;
	CArrayTemplate<SAsmProfileCall>		masCalls;
	CArrayTemplate<int32>				maiFirstCallers;	//Each function's first call site in the counts' callers, or -1.
	uint32*								mauiDirectPageOwners;
	uint8*								mauiStarts;
	uint32*								mapuiBanks[ASM_PROFILE_BANKS];		//Per address in a bank with lines: its line, or ASM_PROFILE_NO_LINE.
	bool								mbPreviousCall;
	uint32								muiPreviousAddress;
	uint32								muiLastLine;

public:
	void	Init(CAsmProfileProgram* pcProgram, CAsmProfileCounts* pcCounts);
	void	Kill(void);

	void	Record(SAsmProfileStep* psStep);
	void	End(void);

protected:
	uint32	Find(uint32 uiAddress);
	void	EndCall(SAsmProfileCall* psCall);
	void	EndCallTotals(SAsmProfileCall* psCall);
	uint32	TreeChild(uint32 uiParent, uint32 uiFunction);
};


#endif // __ASM_PROFILE_COUNTER_H__

