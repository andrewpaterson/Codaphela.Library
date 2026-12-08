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
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "Config.h"
#include "BaseLib/ConstructorCall.h"
#include "Assembler65Lib/AsmW65C816Assembler.h"
#include "Assembler65Lib/Asm65Linker.h"
#include "CPPErrors.h"
#include "CPPCompileOptions.h"
#include "IRInliner.h"
#include "IROptimiser.h"
#include "IRW65C816Backend.h"
#include "IRW65C816Costs.h"
#include "CPPTargetW65C816.h"


//A call costs the W65C816 far more than the 65C64 (about 70 cycles with its frame), so more is inlined (measured
//2026-10-31, TestBaseLib65 and TestStandardLib65: 16/32/24 to 32/64/32 -3.3% and -5.0%, then to these -2.0% and
//-3.5%; 96 calls ran one out of bank 0's stack).
#define CPP816_INLINE_INSTRUCTIONS		64		//The most instructions a function inlined may have...
#define CPP816_INLINE_LOOP_INSTRUCTIONS	128		//...or where the call is in a loop...
#define CPP816_INLINE_HOT_INSTRUCTIONS	192		//...or, with a profile, where the call is hot: more than in a loop, or a profile would add nothing there...
#define CPP816_INLINE_CALLS				64		//...and the most calls inlined into one function at a time.


static CIRW65C816DivisionCosts	gcW65C816DivisionCosts;
#define CPP816_INLINE_SIZE_INSTRUCTIONS	4		//Preferring size: the most instructions a function inlined may have, wherever its call is.


//The W65C816's thunks, which work a word at a time.  A this adjusting thunk (AppendAdjustThunk) has its caller's
//stack: this, the first argument and so pushed last, is above the long return address.  A virtual call thunk
//(AppendVirtualCallThunk) saves D and pushes a word twice, and D then points at the stack: from D, what follows.
//The function's address - 1 is put at CPP65_816_VCALL_TARGET, over the saved D, for rtl to jump to.
#define CPP65_816_WORD_BYTES			2
#define CPP65_816_ADJUST_THIS			4	//From S: this, in the adjusting thunk.
#define CPP65_816_VCALL_VTABLE			1	//The vtable pointer (a low word and a high word).
#define CPP65_816_VCALL_TARGET			4	//The function's address - 1: its low word...
#define CPP65_816_VCALL_CALLER_D		5	//The caller's D.
#define CPP65_816_VCALL_TARGET_BANK		6	//...and its bank.
#define CPP65_816_VCALL_THIS			10	//this, past the caller's D and the long return address.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetConfigurationName(void)
{
	return "W65C816";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetIntBytes(void)
{
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetPointerBytes(void)
{
	return 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCPPTargetW65C816::GetBankSize(void)
{
	return 0x10000;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCPPTargetW65C816::GetStackTop(void)
{
	return 0xEFFF;
}


//////////////////////////////////////////////////////////////////////////
//
// A frame is D + offset, and D is where S was: it is at any byte.
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetFrameAlignment(void)
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The bus is 8 bits wide: a 16 bit access is two cycles at an odd address
// as at an even one, so nothing needs more than a byte's alignment (and a
// local, at D + offset, has no more).
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetObjectAlignmentLimit(void)
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A member of two bytes or more is at an even offset, as #pragma pack(2)
// would put it: a char before it is followed by a byte of padding (the
// pair could be written as 16 bits, without leaving 16 bit memory mode),
// and a class that holds one is a whole number of words.  The user's
// ruling, as the limit above is: W65C816AlignmentPlan.txt.
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetMemberAlignmentLimit(void)
{
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//
// __W65C816__ is the processor, __LIBC65__ the Libc65 headers and devices
// (as the 65C64's), and __W65C816_ASSEMBLY__ leaves out the C++ that a
// unit's XW65C816.asm replaces when those are built (mbAssemblyUnits).
// operator new aligns as Libc65's malloc does (CTrueMallocator).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AddDefines(CConfig* pcConfig, const CCPPCompileOptions* pcOptions)
{
	CCPPTarget::AddDefines(pcConfig, pcOptions);
	pcConfig->AddDefine("__W65C816__=1");
	pcConfig->AddDefine("__LIBC65__=1");
	pcConfig->AddDefine("__STDCPP_DEFAULT_NEW_ALIGNMENT__=8UL");
	pcConfig->AddDefine("__STDC__=1");		//As g++ and clang have it in C++ ([cpp.predefined] p2 leaves it to the implementation).
	if (pcOptions->mbAssemblyUnits)
	{
		pcConfig->AddDefine("__W65C816_ASSEMBLY__=1");
	}
	pcConfig->mbKeepPragmaPack = true;
	pcConfig->mbHostDefines = false;
}


//////////////////////////////////////////////////////////////////////////
//
// bss takes no space in the program's image and the start up clears it.
// (The 65C64's start up and lazy loading don't, so it keeps zeros in data.)
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTargetW65C816::HasZeroedBss(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A 16 bit index is scaled and added in 16 bits, not widened to 32 first.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTargetW65C816::NarrowsSubscripts(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTargetW65C816::HasDecimalMode(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The runtime counts 16 and 32 bits with a byte table read with long,X;
// 64 bits are narrowed to a byte looked up in GetCountTable's.
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetCountRoutine(bool bLeading, int iBytes)
{
	if (iBytes > 4)
	{
		return NULL;
	}
	if (bLeading)
	{
		return (iBytes == 4) ? "R816_Clz32" : "R816_Clz16";
	}
	return (iBytes == 4) ? "R816_Ctz32" : "R816_Ctz16";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetCountTable(bool bLeading)
{
	return bLeading ? "R816_Clz8" : "R816_Ctz8";
}


//////////////////////////////////////////////////////////////////////////
//
// A 16 bit load and store a piece: A holds 16 bits, so a 32 bit piece went
// through a direct page temporary, twice the code (DifferentialFindings.txt
// 3).
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetCopyPieceBytes(void)
{
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The runtime's R816_CopyBytes, not Libc65's memcpy: the W65C816's memcpy
// writes its block moves' banks into its own code, so an interrupt handler
// mustn't call it, and an object may be copied anywhere.
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetCopyRoutine(void)
{
	return "R816_CopyBytes";
}


//////////////////////////////////////////////////////////////////////////
//
// A call costs the W65C816 far more than the 65C64 (about 70 cycles with
// its frame), so small functions are inlined across the project's units.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTargetW65C816::InlinesAcrossUnits(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetAssemblyUnitSuffix(void)
{
	return "W65C816.asm";
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65's runtime (with its own assembly for string and soft float, and
// the HCP65 kernal's system call for the heap).
//
//////////////////////////////////////////////////////////////////////////
const char** CCPPTargetW65C816::GetLibc65Units(void)
{
	static const char*	aszUnits[] = { "string.cpp", "stdlib.cpp", "ctype.cpp", "time.cpp", "math.cpp", "softfloat.cpp", "new.cpp", "exception.cpp", "signal.cpp", "stdio.cpp", "host.cpp", "stringW65C816.asm", "stringW65C816_16.asm", "softfloatW65C816.asm", "stdlibW65C816.asm", "atomicW65C816.asm", NULL };

	return aszUnits;
}


//////////////////////////////////////////////////////////////////////////
//
// The back end's runtime routines (R816_Mul16 ...: multiply, divide, shifts
// and BCD): the common ones, and the multiplies that read MathMult
// (bMathTables) or the ones that don't.
//
//////////////////////////////////////////////////////////////////////////
const char** CCPPTargetW65C816::GetRuntimeUnits(bool bMathTables)
{
	static const char*	aszTables[] = { "IRW65C816Runtime-Common.asm", "IRW65C816Runtime-MathTables.asm", NULL };
	static const char*	aszSafe[] = { "IRW65C816Runtime-Common.asm", "IRW65C816Runtime-MathSafe.asm", NULL };

	return bMathTables ? aszTables : aszSafe;
}


//////////////////////////////////////////////////////////////////////////
//
// Garth Wilson's tables: MathMult for the runtime's multiply and the soft
// float's, MathInvert for the soft float's divide.
//
//////////////////////////////////////////////////////////////////////////
const char** CCPPTargetW65C816::GetMathTableUnits(void)
{
	static const char*	aszUnits[] = { "MathMult.asm", "MathInvert.asm", NULL };

	return aszUnits;
}


//////////////////////////////////////////////////////////////////////////
//
// stp.
//
//////////////////////////////////////////////////////////////////////////
int CCPPTargetW65C816::GetStubOpcode(void)
{
	return 0xDB;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPTargetW65C816::GetRuntimePrefix(void)
{
	return "R816_";
}


//////////////////////////////////////////////////////////////////////////
//
// Calls std::terminate (Libc65's __Terminate) if the exceptions' runtime is
// linked, and goes on at szAfter if it isn't: the reference is weak, so
// asking pulls nothing in.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendCallTerminate(CChars* pszDest, const char* szAfter)
{
	pszDest->Append("\t\t.width (A, X), 16\n");
	pszDest->Append("\t\t.weak ___Terminate\n");
	pszDest->Append("\t\tlda ___Terminate & 0xFFFF\n");
	pszDest->Append("\t\tora ___Terminate >> 16\n");
	pszDest->Append("\t\tbeq ")->Append(szAfter)->AppendNewLine();
	pszDest->Append("\t\tjsl ___Terminate\n");
}


//////////////////////////////////////////////////////////////////////////
//
// The W65C816's start up.  Bank 0 only holds the stack, the direct page, the vectors and their stubs (the user,
// 2026-10-25), so the reset vector goes to a jml stub there and the start up is in bank 1 onwards.  It switches to
// native mode with 16 bit registers, sets S to the target's stack top and D to 0, clears bss, calls the init table's routines
// (each global's R_Initialise, in link order), calls main, runs the exit lists (Libc65's __RunAtExit when stdlib.cpp
// is linked, else R_RunExitLists if a unit wrote it: weak references), the fini table's routines last first, and stops
// with main's result in A.  The lists' heads are its data (AppendExitLists).  The table walks keep a far
// pointer at 0000:0000 (the direct page while D is 0).  _Exit(int) stops with its argument in A (__Exit.a, the
// register entry the compiler's callers use, and __Exit, the stack entry).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendStartUp(CChars* pszDest, bool bExceptions)
{
	pszDest->Append("\t\t.section rodata.ResetVector, at 0xFFFC, keep\n");
	pszDest->Append("\t\t.word ResetStub\n");
	pszDest->Append("\t\t.section text.ResetStub, at 0xFF00, keep\n");
	pszDest->Append("ResetStub:\n");
	pszDest->Append("\t\tjml Start\n");
	pszDest->Append("\t\t.section text, keep\n");
	pszDest->Append("Start:\n");
	pszDest->Append("\t\tclc\n");
	pszDest->Append("\t\txce\n");
	pszDest->Append("\t\trep (m, x)\n");
	pszDest->Append("\t\tlda 0x")->Append(GetStackTop(), 16)->AppendNewLine();
	pszDest->Append("\t\ttcs\n");
	pszDest->Append("\t\tlda 0\n");
	pszDest->Append("\t\ttcd\n");

	//bss (globals with no initialiser) isn't in the program's image.  Up to 64KB is cleared a word at a time (a long
	//address plus X crosses banks; an odd size clears the byte after it too, where nothing is yet), more a byte at a time.
	pszDest->Append("\t\tlda __bss_end & 0xFFFF\n");
	pszDest->Append("\t\tsec\n");
	pszDest->Append("\t\tsbc __bss_start & 0xFFFF\n");
	pszDest->Append("\t\ttay\n");
	pszDest->Append("\t\tlda __bss_end >> 16\n");
	pszDest->Append("\t\tsbc __bss_start >> 16\n");
	pszDest->Append("\t\tbne StartClearLarge\n");
	pszDest->Append("\t\ttya\n");
	pszDest->Append("\t\tinc A\n");
	pszDest->Append("\t\tlsr A\n");
	pszDest->Append("\t\tbeq StartCleared\n");
	pszDest->Append("\t\ttay\n");
	pszDest->Append("\t\tldx 0\n");
	pszDest->Append("\t\tlda 0\n");
	pszDest->Append("StartClearWord:\n");
	pszDest->Append("\t\tsta [__bss_start + X]:24\n");
	pszDest->Append("\t\tinx\n");
	pszDest->Append("\t\tinx\n");
	pszDest->Append("\t\tdey\n");
	pszDest->Append("\t\tbne StartClearWord\n");
	pszDest->Append("\t\tbra StartCleared\n");
	pszDest->Append("StartClearLarge:\n");
	pszDest->Append("\t\tlda __bss_start & 0xFFFF\n");
	pszDest->Append("\t\tsta [D + 0]\n");
	pszDest->Append("\t\tlda __bss_start >> 16\n");
	pszDest->Append("\t\tsta [D + 2]\n");
	pszDest->Append("StartClear:\n");
	pszDest->Append("\t\tlda [D + 0]\n");
	pszDest->Append("\t\tcmp __bss_end & 0xFFFF\n");
	pszDest->Append("\t\tbne StartClearByte\n");
	pszDest->Append("\t\tlda [D + 2]\n");
	pszDest->Append("\t\tcmp __bss_end >> 16\n");
	pszDest->Append("\t\tbeq StartCleared\n");
	pszDest->Append("StartClearByte:\n");
	pszDest->Append("\t\tsep m\n");
	pszDest->Append("\t\tlda 0\n");
	pszDest->Append("\t\tsta [[D + 0]:24]\n");
	pszDest->Append("\t\trep m\n");
	pszDest->Append("\t\tinc [D + 0]\n");
	pszDest->Append("\t\tbne StartClear\n");
	pszDest->Append("\t\tinc [D + 2]\n");
	pszDest->Append("\t\tbra StartClear\n");
	pszDest->Append("StartCleared:\n");
	pszDest->Append("\t\tlda __init_start & 0xFFFF\n");
	pszDest->Append("\t\tsta [D + 0]\n");
	pszDest->Append("\t\tlda __init_start >> 16\n");
	pszDest->Append("\t\tsta [D + 2]\n");
	pszDest->Append("StartInitialise:\n");
	pszDest->Append("\t\tlda [D + 0]\n");
	pszDest->Append("\t\tcmp __init_end & 0xFFFF\n");
	pszDest->Append("\t\tbne StartInitialiseCall\n");
	pszDest->Append("\t\tlda [D + 2]\n");
	pszDest->Append("\t\tcmp __init_end >> 16\n");
	pszDest->Append("\t\tbeq StartMain\n");
	pszDest->Append("StartInitialiseCall:\n");
	pszDest->Append("\t\tjsr StartCallEntry\n");
	pszDest->Append("\t\tclc\n");
	pszDest->Append("\t\tlda [D + 0]\n");
	pszDest->Append("\t\tadc 4\n");
	pszDest->Append("\t\tsta [D + 0]\n");
	pszDest->Append("\t\tlda [D + 2]\n");
	pszDest->Append("\t\tadc 0\n");
	pszDest->Append("\t\tsta [D + 2]\n");
	pszDest->Append("\t\tbra StartInitialise\n");
	pszDest->Append("StartMain:\n");
	pszDest->Append("\t\tjsl _main\n");
	if (bExceptions)
	{
		//main left with an exception nobody caught: std::terminate, which the runtime has when anything can throw (a
		//weak reference, as ___RunAtExit below is); with no runtime linked the program stops here.
		pszDest->Append("\t\tbcc StartReturned\n");
		pszDest->Append("\t\t.weak ___Terminate\n");
		pszDest->Append("\t\tlda ___Terminate & 0xFFFF\n");
		pszDest->Append("\t\tora ___Terminate >> 16\n");
		pszDest->Append("\t\tbeq StartUncaught\n");
		pszDest->Append("\t\tjsl ___Terminate\n");
		pszDest->Append("StartUncaught:\n");
		pszDest->Append("\t\tstp\n");
		pszDest->Append("StartReturned:\n");
	}
	pszDest->Append("\t\tpha\n");
	pszDest->Append("\t\t.weak ___RunAtExit\n");
	pszDest->Append("\t\t.weak R_RunExitLists\n");
	pszDest->Append("\t\tlda ___RunAtExit & 0xFFFF\n");
	pszDest->Append("\t\tora ___RunAtExit >> 16\n");
	pszDest->Append("\t\tbeq StartExitLists\n");
	pszDest->Append("\t\tjsl ___RunAtExit\n");
	pszDest->Append("\t\tbra StartAtExitDone\n");
	pszDest->Append("StartExitLists:\n");
	pszDest->Append("\t\tlda R_RunExitLists & 0xFFFF\n");
	pszDest->Append("\t\tora R_RunExitLists >> 16\n");
	pszDest->Append("\t\tbeq StartAtExitDone\n");
	pszDest->Append("\t\tjsl R_RunExitLists\n");
	pszDest->Append("StartAtExitDone:\n");
	pszDest->Append("\t\tlda __fini_end & 0xFFFF\n");
	pszDest->Append("\t\tsta [D + 0]\n");
	pszDest->Append("\t\tlda __fini_end >> 16\n");
	pszDest->Append("\t\tsta [D + 2]\n");
	pszDest->Append("StartFinalise:\n");
	pszDest->Append("\t\tlda [D + 0]\n");
	pszDest->Append("\t\tcmp __fini_start & 0xFFFF\n");
	pszDest->Append("\t\tbne StartFinaliseCall\n");
	pszDest->Append("\t\tlda [D + 2]\n");
	pszDest->Append("\t\tcmp __fini_start >> 16\n");
	pszDest->Append("\t\tbeq StartStop\n");
	pszDest->Append("StartFinaliseCall:\n");
	pszDest->Append("\t\tsec\n");
	pszDest->Append("\t\tlda [D + 0]\n");
	pszDest->Append("\t\tsbc 4\n");
	pszDest->Append("\t\tsta [D + 0]\n");
	pszDest->Append("\t\tlda [D + 2]\n");
	pszDest->Append("\t\tsbc 0\n");
	pszDest->Append("\t\tsta [D + 2]\n");
	pszDest->Append("\t\tjsr StartCallEntry\n");
	pszDest->Append("\t\tbra StartFinalise\n");
	pszDest->Append("StartStop:\n");
	pszDest->Append("\t\tpla\n");
	pszDest->Append("\t\tstp\n");

	//Calls the routine the table entry [D + 0] points at: the return address and the routine - 1 are pushed, and rtl
	//goes to it.
	pszDest->Append("StartCallEntry:\n");
	pszDest->Append("\t\t.width (A, X), 16\n");
	pszDest->Append("\t\tldy 0\n");
	pszDest->Append("\t\tlda [[D + 0]:24 + Y]\n");
	pszDest->Append("\t\tsta [D + 4]\n");
	pszDest->Append("\t\tldy 2\n");
	pszDest->Append("\t\tlda [[D + 0]:24 + Y]\n");
	pszDest->Append("\t\tsta [D + 6]\n");
	pszDest->Append("\t\tphk\n");
	pszDest->Append("\t\tper StartCallReturn - 1\n");
	pszDest->Append("\t\tsep m\n");
	pszDest->Append("\t\tlda [D + 6]\n");
	pszDest->Append("\t\tpha\n");
	pszDest->Append("\t\trep m\n");
	pszDest->Append("\t\tlda [D + 4]\n");
	pszDest->Append("\t\tdec A\n");
	pszDest->Append("\t\tpha\n");
	pszDest->Append("\t\trtl\n");
	pszDest->Append("StartCallReturn:\n");
	pszDest->Append("\t\trts\n");
	//_Exit's stack entry, and its register entry (iStatus in A, as the compiler's callers pass it).
	pszDest->Append("\t\t.global __Exit, __Exit.a\n");
	pszDest->Append("__Exit:\n");
	pszDest->Append("\t\t.width (A, X), 16\n");
	pszDest->Append("\t\tlda [S + 4]\n");
	pszDest->Append("__Exit.a:\n");
	pszDest->Append("\t\tstp\n");
	//Where _Exit's code ends: a program stopped between __Exit and here ended itself (a test asks).
	pszDest->Append("\t\t.global __ExitEnd\n");
	pszDest->Append("__ExitEnd:\n");
	AppendExitLists(pszDest);
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The tables the W65C816 back end's code reads (R816_STable7 ...), each a
// COMDAT section so only one copy is linked.  The R816_ routines it calls are
// Libc65's (CCPP65Builder::AddRuntime).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendRuntime(CCPPRuntimeWriter* pcWriter)
{
	CArrayChars*	paszRuntime;
	CArrayChars		aszRoutines;
	CCPPErrors		cErrors;
	size			i;

	paszRuntime = pcWriter->GetRuntimeCalls();
	aszRoutines.Init();
	for (i = 0; i < paszRuntime->NumElements(); i++)
	{
		if (strncmp(paszRuntime->GetText(i), "R816_", 5) == 0)
		{
			aszRoutines.Add(paszRuntime->GetText(i));
		}
	}
	if (aszRoutines.NumElements() != 0)
	{
		cErrors.Init();
		if (!CIRW65C816Runtime::GenerateRuntime(&aszRoutines, pcWriter->GetRuntimeCode(), &cErrors))
		{
			pcWriter->RuntimeError(cErrors.Text());
		}
		cErrors.Kill();
	}
	aszRoutines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szOpcode of a word on the stack or the direct page, as lda [S + 4].
//
//////////////////////////////////////////////////////////////////////////
static void AppendThunkWord(CChars* pszThunks, const char* szOpcode, const char* szBase, int iOffset)
{
	pszThunks->Append("\t\t")->Append(szOpcode)->Append(" [")->Append(szBase)->Append(" + ")->Append(iOffset)->Append("]\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Loads into A the word at Y from the long pointer on the direct page at
// iPointer, Y being iOffset.
//
//////////////////////////////////////////////////////////////////////////
static void AppendThunkPointerLoad(CChars* pszThunks, int iPointer, int iOffset)
{
	pszThunks->Append("\t\tldy ")->Append(iOffset)->AppendNewLine();
	pszThunks->Append("\t\tlda [[D + ")->Append(iPointer)->Append("]:24 + Y]\n");
}


//////////////////////////////////////////////////////////////////////////
//
// this is above the return address (CPP65_816_ADJUST_THIS).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendAdjustThunk(CChars* pszDest, int iAdjust, const char* szFunction)
{
	pszDest->Append("\t\t.width (A, X), 16\n");
	pszDest->Append("\t\tclc\n");
	AppendThunkWord(pszDest, "lda", "S", CPP65_816_ADJUST_THIS);
	pszDest->Append("\t\tadc 0x")->Append((uint32)iAdjust & 0xFFFF, 16)->AppendNewLine();
	AppendThunkWord(pszDest, "sta", "S", CPP65_816_ADJUST_THIS);
	AppendThunkWord(pszDest, "lda", "S", CPP65_816_ADJUST_THIS + CPP65_816_WORD_BYTES);
	pszDest->Append("\t\tadc 0x")->Append(((uint32)iAdjust >> 16) & 0xFFFF, 16)->AppendNewLine();
	AppendThunkWord(pszDest, "sta", "S", CPP65_816_ADJUST_THIS + CPP65_816_WORD_BYTES);
	pszDest->Append("\t\tjml ");
	pszDest->Append(szFunction);
	pszDest->AppendNewLine();
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// An asm statement's routine: A and X 16 bits wide as a call leaves them,
// its text, then rtl.  [dcl.asm]
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendAsmRoutine(CChars* pszDest, const char* szText)
{
	pszDest->Append("\t\t.width (A, X), 16\n");
	CCPPTarget::AppendAsmRoutine(pszDest, szText);
	pszDest->Append("\t\trtl\n\n");
}


//////////////////////////////////////////////////////////////////////////
//
// On the frame CPP65_816_VCALL_ names.
// The function's address - 1 is put where the caller's D was, D restored,
// the bytes below it dropped and rtl jumps to the function with the stack as
// the caller left it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::AppendVirtualCallThunk(CChars* pszDest, int iVtableOffset, int iEntryOffset)
{
	pszDest->Append("\t\t.width (A, X), 16\n");
	pszDest->Append("\t\tphd\n");
	pszDest->Append("\t\tpha\n");
	pszDest->Append("\t\tpha\n");
	pszDest->Append("\t\ttsc\n");
	pszDest->Append("\t\ttcd\n");
	AppendThunkPointerLoad(pszDest, CPP65_816_VCALL_THIS, iVtableOffset);
	AppendThunkWord(pszDest, "sta", "D", CPP65_816_VCALL_VTABLE);
	AppendThunkPointerLoad(pszDest, CPP65_816_VCALL_THIS, iVtableOffset + CPP65_816_WORD_BYTES);
	AppendThunkWord(pszDest, "sta", "D", CPP65_816_VCALL_VTABLE + CPP65_816_WORD_BYTES);
	AppendThunkPointerLoad(pszDest, CPP65_816_VCALL_VTABLE, iEntryOffset + CPP65_816_WORD_BYTES);
	pszDest->Append("\t\ttax\n");
	AppendThunkPointerLoad(pszDest, CPP65_816_VCALL_VTABLE, iEntryOffset);
	pszDest->Append("\t\tdec A\n");
	AppendThunkWord(pszDest, "sta", "D", CPP65_816_VCALL_VTABLE);
	AppendThunkWord(pszDest, "lda", "D", CPP65_816_VCALL_CALLER_D);
	pszDest->Append("\t\ttay\n");
	AppendThunkWord(pszDest, "lda", "D", CPP65_816_VCALL_VTABLE);
	AppendThunkWord(pszDest, "sta", "D", CPP65_816_VCALL_TARGET);
	pszDest->Append("\t\ttxa\n");
	pszDest->Append("\t\tsep m\n");
	AppendThunkWord(pszDest, "sta", "D", CPP65_816_VCALL_TARGET_BANK);
	pszDest->Append("\t\tpla\n");
	pszDest->Append("\t\trep m\n");
	pszDest->Append("\t\tpla\n");
	pszDest->Append("\t\ttya\n");
	pszDest->Append("\t\ttcd\n");
	pszDest->Append("\t\trtl\n");
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// Preferring size, only a function no bigger than its call is inlined: an
// accessor, or one that passes a call on.  A function that only passes
// a call on is a jump either way.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::GetInlineLimits(SIRInlineLimits* psLimits, CCPPCompileOptions* pcOptions)
{
	psLimits->uiInstructions = CPP816_INLINE_INSTRUCTIONS;
	psLimits->uiLoopInstructions = CPP816_INLINE_LOOP_INSTRUCTIONS;
	psLimits->uiHotInstructions = CPP816_INLINE_HOT_INSTRUCTIONS;
	psLimits->uiCalls = CPP816_INLINE_CALLS;
	psLimits->bForwardersJump = true;
	if (pcOptions->PrefersSize())
	{
		psLimits->uiInstructions = CPP816_INLINE_SIZE_INSTRUCTIONS;
		psLimits->uiLoopInstructions = CPP816_INLINE_SIZE_INSTRUCTIONS;
		psLimits->uiHotInstructions = CPP816_INLINE_SIZE_INSTRUCTIONS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The W65C816 runs every pass (CCPPTarget::BuildPipeline): its multiplies and
// counters are narrowed, divisions by constants are multiplies and signed
// indices are biased.  It has no indexed addresses, so they are not made for
// it, and its divide routines leave the remainder at D + 5.  A divide by a
// constant is made a multiply only where that costs fewer cycles than the
// routine (gcW65C816DivisionCosts, which keeps nothing: every unit's
// optimiser reads the one).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::ConfigureOptimiser(CIROptimiser* pcOptimiser)
{
	pcOptimiser->SetIndexedAddresses(false);
	pcOptimiser->SetDivideRemainders(IR_DIVIDE_REMAINDERS_16 | IR_DIVIDE_REMAINDERS_32 | IR_DIVIDE_REMAINDERS_64 | IR_DIVIDE_REMAINDERS_SIGNED);
	pcOptimiser->SetDivisionCosts(&gcW65C816DivisionCosts);
}


//////////////////////////////////////////////////////////////////////////
//
// The measured functions also say which frames are worth a page.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTargetW65C816::UsesProfile(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIRBackend* CCPPTargetW65C816::NewBackend(void)
{
	return NewMalloc<CIRW65C816Backend>();
}


//////////////////////////////////////////////////////////////////////////
//
// Assembler65Lib's assembler, linker and libraries for the W65C816.
//
//////////////////////////////////////////////////////////////////////////
CAsmAssembler* CCPPTargetW65C816::NewAssembler(void)
{
	return NewMalloc<CAsmW65C816Assembler>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsmLinker* CCPPTargetW65C816::NewLinker(void)
{
	return NewMalloc<CAsm65Linker>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsmLibrary* CCPPTargetW65C816::NewLibrary(void)
{
	return NewMalloc<CAsm65Library>();
}


//////////////////////////////////////////////////////////////////////////
//
// The back end's and the assembler's indexes of their mnemonics, which the
// units only look up.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTargetW65C816::PrepareForThreads(void)
{
	CIRW65C816Backend::IndexMnemonics();
	CAsmW65C816Assembler::IndexMnemonics();
}

