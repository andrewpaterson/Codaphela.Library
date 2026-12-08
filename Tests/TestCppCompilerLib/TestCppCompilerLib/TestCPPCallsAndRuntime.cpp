#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "Assembler65Lib/Asm65Memory.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompilerLib/CPPTarget.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"
#include "TestCPPW65C816.h"


//Calls, the runtime's routines, exceptions' unwinding and start-up, as the compiler's reference states them
//(calling.md, runtime.md, unwinding.md, startup.md): rules no other test showed.


//How a program here is built (TestCPPCallsRun): with exceptions (CCPPCompileOptions::mbExceptions, and the Libc65 units
//they stand on), with the Libc65 units of stdlib.h and new (as libraries: only what the program calls is linked), and
//with the soft float, and as C (CCPPCompileOptions::mbCConversions, the whole build's).
#define TEST_CPP_CALLS_EXCEPTIONS	1
#define TEST_CPP_CALLS_LIBRARY		2
#define TEST_CPP_CALLS_SOFT_FLOAT	4
#define TEST_CPP_CALLS_C			8

#define TEST_CPP_CALLS_STEPS		2000000
#define TEST_CPP_CALLS_NOT_RUN		(-1000000)	//What TestCPPCallsRun gives for a program that didn't build or stop.
#define TEST_CPP_CALLS_LISTINGS		"Output" _FS_ "CPPCallsAndRuntime"
#define TEST_CPP_CALLS_LIBRARY_DIR	"Output" _FS_ "CPPCallsLibrary"


//////////////////////////////////////////////////////////////////////////
//
// The units a program here is linked with besides its own: Libc65's string
// routines, the soft float, and the Libc65 and BaseLib units that exit,
// atexit, operator new and the exceptions' runtime are in, as
// TestCPPConformance.cpp's programs are.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPPCallsAddUnits(CCPP65Builder* pcBuilder, CCPPTarget* pcTarget, int iFlags)
{
	static const char*	aszString65C64[] = { "Libc65/string.asm", NULL };
	static const char*	aszStringW65C816[] = { "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	static const char*	aszSoftFloat[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/softfloatW65C816.asm", NULL };
	static const char*	aszLibrary[] = { "Libc65", "exception.cpp", "Libc65", "stdlib.cpp", "Libc65", "string.cpp", "Libc65", "ctype.cpp", "Libc65", "new.cpp", "BaseLib", "TrueMallocator.cpp", NULL };
	static const char*	aszLibraryW65C816[] = { "BaseLib", "BankMallocator.cpp", "Libc65", "stdlibW65C816.asm", NULL };
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	size				i;

	TestCPP65AddUnits(pcBuilder, (pcTarget == TestCPPTargetW65C816()) ? aszStringW65C816 : aszString65C64, pcTarget != TestCPPTargetW65C816());
	if (iFlags & TEST_CPP_CALLS_SOFT_FLOAT)
	{
		TestCPP65AddUnits(pcBuilder, aszSoftFloat, pcTarget != TestCPPTargetW65C816());
	}
	if (iFlags & (TEST_CPP_CALLS_EXCEPTIONS | TEST_CPP_CALLS_LIBRARY))
	{
		for (i = 0; aszLibrary[i]; i += 2)
		{
			TestCPP65LibrariesDirectory(&szDirectory, aszLibrary[i]);
			szDirectory.Append(aszLibrary[i]);
			cFileUtil.FullPath(&szDirectory);
			pcBuilder->AddUnit(aszLibrary[i], szDirectory.Text(), aszLibrary[i + 1], true);
			szDirectory.Kill();
		}
		for (i = 0; (pcTarget == TestCPPTargetW65C816()) && aszLibraryW65C816[i]; i += 2)
		{
			TestCPP65LibrariesDirectory(&szDirectory, aszLibraryW65C816[i]);
			szDirectory.Append(aszLibraryW65C816[i]);
			cFileUtil.FullPath(&szDirectory);
			pcBuilder->AddUnit(aszLibraryW65C816[i], szDirectory.Text(), aszLibraryW65C816[i + 1], true);
			szDirectory.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a program that stopped at uiProgramCounter stopped in the start
// up's _Exit (from its first label to __ExitEnd): it ended through exit,
// abort or std::terminate, with its status where main's result would be.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPCallsExited(CCPP65Builder* pcBuilder, uint32 uiProgramCounter)
{
	int64	lliStack;
	int64	lliRegister;
	int64	lliEnd;

	if (!pcBuilder->GetSymbol("__Exit", &lliStack) || !pcBuilder->GetSymbol("__Exit.a", &lliRegister) || !pcBuilder->GetSymbol("__ExitEnd", &lliEnd))
	{
		return false;
	}
	return ((int64)uiProgramCounter >= ((lliStack < lliRegister) ? lliStack : lliRegister)) && ((int64)uiProgramCounter <= lliEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Runs a built program from reset: main's result (32 bits on the 65C64,
// 16 on the W65C816) or the status it ended with, or
// TEST_CPP_CALLS_NOT_RUN if it didn't stop with its stack where it started
// or in _Exit, or read or wrote where there is no memory.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestCPPCallsRunBuilt(CCPP65Builder* pcBuilder, CCPPTarget* pcTarget)
{
	STestCPP65Run	sRun;
	CAsm65Memory	cMemory;
	CFastW65C816	cFast;
	int32			iResult;
	bool			bStopped;

	iResult = TEST_CPP_CALLS_NOT_RUN;
	if (pcTarget == TestCPPTargetW65C816())
	{
		cMemory.Init(ASM65_MEMORY_LOW_SIZE);
		cMemory.Load(pcBuilder->GetOutput());
		cMemory.InitFast65816(&cFast);
		cFast.Reset();
		bStopped = (cFast.Run(TEST_CPP_CALLS_STEPS) < TEST_CPP_CALLS_STEPS) && cFast.IsStopped() && (cMemory.NumBadAccesses() == 0);
		bStopped = bStopped && (((uint32)cFast.GetS() == TestCPPTargetW65C816()->GetStackTop()) || TestCPPCallsExited(pcBuilder, ((uint32)cFast.GetProgramBank() << 16) | cFast.GetProgramCounter()));
		if (bStopped)
		{
			iResult = (int16)cFast.GetC();
		}
		cFast.Kill();
		cMemory.Kill();
	}
	else
	{
		TestCPP65BeginBuilt(&sRun, pcBuilder);
		bStopped = (TestCPP65Run(&sRun, TEST_CPP_CALLS_STEPS) < TEST_CPP_CALLS_STEPS) && ((TestCPP65MPU(&sRun)->GetS() == CPP65_STACK_TOP) || (TestCPP65MPU(&sRun)->IsStopped() && TestCPPCallsExited(pcBuilder, TestCPP65MPU(&sRun)->GetProgramCounter())));
		if (bStopped)
		{
			iResult = (int32)TestCPP65MPU(&sRun)->GetA();
		}
		TestCPP65End(&sRun);
	}
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Builds a program for pcTarget from its units (aszSources: a name and its
// source, then the next, ended by NULL) and, if szLibrary is given, a unit
// Lib.cpp of that source linked as a library and given to the builder
// before them, and runs it (TestCPPCallsRunBuilt).  pszListing, if given,
// gets Test.cpp's generated assembly.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestCPPCallsRunUnits(const char** aszSources, const char* szLibrary, CCPPTarget* pcTarget, int iFlags, CChars* pszListing)
{
	CCPP65Builder	cBuilder;
	CFileUtil		cFileUtil;
	CChars			szDirectory;
	CChars			szMissing;
	CTextFile		cFile;
	bool			bBuilt;
	int32			iResult;
	size			i;

	cBuilder.Init();
	cBuilder.SetTarget(pcTarget);
	cBuilder.GetOptions()->mbExceptions = (iFlags & TEST_CPP_CALLS_EXCEPTIONS) != 0;
	cBuilder.GetOptions()->mbCConversions = (iFlags & TEST_CPP_CALLS_C) != 0;
	if (pszListing)
	{
		cFileUtil.RemoveDir(TEST_CPP_CALLS_LISTINGS);
		cBuilder.SetListingDirectory(TEST_CPP_CALLS_LISTINGS);
	}
	TestCPP65AddIncludeDirectories(&cBuilder);
	bBuilt = cBuilder.AddStartUp();
	if (pcTarget == TestCPPTargetW65C816())
	{
		TestCPP65LibrariesDirectory(&szDirectory, "Libc65");
		szDirectory.Append("Libc65");
		cFileUtil.FullPath(&szDirectory);
		cBuilder.AddMathTables(szDirectory.Text());
		szDirectory.Kill();
	}
	if (szLibrary)
	{
		cFileUtil.RemoveDir(TEST_CPP_CALLS_LIBRARY_DIR);
		AssertTrue(cFileUtil.TouchDir(TEST_CPP_CALLS_LIBRARY_DIR));
		cFile.Init(szLibrary);
		AssertTrue(cFile.Write(TEST_CPP_CALLS_LIBRARY_DIR _FS_ "Lib.cpp"));
		cFile.Kill();
		szDirectory.Init(TEST_CPP_CALLS_LIBRARY_DIR);
		cFileUtil.FullPath(&szDirectory);
		cBuilder.AddUnit("CallsLibrary", szDirectory.Text(), "Lib.cpp", true);
		szDirectory.Kill();
	}
	for (i = 0; aszSources[i]; i += 2)
	{
		bBuilt &= cBuilder.AddSource(aszSources[i], aszSources[i + 1]);
	}
	TestCPPCallsAddUnits(&cBuilder, pcTarget, iFlags);
	bBuilt &= cBuilder.Link();
	AssertString("", cBuilder.GetErrors());
	szMissing.Init();
	cBuilder.GetMissingNames(&szMissing);
	AssertString("", szMissing.Text());
	bBuilt &= szMissing.Empty();
	szMissing.Kill();

	iResult = bBuilt ? TestCPPCallsRunBuilt(&cBuilder, pcTarget) : TEST_CPP_CALLS_NOT_RUN;
	if (pszListing)
	{
		cFile.Init();
		cFile.Read(TEST_CPP_CALLS_LISTINGS _FS_ "Test.lst");
		pszListing->Init(cFile.Text() ? cFile.Text() : "");
		cFile.Kill();
	}
	cBuilder.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
static int32 TestCPPCallsRun(const char* szSource, CCPPTarget* pcTarget, int iFlags = 0, CChars* pszListing = NULL)
{
	const char*	aszSources[3];

	aszSources[0] = "Test.cpp";
	aszSources[1] = szSource;
	aszSources[2] = NULL;
	return TestCPPCallsRunUnits(aszSources, NULL, pcTarget, iFlags, pszListing);
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, The carry flag: with exceptions a function compiled from C++
// returns with the carry clear, a noexcept one too, whatever the carry was
// when it was called.  Assembly sets the carry, calls each at its plain
// label and keeps the carry after it in giCarry (2 for Plain, 1 for
// Quiet): 0, and giValue 45 from both calls.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsCarryClearAtReturn(void)
{
	static const char*	szSource =
		"int giCarry;\n"
		"int giValue;\n"
		"__attribute__((noinline)) int Plain(int i) { giValue = i + 1; return giValue; }\n"
		"__attribute__((noinline)) int Quiet(int i) noexcept { giValue = giValue * 10 + i + 2; return giValue; }\n"
		"int main(void)\n"
		"{\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"sec; pea 3; jsl _Plain__Fi; ply; lda 0; rol A; sta [_giCarry + 0]:24\\n\"\n"
		"\t\t\"sec; pea 3; jsl _Quiet__Fi; ply; lda [_giCarry + 0]:24; rol A; sta [_giCarry + 0]:24\");\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"cmp S, S; psh 3:32; jsr _Plain__Fi; bras c, QS1; add S, 4; bra QE1; QS1:; add S, 4; add [_giCarry], 2; QE1:\\n\"\n"
		"\t\t\"cmp S, S; psh 3:32; jsr _Quiet__Fi; bras c, QS2; add S, 4; bra QE2; QS2:; add S, 4; add [_giCarry], 1; QE2:\");\n"
		"#endif\n"
		"\treturn giCarry * 100 + giValue;\n"
		"}\n";

	AssertInt(45, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(45, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
}


//////////////////////////////////////////////////////////////////////////
//
// unwinding.md, The carry flag: a function an exception leaves returns
// with the carry set, which assembly sees after calling it by its plain
// label (giCarry 1; the assembly then ends the exception with __BeginCatch
// and __EndCatch).  A call through a pointer is tested even when the
// pointer's type is noexcept: AsmThrow, assembly that throws 77 and returns
// with the carry set, is caught by Catch's handler (177 on both).  The
// exits in the listing: add S, 0 and cmp S, S before ret on the 65C64,
// the frame removed with clc before the adc, and sec before rtl, on the
// W65C816.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsExceptionCarry(void)
{
	static const char*	szSource =
		"#include <exception>\n"
		"int giCarry;\n"
		"void* gpThrown;\n"
		"__attribute__((noinline)) int Thrower(int i) { if (i > 0) throw i * 10; return i; }\n"
		"extern \"C\" void Fill(int* p) noexcept { *p = 77; }\n"
		"extern \"C\" void AsmThrow() noexcept;\n"
		"void (*volatile gpThrow)() noexcept = AsmThrow;\n"
		"__attribute__((noinline)) int Catch() { try { gpThrow(); } catch (int i) { return i; } return 1; }\n"
		"int main(void)\n"
		"{\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"clc; pea 4; jsl _Thrower__Fi; ply; lda 0; rol A; sta [_giCarry + 0]:24; jsl ___BeginCatch; jsl ___EndCatch\\n\"\n"
		"\t\t\"rtl\\n\"\n"
		"\t\t\"\\t\\t.global _AsmThrow\\n\"\n"
		"\t\t\"_AsmThrow:\\n\"\n"
		"\t\t\"pea 2; jsl ___AllocateException; ply\\n\"\n"
		"\t\t\"sta [_gpThrown + 0]:24; phx; pha; txa; sta [_gpThrown + 2]:24; jsl _Fill; ply; ply\\n\"\n"
		"\t\t\"pea 0; pea 0; pea _3i >> 16; pea _3i & 0xFFFF; lda [_gpThrown + 2]:24; pha; lda [_gpThrown + 0]:24; pha\\n\"\n"
		"\t\t\"jsl ___Throw; tsc; clc; adc 12; tcs; sec\");\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"add S, 0; psh 4:32; jsr _Thrower__Fi; bras c, QS1; add S, 4; bra QE1; QS1:; add S, 4; add [_giCarry], 1; QE1:; jsr ___BeginCatch; jsr ___EndCatch\\n\"\n"
		"\t\t\"ret\\n\"\n"
		"\t\t\"\\t\\t.global _AsmThrow\\n\"\n"
		"\t\t\"_AsmThrow:\\n\"\n"
		"\t\t\"psh 4:32; jsr ___AllocateException; add S, 4\\n\"\n"
		"\t\t\"cpy [_gpThrown], A; psh A; jsr _Fill; add S, 4\\n\"\n"
		"\t\t\"psh 0:32; cpy A, _3i; psh A; cpy A, [_gpThrown]; psh A; jsr ___Throw; add S, 12\\n\"\n"
		"\t\t\"cmp S, S\");\n"
		"#endif\n"
		"\treturn giCarry * 100 + Catch() + std::uncaught_exception() * 1000;\n"
		"}\n";
	CChars				szListing;

	AssertInt(177, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS, &szListing));
	AssertTrue(szListing.Contains("\t\tadd S, 0\n\t\tret\n"));
	AssertTrue(szListing.Contains("\t\tcmp S, S\n\t\tret\n"));
	szListing.Kill();

	AssertInt(177, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS, &szListing));
	AssertTrue(szListing.Contains("\t\ttdc\n\t\tclc\n\t\tadc "));
	AssertTrue(szListing.Contains("\t\tpld\n\t\tsec\n\t\trtl\n"));
	szListing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// unwinding.md, The runtime's routines: assembly throws and catches with
// the runtime's C functions, at their plain labels, each argument pushed
// (the last first, a pointer as 4 bytes, the size_t as its size) and
// removed by the caller, a pointer returned in A on the 65C64 and A and X
// on the W65C816.  __AllocateException's object (filled with 77 by Fill)
// is thrown as an int with __Throw, __Match with int's type info gives it,
// Seen reads 77 through it, __BeginCatch gives it too and __EndCatch ends
// it: each bit of the result is a step that went wrong.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsRuntimeFromAssembly(void)
{
	static const char*	szSource =
		"#include <exception>\n"
		"int giCaught;\n"
		"void* gpThrown;\n"
		"void* gpMatched;\n"
		"void* gpBegun;\n"
		"extern \"C\" void Fill(int* p) noexcept { *p = 77; }\n"
		"extern \"C\" void Seen(int* p) noexcept { giCaught = *p; }\n"
		"__attribute__((noinline)) void Nothing(int i) { if (i > 100) throw i; }\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"pea 2; jsl ___AllocateException; ply\\n\"\n"
		"\t\t\"sta [_gpThrown + 0]:24; phx; pha; txa; sta [_gpThrown + 2]:24; jsl _Fill; ply; ply\\n\"\n"
		"\t\t\"pea 0; pea 0; pea _3i >> 16; pea _3i & 0xFFFF; lda [_gpThrown + 2]:24; pha; lda [_gpThrown + 0]:24; pha\\n\"\n"
		"\t\t\"jsl ___Throw; tsc; clc; adc 12; tcs\\n\"\n"
		"\t\t\"pea _3i >> 16; pea _3i & 0xFFFF; jsl ___Match; ply; ply\\n\"\n"
		"\t\t\"sta [_gpMatched + 0]:24; phx; pha; txa; sta [_gpMatched + 2]:24; jsl _Seen; ply; ply\\n\"\n"
		"\t\t\"jsl ___BeginCatch; sta [_gpBegun + 0]:24; txa; sta [_gpBegun + 2]:24; jsl ___EndCatch\");\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"psh 4:32; jsr ___AllocateException; add S, 4\\n\"\n"
		"\t\t\"cpy [_gpThrown], A; psh A; jsr _Fill; add S, 4\\n\"\n"
		"\t\t\"psh 0:32; cpy A, _3i; psh A; cpy A, [_gpThrown]; psh A; jsr ___Throw; add S, 12\\n\"\n"
		"\t\t\"cpy A, _3i; psh A; jsr ___Match; add S, 4\\n\"\n"
		"\t\t\"cpy [_gpMatched], A; psh A; jsr _Seen; add S, 4\\n\"\n"
		"\t\t\"jsr ___BeginCatch; cpy [_gpBegun], A; jsr ___EndCatch\");\n"
		"#endif\n"
		"\tif (gpThrown == 0) w |= 1;\n"
		"\tif (gpMatched != gpThrown) w |= 2;\n"
		"\tif (giCaught != 77) w |= 4;\n"
		"\tif (gpBegun != gpThrown) w |= 8;\n"
		"\tif (std::uncaught_exception()) w |= 16;\n"
		"\ttry { Nothing(w); } catch (int i) { w |= 32; }\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
}


//////////////////////////////////////////////////////////////////////////
//
// unwinding.md, Exception specifications: how far the stack is unwound
// before std::terminate ([except.terminate] p2 leaves it to the
// implementation).  An exception that leaves main has destroyed every
// local on the way, main's too (each sets a bit: 7), before the terminate
// handler ends the program with 100 and the bits.  One stopped by a
// noexcept function has destroyed the locals of the functions it came
// through (1 and 2) but not the stopping function's own (4), nor main's
// (8): 103.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsUnwoundBeforeTerminate(void)
{
	static const char*	szMain =
		"#include <exception>\n"
		"#include <stdlib.h>\n"
		"int giDestroyed;\n"
		"struct L { int miBit; L(int i) : miBit(i) {} ~L() { giDestroyed |= miBit; } };\n"
		"void Bye() { _Exit(100 + giDestroyed); }\n"
		"__attribute__((noinline)) void Thrower(int i) { L l(1); if (i > 0) throw i; }\n"
		"__attribute__((noinline)) void Middle(int i) { L l(2); Thrower(i); }\n"
		"int main(void)\n"
		"{\n"
		"\tL l(4);\n"
		"\tstd::set_terminate(Bye);\n"
		"\tMiddle(3);\n"
		"\treturn 1;\n"
		"}\n";
	static const char*	szNoexcept =
		"#include <exception>\n"
		"#include <stdlib.h>\n"
		"int giDestroyed;\n"
		"struct L { int miBit; L(int i) : miBit(i) {} ~L() { giDestroyed |= miBit; } };\n"
		"void Bye() { _Exit(100 + giDestroyed); }\n"
		"__attribute__((noinline)) void Thrower(int i) { L l(1); if (i > 0) throw i; }\n"
		"__attribute__((noinline)) void Middle(int i) { L l(2); Thrower(i); }\n"
		"__attribute__((noinline)) void Stopper(int i) noexcept { L l(4); Middle(i); }\n"
		"int main(void)\n"
		"{\n"
		"\tL l(8);\n"
		"\tstd::set_terminate(Bye);\n"
		"\tStopper(3);\n"
		"\treturn 1;\n"
		"}\n";

	AssertInt(107, TestCPPCallsRun(szMain, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(107, TestCPPCallsRun(szMain, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(103, TestCPPCallsRun(szNoexcept, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(103, TestCPPCallsRun(szNoexcept, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, main: a main that ends without a return returns 0
// ([basic.start.main] p5), though A held 28 just before.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsMainWithoutReturn(void)
{
	static const char*	szSource =
		"volatile int giValue = 9;\n"
		"int giResult;\n"
		"int main()\n"
		"{\n"
		"\tgiResult = giValue * 3;\n"
		"\tgiValue = giResult + 1;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, Order within a unit and across units: a static data member
// of a class template's instance is initialised after all of its unit's
// own globals, though gb, defined before gc, reads it (so gb reads 0):
// the initialisers run in the order 1, 3, 4, 2.  (g++ runs it first, as
// gb needs it: 1234.  C++14 leaves it unordered, [basic.start.init] p2.)
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsTemplateStaticOrder(void)
{
	static const char*	szSource =
		"int giSeq;\n"
		"int Note(int i) { giSeq = giSeq * 10 + i; return i; }\n"
		"template<class T> struct S { static int si; };\n"
		"template<class T> int S<T>::si = Note(2);\n"
		"__attribute__((used)) int ga = Note(1);\n"
		"__attribute__((used)) int gb = S<int>::si + Note(3);\n"
		"__attribute__((used)) int gc = Note(4);\n"
		"int main(void) { return giSeq; }\n";

	AssertInt(1342, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(1342, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, Order within a unit and across units: across units the
// globals are made in link order, the program's units in the order they
// are given (B.cpp's 2, then A.cpp's 1), then the library units the link
// pulls in (Lib.cpp's 3, though it was given to the builder first): main
// returns the order and Lib's value, 2133.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsUnitOrder(void)
{
	static const char*	szA =
		"int giSeq;\n"
		"int Note(int i) { giSeq = giSeq * 10 + i; return i; }\n"
		"__attribute__((used)) int giA = Note(1);\n";
	static const char*	szB =
		"int Note(int i);\n"
		"int LibValue(void);\n"
		"extern int giSeq;\n"
		"__attribute__((used)) int giB = Note(2);\n"
		"int main(void) { return giSeq * 10 + LibValue(); }\n";
	static const char*	szLibrary =
		"int Note(int i);\n"
		"int giLib = Note(3);\n"
		"int LibValue(void) { return giLib; }\n";
	const char*			aszSources[5];

	aszSources[0] = "B.cpp";
	aszSources[1] = szB;
	aszSources[2] = "A.cpp";
	aszSources[3] = szA;
	aszSources[4] = NULL;
	AssertInt(2133, TestCPPCallsRunUnits(aszSources, szLibrary, TestCPPTarget65C64(), 0, NULL));
	AssertInt(2133, TestCPPCallsRunUnits(aszSources, szLibrary, TestCPPTargetW65C816(), 0, NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A namespace-scope const variable is its unit's own ([basic.link] p3): A
// and B each define kSize and kName, each reads its own, at addresses of
// its own (3, 4, 'A' and 'B': 3412).  One that is extern, or declared
// extern before it is defined, is the program's, read from the other unit
// (75).  In a C build a file scope const is the program's, as C has it
// (7 from B.c's extern).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsConstPerUnit(void)
{
	static const char*	szA =
		"const int kSize = 3;\n"
		"const char kName[2][2] = { { 'A', 0 }, { 0, 0 } };\n"
		"extern const int kE = 7;\n"
		"extern const int kD;\n"
		"const int kD = 5;\n"
		"const int* SizeA(void) { return &kSize; }\n"
		"const char* NameA(void) { return kName[0]; }\n";
	static const char*	szB =
		"const int kSize = 4;\n"
		"const char kName[2][2] = { { 'B', 0 }, { 0, 0 } };\n"
		"extern const int kE;\n"
		"extern const int kD;\n"
		"const int* SizeA(void);\n"
		"const char* NameA(void);\n"
		"int main(void)\n"
		"{\n"
		"\tint r = *SizeA() * 1000 + kSize * 100 + (NameA()[0] == 'A') * 10 + (kName[0][0] == 'B') * 2;\n"
		"\tif (SizeA() == &kSize || NameA() == kName[0]) r = 0;\n"
		"\treturn (r == 3412) ? kE * 10 + kD : r;\n"
		"}\n";
	static const char*	szCA = "const int kShared = 7;\n";
	static const char*	szCB =
		"extern const int kShared;\n"
		"int main(void) { return kShared; }\n";
	const char*			aszSources[5];
	const char*			aszC[5];

	aszSources[0] = "A.cpp";
	aszSources[1] = szA;
	aszSources[2] = "B.cpp";
	aszSources[3] = szB;
	aszSources[4] = NULL;
	AssertInt(75, TestCPPCallsRunUnits(aszSources, NULL, TestCPPTarget65C64(), 0, NULL));
	AssertInt(75, TestCPPCallsRunUnits(aszSources, NULL, TestCPPTargetW65C816(), 0, NULL));

	aszC[0] = "A.c";
	aszC[1] = szCA;
	aszC[2] = "B.c";
	aszC[3] = szCB;
	aszC[4] = NULL;
	AssertInt(7, TestCPPCallsRunUnits(aszC, NULL, TestCPPTarget65C64(), TEST_CPP_CALLS_C, NULL));
	AssertInt(7, TestCPPCallsRunUnits(aszC, NULL, TestCPPTargetW65C816(), TEST_CPP_CALLS_C, NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, Exceptions at start-up: an exception that leaves a global's
// constructor, or the destructor of a global made dynamically, of a
// constant initialised one or of a static local at exit, ends the program
// through std::terminate with status 1 (main would give 40 or more).  With
// a terminate handler set, it is what ends the program (61).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsStartUpExceptions(void)
{
	static const char*	aszSources[] =
	{
		"struct G { int mi; G(int i) : mi(i) { if (i > 0) throw i; } };\n"
		"G gg(5);\n"
		"int main(void) { return 40 + gg.mi; }\n",
		"int giMade;\n"
		"struct D { D() { giMade = 1; } ~D() noexcept(false) { if (giMade) throw 3; } };\n"
		"__attribute__((used)) D gd;\n"
		"int main(void) { return 40 + giMade; }\n",
		"struct C { int mi; constexpr C(int i) : mi(i) {} ~C() noexcept(false) { if (mi) throw 3; } };\n"
		"__attribute__((used)) C gc(1);\n"
		"int main(void) { return 40 + gc.mi; }\n",
		"int giMade;\n"
		"struct D { D() { giMade = 1; } ~D() noexcept(false) { if (giMade) throw 3; } };\n"
		"int main(void) { static D sd; return 40 + giMade; }\n",
		NULL
	};
	static const char*	szHandler =
		"#include <exception>\n"
		"#include <stdlib.h>\n"
		"int giMade;\n"
		"void Bye() { _Exit(60 + giMade); }\n"
		"struct D { D() { giMade++; std::set_terminate(Bye); } ~D() noexcept(false) { if (giMade) throw 3; } };\n"
		"__attribute__((used)) D gd;\n"
		"int main(void) { return 40 + giMade; }\n";
	size				i;

	for (i = 0; aszSources[i]; i++)
	{
		AssertInt(1, TestCPPCallsRun(aszSources[i], TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
		AssertInt(1, TestCPPCallsRun(aszSources[i], TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
	}
	AssertInt(61, TestCPPCallsRun(szHandler, TestCPPTarget65C64(), TEST_CPP_CALLS_EXCEPTIONS));
	AssertInt(61, TestCPPCallsRun(szHandler, TestCPPTargetW65C816(), TEST_CPP_CALLS_EXCEPTIONS));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, atexit: a function registered while the exit lists are run
// is run too.  First, registered in main, registers Late, which registers
// Last, which ends the program with the order they ran: 178.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsAtExitDuringExit(void)
{
	static const char*	szSource =
		"#include <stdlib.h>\n"
		"int giSeq;\n"
		"void Last() { _Exit(giSeq * 10 + 8); }\n"
		"void Late() { giSeq = giSeq * 10 + 7; atexit(Last); }\n"
		"void First() { giSeq = giSeq * 10 + 1; atexit(Late); }\n"
		"int main(void) { atexit(First); return 5; }\n";

	AssertInt(178, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_LIBRARY));
	AssertInt(178, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_LIBRARY));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, quick_exit and at_quick_exit: quick_exit runs the
// at_quick_exit functions last registered first (B, A, then C, which ends
// the program with their order, 21) and no destructor of a global (99)
// and no atexit function (98).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsQuickExit(void)
{
	static const char*	szSource =
		"#include <stdlib.h>\n"
		"int giSeq;\n"
		"struct D { ~D() { _Exit(99); } };\n"
		"__attribute__((used)) D gd;\n"
		"void A() { giSeq = giSeq * 10 + 1; }\n"
		"void B() { giSeq = giSeq * 10 + 2; }\n"
		"void C() { _Exit(giSeq); }\n"
		"void Never() { _Exit(98); }\n"
		"int main(void) { atexit(Never); at_quick_exit(C); at_quick_exit(A); at_quick_exit(B); quick_exit(4); return 5; }\n";

	AssertInt(21, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_LIBRARY));
	AssertInt(21, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_LIBRARY));
}


//////////////////////////////////////////////////////////////////////////
//
// startup.md, Returning from main: exit called by a global's constructor
// at start-up destroys the globals already made and ends the program; main
// isn't called.  gm1 is made (1), gm2's constructor (2) calls exit(123):
// gm1 is destroyed (6), gm2 and gm3 never were, and ge (made first, its
// routine only putting it on the exit list) is destroyed last and ends
// the program with the order, 126.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsExitFromConstructor(void)
{
	static const char*	szSource =
		"#include <stdlib.h>\n"
		"int giSeq;\n"
		"struct M { int mi; M(int i) : mi(i) { giSeq = giSeq * 10 + i; if (i == 2) exit(giSeq * 10 + 3); } ~M() { giSeq = giSeq * 10 + 5 + mi; } };\n"
		"struct E { ~E() { _Exit(giSeq); } };\n"
		"__attribute__((used)) E ge;\n"
		"__attribute__((used)) M gm1(1);\n"
		"__attribute__((used)) M gm2(2);\n"
		"__attribute__((used)) M gm3(3);\n"
		"int main(void) { return 77; }\n";

	AssertInt(126, TestCPPCallsRun(szSource, TestCPPTarget65C64(), TEST_CPP_CALLS_LIBRARY));
	AssertInt(126, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_LIBRARY));
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, Narrow arguments and results in registers: the caller zero
// extends a narrow argument in its register (TakeChar, assembly, keeps A
// whole: $FD for -3 on both), and extends a narrow result itself
// (NarrowU's and NarrowS's high bits are junk: 253 and -3).  The called
// function counts on it: given junk above an unsigned char, WidenU returns
// it as it came on both; a signed char is sign extended from its own 8
// bits on the 65C64 (-3) but from its word on the W65C816 ($11FD for
// $12FD).  Each bit of the result is a rule that didn't hold.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsNarrowArguments(void)
{
	static const char*	szSource =
		"extern \"C\" unsigned char NarrowU(void);\n"
		"extern \"C\" signed char NarrowS(void);\n"
		"extern \"C\" void TakeChar(signed char c);\n"
		"extern \"C\" __attribute__((noinline)) int WidenS(signed char c) { return c; }\n"
		"extern \"C\" __attribute__((noinline)) int WidenU(unsigned char c) { return c; }\n"
		"volatile signed char gc = -3;\n"
		"long glWord;\n"
		"long glWidenS;\n"
		"long glWidenU;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tint iU;\n"
		"\tint iS;\n"
		"\tTakeChar(gc);\n"
		"\tiU = NarrowU();\n"
		"\tiS = NarrowS();\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"lda 0x12FD; jsl _WidenS.a; sta [_glWidenS + 0]:24\\n\"\n"
		"\t\t\"lda 0x12FD; jsl _WidenU.a; sta [_glWidenU + 0]:24\\n\"\n"
		"\t\t\"rtl\\n\"\n"
		"\t\t\"\\t\\t.global _NarrowU\\n_NarrowU:\\nlda 0x12FD; rtl\\n\"\n"
		"\t\t\"\\t\\t.global _NarrowS\\n_NarrowS:\\nlda 0x12FD; rtl\\n\"\n"
		"\t\t\"\\t\\t.global _TakeChar.a\\n_TakeChar.a:\\nsta [_glWord + 0]:24\");\n"
		"\tif (glWord != 0x00FD) w |= 1;\n"
		"\tif (glWidenS != 0x11FD) w |= 8;\n"
		"\tif (glWidenU != 0x12FD) w |= 16;\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"cpy A, 0xABCDEFFD; jsr _WidenS.a; cpy [_glWidenS], A\\n\"\n"
		"\t\t\"cpy A, 0xABCDEFFD; jsr _WidenU.a; cpy [_glWidenU], A\\n\"\n"
		"\t\t\"ret\\n\"\n"
		"\t\t\"\\t\\t.global _NarrowU\\n_NarrowU:\\ncpy A, 0x123456FD; ret\\n\"\n"
		"\t\t\"\\t\\t.global _NarrowS\\n_NarrowS:\\ncpy A, 0x123456FD; ret\\n\"\n"
		"\t\t\"\\t\\t.global _TakeChar.a\\n_TakeChar.a:\\ncpy [_glWord], A\");\n"
		"\tif (glWord != 0xFD) w |= 1;\n"
		"\tif (glWidenS != -3) w |= 8;\n"
		"\tif (glWidenU != (long)0xABCDEFFD) w |= 16;\n"
		"#endif\n"
		"\tif (iU != 253) w |= 2;\n"
		"\tif (iS != -3) w |= 4;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, Objects returned by value: a function returning an object
// makes it at the address its caller passes (pushed after the arguments,
// before this on the W65C816) and returns that address, in A on the
// 65C64 and A and X on the W65C816; a member function too.  Assembly calls
// both at their plain labels.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsObjectResultAddress(void)
{
	static const char*	szSource =
		"struct SPair { long a; long b; };\n"
		"__attribute__((noinline)) SPair Make(int i) { SPair s; s.a = i; s.b = i * 2; return s; }\n"
		"struct CObj { int mi; SPair Pair(int k); };\n"
		"__attribute__((noinline)) SPair CObj::Pair(int k) { SPair s; s.a = mi; s.b = k; return s; }\n"
		"SPair gsPair;\n"
		"SPair gsMember;\n"
		"CObj gcObj = { 9 };\n"
		"void* gpResult;\n"
		"void* gpMember;\n"
		"int main(void)\n"
		"{\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"pea 7; pea _gsPair >> 16; pea _gsPair & 0xFFFF; jsl _Make__Fi; ply; ply; ply\\n\"\n"
		"\t\t\"sta [_gpResult + 0]:24; txa; sta [_gpResult + 2]:24\\n\"\n"
		"\t\t\"pea 5; pea _gsMember >> 16; pea _gsMember & 0xFFFF; pea _gcObj >> 16; pea _gcObj & 0xFFFF; jsl _CObj__Pair; tay; tsc; clc; adc 10; tcs; tya\\n\"\n"
		"\t\t\"sta [_gpMember + 0]:24; txa; sta [_gpMember + 2]:24\");\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"psh 7:32; cpy A, _gsPair; psh A; jsr _Make__Fi; add S, 8; cpy [_gpResult], A\\n\"\n"
		"\t\t\"psh 5:32; cpy A, _gsMember; psh A; cpy X, _gcObj; jsr _CObj__Pair; add S, 8; cpy [_gpMember], A\");\n"
		"#endif\n"
		"\tint w = 0;\n"
		"\tif (gpResult != &gsPair) w |= 1;\n"
		"\tif (gsPair.a != 7 || gsPair.b != 14) w |= 2;\n"
		"\tif (gpMember != &gsMember) w |= 4;\n"
		"\tif (gsMember.a != 9 || gsMember.b != 5) w |= 8;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the code of the function labelled szLabel (to the next section)
// in szListing has szText in it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPCallsBodyHas(const char* szListing, const char* szLabel, const char* szText)
{
	CChars		szStart;
	const char*	szBody;
	const char*	szEnd;
	const char*	szFound;

	szStart.Init("\n");
	szStart.Append(szLabel);
	szStart.Append(":");
	szBody = strstr(szListing, szStart.Text());
	szStart.Kill();
	if (!szBody)
	{
		return false;
	}
	szEnd = strstr(szBody, "\t\t.section");
	szFound = strstr(szBody, szText);
	return szFound && (!szEnd || (szFound < szEnd));
}


//////////////////////////////////////////////////////////////////////////
//
// w65c816.md, Calls between functions: a virtual call is a direct call
// when the function it runs is known without the vtable: through a class
// declared final (the object is one of it), the class's final overrider,
// the object moved to its class (a second base, a virtual base); and a
// function declared final, which is then inlined like any other.  A call
// through a base that isn't final still reads the vtable.  The overriders
// are noinline, so that their calls are seen.  [class.virtual]
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsFinalDirect(void)
{
	static const char*	szSource =
		"struct B { virtual int F() { return 1; } virtual int G() { return 2; } int k = 0; };\n"
		"struct M { virtual int H() { return 30; } int m = 5; };\n"
		"struct D : M, B { __attribute__((noinline)) int F() override { return 10 + k; } int G() final { return 20; } };\n"
		"struct E final : D { __attribute__((noinline)) int H() override { return 300 + m; } };\n"
		"struct V { virtual int W() { return 4000; } };\n"
		"struct X final : virtual V, B { __attribute__((noinline)) int W() override { return 5000 + k; } };\n"
		"__attribute__((noinline)) int CallF(E* p) { return p->F(); }\n"
		"__attribute__((noinline)) int CallG(D* p) { return p->G(); }\n"
		"__attribute__((noinline)) int CallH(E& e) { return e.H(); }\n"
		"__attribute__((noinline)) int CallW(X* p) { return p->W(); }\n"
		"__attribute__((noinline)) int CallBF(B* p) { return p->F(); }\n"
		"int main()\n"
		"{\n"
		"\tE e;\n"
		"\te.k = 1;\n"
		"\tX x;\n"
		"\tx.k = 2;\n"
		"\tint w = 0;\n"
		"\tif (CallF(&e) != 11) w |= 1;\n"
		"\tif (CallG(&e) != 20) w |= 2;\n"
		"\tif (CallH(e) != 305) w |= 4;\n"
		"\tif (CallW(&x) != 5002) w |= 8;\n"
		"\tif (CallBF(&e) != 11) w |= 16;\n"
		"\treturn w;\n"
		"}\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CChars				szListing;
	size				i;

	for (i = 0; i < 2; i++)
	{
		AssertInt(0, TestCPPCallsRun(szSource, apcTargets[i], 0, &szListing));
		AssertTrue(TestCPPCallsBodyHas(szListing.Text(), "_CallF__FPC1E", "_D__F"));
		AssertTrue(TestCPPCallsBodyHas(szListing.Text(), "_CallH__FRC1E", "_E__H"));
		AssertTrue(TestCPPCallsBodyHas(szListing.Text(), "_CallW__FPC1X", "_X__W"));
		AssertFalse(TestCPPCallsBodyHas(szListing.Text(), "_CallBF__FPC1B", "_D__F"));
		AssertFalse(TestCPPCallsBodyHas(szListing.Text(), "_CallBF__FPC1B", "_B__F"));
		szListing.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, Arguments: a call's arguments are worked out right to left
// ([expr.call] p8 leaves the order unspecified), by name and through a
// pointer.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsArgumentOrder(void)
{
	static const char*	szSource =
		"int giSeq;\n"
		"__attribute__((noinline)) int Note(int i) { giSeq = giSeq * 10 + i; return i; }\n"
		"__attribute__((noinline)) int Four(int a, int b, int c, int d) { return a + b + c + d; }\n"
		"int (*volatile gpFour)(int, int, int, int) = Four;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tFour(Note(1), Note(2), Note(3), Note(4));\n"
		"\tif (giSeq != 4321) w |= 1;\n"
		"\tgiSeq = 0;\n"
		"\tgpFour(Note(1), Note(2), Note(3), Note(4));\n"
		"\tif (giSeq != 4321) w |= 2;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, Registers: on the 65C64 a call may change the pseudo
// registers [$00] to [$7F] (Busy works in [0]) and keeps [$80] to [$FF]
// (Heavy keeps its loop's values in [128] to [136] and puts them back), and
// a 64 bit result is all of A though A is 32 bits wide at the return.  On
// the W65C816 a call keeps the data bank (5 across Heavy and Busy), the
// decimal flag is clear when main is entered, and neither the start-up nor
// the compiled code clears or sets it.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsKeptRegisters(void)
{
	static const char*	szSource =
		"volatile int gai[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };\n"
		"__attribute__((noinline)) int Other(int i) { return gai[i & 7]; }\n"
		"__attribute__((noinline)) int Heavy(int n)\n"
		"{\n"
		"\tint s = 0;\n"
		"\tint t = 1;\n"
		"\tfor (int i = 0; i < n; i++)\n"
		"\t{\n"
		"\t\ts += Other(i) * t;\n"
		"\t\tt += Other(s) + i;\n"
		"\t}\n"
		"\treturn s + t;\n"
		"}\n"
		"__attribute__((noinline)) int Busy(int n)\n"
		"{\n"
		"\tint a = 1, b = 2, c = 3, d = 4, e = 5, f = 6;\n"
		"\tfor (int i = 0; i < n; i++)\n"
		"\t{\n"
		"\t\ta += b * i; b += c ^ a; c += d * a; d += e | b; e += f * c; f += a - d;\n"
		"\t}\n"
		"\treturn a + b + c + d + e + f;\n"
		"}\n"
		"__attribute__((noinline)) long long Big(void) { return 0x1122334455667788LL; }\n"
		"long galPair[2] = { 0, 0x5A5A5A5A };\n"
		"long long gllBig;\n"
		"int giDecimal;\n"
		"int giBank;\n"
		"long gl0;\n"
		"long gl80;\n"
		"long gl84;\n"
		"long gl88;\n"
		"int giHeavy;\n"
		"int giBusy;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"#ifdef __65C64__\n"
		"\tasm(\n"
		"\t\t\"cpy A, 0x11111111; cpy [0], A; cpy A, 0x22222222; cpy [128], A; cpy A, 0x33333333; cpy [132], A; cpy A, 0x44444444; cpy [136], A\\n\"\n"
		"\t\t\"cpy A, 3; jsr _Heavy__Fi.a; cpy [_giHeavy], A; cpy A, 5; jsr _Busy__Fi.a; cpy [_giBusy], A\\n\"\n"
		"\t\t\"cpy A, [0]; cpy [_gl0], A; cpy A, [128]; cpy [_gl80], A; cpy A, [132]; cpy [_gl84], A; cpy A, [136]; cpy [_gl88], A\\n\"\n"
		"\t\t\"jsr _Big__Fv; cpy [_galPair], A; wth A, 64; cpy [_gllBig], A; wth A, 32\");\n"
		"\tif (gl0 == 0x11111111) w |= 1;\n"
		"\tif (gl80 != 0x22222222) w |= 2;\n"
		"\tif (gl84 != 0x33333333) w |= 4;\n"
		"\tif (gl88 != 0x44444444) w |= 8;\n"
		"\tif (galPair[0] != 0x55667788 || galPair[1] != 0x5A5A5A5A) w |= 64;\n"
		"\tif (gllBig != 0x1122334455667788LL) w |= 128;\n"
		"#else\n"
		"\tasm(\n"
		"\t\t\"php; php; pla; and 8; sta [_giDecimal + 0]:24\\n\"\n"
		"\t\t\"phb; pea 0x0505; plb; plb\\n\"\n"
		"\t\t\"lda 3; jsl _Heavy__Fi.a; sta [_giHeavy + 0]:24; lda 5; jsl _Busy__Fi.a; sta [_giBusy + 0]:24\\n\"\n"
		"\t\t\"phb; phb; pla; sta [_giBank + 0]:24; plb\");\n"
		"\tif (giDecimal != 0) w |= 1;\n"
		"\tif (giBank != 0x0505) w |= 2;\n"
		"#endif\n"
		"\tif (giHeavy != Heavy(3)) w |= 16;\n"
		"\tif (giBusy != Busy(5)) w |= 32;\n"
		"\treturn w;\n"
		"}\n";
	CChars				szListing;
	CChars				szStartUp;

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), 0, &szListing));
	AssertFalse(szListing.Contains("\tcld"));
	AssertFalse(szListing.Contains("\tsed"));
	szListing.Kill();

	szStartUp.Init();
	TestCPPTargetW65C816()->AppendStartUp(&szStartUp, true);
	AssertFalse(szStartUp.Contains("\tcld"));
	AssertFalse(szStartUp.Contains("\tsed"));
	szStartUp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// calling.md, Objects passed by value: a parameter passed as its bytes is
// destroyed by the called function as it returns, before the rest of the
// full expression (1, 2, 3); a copy passed by address is destroyed by the
// caller at the end of the full expression (1, 3, 2).  N4140's
// [expr.call] p4 ends a parameter's lifetime when the function returns;
// g++ destroys both at the end of the full expression.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsParameterLifetimes(void)
{
	static const char*	szSource =
		"int giSeq;\n"
		"int Note(int i) { giSeq = giSeq * 10 + i; return i; }\n"
		"struct Bytes { int mi; ~Bytes() { Note(2); } };\n"
		"struct Address { int mi; Address() : mi(0) {} Address(const Address& c) : mi(c.mi) {} ~Address() { Note(2); } };\n"
		"__attribute__((noinline)) int TakeBytes(Bytes b) { return Note(1) + b.mi; }\n"
		"__attribute__((noinline)) int TakeAddress(Address a) { return Note(1) + a.mi; }\n"
		"Bytes gb;\n"
		"Address ga;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tTakeBytes(gb), Note(3);\n"
		"\tif (giSeq != 123) w |= 1;\n"
		"\tgiSeq = 0;\n"
		"\tTakeAddress(ga), Note(3);\n"
		"\tif (giSeq != 132) w |= 2;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, Divides and remainders: what C++ leaves undefined.  A divide
// by 0 neither stops nor traps.  Each bit of the first program is a
// result that holds: on the 65C64 every width's unsigned / 0 is all ones
// and % 0 the dividend, and a signed / 0 is -1, or 1 for a negative
// dividend (32767).  On the W65C816 the 16 and 32 bit / 0 are the same, %
// 0 is the dividend at 16 and 64 bits, and a 64 bit / 0 isn't all ones for
// this dividend (14823).  The second program's bits: on the W65C816 a 32
// bit % 0 is the low byte of the dividend's magnitude with its sign (1, 2)
// and a 64 bit / 0 depends on the dividend (4, 8: 15); the 65C64 gives
// all ones for the second dividend (8).  The most negative value divided
// by -1 gives itself and a remainder of 0 at every width, on both.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsDivideEdges(void)
{
	static const char*	szByZero =
		"volatile unsigned int guiA = 1000;\n"
		"volatile unsigned long gulA = 100000;\n"
		"volatile unsigned long long gullA = 10000000000ULL;\n"
		"volatile int giA = 1000;\n"
		"volatile long glA = 100000;\n"
		"volatile long long gllA = 10000000000LL;\n"
		"volatile int giNA = -1000;\n"
		"volatile long glNA = -100000;\n"
		"volatile long long gllNA = -10000000000LL;\n"
		"volatile unsigned int guiZ = 0;\n"
		"volatile unsigned long gulZ = 0;\n"
		"volatile unsigned long long gullZ = 0;\n"
		"volatile int giZ = 0;\n"
		"volatile long glZ = 0;\n"
		"volatile long long gllZ = 0;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tif (guiA / guiZ == (unsigned int)-1) w |= 1;\n"
		"\tif (guiA % guiZ == 1000) w |= 2;\n"
		"\tif (gulA / gulZ == (unsigned long)-1) w |= 4;\n"
		"\tif (gulA % gulZ == 100000) w |= 8;\n"
		"\tif (gullA / gullZ == (unsigned long long)-1) w |= 16;\n"
		"\tif (gullA % gullZ == 10000000000ULL) w |= 32;\n"
		"\tif (giA / giZ == -1) w |= 64;\n"
		"\tif (giA % giZ == 1000) w |= 128;\n"
		"\tif (glA / glZ == -1) w |= 256;\n"
		"\tif (glA % glZ == 100000) w |= 512;\n"
		"\tif (gllA / gllZ == -1) w |= 1024;\n"
		"\tif (gllA % gllZ == 10000000000LL) w |= 2048;\n"
		"\tif (giNA / giZ == 1 && giNA % giZ == -1000) w |= 4096;\n"
		"\tif (glNA / glZ == 1) w |= 8192;\n"
		"\tif (gllNA / gllZ == 1) w |= 16384;\n"
		"\treturn w;\n"
		"}\n";
	static const char*	szByZeroWide =
		"volatile unsigned long gulA = 0x12345678;\n"
		"volatile long glA = -0x12345678L;\n"
		"volatile unsigned long long gullA = 10000000000ULL;\n"
		"volatile unsigned long long gullB = 0x0123456789ABCDEFULL;\n"
		"volatile unsigned long gulZ = 0;\n"
		"volatile long glZ = 0;\n"
		"volatile unsigned long long gullZ = 0;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tif (gulA % gulZ == 0x78) w |= 1;\n"
		"\tif (glA % glZ == -0x78) w |= 2;\n"
		"\tif (gullA / gullZ == 0xFFFFFFFFFFFFULL) w |= 4;\n"
		"\tif (gullB / gullZ == (unsigned long long)-1) w |= 8;\n"
		"\treturn w;\n"
		"}\n";
	static const char*	szMostNegative =
		"volatile int giMin = sizeof(int) == 2 ? (int)(-32767 - 1) : (int)(-2147483647L - 1);\n"
		"volatile long glMin = -2147483647L - 1;\n"
		"volatile long long gllMin = -9223372036854775807LL - 1;\n"
		"volatile int giM1 = -1;\n"
		"volatile long glM1 = -1;\n"
		"volatile long long gllM1 = -1;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tif (giMin / giM1 != giMin || giMin % giM1 != 0) w |= 1;\n"
		"\tif (glMin / glM1 != glMin || glMin % glM1 != 0) w |= 2;\n"
		"\tif (gllMin / gllM1 != gllMin || gllMin % gllM1 != 0) w |= 4;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(32767, TestCPPCallsRun(szByZero, TestCPPTarget65C64()));
	AssertInt(14823, TestCPPCallsRun(szByZero, TestCPPTargetW65C816()));
	AssertInt(8, TestCPPCallsRun(szByZeroWide, TestCPPTarget65C64()));
	AssertInt(15, TestCPPCallsRun(szByZeroWide, TestCPPTargetW65C816()));
	AssertInt(0, TestCPPCallsRun(szMostNegative, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szMostNegative, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, On the W65C816, without the assembly units: with
// softfloat.cpp compiled (TestCPP816Options' SetAssemblyUnits(false)), a
// conversion from an integer of 32 bits or fewer pushes it extended to 32
// bits: to a float at the plain label (_SoftFloatFromInt,
// _SoftFloatFromUnsigned), to a double at _SoftDoubleFromInt.ax, its result
// pointer in A and X.  Sign and zero extension both give the right value.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsSoftFloatWithoutAssembly(void)
{
	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	static const char*	szSource =
		"volatile signed char gc = -3;\n"
		"volatile short gs = -300;\n"
		"volatile unsigned char guc = 200;\n"
		"volatile unsigned short gus = 60000;\n"
		"volatile int gi = -20000;\n"
		"volatile long gl = -100000;\n"
		"volatile unsigned long gul = 3000000000UL;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tfloat f;\n"
		"\tdouble d;\n"
		"\tf = gc;\n"
		"\tif (f != -3.0f) w |= 1;\n"
		"\tf = gs;\n"
		"\tif (f != -300.0f) w |= 2;\n"
		"\tf = guc;\n"
		"\tif (f != 200.0f) w |= 4;\n"
		"\tf = gus;\n"
		"\tif (f != 60000.0f) w |= 8;\n"
		"\tf = gi;\n"
		"\tif (f != -20000.0f) w |= 16;\n"
		"\tf = gl;\n"
		"\tif (f != -100000.0f) w |= 32;\n"
		"\tf = gul;\n"
		"\tif (f != 3000000000.0f) w |= 64;\n"
		"\td = gus;\n"
		"\tif (d != 60000.0) w |= 128;\n"
		"\td = gc;\n"
		"\tif (d != -3.0) w |= 256;\n"
		"\treturn w;\n"
		"}\n";
	CChars				szListing;

	TestCPP816Options()->SetAssemblyUnits(false);
	AssertInt(0, TestCPP816RunListed(szSource, aszUnits, &szListing, NULL, 0));
	TestCPP816Options()->SetAssemblyUnits(true);
	AssertTrue(TestCPP816Calls(szListing.Text(), "_SoftFloatFromInt", ""));
	AssertFalse(TestCPP816Calls(szListing.Text(), "_SoftFloatFromInt", ".ax"));
	AssertTrue(TestCPP816Calls(szListing.Text(), "_SoftFloatFromUnsigned", ""));
	AssertTrue(TestCPP816Calls(szListing.Text(), "_SoftDoubleFromInt", ".ax"));
	AssertFalse(TestCPP816Calls(szListing.Text(), "_SoftFloatFromInt", ".dp"));
	szListing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, Counting zeros: assembly calls R816_Clz16 and R816_Ctz32
// with the value pushed (2 and 4 bytes) and pulls it after: the count in
// A.  The builtins give the same on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsZeroCountRoutines(void)
{
	static const char*	szSource =
		"int giClz;\n"
		"int giCtz;\n"
		"volatile unsigned int guiV = 0x00F0;\n"
		"volatile unsigned long gulV = 0x00010000;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"pea 0x00F0; jsl R816_Clz16; ply; sta [_giClz + 0]:24\\n\"\n"
		"\t\t\"pea 0x0001; pea 0; jsl R816_Ctz32; ply; ply; sta [_giCtz + 0]:24\");\n"
		"\tif (giClz != 8) w |= 1;\n"
		"\tif (giCtz != 16) w |= 2;\n"
		"#endif\n"
		"\tif (__builtin_clz(guiV) != (int)sizeof(int) * 8 - 8 || __builtin_ctzl(gulV) != 16) w |= 4;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, Packed BCD: assembly calls R816_BcdAdd with d, s, w and c
// pushed (c first) and removes the 12 bytes: 9999 9998 + 1 with a carry in
// is 0 with a carry out in A, and the decimal flag is clear after it.  The
// 65C64 has no BCD routines and returns 0.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsBcdRoutines(void)
{
	static const char*	szSource =
		"unsigned int gauD[2] = { 0x9998, 0x9999 };\n"
		"unsigned int gauS[2] = { 0x0001, 0x0000 };\n"
		"int giBcd;\n"
		"int giDecimal;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"pea 1; pea 2; pea _gauS >> 16; pea _gauS & 0xFFFF; pea _gauD >> 16; pea _gauD & 0xFFFF; jsl R816_BcdAdd; tay; tsc; clc; adc 12; tcs; tya; sta [_giBcd + 0]:24\\n\"\n"
		"\t\t\"php; php; pla; and 8; sta [_giDecimal + 0]:24\");\n"
		"\tif (giBcd != 1 || gauD[0] != 0 || gauD[1] != 0) w |= 1;\n"
		"\tif (giDecimal != 0) w |= 2;\n"
		"\tif (__builtin_bcd_add(gauD, gauS, 2, 0) != 0 || gauD[0] != 1) w |= 4;\n"
		"#endif\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, The 65C64's signed divides: assembly calls R_DivideSigned
// with the dividend in A and the divisor in B (-17 / 5: -3, remainder -2
// in B), and R_DivideSigned64 with both 64 bits wide.  The unit writes
// them because its C++ divides too.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsSignedDivideRoutines(void)
{
	static const char*	szSource =
		"volatile long glA = -17;\n"
		"volatile long glB = 5;\n"
		"volatile long long gllA = -17000000003LL;\n"
		"volatile long long gllB = 5;\n"
		"long long gllX = -17000000003LL;\n"
		"long long gllY = 5;\n"
		"long long gllQ;\n"
		"long long gllR;\n"
		"long glQ;\n"
		"long glR;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"#ifdef __65C64__\n"
		"\tasm(\n"
		"\t\t\"cpy A, -17; cpy B, 5; jsr R_DivideSigned; cpy [_glQ], A; cpy [_glR], B\\n\"\n"
		"\t\t\"wth A, 64; wth B, 64; cpy A, [_gllX]; cpy B, [_gllY]; jsr R_DivideSigned64; cpy [_gllQ], A; cpy [_gllR], B; wth A, 32; wth B, 32\");\n"
		"\tif (glQ != -3 || glR != -2) w |= 1;\n"
		"\tif (gllQ != -3400000000LL || gllR != -3) w |= 2;\n"
		"#endif\n"
		"\tif (glA / glB != -3 || glA % glB != -2 || gllA / gllB != -3400000000LL || gllA % gllB != -3) w |= 4;\n"
		"\treturn w;\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816()));
}


//////////////////////////////////////////////////////////////////////////
//
// runtime.md, On the W65C816: a frame operand entry changes nothing in its
// caller's frame but a 64 bit result's place.  Assembly makes a 64 byte
// direct page of its own filled with $A5, puts 7.5 and 2.0 at D + 23 and
// D + 31, fills the 600 bytes below S with $5A and calls
// _SoftDoubleDivide.dp with the result at D + 39: every other byte is as
// it was, the quotient is 3.75, and the routine used between 186 and 450
// bytes of the stack.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsSoftFloatFrame(void)
{
	static const char*	szSource =
		"double gd1 = 7.5;\n"
		"double gd2 = 2.0;\n"
		"volatile double gdV = 3.0;\n"
		"unsigned int gauFrame[32];\n"
		"int giDepth;\n"
		"int main(void)\n"
		"{\n"
		"\tint w = 0;\n"
		"\tint i;\n"
		"#ifdef __W65C816__\n"
		"\tasm(\n"
		"\t\t\"phd; tsc; sec; sbc 64; tcs; tcd\\n\"\n"
		"\t\t\"ldx 0\\nQF1:\\nlda 0xA5A5; sta [D + 1 + X]; inx; inx; cpx 64; bne QF1\\n\"\n"
		"\t\t\"lda [_gd1 + 0]:24; sta [D + 23]; lda [_gd1 + 2]:24; sta [D + 25]; lda [_gd1 + 4]:24; sta [D + 27]; lda [_gd1 + 6]:24; sta [D + 29]\\n\"\n"
		"\t\t\"lda [_gd2 + 0]:24; sta [D + 31]; lda [_gd2 + 2]:24; sta [D + 33]; lda [_gd2 + 4]:24; sta [D + 35]; lda [_gd2 + 6]:24; sta [D + 37]\\n\"\n"
		"\t\t\"ldx 300\\nQF2:\\npea 0x5A5A; dex; bne QF2\\n\"\n"
		"\t\t\"tsc; clc; adc 600; tcs\\n\"\n"
		"\t\t\"ldx 23; ldy 31; lda 39; jsl _SoftDoubleDivide.dp\\n\"\n"
		"\t\t\"tsc; sec; sbc 599; tax; ldy 0\\nQF4:\\nlda [0 + X]:24; cmp 0x5A5A; bne QF5; inx; inx; iny; iny; cpy 600; bne QF4\\nQF5:\\n\"\n"
		"\t\t\"tya; eor 0xFFFF; sec; adc 600; sta [_giDepth + 0]:24\\n\"\n"
		"\t\t\"ldx 0\\nQF3:\\nlda [D + 1 + X]; sta [_gauFrame + X]:24; inx; inx; cpx 64; bne QF3\\n\"\n"
		"\t\t\"tsc; clc; adc 64; tcs; pld\");\n"
		"\tdouble dResult;\n"
		"\t__builtin_memcpy(&dResult, &gauFrame[19], 8);\n"
		"\tfor (i = 0; i < 11; i++) { if (gauFrame[i] != 0xA5A5) w |= 1; }\n"
		"\tfor (i = 23; i < 32; i++) { if (gauFrame[i] != 0xA5A5) w |= 2; }\n"
		"\tunsigned int auD[8];\n"
		"\t__builtin_memcpy(auD, &gd1, 8);\n"
		"\t__builtin_memcpy(&auD[4], &gd2, 8);\n"
		"\tfor (i = 0; i < 8; i++) { if (gauFrame[11 + i] != auD[i]) w |= 4; }\n"
		"\tif (dResult != 3.75) w |= 8;\n"
		"\tif (gdV / 2.0 != 1.5) w |= 16;\n"
		"\tif (giDepth < 186 || giDepth > 450) w |= 32;\n"
		"\treturn w;\n"
		"#else\n"
		"\treturn 0;\n"
		"#endif\n"
		"}\n";

	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTarget65C64()));
	AssertInt(0, TestCPPCallsRun(szSource, TestCPPTargetW65C816(), TEST_CPP_CALLS_SOFT_FLOAT));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPCallsAndRuntime(void)
{
	BeginTests();

	TestCPPCallsCarryClearAtReturn();
	TestCPPCallsExceptionCarry();
	TestCPPCallsRuntimeFromAssembly();
	TestCPPCallsUnwoundBeforeTerminate();
	TestCPPCallsMainWithoutReturn();
	TestCPPCallsTemplateStaticOrder();
	TestCPPCallsUnitOrder();
	TestCPPCallsConstPerUnit();
	TestCPPCallsStartUpExceptions();
	TestCPPCallsAtExitDuringExit();
	TestCPPCallsQuickExit();
	TestCPPCallsExitFromConstructor();
	TestCPPCallsNarrowArguments();
	TestCPPCallsObjectResultAddress();
	TestCPPCallsFinalDirect();
	TestCPPCallsArgumentOrder();
	TestCPPCallsKeptRegisters();
	TestCPPCallsParameterLifetimes();
	TestCPPCallsDivideEdges();
	TestCPPCallsSoftFloatWithoutAssembly();
	TestCPPCallsZeroCountRoutines();
	TestCPPCallsBcdRoutines();
	TestCPPCallsSignedDivideRoutines();
	TestCPPCallsSoftFloatFrame();

	TestStatistics();
}
