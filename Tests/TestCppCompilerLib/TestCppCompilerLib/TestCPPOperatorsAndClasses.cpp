#include <string.h>
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "CppCompilerLib/IRParser.h"
#include "CppCompilerLib/IRVerifier.h"
#include "CppCompilerLib/IRInterpreter.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"
#include "TestCPPW65C816.h"


//Statements, operators, casts, constants and classes on each processor, as the compiler's reference states
//them (statements.md, operators.md, casts-and-memory.md, constants.md, classes.md): rules no other test showed.


//////////////////////////////////////////////////////////////////////////
//
// Whether szSource compiles for pcTarget, built with exceptions or without.
// pszErrors gets the compiler's errors.
//
//////////////////////////////////////////////////////////////////////////
static bool OperatorsAndClassesCompiles(const char* szSource, CCPPTarget* pcTarget, bool bExceptions, CChars* pszErrors)
{
	CCPP65Builder		cBuilder;
	CCPPCompileOptions	cOptions;
	CChars				szAssembly;
	bool				bCompiled;

	cBuilder.Init();
	TestCPP65AddIncludeDirectories(&cBuilder);
	cOptions.Init();
	cOptions.mbExceptions = bExceptions;
	szAssembly.Init();
	cBuilder.GetBuild()->SetTarget(pcTarget);
	*cBuilder.GetBuild()->GetOptions() = cOptions;
	bCompiled = cBuilder.GetBuild()->Generate("Test.cpp", szSource, false, &szAssembly, pszErrors) && pszErrors->Empty();
	szAssembly.Kill();
	cBuilder.Kill();
	return bCompiled;
}


//////////////////////////////////////////////////////////////////////////
//
// szSource doesn't compile for pcTarget, and the errors say szReason.
//
//////////////////////////////////////////////////////////////////////////
static void AssertOperatorsAndClassesRefused(const char* szReason, const char* szSource, CCPPTarget* pcTarget, bool bExceptions = false)
{
	CChars	szErrors;

	szErrors.Init();
	AssertFalse(OperatorsAndClassesCompiles(szSource, pcTarget, bExceptions, &szErrors));
	AssertTrue(strstr(szErrors.Text(), szReason) != NULL);
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles szSource for pcTarget and links it after the start up, with
// Libc65's string routines (and the W65C816's math tables).  pszMissing
// gets the labels used but defined nowhere; pszErrors the compiler's and
// the linker's errors.
//
//////////////////////////////////////////////////////////////////////////
static void OperatorsAndClassesLink(const char* szSource, CCPPTarget* pcTarget, CChars* pszErrors, CChars* pszMissing)
{
	static const char*	aszString65C64[] = { "Libc65/string.asm", NULL };
	static const char*	aszStringW65C816[] = { "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	CCPP65Builder		cBuilder;
	CFileUtil			cFileUtil;
	CChars				szLibc65;

	cBuilder.Init();
	cBuilder.SetTarget(pcTarget);
	TestCPP65AddIncludeDirectories(&cBuilder);
	cBuilder.AddStartUp();
	if (pcTarget == TestCPPTargetW65C816())
	{
		TestCPP65LibrariesDirectory(&szLibc65, "Libc65");
		szLibc65.Append("Libc65");
		cFileUtil.FullPath(&szLibc65);
		cBuilder.AddMathTables(szLibc65.Text());
		szLibc65.Kill();
	}
	cBuilder.AddSource("Test.cpp", szSource);
	TestCPP65AddUnits(&cBuilder, (pcTarget == TestCPPTargetW65C816()) ? aszStringW65C816 : aszString65C64, pcTarget != TestCPPTargetW65C816());
	cBuilder.Link();
	pszErrors->Append(cBuilder.GetErrors());
	cBuilder.GetMissingNames(pszMissing);
	cBuilder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function returning a value whose end is reached returns as return;
// does, which C++14 leaves undefined ([stmt.return] p2): the compiler
// gives 0 for a number of any width and a null pointer, though the
// function left other values about, on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPFallingOffTheEnd(void)
{
	const char*	szSource =
		"int gi = 5;\n"
		"int Number(int x) { gi = x * 7 + 100; if (x > 0) return x; }\n"
		"long Long(int x) { gi = x * 9 + 300; if (x > 0) return x; }\n"
		"int* Pointer(int x) { gi = x + 1000; if (x > 0) return &gi; }\n"
		"long long Wide(int x) { gi = x - 1; if (x > 0) return x; }\n"
		"int main() { volatile int z = 0; return (Number(z) == 0) + (Long(z) == 0) * 2 + (Pointer(z) == 0) * 4 + (Wide(z) == 0) * 8 + (Number(3) == 3) * 16; }\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A divide by zero at run time, which C++14 leaves undefined ([expr.mul]
// p4), is neither refused nor trapped.  On the 65C64 at every width, and
// on the W65C816 at 16 bits, an unsigned x / 0 is all ones, a signed one
// -1 for x of 0 or more and 1 below 0, and x % 0 is x.  On the W65C816 at
// 32 and 64 bits the answer follows from the divide routine's loop:
// 7L / 0 is 0xFFFF, 100000L / 0 is 0xFFFFFFFF and 100000L % 0 is 160.
// return 1 / 0; outside a constant expression is taken, and gives -1.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDivisionByZero(void)
{
	const char*	szEveryWidth =
		"int main()\n"
		"{\n"
		"	volatile int z = 0; volatile long lz = 0; volatile long long llz = 0;\n"
		"	volatile unsigned uz = 0; volatile unsigned long ulz = 0; volatile unsigned long long ullz = 0;\n"
		"	volatile int i = 13, n = -13, o = 0; volatile long l = 13, nl = -13; volatile long long ll = 13, nll = -13;\n"
		"	volatile unsigned u = 1234; volatile unsigned long ul = 123456; volatile unsigned long long ull = 1234567;\n"
		"	volatile signed char c = 13;\n"
		"	int r = 0;\n"
		"	r |= (u / uz == ~0u) << 0;\n"
		"	r |= (ul / ulz == 0xFFFFFFFFul) << 1;\n"
		"	r |= (ull / ullz == ~0ull) << 2;\n"
		"	r |= (i / z == -1 && o / z == -1 && n / z == 1 && c / z == -1) << 3;\n"
		"	r |= (l / lz == -1 && nl / lz == 1) << 4;\n"
		"	r |= (ll / llz == -1 && nll / llz == 1) << 5;\n"
		"	r |= (i % z == 13 && n % z == -13 && u % uz == 1234 && c % z == 13) << 6;\n"
		"	r |= (l % lz == 13 && nl % lz == -13 && ul % ulz == 123456) << 7;\n"
		"	r |= (ll % llz == 13 && nll % llz == -13 && ull % ullz == 1234567) << 8;\n"
		"	return r;\n"
		"}\n";
	const char*	szW65C816Wide =
		"int main()\n"
		"{\n"
		"	volatile long lz = 0; volatile unsigned long ulz = 0; volatile unsigned long long ullz = 0;\n"
		"	volatile long a = 7, big = 100000L; volatile unsigned long ub = 100000ul; volatile unsigned long long ull = 100000ull;\n"
		"	int r = 0;\n"
		"	r |= (a / lz == 0xFFFF) << 0;\n"
		"	r |= (big / lz == 0xFFFFFFFF) << 1;\n"
		"	r |= (big % lz == 160) << 2;\n"
		"	r |= (ub / ulz == 0xFFFFFFFFul) << 3;\n"
		"	r |= (ub % ulz == 160) << 4;\n"
		"	r |= (ull / ullz == 0xFFFFFFFFull) << 5;\n"
		"	r |= (ull % ullz == 160) << 6;\n"
		"	return r;\n"
		"}\n";
	const char*	szConstant = "int main() { return 1 / 0; }\n";

	//The 65C64 every width; the W65C816 its 16 bit int's (bits 0, 3, 6) and, by chance, 123456ul / 0 (bit 1).
	AssertInt(511, TestCPP65Main(szEveryWidth));
	AssertInt(1 + 2 + 8 + 64, TestCPP816Run(szEveryWidth, false));

	//The 65C64's wide divides by 0 are all ones and the dividend (bits 1 and 3); the W65C816's are its loop's.
	AssertInt(2 + 8, TestCPP65Main(szW65C816Wide));
	AssertInt(127, TestCPP816Run(szW65C816Wide, false));

	AssertInt(-1, TestCPP65Main(szConstant));
	AssertInt(-1, TestCPP816Run(szConstant, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A shift by a count at or past the promoted left operand's width, or
// negative, is undefined in C++14 ([expr.shift] p1).  Below 64 both
// processors shift everything out: 0, or all sign bits for >> of a
// negative value.  The W65C816 then uses the count's low 6 bits, even for a
// 16 bit int (1 << 64 is 1, 1 << 65 is 2, 1 << -1 is 1 << 63); the 65C64
// shifts everything out for a count of 64 or more, or negative.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPShiftsTooFar(void)
{
	const char*	szSource =
		"int main()\n"
		"{\n"
		"	volatile int one = 1, neg = -8, w16 = 16, w32 = 32, c40 = 40, c63 = 63, c64 = 64, c65 = 65, m1 = -1;\n"
		"	volatile long l1 = 1, ln = -8;\n"
		"	volatile long long ll1 = 1, lln = -8;\n"
		"	int r = 0;\n"
		"	r |= ((one << w16) == 0) << 0;\n"
		"	r |= ((one << w32) == 0) << 1;\n"
		"	r |= ((l1 << w32) == 0 && (ln >> w32) == -1) << 2;\n"
		"	r |= ((l1 << c40) == 0 && (ln >> c40) == -1) << 3;\n"
		"	r |= ((ll1 << c64) == 1 && (ll1 << c65) == 2) << 4;\n"
		"	r |= ((ll1 << c64) == 0 && (ll1 << c65) == 0 && (lln >> c64) == -1) << 5;\n"
		"	r |= ((one << c64) == 1) << 6;\n"
		"	r |= ((one << m1) == 0 && (neg >> m1) == -1) << 7;\n"
		"	r |= ((l1 << c63) == 0 && (ln >> c63) == -1) << 8;\n"
		"	r |= ((one << c65) == 2) << 9;\n"
		"	r |= ((ll1 << m1) == (long long)0x8000000000000000ull) << 10;\n"
		"	r |= ((ll1 << m1) == 0) << 11;\n"
		"	return r;\n"
		"}\n";

	AssertInt(2 + 4 + 8 + 32 + 128 + 256 + 2048, TestCPP65Main(szSource));
	AssertInt(1 + 2 + 4 + 8 + 16 + 64 + 128 + 256 + 512 + 1024, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// Pointers to objects compare as unsigned numbers of 32 bits, the
// W65C816's bank byte the highest, which C++14 leaves unspecified for
// unrelated objects ([expr.rel] p4).  The W65C816 keeps 24 bits of an
// address, so (int*)0x80000000 is null there and less than (int*)0x10.
// Pointer arithmetic carries into the bank: a long* at 0xFFFC plus 1 is
// 0x10000.  Two pointers to the same virtual function are equal, and to
// two virtual functions unequal, which [expr.eq] p3 leaves unspecified.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPPointerComparisons(void)
{
	const char*	szSource =
		"struct B { virtual int F() { return 1; } virtual int G() { return 2; } };\n"
		"int main()\n"
		"{\n"
		"	volatile unsigned long lo = 0x10, bank = 0x10000ul, top = 0xFF0000ul, high = 0x80000000ul, edge = 0xFFFCul;\n"
		"	int r = 0;\n"
		"	r |= ((int*)lo < (int*)bank && (int*)bank < (int*)top && (int*)top > (int*)lo) << 0;\n"
		"	r |= ((int*)lo < (int*)high) << 1;\n"
		"	r |= ((unsigned long)((long*)edge + 1) == 0x10000ul) << 2;\n"
		"	int (B::*f1)() = &B::F;\n"
		"	int (B::*f2)() = &B::F;\n"
		"	int (B::*g)() = &B::G;\n"
		"	r |= (f1 == f2) << 3;\n"
		"	r |= (f1 != g) << 4;\n"
		"	return r;\n"
		"}\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31 - 2, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// The negative of the least value of a signed type, which C++14 leaves
// undefined ([expr] p4), is the value itself: an int -32768 on the
// W65C816 (on the 65C64 its 32 bit int holds 32768), a long and a long
// long on both.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNegateLeast(void)
{
	const char*	szSource =
		"int main()\n"
		"{\n"
		"	volatile int i = -32767 - 1;\n"
		"	volatile long l = -2147483647L - 1;\n"
		"	volatile long long ll = -9223372036854775807LL - 1;\n"
		"	volatile int i32 = (int)(-2147483647L - 1);\n"
		"	int r = 0;\n"
		"	r |= (-i == i) << 0;\n"
		"	r |= (-l == l) << 1;\n"
		"	r |= (-ll == ll) << 2;\n"
		"	r |= (-i32 == i32) << 3;\n"
		"	r |= (-i == 32768L) << 4;\n"
		"	return r;\n"
		"}\n";

	AssertInt(2 + 4 + 8 + 16, TestCPP65Main(szSource));
	AssertInt(1 + 2 + 4 + 8, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// How pointers and integers map to each other, which C++14 leaves to the
// implementation ([expr.reinterpret.cast] p4, p5).  A narrower integer is
// extended as its type is, by its sign or by zeros, and a long long cut
// to its low bytes.  The 65C64 keeps all 32 bits; the W65C816 keeps an
// address's 24: an integer converted to a pointer has its top byte zeroed,
// (int*)-1 is 0x00FFFFFF there, but a pointer whose bytes were written as
// 0xFFFFFFFF (through a union) converts to 0xFFFFFFFF.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPPointerIntegerMapping(void)
{
	const char*	szToPointer =
		"int main()\n"
		"{\n"
		"	volatile int m = -1; volatile unsigned short us = 0xFFFF; volatile signed char sc = -2; volatile unsigned char uc = 0xFE;\n"
		"	volatile long long ll = 0x123456789ABCDEF0LL; volatile long l = -1; volatile short s = -1;\n"
		"	int* a = (int*)m; int* b = (int*)us; int* c = (int*)sc; int* d = (int*)uc; int* e = (int*)ll; int* f = (int*)l; int* g = (int*)s;\n"
		"	int r = 0;\n"
		"	r |= ((unsigned long)a == 0xFFFFFFFFul) << 0;\n"
		"	r |= ((unsigned long)a == 0xFFFFFFul) << 1;\n"
		"	r |= ((unsigned long)b == 0xFFFFul) << 2;\n"
		"	r |= ((unsigned long)c == 0xFFFFFFFEul) << 3;\n"
		"	r |= ((unsigned long)c == 0xFFFFFEul) << 4;\n"
		"	r |= ((unsigned long)d == 0xFEul) << 5;\n"
		"	r |= ((unsigned long)e == 0x9ABCDEF0ul) << 6;\n"
		"	r |= ((unsigned long)e == 0xBCDEF0ul) << 7;\n"
		"	r |= ((unsigned long long)a == 0xFFFFFFFFull) << 8;\n"
		"	r |= ((unsigned long long)a == 0xFFFFFFull) << 9;\n"
		"	r |= ((unsigned long)f == 0xFFFFFFFFul) << 10;\n"
		"	r |= ((unsigned long)g == 0xFFFFFFFFul) << 11;\n"
		"	r |= ((unsigned long)g == 0xFFFFFFul) << 12;\n"
		"	r |= ((long long)a > 0) << 13;\n"
		"	return r;\n"
		"}\n";
	const char*	szBothWays =
		"int main()\n"
		"{\n"
		"	union { unsigned long u; int* p; } x;\n"
		"	x.u = 0xFFFFFFFFul;\n"
		"	int* volatile p = x.p;\n"
		"	unsigned long v = (unsigned long)p;\n"
		"	volatile unsigned long hi = 0x81234567ul;\n"
		"	int* q = (int*)hi;\n"
		"	union { unsigned long u; int* p; } y;\n"
		"	y.p = q;\n"
		"	return (v == 0xFFFFFFFFul) + (v == 0xFFFFFFul) * 2 + (y.u == 0x81234567ul) * 4 + (y.u == 0x234567ul) * 8;\n"
		"}\n";

	AssertInt(1 + 4 + 8 + 32 + 64 + 256 + 1024 + 2048 + 8192, TestCPP65Main(szToPointer));
	AssertInt(2 + 4 + 16 + 32 + 128 + 512 + 4096 + 8192, TestCPP816Run(szToPointer, false));
	AssertInt(1 + 4, TestCPP65Main(szBothWays));
	AssertInt(1 + 8, TestCPP816Run(szBothWays, false));
}


//////////////////////////////////////////////////////////////////////////
//
// What C++14 leaves open about new and delete ([expr.new] p18,
// [expr.delete] p7) and what it leaves undefined (delete of a void*): the
// allocation function is called before the initialiser's arguments are
// worked out, delete of a null pointer calls no deallocation function, and
// delete of a void* gives the pointer to operator delete, the sized one
// with 0 when the program declares it.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNewOrderAndDelete(void)
{
	const char*	szSized =
		"typedef decltype(sizeof(0)) size_t;\n"
		"int gi = 0;\n"
		"long gl = -1;\n"
		"char gac[64];\n"
		"void* operator new(size_t n) { gi = gi * 10 + 1; return gac; }\n"
		"void operator delete(void* p) noexcept { gi = gi * 10 + 5; }\n"
		"void operator delete(void* p, size_t n) noexcept { gi = gi * 10 + 6; gl = (long)n; }\n"
		"struct Arg { Arg() { gi = gi * 10 + 2; } };\n"
		"struct C { C(Arg) { gi = gi * 10 + 3; } };\n"
		"int Two() { gi = gi * 10 + 2; return 7; }\n"
		"int main()\n"
		"{\n"
		"	new C(Arg());\n"
		"	int a = gi;\n"
		"	gi = 0;\n"
		"	new int(Two());\n"
		"	int b = gi;\n"
		"	gi = 0;\n"
		"	C* n = 0;\n"
		"	delete n;\n"
		"	int* m = 0;\n"
		"	delete m;\n"
		"	int c = gi;\n"
		"	gi = 0;\n"
		"	void* v = gac;\n"
		"	delete v;\n"
		"	return (a == 123) + (b == 12) * 2 + (c == 0) * 4 + (gi == 5) * 8 + (gi == 6) * 16 + (int)gl * 100;\n"
		"}\n";
	const char*	szUnsized =
		"int gi = 0;\n"
		"char gac[64];\n"
		"void operator delete(void* p) noexcept { gi = gi * 10 + (p == gac ? 5 : 7); }\n"
		"int main()\n"
		"{\n"
		"	void* v = gac;\n"
		"	delete v;\n"
		"	return gi;\n"
		"}\n";

	AssertInt(1 + 2 + 4 + 16, TestCPP65Main(szSized));
	AssertInt(1 + 2 + 4 + 16, TestCPP816Run(szSized, false));
	AssertInt(5, TestCPP65Main(szUnsized));
	AssertInt(5, TestCPP816Run(szUnsized, false));
}


//////////////////////////////////////////////////////////////////////////
//
// static_cast of a value an enumeration's enumerators don't cover, which
// [expr.static.cast] p10 leaves unspecified, converts it to the underlying
// type: 70000 stays 70000 on the 65C64 and is 4464 on the W65C816, where
// the enumeration's type is a 16 bit int.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPEnumOutOfRange(void)
{
	const char*	szSource =
		"enum E { A, B };\n"
		"int main() { volatile long l = 70000L; E e = static_cast<E>(l); long back = e; return (back == 70000L) + (back == 4464) * 2 + (sizeof(E) == sizeof(int)) * 4; }\n";

	AssertInt(1 + 4, TestCPP65Main(szSource));
	AssertInt(2 + 4, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A constant's value and type are the processor's: sizeof(int), 0u - 1,
// 65535u + 1 and 1 << 15 differ, and 32767 + 1, 0x7FFF * 2 and 3 << 30
// overflow a 16 bit int, so the W65C816 refuses them as constants.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPConstantsOnEachProcessor(void)
{
	const char*	sz65C64 =
		"constexpr long a = sizeof(int);\n"
		"constexpr unsigned long b = 0u - 1;\n"
		"constexpr unsigned long c = 65535u + 1;\n"
		"constexpr long d = 32767 + 1;\n"
		"constexpr long e = 1 << 15;\n"
		"constexpr long f = 0x7FFF * 2;\n"
		"constexpr long s = 3 << 30;\n"
		"constexpr bool g = -1 < 1u;\n"
		"constexpr int h = (unsigned char)255 + 1;\n"
		"int main()\n"
		"{\n"
		"	return (a == 4) + (b == 4294967295u) * 2 + (c == 65536) * 4 + (d == 32768) * 8 + (e == 32768) * 16 + (f == 65534) * 32 + (s == -1073741824) * 64 + (!g) * 128 + (h == 256) * 256;\n"
		"}\n";
	const char*	szW65C816 =
		"constexpr long a = sizeof(int);\n"
		"constexpr unsigned long b = 0u - 1;\n"
		"constexpr unsigned long c = 65535u + 1;\n"
		"constexpr long e = 1 << 15;\n"
		"constexpr bool g = -1 < 1u;\n"
		"constexpr int h = (unsigned char)255 + 1;\n"
		"int main()\n"
		"{\n"
		"	return (a == 2) + (b == 65535u) * 2 + (c == 0) * 4 + (e == -32768) * 8 + (!g) * 16 + (h == 256) * 32;\n"
		"}\n";

	AssertInt(511, TestCPP65Main(sz65C64));
	AssertInt(63, TestCPP816Run(szW65C816, false));

	AssertOperatorsAndClassesRefused("Its signed arithmetic overflows [v]", "constexpr long v = 32767 + 1; int main() { return v != 0; }\n", TestCPPTargetW65C816());
	AssertOperatorsAndClassesRefused("Its signed arithmetic overflows [v]", "constexpr long v = 0x7FFF * 2; int main() { return v != 0; }\n", TestCPPTargetW65C816());
	AssertOperatorsAndClassesRefused("It shifts by the width of the number or more [v]", "constexpr long v = 3 << 30; int main() { return v != 0; }\n", TestCPPTargetW65C816());
}


//////////////////////////////////////////////////////////////////////////
//
// The limits on working a constant out, which [expr.const] p2.4 and
// [implimits] leave to the implementation: a recursion 512 calls deep is
// worked out and 513 isn't, on both processors.  The interpreter runs as
// many instructions and jumps as 64 times the full-expressions it
// allows, whether or not any of them ends a full-expression: allowed one
// full-expression, 63 instructions and the return are run, and 64 aren't.
//
//////////////////////////////////////////////////////////////////////////
static int64 OperatorsAndClassesInterpreterAdds(size uiAdds, size uiSteps, CChars* pszError)
{
	CIRModule		cModule;
	CCPPErrors		cErrors;
	CIRParser		cParser;
	CIRVerifier		cVerifier;
	CIRInterpreter	cInterpreter;
	CIRFunction*	pcFunction;
	CChars			szText;
	SIRValue		sArgument;
	SIRValue		sResult;
	int64			lliResult;
	int				iSymbol;
	size			i;
	bool			bResult;

	//@Test(n) is n + 1 + 1 ..., uiAdds adds in one block and a return.
	szText.Init("space default 4\n\nfunction i32 @Test(i32 %a0)\n{\nb0:\n");
	for (i = 1; i <= uiAdds; i++)
	{
		szText.Append("\t%a");
		szText.Append((int32)i);
		szText.Append(" = add i32 %a");
		szText.Append((int32)(i - 1));
		szText.Append(", 1\n");
	}
	szText.Append("\tret i32 %a");
	szText.Append((int32)uiAdds);
	szText.Append("\n}\n");

	cModule.Init();
	cErrors.Init();
	cParser.Init(&cModule, &cErrors);
	bResult = cParser.Parse(szText.Text());
	cParser.Kill();
	if (bResult)
	{
		cVerifier.Init(&cModule, &cErrors);
		bResult = cVerifier.Verify();
		cVerifier.Kill();
	}
	AssertString("", cErrors.Text());
	cErrors.Kill();
	szText.Kill();

	lliResult = -1;
	iSymbol = cModule.FindSymbol("Test");
	pcFunction = (bResult && (iSymbol >= 0)) ? cModule.FindFunction((uint32)iSymbol) : NULL;
	AssertNotNull(pcFunction);
	if (pcFunction)
	{
		sArgument.Set((uint64)5);
		cInterpreter.Init();
		cInterpreter.SetLimits(uiSteps, IR_INTERPRETER_DEPTH);
		if (cInterpreter.Call(&cModule, pcFunction, &sArgument, 1, &sResult))
		{
			lliResult = (int64)(sResult.ulliBits & 0xFFFFFFFF);
		}
		else
		{
			pszError->Append(cInterpreter.GetError());
		}
		cInterpreter.Kill();
	}
	cModule.Kill();
	return lliResult;
}


void TestCPPConstantLimits(void)
{
	const char*	szDeep =
		"constexpr int D(int n) { return n == 0 ? 0 : 1 + D(n - 1); }\n"
		"enum { E = D(511) };\n"
		"int main() { return E == 511; }\n";
	const char*	szTooDeep =
		"constexpr int D(int n) { return n == 0 ? 0 : 1 + D(n - 1); }\n"
		"enum { E = D(512) };\n"
		"int main() { return E == 512; }\n";
	CChars		szError;

	AssertInt(1, TestCPP65Main(szDeep));
	AssertInt(1, TestCPP816Run(szDeep, false));
	AssertOperatorsAndClassesRefused("Its calls go too deep to be worked out, in D(int), called from itself 511 times", szTooDeep, TestCPPTarget65C64());
	AssertOperatorsAndClassesRefused("Its calls go too deep to be worked out, in D(int), called from itself 511 times", szTooDeep, TestCPPTargetW65C816());

	szError.Init();
	AssertLong(5 + 63, OperatorsAndClassesInterpreterAdds(63, 1, &szError));
	AssertString("", szError.Text());
	AssertLong(-1, OperatorsAndClassesInterpreterAdds(64, 1, &szError));
	AssertString("It takes too long to work out", szError.Text());
	szError.Clear();
	AssertLong(5 + 127, OperatorsAndClassesInterpreterAdds(127, 2, &szError));
	AssertString("", szError.Text());
	AssertLong(-1, OperatorsAndClassesInterpreterAdds(128, 2, &szError));
	AssertString("It takes too long to work out", szError.Text());
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A throw reached while a constant is worked out makes it no constant
// ([expr.const] p2.20), in a program built with exceptions; a throw not
// reached leaves it one.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPConstantThrowRefused(void)
{
	const char*	szReached =
		"constexpr int Check(int x) { return x > 0 ? x : throw 0; }\n"
		"enum { E = Check(-1) };\n"
		"int main() { return E; }\n";
	const char*	szNotReached =
		"constexpr int Check(int x) { return x > 0 ? x : throw 0; }\n"
		"enum { E = Check(4) };\n"
		"int main() { return E; }\n";
	CChars		szErrors;

	AssertOperatorsAndClassesRefused("It calls what isn't a function whose value can be worked out [___AllocateException], in Check(int)", szReached, TestCPPTarget65C64(), true);
	AssertOperatorsAndClassesRefused("It calls what isn't a function whose value can be worked out [___AllocateException], in Check(int)", szReached, TestCPPTargetW65C816(), true);

	szErrors.Init();
	AssertTrue(OperatorsAndClassesCompiles(szNotReached, TestCPPTarget65C64(), true, &szErrors));
	AssertTrue(OperatorsAndClassesCompiles(szNotReached, TestCPPTargetW65C816(), true, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A static data member odr-used and never defined, which needs no
// diagnostic ([class.static.data] p3, p4), compiles and fails only at
// link, its label missing: a plain one read, and a constant given its
// value in the class bound to a reference.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPStaticMemberNotDefined(void)
{
	const char*	szSource =
		"struct S { static int n; static const int k = 3; };\n"
		"int Read(const int& r) { return r; }\n"
		"int main() { return S::n + Read(S::k); }\n";
	CChars		szErrors;
	CChars		szMissing;

	szErrors.Init();
	AssertTrue(OperatorsAndClassesCompiles(szSource, TestCPPTarget65C64(), false, &szErrors));
	AssertTrue(OperatorsAndClassesCompiles(szSource, TestCPPTargetW65C816(), false, &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	szMissing.Init();
	OperatorsAndClassesLink(szSource, TestCPPTarget65C64(), &szErrors, &szMissing);
	AssertString("", szErrors.Text());
	AssertString("_S__k _S__n", szMissing.Text());
	szMissing.Kill();
	szErrors.Kill();

	szErrors.Init();
	szMissing.Init();
	OperatorsAndClassesLink(szSource, TestCPPTargetW65C816(), &szErrors, &szMissing);
	AssertString("", szErrors.Text());
	AssertString("_S__k _S__n", szMissing.Text());
	szMissing.Kill();
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Non-static data members of different access, whose order C++14 leaves
// open ([class.mem] p13), are placed in the order they are declared on
// both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPMemberOrderAcrossAccess(void)
{
	const char*	szSource =
		"class S\n"
		"{\n"
		"public:\n"
		"	char a;\n"
		"private:\n"
		"	char b;\n"
		"public:\n"
		"	char c;\n"
		"protected:\n"
		"	char d;\n"
		"private:\n"
		"	long e;\n"
		"public:\n"
		"	int Offsets() const { return (int)(&b - &a) * 1000 + (int)(&c - &a) * 100 + (int)(&d - &a) * 10 + ((char*)&e > &d); }\n"
		"};\n"
		"int main() { S s; return s.Offsets(); }\n";

	AssertInt(1231, TestCPP65Main(szSource));
	AssertInt(1231, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// An anonymous struct in a class, an extension: C++14 refuses it, as a
// member declaration that declares no member ([class.mem] p1), and g++ and
// the Microsoft compiler take it.  Its members are the class's, laid out
// in their place.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPAnonymousStruct(void)
{
	const char*	szSource =
		"struct S { int x; struct { int y; int z; }; };\n"
		"int main() { S s; s.x = 1; s.y = 2; s.z = 4; return s.x + s.y + s.z + (sizeof(S) == 3 * sizeof(int)) * 8 + ((char*)&s.z - (char*)&s == 2 * sizeof(int)) * 16; }\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// C++14 puts the built-in operators beside the operator functions as
// candidates; the compiler looks at them only when no operator function
// fits, so it calls the operator function, and warns where C++14 would find
// the two ambiguous (as g++ does) or choose the built-in operator.  s + 1
// with operator+(S, double) and S converting to int: the function's first
// operand is better, the built-in operator's second.  [over.match.oper] 3
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOperatorBuiltinAmbiguity(void)
{
	const char*		szSource =
		"struct S { int v; operator int() const { return v; } };\n"
		"int operator+(S s, double d) { return 100; }\n"
		"struct T { int v; operator int() const { return v; } int operator-(double d) const { return 200; } };\n"
		"struct V { int v; operator int() const { return v; } };\n"
		"struct W { int v; W(V a) : v(a.v) { } };\n"
		"int operator*(W w, double d) { return 300; }\n"
		"int main()\n"
		"{\n"
		"	S s = { 1 };\n"
		"	T t = { 2 };\n"
		"	V v = { 3 };\n"
		"	return (s + 1 == 100) + (t - 1 == 200) * 2 + (s + 1.0 == 100) * 4 + (v * 2 == 300) * 8;\n"
		"}\n";
	const char*		szAmbiguous = "C++14 finds the operator ambiguous between the operator function and the built-in operator";
	const char*		szBuiltin = "C++14 chooses the built-in operator over the operator function here";
	CCPP65Builder	cBuilder;
	const char*		szWarnings;
	const char*		szAt;
	int				iAmbiguous;

	cBuilder.Init();
	cBuilder.SetTarget(TestCPPTarget65C64());
	TestCPP65AddIncludeDirectories(&cBuilder);
	AssertTrue(cBuilder.AddSource("Builtin.cpp", szSource));
	AssertString("", cBuilder.GetErrors());
	szWarnings = cBuilder.GetWarnings();
	iAmbiguous = 0;
	for (szAt = strstr(szWarnings, szAmbiguous); szAt; szAt = strstr(szAt + 1, szAmbiguous))
	{
		iAmbiguous++;
	}
	AssertInt(2, iAmbiguous);
	AssertTrue(strstr(szWarnings, "Builtin.cpp (12, ") != NULL);
	AssertTrue(strstr(szWarnings, szBuiltin) != NULL);
	cBuilder.Kill();

	AssertInt(15, TestCPP65Main(szSource));
	AssertInt(15, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// Built without exceptions, a new expression tests what the allocation
// function gave, whatever its exception specification: null makes nothing
// and is the result, for one object and for an array, of a class (its
// constructor not run) or with an initialiser.  Built with exceptions, the
// same program's operator new would throw, so this isn't a clause case.
// [expr.new] p15
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNewNullWithoutExceptions(void)
{
	const char*	szSource =
		"typedef decltype(sizeof(0)) size_t;\n"
		"int giMade;\n"
		"void* operator new(size_t n) { return nullptr; }\n"
		"void* operator new[](size_t n) { return nullptr; }\n"
		"struct C { int v; C() : v(5) { giMade++; } ~C() { } };\n"
		"int main()\n"
		"{\n"
		"	C* p = new C;\n"
		"	C* q = new C[3];\n"
		"	int* r = new int(4);\n"
		"	return (p == 0) + (q == 0) * 2 + (r == 0) * 4 + (giMade == 0) * 8;\n"
		"}\n";

	AssertInt(15, TestCPP65Main(szSource));
	AssertInt(15, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// An anonymous union directly in an unnamed namespace needn't be static:
// C++14 asks it of one in a named namespace or the global one only
// ([class.union] p6).  g++ refuses it, so this isn't a clause case.  One in
// a named namespace inside an unnamed one is still refused without it.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPAnonymousUnionUnnamedNamespace(void)
{
	const char*	szSource =
		"namespace { union { int gi; char gc; }; }\n"
		"namespace { namespace N { static union { int a; char b; }; } }\n"
		"int main() { gi = 3; N::a = 4; return gi + N::a * 10 + (sizeof(gc) == 1) * 100; }\n";
	const char*	szNamed =
		"namespace { namespace N { union { int a; char b; }; } }\n"
		"int main() { N::a = 4; return N::a; }\n";

	AssertInt(143, TestCPP65Main(szSource));
	AssertInt(143, TestCPP816Run(szSource, false));
	AssertOperatorsAndClassesRefused("An anonymous union at namespace scope is static", szNamed, TestCPPTarget65C64());
	AssertOperatorsAndClassesRefused("An anonymous union at namespace scope is static", szNamed, TestCPPTargetW65C816());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOperatorsAndClasses(void)
{
	BeginTests();

	TestCPPFallingOffTheEnd();
	TestCPPDivisionByZero();
	TestCPPShiftsTooFar();
	TestCPPPointerComparisons();
	TestCPPNegateLeast();
	TestCPPPointerIntegerMapping();
	TestCPPNewOrderAndDelete();
	TestCPPEnumOutOfRange();
	TestCPPConstantsOnEachProcessor();
	TestCPPConstantLimits();
	TestCPPConstantThrowRefused();
	TestCPPStaticMemberNotDefined();
	TestCPPMemberOrderAcrossAccess();
	TestCPPAnonymousStruct();
	TestCPPAnonymousUnionUnnamedNamespace();
	TestCPPNewNullWithoutExceptions();
	TestCPPOperatorBuiltinAmbiguity();

	TestStatistics();
}
