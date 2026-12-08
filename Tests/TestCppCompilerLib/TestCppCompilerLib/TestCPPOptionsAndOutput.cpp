#include <stdio.h>
#include <string.h>
#ifdef _MSC_VER
#include <io.h>
#define TEST_CPP_OUTPUT_DUP(i)			_dup(i)
#define TEST_CPP_OUTPUT_DUP2(i, j)		_dup2(i, j)
#define TEST_CPP_OUTPUT_CLOSE(i)		_close(i)
#define TEST_CPP_OUTPUT_FILENO(pf)		_fileno(pf)
#else
#include <unistd.h>
#define TEST_CPP_OUTPUT_DUP(i)			dup(i)
#define TEST_CPP_OUTPUT_DUP2(i, j)		dup2(i, j)
#define TEST_CPP_OUTPUT_CLOSE(i)		close(i)
#define TEST_CPP_OUTPUT_FILENO(pf)		fileno(pf)
#endif // _MSC_VER
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "Assembler65Lib/Asm65Memory.h"
#include "AssemblerLib/AsmProfile.h"
#include "AssemblerLib/AsmDebugInfo.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompilerLib/CPPTarget.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"


//Options, diagnostics, extensions, debug records, listings and the back ends' passes, as the compiler's pages
//state them: rules no other test showed.


void	AssertIRRoundTrip(const char* szText);							//TestIR.cpp
void	AssertIRErrors(const char* szExpected, const char* szText);		//TestIR.cpp


//The most instructions a program here runs for: they are small.
#define TEST_CPP_OUTPUT_STEPS	2000000


//////////////////////////////////////////////////////////////////////////
//
// szSource compiled for pcTarget with pcOptions as one unit, Test.cpp, an
// object (not a program), with a line table if bLineTable: its assembly
// appended to pszAssembly, its errors to pszErrors and its warnings to
// pszWarnings (NULL for none).  szInclude, if given, is one more include
// directory, a system one if bSystem.  Returns whether it compiled.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOutputGenerate(CCPPTarget* pcTarget, CCPPCompileOptions* pcOptions, const char* szSource, CChars* pszAssembly, CChars* pszErrors, CChars* pszWarnings = NULL, bool bLineTable = false, const char* szInclude = NULL, bool bSystem = false)
{
	CCPP65Builder	cBuilder;
	bool			bResult;

	cBuilder.Init();
	TestCPP65AddIncludeDirectories(&cBuilder);
	if (szInclude)
	{
		cBuilder.GetBuild()->AddIncludeDirectory(szInclude, false, bSystem);
	}
	cBuilder.GetBuild()->SetTarget(pcTarget);
	*cBuilder.GetBuild()->GetOptions() = *pcOptions;
	cBuilder.GetBuild()->SetLineTable(bLineTable);
	cBuilder.GetBuild()->SetWarnings(pszWarnings);
	bResult = cBuilder.GetBuild()->Generate("Test.cpp", szSource, false, pszAssembly, pszErrors);
	cBuilder.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A program built as the conformance cases are: the start up, szSource
// (Test.cpp), szSecond if given (Second.cpp), Libc65's string routines,
// and, each linked only if the program uses it, Libc65's exceptions'
// runtime, its operator new and malloc.  pcOptions are its options;
// szInclude, if given, is one more include directory; with bLineTable it
// has a line table, and with szListings its listings are written there.
// Returns whether it built.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOutputLink(CCPP65Builder* pcBuilder, CCPPTarget* pcTarget, CCPPCompileOptions* pcOptions, const char* szSource, const char* szSecond = NULL, const char* szInclude = NULL, bool bLineTable = false, const char* szListings = NULL)
{
	static const char*	aszString65C64[] = { "Libc65/string.asm", NULL };
	static const char*	aszStringW65C816[] = { "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	static const char*	aszLibrary[] = { "Libc65", "exception.cpp", "Libc65", "stdlib.cpp", "Libc65", "string.cpp", "Libc65", "ctype.cpp", "Libc65", "new.cpp", "BaseLib", "TrueMallocator.cpp", NULL };
	static const char*	aszLibraryW65C816[] = { "BaseLib", "BankMallocator.cpp", "Libc65", "stdlibW65C816.asm", NULL };	//malloc's heap by banks.
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				szMissing;
	bool				bBuilt;
	size				i;

	pcBuilder->SetTarget(pcTarget);
	*pcBuilder->GetOptions() = *pcOptions;
	if (szListings)
	{
		pcBuilder->SetListingDirectory(szListings);
	}
	pcBuilder->SetLineTable(bLineTable);
	TestCPP65AddIncludeDirectories(pcBuilder);
	if (szInclude)
	{
		pcBuilder->AddIncludeDirectory(szInclude, false, false);
	}
	bBuilt = pcBuilder->AddStartUp();
	if (pcTarget == TestCPPTargetW65C816())
	{
		TestCPP65LibrariesDirectory(&szDirectory, "Libc65");
		szDirectory.Append("Libc65");
		cFileUtil.FullPath(&szDirectory);
		pcBuilder->AddMathTables(szDirectory.Text());
		szDirectory.Kill();
	}
	bBuilt &= pcBuilder->AddSource("Test.cpp", szSource);
	if (szSecond)
	{
		bBuilt &= pcBuilder->AddSource("Second.cpp", szSecond);
	}
	TestCPP65AddUnits(pcBuilder, (pcTarget == TestCPPTargetW65C816()) ? aszStringW65C816 : aszString65C64, pcTarget != TestCPPTargetW65C816());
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
	bBuilt &= pcBuilder->Link();
	AssertString("", pcBuilder->GetErrors());
	szMissing.Init();
	pcBuilder->GetMissingNames(&szMissing);
	AssertString("", szMissing.Text());
	bBuilt &= szMissing.Empty();
	szMissing.Kill();
	return bBuilt;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs a built program from reset.  Returns what main returned (16 bits,
// sign extended, on the W65C816), or -1000000 if it didn't stop with its
// stack where it started.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestCPPOutputRun(CCPP65Builder* pcBuilder, CCPPTarget* pcTarget)
{
	STestCPP65Run	sRun;
	CAsm65Memory	cMemory;
	CFastW65C816	cFast;
	int32			iResult;

	iResult = -1000000;
	if (pcTarget == TestCPPTarget65C64())
	{
		TestCPP65BeginBuilt(&sRun, pcBuilder);
		if ((TestCPP65Run(&sRun, TEST_CPP_OUTPUT_STEPS) < TEST_CPP_OUTPUT_STEPS) && (TestCPP65MPU(&sRun)->GetS() == CPP65_STACK_TOP))
		{
			iResult = (int32)TestCPP65MPU(&sRun)->GetA();
		}
		TestCPP65End(&sRun);
		return iResult;
	}

	cMemory.Init(ASM65_MEMORY_LOW_SIZE);
	cMemory.Load(pcBuilder->GetOutput());
	cMemory.InitFast65816(&cFast);
	cFast.Reset();
	if ((cFast.Run(TEST_CPP_OUTPUT_STEPS) < TEST_CPP_OUTPUT_STEPS) && cFast.IsStopped() && (cMemory.NumBadAccesses() == 0) && ((uint32)cFast.GetS() == TestCPPTargetW65C816()->GetStackTop()))
	{
		iResult = (int16)cFast.GetC();
	}
	cFast.Kill();
	cMemory.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szSource (and szSecond, a unit of its own, if given) built for pcTarget
// with pcOptions and run.  Returns what main returned, or -1000000 if it
// didn't build or stop.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestCPPOutputMain(CCPPTarget* pcTarget, CCPPCompileOptions* pcOptions, const char* szSource, const char* szSecond = NULL)
{
	CCPP65Builder	cBuilder;
	int32			iResult;

	iResult = -1000000;
	cBuilder.Init();
	if (TestCPPOutputLink(&cBuilder, pcTarget, pcOptions, szSource, szSecond))
	{
		iResult = TestCPPOutputRun(&cBuilder, pcTarget);
	}
	cBuilder.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The code of the function labelled szLabel in szAssembly, from its label
// to the next section, into pszDest (initialised here; empty if it isn't
// there).
//
//////////////////////////////////////////////////////////////////////////
static void TestCPPOutputFunction(CChars* pszDest, const char* szAssembly, const char* szLabel)
{
	CChars		szFind;
	const char*	szStart;
	const char*	szEnd;

	pszDest->Init();
	szFind.Init("\n");
	szFind.Append(szLabel);
	szFind.Append(":\n");
	szStart = strstr(szAssembly, szFind.Text());
	szFind.Kill();
	if (szStart)
	{
		szStart++;
		szEnd = strstr(szStart, "\t\t.section ");
		pszDest->Append(szStart, szEnd ? (int)(szEnd - szStart) : (int)strlen(szStart));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szAssembly's lines into pszDest (initialised here) without the ones a
// line table adds: .line, .fingerprint, the .d records, the __dbg labels,
// comments and empty lines.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPPOutputWithoutDebug(CChars* pszDest, const char* szAssembly)
{
	const char*	szLine;
	const char*	szEnd;
	const char*	szText;
	size		uiLength;

	pszDest->Init();
	for (szLine = szAssembly; *szLine != '\0'; szLine = (*szEnd == '\n') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szLine, '\n');
		if (!szEnd)
		{
			szEnd = szLine + strlen(szLine);
		}
		uiLength = (size)(szEnd - szLine);
		for (szText = szLine; (*szText == '\t') || (*szText == ' '); szText++)
		{
		}
		if ((szText == szEnd) || (*szText == ';') || (strncmp(szText, ".line ", 6) == 0) || (strncmp(szText, ".fingerprint ", 13) == 0) ||
			((szText[0] == '.') && (szText[1] == 'd') && (szText[2] >= 'a') && (szText[2] <= 'z')) || (strncmp(szText, "__dbg", 5) == 0))
		{
			continue;
		}
		pszDest->Append(szLine, (int)uiLength);
		pszDest->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szText written to szPath, its directory made first.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPPOutputWriteFile(const char* szDirectory, const char* szName, const char* szText)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szPath;

	cFileUtil.TouchDir(szDirectory);
	szPath.Init(szDirectory);
	szPath.Append(_FS_);
	szPath.Append(szName);
	cFile.Init(szText);
	AssertTrue(cFile.Write(szPath.Text()));
	cFile.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_trap and __builtin_unreachable both stop the processor where
// they are reached (stp, on both processors); __builtin_ia32_pause is no
// code at all: P is its store alone.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsTrapAndPause(void)
{
	static const char*	szSource =
		"int g;\n"
		"void T(void) { if (g == 3) { __builtin_trap(); } }\n"
		"void U(void) { if (g == 4) { __builtin_unreachable(); } }\n"
		"void P(void) { __builtin_ia32_pause(); g = 1; __builtin_ia32_pause(); }\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szFunction;

	cOptions = *GetDefaultCPPCompileOptions();

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_T__Fv");
	AssertTrue(szFunction.Contains("\t\tstp\n"));
	szFunction.Kill();
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_U__Fv");
	AssertTrue(szFunction.Contains("\t\tstp\n"));
	szFunction.Kill();
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_P__Fv");
	AssertTrue(szFunction.Contains("\t\t.relax\n\t\tlda 1\n\t\tsta [_g + 0]:24\n\t\trtl\n"));
	szFunction.Kill();
	szErrors.Kill();
	szAssembly.Kill();

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_T__Fv");
	AssertTrue(szFunction.Contains("\t\tstp\n"));
	szFunction.Kill();
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_U__Fv");
	AssertTrue(szFunction.Contains("\t\tstp\n"));
	szFunction.Kill();
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_P__Fv");
	AssertTrue(szFunction.Contains(":\n\t\tcpy [_g], 1\nL"));
	AssertFalse(szFunction.Contains("stp"));
	szFunction.Kill();
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_alloca, a __builtin_ name the compiler doesn't have, and a
// builtin given the wrong number of arguments are refused on both
// processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsRefusedBuiltins(void)
{
	static const char*	aszSources[] =
	{
		"int F(void) { char* p = (char*)__builtin_alloca(4); p[0] = 1; return p[0]; }\n",
		"int F(void) { return __builtin_bswap16(0x1234); }\n",
		"int F(void) { return __builtin_popcount(3, 4); }\n",
		NULL
	};
	static const char*	aszErrors[] = { "__builtin_alloca is not supported", "This builtin is not supported by the compiler yet", "The builtin takes one argument" };
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;
	size				j;

	cOptions = *GetDefaultCPPCompileOptions();
	for (j = 0; j < 2; j++)
	{
		for (i = 0; aszSources[i]; i++)
		{
			szAssembly.Init();
			szErrors.Init();
			AssertFalse(TestCPPOutputGenerate(apcTargets[j], &cOptions, aszSources[i], &szAssembly, &szErrors));
			AssertTrue(szErrors.Contains(aszErrors[i]));
			szErrors.Kill();
			szAssembly.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The floating point builtins' bits on both processors: positive
// infinities, a quiet NaN 0x7FF8000000000000 (0x7FC00000) and a signalling
// one 0x7FF4000000000000 (0x7FA00000); the string, a payload in g++, is
// ignored; each is a constant.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsFloatConstants(void)
{
	static const char*	szSource =
		"unsigned long long Bits(double d) { unsigned long long u; __builtin_memcpy(&u, &d, 8); return u; }\n"
		"unsigned long BitsF(float f) { unsigned long u; __builtin_memcpy(&u, &f, 4); return u; }\n"
		"constexpr double gdInf = __builtin_inf();\n"
		"int main(void)\n"
		"{\n"
		"	int r = 0;\n"
		"	r += (Bits(__builtin_huge_val()) == 0x7FF0000000000000ULL) * 1;\n"
		"	r += (Bits(__builtin_inf()) == 0x7FF0000000000000ULL) * 2;\n"
		"	r += (BitsF(__builtin_huge_valf()) == 0x7F800000UL) * 4;\n"
		"	r += (BitsF(__builtin_inff()) == 0x7F800000UL) * 8;\n"
		"	r += (Bits(__builtin_nan(\"\")) == 0x7FF8000000000000ULL) * 16;\n"
		"	r += (Bits(__builtin_nans(\"\")) == 0x7FF4000000000000ULL) * 32;\n"
		"	r += (BitsF(__builtin_nanf(\"\")) == 0x7FC00000UL) * 64;\n"
		"	r += (BitsF(__builtin_nansf(\"\")) == 0x7FA00000UL) * 128;\n"
		"	r += (Bits(__builtin_nan(\"5\")) == 0x7FF8000000000000ULL) * 256;\n"
		"	r += (Bits(gdInf) == 0x7FF0000000000000ULL) * 512;\n"
		"	return r;\n"
		"}\n";
	CCPPCompileOptions	cOptions;

	cOptions = *GetDefaultCPPCompileOptions();
	AssertInt(1023, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource));
	AssertInt(1023, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_offsetof refuses a bit-field, a member of a virtual base and
// an index that isn't a constant; Libc65's offsetof is a constant (in
// static_assert and an array's bound), its value the processor's.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsOffsetof(void)
{
	static const char*	aszSources[] =
	{
		"struct S { int a; int b : 3; };\nint F(void) { return (int)__builtin_offsetof(S, b); }\n",
		"struct B { int b; };\nstruct D : virtual B { int d; };\nint F(void) { return (int)__builtin_offsetof(D, b); }\n",
		"struct S { int a; int c[4]; };\nint F(void) { int i = 2; return (int)__builtin_offsetof(S, c[i]); }\n",
		NULL
	};
	static const char*	aszErrors[] = { "offsetof's member can't be a bit-field", "offsetof's member can't be in a virtual base", "its indexes constants" };
	static const char*	szLibc65 =
		"#include <stddef.h>\n"
		"struct S { char c; long l; short a[3]; };\n"
		"static_assert(offsetof(S, a) == offsetof(S, l) + sizeof(long), \"\");\n"
		"int ai[offsetof(S, l)];\n"
		"int main(void) { return sizeof(ai) / sizeof(int) * 10 + (int)offsetof(S, a[2]); }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;
	size				j;

	cOptions = *GetDefaultCPPCompileOptions();
	for (j = 0; j < 2; j++)
	{
		for (i = 0; aszSources[i]; i++)
		{
			szAssembly.Init();
			szErrors.Init();
			AssertFalse(TestCPPOutputGenerate(apcTargets[j], &cOptions, aszSources[i], &szAssembly, &szErrors));
			AssertTrue(szErrors.Contains(aszErrors[i]));
			szErrors.Kill();
			szAssembly.Kill();
		}
	}

	//l at 4 and a[2] at 12 on the 65C64; at 2 and 10 on the W65C816.
	AssertInt(4 * 10 + 12, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szLibc65));
	AssertInt(2 * 10 + 10, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szLibc65));
}


//////////////////////////////////////////////////////////////////////////
//
// __restrict on a local pointer and on a member is taken and ignored: the
// promise broken as TestCPP816Restrict breaks it, each read sees the
// stores (0x100), as without __restrict.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsRestrictIgnored(void)
{
	static const char*	szLocal =
		"int giWidth;\n"
		"unsigned char* volatile gpuMemory;\n"
		"int Sum(int n) { unsigned char* __restrict p = gpuMemory; int s = 0; for (int i = 0; i < n; i++) { p[i] = 0; s += giWidth; } return s; }\n"
		"int main(void) { gpuMemory = (unsigned char*)&giWidth; giWidth = 0x101; return Sum(3); }\n";
	static const char*	szMember =
		"int giWidth;\n"
		"struct S { unsigned char* __restrict p; };\n"
		"S gs;\n"
		"int Sum(int n) { int s = 0; for (int i = 0; i < n; i++) { gs.p[i] = 0; s += giWidth; } return s; }\n"
		"int main(void) { gs.p = (unsigned char*)&giWidth; giWidth = 0x101; return Sum(3); }\n";
	CCPPCompileOptions	cOptions;

	cOptions = *GetDefaultCPPCompileOptions();
	AssertInt(0x100, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szLocal));
	AssertInt(0x100, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szLocal));
	AssertInt(0x100, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szMember));
	AssertInt(0x100, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szMember));
}


//////////////////////////////////////////////////////////////////////////
//
// The other compilers' keywords: __int32 is the type of 4 bytes, int on
// the 65C64 and long on the W65C816; __int8, __int16 and __int64 are char,
// short and long long; the calling conventions are taken and ignored, a
// __stdcall function's address held by a __cdecl pointer.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsKeywords(void)
{
	static const char*	szSource =
		"template<class T, class U> struct Same { enum { V = 0 }; };\n"
		"template<class T> struct Same<T, T> { enum { V = 1 }; };\n"
		"int __cdecl Add(int a, int b) { return a + b; }\n"
		"int __stdcall Sub(int a, int b) { return a - b; }\n"
		"int __fastcall Mul(int a, int b) { return a * b; }\n"
		"int (__cdecl* gpf)(int, int) = Sub;\n"
		"int main(void)\n"
		"{\n"
		"	int r = 0;\n"
		"	r += Same<__int32, int>::V * 1;\n"
		"	r += Same<__int32, long>::V * 2;\n"
		"	r += Same<unsigned __int32, unsigned int>::V * 4;\n"
		"	r += Same<unsigned __int32, unsigned long>::V * 8;\n"
		"	r += (sizeof(__int32) == 4) * 16;\n"
		"	r += Same<__int8, char>::V * 32 + Same<__int16, short>::V * 64 + Same<__int64, long long>::V * 128;\n"
		"	r += (Add(2, 3) == 5 && gpf(7, 3) == 4 && Mul(2, 3) == 6) * 256;\n"
		"	return r;\n"
		"}\n";
	CCPPCompileOptions	cOptions;

	cOptions = *GetDefaultCPPCompileOptions();
	AssertInt(256 + 128 + 64 + 32 + 16 + 4 + 1, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource));
	AssertInt(256 + 128 + 64 + 32 + 16 + 8 + 2, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// asm("...") is a routine of its own after the unit's functions, its
// lines split at newlines and semicolons, called where the statement is:
// on the W65C816 it starts with A and X 16 bits wide and ends with rtl,
// on the 65C64 it ends with ret.  An asm declaration outside a function,
// and an asm with operands, are refused.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsAsm(void)
{
	static const char*	szSource =
		"int g;\n"
		"void Wait(void) { asm(\"nop; nop\\n\" \"nop\"); g = 2; }\n"
		"int main(void) { Wait(); return g; }\n";
	static const char*	szOutside = "asm(\"nop\");\nint F(void) { return 1; }\n";
	static const char*	szOperands = "int F(void) { int x = 1; asm(\"nop\" : \"=r\"(x)); return x; }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;

	cOptions = *GetDefaultCPPCompileOptions();
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains("\t\tjsl __asm0\n"));
	AssertTrue(szAssembly.Contains("__asm0:\n\t\t.width (A, X), 16\n\t\tnop\n\t\t nop\n\t\tnop\n\t\trtl\n"));
	szErrors.Kill();
	szAssembly.Kill();

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains("\t\tjsr __asm0\n"));
	AssertTrue(szAssembly.Contains("__asm0:\n\t\tnop\n\t\t nop\n\t\tnop\n\t\tret\n"));
	szErrors.Kill();
	szAssembly.Kill();

	for (i = 0; i < 2; i++)
	{
		AssertInt(2, TestCPPOutputMain(apcTargets[i], &cOptions, szSource));

		szAssembly.Init();
		szErrors.Init();
		AssertFalse(TestCPPOutputGenerate(apcTargets[i], &cOptions, szOutside, &szAssembly, &szErrors));
		AssertTrue(szErrors.Contains("This declaration is not supported by the compiler yet"));
		szErrors.Kill();
		szAssembly.Kill();

		szAssembly.Init();
		szErrors.Init();
		AssertFalse(TestCPPOutputGenerate(apcTargets[i], &cOptions, szOperands, &szAssembly, &szErrors));
		AssertTrue(szErrors.Contains("doesn't support yet"));
		szErrors.Kill();
		szAssembly.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// #pragma pack's forms and what each does to struct { char c; long l; }
// on each processor: pack(1), (2) and (4); pack() and the processor's
// alignment; push with a pack and without, pop, pop with nothing saved and
// pop's ignored number; __pragma(pack(1)) the same as #pragma pack(1);
// _Pragma("pack(1)") ignored; pack(8).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsPragmaPack(void)
{
	static const char*	szStructs =
		"struct A { char c; long l; };\n"
		"#pragma pack(1)\n"
		"struct B { char c; long l; };\n"
		"#pragma pack(2)\n"
		"struct C { char c; long l; };\n"
		"#pragma pack(4)\n"
		"struct D { char c; long l; };\n"
		"#pragma pack()\n"
		"struct E { char c; long l; };\n"
		"#pragma pack(push, 1)\n"
		"struct F { char c; long l; };\n"
		"#pragma pack(push)\n"
		"struct G { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct H { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct I { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct J { char c; long l; };\n"
		"#pragma pack(push, 2)\n"
		"#pragma pack(pop, 1)\n"
		"struct K { char c; long l; };\n"
		"__pragma(pack(1))\n"
		"struct L { char c; long l; };\n"
		"#pragma pack()\n"
		"_Pragma(\"pack(1)\")\n"
		"struct M { char c; long l; };\n"
		"#pragma pack(8)\n"
		"struct N { char c; long l; };\n"
		"#pragma pack()\n";
	static const char*	aszMains[] =
	{
		"int main(void) { return (int)(sizeof(A) + sizeof(B) * 10 + sizeof(C) * 100 + sizeof(D) * 1000); }\n",
		"int main(void) { return (int)(sizeof(E) + sizeof(F) * 10 + sizeof(G) * 100 + sizeof(H) * 1000); }\n",
		"int main(void) { return (int)(sizeof(I) + sizeof(J) * 10 + sizeof(K) * 100 + sizeof(L) * 1000); }\n",
		"int main(void) { return (int)(sizeof(M) + sizeof(N) * 10); }\n",
		NULL
	};
	static const int32	ai65C64[] = { 8658, 5558, 5888, 88 };
	static const int32	aiW65C816[] = { 6656, 5556, 5666, 66 };
	CCPPCompileOptions	cOptions;
	CChars				szSource;
	size				i;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; aszMains[i]; i++)
	{
		szSource.Init(szStructs);
		szSource.Append(aszMains[i]);
		AssertInt(ai65C64[i], TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource.Text()));
		AssertInt(aiW65C816[i], TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szSource.Text()));
		szSource.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// C sources (CCPPCompileOptions::mbCConversions) take what C++14 refuses
// and TestCPP816CConversions doesn't show: a value in braces that narrows,
// and a char array one shorter than its string, which drops the string's
// zero.  Without the option both are refused.  And what C refuses that C++
// takes: a bit-field wider than its type (C11 6.7.2.1 4), its own error
// the only one however its class is used; in C++ the rest of its width is
// padding ([class.bit] 1).  DifferentialFindings.txt 2.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsCSources(void)
{
	static const char*	szString = "char a[3] = \"abc\";\nint F(void) { return a[2]; }\n";
	static const char*	szNarrows = "int F(void) { int i = 300; char ac[] = { i }; return ac[0]; }\n";
	static const char*	szProgram =
		"char a[3] = \"abc\";\n"
		"int main(void) { int i = 300; char ac[] = { i }; return a[2] + (int)sizeof(a) * 1000 + ac[0]; }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	//Each: the source, C's one error, and what main returns in C++.
	static const char*	aszWide[] =
	{
		"struct S { int a : 99; int b; };\nstruct S g = {5, 2};\nint main(void) { return g.a + g.b; }\n",
		"Test.cpp (1, 20): A bit-field can't be wider than its type [99]\n", "7",
		"struct S { int a : 40; };\nstruct S g;\nstruct S f(void) { return g; }\nint main(void) { g.a = 3; return f().a; }\n",
		"Test.cpp (1, 20): A bit-field can't be wider than its type [40]\n", "3",
		"struct T { unsigned : 40; long f; } t[7];\nlong* p = &t[5].f;\nint main(void) { t[5].f = 9; return (int)*p; }\n",
		"Test.cpp (1, 23): A bit-field can't be wider than its type [40]\n", "9",
		NULL
	};
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;
	size				j;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		cOptions.mbCConversions = false;
		szAssembly.Init();
		szErrors.Init();
		AssertFalse(TestCPPOutputGenerate(apcTargets[i], &cOptions, szString, &szAssembly, &szErrors));
		AssertTrue(szErrors.Contains("The string has more characters, with its end, than the array has elements"));
		szErrors.Kill();
		szAssembly.Kill();
		szAssembly.Init();
		szErrors.Init();
		AssertFalse(TestCPPOutputGenerate(apcTargets[i], &cOptions, szNarrows, &szAssembly, &szErrors));
		AssertTrue(szErrors.Contains("The conversion could lose some of the value"));
		szErrors.Kill();
		szAssembly.Kill();

		//'c' (99), a's 3 bytes and 300 cut to a char (44).
		cOptions.mbCConversions = true;
		AssertInt(99 + 3000 + 44, TestCPPOutputMain(apcTargets[i], &cOptions, szProgram));

		for (j = 0; aszWide[j]; j += 3)
		{
			cOptions.mbCConversions = true;
			szAssembly.Init();
			szErrors.Init();
			AssertFalse(TestCPPOutputGenerate(apcTargets[i], &cOptions, aszWide[j], &szAssembly, &szErrors));
			AssertString(aszWide[j + 1], szErrors.Text());
			szErrors.Kill();
			szAssembly.Kill();
			cOptions.mbCConversions = false;
			AssertInt(atoi(aszWide[j + 2]), TestCPPOutputMain(apcTargets[i], &cOptions, aszWide[j]));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The attributes that change what the compiler makes, and the rest that
// don't.  used, in each spelling, links a global nothing names, so its
// constructor runs; without it the global goes.  weak makes a function's
// label .weak, and a definition in another unit takes its place, whether
// the function is called through a pointer or directly: a weak function
// is never inlined, nor its body taken to say what a call does.  packed,
// aligned, align, section, always_inline, nodiscard and an unknown one
// change nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExtensionsAttributes(void)
{
	static const char*	aszUsed[] = { "__attribute__((used)) ", "[[gnu::used]] ", "__declspec(__used__) ", "", NULL };
	static const char*	szRegisters =
		"int giCount;\n"
		"struct Reg { Reg(void) { giCount += 5; } };\n";
	static const char*	szWeak =
		"__attribute__((weak)) int Pick(void) { return 1; }\n"
		"int (* volatile gpfPick)(void) = Pick;\n"
		"int main(void) { return gpfPick(); }\n";
	static const char*	szWeakCalled =
		"__attribute__((weak)) int Pick(void) { return 1; }\n"
		"__attribute__((weak)) int Count(int* p) { return *p; }\n"
		"int main(void) { int i = 2; int r = Pick() + Count(&i) * 10; return r + i * 100; }\n";
	static const char*	szStrong = "int Pick(void) { return 4; }\n";
	static const char*	szStrongBoth =
		"int Pick(void) { return 4; }\n"
		"int Count(int* p) { *p = 5; return 3; }\n";
	static const char*	szIgnored =
		"struct Plain { char c; long l; };\n"
		"struct __attribute__((packed)) P { char c; long l; };\n"
		"struct Q { char c; long l; } __attribute__((aligned(16)));\n"
		"struct __declspec(align(16)) R { char c; long l; };\n"
		"struct S { char c; __attribute__((aligned(8))) long l; };\n"
		"__attribute__((section(\".mine\"), always_inline)) inline int F(void) { return 2; }\n"
		"[[nodiscard]] int G(void) { return 3; }\n"
		"int H(void) __attribute__((unknown_thing(1, 2)));\n"
		"int H(void) { return 4; }\n"
		"int main(void)\n"
		"{\n"
		"	int r = 0;\n"
		"	r += (sizeof(P) == sizeof(Plain)) * 1;\n"
		"	r += (sizeof(Q) == sizeof(Plain) && alignof(Q) == alignof(Plain)) * 2;\n"
		"	r += (sizeof(R) == sizeof(Plain) && alignof(R) == alignof(Plain)) * 4;\n"
		"	r += (sizeof(S) == sizeof(Plain)) * 8;\n"
		"	r += (F() + G() + H() == 9) * 16;\n"
		"	return r;\n"
		"}\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szSource;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;
	size				j;

	cOptions = *GetDefaultCPPCompileOptions();
	for (j = 0; j < 2; j++)
	{
		for (i = 0; aszUsed[i]; i++)
		{
			szSource.Init(szRegisters);
			szSource.Append(aszUsed[i]);
			szSource.Append("Reg gcReg;\nint main(void) { return giCount; }\n");
			AssertInt((aszUsed[i][0] != '\0') ? 5 : 0, TestCPPOutputMain(apcTargets[j], &cOptions, szSource.Text()));
			szSource.Kill();
		}

		szAssembly.Init();
		szErrors.Init();
		AssertTrue(TestCPPOutputGenerate(apcTargets[j], &cOptions, szWeak, &szAssembly, &szErrors));
		AssertTrue(szAssembly.Contains("\t\t.weak _Pick__Fv\n"));
		szErrors.Kill();
		szAssembly.Kill();
		AssertInt(1, TestCPPOutputMain(apcTargets[j], &cOptions, szWeak));
		AssertInt(4, TestCPPOutputMain(apcTargets[j], &cOptions, szWeak, szStrong));
		AssertInt(221, TestCPPOutputMain(apcTargets[j], &cOptions, szWeakCalled));
		AssertInt(534, TestCPPOutputMain(apcTargets[j], &cOptions, szWeakCalled, szStrongBoth));

		AssertInt(31, TestCPPOutputMain(apcTargets[j], &cOptions, szIgnored));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// __cpp_exceptions is 199711 with exceptions, and isn't defined without
// them, on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsExceptionsMacro(void)
{
	static const char*	szDefined = "static_assert(__cpp_exceptions == 199711, \"\");\nint F(void) { return 1; }\n";
	static const char*	szUndefined = "#ifdef __cpp_exceptions\n#error defined\n#endif\nint F(void) { return 1; }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	size				i;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		cOptions.mbExceptions = true;
		szAssembly.Init();
		szErrors.Init();
		AssertTrue(TestCPPOutputGenerate(apcTargets[i], &cOptions, szDefined, &szAssembly, &szErrors));
		AssertString("", szErrors.Text());
		szErrors.Kill();
		szAssembly.Kill();

		cOptions.mbExceptions = false;
		szAssembly.Init();
		szErrors.Init();
		AssertTrue(TestCPPOutputGenerate(apcTargets[i], &cOptions, szUndefined, &szAssembly, &szErrors));
		AssertString("", szErrors.Text());
		szErrors.Kill();
		szAssembly.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// PreferSize: a function bigger than its call (Mid) is inlined preferring
// speed and called preferring size; a memcpy of 16 bytes is copied in
// place preferring speed and is a call of memcpy preferring size, one of 8
// bytes in place either way.  On the 65C64 a division by a constant is a
// multiply preferring speed, and the runtime's division preferring size.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsPreferSize(void)
{
	static const char*	szSource =
		"int Mid(int a, int b, int c) { return (a + b) ^ (a - c) ^ (b & c); }\n"
		"int Caller(int x, int y) { return Mid(x, y, 7) + 1; }\n"
		"struct SBytes16 { char ac[16]; };\n"
		"struct SBytes8 { char ac[8]; };\n"
		"void Copy16(SBytes16* pd, const SBytes16* ps) { __builtin_memcpy(pd, ps, 16); }\n"
		"void Copy8(SBytes8* pd, const SBytes8* ps) { __builtin_memcpy(pd, ps, 8); }\n"
		"unsigned short HDiv10(unsigned short x) { return x / 10; }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szFunction;
	size				i;
	size				j;
	bool				bSize;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			bSize = j == 1;
			cOptions.mePrefer = bSize ? CPPP_Size : CPPP_Speed;
			szAssembly.Init();
			szErrors.Init();
			AssertTrue(TestCPPOutputGenerate(apcTargets[i], &cOptions, szSource, &szAssembly, &szErrors));
			AssertString("", szErrors.Text());

			TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Caller__Fii");
			AssertFalse(szFunction.Empty());
			AssertBool(bSize, szFunction.Contains("_Mid__Fiii"));
			szFunction.Kill();
			TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Copy16__FPC8SBytes16PKC8SBytes16");
			AssertBool(bSize, szFunction.Contains("_memcpy"));
			szFunction.Kill();
			TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Copy8__FPC7SBytes8PKC7SBytes8");
			AssertFalse(szFunction.Empty());
			AssertFalse(szFunction.Contains("_memcpy"));
			szFunction.Kill();
			if (apcTargets[i] == TestCPPTarget65C64())
			{
				TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_HDiv10__Ft");
				AssertBool(bSize, szFunction.Contains("R_DivideSigned"));
				AssertBool(!bSize, szFunction.Contains("\t\tmul\n"));
				szFunction.Kill();
			}
			szErrors.Kill();
			szAssembly.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// mbPrintIR writes each function's IR to stderr as it is compiled
// ("Function 1", its IR, "Function 2" ...), and changes no code; without
// it nothing is written.  stderr is a file while the unit compiles.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsPrintIR(void)
{
	static const char*	szSource =
		"__attribute__((noinline)) int Twice(int a) { return a + a; }\n"
		"int Four(int a) { return Twice(Twice(a)); }\n";
	static const char*	szFile = "Output" _FS_ "OptionsPrintIR.txt";
	CCPPCompileOptions	cOptions;
	CChars				aszAssembly[2];
	CChars				szErrors;
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	FILE*				pf;
	int					iSaved;
	size				i;

	cFileUtil.TouchDir("Output");
	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		cOptions.mbPrintIR = i == 1;
		fflush(stderr);
		pf = fopen(szFile, "wb");
		AssertNotNull(pf);
		if (!pf)
		{
			if (i == 1)
			{
				aszAssembly[0].Kill();
			}
			return;
		}
		iSaved = TEST_CPP_OUTPUT_DUP(2);
		TEST_CPP_OUTPUT_DUP2(TEST_CPP_OUTPUT_FILENO(pf), 2);
		fclose(pf);

		aszAssembly[i].Init();
		szErrors.Init();
		AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &aszAssembly[i], &szErrors));
		AssertString("", szErrors.Text());
		szErrors.Kill();

		fflush(stderr);
		TEST_CPP_OUTPUT_DUP2(iSaved, 2);
		TEST_CPP_OUTPUT_CLOSE(iSaved);

		cFile.Init();
		AssertTrue(cFile.Read(szFile));
		AssertBool(i == 1, (cFile.Text() != NULL) && (strstr(cFile.Text(), "Function 1\n") != NULL));
		AssertBool(i == 1, (cFile.Text() != NULL) && (strstr(cFile.Text(), "Function 2\n") != NULL));
		cFile.Kill();
	}
	AssertString(aszAssembly[0].Text(), aszAssembly[1].Text());
	aszAssembly[1].Kill();
	aszAssembly[0].Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// muiFunctionLimit: only a unit's first so many function bodies are
// written; each after them is refused as C++ the compiler doesn't support.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsFunctionLimit(void)
{
	static const char*	szSource =
		"int One(int a) { return a + 1; }\n"
		"int Two(int a) { return a * 2; }\n"
		"int Three(int a) { return a - 3; }\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CArrayChars			aszLines;
	size				i;
	int					iUnsupported;

	cOptions = *GetDefaultCPPCompileOptions();
	AssertTrue(cOptions.muiFunctionLimit == CPP_NO_FUNCTION_LIMIT);

	cOptions.muiFunctionLimit = 1;
	szAssembly.Init();
	szErrors.Init();
	AssertFalse(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors));
	aszLines.Init();
	szErrors.SplitLines(&aszLines);
	iUnsupported = 0;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (aszLines.Get(i)->Contains("compiler doesn't support yet"))
		{
			iUnsupported++;
		}
	}
	AssertInt(2, iUnsupported);
	aszLines.Kill();
	szErrors.Kill();
	szAssembly.Kill();

	cOptions.muiFunctionLimit = 3;
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles szSource for the 65C64 with template instances limited to
// uiDepth deep; true if it compiles, its errors in pszErrors.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOptionsInstantiates(size uiDepth, const char* szSource, CChars* pszErrors)
{
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	bool				bResult;

	cOptions = *GetDefaultCPPCompileOptions();
	cOptions.muiInstantiationDepth = uiDepth;
	szAssembly.Init();
	pszErrors->Init();
	bResult = TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, pszErrors);
	szAssembly.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Template instances may need one another 1024 deep by default; a build may
// set another limit.  Past it the instance isn't made, with an error naming
// the chain that needed it: the nearest eight and the first.  An
// instantiation that never ends, a class deriving from its next instance or
// a function calling its next, then stops.  [temp.inst] 17
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsInstantiationDepth(void)
{
	static const char*	szEnds = "template<int N> struct E : E<N - 1> { };\ntemplate<> struct E<0> { int v; };\nE<20> e;\n";
	static const char*	szBases = "template<int N> struct D : D<N + 1> { };\nD<0> d;\n";
	static const char*	szCalls = "template<int N> int F() { return F<N + 1>() + 1; }\nint G() { return F<0>(); }\n";
	static const char*	szMembers = "template<int N> struct M { struct In { int H() { return M<N + 1>::In().H(); } }; };\nint G() { return M<0>::In().H(); }\n";
	CChars				szErrors;

	AssertSize(1024, GetDefaultCPPCompileOptions()->muiInstantiationDepth);

	AssertTrue(TestCPPOptionsInstantiates(21, szEnds, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	AssertFalse(TestCPPOptionsInstantiates(20, szEnds, &szErrors));
	AssertTrue(szErrors.Contains("Template instances need one another more than 20 deep (the instantiation depth option): an instance of E, needed by E<1>, needed by E<2>, "));
	AssertTrue(szErrors.Contains(", needed by E<8>, ..., needed by E<20>"));
	szErrors.Kill();

	AssertFalse(TestCPPOptionsInstantiates(10, szBases, &szErrors));
	AssertTrue(szErrors.Contains("more than 10 deep (the instantiation depth option): an instance of D, needed by D<9>, needed by D<8>, "));
	AssertTrue(szErrors.Contains(", ..., needed by D<0>"));
	szErrors.Kill();
	AssertFalse(TestCPPOptionsInstantiates(1024, szBases, &szErrors));
	AssertTrue(szErrors.Contains("more than 1024 deep"));
	szErrors.Kill();

	AssertFalse(TestCPPOptionsInstantiates(10, szCalls, &szErrors));
	AssertTrue(szErrors.Contains("more than 10 deep (the instantiation depth option): an instance of F, needed by "));
	szErrors.Kill();
	AssertFalse(TestCPPOptionsInstantiates(1024, szCalls, &szErrors));
	AssertTrue(szErrors.Contains("more than 1024 deep"));
	szErrors.Kill();

	AssertFalse(TestCPPOptionsInstantiates(10, szMembers, &szErrors));
	AssertTrue(szErrors.Contains("more than 10 deep (the instantiation depth option): an instance of M, needed by "));
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The constant limits: 1,048,576 full-expressions and 512 constexpr calls
// deep by default, and a build that sets lower ones gives up sooner.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsConstantLimits(void)
{
	static const char*	szDeep = "constexpr int deep(int n) { return n == 0 ? 0 : 1 + deep(n - 1); }\n";
	static const char*	szCount = "constexpr int Count(int n) { int s = 0; for (int i = 0; i < n; i++) { s += i & 1; } return s; }\n";
	CCPPCompileOptions	cOptions;
	CChars				szSource;
	CChars				szAssembly;
	CChars				szErrors;

	AssertSize(1048576, GetDefaultCPPCompileOptions()->muiConstantSteps);
	AssertSize(512, GetDefaultCPPCompileOptions()->muiConstantDepth);

	cOptions = *GetDefaultCPPCompileOptions();
	cOptions.muiConstantDepth = 10;
	szSource.Init(szDeep);
	szSource.Append("char a[deep(5)];\n");
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource.Text(), &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szAssembly.Kill();
	szSource.Kill();
	szSource.Init(szDeep);
	szSource.Append("char a[deep(20)];\n");
	szAssembly.Init();
	szErrors.Init();
	AssertFalse(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource.Text(), &szAssembly, &szErrors));
	AssertTrue(szErrors.Contains("Its calls go too deep to be worked out"));
	szErrors.Kill();
	szAssembly.Kill();
	szSource.Kill();

	cOptions = *GetDefaultCPPCompileOptions();
	cOptions.muiConstantSteps = 1000;
	szSource.Init(szCount);
	szSource.Append("char a[Count(100)];\n");
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource.Text(), &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szAssembly.Kill();
	szSource.Kill();
	szSource.Init(szCount);
	szSource.Append("char a[Count(1000)];\n");
	szAssembly.Init();
	szErrors.Init();
	AssertFalse(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource.Text(), &szAssembly, &szErrors));
	AssertTrue(szErrors.Contains("It takes too long to work out"));
	szErrors.Kill();
	szAssembly.Kill();
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No pragma turns a warning off: #pragma warning, #pragma GCC diagnostic
// and a pragma no compiler knows are ignored, without a word, and the
// deprecated function is still warned of.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDiagnosticsPragmas(void)
{
	static const char*	szSource =
		"#pragma warning(disable: 4996)\n"
		"#pragma GCC diagnostic ignored \"-Wdeprecated-declarations\"\n"
		"#pragma totally_unknown_thing(1)\n"
		"[[deprecated]] int Old(void) { return 1; }\n"
		"int F(void) { return Old(); }\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szWarnings;

	cOptions = *GetDefaultCPPCompileOptions();
	szAssembly.Init();
	szErrors.Init();
	szWarnings.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors, &szWarnings));
	AssertString("", szErrors.Text());
	AssertTrue(szWarnings.Contains("The function is deprecated"));
	AssertFalse(szWarnings.ContainsIgnoreCase("pragma"));
	szWarnings.Kill();
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The warning for a template's instance written out where a class is its
// name is given in the program's own code but not in a system header's:
// the same header in a system include directory gives one warning (the
// unit's), in a plain one two.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDiagnosticsSystemHeaderNames(void)
{
	static const char*	szHeader =
		"template<class M> class CTankTemplate { public: M mcGauge; int miLevel; CTankTemplate(void) { miLevel = 0; } };\n"
		"class CGauge { public: int miMark; };\n"
		"class CTank : public CTankTemplate<CGauge> { public: CTank(void) : CTankTemplate<CGauge>() {} };\n"
		"inline int HeaderLevel(CTankTemplate<CGauge>* pcTank) { return pcTank->miLevel; }\n";
	static const char*	szSource =
		"#include <Tank.h>\n"
		"int Level(CTankTemplate<CGauge>* pcTank) { return HeaderLevel(pcTank) + pcTank->miLevel; }\n";
	static const char*	szDirectory = "Output" _FS_ "OptionsAndOutputSystem";
	CCPPCompileOptions	cOptions;
	CFileUtil			cFileUtil;
	CChars				szFull;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szWarnings;
	const char*			sz;
	int					iCount;
	size				i;

	cFileUtil.RemoveDir(szDirectory);
	TestCPPOutputWriteFile(szDirectory, "Tank.h", szHeader);
	szFull.Init(szDirectory);
	cFileUtil.FullPath(&szFull);

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		szAssembly.Init();
		szErrors.Init();
		szWarnings.Init();
		AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors, &szWarnings, false, szFull.Text(), i == 0));
		AssertString("", szErrors.Text());
		iCount = 0;
		for (sz = strstr(szWarnings.Text(), "has the name CTank"); sz; sz = strstr(sz + 1, "has the name CTank"))
		{
			iCount++;
		}
		AssertInt((i == 0) ? 1 : 2, iCount);
		szWarnings.Kill();
		szErrors.Kill();
		szAssembly.Kill();
	}
	szFull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The line table changes no code: a unit compiled with it and without,
// on both processors, is the same once .line, .fingerprint, the .d
// records and the __dbg labels are taken out.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDebugLineTableChangesNoCode(void)
{
	static const char*	szSource =
		"int Steps(int n) { int k = 0; while (n != 1) { n = (n & 1) ? 3 * n + 1 : n / 2; k++; } return k; }\n"
		"int Pick(int a, int b) { int c = a; if (b > a) { c = b; } c = c * 2; return c; }\n"
		"struct S { int a; long b; };\n"
		"static int Inl(S* p) { return p->a + (int)p->b; }\n"
		"int giTotal;\n"
		"int Run(void) { S s = { 2, 3 }; int s2 = 0; for (int i = 1; i <= 100; i++) { s2 += i; } giTotal = s2; return Steps(27) + Pick(3, 4) + Inl(&s); }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CChars				szWith;
	CChars				szWithout;
	CChars				szErrors;
	CChars				szStrippedWith;
	CChars				szStrippedWithout;
	size				i;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		szWith.Init();
		szWithout.Init();
		szErrors.Init();
		AssertTrue(TestCPPOutputGenerate(apcTargets[i], &cOptions, szSource, &szWith, &szErrors, NULL, true));
		AssertTrue(TestCPPOutputGenerate(apcTargets[i], &cOptions, szSource, &szWithout, &szErrors, NULL, false));
		AssertString("", szErrors.Text());
		AssertTrue(szWith.Contains(".line "));
		AssertFalse(szWithout.Contains(".line "));
		TestCPPOutputWithoutDebug(&szStrippedWith, szWith.Text());
		TestCPPOutputWithoutDebug(&szStrippedWithout, szWithout.Text());
		AssertString(szStrippedWithout.Text(), szStrippedWith.Text());
		szStrippedWithout.Kill();
		szStrippedWith.Kill();
		szErrors.Kill();
		szWithout.Kill();
		szWith.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the linker makes of the units' records: a line 0 at the end of a
// placed section with lines; no record of a function it left out
// (Unused); and a type kept once by its key, the instance SBox<int>, only
// declared where Test.cpp described it, replaced by Second.cpp's full
// description.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDebugLinkedRecords(void)
{
	static const char*	szHeader =
		"template<class T> struct SBox { T t; long l; };\n"
		"int First(SBox<int>* ps);\n"
		"int Second(void);\n";
	static const char*	szSource =
		"#include \"Box.h\"\n"
		"__attribute__((noinline)) int First(SBox<int>* ps) { return ps != 0; }\n"
		"int Unused(int i) { return i * 7 + 1; }\n"
		"int main(void) { return Second(); }\n";
	static const char*	szSecond =
		"#include \"Box.h\"\n"
		"int Second(void) { SBox<int> s; s.t = 1; s.l = 2; return First(&s) + s.t; }\n";
	static const char*	szDirectory = "Output" _FS_ "OptionsAndOutputDebug";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions		cOptions;
	CCPP65Builder			cBuilder;
	CFileUtil				cFileUtil;
	CChars					szFull;
	CAsmDebugRecords*		pcRecords;
	CAsmLineTable*			pcLines;
	SAsmDebugFunction*		psFirst;
	SAsmDebugFunction*		psFunction;
	SAsmDebugType*			psType;
	SAsmLineEntry*			psLine;
	size					i;
	size					j;
	int						iKeys;
	bool					bEnd;

	cFileUtil.RemoveDir(szDirectory);
	TestCPPOutputWriteFile(szDirectory, "Box.h", szHeader);
	szFull.Init(szDirectory);
	cFileUtil.FullPath(&szFull);

	cOptions = *GetDefaultCPPCompileOptions();
	for (j = 0; j < 2; j++)
	{
		cBuilder.Init();
		AssertTrue(TestCPPOutputLink(&cBuilder, apcTargets[j], &cOptions, szSource, szSecond, szFull.Text(), true));
		pcRecords = cBuilder.GetDebugInfo()->GetRecords();
		pcLines = cBuilder.GetDebugInfo()->GetLines();

		psFirst = NULL;
		for (i = 0; i < pcRecords->NumFunctions(); i++)
		{
			psFunction = pcRecords->GetFunction(i);
			AssertFalse(psFunction->szName.Equals("Unused"));
			if (psFunction->szName.Equals("First"))
			{
				psFirst = psFunction;
			}
		}
		AssertNotNull(psFirst);
		if (psFirst)
		{
			AssertNotNull(pcLines->FindLine(psFirst->uiEnd - 1));
			bEnd = false;
			for (i = 0; i < pcLines->NumLines(); i++)
			{
				psLine = pcLines->GetLine(i);
				bEnd |= (psLine->uiAddress == psFirst->uiEnd) && (psLine->uiLine == 0);
			}
			AssertTrue(bEnd);
		}

		psType = pcRecords->FindType("SBox<int>@Box.h(1)");
		AssertNotNull(psType);
		if (psType)
		{
			AssertInt(0, psType->uiFlags & ADTF_Incomplete);
			AssertInt(2, (int)psType->uiNumMembers);
			AssertInt((apcTargets[j] == TestCPPTargetW65C816()) ? 6 : 8, (int)psType->uiBytes);
		}
		iKeys = 0;
		for (i = 0; i < pcRecords->NumTypes(); i++)
		{
			iKeys += pcRecords->GetType((uint32)i)->szKey.Equals("SBox<int>@Box.h(1)") ? 1 : 0;
		}
		AssertInt(1, iKeys);
		cBuilder.Kill();
	}
	szFull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A listing's comments have the file's own name and lines: #line changes
// __LINE__ but not them.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPListingLineDirective(void)
{
	static const char*	szSource =
		"#line 100 \"Other.cpp\"\n"
		"int giX;\n"
		"int main(void) { giX = 3;\n"
		"return giX + __LINE__; }\n";
	static const char*	szDirectory = "Output" _FS_ "OptionsAndOutputListing";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPPCompileOptions	cOptions;
	CCPP65Builder		cBuilder;
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	size				i;

	cOptions = *GetDefaultCPPCompileOptions();
	for (i = 0; i < 2; i++)
	{
		cFileUtil.RemoveDir(szDirectory);
		cFileUtil.TouchDir(szDirectory);
		cBuilder.Init();
		AssertTrue(TestCPPOutputLink(&cBuilder, apcTargets[i], &cOptions, szSource, NULL, NULL, false, szDirectory));
		AssertInt(3 + 102, TestCPPOutputRun(&cBuilder, apcTargets[i]));
		cBuilder.Kill();

		cFile.Init();
		AssertTrue(cFile.Read("Output" _FS_ "OptionsAndOutputListing" _FS_ "Test.lst"));
		AssertTrue((cFile.Text() != NULL) && (strstr(cFile.Text(), "\t\t; Test.cpp(3): int main(void) { giX = 3;\n") != NULL));
		AssertTrue((cFile.Text() != NULL) && (strstr(cFile.Text(), "\t\t; Test.cpp(4): return giX + __LINE__; }\n") != NULL));
		AssertTrue((cFile.Text() != NULL) && (strstr(cFile.Text(), "Other.cpp") == NULL));
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The profile file read and written back: each record's fields, lines and
// call sites sorted as text, a function of no calls and no cycles not
// written; an older profile's four field line read as a function with no
// lines; a function read again with another hash replaces what was held,
// lines too, and with the same hash adds to it.  Each function's cycles
// with its callees' (total) and the call tree (tree, by depth: a node
// deeper than one below the last is left out) are read and written too;
// a function's code changed leaves its tree nodes and those under them
// counting nothing (NextIDEWork.txt item 17, step 1).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPListingProfileFile(void)
{
	static const char*	szFirst =
		"cycles 1000\n"
		"function _F__Fi 3 5 1 abc 1700000000 600\n"
		"total 750\n"
		"line 4 5 20 80 10 /Src/F.cpp\n"
		"line 10 5 15 60 0 /Src/F.cpp\n"
		"callsite 12 5 600 _F__Fi /Src/Main.cpp\n"
		"_Old 7 2 0\n"
		"_None 0 0 0\n"
		"tree 0 1 990 40 _main\n"
		"tree 1 5 750 600 _F__Fi\n"
		"tree 2 5 150 150 _G__Fv\n"
		"tree 1 2 200 200 _Old\n"
		"tree 3 1 1 1 _Lost\n";
	static const char*	szWritten =
		"cycles 1000\n"
		"function _F__Fi 3 5 1 abc 1700000000 600\n"
		"total 750\n"
		"line 10 5 15 60 0 /Src/F.cpp\n"
		"line 4 5 20 80 10 /Src/F.cpp\n"
		"function _Old 7 2 0 0 0 0\n"
		"callsite 12 5 600 _F__Fi /Src/Main.cpp\n"
		"tree 0 1 990 40 _main\n"
		"tree 1 5 750 600 _F__Fi\n"
		"tree 2 5 150 150 _G__Fv\n"
		"tree 1 2 200 200 _Old\n";
	static const char*	szChanged =
		"function _F__Fi 0 1 0 def 1700000100 50\n"
		"line 4 1 2 3 0 /Src/F.cpp\n";
	static const char*	szDirectory = "Output" _FS_ "OptionsAndOutputProfile";
	CAsmProfile				cProfile;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	SAsmFunctionProfile*	psFunction;
	SAsmLineProfile*		psLine;
	SAsmCallSiteProfile*	psCallSite;
	SAsmCallTreeNode*		psNode;
	int32					iNode;

	cFileUtil.RemoveDir(szDirectory);
	TestCPPOutputWriteFile(szDirectory, "First.txt", szFirst);
	TestCPPOutputWriteFile(szDirectory, "Changed.txt", szChanged);

	cProfile.Init();
	AssertTrue(cProfile.Read("Output" _FS_ "OptionsAndOutputProfile" _FS_ "First.txt"));
	AssertLong(1000, (int64)cProfile.NumCycles());
	psFunction = cProfile.Get("_F__Fi");
	AssertNotNull(psFunction);
	if (psFunction)
	{
		AssertLong(3, (int64)psFunction->ulliDirectPage);
		AssertLong(5, (int64)psFunction->ulliCalls);
		AssertTrue(psFunction->bRecursive);
		AssertIntHex(0xABC, psFunction->uiHash);
		AssertLong(1700000000, psFunction->iTime);
		AssertLong(600, (int64)psFunction->ulliCycles);
		AssertLong(750, (int64)psFunction->ulliTotalCycles);
	}

	//The call tree: a node's depth gives its parent; one deeper than a level below the last is left out.
	iNode = cProfile.FindTreePath("_main _F__Fi _G__Fv");
	AssertTrue(iNode > 0);
	psNode = (iNode > 0) ? cProfile.GetTreeNode((uint32)iNode) : NULL;
	AssertLong(5, psNode ? (int64)psNode->ulliCalls : 0);
	AssertLong(150, psNode ? (int64)psNode->ulliCycles : 0);
	AssertLong(150, psNode ? (int64)psNode->ulliOwnCycles : 0);
	AssertTrue(cProfile.FindTreePath("_main _Old") > 0);
	AssertLong(-1, cProfile.FindTreePath("_main _F__Fi _G__Fv _Lost"));
	AssertLong(-1, cProfile.FindTreePath("_main _Old _Lost"));

	psLine = cProfile.GetLine("_F__Fi", "/Src/F.cpp", 4);
	AssertNotNull(psLine);
	if (psLine)
	{
		AssertLong(5, (int64)psLine->ulliEntries);
		AssertLong(20, (int64)psLine->ulliInstructions);
		AssertLong(80, (int64)psLine->ulliCycles);
		AssertLong(10, (int64)psLine->ulliRuntimeCycles);
	}
	psCallSite = cProfile.GetCallSite("_F__Fi", "/Src/Main.cpp", 12);
	AssertNotNull(psCallSite);
	if (psCallSite)
	{
		AssertLong(5, (int64)psCallSite->ulliCalls);
		AssertLong(600, (int64)psCallSite->ulliCycles);
	}
	psFunction = cProfile.Get("_Old");
	AssertNotNull(psFunction);
	if (psFunction)
	{
		AssertLong(7, (int64)psFunction->ulliDirectPage);
		AssertLong(2, (int64)psFunction->ulliCalls);
		AssertFalse(psFunction->bRecursive);
		AssertIntHex(0, psFunction->uiHash);
		AssertLong(0, (int64)psFunction->ulliCycles);
	}

	AssertTrue(cProfile.Write("Output" _FS_ "OptionsAndOutputProfile" _FS_ "Written.txt"));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "OptionsAndOutputProfile" _FS_ "Written.txt"));
	AssertString(szWritten, cFile.Text());
	cFile.Kill();

	//Another hash: the function and its lines are the new file's alone, and its tree nodes and those under them count
	//nothing.
	AssertTrue(cProfile.Read("Output" _FS_ "OptionsAndOutputProfile" _FS_ "Changed.txt"));
	psFunction = cProfile.Get("_F__Fi");
	AssertNotNull(psFunction);
	if (psFunction)
	{
		AssertLong(1, (int64)psFunction->ulliCalls);
		AssertFalse(psFunction->bRecursive);
		AssertIntHex(0xDEF, psFunction->uiHash);
		AssertLong(50, (int64)psFunction->ulliCycles);
		AssertLong(0, (int64)psFunction->ulliTotalCycles);
	}
	iNode = cProfile.FindTreePath("_main _F__Fi _G__Fv");
	psNode = (iNode > 0) ? cProfile.GetTreeNode((uint32)iNode) : NULL;
	AssertLong(0, psNode ? (int64)psNode->ulliCycles : -1);
	iNode = cProfile.FindTreePath("_main");
	psNode = (iNode > 0) ? cProfile.GetTreeNode((uint32)iNode) : NULL;
	AssertLong(990, psNode ? (int64)psNode->ulliCycles : -1);
	AssertNull(cProfile.GetLine("_F__Fi", "/Src/F.cpp", 10));
	psLine = cProfile.GetLine("_F__Fi", "/Src/F.cpp", 4);
	AssertNotNull(psLine);
	if (psLine)
	{
		AssertLong(1, (int64)psLine->ulliEntries);
	}

	//The same hash again: added to.
	AssertTrue(cProfile.Read("Output" _FS_ "OptionsAndOutputProfile" _FS_ "Changed.txt"));
	psFunction = cProfile.Get("_F__Fi");
	AssertNotNull(psFunction);
	if (psFunction)
	{
		AssertLong(2, (int64)psFunction->ulliCalls);
		AssertLong(100, (int64)psFunction->ulliCycles);
	}
	psLine = cProfile.GetLine("_F__Fi", "/Src/F.cpp", 4);
	AssertNotNull(psLine);
	if (psLine)
	{
		AssertLong(2, (int64)psLine->ulliEntries);
	}
	AssertLong(1000, (int64)cProfile.NumCycles());
	cProfile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The 65C64's last pass (CIR65Backend::RunTailCalls): a jsr in tail
// position that the epilogue and ret follow is the epilogue (pul V) and a
// jmp to the callee, with a frame and without; with mbTailCalls off it
// stays a call.  The program gives the same either way.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPPeepholeTailCalls(void)
{
	static const char*	szSource =
		"__attribute__((noinline)) int Callee(int a) { return a * 5 + 1; }\n"
		"__attribute__((noinline)) int Other(int a) { return a ^ 3; }\n"
		"__attribute__((noinline)) int Caller(int a) { int b = Other(a); return Callee(a + b); }\n"
		"__attribute__((noinline)) int Plain(int a) { return Callee(a + 1); }\n"
		"int main(void) { return Caller(2) + Plain(3); }\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szFunction;

	cOptions = *GetDefaultCPPCompileOptions();
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Caller__Fi");
	AssertTrue(szFunction.Contains("\t\tpul V\n\t\tjmp _Callee__Fi.a\n"));
	AssertFalse(szFunction.Contains("jsr _Callee"));
	szFunction.Kill();
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Plain__Fi");
	AssertTrue(szFunction.Contains("\t\tjmp _Callee__Fi.a\n"));
	szFunction.Kill();
	szErrors.Kill();
	szAssembly.Kill();
	AssertInt(16 + 21, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource));

	cOptions.mbTailCalls = false;
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Caller__Fi");
	AssertTrue(szFunction.Contains("\t\tjsr _Callee__Fi.a\n"));
	AssertFalse(szFunction.Contains("jmp _Callee"));
	szFunction.Kill();
	szErrors.Kill();
	szAssembly.Kill();
	AssertInt(16 + 21, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// nsw on each opcode that takes it (add, sub, mul, neg and shl) prints
// and parses back as it was; on another (udiv) it is the verifier's error.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPIRNoSignedWrap(void)
{
	AssertIRRoundTrip(
		"space default 4\n"
		"\n"
		"function i32 @_Wrap__Fii(i32 %a, i32 %b)\n"
		"{\n"
		"entry:\n"
		"\t%c = add nsw i32 %a, %b\n"
		"\t%d = sub nsw i32 %c, 1\n"
		"\t%e = mul nsw i32 %d, %b\n"
		"\t%f = neg nsw i32 %e\n"
		"\t%g = shl nsw i32 %f, 2\n"
		"\tret i32 %g\n"
		"}\n");
	AssertIRErrors("@f b: Flag not allowed on the opcode. [udiv]\n",
		"function void @f()\n{\nb:\n\t%x = udiv nsw i32 4, 2\n\tret\n}\n");
}


//////////////////////////////////////////////////////////////////////////
//
// With exceptions, a call of a function given more than 8 bytes of
// arguments on the stack makes whether it threw a word in Y before S is
// moved (ldy 0, bcc, iny) on the W65C816; the program, which calls Big
// once without a throw and once with one, catches it on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExceptionsThrownWord(void)
{
	static const char*	szSource =
		"__attribute__((noinline)) int Big(int x, long a, long b, long c, long d) { if (x < 0) { throw 5; } return (int)(a + b + c + d); }\n"
		"int main(void)\n"
		"{\n"
		"	int r = 0;\n"
		"	try\n"
		"	{\n"
		"		r += Big(1, 2, 3, 4, 5);\n"
		"		r += Big(-1, 2, 3, 4, 5) * 100;\n"
		"	}\n"
		"	catch (int e)\n"
		"	{\n"
		"		r += e * 10;\n"
		"	}\n"
		"	return r;\n"
		"}\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;

	cOptions = *GetDefaultCPPCompileOptions();
	cOptions.mbExceptions = true;
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTargetW65C816(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains("\t\tjsl _Big__Fillll.axy\n\t\tldy 0\n\t\tbcc L"));
	AssertTrue(szAssembly.Contains("\t\tiny\nL"));
	szErrors.Kill();
	szAssembly.Kill();

	AssertInt(14 + 50, TestCPPOutputMain(TestCPPTargetW65C816(), &cOptions, szSource));
	AssertInt(14 + 50, TestCPPOutputMain(TestCPPTarget65C64(), &cOptions, szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// 65c64.md's example: Sum's code on the 65C64, as the page shows it
// without its comments.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPSumOn65C64(void)
{
	static const char*	szSource =
		"#include <stdint.h>\n"
		"\n"
		"int32_t Sum(const int16_t* piValues, uint16_t uiCount)\n"
		"{\n"
		"	int32_t		iTotal;\n"
		"	uint16_t	i;\n"
		"\n"
		"	iTotal = 0;\n"
		"	for (i = 0; i < uiCount; i++)\n"
		"	{\n"
		"		iTotal += piValues[i];\n"
		"	}\n"
		"	return iTotal;\n"
		"}\n";
	static const char*	szExpected =
		"_Sum__FPKst:\n"
		"\t\twth B, 16\n"
		"\t\tcpy B, [9 + S]\n"
		"\t\twthx B, 32\n"
		"\t\tcpy A, [5 + S]\n"
		"\t\t.global _Sum__FPKst.ab\n"
		"_Sum__FPKst.ab:\n"
		"\t\tpsh V\n"
		"\t\tcpy [0], B\n"
		"\t\tcpy V, A\n"
		"L1:\n"
		"\t\tcpy A, 0\n"
		"\t\tcmp A, [0]\n"
		"\t\tbras c, L5\n"
		"\t\tcpy Y, 0\n"
		"\t\tcpy X, 0\n"
		"\t\tcpy W, 0\n"
		"\t\tbra L2\n"
		"L5:\n"
		"\t\tcpy Y, 0\n"
		"\t\tbra L3\n"
		"L2:\n"
		"\t\tcpy A, W\n"
		"\t\tshl A, 1\n"
		"\t\tadd A, V\n"
		"\t\tcpy B, A\n"
		"\t\twth A, 16\n"
		"\t\tcpy A, [B]\n"
		"\t\twthx A, 32:s\n"
		"\t\tadd Y, A\n"
		"\t\tadd X, 1\n"
		"\t\tcpy A, X\n"
		"\t\tcpy W, A\n"
		"\t\tcmp X, [0]\n"
		"\t\tbrac c, L2\n"
		"L3:\n"
		"\t\tcpy A, Y\n"
		"L4:\n"
		"\t\tpul V\n"
		"\t\tret\n";
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szFunction;
	CChars				szCode;
	const char*			szRet;

	cOptions = *GetDefaultCPPCompileOptions();
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPPOutputGenerate(TestCPPTarget65C64(), &cOptions, szSource, &szAssembly, &szErrors));
	AssertString("", szErrors.Text());
	TestCPPOutputFunction(&szFunction, szAssembly.Text(), "_Sum__FPKst");
	szCode.Init();
	szRet = strstr(szFunction.Text(), "\t\tret\n");
	if (szRet)
	{
		szCode.Append(szFunction.Text(), (int)(szRet + 6 - szFunction.Text()));
	}
	AssertString(szExpected, szCode.Text());
	szCode.Kill();
	szFunction.Kill();
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOptionsAndOutput(void)
{
	BeginTests();

	TestCPPExtensionsTrapAndPause();
	TestCPPExtensionsRefusedBuiltins();
	TestCPPExtensionsFloatConstants();
	TestCPPExtensionsOffsetof();
	TestCPPExtensionsRestrictIgnored();
	TestCPPExtensionsKeywords();
	TestCPPExtensionsAsm();
	TestCPPExtensionsPragmaPack();
	TestCPPExtensionsCSources();
	TestCPPExtensionsAttributes();
	TestCPPOptionsExceptionsMacro();
	TestCPPOptionsPreferSize();
	TestCPPOptionsPrintIR();
	TestCPPOptionsFunctionLimit();
	TestCPPOptionsConstantLimits();
	TestCPPOptionsInstantiationDepth();
	TestCPPDiagnosticsPragmas();
	TestCPPDiagnosticsSystemHeaderNames();
	TestCPPDebugLineTableChangesNoCode();
	TestCPPDebugLinkedRecords();
	TestCPPListingLineDirective();
	TestCPPListingProfileFile();
	TestCPPPeepholeTailCalls();
	TestCPPIRNoSignedWrap();
	TestCPPExceptionsThrownWord();
	TestCPPSumOn65C64();

	TestStatistics();
}
