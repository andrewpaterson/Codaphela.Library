#include <string.h>
#include <math.h>
#include "MicroprocessorLib/65C64InstructionFactory.h"
#include "TestCPP65Context.h"
#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/Project.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPUnit.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/NumberControl.h"
#include "BaseLib/FloatHelper.h"
#include "BaseLib/Quaternion.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPP65Builder.h"
#include "TestLib/Assert.h"
#include "TestCppCompilerLibParts.h"


//Short names for GCC's builtins in the test programs.
#define CPP65_BUILTINS \
	"#define Ctz(x) __builtin_ctz(x)\n" \
	"#define Clz(x) __builtin_clz(x)\n" \
	"#define Ctz64(x) __builtin_ctzll(x)\n" \
	"#define Clz64(x) __builtin_clzll(x)\n" \
	"#define PopCount(x) __builtin_popcount(x)\n" \
	"#define PopCount64(x) __builtin_popcountll(x)\n" \
	"#define Expect(x, e) __builtin_expect(x, e)\n" \
	"#define Unreachable() __builtin_unreachable()\n"


static const int32	gaiValues[] = { 0, 1, -1, 2, -2, 7, -7, 31, 100, -100, 12345, -98765, 65536, 2147483647, (int32)0x80000000 };
static const int32	gaiShifts[] = { 0, 1, 4, 15, 16, 31 };
static const int64	gaiValues64[] = { 0, 1, -1, 2, -7, 100, -98765, 2147483647, (int64)0x80000000LL, (int64)0xFFFFFFFFLL, (int64)0x100000000LL, 0x123456789ABCDEFLL, -0x123456789ABCDEFLL, 0x7FFFFFFFFFFFFFFFLL, (int64)0x8000000000000000LL };
static const int64	gaiShifts64[] = { 0, 1, 4, 31, 32, 33, 63 };


//////////////////////////////////////////////////////////////////////////
//
// The 32 bit result of a op b in C++, signed or unsigned.  Returns false if it is
// undefined (dividing by zero or INT_MIN / -1).
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPP65Expected(const char* szOperator, int32 iA, int32 iB, bool bSigned, int32* piResult)
{
	uint32	uiA;
	uint32	uiB;

	uiA = (uint32)iA;
	uiB = (uint32)iB;
	if ((strcmp(szOperator, "/") == 0) || (strcmp(szOperator, "%") == 0))
	{
		if ((iB == 0) || (bSigned && (iA == (int32)0x80000000) && (iB == -1)))
		{
			return false;
		}
	}

	if (strcmp(szOperator, "+") == 0)				*piResult = (int32)(uiA + uiB);
	else if (strcmp(szOperator, "-") == 0)			*piResult = (int32)(uiA - uiB);
	else if (strcmp(szOperator, "*") == 0)			*piResult = (int32)(uiA * uiB);
	else if (strcmp(szOperator, "&") == 0)			*piResult = (int32)(uiA & uiB);
	else if (strcmp(szOperator, "|") == 0)			*piResult = (int32)(uiA | uiB);
	else if (strcmp(szOperator, "^") == 0)			*piResult = (int32)(uiA ^ uiB);
	else if (strcmp(szOperator, "<<") == 0)			*piResult = (int32)(uiA << uiB);
	else if (strcmp(szOperator, ">>") == 0)			*piResult = bSigned ? (iA >> iB) : (int32)(uiA >> uiB);
	else if (strcmp(szOperator, "/") == 0)			*piResult = bSigned ? (iA / iB) : (int32)(uiA / uiB);
	else if (strcmp(szOperator, "%") == 0)			*piResult = bSigned ? (iA % iB) : (int32)(uiA % uiB);
	else if (strcmp(szOperator, "<") == 0)			*piResult = bSigned ? (iA < iB) : (uiA < uiB);
	else if (strcmp(szOperator, "<=") == 0)			*piResult = bSigned ? (iA <= iB) : (uiA <= uiB);
	else if (strcmp(szOperator, ">") == 0)			*piResult = bSigned ? (iA > iB) : (uiA > uiB);
	else if (strcmp(szOperator, ">=") == 0)			*piResult = bSigned ? (iA >= iB) : (uiA >= uiB);
	else if (strcmp(szOperator, "==") == 0)			*piResult = iA == iB;
	else if (strcmp(szOperator, "!=") == 0)			*piResult = iA != iB;
	else if (strcmp(szOperator, "&&") == 0)			*piResult = iA && iB;
	else if (strcmp(szOperator, "||") == 0)			*piResult = iA || iB;
	else											return false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Generates a program that works out a op b for every pair of values, as a value
// (Value) and as a branch (Branch), and checks each result against C++.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Operator(const char* szOperator, const char* szType, bool bSigned)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	const int32*	aiRight;
	size			uiValues;
	size			uiRight;
	size			uiPairs;
	size			i;
	size			j;
	size			k;
	int32			iExpected;
	bool			bShift;

	bShift = (strcmp(szOperator, "<<") == 0) || (strcmp(szOperator, ">>") == 0);
	uiValues = sizeof(gaiValues) / sizeof(int32);
	aiRight = bShift ? gaiShifts : gaiValues;
	uiRight = bShift ? sizeof(gaiShifts) / sizeof(int32) : uiValues;

	szSource.Init();
	szSource.Append("int Value(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { return a ")->Append(szOperator)->Append(" b; }\n");
	szSource.Append("int Branch(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { if (a ")->Append(szOperator)->Append(" b) return 1; return 0; }\n");

	//(Each value is cast to the table's type: a negative one in braces for an unsigned element is a narrowing, which
	//a list may not make.  [dcl.init.list] 7)
	uiPairs = 0;
	szSource.Append(szType)->Append(" gA[] = {");
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected(szOperator, gaiValues[i], aiRight[j], bSigned, &iExpected))
			{
				szSource.Append("(")->Append(szType)->Append(")")->Append((int64)gaiValues[i])->Append(", ");
				uiPairs++;
			}
		}
	}
	szSource.Append("};\n")->Append(szType)->Append(" gB[] = {");
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected(szOperator, gaiValues[i], aiRight[j], bSigned, &iExpected))
			{
				szSource.Append("(")->Append(szType)->Append(")")->Append((int64)aiRight[j])->Append(", ");
			}
		}
	}
	szSource.Append("};\n");
	szSource.Append("int main()\n{\n\tint* p = (int*)0x100000;\n\tfor (int i = 0; i < ")->Append((int)uiPairs)->Append("; i++)\n\t{\n");
	szSource.Append("\t\t*p++ = Value(gA[i], gB[i]);\n");
	szSource.Append("\t\t*p++ = Branch(gA[i], gB[i]);\n");
	szSource.Append("\t}\n\treturn 0;\n}\n");

	AssertTrue(TestCPP65Begin(&sRun, szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 2000000) < 2000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	k = 0;
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected(szOperator, gaiValues[i], aiRight[j], bSigned, &iExpected))
			{
				AssertInt(iExpected, (int32)sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 8 * (uint32)k));
				AssertInt(iExpected != 0, (int32)sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 8 * (uint32)k + 4));
				k++;
			}
		}
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The 64 bit result of a op b in C++, signed or unsigned.  Returns false if it is
// undefined (dividing by zero or INT64_MIN / -1).
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPP65Expected64(const char* szOperator, int64 iA, int64 iB, bool bSigned, int64* piResult)
{
	uint64	uiA;
	uint64	uiB;

	uiA = (uint64)iA;
	uiB = (uint64)iB;
	if ((strcmp(szOperator, "/") == 0) || (strcmp(szOperator, "%") == 0))
	{
		if ((iB == 0) || (bSigned && (iA == (int64)0x8000000000000000LL) && (iB == -1)))
		{
			return false;
		}
	}

	if (strcmp(szOperator, "+") == 0)				*piResult = (int64)(uiA + uiB);
	else if (strcmp(szOperator, "-") == 0)			*piResult = (int64)(uiA - uiB);
	else if (strcmp(szOperator, "*") == 0)			*piResult = (int64)(uiA * uiB);
	else if (strcmp(szOperator, "&") == 0)			*piResult = (int64)(uiA & uiB);
	else if (strcmp(szOperator, "|") == 0)			*piResult = (int64)(uiA | uiB);
	else if (strcmp(szOperator, "^") == 0)			*piResult = (int64)(uiA ^ uiB);
	else if (strcmp(szOperator, "<<") == 0)			*piResult = (int64)(uiA << uiB);
	else if (strcmp(szOperator, ">>") == 0)			*piResult = bSigned ? (iA >> iB) : (int64)(uiA >> uiB);
	else if (strcmp(szOperator, "/") == 0)			*piResult = bSigned ? (iA / iB) : (int64)(uiA / uiB);
	else if (strcmp(szOperator, "%") == 0)			*piResult = bSigned ? (iA % iB) : (int64)(uiA % uiB);
	else if (strcmp(szOperator, "<") == 0)			*piResult = bSigned ? (iA < iB) : (uiA < uiB);
	else if (strcmp(szOperator, "<=") == 0)			*piResult = bSigned ? (iA <= iB) : (uiA <= uiB);
	else if (strcmp(szOperator, ">") == 0)			*piResult = bSigned ? (iA > iB) : (uiA > uiB);
	else if (strcmp(szOperator, ">=") == 0)			*piResult = bSigned ? (iA >= iB) : (uiA >= uiB);
	else if (strcmp(szOperator, "==") == 0)			*piResult = iA == iB;
	else if (strcmp(szOperator, "!=") == 0)			*piResult = iA != iB;
	else if (strcmp(szOperator, "&&") == 0)			*piResult = iA && iB;
	else if (strcmp(szOperator, "||") == 0)			*piResult = iA || iB;
	else											return false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends a 64 bit value as a C++ literal.  The most negative value has no literal.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPP65AppendLiteral64(CChars* psz, int64 iValue, bool bSigned)
{
	if (iValue == (int64)0x8000000000000000LL)
	{
		psz->Append("(-9223372036854775807LL - 1)");
	}
	else
	{
		psz->Append(iValue)->Append(bSigned ? "LL" : "ULL");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Generates a program that works out a op b for every pair of 64 bit values, as a
// value (Value) and as a branch (Branch), and checks each result against C++.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Operator64(const char* szOperator, const char* szType, bool bSigned)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	const int64*	aiRight;
	size			uiValues;
	size			uiRight;
	size			uiPairs;
	size			i;
	size			j;
	size			k;
	int64			iExpected;
	bool			bShift;
	uint64			ulliActual;

	bShift = (strcmp(szOperator, "<<") == 0) || (strcmp(szOperator, ">>") == 0);
	uiValues = sizeof(gaiValues64) / sizeof(int64);
	aiRight = bShift ? gaiShifts64 : gaiValues64;
	uiRight = bShift ? sizeof(gaiShifts64) / sizeof(int64) : uiValues;

	szSource.Init();
	szSource.Append(szType)->Append(" Value(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { return a ")->Append(szOperator)->Append(" b; }\n");
	szSource.Append("int Branch(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { if (a ")->Append(szOperator)->Append(" b) return 1; return 0; }\n");

	uiPairs = 0;
	szSource.Append(szType)->Append(" gA[] = {");
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected64(szOperator, gaiValues64[i], aiRight[j], bSigned, &iExpected))
			{
				szSource.Append("(")->Append(szType)->Append(")");
				TestCPP65AppendLiteral64(&szSource, gaiValues64[i], true);
				szSource.Append(", ");
				uiPairs++;
			}
		}
	}
	szSource.Append("};\n")->Append(szType)->Append(" gB[] = {");
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected64(szOperator, gaiValues64[i], aiRight[j], bSigned, &iExpected))
			{
				szSource.Append("(")->Append(szType)->Append(")");
				TestCPP65AppendLiteral64(&szSource, aiRight[j], true);
				szSource.Append(", ");
			}
		}
	}
	szSource.Append("};\n");
	szSource.Append("int main()\n{\n\t")->Append(szType)->Append("* p = (")->Append(szType)->Append("*)0x100000;\n\tfor (int i = 0; i < ")->Append((int)uiPairs)->Append("; i++)\n\t{\n");
	szSource.Append("\t\t*p++ = Value(gA[i], gB[i]);\n");
	szSource.Append("\t\t*p++ = Branch(gA[i], gB[i]);\n");
	szSource.Append("\t}\n\treturn 0;\n}\n");

	AssertTrue(TestCPP65Begin(&sRun, szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 4000000) < 4000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	k = 0;
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiRight; j++)
		{
			if (TestCPP65Expected64(szOperator, gaiValues64[i], aiRight[j], bSigned, &iExpected))
			{
				ulliActual = sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 16 * (uint32)k) | ((uint64)sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 16 * (uint32)k + 4) << 32);
				AssertLong(iExpected, (int64)ulliActual);
				AssertInt(iExpected != 0, (int32)sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 16 * (uint32)k + 8));
				k++;
			}
		}
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's assembly: its plain label is the entry for callers that
// pushed its arguments (it loads them into A and B), its register label
// (.ab) the body, which takes them there (CIR65Backend::Prologue).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorAssembly(void)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "int Add(int a, int b) { return a + b; }"));
	AssertString("", szErrors.Text());
	AssertString(
		"\t\t.section text._Add__Fii\n"
		"\t\t.global _Add__Fii\n"
		"_Add__Fii:\n"
		"\t\tcpy B, [9 + S]\n"
		"\t\tcpy A, [5 + S]\n"
		"\t\t.global _Add__Fii.ab\n"
		"_Add__Fii.ab:\n"
		"\t\tcpy X, A\n"
		"\t\tcpy Y, B\n"
		"L1:\n"
		"\t\tadd A, Y\n"
		"L2:\n"
		"\t\tret\n"
		"\n", szAssembly.Text());
	szErrors.Kill();
	szAssembly.Kill();

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "int gTotal = 5;\nvoid Count(char c) { int x = c; if (x > 3) gTotal += x; }"));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains("_Count__Fc:\n"));
	AssertTrue(szAssembly.Contains(
		"\t\t.section data._gTotal\n"
		"\t\t.align 4\n"
		"\t\t.global _gTotal\n"
		"_gTotal:\n"
		"\t\t.long 5\n"));
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65's Start65C64.asm, the start up a 65C64 project links (as a W65C816
// program links UserStart.asm), is the compiler's own (CCPPTarget65C64::
// AppendStartUp) after its comment lines: the two can't differ.  When they
// do, the compiler's is written to Output/Start65C64.asm.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorStartUpFile(void)
{
	CTextFile	cFile;
	CChars		szPath;
	CChars		szExpected;
	const char*	szText;

	szExpected.Init();
	TestCPPTarget65C64()->AppendStartUp(&szExpected);
	TestCPP65LibrariesDirectory(&szPath, "Libc65");
	szPath.Append("Libc65" _FS_ "Start65C64.asm");
	cFile.Init();
	AssertTrue(cFile.Read(szPath.Text()));
	cFile.PassifyNewlines();

	//Its comment lines, then a blank line, then the start up.
	szText = cFile.Text();
	while (*szText == ';')
	{
		szText = strchr(szText, '\n');
		szText = szText ? szText + 1 : "";
	}
	if (*szText == '\n')
	{
		szText++;
	}
	if (strcmp(szExpected.Text(), szText) != 0)
	{
		cFile.Kill();
		cFile.Init(szExpected.Text());
		cFile.Write("Output" _FS_ "Start65C64.asm");
	}
	AssertString(szExpected.Text(), szText);
	cFile.Kill();
	szPath.Kill();
	szExpected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The start up, the stack, arguments at their own size and pseudo registers.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorConvention(void)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "int main() { return 0; }", true));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.StartsWith(
		"\t\t.section text, keep, resident\n"
		"Start:\n"
		"\t\tcpy S, 0x1fffff\n"
		"\t\tcpy W, 0\n"
		"\t\twtth (A, B), 32\n"
		"\t\twtth (X, Y), 32\n"
		"\t\tcpy Y, __init_start\n"
		"StartInitialise:\n"
		"\t\tcmp Y, __init_end\n"
		"\t\tbras c, StartMain\n"
		"\t\tpsh Y\n"
		"\t\tjsr [Y]\n"
		"\t\tpul Y\n"
		"\t\tadd Y, 4\n"
		"\t\tbra StartInitialise\n"
		"StartMain:\n"
		"\t\tjsr _main\n"));
	szErrors.Kill();
	szAssembly.Kill();

	//main's return address is at 001F:FFFC, the caller's V below it, then x.
	AssertIntHex(0x1FFFF4, TestCPP65Main("int main() { int x = 5; return (int)&x; }"));
	//It is in the start up, at the start of the text.
	AssertInt(1, TestCPP65Main("int main() { unsigned r = *(unsigned*)0x1FFFFC; return r > 0x10000 && r < 0x10060; }"));

	//Arguments take their own size: 1 + 2 + 4 + 1 bytes.
	AssertInt(-1 - 300 + 100000 + 200, TestCPP65Main(
		"int Sum(char a, short b, int c, unsigned char d) { return a + b + c + d; }\n"
		"int main() { return Sum(-1, -300, 100000, 200); }\n"));
	AssertInt(1, TestCPP65Main(
		"bool Odd(bool a, int b) { return a && (b & 1); }\n"
		"int main() { return Odd(5, 3) + Odd(0, 3) + Odd(true, 2); }\n"));
	AssertInt(-1000, TestCPP65Main(
		"short Twice(short s) { return s + s; }\n"
		"int main() { return Twice(Twice(-250)); }\n"));

	AssertInt((7 + 3) * (2 - 9) - (7 ^ 2) / (3 | 1) + ((7 << 2) - (3 >> 1)) % ((9 & 6) + 1), TestCPP65Main(
		"int f(int a, int b, int c, int d) { return (a + b) * (c - d) - (a ^ c) / (b | 1) + ((a << c) - (b >> 1)) % ((d & 6) + 1); }\n"
		"int main() { return f(7, 3, 2, 9); }\n"));
	AssertInt(3, TestCPP65Main(
		"int g(int x) { return x + 1; }\n"
		"int main() { int a = 4; int b = 5; int r = 0; if ((a + b) < (a * b)) r++; if ((a - b) > (b - a)) r += 10; if (g(a) * 2 == (a + b) + 1) r += 2; return r; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// The types of the operators (CCPP65Types: Operation, Conditional,
// PointerDifference), which the type checker and the IR front end both use, with
// int 4 bytes (the 65C64) and 2 (the W65C816).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorOperatorTypes(void)
{
	CCPP65Types		cTypes;
	SCPP65Type*		psPointer;
	int				iIntBytes;

	for (iIntBytes = 4; iIntBytes >= 2; iIntBytes -= 2)
	{
		cTypes.Init(iIntBytes, 4);
		psPointer = cTypes.Pointer(&cTypes.msShort);

		//The usual arithmetic conversions; a shift is its left operand's promoted type.
		AssertPointer(&cTypes.msInt, cTypes.Operation(CT_Add, &cTypes.msChar, &cTypes.msShort));
		AssertPointer(&cTypes.msUnsignedInt, cTypes.Operation(CT_Add, &cTypes.msInt, &cTypes.msUnsignedInt));
		AssertPointer(&cTypes.msUnsignedInt, cTypes.Operation(CT_Modulus, &cTypes.msUnsignedInt, &cTypes.msBool));
		AssertPointer(&cTypes.msLongLong, cTypes.Operation(CT_Multiply, &cTypes.msUnsignedInt, &cTypes.msLongLong));
		AssertPointer(&cTypes.msInt, cTypes.Operation(CT_LeftShift, &cTypes.msChar, &cTypes.msLongLong));
		//long's rank is above int's: long where it holds every unsigned int, else unsigned long (the 65C64), never unsigned int.
		AssertPointer((iIntBytes == 2) ? &cTypes.msLong : &cTypes.msUnsignedLong, cTypes.Operation(CT_Add, &cTypes.msLong, &cTypes.msUnsignedInt));
		AssertPointer(&cTypes.msUnsignedLong, cTypes.Operation(CT_Add, &cTypes.msUnsignedLong, &cTypes.msInt));
		AssertPointer(&cTypes.msLong, cTypes.Operation(CT_Add, &cTypes.msLong, &cTypes.msLong));
		AssertPointer((iIntBytes == 2) ? &cTypes.msUnsignedInt : &cTypes.msInt, cTypes.Operation(CT_Add, &cTypes.msUnsignedShort, &cTypes.msShort));
		AssertPointer(&cTypes.msInt, cTypes.Operation(CT_Add, &cTypes.msSignedChar, &cTypes.msChar));
		AssertPointer((iIntBytes == 2) ? &cTypes.msUnsignedInt : &cTypes.msInt, cTypes.Promote(&cTypes.msWChar));
		AssertPointer((iIntBytes == 2) ? &cTypes.msUnsignedLong : &cTypes.msUnsignedInt, cTypes.Promote(&cTypes.msChar32));

		//Floats: + - * / only, at the wider float; an integer takes the float's type.
		AssertPointer(&cTypes.msDouble, cTypes.Operation(CT_Divide, &cTypes.msFloat, &cTypes.msDouble));
		AssertPointer(&cTypes.msFloat, cTypes.Operation(CT_Subtract, &cTypes.msLongLong, &cTypes.msFloat));
		AssertNull(cTypes.Operation(CT_Modulus, &cTypes.msFloat, &cTypes.msInt));
		AssertNull(cTypes.Operation(CT_Add, &cTypes.msFloat, psPointer));

		//Pointers: + and - with an integer; pointer - pointer is as wide as a pointer.
		AssertPointer(psPointer, cTypes.Operation(CT_Add, psPointer, &cTypes.msChar));
		AssertPointer(psPointer, cTypes.Operation(CT_Add, &cTypes.msInt, psPointer));
		AssertPointer(psPointer, cTypes.Operation(CT_Subtract, psPointer, &cTypes.msInt));
		AssertNull(cTypes.Operation(CT_Subtract, &cTypes.msInt, psPointer));
		AssertNull(cTypes.Operation(CT_Multiply, psPointer, &cTypes.msInt));
		AssertPointer(cTypes.PointerDifference(), cTypes.Operation(CT_Subtract, psPointer, psPointer));
		AssertInt(4, cTypes.PointerDifference()->iBytes);
		AssertTrue(cTypes.PointerDifference()->bSigned);
		cTypes.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// f(int[1]) to f(int[500]), and each with a char after it: all different,
// and each the one made first when it is asked for again.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPP65GeneratorManyFunctionTypes(CCPP65Types* pcTypes)
{
	CArrayTemplatePtr<SCPP65Type>	apsParameters;
	CArrayTemplatePtr<SCPP65Type>	apsFunctions;
	SCPP65Type*						psFunction;
	int								i;
	size							j;

	apsParameters.Init();
	apsFunctions.Init();
	for (i = 1; i <= 500; i++)
	{
		apsParameters.ReInit();
		apsParameters.Add(pcTypes->Array(&pcTypes->msInt, i));
		apsFunctions.Add(pcTypes->Function(&pcTypes->msVoid, &apsParameters, false));
		apsParameters.Add(&pcTypes->msChar);
		apsFunctions.Add(pcTypes->Function(&pcTypes->msVoid, &apsParameters, false));
	}
	for (j = 1; j < apsFunctions.NumElements(); j++)
	{
		AssertTrue(apsFunctions.GetPtr(j) != apsFunctions.GetPtr(j - 1));
	}
	for (i = 1; i <= 500; i++)
	{
		apsParameters.ReInit();
		apsParameters.Add(pcTypes->Array(&pcTypes->msInt, i));
		psFunction = pcTypes->Function(&pcTypes->msVoid, &apsParameters, false);
		AssertPointer(apsFunctions.GetPtr((size)(i - 1) * 2), psFunction);
		apsParameters.Add(&pcTypes->msChar);
		psFunction = pcTypes->Function(&pcTypes->msVoid, &apsParameters, false);
		AssertPointer(apsFunctions.GetPtr((size)(i - 1) * 2 + 1), psFunction);
	}
	apsFunctions.Kill();
	apsParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class, enum, volatile, pointer to member or function type asked for
// again is the one made first, not a copy, and a volatile copy of it
// isn't found in its place.  Function types differing only by volatile
// are the same type.  The classes and enums are only keys to the types,
// so any distinct addresses do.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorTypesFoundAgain(void)
{
	CCPP65Types						cTypes;
	char							acKeys[6];
	CCPPClass*					pcFirstClass;
	CCPPClass*					pcSecondClass;
	CCPPSymbol*						pcFirstEnum;
	CCPPSymbol*						pcSecondEnum;
	SCPP65Type*						psClass;
	SCPP65Type*						psVolatileClass;
	SCPP65Type*						psEnum;
	SCPP65Type*						psInstanceEnum;
	CCPPTemplateArguments*			pcFirstInstance;
	CCPPTemplateArguments*			pcSecondInstance;
	SCPP65Type*						psMemberPointer;
	SCPP65Type*						psFunction;
	SCPP65Type*						psVolatileFirst;
	CArrayTemplatePtr<SCPP65Type>	apsParameters;
	CArrayTemplatePtr<SCPP65Type>	apsVolatileParameters;
	CArrayTemplatePtr<SCPP65Type>	apsPointers;
	CArrayTemplatePtr<SCPP65Type>	apsVolatilePointers;
	CArrayTemplatePtr<SCPP65Type>	apsNone;
	CChars							szType;

	pcFirstClass = (CCPPClass*)&acKeys[0];
	pcSecondClass = (CCPPClass*)&acKeys[1];
	pcFirstEnum = (CCPPSymbol*)&acKeys[2];
	pcSecondEnum = (CCPPSymbol*)&acKeys[3];
	pcFirstInstance = (CCPPTemplateArguments*)&acKeys[4];
	pcSecondInstance = (CCPPTemplateArguments*)&acKeys[5];
	cTypes.Init(4, 4);

	psClass = cTypes.Class(pcFirstClass);
	AssertPointer(psClass, cTypes.Class(pcFirstClass));
	AssertTrue(cTypes.Class(pcSecondClass) != psClass);
	psVolatileClass = cTypes.Volatile(psClass);
	AssertTrue(psVolatileClass != psClass);
	AssertTrue(psVolatileClass->bVolatile);
	AssertPointer(psClass, psVolatileClass->psUnqualified);
	AssertPointer(psVolatileClass, cTypes.Volatile(psClass));
	AssertPointer(psVolatileClass, cTypes.Volatile(psVolatileClass));
	AssertPointer(psClass, cTypes.Class(pcFirstClass));

	AssertNull(cTypes.FindEnum(pcFirstEnum, NULL));
	psEnum = cTypes.Enum(pcFirstEnum, NULL, &cTypes.msUnsignedShort, false);
	AssertPointer(psEnum, cTypes.FindEnum(pcFirstEnum, NULL));
	AssertPointer(psEnum, cTypes.Enum(pcFirstEnum, NULL, &cTypes.msUnsignedShort, false));
	AssertNull(cTypes.FindEnum(pcSecondEnum, NULL));
	AssertTrue(cTypes.Volatile(psEnum) != psEnum);
	AssertPointer(psEnum, cTypes.FindEnum(pcFirstEnum, NULL));

	//An enum in a template is each instance's own type, of its own size.
	AssertNull(cTypes.FindEnum(pcFirstEnum, pcFirstInstance));
	psInstanceEnum = cTypes.Enum(pcFirstEnum, pcFirstInstance, &cTypes.msLong, false);
	AssertTrue(psInstanceEnum != psEnum);
	AssertInt(4, psInstanceEnum->iBytes);
	AssertPointer(psInstanceEnum, cTypes.FindEnum(pcFirstEnum, pcFirstInstance));
	AssertPointer(psEnum, cTypes.FindEnum(pcFirstEnum, NULL));
	AssertNull(cTypes.FindEnum(pcFirstEnum, pcSecondInstance));
	AssertTrue(cTypes.Enum(pcFirstEnum, pcSecondInstance, &cTypes.msChar, false) != psInstanceEnum);
	AssertPointer(psInstanceEnum, cTypes.FindEnum(pcFirstEnum, pcFirstInstance));
	AssertFalse(psInstanceEnum->Equals(psEnum));
	AssertTrue(psEnum != &cTypes.msUnsignedShort);
	AssertPointer(&cTypes.msUnsignedShort, cTypes.Integer(2, false));

	psMemberPointer = cTypes.MemberPointer(pcFirstClass, &cTypes.msInt);
	AssertPointer(psMemberPointer, cTypes.MemberPointer(pcFirstClass, &cTypes.msInt));
	AssertTrue(cTypes.MemberPointer(pcSecondClass, &cTypes.msInt) != psMemberPointer);
	AssertTrue(cTypes.MemberPointer(pcFirstClass, &cTypes.msChar) != psMemberPointer);
	AssertTrue(cTypes.Volatile(psMemberPointer) != psMemberPointer);
	AssertPointer(psMemberPointer, cTypes.MemberPointer(pcFirstClass, &cTypes.msInt));

	//f(volatile int, char) is made first, so f(int, char) is it.
	apsParameters.Init();
	apsVolatileParameters.Init();
	apsVolatileParameters.Add(cTypes.Volatile(&cTypes.msInt));
	apsVolatileParameters.Add(&cTypes.msChar);
	psVolatileFirst = cTypes.Function(&cTypes.msVoid, &apsVolatileParameters, false);
	apsParameters.Add(&cTypes.msInt);
	apsParameters.Add(&cTypes.msChar);
	AssertPointer(psVolatileFirst, cTypes.Function(&cTypes.msVoid, &apsParameters, false));
	AssertTrue(cTypes.Function(&cTypes.msVoid, &apsParameters, true) != psVolatileFirst);
	AssertTrue(cTypes.Function(&cTypes.msInt, &apsParameters, false) != psVolatileFirst);
	AssertPointer(psVolatileFirst, cTypes.Function(cTypes.Volatile(&cTypes.msVoid), &apsParameters, false));

	//int* and volatile int* are different types but equal, so f(int*) and f(volatile int*) are one type.
	apsPointers.Init();
	apsVolatilePointers.Init();
	apsPointers.Add(cTypes.Pointer(&cTypes.msInt));
	apsVolatilePointers.Add(cTypes.Pointer(cTypes.Volatile(&cTypes.msInt)));
	AssertTrue(apsPointers.GetPtr(0) != apsVolatilePointers.GetPtr(0));
	psFunction = cTypes.Function(&cTypes.msVoid, &apsPointers, false);
	AssertPointer(psFunction, cTypes.Function(&cTypes.msVoid, &apsVolatilePointers, false));
	apsPointers.Add(&cTypes.msInt);
	AssertTrue(cTypes.Function(&cTypes.msVoid, &apsPointers, false) != psFunction);

	//A variadic function's parameters as C++.
	szType.Init();
	cTypes.Function(&cTypes.msVoid, &apsPointers, true)->Append(&szType);
	AssertString("void(int*, int, ...)", szType.Text());
	szType.Clear();
	apsNone.Init();
	cTypes.Function(&cTypes.msShort, &apsNone, true)->Append(&szType);
	AssertString("short(...)", szType.Text());
	apsNone.Kill();
	szType.Kill();

	//Many function types, each made once however many are made before and after it.
	TestCPP65GeneratorManyFunctionTypes(&cTypes);

	apsVolatilePointers.Kill();
	apsPointers.Kill();
	apsVolatileParameters.Kill();
	apsParameters.Kill();
	cTypes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorOperators(void)
{
	static const char*	aszOperators[] = { "+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>", "<", "<=", ">", ">=", "==", "!=", "&&", "||" };
	size				i;

	for (i = 0; i < sizeof(aszOperators) / sizeof(char*); i++)
	{
		AssertCPP65Operator(aszOperators[i], "int", true);
		AssertCPP65Operator(aszOperators[i], "unsigned", false);
		AssertCPP65Operator64(aszOperators[i], "long long", true);
		AssertCPP65Operator64(aszOperators[i], "unsigned long long", false);
	}

	//Pointer arithmetic steps by the size of the class pointed to (and pointer - pointer divides by it), also when
	//it is the first thing in the program that needs the class laid out.
	AssertInt(2 * 100 + 3 * 10 + 4, TestCPP65Main(
		"struct SEntry { int a; int b; };\n"
		"int Count(SEntry* psStart, SEntry* psEnd) { return (int)(psEnd - psStart); }\n"
		"int Last(SEntry* p, int n) { int i; for (i = 0; i < n; i++) { if (i > 0) { p++; } } return p->b; }\n"
		"int Skip(SEntry* p) { p += 2; return p->a; }\n"
		"int main() { SEntry a[3]; a[0].b = 1; a[1].b = 2; a[2].b = 3; a[2].a = 4; return Count(&a[0], &a[2]) * 100 + Last(a, 3) * 10 + Skip(a); }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorConversions(void)
{
	AssertInt(44, TestCPP65Main("int main() { return (char)300; }"));
	AssertInt(-56, TestCPP65Main("int main() { int i = 200; char c = i; return c; }"));
	AssertInt(200, TestCPP65Main("int main() { int i = 200; unsigned char c = i; return c; }"));
	AssertInt(-1, TestCPP65Main("int main() { short s = 65535; return s; }"));
	AssertInt(65535, TestCPP65Main("int main() { unsigned short s = -1; return s; }"));
	AssertInt(1, TestCPP65Main("int main() { bool b = 256; return b; }"));
	AssertInt(0, TestCPP65Main("int main() { bool b = 0; return b; }"));
	AssertInt(4, TestCPP65Main("int main() { unsigned char u = 250; u += 10; return u; }"));
	AssertInt(-128, TestCPP65Main("int main() { char c = 127; ++c; return c; }"));
	AssertInt(127, TestCPP65Main("int main() { char c = 127; return c++; }"));
	AssertInt(-3000, TestCPP65Main("int main() { short h = -1000; h *= 3; return h; }"));
	AssertInt(1, TestCPP65Main("int main() { char c = -1; unsigned u = 0xFFFFFFFF; return c == u; }"));
	AssertInt(1, TestCPP65Main("int main() { unsigned char a = 200; char b = -56; return a > b; }"));
	AssertInt(0, TestCPP65Main("int main() { unsigned a = 200; int b = -56; return a > b; }"));
	AssertInt(-16, TestCPP65Main("int main() { int r = -64; r >>= 2; return r; }"));
	AssertInt(4, TestCPP65Main("int main() { return sizeof(long); }"));
	AssertInt(20, TestCPP65Main("int main() { int a[5]; return sizeof(a); }"));
	AssertInt(6, TestCPP65Main("char gName[] = \"Hello\";\nint main() { return sizeof(gName); }"));
	AssertInt(8, TestCPP65Main("int main() { return sizeof(long long); }"));
	AssertInt(3 + 10 * 2 + 100 * 31, TestCPP65Main(
		"int Count() { static int siCalls = 0; siCalls++; return siCalls; }\n"
		"int Other() { static int siCalls = 1; return ++siCalls; }\n"
		"int Days(int i) { static const int aiDays[3] = { 31, 28, 31 }; return aiDays[i]; }\n"
		"int main() { Count(); Count(); Other(); return Count() + 10 * Other() - 10 + 100 * Days(2); }"));
	AssertInt('F' + 'r' + 'G' + 'O', TestCPP65Main(
		"const char* gszName = \"Global\";\n"
		"const char* Month(int i) { static const char* aszMonths[] = { \"Jan\", \"Feb\", \"Mar\" }; static char* szOne = \"One\"; return i < 3 ? aszMonths[i] : szOne; }\n"
		"int main() { return Month(1)[0] + Month(2)[2] + gszName[0] + Month(5)[0]; }"));
	AssertInt(12, TestCPP65Main(
		"enum EMode { M_A, M_B };\n"
		"int Pick(EMode e, ...) { return e == M_B ? 10 : 1; }\n"
		"int Pick(int i, ...) { return 100; }\n"
		"int main() { bool b = true; return Pick(b ? M_B : M_A, 0) + Pick(!b ? M_B : M_A, 0) + (b ? M_B : M_A); }"));
	AssertInt(5 + 70 + 300 + 4000, TestCPP65Main(
		"class CBase { public: int i; int miScale; int Get(void) { return i * miScale; } };\n"
		"class COther { public: int k; virtual int Virtual(void) { return k; } };\n"
		"class CDerived : public CBase { public: int j; };\n"
		"class CMulti : public COther, public CBase { public: int m; };\n"
		"typedef int (CDerived::*DFunc)(void);\n"
		"typedef int CDerived::*DField;\n"
		"typedef int CMulti::*MField;\n"
		"int Call(CDerived* p, DFunc f) { return (p->*f)(); }\n"
		"int Field(CDerived* p, DField f) { return p->*f; }\n"
		"int FieldM(CMulti* p, MField f) { return p->*f; }\n"
		"int main()\n"
		"{\n"
		"\tCDerived d; CMulti m; int (CBase::*g)(void) = &CBase::Get;\n"
		"\td.i = 5; d.miScale = 1; d.j = 7; m.k = 1; m.i = 30; m.miScale = 10; m.m = 2;\n"
		"\treturn Call(&d, &CBase::Get) + Field(&d, &CDerived::j) * 10 + (m.*g)() + FieldM(&m, &CBase::miScale) * 400;\n"
		"}"));
	AssertInt(3 + 'b' + 20, TestCPP65Main(
		"typedef int (*MainFunc)(int argc, char* argv[]);\n"
		"int Count(int argc, char* argv[]) { __builtin_ia32_pause(); return argc + argv[1][0]; }\n"
		"int Run(MainFunc f, int argc, char* argv[]) { return f(argc, argv); }\n"
		"int Grid(int a[][2]) { return a[1][1]; }\n"
		"int main() { char a[] = \"a\"; char b[] = \"b\"; char* av[] = { a, b }; int g[2][2]; g[1][1] = 20; return Run(Count, 3, av) + Grid(g); }"));
	AssertInt(105, TestCPP65Main(
		"struct CA { int a; int GetA() { return a; } };\n"
		"struct CB { int b; int GetB() { return b; } };\n"
		"struct CC : CA, CB { int c; int All() { return GetA() + GetB() * 0 + c + b; } };\n"
		"CB* AsB(CC* p) { return p; }\n"
		"int main() { CC c; c.a = 100; c.b = 2; c.c = 3; CB* pb = AsB(&c); CC* n = 0; return c.All() + (AsB(n) == 0 ? 0 : 1000) + pb->GetB() - 2; }"));
	AssertInt(1100, TestCPP65Main(
		"void* gapv[16]; int giCount = 0; int giBad = 0; int giMade = 0;\n"
		"class CSource { public: char* mszName; bool IsNamed(char c) { return mszName[0] == c; } };\n"
		"template<class M>\n"
		"class CPtr\n"
		"{\n"
		"public:\n"
		"\tM* mp;\n"
		"\tCPtr() { mp = 0; gapv[giCount++] = this; giMade++; }\n"
		"\tCPtr(M* p) { mp = p; gapv[giCount++] = this; giMade++; }\n"
		"\tCPtr(const CPtr& c) { mp = c.mp; gapv[giCount++] = this; giMade++; }\n"
		"\t~CPtr() { int k; for (k = 0; k < giCount; k++) { if (gapv[k] == this) { gapv[k] = gapv[--giCount]; return; } } giBad++; }\n"
		"\tM* operator -> () { return mp; }\n"
		"};\n"
		"class CGen\n"
		"{\n"
		"public:\n"
		"\tCSource* mpcSource; int miType;\n"
		"\tint GetCelType(void) { return miType; }\n"
		"\tCPtr<CSource> GetSource(void) { return mpcSource; }\n"
		"};\n"
		"int Match(CGen* pg, int iType, char c)\n"
		"{\n"
		"\tint n = 0;\n"
		"\tint i;\n"
		"\tfor (i = 0; i < 3; i++)\n"
		"\t{\n"
		"\t\tif ((pg->GetCelType() == iType) && pg->GetSource()->IsNamed(c)) n++;\n"
		"\t\tif ((pg->GetCelType() != iType) || pg->GetSource()->IsNamed(c)) n += 10;\n"
		"\t\tn += (pg->GetCelType() == iType) ? (pg->GetSource()->IsNamed(c) ? 100 : 200) : 300;\n"
		"\t}\n"
		"\treturn n;\n"
		"}\n"
		"int main(void)\n"
		"{\n"
		"\tCSource s; s.mszName = \"A\";\n"
		"\tCGen g; g.mpcSource = &s; g.miType = 3;\n"
		"\tint r = Match(&g, 3, 'A') + Match(&g, 4, 'A') * 1000;\n"
		"\treturn (r == 333 + 1000 * 930) * 100 + giBad * 10 + giCount + (giMade == 9) * 1000;\n"
		"}\n"));
	AssertInt(3303, TestCPP65Main(
		"int main()\n"
		"{\n"
		"\tint aiPositions[3][2] = { { 2, 2 }, { -2, -1 }, { 7 } };\n"
		"\tint aiFlat[2][2] = { 1, 2, 3 };\n"
		"\tchar aszNames[2][4] = { \"ab\", { 'x', 'y' } };\n"
		"\tint aai[2][2][2] = { { { 1, 2 }, { 3, 4 } }, { 5, 6, 7 } };\n"
		"\tint* apiRows[2][2] = { { &aiFlat[0][0], &aiFlat[0][1] }, { &aiFlat[1][0], 0 } };\n"
		"\treturn aiPositions[1][1] + aiPositions[2][0] * 10 + aiPositions[2][1] * 100 + aiFlat[1][0] * 1000 + aiFlat[1][1] * 10000 + aszNames[0][1] + aszNames[1][1] + aszNames[1][2] + aai[1][1][0] + aai[1][1][1] * 3 + aai[0][1][1] + *apiRows[1][0] + (apiRows[1][1] == 0);\n"
		"}"));
	AssertInt(1 + 10 + 3, TestCPP65Main(
		"template<class M> class CEnum { public: M m; };\n"
		"class CParser\n"
		"{\n"
		"public:\n"
		"\ttemplate<class M> int Get(CEnum<M>* p, int* pi, bool b = true);\n"
		"};\n"
		"template<class M> int CParser::Get(CEnum<M>* p, int* pi, bool b) { *pi = b ? 1 : 10; return p->m; }\n"
		"int main() { CParser c; CEnum<int> e; int i; int j; e.m = 3; c.Get(&e, &i); return i + (c.Get(&e, &j, false) - 3) + j + e.m; }"));
	AssertInt(7 + 30 + 300 + 1000, TestCPP65Main(
		"template<class M, class N>\n"
		"class SVec2\n"
		"{\n"
		"public:\n"
		"\tM x; M y;\n"
		"\tSVec2() {};\n"
		"\tSVec2<M, N>(M x, M y);\n"
		"\tSVec2<M, N>(const M* p) { x = p[0]; y = p[1]; }\n"
		"\tSVec2<M, N>(const SVec2<M, N>& v);\n"
		"\tSVec2<M, N>& operator = (const SVec2<M, N>& v);\n"
		"};\n"
		"template<class M, class N> SVec2<M, N>::SVec2(M fx, M fy) { x = fx; y = fy; }\n"
		"template<class M, class N> SVec2<M, N>::SVec2(const SVec2<M, N>& v) { x = v.x; y = v.y; }\n"
		"template<class M, class N> SVec2<M, N>& SVec2<M, N>::operator = (const SVec2<M, N>& v) { x = v.x; y = v.y; return *this; }\n"
		"class SIntVec2 : public SVec2<int, long long>\n"
		"{\n"
		"public:\n"
		"\tusing SVec2<int, long long>::SVec2;\n"
		"\tusing SVec2<int, long long>::operator=;\n"
		"\tint Sum(void) { return x + y; }\n"
		"};\n"
		"int Take(SIntVec2 v) { return v.Sum(); }\n"
		"int main() { int ai[2] = { 400, 600 }; SIntVec2 a(3, 4); SIntVec2 b; b = SIntVec2(10, 20); SIntVec2 c(ai); return a.Sum() + b.Sum() + Take(SIntVec2(100, 200)) + c.Sum(); }"));
	AssertInt(45000 + 290 + 0, TestCPP65Main(
		"class CPtr\n"
		"{\n"
		"public:\n"
		"\tint* mp;\n"
		"\tCPtr() { mp = 0; }\n"
		"\tCPtr(int* p) { mp = p; }\n"
		"\tCPtr(const CPtr& c) { mp = c.mp; }\n"
		"\t~CPtr() { mp = 0; }\n"
		"\tint Get(void) { return mp ? *mp : -1; }\n"
		"};\n"
		"int giValue = 42;\n"
		"CPtr Make(void) { return CPtr(&giValue); }\n"
		"int Take(int a, CPtr c, int b) { return a + c.Get() + b; }\n"
		"template<class... Args> int Forward(Args... args) { return Take(args...); }\n"
		"int main()\n"
		"{\n"
		"\tbool b = true; CPtr x = b ? Make() : CPtr(); CPtr y = !b ? Make() : CPtr();\n"
		"\treturn Take(1, b ? Make() : CPtr(), 2) * 1000 + Forward(10, !b ? Make() : CPtr(), 20) * 10 + x.Get() - y.Get() - 43;\n"
		"}"));
	AssertInt(110 + 40 + 130 + 208, TestCPP65Main(
		"typedef int (*Func)(void* p, int i);\n"
		"class CMem\n"
		"{\n"
		"public:\n"
		"\tint miBase;\n"
		"\tstatic int Read(void* p, int i);\n"
		"\tstatic int Twice(void* p, int i) { return 2 * i; }\n"
		"\tint Use(void);\n"
		"};\n"
		"int Call(Func f, void* p, int i) { return f(p, i); }\n"
		"int CMem::Read(void* p, int i) { return ((CMem*)p)->miBase + i; }\n"
		"int CMem::Use(void) { Func f = Read; return Call(Read, this, 1) + Call(Twice, this, 2) + f(this, 3); }\n"
		"int main() { CMem c; c.miBase = 100; Func f = &CMem::Read; return Call(CMem::Read, &c, 10) + Call(CMem::Twice, &c, 20) + f(&c, 30) + c.Use(); }"));
	AssertInt(1 + 2 + 3 + 1 + 1000, TestCPP65Main(
		"#include <stdarg.h>\n"
		"int Sum(char n, ...) { va_list ap; va_start(ap, n); int t = 0; for (int i = 0; i < n; i++) { t += va_arg(ap, int); } va_end(ap); return t; }\n"
		"int main() { char c = 3; bool b = true; short s = 1000; return Sum(5, 1, 2, c, b, s); }"));
	AssertInt(1, TestCPP65Main(
		"#include <stdarg.h>\n"
		"long long Mix(const char* f, ...)\n"
		"{\n"
		"\tva_list ap; long long t = 0; const char* p;\n"
		"\tva_start(ap, f);\n"
		"\tfor (; *f; f++) { if (*f == 'i') t += va_arg(ap, int); else if (*f == 'l') t += va_arg(ap, long long); else { p = va_arg(ap, const char*); while (*p++) t++; } }\n"
		"\tva_end(ap);\n"
		"\treturn t;\n"
		"}\n"
		"char gText[] = \"abcd\";\n"
		"int main() { return Mix(\"ilsi\", -5, 0x100000000LL, gText, (unsigned char)200) == 0x100000000LL + 199; }"));
	AssertInt(1, TestCPP65Main(
		"int Same(const char* a, const char* b) { while (*a && (*a == *b)) { a++; b++; } return *a == *b; }\n"
		"struct CName { int Get() { return Same(__PRETTY_FUNCTION__, \"CName::Get\") && Same(__func__, \"Get\") && Same(__FUNCTION__ \".x\", \"Get.x\") && Same(__FUNCSIG__, \"CName::Get\") && Same(__FUNCDNAME__ \".x\", \"_CName__Get.x\"); } };\n"
		"int main() { CName c; return c.Get() && Same(__FUNCTION__, \"main\") && Same(\"a\" \"bc\", \"abc\") && __65C64__; }"));
	AssertInt(0 + 4 * 32 + 16 * 31, TestCPP65Main(CPP65_BUILTINS
		"int main() { return Ctz(1) + 4 * Ctz(0) + 16 * Ctz(0x80000000); }"));
	AssertInt(31 + 4 * 32 + 16 * 0 + 64 * 20, TestCPP65Main(CPP65_BUILTINS
		"int main() { return Clz(1) + 4 * Clz(0) + 16 * Clz(0x80000000) + 64 * Clz(0xFFF); }"));
	AssertInt(40 + 4 * 64 + 16 * 63, TestCPP65Main(CPP65_BUILTINS
		"int main() { return Ctz64(0x10000000000LL) + 4 * Ctz64(0) + 16 * Clz64(1); }"));
	AssertInt(0 + 4 * 1 + 16 * 32 + 64 * 12, TestCPP65Main(CPP65_BUILTINS
		"int main() { return PopCount(0) + 4 * PopCount(0x80000000) + 16 * PopCount(-1) + 64 * PopCount(0x1234567); }"));
	AssertInt(64 + 4 * 2, TestCPP65Main(CPP65_BUILTINS
		"int main() { return PopCount64(-1LL) + 4 * PopCount64(0x8000000000000001LL); }"));
	AssertInt(5, TestCPP65Main(CPP65_BUILTINS
		"int main() { int x = 5; if (Expect(x == 5, 1)) return x; Unreachable(); }"));
	AssertInt(-1, TestCPP65Main("int main() { int i = -1; long long l = i; return (int)(l >> 32); }"));
	AssertInt(0, TestCPP65Main("int main() { unsigned u = 0xFFFFFFFF; long long l = u; return (int)(l >> 32); }"));
	AssertInt(0xFFFFFF, TestCPP65Main("int main() { char c = -1; unsigned long long l = c; return (int)(l >> 40); }"));
	AssertInt(0x12345678, TestCPP65Main("int main() { long long l = 0x7654321012345678LL; return (int)l; }"));
	AssertInt(0x76543210, TestCPP65Main("int main() { long long l = 0x7654321012345678LL; return (int)(l >> 32); }"));
	AssertInt(1, TestCPP65Main("int main() { long long l = 0x100000000LL; int i = 1; return l > i && i < l && l != 0; }"));
	AssertInt(1, TestCPP65Main("int main() { long long l = 0x100000000LL; if (l) return 1; return 0; }"));
	AssertInt(1, TestCPP65Main("int main() { long long l = 0x100000000LL; bool b = l; return b; }"));
	AssertInt(2, TestCPP65Main("int main() { long long l = 0x100000000LL; l += 0xFFFFFFFF; l++; ++l; return (int)(l >> 32) + (int)l - 1; }"));
	AssertInt(1, TestCPP65Main("int main() { long long l = 0x100000000LL; long long m = l--; return (m == 0x100000000LL) && (l == 0xFFFFFFFFLL); }"));
	AssertInt(-3, TestCPP65Main("int main() { long long l = 0x300000000LL; l = -l; return (int)(l >> 32); }"));
	AssertInt(-4, TestCPP65Main("int main() { long long l = 0x300000000LL; l = ~l; return (int)(l >> 32); }"));
	AssertInt(6, TestCPP65Main("int main() { long long l = 0x300000000LL; l *= 2; l /= 0x100000000LL; return (int)l; }"));
	AssertInt(3, TestCPP65Main("long long f(long long a) { return a * 3; }\nint main() { return (int)(f(0x100000000LL) >> 32); }"));
	AssertInt(20, TestCPP65Main("int main() { long long l = 0x200000000LL; switch (l) { case 1: return 10; case 0x200000000LL: return 20; default: return 30; } }"));
	AssertInt(7, TestCPP65Main("struct D { int* p; ~D() { *p = 7; } };\nint g;\nlong long f() { D d; d.p = &g; return 0x500000000LL; }\nint main() { long long l = f(); return (l == 0x500000000LL) ? g : 0; }"));
	AssertInt(1, TestCPP65Main("int main() { long long a[3]; a[0] = 1; a[1] = 0x100000000LL; a[2] = a[0] + a[1]; long long* p = &a[2]; return *p == 0x100000001LL && sizeof(a) == 24; }"));
	//A long long is 8 byte aligned in a class, as MSVC lays it out.
	AssertInt(1, TestCPP65Main("struct S { char c; long long l; int i; };\nint main() { S s; s.l = -2; s.i = 5; return s.l + s.i == 3 && sizeof(S) == 24; }"));
}


//////////////////////////////////////////////////////////////////////////
//
// A program that returns the number of the first check that fails, or 0.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorStatements(void)
{
	AssertInt(0, TestCPP65Main(
		"enum Colour { Red, Green = 5, Blue };\n"
		"const int N = 10;\n"
		"int gTable[N];\n"
		"char gName[] = \"Hello\";\n"
		"unsigned gCount = 3;\n"
		"\n"
		"int Sum(int* p, int n)\n"
		"{\n"
		"	int s = 0;\n"
		"	for (int i = 0; i < n; i++)\n"
		"		s += p[i];\n"
		"	return s;\n"
		"}\n"
		"\n"
		"int Length(const char* s)\n"
		"{\n"
		"	int n = 0;\n"
		"	while (*s++)\n"
		"		n++;\n"
		"	return n;\n"
		"}\n"
		"\n"
		"int Classify(int x)\n"
		"{\n"
		"	switch (x)\n"
		"	{\n"
		"	case Red: return 100;\n"
		"	case Green: return 200;\n"
		"	case Blue:\n"
		"	case 7: return 300;\n"
		"	default: break;\n"
		"	}\n"
		"	return -1;\n"
		"}\n"
		"\n"
		"int main()\n"
		"{\n"
		"	int a[5] = {1, 2, 3, 4, 5};\n"
		"	int r = 0;\n"
		"	for (int i = 0; i < N; i++)\n"
		"		gTable[i] = i * i;\n"
		"	if (Sum(gTable, N) != 285) return 1;\n"
		"	if (Sum(a, 5) != 15) return 2;\n"
		"	if (Length(gName) != 5) return 3;\n"
		"	if (Length(\"abc\\n\") != 4) return 4;\n"
		"	if (Classify(5) != 200 || Classify(6) != 300 || Classify(7) != 300 || Classify(0) != 100 || Classify(9) != -1) return 5;\n"
		"	if (!(gCount > 2u)) return 6;\n"
		"	int* p = &a[1];\n"
		"	*p = 20;\n"
		"	p[1] += 10;\n"
		"	if (a[1] != 20 || a[2] != 13) return 7;\n"
		"	p++;\n"
		"	if (*p != 13 || p - a != 2) return 8;\n"
		"	r = a[0] ? 7 : 8;\n"
		"	if (r != 7) return 9;\n"
		"	r = (a[0] > 1 && Length(\"x\")) || (a[0] == 1 && !a[4]);\n"
		"	if (r != 0) return 10;\n"
		"	int k = 0;\n"
		"	do { k += 3; } while (k < 10);\n"
		"	if (k != 12) return 11;\n"
		"	for (k = 0; ; k++) { if (k == 5) break; if (k & 1) continue; r++; }\n"
		"	if (r != 3) return 12;\n"
		"	char buf[4] = \"ab\";\n"
		"	if (buf[1] != 'b' || buf[3] != 0) return 13;\n"
		"	if (gName[0] != 'H') return 14;\n"
		"	if (int z = Sum(a, 2)) { if (z != 21) return 15; } else return 16;\n"
		"	int m[3];\n"
		"	int* q = m + 3;\n"
		"	while (q != m) *--q = 9;\n"
		"	if (m[0] + m[2] != 18 || *(m + 1) != 9 || 2[m] != 9) return 17;\n"
		"	return 0;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorPrograms(void)
{
	AssertInt(6765, TestCPP65Main(
		"int Fibonacci(int n)\n"
		"{\n"
		"	if (n < 2)\n"
		"		return n;\n"
		"	return Fibonacci(n - 1) + Fibonacci(n - 2);\n"
		"}\n"
		"int main() { return Fibonacci(20); }\n"));

	AssertInt(168, TestCPP65Main(
		"bool gComposite[1000];\n"
		"int main()\n"
		"{\n"
		"	int iCount = 0;\n"
		"	for (int i = 2; i < 1000; i++)\n"
		"	{\n"
		"		if (gComposite[i])\n"
		"			continue;\n"
		"		iCount++;\n"
		"		for (int j = i * i; j < 1000; j += i)\n"
		"			gComposite[j] = true;\n"
		"	}\n"
		"	return iCount;\n"
		"}\n"));

	AssertInt(4, TestCPP65Main(
		"const int N = 6;\n"
		"int gColumns[N];\n"
		"bool Safe(int iRow, int iColumn)\n"
		"{\n"
		"	for (int i = 0; i < iRow; i++)\n"
		"	{\n"
		"		int d = gColumns[i] - iColumn;\n"
		"		if (d == 0 || d == iRow - i || d == i - iRow)\n"
		"			return false;\n"
		"	}\n"
		"	return true;\n"
		"}\n"
		"int Solve(int iRow)\n"
		"{\n"
		"	if (iRow == N)\n"
		"		return 1;\n"
		"	int iSolutions = 0;\n"
		"	for (int c = 0; c < N; c++)\n"
		"	{\n"
		"		if (Safe(iRow, c))\n"
		"		{\n"
		"			gColumns[iRow] = c;\n"
		"			iSolutions += Solve(iRow + 1);\n"
		"		}\n"
		"	}\n"
		"	return iSolutions;\n"
		"}\n"
		"int main() { return Solve(0); }\n"));

	AssertInt(0, TestCPP65Main(
		"int gData[] = { 9, -3, 7, 0, 22, -15, 4, 4, 1000, -1 };\n"
		"void Sort(int* p, int n)\n"
		"{\n"
		"	for (int i = 0; i < n - 1; i++)\n"
		"		for (int j = 0; j < n - 1 - i; j++)\n"
		"			if (p[j] > p[j + 1])\n"
		"			{\n"
		"				int t = p[j];\n"
		"				p[j] = p[j + 1];\n"
		"				p[j + 1] = t;\n"
		"			}\n"
		"}\n"
		"int main()\n"
		"{\n"
		"	Sort(gData, sizeof(gData) / sizeof(int));\n"
		"	for (int i = 1; i < 10; i++)\n"
		"		if (gData[i - 1] > gData[i])\n"
		"			return i;\n"
		"	return gData[0] == -15 && gData[9] == 1000 ? 0 : 99;\n"
		"}\n"));

	AssertInt(0, TestCPP65Main(
		"void Copy(char* d, const char* s) { while ((*d++ = *s++)) {} }\n"
		"int Compare(const char* a, const char* b)\n"
		"{\n"
		"	while (*a && *a == *b) { a++; b++; }\n"
		"	return (unsigned char)*a - (unsigned char)*b;\n"
		"}\n"
		"void Reverse(char* s)\n"
		"{\n"
		"	char* e = s;\n"
		"	while (*e) e++;\n"
		"	while (s < --e) { char c = *s; *s++ = *e; *e = c; }\n"
		"}\n"
		"int main()\n"
		"{\n"
		"	char sz[16];\n"
		"	Copy(sz, \"65C64\");\n"
		"	if (Compare(sz, \"65C64\") != 0) return 1;\n"
		"	Reverse(sz);\n"
		"	if (Compare(sz, \"46C56\") != 0) return 2;\n"
		"	if (Compare(\"abc\", \"abd\") >= 0) return 3;\n"
		"	if (Compare(\"\\xFF\", \"a\") <= 0) return 4;\n"
		"	return 0;\n"
		"}\n"));

	AssertInt(111, TestCPP65Main(
		"unsigned Gcd(unsigned a, unsigned b) { while (b) { unsigned t = a % b; a = b; b = t; } return a; }\n"
		"int Collatz(int n) { int s = 0; while (n != 1) { n = (n & 1) ? 3 * n + 1 : n / 2; s++; } return s; }\n"
		"int main() { return Gcd(1071, 462) == 21 && Gcd(17, 5) == 1 ? Collatz(27) : -1; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Where in szText szLabel is defined, or -1.
//
//////////////////////////////////////////////////////////////////////////
static int TestCPP65GeneratorLabelAt(CChars* pszText, const char* szLabel)
{
	const char*	sz;

	sz = strstr(pszText->Text(), szLabel);
	return sz ? (int)(sz - pszText->Text()) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Functions wait to be generated in the order they were first called, those
// they call after everything already waiting: Run calls A then B, A calls C
// and B calls D, so they are written A, B, C, D.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorQueueOrder(void)
{
	CChars	szAssembly;
	CChars	szErrors;
	int		iA;
	int		iB;
	int		iC;
	int		iD;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors,
		"inline int D(int x) { return x * 4; }\n"
		"inline int C(int x) { return x * 3; }\n"
		"inline int B(int x) { return D(x) + 2; }\n"
		"inline int A(int x) { return C(x) + 1; }\n"
		"int Run(int x) { return A(x) + B(x); }\n"));
	AssertString("", szErrors.Text());
	iA = TestCPP65GeneratorLabelAt(&szAssembly, "\n_A__Fi:");
	iB = TestCPP65GeneratorLabelAt(&szAssembly, "\n_B__Fi:");
	iC = TestCPP65GeneratorLabelAt(&szAssembly, "\n_C__Fi:");
	iD = TestCPP65GeneratorLabelAt(&szAssembly, "\n_D__Fi:");
	AssertTrue(iA >= 0);
	AssertTrue(iA < iB);
	AssertTrue(iB < iC);
	AssertTrue(iC < iD);
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Classes: fields, member functions (this in X), constructors, destructors,
// single inheritance, virtual functions, static members and overloads.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorClasses(void)
{
	//Objects by value: arguments are copies, results are made in the caller's temporaries.
	AssertInt(1, TestCPP65Main(
		"struct SPoint { int x; int y; char c; };\n"
		"SPoint Make(int x, int y) { SPoint p; p.x = x; p.y = y; p.c = 'c'; return p; }\n"
		"int Sum(SPoint p) { int s = p.x + p.y; p.x = 1000; return s; }\n"
		"SPoint Swap(SPoint p) { int t = p.x; p.x = p.y; p.y = t; return p; }\n"
		"SPoint Twice(SPoint p) { return Swap(Swap(p)); }\n"
		"SPoint Aggregate(int i) { return { i, i * 2, 'a' }; }\n"
		"int Depth(int n) { SPoint p = Make(n, n); if (n == 0) return 0; return Make(n, 0).x + Depth(n - 1); }\n"
		"int main()\n"
		"{\n"
		"\tSPoint a = Make(3, 4); SPoint b; b = Swap(a); SPoint c(Twice(a));\n"
		"\tint i = Sum(a); int j = Make(7, 8).y; int k = Sum(Swap(Make(1, 2)));\n"
		"\treturn a.x == 3 && b.x == 4 && b.y == 3 && c.x == 3 && c.y == 4 && c.c == 'c' && i == 7 && j == 8 && k == 3 && Aggregate(5).y == 10 && Depth(10) == 55 && sizeof(SPoint) == 12;\n"
		"}\n"));

	//A class without a copy constructor whose fields have them: its bytes, then the fields' copy constructors.
	AssertInt(1, TestCPP65Main(
		"int giCopies = 0;\n"
		"struct CInner { int i; CInner() { i = 0; } CInner(const CInner& c) { i = c.i + 100; giCopies++; } };\n"
		"struct CBase { int b; CBase() { b = 0; } CBase(const CBase& c) { b = c.b + 1; giCopies++; } };\n"
		"struct CMiddle { CInner aInner[2]; char c; };\n"
		"struct COuter : CBase { int x; CMiddle sMiddle; CInner sInner; };\n"
		"COuter Copy(COuter o) { return o; }\n"
		"int main()\n"
		"{\n"
		"\tCOuter a; a.b = 5; a.x = 7; a.sMiddle.aInner[1].i = 3; a.sMiddle.c = 'q'; a.sInner.i = 9;\n"
		"\tCOuter b = Copy(a);\n"
		"\treturn b.b == 7 && b.x == 7 && b.sMiddle.aInner[1].i == 203 && b.sMiddle.aInner[0].i == 200 && b.sMiddle.c == 'q' && b.sInner.i == 209 && giCopies == 8;\n"
		"}\n"));

	//Copy constructors, destructors of temporaries and arguments, operators and a template like BaseLib's SVec3.
	//Objects made by calls and operators are made where they go (as C++17 requires), so the only copy is Dot's
	//argument.
	AssertInt(1, TestCPP65Main(
		"int giCopies = 0; int giDestroyed = 0;\n"
		"template<class M>\n"
		"class SVec\n"
		"{\n"
		"public:\n"
		"\tM x; M y;\n"
		"\tSVec() {}\n"
		"\tSVec(M x, M y) { this->x = x; this->y = y; }\n"
		"\tSVec(const SVec& v) { x = v.x; y = v.y; giCopies++; }\n"
		"\tSVec& operator = (const SVec& v) { x = v.x; y = v.y; return *this; }\n"
		"\tSVec operator + (const SVec& v) const { return SVec(x + v.x, y + v.y); }\n"
		"\tSVec operator - () const { return SVec(-x, -y); }\n"
		"\tbool operator == (const SVec& v) const { return x == v.x && y == v.y; }\n"
		"\tbool operator != (const SVec& v) const { return !(*this == v); }\n"
		"\tM Dot(SVec v) const { return x * v.x + y * v.y; }\n"
		"};\n"
		"template<class M>\n"
		"SVec<M> operator * (M f, const SVec<M>& v) { return SVec<M>(f * v.x, f * v.y); }\n"
		"struct CCounted { int i; CCounted(int i) { this->i = i; } ~CCounted() { giDestroyed += i; } int Get() { return i; } };\n"
		"CCounted MakeCounted(int i) { return CCounted(i); }\n"
		"int Take(CCounted c) { return c.i; }\n"
		"struct CShape { virtual SVec<int> Centre() { return SVec<int>(1, 1); } };\n"
		"struct CBox : CShape { int w; CBox() { w = 6; } SVec<int> Centre() { return SVec<int>(w / 2, w); } };\n"
		"SVec<int> Centre(CShape* p) { return p->Centre(); }\n"
		"int main()\n"
		"{\n"
		"\tSVec<int> a(1, 2); SVec<int> b(10, 20);\n"
		"\tSVec<int> c = a + b + a;\n"
		"\tSVec<int> d = -c;\n"
		"\tSVec<int> e = 3 * a;\n"
		"\tint iCopies = giCopies;\n"
		"\tint iDot = a.Dot(b);\n"
		"\tbool bEqual = (a + a == SVec<int>(2, 4)) && (a != b);\n"
		"\tint iGot = MakeCounted(5).Get() + Take(CCounted(7)) + Take(MakeCounted(11));\n"
		"\tCBox cBox; SVec<int> f = Centre(&cBox);\n"
		"\treturn c.x == 12 && c.y == 24 && d.x == -12 && e.y == 6 && iDot == 50 && bEqual && iGot == 23 && giDestroyed == 23 && f.x == 3 && f.y == 6 && iCopies == 0 && giCopies == 1;\n"
		"}\n"));

	//Multiple polymorphic bases: secondary vtables with thunks, overridden at two levels, and a secondary
	//base's own secondary vtable.
	AssertInt(42 + 1000 * 140 + 8 + 10 * 8 + 100000 * 3 + 7, TestCPP65Main(
		"struct CForce1 { virtual void Force1() {} };\n"
		"struct CForce2 { virtual void Force2() {} };\n"
		"struct CKill { int k; virtual int Kill() { return 1; } virtual ~CKill() {} };\n"
		"struct CName : CForce1, CForce2 { virtual int Size() { return 1; } virtual int Three() { return 3; } };\n"
		"struct CBoth : CName, CKill { int miValue; CBoth() { miValue = 40; } int Kill() override { return miValue + 2; } int Size() { return 8; } };\n"
		"struct CMore : CBoth { int Kill() { return 100 + miValue; } void Force2() {} };\n"
		"struct CLast : CForce1, CMore { int miSeven; CLast() { miSeven = 7; } int Three() { return miSeven; } };\n"
		"int Call(CKill* p) { return p->Kill(); }\n"
		"int Size(CName* p) { return p->Size(); }\n"
		"int Three(CName* p) { return p->Three(); }\n"
		"int main()\n"
		"{\n"
		"\tCBoth b; CMore m; CLast l;\n"
		"\tCBoth c = b;\n"
		"\tCForce2* pf = &m; pf->Force2();\n"
		"\treturn Call(&b) + 1000 * Call(&m) + Size(&c) + 10 * m.Size() + 100000 * Three(&b) + Three(&l) - 100000 * 0 + (Call(&l) - 140);\n"
		"}\n"));

	STestCPP65Run	sRun;
	CChars			szAssembly;
	CChars			szErrors;

	AssertInt(3914, TestCPP65Main(
		"struct Point\n"
		"{\n"
		"	int x;\n"
		"	int y;\n"
		"	int Sum() { return x + y; }\n"
		"	void Move(int dx, int dy) { x += dx; y += dy; }\n"
		"};\n"
		"\n"
		"int main()\n"
		"{\n"
		"	Point p;\n"
		"	p.x = 3;\n"
		"	p.y = 4;\n"
		"	p.Move(10, 20);\n"
		"	Point* q = &p;\n"
		"	q->Move(1, 1);\n"
		"	return q->Sum() * 100 + p.x;\n"
		"}\n"));

	//Describe is 254 for the square and 123 for the triangle.  The triangle is destroyed
	//first (~Shape logs 3), then the square (~Square logs 9, ~Shape 1).
	AssertInt(37725791, TestCPP65Main(
		"int gLog = 0;\n"
		"\n"
		"struct Shape\n"
		"{\n"
		"	int mid;\n"
		"	Shape(int id) : mid(id) {}\n"
		"	virtual int Area() { return 0; }\n"
		"	virtual int Sides() = 0;\n"
		"	virtual ~Shape() { gLog = gLog * 10 + mid; }\n"
		"	int Describe() { return Area() * 10 + Sides(); }\n"
		"};\n"
		"\n"
		"class Square : public Shape\n"
		"{\n"
		"public:\n"
		"	int mside = 2;\n"
		"	Square(int id, int side);\n"
		"	int Area() override { return mside * mside; }\n"
		"	int Sides() override { return 4; }\n"
		"	~Square() { gLog = gLog * 10 + 9; }\n"
		"};\n"
		"\n"
		"Square::Square(int id, int side) : Shape(id), mside(side) {}\n"
		"\n"
		"struct Triangle : Shape\n"
		"{\n"
		"	int mbase;\n"
		"	int mheight;\n"
		"	Triangle(int b, int h) : Shape(3) { mbase = b; mheight = h; }\n"
		"	int Area() { return mbase * mheight / 2; }\n"
		"	int Sides() { return 3; }\n"
		"};\n"
		"\n"
		"int Total(Shape* p, Shape* q) { return p->Describe() + q->Describe(); }\n"
		"\n"
		"int main()\n"
		"{\n"
		"	int r;\n"
		"	{\n"
		"		Square s(1, 5);\n"
		"		Triangle t(4, 6);\n"
		"		Shape* ps = &s;\n"
		"		r = Total(ps, &t) * 1000 + s.Describe();\n"
		"	}\n"
		"	return r * 100 + gLog;\n"
		"}\n"));

	AssertInt(0, TestCPP65Main(
		"int gOrder = 0;\n"
		"\n"
		"struct Counter\n"
		"{\n"
		"	static int sCount;\n"
		"	static int Count() { return sCount; }\n"
		"	int mvalue;\n"
		"	Counter() { mvalue = 7; sCount++; }\n"
		"	Counter(int v) { mvalue = v; sCount++; }\n"
		"	Counter(int a, int b) : mvalue(a * b) { sCount++; }\n"
		"	~Counter() { sCount--; gOrder = gOrder * 10 + mvalue % 10; }\n"
		"	Counter* Self() { return this; }\n"
		"};\n"
		"int Counter::sCount = 0;\n"
		"\n"
		"struct Node { int v; Node* next; };\n"
		"struct Pair { int a = 1; char b = 'x'; short c; };\n"
		"\n"
		"Counter gGlobal(5);\n"
		"\n"
		"int Overload(int a) { return 1; }\n"
		"int Overload(char* p) { return 2; }\n"
		"int Overload(int a, int b) { return 3; }\n"
		"\n"
		"int Find(int n)\n"
		"{\n"
		"	Counter c(n);\n"
		"	for (int i = 0; i < 10; i++)\n"
		"	{\n"
		"		Counter d(i);\n"
		"		if (i == n) return i * 100 + Counter::Count();\n"
		"		if (i > 5) break;\n"
		"	}\n"
		"	return -1;\n"
		"}\n"
		"\n"
		"int main()\n"
		"{\n"
		"	if (Counter::Count() != 1) return 1;\n"
		"	Counter a;\n"
		"	Counter b(3, 4);\n"
		"	Counter arr[3];\n"
		"	if (Counter::Count() != 6 || a.mvalue != 7 || b.mvalue != 12 || arr[2].mvalue != 7) return 2;\n"
		"	if (b.Self() != &b || b.Self()->mvalue != 12) return 3;\n"
		"	Node n3 = {3, 0};\n"
		"	Node n2 = {2, &n3};\n"
		"	Node n1 = {1, &n2};\n"
		"	if (n1.next->next->v != 3) return 4;\n"
		"	Pair p;\n"
		"	if (p.a != 1 || p.b != 'x') return 5;\n"
		"	Pair q = p;\n"
		"	q.a = 9;\n"
		"	if (q.b != 'x' || p.a != 1) return 6;\n"
		"	p = q;\n"
		"	if (p.a != 9) return 7;\n"
		"	if (Overload(1) != 1 || Overload(\"s\") != 2 || Overload(1, 2) != 3) return 8;\n"
		"	if (Find(2) != 208) return 9;\n"
		"	if (Counter::Count() != 6) return 10;\n"
		"	if (Find(8) != -1 || Counter::Count() != 6) return 11;\n"
		"	if (gGlobal.mvalue != 5) return 12;\n"
		"	return 0;\n"
		"}\n"));

	//Locals are destroyed last first at the end of their block, globals last first by
	//their R_Finalise after main.  Nothing uses gA and gB, so the linker leaves them (and
	//their constructors and destructors) out...
	AssertTrue(TestCPP65Begin(&sRun,
		"struct D\n"
		"{\n"
		"	int m;\n"
		"	D(int v) : m(v) {}\n"
		"	~D() { int* p = (int*)0x100000; *p = *p * 10 + m; }\n"
		"};\n"
		"D gA(1);\n"
		"D gB(2);\n"
		"int main() { { D x(3); D y(4); } return *(int*)0x100000; }\n"));
	AssertTrue(TestCPP65Run(&sRun, 100000) < 100000);
	AssertInt(43, (int32)TestCPP65MPU(&sRun)->GetA());
	AssertInt(43, (int32)sRun.pcContext->GetLong(TEST_CPP65_RESULTS));
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
	TestCPP65End(&sRun);

	//...unless they are marked used.
	AssertTrue(TestCPP65Begin(&sRun,
		"struct D\n"
		"{\n"
		"	int m;\n"
		"	D(int v) : m(v) {}\n"
		"	~D() { int* p = (int*)0x100000; *p = *p * 10 + m; }\n"
		"};\n"
		"D gA __attribute__((used)) (1);\n"
		"D gB __attribute__((__used__)) (2);\n"
		"int main() { { D x(3); D y(4); } return *(int*)0x100000; }\n"));
	AssertTrue(TestCPP65Run(&sRun, 100000) < 100000);
	AssertInt(43, (int32)TestCPP65MPU(&sRun)->GetA());
	AssertInt(4321, (int32)sRun.pcContext->GetLong(TEST_CPP65_RESULTS));
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
	TestCPP65End(&sRun);

	//A class's vtable is written when an object of the class is made.
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "struct A { int m; virtual int f() { return m; } };\nint Call(A* p) { return p->f(); }\nint Make() { A a; return Call(&a); }"));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains(
		"_A__2:\n"
		"\t\t.long _A__f\n"));
	szErrors.Kill();
	szAssembly.Kill();

	//A field of an unnamed nested class.
	AssertInt(1, TestCPP65Main(
		"struct COuter { int a; struct { short x; int y; } sInner; char c; void Set() { a = 1; sInner.x = 2; sInner.y = 3; c = 4; } };\n"
		"int main() { COuter o; o.Set(); return o.a + o.sInner.x + o.sInner.y + o.c == 10 && sizeof(COuter) == 16; }\n"));

	//An unnamed union in a class template (like BaseLib's CStackMemory) is a different class in each instance.
	AssertInt(1, TestCPP65Main(
		"template<int I> struct CStack { union { char ac[I]; char* pc; } u; int Size() { return sizeof(u); } char* Init() { u.pc = 0; return u.ac; } int Fits(int i); };\n"
		"template<int I> int CStack<I>::Fits(int i) { short s = (short)I; return (i > I) ? -s : I * 2; }\n"
		"typedef struct { int a; } SPlain;\n"
		"template<class M> int Plain(M m) { SPlain s; s.a = (int)m; return s.a; }\n"
		"int main() { CStack<16> a; CStack<40> b; return a.Size() == 16 && b.Size() == 40 && a.Init() == (char*)&a && Plain(3) == 3 && a.Fits(17) == -16 && b.Fits(17) == 80; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// extern declares a global without defining it, and so does extern "C" without
// braces (as if it were extern); with an initialiser, or in extern "C" { }, it is a
// definition.  A second definition would be an error.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorExtern(void)
{
	CChars	szAssembly;
	CChars	szErrors;

	AssertInt(7 + 5 + 3 + 2, TestCPP65Main(
		"extern int gPlain;\n"
		"extern \"C\" int gCount;\n"
		"extern \"C\" int gInitialised = 5;\n"
		"extern int gExtern = 3;\n"
		"extern \"C\" { int gBraced = 2; }\n"
		"int gPlain = 0;\n"
		"int gCount = 7;\n"
		"int main() { return gCount + gInitialised + gExtern + gBraced + gPlain; }\n"));

	//Only declared: it is an external of the object, not data.
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "extern \"C\" char gStart;\nint Get() { return (int)&gStart; }\n"));
	AssertString("", szErrors.Text());
	AssertFalse(szAssembly.Contains("_gStart:"));
	AssertTrue(szAssembly.Contains("cpy A, _gStart"));
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib's CArrayTemplate, with the 65C64's standard headers.  The CArrayBlock
// functions it calls are in ArrayBlockStub.h.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorArrayTemplate(void)
{
	AssertInt(268, TestCPP65MainFile("ArrayTemplateInt.cpp"));
	AssertInt(553, TestCPP65MainFile("ArrayTemplateStruct.cpp"));

	//Every member (CArrayTemplate<int> adds none to CArrayTemplateBase<int, CArrayBlock>, whose they are): the 41
	//CArrayBlock functions they call are in ArrayBlock.cpp.
	AssertInt(41, TestCPP65Assemble("#include \"BaseLib/ArrayTemplate.h\"\ntemplate class CArrayTemplateBase<int, CArrayBlock>;\nint main() { return 0; }\n"));
	//ArrayBlock.cpp itself compiles and assembles.  Its externals (about 30) are the functions and globals of
	//other BaseLib files and the C library; the count isn't pinned as BaseLib changes.
	AssertTrue(TestCPP65AssembleLibraryFile("BaseLib" _FS_ "ArrayBlock.cpp") > 0);
	AssertInt(41, TestCPP65Assemble("#include \"BaseLib/ArrayTemplate.h\"\nstruct SNode { SNode* psNext; char c; SNode() { psNext = 0; c = 'n'; } };\ntemplate class CArrayTemplateBase<SNode, CArrayBlock>;\nint main() { return 0; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// CArrayTemplate<CTestClass> in a project of three translation units: Main.cpp,
// TestClass.cpp (CTestClass, and a function that also uses the array) and
// ArrayBlockStub.cpp (the CArrayBlock functions).  Each unit is an object; the
// inline and template functions both use are written by both, each in a COMDAT
// section, and the linker keeps the first.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorProject(void)
{
	static const char*	aszUnits[] = { "Input/CPP65/ArrayTemplateProject/Main.cpp", "Input/CPP65/ArrayTemplateProject/TestClass.cpp", "Input/CPP65/ArrayTemplateProject/ArrayBlockStub.cpp", NULL };
	STestCPP65Run		sRun;
	CChars				szMap;

	szMap.Init();
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", NULL, &szMap));
	AssertTrue(TestCPP65Run(&sRun, 1000000) < 1000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
	AssertInt(4031, (int32)TestCPP65MPU(&sRun)->GetA());
	TestCPP65End(&sRun);

	//Get is used by Main.cpp and TestClass.cpp: TestClass.cpp's copy is dropped.  No unit has global objects
	//(CTestClass::siMade is constant data), so there is no init table.
	AssertTrue(szMap.Contains("  text._CArrayTemplateBase__T_C10CTestClass_C11CArrayBlock__Get comdat text._CArrayTemplateBase__T_C10CTestClass_C11CArrayBlock__Get (TestClass.cpp)\n"));
	AssertFalse(szMap.Contains(" init "));
	szMap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The labels szSource (a unit, not a program) uses and doesn't define, sorted and
// space separated.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPP65GeneratedExternals(CChars* pszDest, const char* szSource)
{
	CChars		szAssembly;
	CChars		szErrors;
	CArrayChars	aszExternals;
	size		i;

	szAssembly.Init();
	szErrors.Init();
	aszExternals.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, szSource, false, &aszExternals));
	AssertString("", szErrors.Text());
	aszExternals.QuickSort(true);
	pszDest->Init();
	for (i = 0; i < aszExternals.NumElements(); i++)
	{
		if (i != 0)
		{
			pszDest->Append(' ');
		}
		pszDest->Append(aszExternals.Get(i));
	}
	aszExternals.Kill();
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// extern template class SBox<int>; and extern template int Twice<int>(int);: the
// unit doesn't generate the instances' functions, it uses another unit's.  What is
// inline (defined in the class, or declared inline) and what the compiler writes
// is still generated.  template class SBox<int>; generates them, also after an
// extern one, in the order they are defined.  [temp.explicit]
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorExternTemplates(void)
{
	static const char*	szTemplates = "\
template<class M> struct SBox { M m; M Get(void); void Set(M x) { m = x; } virtual int Kind(void); };\n\
template<class M> M SBox<M>::Get(void) { return m; }\n\
template<class M> int SBox<M>::Kind(void) { return 1; }\n\
template<class M> inline M Half(M m) { return m / 2; }\n\
template<class T> T Twice(T t) { return t + t; }\n\
template<class T> inline T Thrice(T t) { return t + t + t; }\n\
template<class T> constexpr T Square(T t) { return t * t; }\n\
int Use(void) { SBox<int> s; s.Set(3); return s.Get() + s.Kind() + Twice(4) + Thrice(5) + Square(6) + Twice((short)1) + Half(8); }\n";
	CChars				szSource;
	CChars				szExternals;
	CChars				szAssembly;
	CChars				szErrors;

	//Get and Kind (the vtable SBox's constructor writes names it) and Twice<int> are Instances.cpp's.
	szSource.Init(szTemplates);
	szSource.Insert(szSource.Find("int Use"), "extern template struct SBox<int>;\nextern template int Twice<int>(int);\nextern template int Thrice<int>(int);\nextern template int Square(int);\n");
	TestCPP65GeneratedExternals(&szExternals, szSource.Text());
	AssertString("_SBox__T_i__Get _SBox__T_i__Kind _Twice__T_i__Fi", szExternals.Text());
	szExternals.Kill();
	szSource.Kill();

	//Nothing extern: every instance is the unit's.
	TestCPP65GeneratedExternals(&szExternals, szTemplates);
	AssertString("", szExternals.Text());
	szExternals.Kill();

	//The explicit instantiations after the extern ones generate them.
	szSource.Init(szTemplates);
	szSource.Insert(szSource.Find("int Use"), "extern template class SBox<int>;\nextern template int Twice(int);\n");
	szSource.Append("template class SBox<int>;\ntemplate int Twice<int>(int);\n");
	TestCPP65GeneratedExternals(&szExternals, szSource.Text());
	AssertString("", szExternals.Text());
	szExternals.Kill();
	szSource.Kill();

	//An explicit instantiation alone generates every function of the instance, called or not.
	TestCPP65GeneratedExternals(&szExternals, "template<class M> struct SBox { M m; M Get(void); void Set(M x) { m = x; } };\ntemplate<class M> M SBox<M>::Get(void) { return m; }\ntemplate<class T> T Twice(T t) { return t + t; }\ntemplate struct SBox<char>;\ntemplate long Twice(long);\n");
	AssertString("", szExternals.Text());
	szExternals.Kill();

	//Its functions are generated in the order they are defined (as a class's that isn't a template are), not the
	//order the class declares them: what the inliner makes of them depends on it.
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "template<class M> struct SOrder { M m; M Second(void); M First(void); };\ntemplate<class M> M SOrder<M>::First(void) { return m; }\ntemplate<class M> M SOrder<M>::Second(void) { return m + 1; }\ntemplate struct SOrder<int>;\n"));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Find("text._SOrder__T_i__First") < szAssembly.Find("text._SOrder__T_i__Second"));
	AssertTrue(szAssembly.Find("text._SOrder__T_i__Second") != ARRAY_ELEMENT_NOT_FOUND);
	szErrors.Kill();
	szAssembly.Kill();

	//Also one called before its definition was seen (waiting since its definition, the instance laid out before it).
	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "template<class M> struct SOrder { M m; M Second(void); M First(void); };\nSOrder<int> gsOrder;\nint Early(void) { return gsOrder.Second(); }\ntemplate<class M> M SOrder<M>::First(void) { return m; }\ntemplate<class M> M SOrder<M>::Second(void) { return m + 1; }\ntemplate struct SOrder<int>;\n"));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Find("text._SOrder__T_i__First") < szAssembly.Find("text._SOrder__T_i__Second"));
	AssertTrue(szAssembly.Find("text._SOrder__T_i__Second") != ARRAY_ELEMENT_NOT_FOUND);
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A static const member initialised in its class is a constant: an array size, a
// template argument, a case label, a static local's initialiser, a condition;
// named by its class (SNarrow::Max), by a template parameter bound to its class
// (SIZE::Max) and in its class (Half, which depends on SIZE).  Each instance has
// its own (STwice<7> and STwice<8>, SArray<SNarrow> and SArray<SWide>).  10 + 17 +
// 1 + 2 + 14 + 16 + 100 + 50 + 50 + 500.
//
//////////////////////////////////////////////////////////////////////////
const char* gszTestCPP65StaticConstMembers = "\
struct SNarrow { static const int Max = 100; static const bool Check = true; };\n\
struct SWide { static const int Max = 1000; static const bool Check = false; };\n\
template<int N> struct SBuffer { char ac[N]; };\n\
template<int N> struct STwice { static const int Value = N * 2; };\n\
char gac[SNarrow::Max / 10];\n\
template<class SIZE> struct SArray { char ac[SIZE::Max / 10]; SBuffer<SIZE::Max / 50> s; static const int Half = SIZE::Max / 2; char ah[Half / 10]; int HalfOf(void) { return Half; } };\n\
template<class SIZE> int Kind(void) { switch (SIZE::Max) { case SNarrow::Max: return 1; } return 0; }\n\
template<class SIZE> int Checked(void) { if (SIZE::Check) { return 2; } return 3; }\n\
int main(void) { SArray<SNarrow> s; SArray<SWide> sw; static int si = SNarrow::Max; return (int)sizeof(gac) + (int)sizeof(s) + Kind<SNarrow>() + Checked<SNarrow>() + STwice<7>::Value + STwice<8>::Value + si + SArray<SNarrow>::Half + s.HalfOf() + sw.HalfOf(); }\n";


void TestCPP65GeneratorStaticConstMembers(void)
{
	AssertInt(760, TestCPP65Main(gszTestCPP65StaticConstMembers));
}


//////////////////////////////////////////////////////////////////////////
//
// A name in a template with a qualifier the parser can't resolve, because it
// depends on the template's arguments: TEMPLATE::SizePolicy::NotFound, where
// SizePolicy is a typedef of TEMPLATE's base (BaseLib's array templates).  As a
// value, an array size, in a type and calling its static function
// (TEMPLATE::SizePolicy::Twice(iLocal)).  1 + 77 + 11 + 154 + 30.
//
//////////////////////////////////////////////////////////////////////////
const char* gszTestCPP65NestedQualifiers = "\
struct SPolicy { typedef short Count; static const Count NotFound = 77; static Count Twice(Count n) { return (Count)(n * 2); } };\n\
template<class SIZE> struct SBlock { typedef SIZE SizePolicy; typedef typename SIZE::Count Count; Count miUsed; };\n\
struct CBlock : SBlock<SPolicy> {};\n\
template<class M, class TEMPLATE> struct SPrimitive : TEMPLATE { typename TEMPLATE::Count Find(M m) { if (m == 3) { return 1; } return TEMPLATE::SizePolicy::NotFound; } char ac[TEMPLATE::SizePolicy::NotFound / 7]; typename TEMPLATE::SizePolicy::Count Twice(void) { return (typename TEMPLATE::SizePolicy::Count)(TEMPLATE::SizePolicy::NotFound * 2); } typename TEMPLATE::Count Calls(typename TEMPLATE::Count iParam) { typename TEMPLATE::Count iLocal; iLocal = 5; return (typename TEMPLATE::Count)(TEMPLATE::SizePolicy::Twice(iLocal) + TEMPLATE::SizePolicy::Twice(iParam + 1)); } };\n\
int main(void) { SPrimitive<int, CBlock> s; return s.Find(3) + s.Find(4) + (int)sizeof(s.ac) + s.Twice() + s.Calls(9); }\n";


void TestCPP65GeneratorNestedQualifiers(void)
{
	AssertInt(273, TestCPP65Main(gszTestCPP65NestedQualifiers));
}


//////////////////////////////////////////////////////////////////////////
//
// A class template's functions defined outside it after an instance was laid out
// (SLate<int> by its global, as CChars is by a header Chars.cpp includes before
// CCharsBase's functions): the instance gets them, one called before its definition is
// generated, and an explicit instantiation generates them.  7 + 20 + 15.
//
//////////////////////////////////////////////////////////////////////////
const char* gszTestCPP65LateMemberDefinitions = "\
template<class M> struct SLate { M m; M Get(void); M Twice(void); };\n\
SLate<int> gsLate;\n\
SLate<char> gsLateChar;\n\
int UseLate(void) { return gsLate.Get(); }\n\
template<class M> M SLate<M>::Get(void) { return (M)(m + 5); }\n\
template<class M> M SLate<M>::Twice(void) { return (M)(m * 2); }\n\
template struct SLate<char>;\n\
int main(void) { gsLate.m = 2; gsLateChar.m = 10; return UseLate() + gsLateChar.Twice() + gsLateChar.Get(); }\n";


void TestCPP65GeneratorLateMemberDefinitions(void)
{
	AssertInt(42, TestCPP65Main(gszTestCPP65LateMemberDefinitions));
}


//////////////////////////////////////////////////////////////////////////
//
// A size policy of BaseLib's ArrayTemplatesPlan.txt shape in a project: Counter.h
// declares its instances extern, Instances.cpp instantiates them and Main.cpp uses
// them.  Main.cpp writes none of the instances' functions that aren't inline.  Its
// static const members are constants: array sizes, template arguments, case labels
// and a static local's initialiser.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorExternTemplateProject(void)
{
	static const char*	aszUnits[] = { "Input/CPP65/ExternTemplateProject/Main.cpp", "Input/CPP65/ExternTemplateProject/Instances.cpp", NULL };
	STestCPP65Run		sRun;
	CChars				szMap;
	bool				bBuilt;

	szMap.Init();
	bBuilt = TestCPP65BeginProject(&sRun, aszUnits, "", NULL, &szMap);
	AssertTrue(bBuilt);
	if (bBuilt)
	{
		AssertTrue(TestCPP65Run(&sRun, 1000000) < 1000000);
		AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
		AssertInt(3377, (int32)TestCPP65MPU(&sRun)->GetA());
		TestCPP65End(&sRun);
	}

	//No copy of an instance's function is dropped: Main.cpp didn't write one.  Its inline Init is Main.cpp's.
	AssertFalse(szMap.Contains("__Add comdat"));
	AssertFalse(szMap.Contains("__Tally comdat"));
	AssertFalse(szMap.Contains("_Twice__T_i__Fi comdat"));
	szMap.Kill();
}


//The expected values below are worked out by C++ on the host and must follow IEEE 754.
//Under /fp:fast NaN comparisons (and x != x) are wrong, so the host maths is precise here.
#ifdef _MSC_VER
#pragma float_control(precise, on, push)
#endif // _MSC_VER


//////////////////////////////////////////////////////////////////////////
//
// The result of a op b in C++ for float (bDouble false) or double values given as
// bits: the result's bits for + - * and /, 0 or 1 for comparisons.
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestCPP65ExpectedFloat(const char* szOperator, uint64 ulliA, uint64 ulliB, bool bDouble)
{
	volatile float	fA;
	volatile float	fB;
	volatile float	fResult;
	volatile double	dA;
	volatile double	dB;
	volatile double	dResult;
	uint32			uiA;
	uint32			uiB;
	uint32			uiResult;
	uint64			ulliResult;
	bool			bResult;

	uiA = (uint32)ulliA;
	uiB = (uint32)ulliB;
	memcpy((void*)&fA, &uiA, 4);
	memcpy((void*)&fB, &uiB, 4);
	memcpy((void*)&dA, &ulliA, 8);
	memcpy((void*)&dB, &ulliB, 8);
	fResult = 0;
	dResult = 0;
	if (strcmp(szOperator, "+") == 0)			{ fResult = fA + fB;	dResult = dA + dB; }
	else if (strcmp(szOperator, "-") == 0)		{ fResult = fA - fB;	dResult = dA - dB; }
	else if (strcmp(szOperator, "*") == 0)		{ fResult = fA * fB;	dResult = dA * dB; }
	else if (strcmp(szOperator, "/") == 0)		{ fResult = fA / fB;	dResult = dA / dB; }
	else
	{
		if (strcmp(szOperator, "<") == 0)			bResult = bDouble ? (dA < dB) : (fA < fB);
		else if (strcmp(szOperator, "<=") == 0)		bResult = bDouble ? (dA <= dB) : (fA <= fB);
		else if (strcmp(szOperator, ">") == 0)		bResult = bDouble ? (dA > dB) : (fA > fB);
		else if (strcmp(szOperator, ">=") == 0)		bResult = bDouble ? (dA >= dB) : (fA >= fB);
		else if (strcmp(szOperator, "==") == 0)		bResult = bDouble ? (dA == dB) : (fA == fB);
		else										bResult = bDouble ? (dA != dB) : (fA != fB);
		return bResult ? 1 : 0;
	}
	if (bDouble)
	{
		memcpy(&ulliResult, (void*)&dResult, 8);
		return ulliResult;
	}
	memcpy(&uiResult, (void*)&fResult, 4);
	return uiResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Generates a program that works out a op b for every pair of values, as a value
// (Value) and as a branch (Branch), and checks each against C++, bit for bit.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65FloatOperator(const char* szOperator, bool bDouble)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	const char*		szType;
	const char*		szBits;
	size			uiValues;
	size			i;
	size			j;
	uint32			uiAddress;
	uint64			ulliExpected;
	uint64			ulliActual;
	bool			bCompare;
	int				iBytes;

	static const uint64	aulliFloats[] = { 0, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0x40400000, 0x3EAAAAAB, 0x000116C2, 0x00800000, 0x7F7FFFFF, 0x7F800000, 0xFF800000, 0x7FC00000, 0x7149F2CA, 0x42F6E979, 0xC0E80000, 0x00000001, 0x4B800001 };
	static const uint64	aulliDoubles[] = { 0, 0x8000000000000000ULL, 0x3FF0000000000000ULL, 0xBFF0000000000000ULL, 0x3FE0000000000000ULL, 0x4008000000000000ULL, 0x3FD5555555555555ULL, 0x0000B5E620F48000ULL, 0x0010000000000000ULL, 0x7FEFFFFFFFFFFFFFULL, 0x7FF0000000000000ULL, 0xFFF0000000000000ULL, 0x7FF8000000000000ULL, 0x46293E5939A08CEAULL, 0x405EDD2F1A9FBE77ULL, 0xC01D000000000000ULL, 0x0000000000000001ULL, 0x4340000000000001ULL };
	const uint64*		aulliValues;

	aulliValues = bDouble ? aulliDoubles : aulliFloats;
	uiValues = bDouble ? sizeof(aulliDoubles) / sizeof(uint64) : sizeof(aulliFloats) / sizeof(uint64);
	szType = bDouble ? "double" : "float";
	szBits = bDouble ? "unsigned long long" : "unsigned";
	iBytes = bDouble ? 8 : 4;
	bCompare = (strlen(szOperator) == 2) || (szOperator[0] == '<') || (szOperator[0] == '>');

	szSource.Init();
	szSource.Append(bCompare ? "int" : szType)->Append(" Value(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { return a ")->Append(szOperator)->Append(" b; }\n");
	szSource.Append("int Branch(")->Append(szType)->Append(" a, ")->Append(szType)->Append(" b) { if (a ")->Append(szOperator)->Append(" b) return 1; return 0; }\n");
	szSource.Append(szBits)->Append(" gauiValues[] = {");
	for (i = 0; i < uiValues; i++)
	{
		szSource.Append(aulliValues[i])->Append("ULL, ");
	}
	szSource.Append("};\n");
	szSource.Append("int main()\n{\n");
	szSource.Append("\t")->Append(szBits)->Append("* p = (")->Append(szBits)->Append("*)0x100000;\n");
	szSource.Append("\tfor (int i = 0; i < ")->Append((int)uiValues)->Append("; i++)\n\t{\n");
	szSource.Append("\t\tfor (int j = 0; j < ")->Append((int)uiValues)->Append("; j++)\n\t\t{\n");
	szSource.Append("\t\t\t")->Append(szType)->Append(" a = *(")->Append(szType)->Append("*)&gauiValues[i];\n");
	szSource.Append("\t\t\t")->Append(szType)->Append(" b = *(")->Append(szType)->Append("*)&gauiValues[j];\n");
	if (bCompare)
	{
		szSource.Append("\t\t\t*p++ = Value(a, b);\n");
	}
	else
	{
		szSource.Append("\t\t\t")->Append(szType)->Append(" r = Value(a, b);\n");
		szSource.Append("\t\t\t*p++ = *(")->Append(szBits)->Append("*)&r;\n");
	}
	szSource.Append("\t\t\t*p++ = Branch(a, b);\n");
	szSource.Append("\t\t}\n\t}\n\treturn 0;\n}\n");

	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", NULL };
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 60000000) < 60000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	uiAddress = TEST_CPP65_RESULTS;
	for (i = 0; i < uiValues; i++)
	{
		for (j = 0; j < uiValues; j++)
		{
			ulliExpected = TestCPP65ExpectedFloat(szOperator, aulliValues[i], aulliValues[j], bDouble);
			ulliActual = sRun.pcContext->GetLong(uiAddress);
			if (bDouble)
			{
				ulliActual |= (uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32;
			}
			AssertLongLongIntHex((int64)ulliExpected, ulliActual);
			uiAddress += iBytes;

			//A branch on a value is on it not being zero (a NaN is not).
			if (!bCompare)
			{
				ulliExpected = (((ulliExpected << 1) & (bDouble ? ~(uint64)0 : 0xFFFFFFFF)) != 0) ? 1 : 0;
			}
			AssertLongLongIntHex((int64)ulliExpected, (uint64)sRun.pcContext->GetLong(uiAddress) | (bDouble ? (uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32 : 0));
			uiAddress += iBytes;
		}
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Converts each integer to float and double, and each double (in range) to every
// integer type and to float, on the 65C64 and in C++.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65FloatConversions(void)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	size			i;
	uint32			uiAddress;
	volatile float	fValue;
	volatile double	dValue;
	uint32			uiBits;
	uint64			ulliBits;

	static const int64	alliIntegers[] = { 0, 1, -1, 7, -100, 16777217, -16777217, 2147483647, (int64)0x80000000LL, (int64)0xFFFFFFFFLL, 9007199254740993LL, -9007199254740993LL, 0x7FFFFFFFFFFFFFFFLL, (int64)0x8000000000000000ULL, 123456789123LL };
	static const double	adDoubles[] = { 0.0, -0.0, 0.5, -0.5, 1.9999, -1.9999, 100.75, -128.0, 127.5, 255.9, 32767.0, -32768.0, 65535.5, 2147483647.0, -2147483648.0, 4294967295.0, 1e18, -1e18, 3.4028234e38, 1e-45, 1e-300 };

	szSource.Init();
	szSource.Append("long long galliIntegers[] = {");
	for (i = 0; i < sizeof(alliIntegers) / sizeof(int64); i++)
	{
		szSource.Append((uint64)alliIntegers[i])->Append("ULL, ");
	}
	szSource.Append("};\nunsigned long long gaulliDoubles[] = {");
	for (i = 0; i < sizeof(adDoubles) / sizeof(double); i++)
	{
		memcpy(&ulliBits, &adDoubles[i], 8);
		szSource.Append(ulliBits)->Append("ULL, ");
	}
	szSource.Append("};\n");
	szSource.Append(
		"unsigned* gp = (unsigned*)0x100000;\n"
		"void Float(float f) { *gp++ = *(unsigned*)&f; }\n"
		"void Double(double d) { *gp++ = (unsigned)*(unsigned long long*)&d; *gp++ = (unsigned)(*(unsigned long long*)&d >> 32); }\n"
		"int main()\n"
		"{\n"
		"\tfor (int i = 0; i < ")->Append((int)(sizeof(alliIntegers) / sizeof(int64)))->Append("; i++)\n"
		"\t{\n"
		"\t\tlong long l = galliIntegers[i]; int n = (int)l; unsigned u = (unsigned)l; unsigned long long ul = (unsigned long long)l; short s = (short)l; unsigned char c = (unsigned char)l;\n"
		"\t\tFloat(l); Float(n); Float(u); Float(ul); Float(s); Float(c);\n"
		"\t\tDouble(l); Double(n); Double(u); Double(ul); Double(s); Double(c);\n"
		"\t}\n"
		"\tfor (int i = 0; i < ")->Append((int)(sizeof(adDoubles) / sizeof(double)))->Append("; i++)\n"
		"\t{\n"
		"\t\tdouble d = *(double*)&gaulliDoubles[i]; float f = (float)d;\n"
		"\t\tFloat(f); Double(f);\n"
		"\t\tif (d > -2147483649.0 && d < 2147483648.0) { *gp++ = (int)d; *gp++ = (int)f; } else { *gp++ = 0; *gp++ = 0; }\n"
		"\t\tif (d > -1.0 && d < 4294967296.0) { *gp++ = (unsigned)d; } else { *gp++ = 0; }\n"
		"\t\tif (d > -9.3e18 && d < 9.3e18) { long long l = (long long)d; *gp++ = (unsigned)l; *gp++ = (unsigned)(l >> 32); } else { *gp++ = 0; *gp++ = 0; }\n"
		"\t\tif (d > -129.0 && d < 128.0) { char c = (char)d; *gp++ = c; } else { *gp++ = 0; }\n"
		"\t\tif (d > -1.0 && d < 65536.0) { unsigned short s = (unsigned short)f; *gp++ = s; } else { *gp++ = 0; }\n"
		"\t}\n"
		"\treturn 0;\n"
		"}\n");

	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", NULL };
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 20000000) < 20000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	uiAddress = TEST_CPP65_RESULTS;
	for (i = 0; i < sizeof(alliIntegers) / sizeof(int64); i++)
	{
		int64	l = alliIntegers[i];
		int32	n = (int32)l;
		uint32	u = (uint32)l;
		uint64	ul = (uint64)l;
		int16	sh = (int16)l;
		uint8	c = (uint8)l;

		fValue = (float)l;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		fValue = (float)n;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		fValue = (float)u;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		fValue = (float)ul;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		fValue = (float)sh;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		fValue = (float)c;	memcpy(&uiBits, (void*)&fValue, 4);	AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		dValue = (double)l;		memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		dValue = (double)n;		memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		dValue = (double)u;		memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		dValue = (double)ul;	memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		dValue = (double)sh;	memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		dValue = (double)c;		memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
	}
	for (i = 0; i < sizeof(adDoubles) / sizeof(double); i++)
	{
		double	d = adDoubles[i];
		float	f = (float)d;
		int64	l;

		memcpy(&uiBits, &f, 4);
		AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));	uiAddress += 4;
		dValue = f;	memcpy(&ulliBits, (void*)&dValue, 8);	AssertLongLongIntHex((int64)ulliBits, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));	uiAddress += 8;
		if ((d > -2147483649.0) && (d < 2147483648.0))
		{
			AssertInt((int32)d, (int32)sRun.pcContext->GetLong(uiAddress));
			AssertInt((f >= -2147483648.0f) && (f < 2147483648.0f) ? (int32)f : (int32)0x80000000, (int32)sRun.pcContext->GetLong(uiAddress + 4));
		}
		uiAddress += 8;
		if ((d > -1.0) && (d < 4294967296.0))
		{
			AssertIntHex((uint32)d, sRun.pcContext->GetLong(uiAddress));
		}
		uiAddress += 4;
		if ((d > -9.3e18) && (d < 9.3e18))
		{
			l = (int64)d;
			AssertLongLongIntHex(l, (int64)(sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32)));
		}
		uiAddress += 8;
		if ((d > -129.0) && (d < 128.0))
		{
			AssertInt((int8)d, (int32)sRun.pcContext->GetLong(uiAddress));
		}
		uiAddress += 4;
		if ((d > -1.0) && (d < 65536.0))
		{
			AssertInt((uint16)f, (int32)sRun.pcContext->GetLong(uiAddress));
		}
		uiAddress += 4;
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65's math.cpp on the 65C64 against the C library, bit for bit.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65MathExtras(void)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	double			dExpected;
	uint64			ulliBits;

	//hypot is checked natively too (within an ulp of the correctly rounded hypotl on millions of values).  MSVC's
	//hypotl is its old _hypot, which overflows here, so this is hypot's (correctly rounded) result.
	dExpected = hypot(1e300, 1e300);
	memcpy(&ulliBits, &dExpected, 8);

	szSource.Init();
	szSource.Append(
		"#include <math.h>\n"
		"#include <stdlib.h>\n"
		"unsigned long long gulliExpected = ")->Append(ulliBits)->Append("ULL;\n"
		"int main()\n"
		"{\n"
		"\tint r = 0; char* e; static const double ad[] = { HUGE_VAL, -HUGE_VAL }; double h = hypot(1e300, 1e300);\n"
		"\tif (hypot(3.0, 4.0) == 5.0) r |= 1;\n"
		"\tif (*(unsigned long long*)&h == gulliExpected) r |= 2;\n"
		"\tif ((hypot(INFINITY, NAN) == HUGE_VAL) && (hypot(-NAN, -INFINITY) == HUGE_VAL)) r |= 4;\n"
		"\tif (isnan(hypot(NAN, 1.0)) && (hypot(-0.0, 0.0) == 0.0) && (hypot(1e-310, 0.0) == 1e-310)) r |= 8;\n"
		"\tif ((lround(2.5) == 3) && (lround(-2.5) == -3) && (lround(-0.4) == 0) && (lroundf(1.5f) == 2)) r |= 16;\n"
		"\tif ((llround(1e15 + 0.5) == 1000000000000001LL) && (llroundf(-1.5f) == -2)) r |= 32;\n"
		"\tif (isnan(NAN) && !isnan(1.0) && isnan((double)NAN) && !isnan(2.0f)) r |= 64;\n"
		"\tif (isinf(HUGE_VAL) && isinf(-HUGE_VALF) && !isinf(1e308) && isfinite(1.0) && !isfinite(NAN) && !isfinite(-INFINITY)) r |= 128;\n"
		"\tif ((asinf(1.0f) == (float)1.5707963267948966) && (acosf(1.0f) == 0.0f)) r |= 256;\n"
		"\tif ((strtold(\"2.5x\", &e) == 2.5) && (*e == 'x')) r |= 512;\n"
		"\tif (hypotf(5.0f, 12.0f) == 13.0f) r |= 1024;\n"
		"\tif ((ad[0] > 1e308) && (ad[1] < -1e308) && (HUGE_VAL * 0.5 == HUGE_VAL)) r |= 2048;\n"
		"\treturn r;\n"
		"}\n");

	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/math.cpp", "Libc65/stdlib.cpp", "Libc65/ctype.cpp", NULL };
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 20000000) < 20000000);
	AssertIntHex(4095, (int)TestCPP65MPU(&sRun)->GetA());
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Math(void)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	size			i;
	size			j;
	uint32			uiAddress;
	uint64			ulliBits;
	uint64			aulliExpected[13];
	double			d;
	double			dInteger;
	float			f;
	int				iExponent;
	uint32			uiBits;

	static const double	adValues[] = { 0.0, -0.0, 0.25, -0.5, 0.5, 1.5, -1.5, 2.5, -2.5, 3.75, -3.75, 1e-310, -7e-320, 4503599627370495.5, -4503599627370497.0, 1e300, 123456.789, -0.7, 2.0, 1e22 };

	szSource.Init();
	szSource.Append("#include <math.h>\nunsigned long long gaulliValues[] = {");
	for (i = 0; i < sizeof(adValues) / sizeof(double); i++)
	{
		memcpy(&ulliBits, &adValues[i], 8);
		szSource.Append(ulliBits)->Append("ULL, ");
	}
	szSource.Append("};\n");
	szSource.Append(
		"unsigned long long* gp = (unsigned long long*)0x100000;\n"
		"void Put(double d) { *gp++ = *(unsigned long long*)&d; }\n"
		"int main()\n"
		"{\n"
		"\tint e; double ip;\n"
		"\tfor (int i = 0; i < ")->Append((int)(sizeof(adValues) / sizeof(double)))->Append("; i++)\n"
		"\t{\n"
		"\t\tdouble x = *(double*)&gaulliValues[i]; float f = (float)x;\n"
		"\t\tPut(fabs(x)); Put(sqrt(fabs(x))); Put(trunc(x)); Put(floor(x)); Put(ceil(x)); Put(round(x));\n"
		"\t\tPut(frexp(x, &e)); *gp++ = e; Put(ldexp(x, 10)); Put(modf(x, &ip)); Put(ip); Put(fmod(x, 0.7)); Put(fmod(x, -3.0));\n"
		"\t\t*gp++ = *(unsigned*)&f; float g = sqrtf(fabsf(f)); *gp++ = *(unsigned*)&g; g = floorf(f); *gp++ = *(unsigned*)&g;\n"
		"\t}\n"
		"\treturn 0;\n"
		"}\n");

	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/math.cpp", NULL };
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 60000000) < 60000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	uiAddress = TEST_CPP65_RESULTS;
	for (i = 0; i < sizeof(adValues) / sizeof(double); i++)
	{
		d = adValues[i];
		f = (float)d;
		j = 0;
		aulliExpected[j++] = 0;
		#define CPP65_EXPECT(x)	{ volatile double dExpected = (x); memcpy(&aulliExpected[j], (void*)&dExpected, 8); j++; }
		j = 0;
		CPP65_EXPECT(fabs(d));
		CPP65_EXPECT(sqrt(fabs(d)));
		CPP65_EXPECT(trunc(d));
		CPP65_EXPECT(floor(d));
		CPP65_EXPECT(ceil(d));
		CPP65_EXPECT(round(d));
		CPP65_EXPECT(frexp(d, &iExponent));
		aulliExpected[j++] = (uint64)(int64)iExponent;
		CPP65_EXPECT(ldexp(d, 10));
		CPP65_EXPECT(modf(d, &dInteger));
		CPP65_EXPECT(dInteger);
		CPP65_EXPECT(fmod(d, 0.7));
		CPP65_EXPECT(fmod(d, -3.0));
		#undef CPP65_EXPECT
		for (j = 0; j < 13; j++)
		{
			ulliBits = sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32);
			if (j == 7)
			{
				//The exponent is an int.
				ulliBits = (uint64)(int64)(int32)ulliBits;
			}
			AssertLongLongIntHex((int64)aulliExpected[j], (int64)ulliBits);
			uiAddress += 8;
		}
		memcpy(&uiBits, &f, 4);
		AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress));
		f = sqrtf(fabsf((float)d));
		memcpy(&uiBits, &f, 4);
		AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress + 8));
		f = floorf((float)d);
		memcpy(&uiBits, &f, 4);
		AssertIntHex(uiBits, sRun.pcContext->GetLong(uiAddress + 16));
		uiAddress += 24;
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The distance in ulps between two doubles; 0 for two NaNs.
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestCPP65Ulps(double dActual, double dExpected)
{
	int64	lliActual;
	int64	lliExpected;

	if ((dActual != dActual) || (dExpected != dExpected))
	{
		return ((dActual != dActual) && (dExpected != dExpected)) ? 0 : 0xFFFFFFFFFFFFFFFFULL;
	}
	memcpy(&lliActual, &dActual, 8);
	memcpy(&lliExpected, &dExpected, 8);
	lliActual = (lliActual < 0) ? (int64)0x8000000000000000ULL - lliActual : lliActual;
	lliExpected = (lliExpected < 0) ? (int64)0x8000000000000000ULL - lliExpected : lliExpected;
	return (lliActual > lliExpected) ? (uint64)(lliActual - lliExpected) : (uint64)(lliExpected - lliActual);
}


//////////////////////////////////////////////////////////////////////////
//
// math.cpp's transcendental functions on the 65C64 against the C library's long
// double ones, rounded: within an ulp.  The arguments are special values and ones
// that are hard for each function.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Transcendentals(void)
{
	STestCPP65Run	sRun;
	CChars			szSource;
	size			i;
	size			j;
	uint32			uiAddress;
	uint64			ulliBits;
	double			adActual[10];
	double			adExpected[10];
	double			dX;
	double			dY;

	static const double	adValues[] =
	{
		0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 2.0, 1e-310, -4e-320, 1e-8, 0.1, 0.7853981633974483, 1.5707963267948966, -3.141592653589793,
		2.356194490192345, 10.0, -100.25, 709.78, -745.0, 1e5, 524288.5, 1.2e15, -5.3193726483265414e255, 1.7976931348623157e308,
		0.999999999999, 1.0000000001, 0.1875, 0.30000000000000004, 1.0 / 0.0, -1.0 / 0.0, 0.0 / 0.0
	};
	static const double	adPowPairs[][2] =
	{
		{ 2.0, 10.0 }, { 2.0, -1074.0 }, { 2.0, 0.5 }, { 10.0, -3.0 }, { -2.0, 3.0 }, { -2.0, 4.0 }, { -2.0, 0.5 }, { 0.0, -1.0 },
		{ -0.0, -1.0 }, { -0.0, -2.0 }, { -0.0, 3.0 }, { 0.0, 0.0 }, { 0.0 / 0.0, 0.0 }, { 1.0, 0.0 / 0.0 }, { -1.0, 1.0 / 0.0 },
		{ 0.5, 1.0 / 0.0 }, { 0.5, -1.0 / 0.0 }, { 1.0 / 0.0, -2.0 }, { -1.0 / 0.0, 3.0 }, { -1.0 / 0.0, -3.0 }, { 1.6047705625191471, -32.0 },
		{ 10775875.572735816, 26.531882830247795 }, { 0.999999, 1e9 }, { 1.0000001, -1e10 }, { 123.456, 7.89 }, { 3.0, 646.0 },
		{ 2.5, -1000.0 }, { 1e-300, 0.5 }, { 7.0, 1.0 / 3.0 }
	};

	szSource.Init();
	szSource.Append("#include <math.h>\nunsigned long long gaulliValues[] = {");
	for (i = 0; i < sizeof(adValues) / sizeof(double); i++)
	{
		memcpy(&ulliBits, &adValues[i], 8);
		szSource.Append(ulliBits)->Append("ULL, ");
	}
	szSource.Append("};\nunsigned long long gaulliPairs[] = {");
	for (i = 0; i < sizeof(adPowPairs) / sizeof(adPowPairs[0]); i++)
	{
		for (j = 0; j < 2; j++)
		{
			memcpy(&ulliBits, &adPowPairs[i][j], 8);
			szSource.Append(ulliBits)->Append("ULL, ");
		}
	}
	szSource.Append("};\n");
	szSource.Append(
		"unsigned long long* gp = (unsigned long long*)0x100000;\n"
		"void Put(double d) { *gp++ = *(unsigned long long*)&d; }\n"
		"int main()\n"
		"{\n"
		"\tfor (int i = 0; i < ")->Append((int)(sizeof(adValues) / sizeof(double)))->Append("; i++)\n"
		"\t{\n"
		"\t\tdouble x = *(double*)&gaulliValues[i];\n"
		"\t\tPut(exp(x)); Put(log(x)); Put(log10(x)); Put(sin(x)); Put(cos(x)); Put(tan(x)); Put(atan(x)); Put(asin(x)); Put(acos(x)); Put(atan2(x, 0.75));\n"
		"\t}\n"
		"\tfor (int i = 0; i < ")->Append((int)(sizeof(adPowPairs) / sizeof(adPowPairs[0])))->Append("; i++)\n"
		"\t{\n"
		"\t\tdouble x = *(double*)&gaulliPairs[2 * i]; double y = *(double*)&gaulliPairs[2 * i + 1];\n"
		"\t\tPut(pow(x, y)); Put(atan2(x, y));\n"
		"\t}\n"
		"\treturn 0;\n"
		"}\n");

	static const char*	aszUnits[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/math.cpp", NULL };
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, "", szSource.Text()));
	AssertTrue(TestCPP65Run(&sRun, 200000000) < 200000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());

	uiAddress = TEST_CPP65_RESULTS;
	for (i = 0; i < sizeof(adValues) / sizeof(double); i++)
	{
		dX = adValues[i];
		adExpected[0] = (double)expl(dX);
		adExpected[1] = (double)logl(dX);
		adExpected[2] = (double)log10l(dX);
		adExpected[3] = (double)sinl(dX);
		adExpected[4] = (double)cosl(dX);
		adExpected[5] = (double)tanl(dX);
		adExpected[6] = (double)atanl(dX);
		adExpected[7] = (double)asinl(dX);
		adExpected[8] = (double)acosl(dX);
		adExpected[9] = (double)atan2l(dX, 0.75L);
		for (j = 0; j < 10; j++)
		{
			ulliBits = sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32);
			memcpy(&adActual[j], &ulliBits, 8);
			uiAddress += 8;
#ifndef BUILD_64
			//The 32 bit C library's sin, cos and tan lose accuracy for large arguments (by up to 20 ulps at 1e5 and
			//with no correct digits from 1e15) so they can't be the expected values there.  The 64 bit build checks them.
			if ((j >= 3) && (j <= 5) && (fabs(dX) > 1000.0))
			{
				continue;
			}
#endif // BUILD_64
			AssertTrue(TestCPP65Ulps(adActual[j], adExpected[j]) <= 1);
		}
	}
	for (i = 0; i < sizeof(adPowPairs) / sizeof(adPowPairs[0]); i++)
	{
		dX = adPowPairs[i][0];
		dY = adPowPairs[i][1];
		adExpected[0] = (double)powl(dX, dY);
		adExpected[1] = (double)atan2l(dX, dY);
		for (j = 0; j < 2; j++)
		{
			ulliBits = sRun.pcContext->GetLong(uiAddress) | ((uint64)sRun.pcContext->GetLong(uiAddress + 4) << 32);
			memcpy(&adActual[j], &ulliBits, 8);
			uiAddress += 8;
			AssertTrue(TestCPP65Ulps(adActual[j], adExpected[j]) <= 1);
		}
	}
	TestCPP65End(&sRun);
	szSource.Kill();
}


#ifdef _MSC_VER
#pragma float_control(pop)
#endif // _MSC_VER


//////////////////////////////////////////////////////////////////////////
//
// A floating point constant the tree can't fold (a constexpr function's
// result) is run, as an integer one is: a global it initialises is data,
// not code run when the program starts.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorFloatConstexpr(void)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors,
		"constexpr float Twice(float f) { return f * 2; }\n"
		"constexpr double Half(double d) { return d / 2; }\n"
		"float gk = Twice(1.25f);\n"
		"double gh = Half(5.0);\n"));
	AssertString("", szErrors.Text());
	AssertTrue(strstr(szAssembly.Text(), "_gk:\n\t\t.long 1075838976\n") != NULL);			//2.5f
	AssertTrue(strstr(szAssembly.Text(), "_gh:\n\t\t.quad 4612811918334230528\n") != NULL);	//2.5
	AssertTrue(strstr(szAssembly.Text(), "init.") == NULL);
	szErrors.Kill();
	szAssembly.Kill();

	AssertInt(1, TestCPP65MainFloat(
		"constexpr float Twice(float f) { return f * 2; }\n"
		"constexpr double Half(double d) { return d / 2; }\n"
		"float gk = Twice(1.25f); double gh = Half(5.0); constexpr float kc = Twice(0.1f);\n"
		"int main() { float x = 0.1f; x = x * 2; return gk == 2.5f && gh == 2.5 && kc == x; }"));
}


//////////////////////////////////////////////////////////////////////////
//
// float and double, worked out by Libc65's soft float runtime.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorFloat(void)
{
	AssertInt(7, TestCPP65MainFloat("int main() { float f = 3.5f; return (int)(f * 2.0f); }"));
	AssertInt(-3, TestCPP65MainFloat("int main() { double d = -7.0; return (int)(d / 2); }"));
	AssertInt(1, TestCPP65MainFloat("int main() { float f = 0.1f; double d = f; return d > 0.1 && f < 0.2f && f == 0.1f; }"));

	static const char*	aszOperators[] = { "+", "-", "*", "/", "<", "<=", ">", ">=", "==", "!=" };
	size				i;

	AssertCPP65FloatConversions();
	AssertCPP65Math();
	AssertCPP65MathExtras();
	AssertCPP65Transcendentals();

	//Globals and constants: data, folded as the target would.
	AssertInt(1, TestCPP65MainFloat(
		"float gf = 1.5f; double gd = -2.25; double gs[3] = { 1, 2.5, 3.0f }; float gx = 0.1f * 3; double gy = (float)0.1 + 1e-30;\n"
		"int main() { float x = 0.1f; x = x * 3; double y = (float)0.1; y = y + 1e-30; return gf == 1.5f && gd == -2.25 && gs[0] + gs[1] + gs[2] == 6.5 && gx == x && gy == y && sizeof(long double) == 8; }"));

	//Compound assignment, increments, negation, ?:, ! and mixed integers.
	AssertInt(1, TestCPP65MainFloat(
		"int main()\n"
		"{\n"
		"\tfloat f = 1.0f; double d = 10.0; int i = 3; long long l = 5;\n"
		"\tf += 2; f *= i; f -= 0.5f; f /= 2;\n"
		"\td++; ++d; d--; d += l; d = -d;\n"
		"\tfloat g = f++; float h = --f;\n"
		"\tdouble z = 0.0; double nz = -z;\n"
		"\ti = (int)(i * 2.5);\n"
		"\treturn f == 4.25f && g == 4.25f && h == 4.25f && d == -16.0 && !z && !nz && i == 7 && (i > 0 ? 1.5 : 2) == 1.5 && (f ? 1 : 0) && (1.0f / 0.0f > 1e30);\n"
		"}\n"));

	//Through pointers, fields, arrays and parameters; varargs get doubles.
	AssertInt(1, TestCPP65MainFloat(
		"#include <stdarg.h>\n"
		"struct SPoint { char c; float x; double y; };\n"
		"double Sum(int n, ...) { va_list ap; va_start(ap, n); double t = 0; for (int i = 0; i < n; i++) { t += va_arg(ap, double); } va_end(ap); return t; }\n"
		"float Scale(float f, short s) { return f * s; }\n"
		"int main()\n"
		"{\n"
		"\tSPoint p; SPoint* pp = &p; double a[4]; float* pf = &p.x;\n"
		"\tp.x = 2.5f; pp->y = 0.25; *pf += 1; a[2] = pp->x; a[1] = p.y;\n"
		"\tfor (int i = 0; i < 4; i++) { a[i] = (i == 2) ? a[i] : i * 0.5; }\n"
		"\tpp->x++; a[3]--;\n"
		"\treturn p.x == 4.5f && a[2] == 3.5 && a[3] == 0.5 && Sum(3, 1.5f, 2.0, a[2]) == 7.0 && Scale(1.25f, -4) == -5.0f && sizeof(SPoint) == 16;\n"
		"}\n"));

	for (i = 0; i < sizeof(aszOperators) / sizeof(char*); i++)
	{
		AssertCPP65FloatOperator(aszOperators[i], false);
		AssertCPP65FloatOperator(aszOperators[i], true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The FloatHelper results worked out natively, in the order the 65C64 stores them.
//
//////////////////////////////////////////////////////////////////////////
CArrayInt	gaiFloatHelperResults;


static void FloatHelperFloat32(float32 f)
{
	uint32	ui;

	memcpy(&ui, &f, 4);
	gaiFloatHelperResults.Add((int)ui);
}


static void FloatHelperFloat64(float64 d)
{
	uint64	ulli;

	memcpy(&ulli, &d, 8);
	gaiFloatHelperResults.Add((int)(uint32)ulli);
	gaiFloatHelperResults.Add((int)(uint32)(ulli >> 32));
}


static void FloatHelperInteger(int i)
{
	gaiFloatHelperResults.Add(i);
}


void FloatHelperExpected(void)
{
#define FLOAT32(x)	FloatHelperFloat32(x)
#define FLOAT64(x)	FloatHelperFloat64(x)
#define INTEGER(x)	FloatHelperInteger(x)
#include "Input/CPP65/FloatHelperProject/FloatHelperCalls.h"
#undef FLOAT32
#undef FLOAT64
#undef INTEGER
}


//////////////////////////////////////////////////////////////////////////
//
// The SQuaternion results worked out natively, in the order the 65C64 stores them.
//
//////////////////////////////////////////////////////////////////////////
CArrayInt	gaiQuaternionResults;
CArrayInt	gaiQuaternionIsFloat;


static void QuaternionFloat(float f)
{
	uint32	ui;

	memcpy(&ui, &f, 4);
	gaiQuaternionResults.Add((int)ui);
	gaiQuaternionIsFloat.Add(1);
}


static void QuaternionNative(SQuaternion q)
{
	QuaternionFloat(q.x);
	QuaternionFloat(q.y);
	QuaternionFloat(q.z);
	QuaternionFloat(q.w);
}


static void QuaternionInteger(int i)
{
	gaiQuaternionResults.Add(i);
	gaiQuaternionIsFloat.Add(0);
}


//////////////////////////////////////////////////////////////////////////
//
// The distance in ulps between two floats given as bits.
//
//////////////////////////////////////////////////////////////////////////
uint64 TestCPP65FloatUlps(uint32 uiActual, uint32 uiExpected)
{
	int64	lliActual;
	int64	lliExpected;

	lliActual = (uiActual & 0x80000000) ? -(int64)(uiActual & 0x7FFFFFFF) : (int64)uiActual;
	lliExpected = (uiExpected & 0x80000000) ? -(int64)(uiExpected & 0x7FFFFFFF) : (int64)uiExpected;
	return (lliActual > lliExpected) ? (uint64)(lliActual - lliExpected) : (uint64)(lliExpected - lliActual);
}


void QuaternionExpected(void)
{
#define QUATERNION(x)	QuaternionNative(x)
#define INTEGER(x)		QuaternionInteger((int)(x))
#include "Input/CPP65/QuaternionProject/QuaternionCalls.h"
#undef QUATERNION
#undef INTEGER
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib's SQuaternion, a value type (its objects passed and returned by value,
// with member, friend and assignment operators), on the 65C64 against natively.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Quaternion(void)
{
	STestCPP65Run	sRun;
	size			i;
	uint32			uiExpected;
	uint32			uiActual;

	static const char*	aszUnits[] = { "BaseLib/Quaternion.cpp", "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Input/CPP65/QuaternionProject/Main.cpp", NULL };

	gaiQuaternionResults.Init();
	gaiQuaternionIsFloat.Init();
	QuaternionExpected();
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, ""));
	AssertTrue(TestCPP65Run(&sRun, 20000000) < 20000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
	AssertInt((int)gaiQuaternionResults.NumElements(), (int32)TestCPP65MPU(&sRun)->GetA());
	for (i = 0; i < gaiQuaternionResults.NumElements(); i++)
	{
		uiExpected = (uint32)gaiQuaternionResults.GetValue(i);
		uiActual = sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 4 * (uint32)i);
#ifndef _DEBUG
		//Release is /fp:fast, which can reorder or fuse the native float maths and move its result by an ulp.
		if (gaiQuaternionIsFloat.GetValue(i) && (TestCPP65FloatUlps(uiActual, uiExpected) <= 1))
		{
			uiExpected = uiActual;
		}
#endif // _DEBUG
		AssertIntHex(uiExpected, uiActual);
	}
	TestCPP65End(&sRun);
	gaiQuaternionIsFloat.Kill();
	gaiQuaternionResults.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib's FloatHelper on the 65C64 against the same calls natively.  The calls
// avoid sin, cos and pow, whose last bit may differ from the C library's.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65FloatHelper(void)
{
	STestCPP65Run	sRun;
	size			i;

	static const char*	aszUnits[] = { "BaseLib/FloatHelper.cpp", "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/math.cpp", "Input/CPP65/FloatHelperProject/Main.cpp", NULL };

	gaiFloatHelperResults.Init();
	FloatHelperExpected();
	AssertTrue(TestCPP65BeginProject(&sRun, aszUnits, ""));
	AssertTrue(TestCPP65Run(&sRun, 20000000) < 20000000);
	AssertIntHex(CPP65_STACK_TOP, TestCPP65MPU(&sRun)->GetS());
	AssertInt((int)gaiFloatHelperResults.NumElements(), (int32)TestCPP65MPU(&sRun)->GetA());
	for (i = 0; i < gaiFloatHelperResults.NumElements(); i++)
	{
		AssertIntHex((uint32)gaiFloatHelperResults.GetValue(i), sRun.pcContext->GetLong(TEST_CPP65_RESULTS + 4 * (uint32)i));
	}
	TestCPP65End(&sRun);
	gaiFloatHelperResults.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// new and delete, of single objects and arrays, over Libc65's operator new and
// operator delete (new.cpp) and malloc.  An array of objects is constructed first to
// last and destroyed last first; deleting a null pointer does nothing; delete calls a
// virtual destructor.  Memory given back is used again.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorNewDelete(void)
{
	static const char*	aszUnits[] = { "Libc65/new.cpp", "Libc65/stdlib.cpp", "BaseLib/TrueMallocator.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Libc65/ctype.cpp", NULL };

	AssertInt(7, TestCPP65RunProject(aszUnits, "", 20000000, "int main() { int* p = new int(7); int r = *p; delete p; return r; }\n"));

	AssertInt(2600 + 50 + 5, TestCPP65RunProject(aszUnits, "", 20000000,
		"int giMade;\n"
		"int giGone;\n"
		"struct C { int m; C() : m(3) { giMade++; } C(int v) : m(v) { giMade++; } ~C() { giGone++; } };\n"
		"int main()\n"
		"{\n"
		"	C* p = new C(5);\n"
		"	int r = p->m;\n"
		"	delete p;\n"
		"	C* a = new C[4];\n"
		"	for (int i = 0; i < 4; i++) r += a[i].m;\n"
		"	delete[] a;\n"
		"	int* q = new int[10];\n"
		"	for (int i = 0; i < 10; i++) q[i] = i;\n"
		"	r += q[9];\n"
		"	delete[] q;\n"
		"	delete (C*)0;\n"
		"	return r * 100 + giMade * 10 + giGone;\n"
		"}\n"));

	AssertInt(321, TestCPP65RunProject(aszUnits, "", 20000000,
		"int giLog;\n"
		"struct B { virtual ~B() { giLog = giLog * 10 + 1; } };\n"
		"struct D : B { ~D() { giLog = giLog * 10 + 2; } };\n"
		"struct E { int m; E() : m(0) {} ~E() { giLog = giLog * 10 + 3; } };\n"
		"int main()\n"
		"{\n"
		"	E* e = new E[1];\n"
		"	delete[] e;\n"
		"	B* p = new D;\n"
		"	delete p;\n"
		"	return giLog;\n"
		"}\n"));

	//Explicit destructor calls on objects made with placement new: through a pointer, on the object, qualified (not
	//virtual), through a base pointer to a virtual destructor, and of a class with none.
	AssertInt(4321, TestCPP65RunProject(aszUnits, "", 20000000,
		"#include <new>\n"
		"int giDestroyed = 0;\n"
		"struct P { int m; ~P() { giDestroyed += m; } };\n"
		"struct B { virtual ~B() { giDestroyed += 1000; } };\n"
		"struct D : B { ~D() { giDestroyed += 3000; } };\n"
		"struct T { int m; };\n"
		"int main()\n"
		"{\n"
		"	long al[8];\n"
		"	P* p = new(al) P;\n"
		"	p->m = 1;\n"
		"	p->~P();\n"
		"	p = new(al) P;\n"
		"	p->m = 20;\n"
		"	(*p).~P();\n"
		"	p = new(al) P;\n"
		"	p->m = 300;\n"
		"	p->P::~P();\n"
		"	B* b = new(al) D;\n"
		"	b->~B();\n"
		"	T* t = new(al) T;\n"
		"	t->~T();\n"
		"	return giDestroyed;\n"
		"}\n"));

	AssertInt(1000, TestCPP65RunProject(aszUnits, "", 20000000,
		"int main()\n"
		"{\n"
		"	int n = 0;\n"
		"	for (int i = 0; i < 1000; i++) { int* p = new int[1000]; if (p) n++; delete[] p; }\n"
		"	return n;\n"
		"}\n"));

	//new T() and new T{} value initialise: a class without constructors of its own is zeroed (arrays in it too), in
	//place or (big ones) with memset, before a member's constructor runs.  The heap block is dirtied first.
	AssertInt(7, TestCPP65RunProject(aszUnits, "", 20000000,
		"#include <stdlib.h>\n"
		"#include <string.h>\n"
		"struct SPlain { int a; long b[4]; };\n"
		"struct SBig { long c[40]; };\n"
		"class CMember { public: int m; CMember() { m = 7; } };\n"
		"struct SMixed { CMember cm; long d[3]; };\n"
		"void Dirty(int n) { void* p = malloc(n); memset(p, 0x55, n); free(p); }\n"
		"int main()\n"
		"{\n"
		"	int r = 0;\n"
		"	Dirty(sizeof(SPlain));\n"
		"	SPlain* a = new SPlain();\n"
		"	if ((a->a != 0) || (a->b[0] != 0) || (a->b[3] != 0)) r |= 1;\n"
		"	Dirty(sizeof(SBig));\n"
		"	SBig* b = new SBig{};\n"
		"	if ((b->c[0] != 0) || (b->c[39] != 0)) r |= 2;\n"
		"	Dirty(sizeof(SMixed));\n"
		"	SMixed* c = new SMixed();\n"
		"	if ((c->d[0] != 0) || (c->d[2] != 0)) r |= 4;\n"
		"	if (c->cm.m != 7) r |= 8;\n"
		"	delete a;\n"
		"	delete b;\n"
		"	delete c;\n"
		"	return r + 7;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// What a fixed point type like BaseLib's SFixed uses: a member template operator whose template argument is deduced from
// an instance of its class (through both a binary operator and an explicit call), enumerators and typedefs named through
// a class template's instance, a typedef of one and a template parameter, and these together in a member template
// that converts between instances.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorDependentMembers(void)
{
	//An operator that is a member template, with the template arguments deduced.
	AssertInt(1, TestCPP65Main(
		"template<class M, class N, int BITS>\n"
		"class SF\n"
		"{\n"
		"public:\n"
		"\tM m;\n"
		"\tstatic SF Make(M i) { SF s; s.m = i; return s; }\n"
		"\tSF operator + (SF s) const { return Make((M)(m + s.m)); }\n"
		"\tSF operator - (SF s) const { return Make((M)(m - s.m)); }\n"
		"\ttemplate<int O> SF<N, N, BITS + O> operator * (SF<M, N, O> s) const { return SF<N, N, BITS + O>::Make((N)m * (N)s.m); }\n"
		"\ttemplate<int O> int operator % (SF<M, N, O> s) const { return (int)m + (int)s.m + O; }\n"
		"};\n"
		"typedef SF<short, long, 4> S4;\n"
		"typedef SF<short, long, 8> S8;\n"
		"typedef SF<long, long, 12> SW;\n"
		"int main()\n"
		"{\n"
		"\tS4 a = S4::Make(300);\n"
		"\tS4 b = S4::Make(2);\n"
		"\tS8 c = S8::Make(200);\n"
		"\tSW w = a * c;\n"
		"\tlong l = (a * c).m;\n"
		"\treturn w.m == 60000L && l == 60000L && sizeof(a * c) == 4 && (a * (a - b)).m == 89400L && (a + b - b).m == 300 && a % c == 508 && a.operator*(c).m == 60000L && (a * b).m == 600L;\n"
		"}\n"));

	//A member function is chosen before a member template, which is used when the function doesn't take the argument.
	AssertInt(1, TestCPP65Main(
		"struct S\n"
		"{\n"
		"\tint m;\n"
		"\tint operator * (int i) const { return m + i; }\n"
		"\ttemplate<class T> int operator * (T* p) const { return m + *p + 1000; }\n"
		"\ttemplate<class T> S& operator += (T t) { m += (int)t; return *this; }\n"
		"};\n"
		"int main()\n"
		"{\n"
		"\tS s;\n"
		"\tint i = 5;\n"
		"\ts.m = 1;\n"
		"\ts += (char)2;\n"
		"\treturn s.m == 3 && s * 4 == 7 && s * &i == 1008;\n"
		"}\n"));

	//Enumerators, whose values depend on the template arguments of the instance named.
	AssertInt(1, TestCPP65Main(
		"struct SP { enum { Bits = 5 }; };\n"
		"template<int I> struct ST { enum { Bits = I, Next = I + 1 }; };\n"
		"template<int I> struct SD : ST<I * 2> { };\n"
		"typedef ST<3> ST3;\n"
		"template<class F> int UseBits(void) { return (int)F::Bits; }\n"
		"template<class F> int UseConstant(void) { int a[F::Bits]; return (int)sizeof(a) / (int)sizeof(a[0]); }\n"
		"int main()\n"
		"{\n"
		"\tint iOne = 1 << ST3::Bits;\n"
		"\treturn SP::Bits == 5 && ST<3>::Bits == 3 && ST<3>::Next == 4 && ST<7>::Bits == 7 && ST3::Next == 4 && iOne == 8 && UseBits<SP>() == 5 && UseBits<ST<9> >() == 9 && UseBits<ST3>() == 3 && UseBits<SD<4> >() == 8 && UseConstant<ST<6> >() == 6;\n"
		"}\n"));

	//Typedefs, which depend on the template arguments of the instance named, in casts, declarations and returns.
	AssertInt(1, TestCPP65Main(
		"struct SP { typedef short T; };\n"
		"template<class M> struct ST { typedef M T; M m; };\n"
		"typedef ST<char> STC;\n"
		"template<class F> typename F::T Cut(long l) { typename F::T t = (typename F::T)l; return t; }\n"
		"int main()\n"
		"{\n"
		"\tST<short>::T s = 300;\n"
		"\tSTC::T c = (STC::T)300;\n"
		"\treturn s == 300 && c == 44 && Cut<SP>(70000L) == 4464 && Cut<ST<char> >(300L) == 44 && sizeof(Cut<ST<char> >(1L)) == 1 && sizeof(Cut<ST<long> >(1L)) == 4;\n"
		"}\n"));

	//Together: a member template converting between instances, by their static functions, enumerators and typedefs.
	AssertInt(1, TestCPP65Main(
		"template<class M, class N, int BITS>\n"
		"class SF\n"
		"{\n"
		"public:\n"
		"\ttypedef M Storage;\n"
		"\tenum { Bits = BITS };\n"
		"\tM m;\n"
		"\tstatic SF Make(M i) { SF s; s.m = i; return s; }\n"
		"\ttemplate<class F> F To(void) const\n"
		"\t{\n"
		"\t\tif ((int)F::Bits >= BITS)\n"
		"\t\t{\n"
		"\t\t\treturn F::Make((typename F::Storage)((long)m << ((int)F::Bits - BITS)));\n"
		"\t\t}\n"
		"\t\treturn F::Make((typename F::Storage)((long)m >> (BITS - (int)F::Bits)));\n"
		"\t}\n"
		"};\n"
		"typedef SF<int, long, 4> S4;\n"
		"typedef SF<int, long, 8> S8;\n"
		"typedef SF<long, long, 2> S2;\n"
		"int main()\n"
		"{\n"
		"\tS4 a = S4::Make(48);\n"
		"\treturn a.To<S8>().m == 768 && a.To<S2>().m == 12L && sizeof(a.To<S2>()) == 4 && S8::Make(-768).To<S4>().m == -48;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Member templates: defined in a class and outside it, in a class and in a class
// template (using both the class's and its own parameters), deduced and explicit
// arguments, static, and called unqualified from another member.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorMemberTemplates(void)
{
	AssertInt(1, TestCPP65Main(
		"struct CValue\n"
		"{\n"
		"\tint m;\n"
		"\tCValue() { m = 1; }\n"
		"\ttemplate<class T> T Twice(T t) { return t + t + (T)m; }\n"
		"\ttemplate<class T> T As(void) { return (T)(m + 1000); }\n"
		"\ttemplate<class T> int Size(T* p);\n"
		"\ttemplate<class T> static T Max(T a, T b) { return a > b ? a : b; }\n"
		"\tint Use(void) { return Twice(20) + Max(3, 4); }\n"
		"};\n"
		"template<class T> int CValue::Size(T* p) { return (int)sizeof(T) + m; }\n"
		"struct CDerived : CValue { int d; };\n"
		"int main()\n"
		"{\n"
		"\tCValue c;\n"
		"\tCDerived e;\n"
		"\tlong long ll = 0;\n"
		"\tchar ch = c.Twice((char)3);\n"
		"\treturn c.Twice(10) == 21 && ch == 7 && c.As<short>() == 1001 && c.Size(&ll) == 9 && c.Size(&ch) == 2 && CValue::Max(5, 2) == 5 && c.Use() == 45 && e.Twice(4) == 9;\n"
		"}\n"));

	AssertInt(1, TestCPP65Main(
		"template<class M>\n"
		"struct SBox\n"
		"{\n"
		"\tM m;\n"
		"\tSBox(M v) { m = v; }\n"
		"\ttemplate<class N> M Add(N n) { return m + (M)n; }\n"
		"\ttemplate<class N> N Mul(N n);\n"
		"\ttemplate<class N> SBox<N> Convert(void) { return SBox<N>((N)m); }\n"
		"};\n"
		"template<class M> template<class N> N SBox<M>::Mul(N n) { return (N)m * n; }\n"
		"int main()\n"
		"{\n"
		"\tSBox<int> a(5);\n"
		"\tSBox<char> b(2);\n"
		"\tSBox<short> c = a.Convert<short>();\n"
		"\treturn a.Add((char)3) == 8 && b.Add(300) == 46 && a.Mul(7) == 35 && b.Mul((short)1000) == 2000 && c.m == 5 && sizeof(c) == 2;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Explicit and partial specialisations of class templates (of pointers, const,
// instances of another template and constants, with a member defined outside a
// partial specialisation) and explicit specialisations of function templates
// (with explicit and deduced arguments).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorSpecialisation(void)
{
	AssertInt(1, TestCPP65Main(
		"template<class T> struct SAlign { int Get() { return 10; } };\n"
		"template<class T> struct SAlign<T*> { int Get(); int Base() { SAlign<T> s; return s.Get(); } };\n"
		"template<class T> int SAlign<T*>::Get() { return 20; }\n"
		"template<class T> struct SAlign<const T> { int Get() { return 30; } };\n"
		"template<> struct SAlign<char> { int Get() { return 40; } };\n"
		"template<int N> struct SFactorial { int Get() { SFactorial<N - 1> s; return N * s.Get(); } };\n"
		"template<> struct SFactorial<0> { int Get() { return 1; } };\n"
		"template<class T> struct SBox { T t; };\n"
		"template<class T> struct SAlign<SBox<T> > { int Get() { SAlign<T> s; return 50 + s.Get(); } };\n"
		"template<class T> int Size(T t) { return 100; }\n"
		"template<> int Size<char>(char t) { return 200; }\n"
		"template<> int Size(short t) { return 300; }\n"
		"int main()\n"
		"{\n"
		"\tSAlign<int> a; SAlign<int*> b; SAlign<char> c; SAlign<const int> d; SAlign<char*> e; SAlign<SBox<char> > f; SFactorial<5> g;\n"
		"\treturn a.Get() == 10 && b.Get() == 20 && c.Get() == 40 && d.Get() == 30 && e.Base() == 40 && f.Get() == 90 && g.Get() == 120 && Size(1) == 100 && Size('c') == 200 && Size((short)1) == 300 && sizeof(SAlign<int*>) == 1;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Pointers to member functions and fields: &Class::member (also with the class a
// template parameter and a member of a base), casts between them, and calls and
// accesses with .* and ->*.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorMemberPointers(void)
{
	AssertInt(1, TestCPP65Main(
		"struct SIO { int miBase; };\n"
		"class CFile;\n"
		"struct CNumber\n"
		"{\n"
		"\tint\t\tx;\n"
		"\tint\t\ty;\n"
		"\tbool\tSave(CFile* p) { return x == 7; }\n"
		"\tint\t\tAdd(int a, int b) { return x + y + a + b; }\n"
		"};\n"
		"typedef bool (SIO::*FWriter)(CFile*);\n"
		"template<class Class>\n"
		"FWriter GetWriter(void)\n"
		"{\n"
		"\tbool (Class::* f)(CFile*);\n"
		"\tf = &Class::Save;\n"
		"\treturn (FWriter)f;\n"
		"}\n"
		"int main()\n"
		"{\n"
		"\tCNumber n; n.x = 7; n.y = 3;\n"
		"\tint CNumber::* pm = &CNumber::y;\n"
		"\tint (CNumber::* pa)(int, int) = &CNumber::Add;\n"
		"\tCNumber* p = &n;\n"
		"\tFWriter fw = GetWriter<CNumber>();\n"
		"\tbool b = (((SIO*)p)->*fw)((CFile*)0);\n"
		"\tn.*pm = 5;\n"
		"\treturn b && (p->*pm) == 5 && (n.*pa)(1, 2) == 15 && (p->*pa)(10, 20) == 42 && sizeof(pm) == 4;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Overloaded function and member templates that differ only in the type of
// the member function a parameter points to are chosen by the argument's
// type, with the member function's parameters deduced (A and V).  Member
// templates defined outside their class take the definition written with
// the same parameters.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorTemplateOverloads(void)
{
	AssertInt(3214321, TestCPP65Main(
		"struct SText { int m; };\n"
		"struct STarget\n"
		"{\n"
		"\tint\tmiCalled;\n"
		"\tvoid\tPlain(void) { miCalled += 1; }\n"
		"\tbool\tAnswer(void) { return true; }\n"
		"\tvoid\tWith(SText* p) { miCalled += 10 * p->m; }\n"
		"\tvoid\tWithValue(SText* p, int i) { miCalled += 100 * i; }\n"
		"};\n"
		"template<class M> int Shape(void(M::*f)(void)) { return 1; }\n"
		"template<class M> int Shape(bool(M::*f)(void)) { return 2; }\n"
		"template<class M, class A> int Shape(void(M::*f)(A*)) { return 3; }\n"
		"struct SCall\n"
		"{\n"
		"\tint\tmiShape;\n"
		"\ttemplate<class M, class O> void Init(O* p, void(M::*f)(void));\n"
		"\ttemplate<class M, class O> void Init(O* p, bool(M::*f)(void));\n"
		"\ttemplate<class M, class A, class O> void Init(O* p, void(M::*f)(A*));\n"
		"\ttemplate<class M, class A, class V, class O> void Init(O* p, void(M::*f)(A*, V));\n"
		"};\n"
		"template<class M, class O> void SCall::Init(O* p, void(M::*f)(void)) { miShape = 1; (((M*)p)->*f)(); }\n"
		"template<class M, class O> void SCall::Init(O* p, bool(M::*f)(void)) { miShape = (((M*)p)->*f)() ? 2 : 0; }\n"
		"template<class M, class A, class O> void SCall::Init(O* p, void(M::*f)(A*)) { A a; a.m = 3; miShape = 3; (((M*)p)->*f)(&a); }\n"
		"template<class M, class A, class V, class O> void SCall::Init(O* p, void(M::*f)(A*, V)) { V v = 4; miShape = 4; (((M*)p)->*f)((A*)0, v); }\n"
		"int main()\n"
		"{\n"
		"\tSTarget t; SCall c; int r;\n"
		"\tt.miCalled = 0;\n"
		"\tc.Init(&t, &STarget::Plain); r = c.miShape;\n"
		"\tc.Init(&t, &STarget::Answer); r += c.miShape * 10;\n"
		"\tc.Init(&t, &STarget::With); r += c.miShape * 100;\n"
		"\tc.Init(&t, &STarget::WithValue); r += c.miShape * 1000;\n"
		"\tr += Shape(&STarget::Plain) * 10000 + Shape(&STarget::Answer) * 100000 + Shape(&STarget::With) * 1000000;\n"
		"\treturn (t.miCalled == 431) ? r : -t.miCalled;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Function templates with a parameter pack, forwarded with args... to a call, with
// packs of zero, one and three types.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorVariadicTemplates(void)
{
	AssertInt(1, TestCPP65Main(
		"struct CThing\n"
		"{\n"
		"\tint\tm;\n"
		"\tvoid Init(void) { m = 1; }\n"
		"\tvoid Init(int a) { m = a; }\n"
		"\tvoid Init(int a, char b, int* c) { m = a + b + *c; }\n"
		"};\n"
		"template <class SpecificClass, class SuperClass, typename ... Args>\n"
		"SuperClass* Make(SpecificClass* p, Args ... args)\n"
		"{\n"
		"\tp->Init(args...);\n"
		"\treturn p;\n"
		"}\n"
		"template <typename ... Args>\n"
		"int Count(Args ... args) { return 7; }\n"
		"int main()\n"
		"{\n"
		"\tCThing a, b, c; int i = 100;\n"
		"\tMake<CThing, CThing>(&a);\n"
		"\tMake<CThing, CThing>(&b, 5);\n"
		"\tMake<CThing, CThing>(&c, 10, (char)2, &i);\n"
		"\treturn a.m == 1 && b.m == 5 && c.m == 112 && Count() == 7 && Count(1, 2.0, \"x\") == 7;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A member template overloaded with a plain member of the same name and
// parameters (CObjects::Get<M>(const char*) and Get(const char*)) calls the
// plain member from inside the template: a template's arguments that can't be
// deduced take it out of the overloads.  Get<CString>("Door") returned null in
// TestLayeredObjects on both targets.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorMemberTemplateCallsPlainOverload(void)
{
	AssertInt(12, TestCPP65Main(
		"struct CPointer { int m; };\n"
		"template<class M> struct Ptr\n"
		"{\n"
		"\tint m;\n"
		"\tPtr() { m = 0; }\n"
		"\tPtr(const CPointer& c) { m = c.m; }\n"
		"};\n"
		"typedef long long OIndex;\n"
		"class CObjects\n"
		"{\n"
		"public:\n"
		"\t\t\t\t\t\tCPointer\tGet(OIndex oi) { CPointer c; c.m = 1; return c; }\n"
		"\t\t\t\t\t\tCPointer\tGet(const char* szName) { CPointer c; c.m = (szName[0] == 'D') ? 2 : 3; return c; }\n"
		"\ttemplate<class M>\tPtr<M>\t\tGet(OIndex oi);\n"
		"\ttemplate<class M>\tPtr<M>\t\tGet(const char* szName);\n"
		"};\n"
		"template<class M> Ptr<M> CObjects::Get(OIndex oi) { return Get(oi); }\n"
		"template<class M> Ptr<M> CObjects::Get(const char* szName) { return Get(szName); }\n"
		"struct CString { int m; };\n"
		"int main()\n"
		"{\n"
		"\tCObjects\t\tcObjects;\n"
		"\tPtr<CString>\tpByIndex;\n"
		"\tPtr<CString>\tpByName;\n"
		"\tpByIndex = cObjects.Get<CString>(5);\n"
		"\tpByName = cObjects.Get<CString>(\"Door\");\n"
		"\treturn pByIndex.m * 10 + pByName.m;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Overloads are chosen by the best conversion of each argument: exact, then
// promotion (char and short to int, an enum to int), then conversion.  An enum is a
// type of its own.  A cast to a pointer to a function chooses an overloaded
// function.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorOverloadRanking(void)
{
	AssertInt(1, TestCPP65Main(
		"int F(int i) { return 1; }\n"
		"int F(unsigned int u) { return 2; }\n"
		"int F(long long l) { return 3; }\n"
		"int F(char c) { return 4; }\n"
		"enum EColour { Red, Green };\n"
		"int G(int i) { return 10; }\n"
		"int G(EColour e) { return 20; }\n"
		"int H(int i, EColour e) { return 30; }\n"
		"int H(int i, int j) { return 40; }\n"
		"void Convert(void* pvDest, void* pvSource) { *(int*)pvDest = 1; }\n"
		"void Convert(int* piDest, char* pcSource) { *piDest = 2; }\n"
		"typedef void (*FConvert)(void*, void*);\n"
		"int main()\n"
		"{\n"
		"\tFConvert f = (FConvert)&Convert;\n"
		"\tint i = 0;\n"
		"\tf(&i, &i);\n"
		"\treturn F((short)1) == 1 && F((unsigned short)1) == 1 && F('c') == 4 && F(1u) == 2 && F(2LL) == 3 && G(1) == 10 && G(Green) == 20 && G((int)Red) == 10 && H(1, Green) == 30 && H(1, 2) == 40 && i == 1;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Constructs BaseLib uses: local classes (and a local unnamed union), a member
// defined with its class named twice, anonymous unions, calls through fields that
// point to functions, addresses of function template instances, non-type template
// arguments passed to a base class, and __builtin_alloca.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorBaseLibConstructs(void)
{
	AssertInt(1, TestCPP65Main(
		"struct CNumber { int a; int b; };\n"
		"#define UNumber(p, q) union { CNumber c; char a[p + q + 8]; }\n"
		"int Local(int x)\n"
		"{\n"
		"\tstruct SPoint { int x; int y; int Sum() { return x + y; } };\n"
		"\tSPoint p; p.x = x; p.y = 2;\n"
		"\tUNumber(4, 4) u;\n"
		"\tu.c.a = 5; u.c.b = 6;\n"
		"\treturn p.Sum() + u.c.a + u.c.b + (int)sizeof(u);\n"
		"}\n"
		"struct CBlock { int m; void* Add(void); };\n"
		"void* CBlock::CBlock::Add(void) { m = 3; return this; }\n"
		"int main() { CBlock b; b.Add(); return Local(1) == 1 + 2 + 5 + 6 + 16 && b.m == 3; }\n"));

	AssertInt(1, TestCPP65Main(
		"template<class M> int ComparePrimitive(const void* a, const void* b) { return *(M*)a - *(M*)b; }\n"
		"typedef int (*FCompare)(const void*, const void*);\n"
		"int Call(FCompare f, int a, int b) { return f(&a, &b); }\n"
		"typedef void (*CCall)(void);\n"
		"struct SFunctionPointer { union { CCall cCall; int (*pfInt)(void); }; int x; };\n"
		"int Five(void) { return 5; }\n"
		"int main()\n"
		"{\n"
		"\tSFunctionPointer s; s.pfInt = &Five; s.x = 3;\n"
		"\tFCompare f = ComparePrimitive<short>;\n"
		"\treturn Call(&ComparePrimitive<int>, 7, 2) == 5 && f == &ComparePrimitive<short> && s.pfInt() == 5 && s.x == 3 && sizeof(s) == 8 && (void*)s.cCall == (void*)&Five;\n"
		"}\n"));

	AssertInt(1, TestCPP65Main(
		"typedef signed char int8;\n"
		"template<class M, int8 I> class CBase { public: M ma[I]; int Num() { return I; } };\n"
		"template<class M, int8 I> class CDerived : public CBase<M, I> { public: int Get() { return CBase<M, I>::Num(); } };\n"
		"class CInt : public CDerived<int, 4> { public: int All() { return Num() + Get(); } };\n"
		"int main() { CInt c; return c.All() == 8 && sizeof(c) == 16; }\n"));

}


//////////////////////////////////////////////////////////////////////////
//
// Constructs StandardLib's Ptr uses: a function template declared before it is
// defined, operator-> on an object, using Base::operator= in a class, unary
// operator& and operator!, conversion functions (explicit or not), converting
// (and explicit) constructors in overload ranking, a non-type template parameter
// deduced from a base class instance, and overloads on T& and const T& and on const
// member functions.  TestStandardLib's own tests needed casts to classes, &(c = x),
// pointers to virtual member functions and overloaded function templates.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorStandardLibConstructs(void)
{
	AssertInt(7, TestCPP65Main(
		"template<class M> class P { public: M* mp; M* operator -> () { return mp; } };\n"
		"struct S { int x; void Init(int a) { x = a; } int Get() { return x; } };\n"
		"S gs;\n"
		"template <class T, typename ... Args> P<T> Make(Args ... args);\n"
		"template <class T, typename ... Args> P<T> Make(Args ... args) { P<T> p; p.mp = &gs; p->Init(args...); return p; }\n"
		"int main() { P<S> p = Make<S>(7); return p->Get(); }\n"));

	AssertInt(21, TestCPP65Main(
		"struct E { int v; };\n"
		"class CP\n"
		"{\n"
		"public:\n"
		"\tE* mp;\n"
		"\tCP() { mp = 0; }\n"
		"\tCP(E* p) { mp = p; }\n"
		"\tCP(const CP& c) { mp = c.mp; }\n"
		"\tvoid operator = (E* p) { mp = p; }\n"
		"\tvoid operator = (const CP& c) { mp = c.mp; }\n"
		"\tE* operator & () { return mp; }\n"
		"\tbool operator ! () { return mp == 0; }\n"
		"};\n"
		"template<class M = E>\n"
		"class P : public CP\n"
		"{\n"
		"public:\n"
		"\tP() : CP() {}\n"
		"\tP(E* p) : CP(p) {}\n"
		"\tP(const CP& c) : CP(c) {}\n"
		"\tP(const P& c) : CP(c) {}\n"
		"\tusing CP::operator =;\n"
		"\tP& operator = (const P& c) { CP::operator = (c); return *this; }\n"
		"\tM* operator -> () { return (M*)mp; }\n"
		"\tM* operator & () { return (M*)mp; }\n"
		"\texplicit operator bool() const { return mp != 0; }\n"
		"};\n"
		"E ge;\n"
		"CP Get() { CP c(&ge); return c; }\n"
		"P<> gp;\n"
		"P<E> Make() { return &gp; }\n"
		"int main()\n"
		"{\n"
		"\tP<> p;\n"
		"\tP<E> q;\n"
		"\tint r = 0;\n"
		"\tp = 0;\n"
		"\tif (!p) r += 1;\n"
		"\tp = Get();\n"
		"\tq = p;\n"
		"\tge.v = 5;\n"
		"\tgp = &ge;\n"
		"\tif (q) r += 10;\n"
		"\tr += Make()->v;\n"
		"\treturn r + q->v;\n"
		"}\n"));

	AssertInt(211, TestCPP65Main(
		"struct E { int v; };\n"
		"class P { public: E* mp; P() { mp = 0; } P(E* p) { mp = p; } P(const P& c) { mp = c.mp; } };\n"
		"int Order(P a, P b) { return (a.mp ? 1 : 0) + (b.mp ? 2 : 0); }\n"
		"int Order(P a) { return Order(a, 0) + 10; }\n"
		"int main() { E e; P p(&e); return Order(p) + Order(0, p) * 100; }\n"));

	AssertInt(96, TestCPP65Main(
		"template<class M, int I> class A { public: M am[I]; template<int J> int Copy(A<M, J>* p); };\n"
		"template<class M, int I> template<int J> int A<M, I>::Copy(A<M, J>* p) { return J * 10 + I; }\n"
		"template<class M, int I> class AP : public A<M*, I> { };\n"
		"int main() { A<int*, 3> a; AP<int, 4> b; A<int*, 5> c; return a.Copy(&b) + a.Copy(&c); }\n"));

	AssertInt(2111010, TestCPP65Main(
		"class CP\n"
		"{\n"
		"public:\n"
		"\tint k;\n"
		"\tCP() { k = 1; }\n"
		"\tCP(CP& c) { k = 10; }\n"
		"\tCP(const CP& c) { k = 100; }\n"
		"\tvoid operator = (CP& c) { k = 1000; }\n"
		"\tvoid operator = (const CP& c) { k = 10000; }\n"
		"\tint Get(CP& c) { return 1; }\n"
		"\tint Get(const CP& c) { return 2; }\n"
		"};\n"
		"CP Make() { CP c; return c; }\n"
		"int main()\n"
		"{\n"
		"\tCP a;\n"
		"\tCP b(a);\n"
		"\tCP c;\n"
		"\tint r;\n"
		"\tc = a;\n"
		"\tr = b.k + c.k;\n"
		"\tc = Make();\n"
		"\tr += c.k;\n"
		"\treturn r + a.Get(a) * 100000 + a.Get(Make()) * 1000000;\n"
		"}\n"));

	//Conversion functions convert objects in initialisers, assignments, arguments, returns and casts; explicit
	//ones only in casts and conditions.  An explicit constructor does not convert.
	AssertInt(9711170, TestCPP65Main(
		"struct E { int v; };\n"
		"class CNumber\n"
		"{\n"
		"public:\n"
		"\tint\tm;\n"
		"\tCNumber(int i) { m = i; }\n"
		"\toperator int() const { return m; }\n"
		"\texplicit operator bool() const { return m != 0; }\n"
		"};\n"
		"class CRatio\n"
		"{\n"
		"public:\n"
		"\tint\tn;\n"
		"\texplicit CRatio(int i) { n = i * 100; }\n"
		"\tCRatio(E* p) { n = p->v; }\n"
		"};\n"
		"int Twice(int x) { return x * 2; }\n"
		"int Pick(CRatio r) { return r.n; }\n"
		"int Pick(long long l) { return 7; }\n"
		"int AsInt(CNumber c) { return c; }\n"
		"int main()\n"
		"{\n"
		"\tCNumber a(5);\n"
		"\tCNumber z(0);\n"
		"\tE e;\n"
		"\tint r;\n"
		"\tint i = a;\n"
		"\tlong long l = a;\n"
		"\te.v = 9;\n"
		"\tr = i + (int)l;\n"
		"\tr += Twice(a);\n"
		"\ti = z;\n"
		"\tr += i;\n"
		"\tif (a) r += 100;\n"
		"\tif (!z) r += 1000;\n"
		"\tr += static_cast<bool>(a) ? 10000 : 0;\n"
		"\tr += Pick(3) * 100000;\n"
		"\tr += Pick(&e) * 1000000;\n"
		"\tr += AsInt(a) * 10;\n"
		"\treturn r;\n"
		"}\n"));

	//const objects (const variables and references, const fields, through pointers to const and in const member
	//functions) choose const member functions and const T& overloads.
	AssertInt(444442485, TestCPP65Main(
		"class C\n"
		"{\n"
		"public:\n"
		"\tint m;\n"
		"\tint Get() { return 1; }\n"
		"\tint Get() const { return 2; }\n"
		"\tint Both() const { return Get() * 10 + this->Get(); }\n"
		"\tint Mine() { return Get(); }\n"
		"\tint operator [] (int i) { return 3; }\n"
		"\tint operator [] (int i) const { return 4; }\n"
		"};\n"
		"int Take(C& c) { return 1; }\n"
		"int Take(const C& c) { return 2; }\n"
		"int Take(int& i) { return 3; }\n"
		"int Take(const int& i) { return 4; }\n"
		"struct S { C c; const C k; int i; S() : k() {} };\n"
		"int main()\n"
		"{\n"
		"\tC a;\n"
		"\tconst C b = a;\n"
		"\tconst C* p = &a;\n"
		"\tC* q = &a;\n"
		"\tS s;\n"
		"\tconst S& t = s;\n"
		"\tconst int ci = 1;\n"
		"\tint r = 0;\n"
		"\tr += a.Get() + b.Get() * 10 + p->Get() * 100 + q->Get() * 1000;\n"
		"\tr += a.Both() * 10000 + a.Mine() * 1000000;\n"
		"\tr += (Take(a) + Take(b) * 10 + Take(*p) * 100 + Take(s.c) * 1000 + Take(s.k) * 10000 + Take(t.c) * 100000);\n"
		"\tr += (Take(s.i) + Take(ci) * 10 + Take(t.i) * 100) * 1000000;\n"
		"\tr += a[0] + b[0] * 10;\n"
		"\treturn r;\n"
		"}\n"));

	//A conversion function's result that matches the parameter beats one that needs converting.
	AssertInt(1, TestCPP65Main(
		"class CInt { public: int m; CInt(int i) { m = i; } operator int() const { return m; } };\n"
		"int P(int e, int a) { return 1; }\n"
		"int P(int e, unsigned a) { return 2; }\n"
		"int P(unsigned e, unsigned a) { return 3; }\n"
		"int main() { CInt c(5); return P(7, c); }\n"));

	//(Class)x and static_cast<Class>(x) make a temporary, also as a variadic argument.
	AssertInt(55150, TestCPP65Main(
		"struct E { int v; };\n"
		"class CP { public: E* mp; CP() { mp = 0; } CP(E* p) { mp = p; } CP(const CP& c) { mp = c.mp; } };\n"
		"class P : public CP { public: int k; P() : CP() { k = 3; } P(E* p) : CP(p) { k = 4; } };\n"
		"int Get(CP c) { return c.mp ? c.mp->v : 100; }\n"
		"template<typename ... Args> int Pass(Args ... args) { return Get(args...); }\n"
		"int main()\n"
		"{\n"
		"\tE e; e.v = 5;\n"
		"\tP p(&e);\n"
		"\tCP a = (CP)p;\n"
		"\tCP b = static_cast<CP>(&e);\n"
		"\treturn Get((CP)0) + Pass((CP)&e) * 1000 + a.mp->v * 10 + Get(b) * 10000;\n"
		"}\n"));

	//&(c = 'A') is c's address after the assignment.
	AssertInt(7130, TestCPP65Main(
		"int Read(char* p) { return *p; }\n"
		"int main() { char c; int i = 5; int* p = &(i += 2); return Read(&(c = 'A')) + *p * 1000 + c; }\n"));

	//Pointers to virtual member functions call through the object's vtable; pointers to members compare.
	AssertInt(10807012, TestCPP65Main(
		"struct B { int m; virtual int F(int x) { return x + 1; } virtual int G(int x) { return x * 2; } int H(int x) { return x - m; } };\n"
		"struct D : B { int F(int x) override { return x + 100; } };\n"
		"typedef int (B::*FB)(int);\n"
		"int Call(B* p, FB f, int x) { return (p->*f)(x); }\n"
		"int main() { B b; D d; b.m = 1; d.m = 2; FB f = &B::F; return Call(&b, f, 1) + Call(&d, f, 1) * 10 + Call(&d, &B::G, 3) * 1000 + Call(&d, &B::H, 10) * 100000 + (f == &B::F) * 10000000; }\n"));

	//A member template whose parameter is a pointer to a member of its template parameter.
	AssertInt(1, TestCPP65Main(
		"struct U { int u; };\n"
		"struct A { int k; void F(U* p, void* q) {} };\n"
		"typedef void (A::*FA)(U*, void*);\n"
		"class C\n"
		"{\n"
		"public:\n"
		"\tFA mf;\n"
		"\ttemplate <class M> void SetFunction(void(M::*f)(U*, void*));\n"
		"};\n"
		"template <class M> void C::SetFunction(void(M::*f)(U*, void*)) { mf = (FA)f; }\n"
		"int main() { C c; c.SetFunction(&A::F); return c.mf == &A::F; }\n"));

	//Overloaded function and member templates (also on const) instantiated with the same arguments are different
	//functions.
	AssertInt(212114, TestCPP65Main(
		"struct C\n"
		"{\n"
		"\tint m;\n"
		"\ttemplate<class M> int Add(void) { return Add<M>(10); }\n"
		"\ttemplate<class M> int Add(int i) { return i + (int)sizeof(M); }\n"
		"\ttemplate<class M> int Get(void) { return 1; }\n"
		"\ttemplate<class M> int Get(void) const { return 2; }\n"
		"};\n"
		"template<class M> int F(M m) { return 1; }\n"
		"template<class M> int F(M m, int i) { return 2; }\n"
		"int main() { C c; const C& d = c; return c.Add<int>() + c.Get<char>() * 100 + d.Get<char>() * 1000 + F<int>(1) * 10000 + F<int>(1, 2) * 100000; }\n"));

	//= default copy assignment is the implicit copy.
	AssertInt(943, TestCPP65Main(
		"template<class M, int I> class A { public: M ma[I]; int n; A& operator = (const A&) = default; };\n"
		"template<class M, int I> class AP : public A<M*, I> { };\n"
		"struct S { int k; virtual int F() { return k; } S& operator=(const S&) = default; };\n"
		"int main() { AP<int, 2> a, b; int x = 3; b.ma[1] = &x; b.n = 4; a = b; S s, t; t.k = 9; s = t; return *a.ma[1] + a.n * 10 + s.F() * 100; }\n"));

	//A function that returns without return destroys its object parameters too.
	AssertInt(111, TestCPP65Main(
		"int giLive = 0;\n"
		"class P\n"
		"{\n"
		"public:\n"
		"\tint m;\n"
		"\tP() { m = 0; giLive++; }\n"
		"\tP(const P& c) { m = c.m; giLive++; }\n"
		"\t~P() { giLive--; }\n"
		"};\n"
		"struct S { int k; void A(P a) { k = a.m; } void B(int i, P a) { k = a.m; } };\n"
		"int F(P a) { return a.m; }\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tS s;\n"
		"\tP a;\n"
		"\ts.A(a); r += giLive;\n"
		"\ts.B(1, a); r += giLive * 10;\n"
		"\tF(a); r += giLive * 100;\n"
		"\treturn r;\n"
		"}\n"));

	//sizeof a field that is an array is the array's size.
	AssertInt(12807128, TestCPP65Main(
		"typedef unsigned int uint32;\n"
		"#define N 30\n"
		"class C { public: uint32 ma[N + 2]; char mb[7]; int Size() { return (int)sizeof(ma) + (int)sizeof(mb) * 1000 + (int)sizeof(this->ma) * 100000; } };\n"
		"int main() { C c; return c.Size(); }\n"));
	AssertInt(4281640, TestCPP65Main(
		"struct S { int ma[10]; char mc; short ms[3]; };\n"
		"S gs;\n"
		"int g[7];\n"
		"int main() { S s; S* p = &s; return (int)sizeof(s.ma) + (int)sizeof(p->ms) * 100 + (int)sizeof(gs.mc) * 1000 + (int)sizeof(g) * 10000 + (int)sizeof(p->ma[2]) * 1000000; }\n"));

	//#pragma pack(push, n), pack(pop), pack(n) and pack() lay classes out like MSVC.
	AssertInt(16682634, TestCPP65Main(
		"struct SName { int miLength; char msz[4]; };\n"
		"#pragma pack(push, 1)\n"
		"class CS\n"
		"{\n"
		"public:\n"
		"\tunsigned int miLength;\n"
		"\tchar mszMagic[4];\n"
		"\tchar mszType[4];\n"
		"\tunsigned int miIgnored;\n"
		"\tlong long moi;\n"
		"\tunsigned short muiSize;\n"
		"\tSName msName;\n"
		"};\n"
		"#pragma pack(pop)\n"
		"struct B { char c; int a; };\n"
		"#pragma pack(2)\n"
		"struct C { char c; int a; };\n"
		"#pragma pack()\n"
		"struct D { char c; long long a; };\n"
		"int main() { CS s; return (int)sizeof(CS) + (int)((char*)&s.msName - (char*)&s) * 100 + (int)sizeof(B) * 10000 + (int)sizeof(C) * 100000 + (int)sizeof(D) * 1000000; }\n"));

	//Temporary objects in if, while and for conditions are destroyed whichever way the condition goes.
	AssertInt(1010000, TestCPP65Main(
		"int giLive = 0;\n"
		"struct T { int k; int Text() { return k; } };\n"
		"T gt;\n"
		"class P\n"
		"{\n"
		"public:\n"
		"\tT* mp;\n"
		"\tP() { mp = &gt; giLive++; }\n"
		"\tP(const P& c) { mp = c.mp; giLive++; }\n"
		"\t~P() { giLive--; }\n"
		"\tT* operator -> () { return mp; }\n"
		"};\n"
		"P Get(int i) { P p; return p; }\n"
		"bool Check(int a, int b) { return a == b; }\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tgt.k = 3;\n"
		"\tif (!Check(3, Get(0)->Text())) r += 1;\n"
		"\tr += giLive * 10;\n"
		"\twhile (Check(4, Get(1)->Text())) { r += 1000; }\n"
		"\tr += giLive * 100;\n"
		"\tfor (int i = 0; Check(i, Get(2)->Text() - 3); i++) { r += 10000; }\n"
		"\tr += giLive * 100000;\n"
		"\tr += (Check(3, Get(3)->Text()) ? 1 : 2) * 1000000;\n"
		"\tr += giLive * 10000000;\n"
		"\treturn r;\n"
		"}\n"));

	//memcpy (and __builtin_memcpy) of a constant number of bytes, up to 64, is copied in place: 8, 4, 2 and 1
	//bytes at a time at any alignment, returning the destination.  Nothing calls memcpy, which isn't linked.
	AssertInt(63, TestCPP65Main(
		"#include <string.h>\n"
		"unsigned char gaSource[80];\n"
		"unsigned char gaDest[80];\n"
		"int Same(int iDest, int iSource, int n)\n"
		"{\n"
		"\tfor (int i = 0; i < n; i++)\n"
		"\t{\n"
		"\t\tif (gaDest[iDest + i] != gaSource[iSource + i]) return 0;\n"
		"\t}\n"
		"\treturn (gaDest[iDest + n] == 0xEE) && ((iDest == 0) || (gaDest[iDest - 1] == 0xEE));\n"
		"}\n"
		"void Clear(void)\n"
		"{\n"
		"\tfor (int i = 0; i < 80; i++) gaDest[i] = 0xEE;\n"
		"}\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tvoid* pv;\n"
		"\tunsigned long long ull;\n"
		"\tfor (int i = 0; i < 80; i++) gaSource[i] = (unsigned char)(i * 7 + 1);\n"
		"\tClear(); memcpy(gaDest + 3, gaSource + 1, 1); r += Same(3, 1, 1);\n"
		"\tClear(); memcpy(gaDest + 5, gaSource + 1, 7); r += Same(5, 1, 7) * 2;\n"
		"\tClear(); memcpy(gaDest + 1, gaSource + 2, 15); r += Same(1, 2, 15) * 4;\n"
		"\tClear(); pv = __builtin_memcpy(gaDest + 2, gaSource + 1, 37); r += (Same(2, 1, 37) && (pv == gaDest + 2)) * 8;\n"
		"\tClear(); pv = memcpy(gaDest, gaSource + 1, 64); r += (Same(0, 1, 64) && (pv == gaDest)) * 16;\n"
		"\tmemcpy(&ull, gaSource + 3, sizeof(ull)); r += (ull == *(unsigned long long*)(gaSource + 3)) * 32;\n"
		"\treturn r;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Every BaseLib .cpp file compiles for the 65C64 and links (with a main that uses
// none of it).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorAllBaseLib(void)
{
	CChars	szErrors;
	size	uiFiles;

	szErrors.Init();
	uiFiles = TestCPP65CompileLibrary("BaseLib", &szErrors);
	AssertTrue(uiFiles > 350);
	AssertString("", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every StandardLib .cpp file compiles for the 65C64 and links (with a main that
// uses none of it).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorAllStandardLib(void)
{
	CChars	szErrors;
	size	uiFiles;

	szErrors.Init();
	uiFiles = TestCPP65CompileLibrary("StandardLib", &szErrors);
	AssertTrue(uiFiles > 100);
	AssertString("", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Programs whose functions are loaded from a drive when they are first called give
// the same results.  Only some of the units are loaded: the ones a run calls.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorLazy(void)
{
	static const char*	aszMD5[] = { "BaseLib/MD5.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Input/CPP65/MD5Project/Main.cpp", NULL };
	static const char*	aszRedBlackTree[] = { "BaseLib/RedBlackTree.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Libc65/stdlib.cpp", "BaseLib/TrueMallocator.cpp", "Libc65/ctype.cpp", "Input/CPP65/RedBlackTreeProject/FreeListStub.cpp", "Input/CPP65/RedBlackTreeProject/Main.cpp", NULL };
	static const char*	aszSort[] = { "BaseLib/QuickSort.cpp", "BaseLib/BubbleSort.cpp", "BaseLib/BinarySearch.cpp", "Input/CPP65/SortProject/MemSwpStub.cpp", "Input/CPP65/SortProject/Main.cpp", NULL };
	static const char*	aszFloat[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", NULL };
	static const char*	aszNone[] = { NULL };
	size				uiUnits;
	size				uiLoads;

	AssertInt(0x3F, TestCPP65RunProjectLazy(aszMD5, "", &uiUnits, &uiLoads));
	AssertTrue((uiLoads > 0) && (uiLoads <= uiUnits));
	AssertInt(0xF, TestCPP65RunProjectLazy(aszRedBlackTree, "", &uiUnits, &uiLoads));
	AssertTrue((uiLoads > 0) && (uiLoads <= uiUnits));
	AssertInt(0x7, TestCPP65RunProjectLazy(aszSort, "", &uiUnits, &uiLoads));
	AssertTrue((uiLoads > 0) && (uiLoads <= uiUnits));
	AssertInt(6 + 9, TestCPP65RunProjectLazy(aszFloat, "", &uiUnits, &uiLoads, "int Never(float x) { return (int)(x * 100); }\nint main() { float f = 1.5f; double d = 2.25; if (f > 10.0f) return Never(f); return (int)(f * 4 + d * 4); }\n"));
	AssertTrue((uiLoads > 0) && (uiLoads < uiUnits));

	//A global object, a virtual call, a function pointer and recursion.  Unused is left out; Twice is loaded
	//when Apply calls it through the pointer.
	AssertInt(5 + 10 + 6 + 120, TestCPP65RunProjectLazy(aszNone, "", &uiUnits, &uiLoads,
		"struct S { int m; S(int v) : m(v) {} ~S() { *(int*)0x100000 = m; } };\n"
		"S gS(5);\n"
		"struct B { virtual int F() { return 1; } };\n"
		"struct D : B { int F() { return 10; } };\n"
		"int Twice(int x) { return x * 2; }\n"
		"int Apply(int (*f)(int), int x) { return f(x); }\n"
		"int Fact(int n) { return n <= 1 ? 1 : n * Fact(n - 1); }\n"
		"int Unused() { return 99; }\n"
		"int main() { D d; B* p = &d; return gS.m + p->F() + Apply(Twice, 3) + Fact(5); }\n"));
	AssertTrue((uiLoads > 0) && (uiLoads <= uiUnits));
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib code with the Libc65 code it needs, run on the 65C64.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorBaseLib(void)
{
	static const char*	aszMD5[] = { "BaseLib/MD5.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Input/CPP65/MD5Project/Main.cpp", NULL };
	static const char*	aszMersenneTwister[] = { "BaseLib/MersenneTwister.cpp", "Libc65/time.cpp", "Input/CPP65/MersenneTwisterProject/Main.cpp", NULL };
	static const char*	aszSort[] = { "BaseLib/QuickSort.cpp", "BaseLib/BubbleSort.cpp", "BaseLib/BinarySearch.cpp", "Input/CPP65/SortProject/MemSwpStub.cpp", "Input/CPP65/SortProject/Main.cpp", NULL };
	static const char*	aszRedBlackTree[] = { "BaseLib/RedBlackTree.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Libc65/stdlib.cpp", "BaseLib/TrueMallocator.cpp", "Libc65/ctype.cpp", "Input/CPP65/RedBlackTreeProject/FreeListStub.cpp", "Input/CPP65/RedBlackTreeProject/Main.cpp", NULL };

	//MD5Dump makes a CChars, which is not compiled here, but nothing calls MD5Dump so it is left out.
	AssertInt(0x3F, TestCPP65RunProject(aszMD5, ""));

	//CFreeList is a stub over malloc.
	AssertInt(0xF, TestCPP65RunProject(aszRedBlackTree, ""));

	//Static functions and globals are each unit's own.
	static const char*	aszStatic[] = { "Input/CPP65/StaticProject/Other.cpp", NULL };
	AssertInt(11 + 22 * 100, TestCPP65RunProject(aszStatic, "", 100000, "static int giValue = 10;\nstatic int Value(void) { return 1; }\nint Other(void);\nint main() { return Value() + giValue + Other() * 100; }\n"));

	//floats, against the same calls natively.
	AssertCPP65FloatHelper();
	AssertCPP65Quaternion();

	//MT19937 against its reference sequence, and Libc65's time.
	AssertInt(0xFF, TestCPP65RunProject(aszMersenneTwister, ""));

	//QuickSort has an unnamed struct and gotos.  MemSwp is a stub (StringHelper has floating point).
	AssertInt(0x7, TestCPP65RunProject(aszSort, ""));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Error(const char* szExpected, const char* szSource)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertFalse(TestCPP65Generate(&szAssembly, &szErrors, szSource));
	AssertString(szExpected, szErrors.Text());
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPP65Generates(const char* szSource)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, szSource));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A static local's guard has three states (CppParserTodo.txt question 6):
// reached again while it is being made, as g's v is when its initialiser
// calls g again, the program stops at R_RecursiveInit.  A static local
// that is initialised in the data has no guard and no such call.
// [stmt.dcl] 4
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorStaticLocalGuard(void)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "int f(int n);\nint g(int n) { static int v = f(n); return v; }\nint f(int n) { return (n > 0) ? g(n - 1) : 5; }\n"));
	AssertString("", szErrors.Text());
	AssertTrue(szAssembly.Contains("R_RecursiveInit:"));
	AssertTrue(szAssembly.Contains("G0_v"));
	szErrors.Kill();
	szAssembly.Kill();

	szAssembly.Init();
	szErrors.Init();
	AssertTrue(TestCPP65Generate(&szAssembly, &szErrors, "int g(void) { static int v = 7; return v++; }\n"));
	AssertString("", szErrors.Text());
	AssertFalse(szAssembly.Contains("R_RecursiveInit"));
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is in an inline function or a template's instance is one thing in
// every unit (Input/CPP65/SharedInlineProject; CppParserTodo.txt question
// 5): its static locals, its lambdas' closures and their static locals, and
// a lambda's conversion to a function pointer.  A.cpp and B.cpp both have
// them; counts go on across the two and the pointers are equal.
// [basic.def.odr] 6, [dcl.fct.spec] 4, [expr.prim.lambda] 3
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorSharedInline(void)
{
	static const char*	aszShared[] = { "Input/CPP65/SharedInlineProject/A.cpp", "Input/CPP65/SharedInlineProject/B.cpp", "Input/CPP65/SharedInlineProject/Main.cpp", NULL };

	AssertInt(3225, TestCPP65RunProject(aszShared, ""));
}


//////////////////////////////////////////////////////////////////////////
//
// An inline variable, C++17's, is one object in every unit that defines it
// (Input/CPP65/InlineVariableProject): each unit writes it in a COMDAT
// section and the linker keeps one, and an object's constructor runs once.
// A bit for each that is right; g++ -std=c++17 gives 63 too.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorInlineVariable(void)
{
	static const char*	aszUnits[] = { "Input/CPP65/InlineVariableProject/A.cpp", "Input/CPP65/InlineVariableProject/B.cpp", "Input/CPP65/InlineVariableProject/Main.cpp", NULL };

	AssertInt(63, TestCPP65RunProject(aszUnits, ""));
}


//////////////////////////////////////////////////////////////////////////
//
// typeid(x).name() is the type as the program writes it: fundamental types,
// classes and a template's instance in a namespace, an enum, pointers to
// const, to an array, to a function and to a member, and an object's
// dynamic type (Input/CPP65/TypeNamesProject; CppParserTodo.txt question
// 8).  A bit for each name that is right.  [type.info] 9
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorTypeNames(void)
{
	static const char*	aszNames[] = { "Input/CPP65/TypeNamesProject/Main.cpp", NULL };
	static const char*	aszKinds[] = { "Input/CPP65/TypeNamesKindsProject/Main.cpp", NULL };

	AssertInt(8191, TestCPP65RunProject(aszNames, ""));
	AssertInt(63, TestCPP65RunProject(aszKinds, ""));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorErrors(void)
{
	AssertCPP65Error("Generated.cpp (1, 27): The operands must be integers [f]\n", "float f; int g() { return f % 2; }");
	AssertCPP65Error("Generated.cpp (1, 43): No operator new takes the placement arguments [new]\n", "struct S { int i; }; S* f(int n) { return new (n, 2) S; }");
	AssertCPP65Error("Generated.cpp (1, 24): new Type[count](arguments) can only be () [new]\n", "int* f(int n) { return new int[n](1); }");
	AssertCPP65Error("Generated.cpp (1, 44): The object has no conversion to the type it is used as [p]\n", "struct P { int x; }; int f() { P p; return p; }");
	AssertCPP65Error("Generated.cpp (1, 32): No function matches the arguments (): it takes (int) [f]\n", "int f(int a); int g() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 16): break outside a loop or switch [break]\n", "void f(void) { break; }");
	AssertCPP65Error("Generated.cpp (1, 33): __builtin_alloca is not supported [__builtin_alloca]\n", "int f(int n) { char* p = (char*)__builtin_alloca(n); return p[0]; }");
	AssertCPP65Error("Generated.cpp (1, 41): __builtin_alloca is not supported [__builtin_alloca]\n", "int g(void* p); int f(int n) { return g(__builtin_alloca(n)); }");
	//A static local object that is destroyed is, when the program ends (CppParserTodo.txt question 11; TestCPP816ExitOrder).
	AssertCPP65Generates("struct D { ~D() {} }; int f() { static D d; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 149): More than one specialisation of the template matches, and none is more specialised than the others [s]\n", "template<class A, class B> struct S {}; template<class A, class B> struct S<A*, B> {}; template<class A, class B> struct S<A, B*> {}; S<int*, int*> s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 70): The member template has not been defined [c]\n", "struct C { template<class T> int F(T t); }; int main() { C c; return c.F(1); }");
	AssertCPP65Error("Generated.cpp (1, 76): The address of an overloaded function needs the type of the function it is for [F]\n", "int F(short a) { return a; } int F(long a) { return 1; } int (*gp)(char) = F; int main() { return gp(1); }");
	AssertCPP65Error("Generated.cpp (1, 84): The address of an overloaded function needs the type of the function it is for [F]\n", "int F(short a) { return a; } int F(long a) { return 1; } void* G() { return (void*)F; } int main() { return G() != 0; }");
	AssertCPP65Error("Generated.cpp (1, 67): The operand of dynamic_cast is not polymorphic [dynamic_cast]\n", "struct P { int x; }; struct Q : P { int y; }; Q* f(P* p) { return dynamic_cast<Q*>(p); }");
	AssertCPP65Error("Generated.cpp (1, 64): The function is declared override but overrides no virtual function of a base class [g]\n", "struct B { virtual int f() { return 1; } }; struct D : B { int g() override { return 2; } }; int h() { D d; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 70): The function overrides one declared final [f]\n", "struct B { virtual int f() final { return 1; } }; struct D : B { int f() { return 2; } }; int h() { D d; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 68): The operand of dynamic_cast is not polymorphic [dynamic_cast]\n", "struct P { int x; }; struct Q : P { int y; }; int g(P& p) { return dynamic_cast<Q&>(p).y; }");

	//A lambda may use a constant it doesn't capture where its value is used at once (TestCPPConformance's
	//LambdaUncapturedConstant), but a reference bound to it odr-uses it (MSVC, with /Zc:lambda, takes this one; g++
	//doesn't).  A const enum is a constant as an integer is (MSVC wants it captured).  [basic.def.odr] 3, [expr.const] 2.7
	AssertCPP65Error("Generated.cpp (1, 62): The lambda doesn't capture the variable [n]\n", "int main() { const int n = 5; auto f = []() { const int& r = n; return r; }; return f(); }");
	AssertCPP65Generates("int main() { enum E { A = 2, B = 3 }; const E e = B; auto f = [](int x) { return x * e; }; return f(2); }");

	//What a virtual base makes ill-formed (MSVC takes the member pointer, which its pointers to members can hold).  [conv.mem] 2, [expr.static.cast] 11
	AssertCPP65Error("Generated.cpp (1, 81): A pointer to a member of a virtual base can't be converted to a pointer to a member of a class derived from it [&]\n", "struct A { int a; }; struct B : virtual A { int b; }; int f(B& b) { int B::*p = &A::a; return b.*p; }");
	AssertCPP65Error("Generated.cpp (1, 91): A pointer or reference to a virtual base can't be cast to a class derived from it [static_cast]\n", "struct A { int a; virtual ~A() {} }; struct B : virtual A { int b; }; B* f(A* a) { return static_cast<B*>(a); }");
	AssertCPP65Error("Generated.cpp (1, 91): A pointer or reference to a virtual base can't be cast to a class derived from it [static_cast]\n", "struct A { int a; virtual ~A() {} }; struct B : virtual A { int b; }; B& f(A& a) { return static_cast<B&>(a); }");

	//A function that isn't const called on a const object says so (it said the arguments didn't match, which they did).
	AssertCPP65Error("Generated.cpp (1, 109): The object is const and the function that takes these arguments isn't a const member function [Other]\n", "struct A { unsigned char v; bool Other(unsigned char x) { return v != x; } bool IsOpen(void) const { return Other(255); } }; int h() { A a; a.v = 0; return a.IsOpen(); }");

	//A constant that running says isn't one says why, and in which constexpr calls.
	AssertCPP65Error("Generated.cpp (3, 8): An array size must be a positive constant: It divides by zero, or the least number by -1, in f(int), called from g(int) [g]\n",
		"constexpr int f(int x) { return 10 / x; }\nconstexpr int g(int x) { return f(x - 1); }\nchar a[g(1)];");
	AssertCPP65Error("Generated.cpp (2, 13): A constexpr variable's initialiser must be a constant: It divides by zero, or the least number by -1, in S::S(int) [s]\n",
		"struct S { int v; constexpr S(int a) : v(10 / a) {} };\nconstexpr S s(0);");
	AssertCPP65Error("Generated.cpp (2, 8): An array size must be a positive constant: Its calls go too deep to be worked out, in deep(int), called from itself 511 times [deep]\n",
		"constexpr int deep(int n) { return n == 0 ? 0 : 1 + deep(n - 1); }\nchar b[deep(1000)];");

	//The limits are at least [implimits]' (Annex B; CppParserTodo.txt question 4): 512 constexpr calls inside one
	//another, and 1,048,576 full-expressions evaluated for one constant, however many instructions they take (200,000
	//turns of the loop are 600,000 full-expressions and some millions of instructions; 400,000 are too many).
	AssertCPP65Generates("constexpr int deep(int n) { return n == 0 ? 0 : 1 + deep(n - 1); }\nchar b[deep(511) - 510];");
	AssertCPP65Generates("constexpr int Count(int n) { int s = 0; for (int i = 0; i < n; i++) { s += i & 1; } return s; }\nchar a[Count(200000) - 99999];");
	AssertCPP65Error("Generated.cpp (2, 8): An array size must be a positive constant: It takes too long to work out, in Count(int) [Count]\n",
		"constexpr int Count(int n) { int s = 0; for (int i = 0; i < n; i++) { s += i & 1; } return s; }\nchar a[Count(400000)];");
	//The least int negated overflows, so it isn't a constant (MSVC takes it without a word).  [expr] 4
	AssertCPP65Error("Generated.cpp (2, 15): A constexpr variable's initialiser must be a constant: Its signed arithmetic overflows [N]\n",
		"constexpr int L = -2147483647 - 1;\nconstexpr int N = -L;");
	AssertCPP65Error("Generated.cpp (1, 66): dynamic_cast needs a pointer to a class or to void [dynamic_cast]\n", "struct B { virtual int F() { return 0; } }; int g(B* b) { return dynamic_cast<int*>(b) != 0; }");
	AssertCPP65Error("Generated.cpp (1, 92): The operand of dynamic_cast must be a pointer to a class [dynamic_cast]\n", "struct B { virtual int F() { return 0; } }; struct D : B { int y; }; D* g(int* p) { return dynamic_cast<D*>(p); }");
	AssertCPP65Error("Generated.cpp (1, 35): __builtin_bcd_add and __builtin_bcd_subtract are the W65C816's decimal mode: use BaseLib's BCDAdd and BCDSubtract [__builtin_bcd_add]\n", "int f(unsigned short* p) { return __builtin_bcd_add(p, p, 1, 0); }");

	//A builtin's arguments are counted as its table entry says (CCPPUnit::FindBuiltin); one the compiler doesn't
	//do is an error.
	AssertCPP65Error("Generated.cpp (1, 28): The builtin takes one argument [__builtin_ctz]\n", "int f(unsigned u) { return __builtin_ctz(u, 1); }");
	AssertCPP65Error("Generated.cpp (1, 28): The builtin takes two arguments [__builtin_expect]\n", "int f(unsigned u) { return __builtin_expect(u); }");
	AssertCPP65Error("Generated.cpp (1, 28): This builtin is not supported by the compiler yet [__builtin_frobnicate]\n", "int f(unsigned u) { return __builtin_frobnicate(u); }");

	//A program built without exceptions (CCPPCompileOptions::mbExceptions, which a program turns on) can't throw or try.
	AssertCPP65Error("Generated.cpp (1, 12): throw can't be used: the program is built without exceptions (the Exceptions option) [throw]\n", "void f() { throw 1; }");
	AssertCPP65Error("Generated.cpp (1, 12): try can't be used: the program is built without exceptions (the Exceptions option) [try]\n", "void f() { try { } catch (...) { } }");
	AssertCPP65Error("Generated.cpp (1, 9): try can't be used: the program is built without exceptions (the Exceptions option) [try]\n", "int f() try { return 1; } catch (...) { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 23): try can't be used: the program is built without exceptions (the Exceptions option) [try]\n", "struct S { int v; S() try : v(1) { } catch (...) { } }; int f() { S s; return s.v; }");
}

//////////////////////////////////////////////////////////////////////////
//
// The errors of the semantic layer (CCPPUnit and the classes round it) that
// no test raised: each with the text it is said in, and where (appendix A
// of SmellCheckFindings.txt; SemanticLayerPlan.txt stage 0).  Where one text
// is said in two places there is a program for each.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorSemanticErrors(void)
{
	AssertCPP65Error("Generated.cpp (1, 51): A constexpr variable's initialiser must be a constant: It is the address of a variable of the function, which has none until the program runs [*]\n", "int f() { constexpr int a = 1; constexpr const int* p = &a; return *p; } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 12): A destructor can't be constexpr [constexpr]\n", "struct S { constexpr ~S() {} }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 30): A constexpr function must return a literal type [constexpr]\n", "struct N { N() {} ~N() {} }; constexpr N f() { return N(); } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): A function whose return type is written after it is declared auto, and nothing more [*]\n", "auto* f() -> int { return 0; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 20): The alignment must be a constant [n]\n", "int n = 4; alignas(n) int x; int main() { return x; }");
	AssertCPP65Error("Generated.cpp (1, 48): A template template parameter used outside an instantiation [m]\n", "template<template<class> class C> struct S { C m; }; template<class T> struct V {}; S<V> s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 42): A class template needs template arguments [s]\n", "template<class T> struct S { int a; }; S s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 64): The qualifier is not the object's class or one of its bases [b]\n", "struct A { int x; }; struct B { int y; }; int f(B* b) { return b->A::x; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 12): This virtual function's declaration is not supported by the compiler yet [virtual]\n", "struct S { virtual int f(int a[-1]) { return 0; } }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 24): This virtual function's declaration is not supported by the compiler yet [f]\n", "struct S { virtual int f(int a[-1]); }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 32): A member function declared by a type that depends on a template parameter is not supported by the compiler yet [f]\n", "template<class T> struct S { T f; }; S<int()> s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 23): A bit-field can't be static [a]\n", "struct S { static int a : 3; }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 18): A bit-field must be an integer, bool or enum [a]\n", "struct S { float a : 3; }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 10): The type trait needs more types [__is_base_of]\n", "bool b = __is_base_of(int); int main() { return b; }");
	AssertCPP65Error("Generated.cpp (1, 29): The function's name can't be part of a wide string literal [L\"a\"]\n", "const wchar_t* f() { return L\"a\" __FUNCTION__; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 57): Only the parameter pack of the function the lambda is in can be captured as a pack [v]\n", "template<class... A> int f(A... a) { int v = 0; return [v...]{ return 0; }(); } int main() { return f(1); }");
	AssertCPP65Error("Generated.cpp (1, 85): The lambda doesn't capture the parameter pack [a]\n", "int g(int x) { return x; } template<class... A> int f(A... a) { return []{ return g(a...); }(); } int main() { return f(1); }");
	AssertCPP65Error("Generated.cpp (1, 33): The variable is captured twice [a]\n", "int f() { int a = 0; return [a, a]{ return a; }(); } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 79): The variable is captured twice [a]\n", "int g(int x) { return x; } template<class... A> int f(A... a) { return [a..., a...]{ return g(a...); }(); } int main() { return f(1); }");
	AssertCPP65Error("Generated.cpp (1, 47): The lambda doesn't capture this [m]\n", "struct S { int m; int f() { return []{ return m; }(); } }; int main() { S s; s.m = 1; return s.f(); }");
	AssertCPP65Error("Generated.cpp (1, 40): The lambda doesn't capture this [this]\n", "struct S { int f() { return []{ return this != 0; }(); } }; int main() { S s; return s.f(); }");
	AssertCPP65Error("Generated.cpp (1, 22): What the lambda captures can't be worked out [&]\n", "int main() { return [&r = 1 + 2]{ return r; }(); }");
	AssertCPP65Error("Generated.cpp (1, 19): A list in braces is a std::initializer_list, which needs <initializer_list> [x]\n", "int main() { auto x = {1, 2}; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 126): The values in braces aren't all of the same type, which auto needs [2.0]\n", "namespace std { template<class T> class initializer_list { const T* p; decltype(sizeof(0)) n; }; } int main() { auto x = {1, 2.0}; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 66): The pack expansion names no parameter pack [int]\n", "template<class T> struct S {}; template<class... A> struct W { S<int...> s; }; W<int> w; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 46): The pack expansion names no parameter pack [B]\n", "struct B {}; template<class... A> struct D : B... {}; D<int> d; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 141): The packs the pack expansion expands have different lengths [P]\n", "template<class... T> struct L {}; template<class A, class B> struct P {}; template<class... A> struct X { template<class... B> struct Y { L<P<A, B>...> m; }; }; X<int, char>::Y<int> y; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 124): The packs the pack expansion expands have different lengths [M]\n", "struct B1 {}; template<class T, class U> struct M : B1 {}; template<class... A> struct X { template<class... B> struct Y : M<A, B>... {}; }; X<int, char>::Y<int> y; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 54): An array that is a range must have a length [a]\n", "extern int a[]; int main() { int s = 0; for (int x : a) s += x; return s; }");
	AssertCPP65Error("Generated.cpp (1, 51): A variable template is named with its template arguments [v]\nGenerated.cpp (1, 51): A variable template is named with its template arguments [v]\nGenerated.cpp (1, 51): Only variables are supported by the compiler here yet [v]\n", "template<class T> T v = T(1); int main() { return v; }");
	AssertCPP65Error("Generated.cpp (1, 25): The explicit instantiation names no variable template or static data member of a class template's instance [g]\n", "int g = 1; template int g; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 45): The explicit instantiation names no function template [k]\n", "template<class T> struct W {}; template int k(int); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 43): The template argument must be a constant [n]\n", "int n = 1; template<int N> struct S {}; S<n> s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 34): The template argument must be a constant [s]\n", "template<int N> struct S {}; S<> s; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 67): The template argument must name a global or a function [&]\n", "template<int* P> struct S {}; int main() { static int q; int x; S<&x> s; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 50): The template argument must be a class template or an alias template [int]\n", "template<template<class> class C> struct S {}; S<int> s; int main() { return 0; }");
	//A class's error built with a constant's reason was said as whatever was in its memory afterwards (stage 0): the text is asserted.
	AssertCPP65Error("Generated.cpp (1, 32): A bit-field's width must be a constant of 0 or more [gN]\n", "int gN = 3; struct S { int a : gN; }; int main() { S s; s.a = 1; return s.a; }");
	AssertCPP65Error("Generated.cpp (1, 20): A bit-field's width must be a constant of 0 or more [-]\n", "struct S { int a : -1; }; int main() { return sizeof(S); }");
	AssertCPP65Error("Generated.cpp (1, 20): A bit-field can't be wider than its type [99]\n", "struct S { int a : 99; }; int main() { return sizeof(S); }");
	//A class with one is laid out as if it were no wider, so its uses aren't errors too: that is the only error
	//(DifferentialFindings.txt 2: a global made from braces, one returned, a member's address in a global's initialiser).
	AssertCPP65Error("Generated.cpp (1, 20): A bit-field can't be wider than its type [99]\n", "struct S { int a : 99; int b; }; S g = {5, 2}; int main() { return g.a + g.b; }");
	AssertCPP65Error("Generated.cpp (1, 20): A bit-field can't be wider than its type [40]\n", "struct S { int a : 40; }; S g; S f() { return g; } int main() { return f().a; }");
	AssertCPP65Error("Generated.cpp (1, 23): A bit-field can't be wider than its type [40]\n", "struct T { unsigned : 40; long f; } t[7]; long* p = &t[5].f; int main() { return (int)*p; }");
	AssertCPP65Error("Generated.cpp (1, 20): A named bit-field can't have a width of 0 [0]\n", "struct S { int a : 0; }; int main() { return sizeof(S); }");
}


//////////////////////////////////////////////////////////////////////////
//
// What a function's declaration and definition may not be, each error with
// its text and where it is said (CCPPFunctionDeclarer): its name and where
// it is defined, an operator's, an allocation function's and a literal
// operator's parameters, what an abstract class can't be, a redeclaration
// that differs, default arguments, extern "C", & and && overloads, auto's
// returns, = default and = delete, and a constructor's member initialisers.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorFunctionDeclarations(void)
{
	//The allocation and deallocation functions' names: new and delete, each with [] and without.
	AssertTrue(CPPIsNewName(CPP_OPERATOR_NAME(CT_new)));
	AssertTrue(CPPIsNewName(CPP_ARRAY_OPERATOR_NAME(CT_new)));
	AssertFalse(CPPIsNewName(CPP_OPERATOR_NAME(CT_delete)));
	AssertTrue(CPPIsDeleteName(CPP_OPERATOR_NAME(CT_delete)));
	AssertTrue(CPPIsDeleteName(CPP_ARRAY_OPERATOR_NAME(CT_delete)));
	AssertFalse(CPPIsDeleteName(CPP_ARRAY_OPERATOR_NAME(CT_new)));
	AssertTrue(CPPIsAllocationName(CPP_ARRAY_OPERATOR_NAME(CT_new)));
	AssertFalse(CPPIsAllocationName(CPP_OPERATOR_NAME(CT_Add)));
	AssertFalse(CPPIsAllocationName(CPP_CONVERSION_NAME));
	AssertFalse(CPPIsAllocationName(-1));

	AssertCPP65Error("Generated.cpp (1, 1): Conversion functions outside classes and names qualified by what isn't a namespace are not supported by the compiler yet [operator]\n", "operator int() { return 0; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 44): The function is defined in a namespace that doesn't enclose it [A]\n", "namespace A { int f(); } namespace C { int A::f() { return 0; } } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): Only a member function is const [f]\nGenerated.cpp (1, 36): The function has not been declared [f]\n", "int f() const; int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 5): Only a member function is volatile [f]\nGenerated.cpp (1, 52): The function has not been declared [f]\n", "int f() volatile { return 0; } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 5): Only a member function is const [f]\nGenerated.cpp (1, 49): The function has not been declared [f]\n", "int f() const { return 0; } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 5): operator new returns void* [operator]\n", "int operator new(decltype(sizeof(0)) n); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): operator new's first parameter is a std::size_t [*]\n", "void* operator new(int n); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): operator delete returns void [operator]\n", "int operator delete(void* p); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 6): operator delete's first parameter is a void* [operator]\n", "void operator delete(int* p); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): operator new's first parameter is a std::size_t [*]\n", "void* operator new[](int n); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): operator delete returns void [operator]\n", "int operator delete[](void* p); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): A literal operator's parameters are one of: const char*; unsigned long long; long double; a character type; a pointer to const characters and a size_t [operator]\n", "int operator \"\" _x(double d) { return 1; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 18): An operator function has no default arguments (but operator()) [operator]\n", "struct S {}; int operator+(S a, S b = S()) { return 0; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 16): An operator function has no default arguments (but operator()) [operator]\n", "struct S { int operator+(int b = 1); }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 5): An operator function that is no class's member has a parameter of a class or an enum [operator]\n", "int operator+(int a, int b) { return 0; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 16): A postfix ++ or --'s second parameter is an int [operator]\n", "struct S {}; S operator++(S& s, long l) { return s; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 14): A postfix ++ or --'s second parameter is an int [operator]\n", "struct S { S operator++(long l); }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 19): An operator new or delete is declared in the global namespace or in a class [*]\n", "namespace N { void* operator new(decltype(sizeof(0)) n); } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 12): An operator new or delete in the global namespace can't be static [*]\n", "static void* operator new(decltype(sizeof(0)) n); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 38): An abstract class is no function's parameter or result: no object of it can be made [*]\n", "struct A { virtual void f() = 0; }; A* g(A a) { return 0; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 15): The function is declared again with another return type [f]\n", "int f(); long f(); int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 33): The parameter's default argument is given once: an earlier declaration has it [1]\n", "int f(int a = 1); int f(int a = 1) { return a; } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 5): A parameter after one with a default argument needs one too [f]\n", "int f(int a = 1, int b) { return a; } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 55): Two extern \"C\" functions of one name are one function: it can't be overloaded [f]\n", "extern \"C\" int f(int a); namespace N { extern \"C\" int f(long a); } int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 27): Where one overload taking these parameters is declared & or &&, each is [f]\n", "struct S { int f() &; int f(); }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 34): Each return of a function declared auto must give the same type [return]\n", "auto f(int a) { if (a) return 1; return 2.0; } int main() { return f(1); }");
	AssertCPP65Error("Generated.cpp (1, 10): A function is deleted where it is first declared [int]\n", "int f(); int f() = delete; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 16): Only a constructor that takes nothing or its own class, a destructor or an operator= that takes its own class is = default [f]\n", "struct S { int f() = default; }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 19): A function that is = default has no default argument [const]\n", "struct S { S(); S(const S& s = *(S*)0) = default; }; int main() { return 0; }");
	//What only the class tells: a constructor or an operator= that is = default takes its own class (said once, here).
	AssertCPP65Error("Generated.cpp (1, 12): Only a constructor that takes nothing or its own class, a destructor or an operator= that takes its own class is = default [S]\n", "struct S { S(int a) = default; }; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 36): Only a constructor that takes nothing or its own class, a destructor or an operator= that takes its own class is = default [S]\n", "struct S { S& operator=(int a); }; S& S::operator=(int a) = default; int main() { S s; return 0; }");
	//A class's own operator= that is = default is the implicit copy assignment, and takes its own class too.
	AssertCPP65Error("Generated.cpp (1, 12): Only a constructor that takes nothing or its own class, a destructor or an operator= that takes its own class is = default [S]\n", "struct S { S& operator=(int a) = default; }; int main() { S s; return 0; }");
	AssertCPP65Generates("struct S { int v; S& operator=(const S& o) = default; }; int main() { S a; S b; a.v = 1; b = a; return b.v; }");
	AssertCPP65Error("Generated.cpp (1, 44): A constructor that names its own class in its member initialisers has no other [S]\n", "struct S { int a; S(int x) : a(x) {} S() : S(1), a(2) {} }; int main() { S s; return s.a; }");
	AssertCPP65Error("Generated.cpp (1, 25): The member initialiser names no member or base of the class [b]\n", "struct S { int a; S() : b(1) {} }; int main() { S s; return s.a; }");
	AssertCPP65Error("Generated.cpp (1, 31): The member or base is named twice in the member initialisers [a]\n", "struct S { int a; S() : a(1), a(2) {} }; int main() { S s; return s.a; }");
	AssertCPP65Error("Generated.cpp (1, 25): The constructor leaves a reference or const member without a value: name it in the member initialisers [S]\n", "struct S { const int a; S() {} }; int main() { S s; return s.a; }");
	AssertCPP65Error("Generated.cpp (1, 20): The constructor leaves a reference or const member without a value: name it in the member initialisers [S]\n", "struct S { int& r; S() {} }; int main() { S s; return 0; }");
	AssertCPP65Error("Generated.cpp (1, 28): The constructor leaves a reference or const member without a value: name it in the member initialisers [S]\n", "struct S { const int a[2]; S() {} }; int main() { S s; return s.a[0]; }");
	AssertCPP65Error("Generated.cpp (1, 46): The class's default constructor is deleted: a reference or const member of it has no initialiser [s]\n", "struct S { const int a[2]; }; int main() { S s; return s.a[0]; }");
	AssertCPP65Generates("struct S { const int a[2]; S() : a() {} }; int main() { S s; return s.a[0]; }");
	//And what they may be: a declaration is of the function declared before it with the same signature, whose
	//defaults it adds to; a function is declared by its type's name; auto's return is worked out from the body.
	AssertCPP65Generates("typedef int Binary(int, int); Binary Add; int Add(int a, int b) { return a + b; } int main() { return Add(1, 2); }");
	AssertCPP65Generates("int f(int a, int b = 2); int f(int a = 1, int b); int f(int a, int b) { return a + b; } int main() { return f(); }");
	AssertCPP65Generates("auto f(int a) { if (a) return 1; return 2; } auto g() -> long { return 3; } int main() { return f(1) + (int)g(); }");
	AssertCPP65Generates("extern \"C\" int f(int a); namespace N { extern \"C\" int f(int a); } int g() { return N::f(1) + f(2); }");
	AssertCPP65Generates("struct S { int f() &; int f() &&; int g() const; int g(); }; int main() { return 0; }");
}


//////////////////////////////////////////////////////////////////////////
//
// What a variable of static storage may not be, each error with its text
// and where it is said (CCPPGlobals): its initialiser, a declaration
// again with another type, a definition twice, extern in a block, and an
// anonymous union's members; and what it may be: a reference bound to a
// temporary, a static local that is destroyed, extern in a block, an
// array whose bound a later declaration gives.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorGlobals(void)
{
	AssertCPP65Error("Generated.cpp (1, 12): An array needs a list of initialisers [5]\n", "int a[2] = 5; int main() { return a[0]; }");
	AssertCPP65Error("Generated.cpp (1, 25): An extern variable declared in a block can't be initialised there [k]\n", "int main() { extern int k = 1; return k; }");
	AssertCPP65Error("Generated.cpp (1, 31): The qualified name is of nothing its namespace or class declares [w]\nGenerated.cpp (1, 28): Only variables with simple names are supported by the compiler yet [N]\n", "namespace N { int v; } int N::w = 1; int main() { return 0; }");
	AssertCPP65Error("Generated.cpp (1, 6): The string has more characters, with its end, than the array has elements [s]\nGenerated.cpp (1, 40): Only variables are supported by the compiler here yet [s]\n", "char s[2] = \"abc\"; int main() { return s[0]; }");
	AssertCPP65Error("Generated.cpp (1, 20): The variable is declared again with another type [v]\n", "extern int v; long v = 1; int main() { return (int)v; }");
	AssertCPP65Error("Generated.cpp (1, 24): The variable is declared again with another type [v]\n", "int v = 1; extern long v; int main() { return v; }");
	AssertCPP65Error("Generated.cpp (1, 30): The variable is declared again with another type [v]\n", "int v; int f() { extern long v; return (int)v; } int main() { return f(); }");
	AssertCPP65Error("Generated.cpp (1, 16): The variable is defined twice [v]\n", "int v = 1; int v = 2; int main() { return v; }");
	AssertCPP65Error("Generated.cpp (1, 12): More initialisers than the array's elements take [{]\n", "int a[1] = { 1, 2 }; int main() { return a[0]; }");
	AssertCPP65Error("Generated.cpp (1, 23): An anonymous union has only public data members that aren't static [struct]\nGenerated.cpp (1, 8): This anonymous union's member is not supported by the compiler yet [union]\n", "static union { int a; struct { int b; }; }; int main() { return a; }");

	//And what they may be.
	AssertCPP65Generates("const long& r = 7; int main() { return (int)r; }");
	AssertCPP65Generates("struct S { int v; S() : v(3) {} ~S() {} }; const S& r = S(); int main() { return r.v; }");
	AssertCPP65Generates("struct B { int v; B() : v(2) {} ~B() {} }; struct D : B { int w; D() : w(1) {} }; const B& r = D(); int main() { return r.v; }");
	AssertCPP65Generates("struct S { int v; S() : v(4) {} ~S() {} }; int f() { static S s; return s.v; } int main() { return f(); }");
	AssertCPP65Generates("int v = 5; int f() { extern int v; return v; } int main() { return f(); }");
	AssertCPP65Generates("extern int a[]; int a[3] = { 1, 2, 3 }; int main() { return a[2]; }");
	AssertCPP65Generates("static union { int a; long b; }; int main() { a = 1; return a; }");
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib projects (one with soft float) run on CFast65C64 and C65C64 in lockstep.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorLockstep(void)
{
	static const char*	aszMD5[] = { "BaseLib/MD5.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Input/CPP65/MD5Project/Main.cpp", NULL };
	static const char*	aszSort[] = { "BaseLib/QuickSort.cpp", "BaseLib/BubbleSort.cpp", "BaseLib/BinarySearch.cpp", "Input/CPP65/SortProject/MemSwpStub.cpp", "Input/CPP65/SortProject/Main.cpp", NULL };
	static const char*	aszRedBlackTree[] = { "BaseLib/RedBlackTree.cpp", "Libc65/string.cpp", "Libc65/string.asm", "Libc65/stdlib.cpp", "BaseLib/TrueMallocator.cpp", "Libc65/ctype.cpp", "Input/CPP65/RedBlackTreeProject/FreeListStub.cpp", "Input/CPP65/RedBlackTreeProject/Main.cpp", NULL };
	static const char*	aszQuaternion[] = { "BaseLib/Quaternion.cpp", "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Input/CPP65/QuaternionProject/Main.cpp", NULL };
	size				uiInstructions;

	AssertInt(0x3F, TestCPP65RunProjectLockstep(aszMD5, "", 20000000, &uiInstructions));
	AssertTrue(uiInstructions > 1000);
	AssertInt(0x7, TestCPP65RunProjectLockstep(aszSort, "", 20000000, &uiInstructions));
	AssertTrue(uiInstructions > 1000);
	AssertInt(0xF, TestCPP65RunProjectLockstep(aszRedBlackTree, "", 20000000, &uiInstructions));
	AssertTrue(uiInstructions > 1000);
	TestCPP65RunProjectLockstep(aszQuaternion, "", 20000000, &uiInstructions);
	AssertTrue(uiInstructions > 1000);
}


//////////////////////////////////////////////////////////////////////////
//
// szAssembly without its source comment lines ("\t\t; ").
//
//////////////////////////////////////////////////////////////////////////
static void TestCPP65WithoutComments(CChars* pszDest, const char* szAssembly)
{
	CArrayChars	aszLines;
	size		ui;

	aszLines.Init();
	aszLines.Split(szAssembly, '\n');
	for (ui = 0; ui < aszLines.NumElements(); ui++)
	{
		if (!aszLines.Get(ui)->StartsWith("\t\t; "))
		{
			pszDest->Append(*aszLines.Get(ui));
			if (ui + 1 < aszLines.NumElements())
			{
				pszDest->AppendNewLine();
			}
		}
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A listing: the C++ source line before the code for it, in order (the
// loop's line again after its body's, as its step follows), and the code
// the same as without the comments, on both targets.  The builder writes a
// unit's listing as Unit.lst.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorListing(void)
{
	static const char*	szSource =
		"int Sum(int* p, int n)\n"
		"{\n"
		"\tint t = 0;\n"
		"\tfor (int i = 0; i < n; i++)\n"
		"\t{\n"
		"\t\tt += p[i];\n"
		"\t}\n"
		"\treturn t;\n"
		"}\n";
	static const char*	aszComments[] = { "\t\t; Generated.cpp(4): for (int i = 0; i < n; i++)\n", "\t\t; Generated.cpp(6): t += p[i];\n", "\t\t; Generated.cpp(4): for (int i = 0; i < n; i++)\n", "\t\t; Generated.cpp(8): return t;\n", NULL };
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	CCPP65Builder		cBuilder;
	CChars				szPlain;
	CChars				szListing;
	CChars				szStripped;
	CChars				szErrors;
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	const char*			szAt;
	size				ui;
	int					i;

	for (ui = 0; ui < 2; ui++)
	{
		cBuilder.Init();
		TestCPP65AddIncludeDirectories(&cBuilder);
		szPlain.Init();
		szListing.Init();
		szErrors.Init();
		cBuilder.GetBuild()->SetTarget(apcTargets[ui]);
		AssertTrue(cBuilder.GetBuild()->Generate("Generated.cpp", szSource, false, &szPlain, &szErrors));
		cBuilder.GetBuild()->SetListing(true);
		AssertTrue(cBuilder.GetBuild()->Generate("Generated.cpp", szSource, false, &szListing, &szErrors));
		AssertString("", szErrors.Text());
		AssertFalse(szPlain.Contains("\t\t;"));

		szAt = szListing.Text();
		for (i = 0; aszComments[i] != NULL; i++)
		{
			szAt = strstr(szAt, aszComments[i]);
			AssertNotNull((void*)szAt);
			if (szAt == NULL)
			{
				break;
			}
			szAt += strlen(aszComments[i]);
		}

		szStripped.Init();
		TestCPP65WithoutComments(&szStripped, szListing.Text());
		AssertString(szPlain.Text(), szStripped.Text());
		szStripped.Kill();
		szErrors.Kill();
		szListing.Kill();
		szPlain.Kill();
		cBuilder.Kill();
	}

	cFileUtil.RemoveDir("Output" _FS_ "CPP65Listing");
	cBuilder.Init();
	cBuilder.SetTarget(TestCPPTarget65C64());
	TestCPP65AddIncludeDirectories(&cBuilder);
	cBuilder.SetListingDirectory("Output" _FS_ "CPP65Listing");
	AssertTrue(cBuilder.AddSource("Listed.cpp", szSource));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "CPP65Listing" _FS_ "Listed.lst"));
	AssertTrue(strstr(cFile.Text(), "\t\t; Listed.cpp(6): t += p[i];\n") != NULL);
	cFile.Kill();
	cBuilder.Kill();

	//LinkWith's unit is listed too.
	cFileUtil.RemoveDir("Output" _FS_ "CPP65Listing");
	cBuilder.Init();
	cBuilder.SetTarget(TestCPPTarget65C64());
	TestCPP65AddIncludeDirectories(&cBuilder);
	cBuilder.SetListingDirectory("Output" _FS_ "CPP65Listing");
	cBuilder.LinkWith("Linked.cpp", szSource);
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "CPP65Listing" _FS_ "Linked.lst"));
	AssertTrue((cFile.Text() != NULL) && (strstr(cFile.Text(), "\t\t; Linked.cpp(6): t += p[i];\n") != NULL));
	cFile.Kill();
	cBuilder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The layouts file: a line for each class the build's sources lay out, in
// order and each once, with its size, its alignment and where its bases,
// vtable pointer and fields are.  The two targets lay the same classes out
// their own ways.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorLayoutsFile(void)
{
	static const char*	szSource =
		"struct SPair { char c; long l; };\n"
		"class CBase { public: virtual int Get(void) { return mi; } short mi; };\n"
		"class CDerived : public CBase { public: SPair msPair; unsigned mb1 : 3; unsigned mb2 : 5; };\n"
		"struct alignas(8) SAligned { char c; };\n"
		"int Use(void) { CDerived c; SAligned s; SPair p; return sizeof(c) + sizeof(s) + sizeof(p); }\n";
	static const char*	szOther =
		"struct SPair { char c; long l; };\n"
		"struct SOther { SPair s; double d; };\n"
		"int Other(void) { SOther o; return sizeof(o); }\n";
	static CCPPTarget*	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	static const char*	aszExpected[] =
	{
		"CBase First.cpp(2) size 8 align 4 alignas 0 vptr@0 mi@4\n"
		"CDerived First.cpp(3) size 20 align 4 alignas 0 base CBase@0 vptr@0 msPair@8 mb1@16.0 mb2@16.3\n"
		"SAligned First.cpp(4) size 8 align 8 alignas 8 c@0\n"
		"SOther Second.cpp(2) size 16 align 8 alignas 0 s@0 d@8\n"
		"SPair First.cpp(1) size 8 align 4 alignas 0 c@0 l@4\n"
		"SPair Second.cpp(1) size 8 align 4 alignas 0 c@0 l@4\n",

		"CBase First.cpp(2) size 6 align 2 alignas 0 vptr@0 mi@4\n"
		"CDerived First.cpp(3) size 14 align 2 alignas 0 base CBase@0 vptr@0 msPair@6 mb1@12.0 mb2@12.3\n"
		"SAligned First.cpp(4) size 8 align 8 alignas 8 c@0\n"
		"SOther Second.cpp(2) size 14 align 2 alignas 0 s@0 d@6\n"
		"SPair First.cpp(1) size 6 align 2 alignas 0 c@0 l@2\n"
		"SPair Second.cpp(1) size 6 align 2 alignas 0 c@0 l@2\n",
	};
	CCPP65Builder		cBuilder;
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	size				ui;

	for (ui = 0; ui < 2; ui++)
	{
		cFileUtil.RemoveDir("Output" _FS_ "CPP65Layouts");
		cFileUtil.TouchDir("Output" _FS_ "CPP65Layouts");
		cBuilder.Init();
		cBuilder.SetTarget(apcTargets[ui]);
		TestCPP65AddIncludeDirectories(&cBuilder);
		cBuilder.SetLayoutsFile("Output" _FS_ "CPP65Layouts" _FS_ "Layouts.txt");
		AssertTrue(cBuilder.AddSource("First.cpp", szSource));
		AssertTrue(cBuilder.AddSource("Second.cpp", szOther));
		cFile.Init();
		AssertTrue(cFile.Read("Output" _FS_ "CPP65Layouts" _FS_ "Layouts.txt"));
		AssertString(aszExpected[ui], cFile.Text());
		cFile.Kill();
		cBuilder.Kill();
	}

	//Without a layouts file nothing is written.
	cFileUtil.RemoveDir("Output" _FS_ "CPP65Layouts");
	cBuilder.Init();
	cBuilder.SetTarget(TestCPPTarget65C64());
	TestCPP65AddIncludeDirectories(&cBuilder);
	AssertTrue(cBuilder.AddSource("First.cpp", szSource));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "CPP65Layouts"));
	cBuilder.Kill();
}


extern const char*	gaszTestCPPEnumClassSources[];
extern int			gaiTestCPPEnumClassResults[];
extern size			guiTestCPPEnumClassSources;


//////////////////////////////////////////////////////////////////////////
//
// A scoped enum (enum class) runs on the 65C64 as on the W65C816 (the
// sources are TestCPP816EnumClass's); and what one refuses: its value as
// an int, an enumerator without its name, an int as its value, and
// another enum's enumerator compared with its own.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorEnumClass(void)
{
	static const char*	aszRefused[] =
	{
		"enum class E { A };\nint main() { int i = E::A; return i; }\n",
		"enum class E { A };\nint main() { E e = A; return 0; }\n",
		"enum class E { A };\nint main() { E e = 0; return 0; }\n",
		"enum class E { A };\nenum class F { A };\nint main() { return E::A == F::A; }\n",
		"enum class E { A, B };\nint main() { E e = E::B; return e == 1; }\n",
		"enum class E { A, B };\nint main() { E e = E::B; return (int)(e + 1); }\n",
		"enum class E { A, B };\nint F(int i) { return i; }\nint main() { return F(E::B); }\n",
		"enum class E { A, B };\nint main() { E e = E::B; if (e) { return 1; } return 0; }\n",
		"enum class E { A, B };\nint main() { E e = E::A; e++; return 0; }\n",
	};
	CChars	szAssembly;
	CChars	szErrors;
	size	i;

	for (i = 0; i < guiTestCPPEnumClassSources; i++)
	{
		AssertInt(gaiTestCPPEnumClassResults[i], TestCPP65Main(gaszTestCPPEnumClassSources[i]));
	}
	for (i = 0; i < sizeof(aszRefused) / sizeof(char*); i++)
	{
		szAssembly.Init();
		szErrors.Init();
		AssertFalse(TestCPP65Generate(&szAssembly, &szErrors, aszRefused[i], true, NULL));
		szErrors.Kill();
		szAssembly.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The 65C64 lays classes out as MSVC does, and aligns an object to 4
// bytes at most (a frame's places are multiples of 4): what the programs
// the W65C816 lays out its own way (TestCPP816Alignment) give here.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorLayouts(void)
{
	size	i;

	for (i = 0; gasTestCPP65Layouts[i].szSource; i++)
	{
		AssertInt(gasTestCPP65Layouts[i].i65C64, TestCPP65Main(gasTestCPP65Layouts[i].szSource));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Classes with virtual bases are laid out as the Itanium ABI lays them out
// (the sizes and offsets are g++ -m32's), but that a nearly empty virtual
// base (only a vtable pointer) isn't a primary base sharing the class's
// pointer: those are the compiler's own (CppParserTodo.txt stage 9 (d)).
// main returns the first check that fails.
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65GeneratorVirtualBaseLayouts(void)
{
	AssertInt(0, TestCPP65Main(
		"#define OFF(d, T) (int)((char*)static_cast<T*>(&d) - (char*)&d)\n"
		"#define FIELD(d, f) (int)((char*)&d.f - (char*)&d)\n"
		"namespace Diamond { struct A { int a; virtual int f() { return 1; } }; struct B : virtual A { int b; }; struct C : virtual A { int c; }; struct D : B, C { int d; }; }\n"
		"namespace Plain { struct A { int a; }; struct B : virtual A { int b; }; }\n"
		"namespace Empty { struct E { }; struct B : virtual E { int b; }; }\n"
		"namespace Mixed { struct A { int a; }; struct B : virtual A { int b; }; struct C : A { int c; }; struct D : B, C { int d; }; }\n"
		"namespace Two { struct A { int a; }; struct V { int v; virtual int g() { return 2; } }; struct B : virtual A, virtual V { int b; }; struct D : B { int d; }; }\n"
		"namespace Nearly { struct A { virtual int f() { return 1; } }; struct B : virtual A { int b; }; }\n"
		"namespace Deep { struct A { virtual int f() { return 1; } }; struct B : virtual A { }; struct C : virtual B { int f() override { return 3; } }; struct D : virtual C, virtual A { int v; }; }\n"
		"int main()\n"
		"{\n"
		"	Diamond::D d; Plain::B p; Empty::B e; Mixed::D m; Two::D t; Nearly::B n; Deep::D x;\n"
		"	if ((sizeof(Diamond::A) != 8) || (sizeof(Diamond::B) != 16) || (sizeof(Diamond::C) != 16) || (sizeof(Diamond::D) != 28)) return 1;\n"
		"	if ((OFF(d, Diamond::A) != 20) || (OFF(d, Diamond::B) != 0) || (OFF(d, Diamond::C) != 8)) return 2;\n"
		"	if ((FIELD(d, a) != 24) || (FIELD(d, b) != 4) || (FIELD(d, c) != 12) || (FIELD(d, d) != 16)) return 3;\n"
		"	if ((sizeof(Plain::B) != 12) || (OFF(p, Plain::A) != 8) || (FIELD(p, b) != 4)) return 4;\n"
		"	if ((sizeof(Empty::B) != 8) || (OFF(e, Empty::E) != 0) || (FIELD(e, b) != 4)) return 5;\n"
		"	if ((sizeof(Mixed::B) != 12) || (sizeof(Mixed::D) != 24) || (OFF(m, Mixed::C) != 8) || (FIELD(m, c) != 12) || (FIELD(m, d) != 16)) return 6;\n"
		"	if ((sizeof(Two::B) != 20) || (sizeof(Two::D) != 24) || (OFF(t, Two::A) != 12) || (OFF(t, Two::V) != 16) || (FIELD(t, v) != 20) || (FIELD(t, d) != 8)) return 7;\n"
		"	if ((sizeof(Nearly::B) != 12) || (OFF(n, Nearly::A) != 8)) return 8;\n"
		"	if ((sizeof(Deep::D) != 20) || (OFF(x, Deep::A) != 8) || (OFF(x, Deep::B) != 12) || (OFF(x, Deep::C) != 16) || (FIELD(x, v) != 4)) return 9;\n"
		"	return 0;\n"
		"}\n"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65Generator(void)
{
	BeginTests();
	TEST_PART_BEGIN("TestCPP65Generator");

	TypesInit();
	TypeConverterInit();
	C65C64InstructionFactory::GetInstance()->Init();

	TEST_PART(TestCPP65GeneratorAssembly());
	TEST_PART(TestCPP65GeneratorConvention());
	TEST_PART(TestCPP65GeneratorStartUpFile());
	TEST_PART(TestCPP65GeneratorOperatorTypes());
	TEST_PART(TestCPP65GeneratorTypesFoundAgain());
	TEST_PART(TestCPP65GeneratorOperators());
	TEST_PART(TestCPP65GeneratorConversions());
	TEST_PART(TestCPP65GeneratorStatements());
	TEST_PART(TestCPP65GeneratorPrograms());
	TEST_PART(TestCPP65GeneratorQueueOrder());
	TEST_PART(TestCPP65GeneratorClasses());
	TEST_PART(TestCPP65GeneratorExtern());
	TEST_PART(TestCPP65GeneratorNewDelete());
	TEST_PART(TestCPP65GeneratorMemberTemplates());
	TEST_PART(TestCPP65GeneratorDependentMembers());
	TEST_PART(TestCPP65GeneratorSpecialisation());
	TEST_PART(TestCPP65GeneratorMemberPointers());
	TEST_PART(TestCPP65GeneratorTemplateOverloads());
	TEST_PART(TestCPP65GeneratorVariadicTemplates());
	TEST_PART(TestCPP65GeneratorOverloadRanking());
	TEST_PART(TestCPP65GeneratorMemberTemplateCallsPlainOverload());
	TEST_PART(TestCPP65GeneratorBaseLibConstructs());
	TEST_PART(TestCPP65GeneratorStandardLibConstructs());
	TEST_PART(TestCPP65GeneratorArrayTemplate());
	TEST_PART(TestCPP65GeneratorProject());
	TEST_PART(TestCPP65GeneratorExternTemplates());
	TEST_PART(TestCPP65GeneratorStaticConstMembers());
	TEST_PART(TestCPP65GeneratorStaticLocalGuard());
	TEST_PART(TestCPP65GeneratorSharedInline());
	TEST_PART(TestCPP65GeneratorInlineVariable());
	TEST_PART(TestCPP65GeneratorTypeNames());
	TEST_PART(TestCPP65GeneratorNestedQualifiers());
	TEST_PART(TestCPP65GeneratorLateMemberDefinitions());
	TEST_PART(TestCPP65GeneratorExternTemplateProject());
	TEST_PART(TestCPP65GeneratorFloat());
	TEST_PART(TestCPP65GeneratorFloatConstexpr());
	TEST_PART(TestCPP65GeneratorBaseLib());
	TEST_PART(TestCPP65GeneratorAllBaseLib());
	TEST_PART(TestCPP65GeneratorAllStandardLib());
	TEST_PART(TestCPP65GeneratorLazy());
	TEST_PART(TestCPP65GeneratorLockstep());
	TEST_PART(TestCPP65GeneratorErrors());
	TEST_PART(TestCPP65GeneratorSemanticErrors());
	TEST_PART(TestCPP65GeneratorFunctionDeclarations());
	TEST_PART(TestCPP65GeneratorGlobals());
	TEST_PART(TestCPP65GeneratorListing());
	TEST_PART(TestCPP65GeneratorLayoutsFile());
	TEST_PART(TestCPP65GeneratorEnumClass());
	TEST_PART(TestCPP65GeneratorVirtualBaseLayouts());
	TEST_PART(TestCPP65GeneratorLayouts());

	C65C64InstructionFactory::GetInstance()->Kill();
	TypeConverterKill();
	TypesKill();

	TestStatistics();
}
