#include <string.h>
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPP65Builder.h"
#include "CppCompilerLib/CPPTarget.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"


//Class layout, objects, labels and the assembly a unit writes, as the compiler's reference states them
//(data.md, objects.md, names.md, output.md): rules no other test showed.


int32 TestCPP816Run(const char* szSource, bool bLockstep);  //TestCPPW65C816.cpp
int32 TestCPP816RunListed(const char* szSource, const char** aszUnits, CChars* pszListing, uint32* puiResults, size uiResults, bool bReturns);  //TestCPPW65C816.cpp


//////////////////////////////////////////////////////////////////////////
//
// szSource compiled for eTarget as one unit, not linked, with exceptions
// if bExceptions: the assembly a build's listing has, without its comment
// lines.  Returns whether it compiled; pszErrors gets the errors.
//
//////////////////////////////////////////////////////////////////////////
static bool ObjectsAndNamesGenerate(CChars* pszAssembly, CChars* pszErrors, const char* szSource, ECPPTarget eTarget, bool bExceptions)
{
	CCPP65Builder	cBuilder;
	bool			bResult;

	cBuilder.Init();
	TestCPP65AddIncludeDirectories(&cBuilder);
	cBuilder.GetBuild()->SetTarget(eTarget);
	cBuilder.GetBuild()->GetOptions()->mbExceptions = bExceptions;
	bResult = cBuilder.GetBuild()->Generate("Test.cpp", szSource, false, pszAssembly, pszErrors);
	cBuilder.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szText if pszAssembly holds it, else what says it doesn't, so that a
// failed assert names the text.
//
//////////////////////////////////////////////////////////////////////////
static const char* ObjectsAndNamesFound(CChars* pszAssembly, const char* szText)
{
	return pszAssembly->Contains(szText) ? szText : "(not in the assembly)";
}


//////////////////////////////////////////////////////////////////////////
//
// szSource's assembly on each processor holds each text of aszBoth, the
// 65C64's each of asz65C64 and the W65C816's each of aszW65C816, and
// neither holds any of aszNeither.  A NULL list is an empty one.
//
//////////////////////////////////////////////////////////////////////////
static void ObjectsAndNamesAssemblyHas(const char* szSource, bool bExceptions, const char** aszBoth, const char** asz65C64, const char** aszW65C816, const char** aszNeither)
{
	static ECPPTarget	aeTargets[] = { CPPT_65C64, CPPT_W65C816 };
	CChars				szAssembly;
	CChars				szErrors;
	const char**		aszOwn;
	size				uiTarget;
	size				i;

	for (uiTarget = 0; uiTarget < 2; uiTarget++)
	{
		szAssembly.Init();
		szErrors.Init();
		AssertTrue(ObjectsAndNamesGenerate(&szAssembly, &szErrors, szSource, aeTargets[uiTarget], bExceptions));
		AssertString("", szErrors.Text());
		aszOwn = (aeTargets[uiTarget] == CPPT_65C64) ? asz65C64 : aszW65C816;
		for (i = 0; aszBoth && aszBoth[i]; i++)
		{
			AssertString(aszBoth[i], ObjectsAndNamesFound(&szAssembly, aszBoth[i]));
		}
		for (i = 0; aszOwn && aszOwn[i]; i++)
		{
			AssertString(aszOwn[i], ObjectsAndNamesFound(&szAssembly, aszOwn[i]));
		}
		for (i = 0; aszNeither && aszNeither[i]; i++)
		{
			AssertString("", szAssembly.Contains(aszNeither[i]) ? aszNeither[i] : "");
		}
		szErrors.Kill();
		szAssembly.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first line of szAssembly with a directive that isn't one of those
// the compiler is said to write (Docs/compiler/reference/output.md, with
// no debug records), appended to pszDest; nothing if there is none.
//
//////////////////////////////////////////////////////////////////////////
static void ObjectsAndNamesUnknownDirective(CChars* pszDest, const char* szAssembly)
{
	static const char*	aszDirectives[] = { "section", "global", "weak", "align", "byte", "word", "long", "quad", "space", "width", "relax", NULL };
	const char*			szLine;
	const char*			szEnd;
	size				uiLength;
	size				i;
	bool				bKnown;

	for (szLine = szAssembly; *szLine; szLine = (*szEnd) ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szLine, '\n');
		if (!szEnd)
		{
			szEnd = szLine + strlen(szLine);
		}
		if (strncmp(szLine, "\t\t.", 3) == 0)
		{
			bKnown = false;
			for (i = 0; aszDirectives[i]; i++)
			{
				uiLength = strlen(aszDirectives[i]);
				if ((strncmp(&szLine[3], aszDirectives[i], uiLength) == 0) && ((szLine[3 + uiLength] == ' ') || (&szLine[3 + uiLength] == szEnd)))
				{
					bKnown = true;
				}
			}
			if (!bKnown)
			{
				pszDest->AppendSubString(szLine, szEnd);
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both processors are little endian: a long's bytes from its lowest, and
// a long long or a double is two 32 bit words, the low word first, so 1.0's
// bytes are 00 00 00 00 00 00 F0 3F as on a PC.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataByteOrder(void)
{
	static const char*	szSource =
		"int main()\n"
		"{\n"
		"\tlong long v = 0x0102030405060708LL;\n"
		"\tdouble d = 1.0;\n"
		"\tunsigned char* p = (unsigned char*)&v;\n"
		"\tunsigned char* q = (unsigned char*)&d;\n"
		"\tint r = 0;\n"
		"\tif (p[0] == 8 && p[1] == 7 && p[3] == 5) r += 1;\n"
		"\tif (p[4] == 4 && p[7] == 1) r += 2;\n"
		"\tif (q[7] == 0x3F && q[6] == 0xF0 && q[0] == 0 && q[5] == 0) r += 4;\n"
		"\tlong l = 0x11223344L;\n"
		"\tunsigned char* s = (unsigned char*)&l;\n"
		"\tif (s[0] == 0x44 && s[3] == 0x11) r += 8;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(15, TestCPP65Main(szSource));
	AssertInt(15, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A bool is one byte holding 0 or 1: converting 5, 0x100 (whose low byte is 0) or a pointer to
// bool stores 1, and 0 stores 0.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataBoolBytes(void)
{
	static const char*	szSource =
		"int main()\n"
		"{\n"
		"\tvolatile int five = 5;\n"
		"\tvolatile long big = 0x100;\n"
		"\tint x;\n"
		"\tbool a = five;\n"
		"\tbool b = big;\n"
		"\tbool c = &x;\n"
		"\tbool d = five - 5;\n"
		"\tint r = 0;\n"
		"\tif (*(unsigned char*)&a == 1) r += 1;\n"
		"\tif (*(unsigned char*)&b == 1) r += 2;\n"
		"\tif (*(unsigned char*)&c == 1) r += 4;\n"
		"\tif (*(unsigned char*)&d == 0) r += 8;\n"
		"\tif (sizeof(bool) == 1) r += 16;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A null pointer, to an object or to a function, is four zero bytes, and
// zeroed memory read as a pointer is a null one.  A pointer's fourth byte is
// zero (the W65C816's addresses are 24 bits).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataNullPointerBits(void)
{
	static const char*	szSource =
		"struct S { int m; int F() { return 1; } };\n"
		"union UP { int* p; void (*f)(); unsigned char b[4]; long l; };\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tint* p = 0;\n"
		"\tvoid (*f)() = nullptr;\n"
		"\tunsigned char* pb = (unsigned char*)&p;\n"
		"\tunsigned char* fb = (unsigned char*)&f;\n"
		"\tif (pb[0] == 0 && pb[1] == 0 && pb[2] == 0 && pb[3] == 0) r += 1;\n"
		"\tif (fb[0] == 0 && fb[1] == 0 && fb[2] == 0 && fb[3] == 0) r += 2;\n"
		"\tUP u;\n"
		"\tu.l = 0;\n"
		"\tif (u.p == nullptr && u.f == nullptr) r += 4;\n"
		"\tchar c;\n"
		"\tchar* q = &c;\n"
		"\tif (((unsigned char*)&q)[3] == 0) r += 8;\n"
		"\tif (sizeof(p) == 4 && sizeof(f) == 4) r += 16;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// The NaN 0.0f / 0.0f makes is 0xFFC00000, the one SSE makes, whether it is
// worked out at run time by the soft float or folded as a constant.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataNaNBits(void)
{
	static const char*	aszFloats[] = { "Libc65/softfloat.cpp", "Libc65/softfloatW65C816.asm", NULL };
	static const char*	szSource =
		"int main()\n"
		"{\n"
		"\tvolatile float z = 0.0f;\n"
		"\tfloat n = z / z;\n"
		"\tfloat k = 0.0f / 0.0f;\n"
		"\tunsigned long bn = *(unsigned long*)&n;\n"
		"\tunsigned long bk = *(unsigned long*)&k;\n"
		"\tint r = 0;\n"
		"\tif (bn == 0xFFC00000UL) r += 1;\n"
		"\tif (bk == 0xFFC00000UL) r += 2;\n"
		"\tif (n != n) r += 4;\n"
		"\treturn r;\n"
		"}\n";
	CChars				szListing;

	AssertInt(7, TestCPP65MainFloat(szSource));
	AssertInt(7, TestCPP816RunListed(szSource, aszFloats, &szListing, NULL, 0, true));
	szListing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer to a data member holds the member's offset plus 1, so the null
// one is 0: &S::l is 5 on the 65C64 and 3 on the W65C816, and 9 and 7 as a
// long U::*, which adds where S is in U.  A pointer to a member function is
// two words, the function's address and then what this is moved by: 0, and
// 4 once converted to a pointer to a member of U, where S is at 4 on both.
// The null one is two zero words.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataMemberPointerBits(void)
{
	static const char*	szSource =
		"struct S { char c; long l; int F() { return 1; } };\n"
		"struct T { long t; };\n"
		"struct U : T, S { };\n"
		"int main()\n"
		"{\n"
		"\tlong S::* pm = &S::l;\n"
		"\tlong U::* pu = pm;\n"
		"\tlong S::* pn = 0;\n"
		"\tint (S::* pf)() = &S::F;\n"
		"\tint (U::* pg)() = pf;\n"
		"\tlong a = *(long*)&pm;\n"
		"\tlong b = *(long*)&pu;\n"
		"\tlong n = *(long*)&pn;\n"
		"\tlong* f = (long*)&pf;\n"
		"\tlong* g = (long*)&pg;\n"
		"\tint (S::* pz)() = 0;\n"
		"\tlong* z = (long*)&pz;\n"
		"\tint r = (int)a * 1000 + (int)b * 100;\n"
		"\tif (n == 0) r += 1;\n"
		"\tif (sizeof(pm) == 4 && sizeof(pf) == 8) r += 2;\n"
		"\tif (f[1] == 0 && g[1] == 4 && f[0] == g[0] && f[0] != 0) r += 4;\n"
		"\tif (z[0] == 0 && z[1] == 0) r += 8;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(5915, TestCPP65Main(szSource));
	AssertInt(3715, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// An enumeration without a fixed type takes the first of int, unsigned
// int, long, unsigned long and long long that holds its values: as int is
// 16 bits on the W65C816, { 0xFFFF } is unsigned int there, { -1, 0x8000 }
// and { 0x10000 } long, and { 0xFFFFFFFF } unsigned long, where on the 65C64
// all but the last are int.  { -1, 0x80000000 } is long long on both.  The
// type is told by the overload a promoted enumerator calls.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataEnumSizes(void)
{
	static const char*	szSource =
		"enum A { A0 };\n"
		"enum B { B0 = 0xFFFF };\n"
		"enum C { C0 = -1, C1 = 0x8000 };\n"
		"int K(int) { return 1; }\n"
		"int K(unsigned int) { return 2; }\n"
		"int K(long) { return 3; }\n"
		"int K(unsigned long) { return 4; }\n"
		"int K(long long) { return 5; }\n"
		"int main()\n"
		"{\n"
		"\treturn K(+A0) * 100 + K(+B0) * 10 + K(+C0);\n"
		"}\n";
	static const char*	szSource2 =
		"enum D { D0 = 0x10000 };\n"
		"enum E { E0 = 0xFFFFFFFF };\n"
		"enum F { F0 = -1, F1 = 0x80000000 };\n"
		"int K(int) { return 1; }\n"
		"int K(unsigned int) { return 2; }\n"
		"int K(long) { return 3; }\n"
		"int K(unsigned long) { return 4; }\n"
		"int K(long long) { return 5; }\n"
		"int main()\n"
		"{\n"
		"\treturn K(+D0) * 100 + K(+E0) * 10 + K(+F0);\n"
		"}\n";
	static const char*	szSource3 =
		"enum A { A0 };\n"
		"enum B { B0 = 0xFFFF };\n"
		"enum C { C0 = -1, C1 = 0x8000 };\n"
		"enum D { D0 = 0x10000 };\n"
		"enum E { E0 = 0xFFFFFFFF };\n"
		"enum F { F0 = -1, F1 = 0x80000000 };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)(sizeof(A) * 1000 + sizeof(B) * 100 + sizeof(C) * 10 + sizeof(D)) + (sizeof(E) == 4 && sizeof(F) == 8 ? 10000 : 0);\n"
		"}\n";

	AssertInt(111, TestCPP65Main(szSource));
	AssertInt(123, TestCPP816Run(szSource, false));
	AssertInt(125, TestCPP65Main(szSource2));
	AssertInt(345, TestCPP816Run(szSource2, false));
	AssertInt(14444, TestCPP65Main(szSource3));
	AssertInt(12244, TestCPP816Run(szSource3, false));
}


//////////////////////////////////////////////////////////////////////////
//
// An unnamed bit-field takes its bits as padding, and one of width 0 ends
// the unit without taking space or aligning what follows (and does nothing
// before any other bit-field).  A long long bit-field is in an 8 byte unit,
// placed as a long long member is (at 8 on the 65C64, 2 on the W65C816); a
// bit-field whose bits don't fit, or whose type is another size, starts a
// new unit.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataBitFieldUnits(void)
{
	static const char*	szSource =
		"struct U { unsigned char a : 3; unsigned char : 2; unsigned char b : 3; };\n"
		"struct Z { unsigned char a : 3; unsigned char : 0; unsigned char b : 2; };\n"
		"struct Z2 { char c; int : 0; char d; };\n"
		"struct Z3 { int : 0; char d; };\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tU u;\n"
		"\t*(unsigned char*)&u = 0;\n"
		"\tu.b = 7;\n"
		"\tif (*(unsigned char*)&u == 0xE0) r += 1;\n"
		"\tif (sizeof(U) == 1) r += 2;\n"
		"\tif (sizeof(Z) == 2) r += 4;\n"
		"\tZ z;\n"
		"\t((unsigned char*)&z)[1] = 0;\n"
		"\tz.b = 3;\n"
		"\tif (((unsigned char*)&z)[1] == 3) r += 8;\n"
		"\tif (sizeof(Z2) == 2) r += 16;\n"
		"\tif (sizeof(Z3) == 1) r += 32;\n"
		"\treturn r;\n"
		"}\n";
	static const char*	szSource2 =
		"struct L { long long x : 40; char c; };\n"
		"struct L2 { long long a : 40; long long b : 30; };\n"
		"struct L3 { long long a : 40; long long b : 24; };\n"
		"struct L4 { long a : 3; long long b : 3; };\n"
		"struct L5 { char c; long long x : 3; };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)(sizeof(L) * 1000 + sizeof(L2) * 100 + sizeof(L3) * 10 + sizeof(L4));\n"
		"}\n";
	static const char*	szSource3 =
		"struct L5 { char c; long long x : 3; };\n"
		"struct L6 { long long x : 3; char c; };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)(sizeof(L5) * 100 + sizeof(L6));\n"
		"}\n";

	AssertInt(63, TestCPP65Main(szSource));
	AssertInt(63, TestCPP816Run(szSource, false));
	AssertInt(17696, TestCPP65Main(szSource2));
	AssertInt(11692, TestCPP816Run(szSource2, false));
	AssertInt(1616, TestCPP65Main(szSource3));
	AssertInt(1010, TestCPP816Run(szSource3, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A plain char, short, int, long or long long bit-field is signed, and
// reading one extends its top bit (an int c : 4 holding 9 reads -7).  An
// enumeration's bit-field is unsigned when the enumeration has no negative
// enumerator, so two bits hold 3, and signed when it has one.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataBitFieldSigns(void)
{
	static const char*	szSource =
		"enum E { E0, E1, E2, E3 };\n"
		"enum N { N0 = -1, N1 };\n"
		"struct S { int c : 4; char x : 3; short s : 4; long l : 5; long long q : 6; E e : 2; N n : 2; };\n"
		"int main()\n"
		"{\n"
		"\tS s;\n"
		"\ts.c = 9;\n"
		"\ts.x = 5;\n"
		"\ts.s = 12;\n"
		"\ts.l = 20;\n"
		"\ts.q = 40;\n"
		"\ts.e = E3;\n"
		"\ts.n = N1;\n"
		"\tint r = 0;\n"
		"\tif (s.c == -7) r += 1;\n"
		"\tif (s.x == -3) r += 2;\n"
		"\tif (s.s == -4) r += 4;\n"
		"\tif (s.l == -12) r += 8;\n"
		"\tif (s.q == -24) r += 16;\n"
		"\tif (s.e == E3) r += 32;\n"
		"\tif (s.n == N1 && (int)s.n == 0) r += 64;\n"
		"\ts.n = N0;\n"
		"\tif ((int)s.n == -1) r += 128;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(255, TestCPP65Main(szSource));
	AssertInt(255, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// #pragma pack(push, n) keeps the pack in force and sets n, pack(push)
// keeps it, pack(pop) takes it back, pack(n) sets it and pack() removes it.
// struct { char c; long l; } is 5 bytes packed to 1, 6 packed to 2, and 8
// on the 65C64 or 6 on the W65C816 with no pack.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataPragmaPackStack(void)
{
	static const char*	szSource =
		"#pragma pack(push, 1)\n"
		"struct P1 { char c; long l; };\n"
		"#pragma pack(push, 2)\n"
		"struct P2 { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct P3 { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct P4 { char c; long l; };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)(sizeof(P1) * 1000 + sizeof(P2) * 100 + sizeof(P3) * 10 + sizeof(P4));\n"
		"}\n";
	static const char*	szSource2 =
		"#pragma pack(1)\n"
		"struct P5 { char c; long l; };\n"
		"#pragma pack()\n"
		"struct P6 { char c; long l; };\n"
		"#pragma pack(push)\n"
		"#pragma pack(1)\n"
		"struct P7 { char c; long l; };\n"
		"#pragma pack(pop)\n"
		"struct P8 { char c; long l; };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)(sizeof(P5) * 1000 + sizeof(P6) * 100 + sizeof(P7) * 10 + sizeof(P8));\n"
		"}\n";

	AssertInt(5658, TestCPP65Main(szSource));
	AssertInt(5656, TestCPP816Run(szSource, false));
	AssertInt(5858, TestCPP65Main(szSource2));
	AssertInt(5656, TestCPP816Run(szSource2, false));
}


//////////////////////////////////////////////////////////////////////////
//
// Globals are placed in the order the unit defines them: on the 65C64 one
// of 4 bytes at a multiple of 4 and one of 2 at a multiple of 2, on the
// W65C816 one after another.  Initialised or not.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataGlobalPlaces(void)
{
	static const char*	szSource =
		"char ga = 1;\n"
		"long gb = 2;\n"
		"char gc = 3;\n"
		"short gd = 4;\n"
		"char ge = 5;\n"
		"int main()\n"
		"{\n"
		"\treturn (int)((char*)&gb - &ga) * 100 + (int)((char*)&gd - &gc) * 10 + (int)(&ge - (char*)&gd);\n"
		"}\n";
	static const char*	szSource2 =
		"char ga;\n"
		"long gb;\n"
		"char gc;\n"
		"short gd;\n"
		"char ge;\n"
		"int main()\n"
		"{\n"
		"\treturn (int)((char*)&gb - &ga) * 100 + (int)((char*)&gd - &gc) * 10 + (int)(&ge - (char*)&gd);\n"
		"}\n";

	AssertInt(422, TestCPP65Main(szSource));
	AssertInt(112, TestCPP816Run(szSource, false));
	AssertInt(422, TestCPP65Main(szSource2));
	AssertInt(112, TestCPP816Run(szSource2, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A vtable holds the distance from its part's subobject to each virtual
// base in the words before its header (offset to the top, then the type
// info): read through D's and C's vtable pointers, they are where A is.  The
// diamond's places on both processors: B at 0, C at 8 (6 on the W65C816), d
// at 16 (12), A at 20 (14), and A 8 (6), B 16 (12), D 28 (20) bytes; and
// struct P : virtual A2 { int b; } is 12 (8) bytes, b at 4 and A2 at 8 (6).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPDataVirtualBaseOffsets(void)
{
	static const char*	szSource =
		"struct A { int a; virtual int f() { return 1; } };\n"
		"struct B : virtual A { int b; int f() { return 2; } };\n"
		"struct C : virtual A { int c; virtual int g() { return 3; } };\n"
		"struct D : B, C { int d; };\n"
		"int main()\n"
		"{\n"
		"\tD d;\n"
		"\tlong* vt = *(long**)&d;\n"
		"\tC* pc = &d;\n"
		"\tlong* vc = *(long**)pc;\n"
		"\tA* pa = &d;\n"
		"\tint toA = (int)((char*)pa - (char*)&d);\n"
		"\tint toC = (int)((char*)pc - (char*)&d);\n"
		"\tint r = 0;\n"
		"\tif (vt[-3] == toA) r += 1;\n"
		"\tif (vt[-2] == 0) r += 2;\n"
		"\tif (vc[-3] == toA - toC) r += 4;\n"
		"\tif (vc[-2] == -toC) r += 8;\n"
		"\tlong* va = *(long**)pa;\n"
		"\tif (va[-2] == -toA) r += 16;\n"
		"\treturn r * 100 + toA;\n"
		"}\n";
	static const char*	szSource2 =
		"struct A { int a; virtual int f() { return 1; } };\n"
		"struct B : virtual A { int b; };\n"
		"struct C : virtual A { int c; };\n"
		"struct D : B, C { int d; };\n"
		"int main()\n"
		"{\n"
		"\tD o;\n"
		"\tint b = (int)((char*)static_cast<B*>(&o) - (char*)&o);\n"
		"\tint c = (int)((char*)static_cast<C*>(&o) - (char*)&o);\n"
		"\tint d = (int)((char*)&o.d - (char*)&o);\n"
		"\tint a = (int)((char*)static_cast<A*>(&o) - (char*)&o);\n"
		"\treturn b * 10000 + c * 1000 + d * 100 + a;\n"
		"}\n";
	static const char*	szSource3 =
		"struct A { int a; virtual int f() { return 1; } };\n"
		"struct B : virtual A { int b; };\n"
		"struct C : virtual A { int c; };\n"
		"struct D : B, C { int d; };\n"
		"int main()\n"
		"{\n"
		"\treturn (int)sizeof(A) * 1000 + (int)sizeof(B) * 100 + (int)sizeof(D);\n"
		"}\n";
	static const char*	szSource4 =
		"struct A2 { int x; };\n"
		"struct P : virtual A2 { int b; };\n"
		"int main()\n"
		"{\n"
		"\tP p;\n"
		"\tint pb = (int)((char*)&p.b - (char*)&p);\n"
		"\tint pa = (int)((char*)static_cast<A2*>(&p) - (char*)&p);\n"
		"\treturn (int)sizeof(P) * 100 + pb * 10 + pa;\n"
		"}\n";

	AssertInt(3120, TestCPP65Main(szSource));
	AssertInt(3114, TestCPP816Run(szSource, false));
	AssertInt(9620, TestCPP65Main(szSource2));
	AssertInt(7214, TestCPP816Run(szSource2, false));
	AssertInt(9628, TestCPP65Main(szSource3));
	AssertInt(7220, TestCPP816Run(szSource3, false));
	AssertInt(1248, TestCPP65Main(szSource4));
	AssertInt(846, TestCPP816Run(szSource4, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A vtable's function entries: a virtual destructor takes its slot in the
// order of declaration, and the deleting destructor goes after the class's
// other new virtual functions; a pure virtual function's entry is R_Pure,
// and an override takes it.  The same on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsFunctionEntries(void)
{
	static const char*	szSource =
		"struct A { int a; virtual int F() { return 1; } virtual ~A() {} virtual int G() = 0; };\n"
		"struct B : A { int G() override { return 2; } virtual int H() { return 3; } };\n"
		"int main() { B b; A* p = &b; return p->F() + p->G(); }\n";
	static const char*	aszBoth[] =
	{
		"_A__2:\n"
		"\t\t.long _A__F\n"
		"\t\t.long _A__1\n"
		"\t\t.long R_Pure\n"
		"\t\t.long _A__opDeleting\n",
		"_B__2:\n"
		"\t\t.long _A__F\n"
		"\t\t.long _B__1\n"
		"\t\t.long _B__G\n"
		"\t\t.long _B__opDeleting\n"
		"\t\t.long _B__H\n",
		NULL
	};

	AssertInt(3, TestCPP65Main(szSource));
	AssertInt(3, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The VTT lists the class's vtable and then the construction vtable of each
// base with virtual bases, each the base's vtable with its offsets measured
// from where the base is in the complete class: in _D__5_8_C (_D__5_6_C on
// the W65C816) A is 12 (8) bytes after C, A's part is -12 (-8) from the top,
// and its slot holds _A__f, as C doesn't override f.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsConstructionVtables(void)
{
	static const char*	szSource =
		"struct A { int a; virtual int f() { return 1; } };\n"
		"struct B : virtual A { int b; int f() override { return 2; } };\n"
		"struct C : virtual A { int c; virtual int g() { return 3; } };\n"
		"struct D : B, C { int d; };\n"
		"int main()\n"
		"{\n"
		"\tD d;\n"
		"\tA* pa = &d;\n"
		"\treturn pa->f() + d.g();\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"_D__4:\n"
		"\t\t.long _D__2\n"
		"\t\t.long _D__5_0_B\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\t\t.long 20\n"
		"\t\t.long 0\n"
		"\t\t.long _B__3\n"
		"_D__5_0_B:\n"
		"\t\t.long _B__f\n"
		"\t\t.long -20\n"
		"\t\t.long _B__3\n"
		"\t\t.long _B__f__t20\n",
		"\t\t.long 12\n"
		"\t\t.long 0\n"
		"\t\t.long _C__3\n"
		"_D__5_8_C:\n"
		"\t\t.long _C__g\n"
		"\t\t.long -12\n"
		"\t\t.long _C__3\n"
		"\t\t.long _A__f\n",
		"\t\t.long _D__5_0_B\n"
		"\t\t.long _D__5_8_C\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\t\t.long 14\n"
		"\t\t.long 0\n"
		"\t\t.long _B__3\n"
		"_D__5_0_B:\n"
		"\t\t.long _B__f\n"
		"\t\t.long -14\n"
		"\t\t.long _B__3\n"
		"\t\t.long _B__f__t14\n",
		"\t\t.long 8\n"
		"\t\t.long 0\n"
		"\t\t.long _C__3\n"
		"_D__5_6_C:\n"
		"\t\t.long _C__g\n"
		"\t\t.long -8\n"
		"\t\t.long _C__3\n"
		"\t\t.long _A__f\n",
		"\t\t.long _D__5_0_B\n"
		"\t\t.long _D__5_6_C\n",
		NULL
	};

	AssertInt(5, TestCPP65Main(szSource));
	AssertInt(5, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, asz65C64, aszW65C816, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// An override whose result is a class with its base at a nonzero offset,
// R::Me returning an R* for Base::Me's Base*, is reached from Base's slot
// through a thunk that adds Base's offset to the result (_R__Me__CV8, CV6
// on the W65C816), here through a this-adjusting thunk of it, as Base is
// R's second base; R's own slot returns its own result.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsCovariantThunk(void)
{
	static const char*	szSource =
		"struct Base { int b; virtual Base* Me() { return this; } };\n"
		"struct Other { int o; virtual int G() { return 1; } };\n"
		"struct R : Other, Base { int r; R* Me() override { return this; } };\n"
		"int main()\n"
		"{\n"
		"\tR r;\n"
		"\tBase* pb = &r;\n"
		"\tBase* m = pb->Me();\n"
		"\treturn (m == pb ? 1 : 0) + (r.Me() == &r ? 2 : 0);\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"_R__2:\n"
		"\t\t.long _Other__G\n"
		"\t\t.long _R__Me\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\t\t.long _R__Me\n"
		"\t\t.long -8\n"
		"\t\t.long _R__3\n"
		"\t\t.long _R__Me__CV8__t8\n",
		"_R__Me__CV8__t8:\n"
		"\t\tadd X, -8\n"
		"\t\tjmp _R__Me__CV8\n",
		"\n_R__Me__CV8:\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\t\t.long _R__Me\n"
		"\t\t.long -6\n"
		"\t\t.long _R__3\n"
		"\t\t.long _R__Me__CV6__t6\n",
		"\t\tjml _R__Me__CV6\n",
		"\n_R__Me__CV6:\n",
		NULL
	};

	AssertInt(3, TestCPP65Main(szSource));
	AssertInt(3, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, asz65C64, aszW65C816, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A type info's kind word, read from the program: 1 a fundamental type, 2
// std::nullptr_t, 3 a pointer (bit 8 for a const pointee, bit 9 for a
// volatile one), 4 a pointer to a member, 5 an array, 6 a function, 7 an
// enumeration, 8 a class; a pointer's next word is its pointee's type info.
// A class's entries are its type info, offset and flags for each subobject,
// then a zero word: D at 0 with 65537 (public, the vtable pointer at 0), B
// and C public (1), and the virtual base A 259 (public, virtual, index 0).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsTypeInfoWords(void)
{
	static const char*	szSource =
		"#include <typeinfo>\n"
		"struct A { int a; virtual int f() { return 1; } };\n"
		"struct B : virtual A { int b; int f() override { return 2; } };\n"
		"struct C : virtual A { int c; virtual int g() { return 3; } };\n"
		"struct D : B, C { int d; };\n"
		"enum E { E0 };\n"
		"struct S { int m; };\n"
		"long Kind(const std::type_info& t) { return ((const long*)&t)[1]; }\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tif (Kind(typeid(int)) == 1) r += 1;\n"
		"\tif (Kind(typeid(decltype(nullptr))) == 2) r += 2;\n"
		"\tif (Kind(typeid(int*)) == 3 && Kind(typeid(const int*)) == 0x103 && Kind(typeid(volatile int*)) == 0x203) r += 4;\n"
		"\tif (Kind(typeid(int S::*)) == 4) r += 8;\n"
		"\tif (Kind(typeid(int[3])) == 5) r += 16;\n"
		"\tif (Kind(typeid(int(int))) == 6) r += 32;\n"
		"\tif (Kind(typeid(E)) == 7) r += 64;\n"
		"\tif (Kind(typeid(S)) == 8) r += 128;\n"
		"\tconst long* d = (const long*)&typeid(D);\n"
		"\tD o;\n"
		"\tint bc = (int)((char*)static_cast<C*>(&o) - (char*)&o);\n"
		"\tint ba = (int)((char*)static_cast<A*>(&o) - (char*)&o);\n"
		"\tif (d[2] == (long)&typeid(D) && d[3] == 0 && d[4] == 65537) r += 256;\n"
		"\tif (d[5] == (long)&typeid(B) && d[6] == 0 && d[7] == 1) r += 512;\n"
		"\tif (d[8] == (long)&typeid(C) && d[9] == bc && d[10] == 1) r += 1024;\n"
		"\tif (d[11] == (long)&typeid(A) && d[12] == ba && d[13] == 259) r += 2048;\n"
		"\tif (d[14] == 0) r += 4096;\n"
		"\tconst long* p = (const long*)&typeid(const int*);\n"
		"\tif (p[2] == (long)&typeid(int)) r += 8192;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(16383, TestCPP65Main(szSource));
	AssertInt(16383, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// The names of classes no program can write: a lambda's closure is
// "<lambda>", a class without a name "<unnamed>", one in an unnamed namespace
// "(anonymous namespace)::Hidden", and a local class its own name only.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsTypeInfoNames(void)
{
	static const char*	szSource =
		"#include <typeinfo>\n"
		"typedef struct { int u; } Anon;\n"
		"namespace { struct Hidden { int h; }; }\n"
		"bool Same(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }\n"
		"int F()\n"
		"{\n"
		"\tstruct Local { int l; };\n"
		"\treturn Same(typeid(Local).name(), \"Local\") ? 8 : 0;\n"
		"}\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tauto lam = [](int x) { return x; };\n"
		"\tif (Same(typeid(lam).name(), \"<lambda>\")) r += 1;\n"
		"\tif (Same(typeid(Anon).name(), \"<unnamed>\")) r += 2;\n"
		"\tif (Same(typeid(Hidden).name(), \"(anonymous namespace)::Hidden\")) r += 4;\n"
		"\tr += F();\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(15, TestCPP65Main(szSource));
	AssertInt(15, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// type_info::before compares the type infos' addresses as unsigned numbers,
// and hash_code is the address (as a size_t, so its low 16 bits on the
// W65C816).  Libc65's <typeinfo> doesn't declare hash_code, so the program
// declares std::type_info itself.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsTypeInfoOrder(void)
{
	static const char*	szSource =
		"typedef decltype(sizeof(0)) size_t;\n"
		"namespace std\n"
		"{\n"
		"\tclass type_info\n"
		"\t{\n"
		"\tpublic:\n"
		"\t\tbool operator==(const type_info& cOther) const noexcept;\n"
		"\t\tbool operator!=(const type_info& cOther) const noexcept;\n"
		"\t\tbool before(const type_info& cOther) const noexcept;\n"
		"\t\tsize_t hash_code() const noexcept;\n"
		"\t\tconst char* name(void) const noexcept;\n"
		"\t\ttype_info(const type_info& cOther) = delete;\n"
		"\t\ttype_info& operator=(const type_info& cOther) = delete;\n"
		"\t};\n"
		"}\n"
		"struct P { int p; };\n"
		"struct Q { int q; };\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tunsigned long a = (unsigned long)&typeid(P);\n"
		"\tunsigned long b = (unsigned long)&typeid(Q);\n"
		"\tunsigned long c = (unsigned long)&typeid(int);\n"
		"\tif (typeid(P).before(typeid(Q)) == (a < b)) r += 1;\n"
		"\tif (typeid(Q).before(typeid(P)) == (b < a)) r += 2;\n"
		"\tif (!typeid(P).before(typeid(P))) r += 4;\n"
		"\tif (typeid(int).before(typeid(P)) == (c < a)) r += 8;\n"
		"\tif (typeid(P).hash_code() == (size_t)a) r += 16;\n"
		"\tif (typeid(Q).hash_code() == (size_t)b) r += 32;\n"
		"\tif (typeid(P).hash_code() != typeid(Q).hash_code()) r += 64;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(127, TestCPP65Main(szSource));
	AssertInt(127, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// R_DynamicCast is called by its register entry with the object, the type
// infos of the static type and the target, and a 4 byte place: where the
// static type is in the target (8 on the 65C64, 6 on the W65C816, for CB in
// CC), or -1 for a cast across.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsDynamicCastArguments(void)
{
	static const char*	szSource =
		"struct CA { int ma; virtual int F() { return 1; } };\n"
		"struct CB { int mb; virtual int G() { return 2; } };\n"
		"struct CC : CA, CB { int mc; int F() { return 3; } int G() { return 4; } };\n"
		"CC* Down(CB* p) { return dynamic_cast<CC*>(p); }\n"
		"CB* Across(CA* p) { return dynamic_cast<CB*>(p); }\n"
		"int main()\n"
		"{\n"
		"\tCC c;\n"
		"\tCB* pb = &c;\n"
		"\tCA* pa = &c;\n"
		"\treturn (Down(pb) == &c ? 1 : 0) + (Across(pa) == pb ? 2 : 0);\n"
		"}\n";
	static const char*	asz65C64[] =
	{
		"\t\tpsh 8:32\n"
		"\t\tcpy B, _CB__3\n"
		"\t\tcpy Y, _CC__3\n"
		"\t\tjsr R_DynamicCast.aby\n",
		"\t\tpsh -1:32\n"
		"\t\tcpy B, _CA__3\n"
		"\t\tcpy Y, _CB__3\n"
		"\t\tjsr R_DynamicCast.aby\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\t\tpea 0\n"
		"\t\tpea 6\n"
		"\t\tpea _CC__3 >> 16\n"
		"\t\tpea _CC__3 & 0xFFFF\n"
		"\t\tpea _CB__3 >> 16\n"
		"\t\tpea _CB__3 & 0xFFFF\n",
		"\t\tpea 65535\n"
		"\t\tpea 65535\n"
		"\t\tpea _CB__3 >> 16\n"
		"\t\tpea _CB__3 & 0xFFFF\n"
		"\t\tpea _CA__3 >> 16\n"
		"\t\tpea _CA__3 & 0xFFFF\n",
		"\t\tjsl R_DynamicCast.ax\n",
		NULL
	};

	AssertInt(3, TestCPP65Main(szSource));
	AssertInt(3, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, NULL, asz65C64, aszW65C816, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// With exceptions, a static local whose constructor throws has its guard
// set back to 0, so it is made again the next time; a static local of an
// inline function has its object and guard labelled for the function,
// global and COMDAT, and one of a function only its unit writes local
// labels.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsGuardReset(void)
{
	static const char*	szSource =
		"int n;\n"
		"struct W { int w; W(int a) : w(a) { if (++n < 2) throw n; } };\n"
		"inline int h(int a) { static W w(a); return w.w; }\n"
		"int g(int a) { static W v(a); return v.w; }\n"
		"int UseH(int a) { return h(a); }\n"
		"int main() { int r = 0; for (int i = 0; i < 3; i++) { try { r += h(5) + g(7); } catch (int e) { r += e * 10; } } return r; }\n";
	static const char*	aszBoth[] =
	{
		"\t\t.section bss._h__Fi__S0_w, comdat\n",
		"\t\t.global _h__Fi__S0_w\n",
		"\t\t.section bss._h__Fi__G0_w, comdat\n"
		"\t\t.global _h__Fi__G0_w\n"
		"_h__Fi__G0_w:\n",
		"\t\t.section bss.G0_v\n"
		"G0_v:\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\t\tcpy A, 0\n"
		"\t\tcpyx [_h__Fi__G0_w]:8, A\n",
		"\t\tcpy A, 0\n"
		"\t\tcpyx [G0_v]:8, A\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\t\tlda 0\n"
		"\t\tsta [_h__Fi__G0_w + 0]:24\n",
		"\t\tlda 0\n"
		"\t\tsta [G0_v + 0]:24\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"\t\t.global G0_v\n",
		"\t\t.global S0_v\n",
		NULL
	};

	ObjectsAndNamesAssemblyHas(szSource, true, aszBoth, asz65C64, aszW65C816, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// new T[n] of a class with a destructor asks for n * sizeof(T) + 4 bytes,
// keeps n as a 4 byte word at the start and gives the address after it, on
// both processors; without a destructor (and no sized delete[]) it keeps no
// count.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsArrayCount(void)
{
	static const char*	szSource =
		"typedef decltype(sizeof(0)) size_t;\n"
		"char gacHeap[256];\n"
		"size_t guiAsked;\n"
		"struct D { char c[3]; ~D() {} void* operator new[](size_t n) { guiAsked = n; return gacHeap; } void operator delete[](void*) {} };\n"
		"struct P { char c[3]; void* operator new[](size_t n) { guiAsked = n; return gacHeap; } void operator delete[](void*) {} };\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tD* pd = new D[5];\n"
		"\tif (guiAsked == 5 * 3 + 4) r += 1;\n"
		"\tif ((char*)pd == gacHeap + 4) r += 2;\n"
		"\tunsigned long n = *(unsigned long*)gacHeap;\n"
		"\tif (n == 5) r += 4;\n"
		"\tdelete[] pd;\n"
		"\tP* pp = new P[5];\n"
		"\tif (guiAsked == 5 * 3) r += 8;\n"
		"\tif ((char*)pp == gacHeap) r += 16;\n"
		"\tdelete[] pp;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(31, TestCPP65Main(szSource));
	AssertInt(31, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A closure's fields are the captures written in its brackets in the
// order written, then what a default capture takes in the order the body
// uses it; one captured by reference is a pointer.  [a, l] of a char and a
// long is 8 bytes on both processors, l at 4.  A lambda that captures nothing
// converts to a pointer to its closure's static __invoke.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsClosureFields(void)
{
	static const char*	szSource =
		"int main()\n"
		"{\n"
		"\tchar a = 1;\n"
		"\tlong l = 2;\n"
		"\tchar b = 3;\n"
		"\tauto f = [b, a]() { return a + b; };\n"
		"\tauto g = [a, l]() { return a + (int)l; };\n"
		"\tauto h = [=]() { return b * 10 + a; };\n"
		"\tauto k = [=, &l]() { return a + b + (int)l; };\n"
		"\tunsigned char* pf = (unsigned char*)&f;\n"
		"\tunsigned char* ph = (unsigned char*)&h;\n"
		"\tint r = 0;\n"
		"\tif (sizeof(f) == 2 && pf[0] == 3 && pf[1] == 1) r += 1;\n"
		"\tif (sizeof(g) == 8) r += 2;\n"
		"\tif (sizeof(h) == 2 && ph[0] == 3 && ph[1] == 1) r += 4;\n"
		"\tif (*(long**)&k == &l) r += 8;\n"
		"\tif (f() + g() + h() + k() == 4 + 3 + 31 + 6) r += 16;\n"
		"\tint (*pi)(int) = [](int v) { return v + 1; };\n"
		"\tif (*(long*)((char*)&g + 4) == 2 && pi(4) == 5) r += 32;\n"
		"\treturn r;\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"____invoke:\n",
		NULL
	};

	AssertInt(63, TestCPP65Main(szSource));
	AssertInt(63, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A list in braces fills a std::initializer_list only if it is a pointer to
// the first element then the count or a pointer past the last: one with the
// count first is refused where a list would be made for it, on both
// processors, and taken where none is.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsInitializerListLayout(void)
{
	static const char*	szCountFirst =
		"typedef decltype(sizeof(0)) size_t;\n"
		"namespace std { template<class T> class initializer_list { size_t muiSize; const T* mpFirst; public: size_t size() const { return muiSize; } }; }\n"
		"int main() { std::initializer_list<int> l = { 1, 2, 3 }; return (int)l.size(); }\n";
	static const char*	szUnmade =
		"typedef decltype(sizeof(0)) size_t;\n"
		"namespace std { template<class T> class initializer_list { size_t muiSize; const T* mpFirst; public: size_t size() const { return muiSize; } }; }\n"
		"int main() { std::initializer_list<int>* p = 0; return p ? 1 : 0; }\n";
	static const char*	szEnd =
		"typedef decltype(sizeof(0)) size_t;\n"
		"namespace std { template<class T> class initializer_list { const T* mpFirst; const T* mpEnd; public: size_t size() const { return mpEnd - mpFirst; } }; }\n"
		"int main() { std::initializer_list<int> l = { 1, 2, 3 }; return (int)l.size(); }\n";
	static ECPPTarget	aeTargets[] = { CPPT_65C64, CPPT_W65C816 };
	CChars				szAssembly;
	CChars				szErrors;
	size				uiTarget;

	for (uiTarget = 0; uiTarget < 2; uiTarget++)
	{
		szAssembly.Init();
		szErrors.Init();
		AssertFalse(ObjectsAndNamesGenerate(&szAssembly, &szErrors, szCountFirst, aeTargets[uiTarget], false));
		AssertTrue(szErrors.Contains("std::initializer_list isn't laid out"));
		szErrors.Kill();
		szAssembly.Kill();
	}
	AssertInt(0, TestCPP65Main(szUnmade));
	AssertInt(0, TestCPP816Run(szUnmade, false));
	AssertInt(3, TestCPP65Main(szEnd));
	AssertInt(3, TestCPP816Run(szEnd, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A call through a pointer to a member function adds its second word to the
// object's address and calls its first word: nothing compares it with null
// first.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsNullMemberFunctionPointer(void)
{
	static const char*	szSource =
		"struct S { int m; int F() { return m; } };\n"
		"int Call(S* p, int (S::* pf)()) { return (p->*pf)(); }\n"
		"int main()\n"
		"{\n"
		"\tS s;\n"
		"\ts.m = 7;\n"
		"\treturn Call(&s, &S::F);\n"
		"}\n";
	static const char*	szCall =
		"struct S { int m; int F(); };\n"
		"int Call(S* p, int (S::* pf)()) { return (p->*pf)(); }\n";
	static const char*	asz65C64[] =
	{
		"\t\tjsr Y\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"cmp",
		"brac",
		"beq",
		"bne",
		NULL
	};

	AssertInt(7, TestCPP65Main(szSource));
	AssertInt(7, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szCall, false, NULL, asz65C64, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// A label is never cut short or refused for its length: a function named
// with 2004 characters and one whose parameters are two instances of a
// class template nested five deep are written, assembled, linked and
// called on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesLength(void)
{
	static const char*	szTake = "\n_Take__FC47Box__T_C37Box__T_C27Box__T_C17Box__T_C8Box__T_iC47Box__T_C37Box__T_C27Box__T_C17Box__T_C8Box__T_l:\n";
	CChars				szName;
	CChars				szSource;
	CChars				szLabel;
	const char*			aszBoth[3];
	size				i;

	szName.Init("Long");
	for (i = 0; i < 200; i++)
	{
		szName.Append("abcdefghij");
	}
	szSource.Init();
	szSource.Append("template<class T> struct Box { T t; int Get() { return 1; } };\n");
	szSource.Append("int ")->Append(szName.Text())->Append("(int a) { return a + 1; }\n");
	szSource.Append("int Take(Box<Box<Box<Box<Box<int> > > > > b, Box<Box<Box<Box<Box<long> > > > > c) { return b.t.t.t.t.t + (int)c.t.t.t.t.t; }\n");
	szSource.Append("int main() { Box<Box<Box<Box<Box<int> > > > > b = { }; Box<Box<Box<Box<Box<long> > > > > c = { }; b.t.t.t.t.t = 2; c.t.t.t.t.t = 3; ");
	szSource.Append("return ")->Append(szName.Text())->Append("(4) + Take(b, c); }\n");
	szLabel.Init("\n_");
	szLabel.Append(szName.Text())->Append("__Fi:\n");
	aszBoth[0] = szLabel.Text();
	aszBoth[1] = szTake;
	aszBoth[2] = NULL;

	AssertInt(10, TestCPP65Main(szSource.Text()));
	AssertInt(10, TestCPP816Run(szSource.Text(), false));
	ObjectsAndNamesAssemblyHas(szSource.Text(), false, aszBoth, NULL, NULL, NULL);

	szLabel.Kill();
	szSource.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each fundamental type's code in a parameter list, the same on both
// processors however wide the type, and the compound types': pointers,
// references, arrays, functions (with ... as z), pointers to members and
// member function types with their qualifiers, classes and enumerations with
// their lengths and scopes, after the parameters are adjusted.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesTypeCodes(void)
{
	static const char*	szSource =
		"struct S { int m; int F(int a) { return a; } int G() const { return 1; } int H() const volatile { return 2; } };\n"
		"enum Colour { Red };\n"
		"enum class Size { Small };\n"
		"namespace N { struct S { int s; }; }\n"
		"struct P { int p; struct In { enum E { E0 }; }; };\n"
		"int Fb(bool) { return 1; }\n"
		"int Fc(char) { return 1; }\n"
		"int Fa(signed char) { return 1; }\n"
		"int Fh(unsigned char) { return 1; }\n"
		"int Fw(wchar_t) { return 1; }\n"
		"int Fs16(char16_t) { return 1; }\n"
		"int Fs32(char32_t) { return 1; }\n"
		"int Fs(short) { return 1; }\n"
		"int Ft(unsigned short) { return 1; }\n"
		"int Fi(int) { return 1; }\n"
		"int Fj(unsigned) { return 1; }\n"
		"int Fl(long) { return 1; }\n"
		"int Fm(unsigned long) { return 1; }\n"
		"int Fx(long long) { return 1; }\n"
		"int Fy(unsigned long long) { return 1; }\n"
		"int Ff(float) { return 1; }\n"
		"int Fd(double) { return 1; }\n"
		"int Fe(long double) { return 1; }\n"
		"int Fn(decltype(nullptr)) { return 1; }\n"
		"int Fv(void (*)(...)) { return 1; }\n"
		"int Fp(const char*, volatile int*, const volatile int*, int* const) { return 1; }\n"
		"int Fr(int&, const int&, int&&) { return 1; }\n"
		"int Farr(int (*)[4], int (*)[2][3]) { return 1; }\n"
		"int Ffn(int (*)(int, char), int (&)(long, ...)) { return 1; }\n"
		"int Fmem(int S::*, int (S::*)(int), int (S::*)() const, int (S::*)() const volatile) { return 1; }\n"
		"int Fcls(S, N::S, Colour, Size) { return 1; }\n"
		"int UseP(P, const P&, P*, P::In::E) { return 1; }\n"
		"int G(const int a, int b[], int c(int)) { return a; }\n"
		"int main() { return 0; }\n";
	static const char*	aszBoth[] =
	{
		"\n_Fb__Fb:\n",
		"\n_Fc__Fc:\n",
		"\n_Fa__Fa:\n",
		"\n_Fh__Fh:\n",
		"\n_Fw__Fw:\n",
		"\n_Fs16__FDs:\n",
		"\n_Fs32__FDi:\n",
		"\n_Fs__Fs:\n",
		"\n_Ft__Ft:\n",
		"\n_Fi__Fi:\n",
		"\n_Fj__Fj:\n",
		"\n_Fl__Fl:\n",
		"\n_Fm__Fm:\n",
		"\n_Fx__Fx:\n",
		"\n_Fy__Fy:\n",
		"\n_Ff__Ff:\n",
		"\n_Fd__Fd:\n",
		"\n_Fe__Fe:\n",
		"\n_Fn__FDn:\n",
		"\n_Fv__FPFvzE:\n",
		"\n_Fp__FPKcPViPVKiPi:\n",
		"\n_Fr__FRiRKiOi:\n",
		"\n_Farr__FPA4_iPA2_A3_i:\n",
		"\n_Ffn__FPFiicERFilzE:\n",
		"\n_Fmem__FMC1SiMC1SFiiEMC1SKFiEMC1SVKFiE:\n",
		"\n_Fcls__FC1SC4N__SN6ColourN4Size:\n",
		"\n_UseP__FC1PRKC1PPC1PN8P__In__E:\n",
		"\n_G__FiPiPFiiE:\n",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A member's label is its class's and its name: constructors __0 (with
// their parameters when overloaded), the destructor __1, the deleting
// destructor __opDeleting, static members as any other.  A class with virtual
// bases has a base version of its constructor and destructor, __B after
// their labels.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesMembers(void)
{
	static const char*	szSource =
		"struct V { int v; };\n"
		"struct P { int p; P() : p(1) {} P(int a) : p(a) {} P(const P& o) : p(o.p) {} P(P&& o) : p(o.p) {} virtual ~P() {} static int sCount; static int Make(int a) { return a; } int Get() { return p; } };\n"
		"int P::sCount = 7;\n"
		"struct D1 : virtual V { int d; D1() : d(2) {} ~D1() {} };\n"
		"struct E1 : D1 { int e; };\n"
		"int main()\n"
		"{\n"
		"\tP a;\n"
		"\tP b(3);\n"
		"\tP c(b);\n"
		"\tP d(static_cast<P&&>(c));\n"
		"\tE1 e;\n"
		"\tD1 f;\n"
		"\treturn a.Get() + P::Make(1) + P::sCount + e.d + f.d + d.p - 16;\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"\n_P__0:\n",
		"\n_P__0__Fi:\n",
		"\n_P__0__FRKC1P:\n",
		"\n_P__0__FOC1P:\n",
		"\n_P__1:\n",
		"\n_P__opDeleting:\n",
		"\n_P__Get:\n",
		"\n_P__Make:\n",
		"\n_P__sCount:\n",
		"\n_D1__0:\n",
		"\n_D1__0__B:\n",
		"\n_D1__1:\n",
		"\n_D1__1__B:\n",
		"\n_E1__0:\n",
		"\n_E1__0__B:\n",
		"\n_E1__1:\n",
		"\n_E1__1__B:\n",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A conversion function is opConvert_ and its type, and as they are
// overloads of each other a const one has __K.  A literal operator is
// opLiteral and its suffix, with its parameters.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesConversionAndLiteralOperators(void)
{
	static const char*	szSource =
		"typedef decltype(sizeof(0)) size_t;\n"
		"struct P { int p; operator const char*() { return \"x\"; } operator int() const { return p; } explicit operator bool() const { return p != 0; } };\n"
		"unsigned long long operator\"\" _k(unsigned long long v) { return v * 1000; }\n"
		"long double operator\"\" _ld(long double v) { return v; }\n"
		"size_t operator\"\" _len(const char*, size_t n) { return n; }\n"
		"int operator\"\" _raw(const char* s) { return s[0]; }\n"
		"int main()\n"
		"{\n"
		"\tP p;\n"
		"\tp.p = 2;\n"
		"\tconst char* s = p;\n"
		"\tint i = p;\n"
		"\tbool b = (bool)p;\n"
		"\treturn (int)(5_k / 1000) + (int)\"abc\"_len + (12_raw - '1') + i + (b ? 1 : 0) + (s[0] == 'x') - 12;\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"\n_P__opConvert_PKc:\n",
		"\n_P__opConvert_i__K:\n",
		"\n_P__opConvert_b__K:\n",
		"\n_opLiteral_k__Fy:\n",
		"\n_opLiteral_ld__Fe:\n",
		"\n_opLiteral_len__FPKcj:\n",
		"\n_opLiteral_raw__FPKc:\n",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A local class or enumeration is named for its function's label; a second
// of the same name in the function has D and a number, going up in twos.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesLocalClasses(void)
{
	static const char*	szSource =
		"template<class T> int Take(T) { return 1; }\n"
		"int Local(int a) { struct L { int l; int Get() { return l; } }; L o; o.l = a; return o.Get(); }\n"
		"int F()\n"
		"{\n"
		"\tint r = 0;\n"
		"\t{ struct L { int Get() { return 1; } }; L o; r += o.Get(); }\n"
		"\t{ struct L { int Get() { return 2; } }; L o; r += o.Get(); }\n"
		"\t{ struct L { int Get() { return 3; } }; L o; r += o.Get(); }\n"
		"\t{ enum K { A = 4 }; K k = A; r += k; }\n"
		"\t{ enum K { B = 5 }; K k = B; r += k + Take(k); }\n"
		"\treturn r;\n"
		"}\n"
		"int H() { enum K { A }; struct M { int m; }; return Take(A) + Take(M()); }\n"
		"int main() { return Local(1) + F() + H() - 19; }\n";
	static const char*	aszBoth[] =
	{
		"\n__Local__Fi__L__Get:\n",
		"\n__F__Fv__L__Get:\n",
		"\n__F__Fv__D2__L__Get:\n",
		"\n__F__Fv__D4__L__Get:\n",
		"\n_Take__T_N13_F__Fv__D2__K__FN13_F__Fv__D2__K:\n",
		"\n_Take__T_N9_H__Fv__K__FN9_H__Fv__K:\n",
		"\n_Take__T_C9_H__Fv__M__FC9_H__Fv__M:\n",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A template's instance has __T and its arguments, defaults included:
// types, values (n for a negative one), type and value packs, references
// and pointers to globals, functions by their labels (a function and its
// address one argument), pointers to data members,
// nullptr and templates; member templates, variable templates, static data
// members of an instance and an explicit specialisation.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesTemplates(void)
{
	static const char*	szSource =
		"template<class T, class U = char> struct Box { T t; int Get() { return 1; } template<class V> struct In { int Get() { return 2; } }; };\n"
		"template<int N> int Num() { return N; }\n"
		"template<int N> struct Arr { int Get() { return N; } };\n"
		"template<class... Ts> int Count(Ts...) { return sizeof...(Ts); }\n"
		"template<int... Ns> int Sum() { return 0; }\n"
		"template<class T, class... Ts> struct Tup { int Get() { return 3; } };\n"
		"int g = 4;\n"
		"int Fn() { return 5; }\n"
		"struct S { int m; static int Sf() { return 0; } };\n"
		"template<int& R> int Ref() { return R; }\n"
		"template<int* P> int Ptr() { return *P; }\n"
		"template<int (*F)()> int Call() { return F(); }\n"
		"template<int (&F)()> int CallR() { return F(); }\n"
		"template<int S::* M> int Mem(S s) { return s.*M; }\n"
		"template<int* P> int Null() { return P ? 1 : 0; }\n"
		"template<template<class, class> class TT> int TTf() { return 6; }\n"
		"template<bool B, char C> int BC() { return C; }\n"
		"template<class T> T gVar = T(7);\n"
		"template<class T> struct Cnt { static int sCount; };\n"
		"template<class T> int Cnt<T>::sCount = 8;\n"
		"struct H { template<class T> int Tm(T a) { return (int)a; } };\n"
		"template<class T> int Add(T a, T b) { return a + b; }\n"
		"template<> int Add<int>(int a, int b) { return a - b; }\n"
		"int main()\n"
		"{\n"
		"\tBox<int> b; Box<const int> bc = { 1 }; Box<char>::In<long> bi; Arr<3> a3; Arr<-5> a5; Tup<int, char, long> t3; Tup<int> t1; S s = { 9 }; H h;\n"
		"\tint r = b.Get() + bc.Get() + bi.Get() + Num<7>() + Num<-7>() + a3.Get() + a5.Get() + Count(1, 'c', 2L) + Count() + Sum<1, -2, 3>() + t3.Get() + t1.Get();\n"
		"\tr += Ref<g>() + Ptr<&g>() + Call<Fn>() + Call<&Fn>() + Call<S::Sf>() + CallR<Fn>() + Mem<&S::m>(s) + Null<nullptr>() + TTf<Box>() + BC<true, 'a'>();\n"
		"\tr += gVar<int> + Cnt<char>::sCount + h.Tm<int>(1) + Add<int>(5, 2) + Add<long>(1L, 2L);\n"
		"\treturn r;\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"\n_Box__T_i_c__Get:\n",
		"\n_Box__T_Ki_c__Get:\n",
		"\n_Box__T_c_c__In__T_l__Get:\n",
		"\n_Num__T_L7:\n",
		"\n_Num__T_Ln7:\n",
		"\n_Arr__T_L3__Get:\n",
		"\n_Arr__T_Ln5__Get:\n",
		"\n_Count__T_JiclE__Ficl:\n",
		"\n_Count__T_JE:\n",
		"\n_Sum__T_JL1ELn2EL3EE:\n",
		"\n_Tup__T_i_JclE__Get:\n",
		"\n_Tup__T_i_JE__Get:\n",
		"\n_Ref__T_X_gE:\n",
		"\n_Ptr__T_XA_gE:\n",
		"\n_Call__T_X_Fn__FvE:\n",
		"\n_Call__T_X_S__SfE:\n",
		"\n_CallR__T_X_Fn__FvE:\n",
		"\n_Mem__T_XMC1SmE__FC1S:\n",
		"\n_Null__T_XNE:\n",
		"\n_TTf__T_YBoxE:\n",
		"\n_BC__T_L1_L97:\n",
		"\n_H__Tm__T_i__Fi:\n",
		"\n_Add__T_i__Fii:\n",
		"\n_Add__T_l__Fll:\n",
		"\n_Cnt__T_c__sCount:\n",
		"\n_gVar__T_i:\n",
		NULL
	};

	static const char*	aszNeither[] =
	{
		"_Call__T_XA",
		NULL
	};

	AssertInt(168, TestCPP65Main(szSource));
	AssertInt(168, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// A lambda's closure in a function only its unit writes is _Unnamed and its
// place among the unit's classes, local; a generic lambda's operator() has
// its qualifiers and parameters; one that captures nothing has opConvert_
// and __invoke.  In an inline function the closure is the function's label,
// __L and its number, global and COMDAT.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesClosures(void)
{
	static const char*	szSource =
		"int Lam2(int x)\n"
		"{\n"
		"\tauto f = [x](int a) { return a + x; };\n"
		"\tauto g = [](auto a) { return a + 1; };\n"
		"\tint (*pf)(int) = [](int a) { return a; };\n"
		"\treturn f(1) + g(2) + (int)g(3L) + pf(4);\n"
		"}\n"
		"inline int Lam() { auto a = [](int v) { return v; }; auto b = [](int v) { return v * 2; }; return a(1) + b(2); }\n"
		"int main() { return Lam2(1) + Lam() - 18; }\n";
	static const char*	aszBoth[] =
	{
		"\n__Unnamed0__opCall:\n",
		"\n__Unnamed1__opCall__K__Fi:\n",
		"\n__Unnamed1__opCall__K__Fl:\n",
		"\n__Unnamed2__opConvert_PFiiE:\n",
		"\n__Unnamed2____invoke:\n",
		"\t\t.section text.__Lam__Fv__L0__opCall, comdat\n"
		"\t\t.global __Lam__Fv__L0__opCall\n",
		"\t\t.global __Lam__Fv__L1__opCall\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		".global __Unnamed",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// A static local is S, its number and its name, and its guard G: numbered
// in the unit and local, or in an inline function the function's label
// first, numbered in the function and global.  The routine that destroys one
// is R_Finalise and its label.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesStaticLocals(void)
{
	static const char*	szSource =
		"struct W { int w; W(int a) : w(a) {} ~W() {} };\n"
		"int Counter() { static int s = 0; static int t = 5; return ++s + t; }\n"
		"int Guarded(int a) { static W w(a); return w.w; }\n"
		"inline int SharedGuard(int a) { static W w(a); return w.w; }\n"
		"int main() { return Counter() + Guarded(2) + SharedGuard(3) - 11; }\n";
	static const char*	aszBoth[] =
	{
		"\nS0_s:\n",
		"\nS1_t:\n",
		"\nS2_w:\n",
		"\nG2_w:\n",
		"\nS2_w__ExitNode:\n",
		"\nR_FinaliseS2_w:\n",
		"\n_SharedGuard__Fi__S0_w:\n",
		"\n_SharedGuard__Fi__G0_w:\n",
		"\n_SharedGuard__Fi__S0_w__ExitNode:\n",
		"\nR_Finalise_SharedGuard__Fi__S0_w:\n",
		"\t\t.global _SharedGuard__Fi__G0_w\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		".global S0_s",
		".global G2_w",
		NULL
	};

	AssertInt(0, TestCPP65Main(szSource));
	AssertInt(0, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// The VTT is the class's label and __4, a construction vtable __5_, the
// base's offset (the processor's own), _ and the base; a type info that
// isn't a class's is _3 and the type's code, its name string __Name.  A
// thunk is the function's label and __t and what this is moved back by, __u
// and what it is moved on by, __CV and what a covariant result is moved by,
// or both, and __vcall_ with the vtable pointer's place and the slot; a
// destructor's are the destructor's labels with __t.  And the names typeid
// gives.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPNamesTablesAndThunks(void)
{
	static const char*	szSource =
		"#include <typeinfo>\n"
		"struct V0 { int v; };\n"
		"struct D1 : virtual V0 { int d1; };\n"
		"struct D2 : virtual V0 { int d2; };\n"
		"struct E : D1, D2 { int e; };\n"
		"struct A { int a; virtual int F() { return 1; } virtual ~A() {} };\n"
		"struct B { int b; virtual int H() { return 2; } virtual ~B() {} };\n"
		"struct C : A, B { int c; int H() override { return 3; } };\n"
		"struct I { int i; virtual int f() { return 4; } };\n"
		"struct VV : virtual I { int f() override { return 5; } };\n"
		"struct DD : virtual I, virtual VV { int dd; };\n"
		"struct Base { int x; virtual Base* Clone() { return this; } };\n"
		"struct Pad { int p; virtual int G() { return 6; } };\n"
		"struct Derived : Pad, Base { Derived* Clone() override { return this; } };\n"
		"struct M { int (M::*pm)(); virtual int F() { return 7; } virtual int G() { return 8; } };\n"
		"enum En { E0 };\n"
		"namespace N { struct S { int s; }; template<class T> struct Box { T t; }; }\n"
		"struct MM { int m; };\n"
		"bool Same(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }\n"
		"int main()\n"
		"{\n"
		"\tE e; C c; DD dd; Derived d; M m;\n"
		"\tB* pb = &c;\n"
		"\tI* pi = &dd;\n"
		"\tBase* pbase = &d;\n"
		"\tint (M::*pm)() = &M::G;\n"
		"\tint r = e.d1 * 0 + pb->H() + pi->f() + (pbase->Clone() == pbase) + (m.*pm)();\n"
		"\tr += (typeid(int) == typeid(int)) + (typeid(int*) != typeid(En)) + (typeid(std::bad_cast) != typeid(int));\n"
		"\tr += Same(typeid(int).name(), \"int\") + Same(typeid(int*).name(), \"int*\") + Same(typeid(const volatile char*).name(), \"const volatile char*\");\n"
		"\tr += Same(typeid(N::S).name(), \"N::S\") + Same(typeid(N::Box<const char*>).name(), \"N::Box<const char*>\") + Same(typeid(int (*)(long, ...)).name(), \"int (*)(long, ...)\");\n"
		"\tr += Same(typeid(int MM::*).name(), \"int MM::*\") + Same(typeid(decltype(nullptr)).name(), \"std::nullptr_t\");\n"
		"\treturn r;\n"
		"}\n";
	static const char*	aszBoth[] =
	{
		"\n_E__4:\n",
		"\n_E__5_0_D1:\n",
		"\n_DD__4:\n",
		"\n_3i:\n",
		"\n_3i__Name:\n",
		"\n_3Pi:\n",
		"\n_3N2En:\n",
		"\n_3PVKc:\n",
		"\n_3FilzE:\n",
		"\n_3PFilzE:\n",
		"\n_3MC2MMi:\n",
		"\n_3Dn:\n",
		"\n_E__3:\n",
		"\n_E__3__Name:\n",
		"\n_N__S__3:\n",
		"\n_N__Box__T_PKc__3:\n",
		"\n_std__bad_cast__3:\n",
		"\n__vcall_0_1:\n",
		"\n_VV__f__t4:\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\n_E__5_8_D2:\n",
		"\n_DD__5_16_VV:\n",
		"\n_C__H__t8:\n",
		"\n_C__1__t8:\n",
		"\n_C__opDeleting__t8:\n",
		"\n_VV__f__u8:\n",
		"\n_Derived__Clone__CV8:\n",
		"\n_Derived__Clone__CV8__t8:\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\n_E__5_6_D2:\n",
		"\n_DD__5_12_VV:\n",
		"\n_C__H__t6:\n",
		"\n_C__1__t6:\n",
		"\n_C__opDeleting__t6:\n",
		"\n_VV__f__u6:\n",
		"\n_Derived__Clone__CV6:\n",
		"\n_Derived__Clone__CV6__t6:\n",
		NULL
	};

	AssertInt(28, TestCPP65Main(szSource));
	AssertInt(28, TestCPP816Run(szSource, false));
	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, asz65C64, aszW65C816, NULL);
}


//A unit with globals of each kind (constant, made at start-up, kept, with no initialiser), a class with a pure
//virtual function and a deleting destructor, and a function's address in data: TestCPPOutputSectionKinds,
//TestCPPOutputDirectives and TestCPPOutputGlobalValues read its assembly.  main returns 14.
static const char*	gszObjectsAndNamesUnit =
	"struct T { int t; constexpr T(int a) : t(a) {} ~T() {} };\n"
	"struct U { int u; U(int a) : u(a) {} ~U() {} };\n"
	"struct V { virtual ~V() {} virtual int F() = 0; };\n"
	"struct W : V { int F() override { return 6; } };\n"
	"int gi = 5;\n"
	"int gz;\n"
	"T gt(4);\n"
	"U gu(3);\n"
	"__attribute__((used)) static int gk = 1;\n"
	"const char* gs = \"abc\";\n"
	"const int gConst = 3;\n"
	"constexpr long gConstexpr = 7;\n"
	"struct Pair { char c; long l; };\n"
	"constexpr Pair gPair = { 1, 2 };\n"
	"int Twice(int a) { return a * 2; }\n"
	"int (*gf)(int) = Twice;\n"
	"int main()\n"
	"{\n"
	"\tW w;\n"
	"\tV* p = &w;\n"
	"\treturn gi + gt.t + gu.u + gs[1] + gf(1) + p->F() + gConst + (int)gConstexpr + gPair.c - 98 - 6 - 11;\n"
	"}\n";


//References bound to temporaries, global and static, wide and repeated string literals and a deleting destructor:
//TestCPPOutputLabelBindings and TestCPPOutputStringLiterals read its assembly.  main returns 115.
static const char*	gszObjectsAndNamesReferences =
	"struct T { int t; T(int a) : t(a) {} ~T() {} };\n"
	"struct V { virtual ~V() {} virtual int F() { return 1; } };\n"
	"const T& gRef = T(5);\n"
	"static const T& sRef = T(6);\n"
	"const wchar_t* gw = L\"w\";\n"
	"const char16_t* gu = u\"hi\";\n"
	"const char* gs = \"merged\";\n"
	"int F() { return gs[0] + sRef.t; }\n"
	"int main()\n"
	"{\n"
	"\tV v;\n"
	"\tconst char* s = \"merged\";\n"
	"\treturn gRef.t + (s == gs) + gw[0] + gu[1] + F() + v.F() - 231;\n"
	"}\n";


//////////////////////////////////////////////////////////////////////////
//
// The sections a unit writes, each named for its kind and its label: text,
// data (const and constexpr globals too), the W65C816's bss for a global
// with no initialiser (data on the 65C64), rodata for strings and the
// tables; init and fini entries and exit nodes associated with their
// global's data; keep for a used attribute; comdat for what units share;
// resident for the runtime routines but R_RunExitLists.  Only the W65C816's
// start-up places a section at an address.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputSectionKinds(void)
{
	static const char*	aszBoth[] =
	{
		"\t\t.section text._Twice__Fi\n",
		"\t\t.section text.R_Initialise3\n",
		"\t\t.section text._W__F, comdat\n",
		"\t\t.section data._gi\n",
		"\t\t.section data._gConst\n",
		"\t\t.section data._gConstexpr\n",
		"\t\t.section rodata.Str0\n",
		"\t\t.section rodata._W__2, comdat\n",
		"\t\t.section rodata._W__3, comdat\n",
		"\t\t.section fini.R_Finalise2, associated data._gt\n",
		"\t\t.section init.R_Initialise3, associated data._gu\n",
		"\t\t.section bss._gu__ExitNode, associated data._gu\n",
		"\t\t.section data._gk, keep\n",
		"\t\t.section text.R_Pure, comdat, resident\n",
		"\t\t.section text.R_RunExitLists, comdat\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\t\t.section data._gz\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\t\t.section bss._gz\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"R_RunExitLists, comdat, resident",
		", at ",
		"rodata._gConst",
		NULL
	};

	AssertInt(14, TestCPP65Main(gszObjectsAndNamesUnit));
	AssertInt(14, TestCPP816Run(gszObjectsAndNamesUnit, false));
	ObjectsAndNamesAssemblyHas(gszObjectsAndNamesUnit, false, aszBoth, asz65C64, aszW65C816, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// The directives a unit has are .section, .global, .weak, .align, .byte,
// .word, .long, .quad and .space, and on the W65C816 only .width and
// .relax, after each function's plain label; never .extern.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputDirectives(void)
{
	static ECPPTarget	aeTargets[] = { CPPT_65C64, CPPT_W65C816 };
	CChars				szAssembly;
	CChars				szErrors;
	CChars				szUnknown;
	size				uiTarget;

	for (uiTarget = 0; uiTarget < 2; uiTarget++)
	{
		szAssembly.Init();
		szErrors.Init();
		szUnknown.Init();
		AssertTrue(ObjectsAndNamesGenerate(&szAssembly, &szErrors, gszObjectsAndNamesUnit, aeTargets[uiTarget], false));
		ObjectsAndNamesUnknownDirective(&szUnknown, szAssembly.Text());
		AssertString("", szUnknown.Text());
		AssertFalse(szAssembly.Contains(".extern"));
		if (aeTargets[uiTarget] == CPPT_65C64)
		{
			AssertFalse(szAssembly.Contains(".width"));
			AssertFalse(szAssembly.Contains(".relax"));
		}
		else
		{
			AssertTrue(szAssembly.Contains("\n_Twice__Fi:\n\t\t.width (A, X), 16\n\t\t.relax\n"));
		}
		szUnknown.Kill();
		szErrors.Kill();
		szAssembly.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The start-ups' sections: only the W65C816's places one at an address
// (its reset vector and the stub in bank 0); the 65C64's is kept and
// resident.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputStartUpSections(void)
{
	CChars	szStartUp;

	szStartUp.Init();
	GetCPPTarget(CPPT_W65C816)->AppendStartUp(&szStartUp, false);
	AssertTrue(szStartUp.Contains("\t\t.section rodata.ResetVector, at 0xFFFC, keep\n"));
	AssertTrue(szStartUp.Contains("\t\t.section text.ResetStub, at 0xFF00, keep\n"));
	szStartUp.Kill();

	szStartUp.Init();
	GetCPPTarget(CPPT_65C64)->AppendStartUp(&szStartUp, false);
	AssertTrue(szStartUp.Contains("\t\t.section text, keep, resident\n"));
	AssertFalse(szStartUp.Contains(", at "));
	szStartUp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's address in a global's data is its plain label; a constexpr
// variable and an object a constexpr constructor made are written as bytes.
// A global made by a constexpr constructor whose class has a destructor has
// a fini entry and no init entry.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputGlobalValues(void)
{
	static const char*	aszBoth[] =
	{
		"\n_gf:\n"
		"\t\t.long _Twice__Fi\n",
		"\n_gConstexpr:\n"
		"\t\t.byte 7\n"
		"\t\t.byte 0\n"
		"\t\t.byte 0\n"
		"\t\t.byte 0\n",
		"\n_gt:\n"
		"\t\t.byte 4\n"
		"\t\t.byte 0\n",
		"\t\t.section fini.R_Finalise2, associated data._gt\n",
		NULL
	};
	static const char*	asz65C64[] =
	{
		"\n_gPair:\n"
		"\t\t.byte 1\n"
		"\t\t.byte 0\n"
		"\t\t.byte 0\n"
		"\t\t.byte 0\n"
		"\t\t.byte 2\n",
		NULL
	};
	static const char*	aszW65C816[] =
	{
		"\n_gPair:\n"
		"\t\t.byte 1\n"
		"\t\t.byte 0\n"
		"\t\t.byte 2\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"R_Initialise2",
		".long _Twice__Fi.",
		NULL
	};

	ObjectsAndNamesAssemblyHas(gszObjectsAndNamesUnit, false, aszBoth, asz65C64, aszW65C816, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// A reference bound to a temporary has the temporary at its label and
// __Bound, public as the reference is: global for a global, local for a
// static one.  A unit that calls operator delete only from a deleting
// destructor names it weakly.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputLabelBindings(void)
{
	static const char*	aszBoth[] =
	{
		"\t\t.section data._gRef__Bound\n",
		"\t\t.global _gRef__Bound\n",
		"\t\t.global _gRef\n",
		"\t\t.section data._sRef__Bound\n",
		"\t\t.weak _opDelete\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"\t\t.global _sRef",
		"\t\t.global _opDelete",
		NULL
	};

	AssertInt(115, TestCPP65Main(gszObjectsAndNamesReferences));
	AssertInt(115, TestCPP816Run(gszObjectsAndNamesReferences, false));
	ObjectsAndNamesAssemblyHas(gszObjectsAndNamesReferences, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// An extern declaration writes nothing: the unit names the variable's and
// the function's labels where it uses them, and defines neither.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputExtern(void)
{
	static const char*	szSource =
		"extern int ge;\n"
		"extern int Elsewhere(int);\n"
		"int UseGe() { return ge + Elsewhere(1); }\n";
	static const char*	aszBoth[] =
	{
		"_ge",
		"_Elsewhere__Fi",
		NULL
	};
	static const char*	aszNeither[] =
	{
		"_ge:",
		"data._ge",
		"bss._ge",
		"_Elsewhere__Fi:",
		"text._Elsewhere",
		".extern",
		".global _ge",
		".global _Elsewhere",
		NULL
	};

	ObjectsAndNamesAssemblyHas(szSource, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
// A string literal is a rodata section of its own, not COMDAT, with a label
// local to the unit, so another unit's same literal is another object; a
// unit writes each once.  A wide literal's characters and zero are little
// endian: L"w" is 4 bytes, u"hi" 6.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOutputStringLiterals(void)
{
	static const char*	aszBoth[] =
	{
		"\t\t.section rodata.Str0\n"
		"Str0:\n"
		"\t\t.byte 119, 0, 0, 0\n",
		"\t\t.section rodata.Str1\n"
		"Str1:\n"
		"\t\t.byte 104, 0, 105, 0, 0, 0\n",
		"\t\t.section rodata.Str2\n"
		"Str2:\n"
		"\t\t.byte 109, 101, 114, 103, 101, 100, 0\n",
		NULL
	};
	static const char*	aszNeither[] =
	{
		".global Str",
		"Str0, comdat",
		"Str3",
		NULL
	};

	ObjectsAndNamesAssemblyHas(gszObjectsAndNamesReferences, false, aszBoth, NULL, NULL, aszNeither);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPObjectsAndNames(void)
{
	BeginTests();

	TestCPPDataByteOrder();
	TestCPPDataBoolBytes();
	TestCPPDataNullPointerBits();
	TestCPPDataNaNBits();
	TestCPPDataMemberPointerBits();
	TestCPPDataEnumSizes();
	TestCPPDataBitFieldUnits();
	TestCPPDataBitFieldSigns();
	TestCPPDataPragmaPackStack();
	TestCPPDataGlobalPlaces();
	TestCPPDataVirtualBaseOffsets();
	TestCPPObjectsFunctionEntries();
	TestCPPObjectsConstructionVtables();
	TestCPPObjectsCovariantThunk();
	TestCPPObjectsTypeInfoWords();
	TestCPPObjectsTypeInfoNames();
	TestCPPObjectsTypeInfoOrder();
	TestCPPObjectsDynamicCastArguments();
	TestCPPObjectsGuardReset();
	TestCPPObjectsArrayCount();
	TestCPPObjectsClosureFields();
	TestCPPObjectsInitializerListLayout();
	TestCPPObjectsNullMemberFunctionPointer();
	TestCPPNamesLength();
	TestCPPNamesTypeCodes();
	TestCPPNamesMembers();
	TestCPPNamesConversionAndLiteralOperators();
	TestCPPNamesLocalClasses();
	TestCPPNamesTemplates();
	TestCPPNamesClosures();
	TestCPPNamesStaticLocals();
	TestCPPNamesTablesAndThunks();
	TestCPPOutputSectionKinds();
	TestCPPOutputDirectives();
	TestCPPOutputStartUpSections();
	TestCPPOutputGlobalValues();
	TestCPPOutputLabelBindings();
	TestCPPOutputExtern();
	TestCPPOutputStringLiterals();

	TestStatistics();
}
