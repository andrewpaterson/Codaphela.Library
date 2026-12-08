#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "Assembler65Lib/Asm65Memory.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompilerLib/CPPTarget.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"
#include "TestCPPW65C816.h"


//Overloading, exceptions, templates and the support library on each processor, as the compiler's reference
//states them (overloading.md, exceptions.md, templates.md, library.md): rules no other test showed.


//The most instructions a program here runs for: they are small.
#define TEST_CPP_OVERLOADS_STEPS	2000000


//////////////////////////////////////////////////////////////////////////
//
// Builds szSource for pcTarget as the conformance cases are built: the
// start up, the program and Libc65's string routines, and, each unit
// linked only if the program uses it, Libc65's exceptions' runtime, its
// operator new and malloc.  bExceptions is the Exceptions option.
// pszErrors gets the builder's errors and the names no unit defines.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOverloadsBuild(CCPP65Builder* pcBuilder, const char* szSource, CCPPTarget* pcTarget, bool bExceptions, CChars* pszErrors)
{
	static const char*	aszString65C64[] = { "Libc65/string.asm", NULL };
	static const char*	aszStringW65C816[] = { "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	static const char*	aszLibrary[] = { "Libc65", "exception.cpp", "Libc65", "stdlib.cpp", "Libc65", "string.cpp", "Libc65", "ctype.cpp", "Libc65", "new.cpp", "BaseLib", "TrueMallocator.cpp", NULL };
	static const char*	aszLibraryW65C816[] = { "BaseLib", "BankMallocator.cpp", "Libc65", "stdlibW65C816.asm", NULL };	//malloc's heap by banks.
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	bool				bBuilt;
	size				i;

	pcBuilder->SetTarget(pcTarget);
	pcBuilder->GetOptions()->mbExceptions = bExceptions;
	TestCPP65AddIncludeDirectories(pcBuilder);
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

	pszErrors->Append(pcBuilder->GetErrors());
	pcBuilder->GetMissingNames(pszErrors);
	return bBuilt && pszErrors->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a program that stopped at uiProgramCounter stopped in the start
// up's _Exit: it ended itself, as a terminate handler does, with its
// status where main's result would be.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOverloadsExited(CCPP65Builder* pcBuilder, uint32 uiProgramCounter)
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
// Runs a built program from reset.  False if it doesn't stop with its
// stack where it started (or in _Exit); else *piResult is what main
// returned, or what _Exit was given.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOverloadsRun65C64(CCPP65Builder* pcBuilder, int32* piResult)
{
	STestCPP65Run	sRun;
	bool			bStopped;

	TestCPP65BeginBuilt(&sRun, pcBuilder);
	bStopped = (TestCPP65Run(&sRun, TEST_CPP_OVERLOADS_STEPS) < TEST_CPP_OVERLOADS_STEPS) && ((TestCPP65MPU(&sRun)->GetS() == CPP65_STACK_TOP) || (TestCPP65MPU(&sRun)->IsStopped() && TestCPPOverloadsExited(pcBuilder, TestCPP65MPU(&sRun)->GetProgramCounter())));
	*piResult = (int32)TestCPP65MPU(&sRun)->GetA();
	TestCPP65End(&sRun);
	return bStopped;
}


static bool TestCPPOverloadsRunW65C816(CCPP65Builder* pcBuilder, int32* piResult)
{
	CAsm65Memory	cMemory;
	CFastW65C816	cFast;
	bool			bStopped;

	cMemory.Init(ASM65_MEMORY_LOW_SIZE);
	cMemory.Load(pcBuilder->GetOutput());
	cMemory.InitFast65816(&cFast);
	cFast.Reset();
	bStopped = (cFast.Run(TEST_CPP_OVERLOADS_STEPS) < TEST_CPP_OVERLOADS_STEPS) && cFast.IsStopped() && (cMemory.NumBadAccesses() == 0);
	bStopped = bStopped && (((uint32)cFast.GetS() == TestCPPTargetW65C816()->GetStackTop()) || TestCPPOverloadsExited(pcBuilder, ((uint32)cFast.GetProgramBank() << 16) | cFast.GetProgramCounter()));
	*piResult = (int16)cFast.GetC();
	cFast.Kill();
	cMemory.Kill();
	return bStopped;
}


//////////////////////////////////////////////////////////////////////////
//
// Builds and runs szSource on pcTarget (TestCPPOverloadsBuild), which must
// build and stop.  Returns what main returned or _Exit was given.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestCPPOverloadsRun(const char* szSource, CCPPTarget* pcTarget, bool bExceptions)
{
	CCPP65Builder	cBuilder;
	CChars			szErrors;
	int32			iResult;
	bool			bBuilt;

	cBuilder.Init();
	szErrors.Init();
	bBuilt = TestCPPOverloadsBuild(&cBuilder, szSource, pcTarget, bExceptions, &szErrors);
	AssertString("", szErrors.Text());
	iResult = -1000000;
	if (bBuilt)
	{
		AssertTrue((pcTarget == TestCPPTargetW65C816()) ? TestCPPOverloadsRunW65C816(&cBuilder, &iResult) : TestCPPOverloadsRun65C64(&cBuilder, &iResult));
	}
	szErrors.Kill();
	cBuilder.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles szSource alone for pcTarget (nothing is linked), with the
// Exceptions option if bExceptions.  Returns whether it compiled; pszErrors
// gets what was said.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCPPOverloadsCompiles(const char* szSource, CCPPTarget* pcTarget, bool bExceptions, CChars* pszErrors)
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
// szSource is refused on both processors, and what is said has szSaid in
// it.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCPPOverloadsRefused(const char* szSaid, const char* szSource, bool bExceptions)
{
	CChars	szErrors;

	szErrors.Init();
	AssertFalse(TestCPPOverloadsCompiles(szSource, TestCPPTarget65C64(), bExceptions, &szErrors));
	AssertTrue(szErrors.Contains(szSaid));
	szErrors.Kill();

	szErrors.Init();
	AssertFalse(TestCPPOverloadsCompiles(szSource, TestCPPTargetW65C816(), bExceptions, &szErrors));
	AssertTrue(szErrors.Contains(szSaid));
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A promotion's result depends on the size of int ([conv.prom] p1, p2), so
// with f(int), f(unsigned int), f(long) and f(unsigned long) the same call
// chooses differently on each processor ([over.ics.rank] p3): an unsigned
// short, a wchar_t and a char16_t call f(unsigned int) on the W65C816 and
// f(int) on the 65C64; a char32_t calls f(unsigned long) on the W65C816 and
// f(unsigned int) on the 65C64.  Each digit is the overload one argument
// called.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOverloadsPromotionsByProcessor(void)
{
	static const char*	szSource =
		"int f(int) { return 1; }\n"
		"int f(unsigned int) { return 2; }\n"
		"int f(long) { return 3; }\n"
		"int f(unsigned long) { return 4; }\n"
		"int main()\n"
		"{\n"
		"\tunsigned short us = 1;\n"
		"\treturn f(us) + 10 * f(L'a') + 100 * f(u'a') + 1000 * f(U'a');\n"
		"}\n";

	AssertInt(2111, TestCPP65Main(szSource));
	AssertInt(4222, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// An operator function that isn't a member is called as a function is
// ([over.match.oper] p2), and the compiler works a call's arguments out the
// right first, as C++14 leaves it free to ([expr.call] p8): Make(2) is made
// before Make(1) for +, and Make(4) before Make(3) for an overloaded comma,
// which so doesn't keep the built-in comma's order.  Each operator is still
// given its operands in order (12 and 34).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOverloadsOperandsRightFirst(void)
{
	static const char*	szSource =
		"struct S { int v; };\n"
		"int giOrder = 0;\n"
		"S Make(int i) { giOrder = giOrder * 10 + i; S s; s.v = i; return s; }\n"
		"int operator+(S a, S b) { return a.v * 10 + b.v; }\n"
		"int operator,(S a, S b) { return a.v * 10 + b.v; }\n"
		"int main()\n"
		"{\n"
		"\tint r = Make(1) + Make(2);\n"
		"\tint o = giOrder;\n"
		"\tgiOrder = 0;\n"
		"\tint c = (Make(3), Make(4));\n"
		"\treturn (r == 12) && (c == 34) ? o * 100 + giOrder : -1;\n"
		"}\n";

	AssertInt(2143, TestCPP65Main(szSource));
	AssertInt(2143, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// A function-try-block's handler that reaches its end ([except.handle]
// p15): a destructor's handler that returns ends the exception, nothing
// catches it after, and the member destroyed before the handler ran isn't
// destroyed again (1 + 70); an int function's handler falling off returns
// 0, which C++14 leaves undefined (F(7) + 5); main's returns 0.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExceptionsFunctionTryHandlerEnds(void)
{
	static const char*	szDestructor =
		"int g;\n"
		"struct M { ~M() { g++; } };\n"
		"struct S { M m; ~S() try { throw 7; } catch (int e) { g += e * 10; return; } };\n"
		"int main()\n"
		"{\n"
		"\ttry { { S s; } } catch (...) { return 1; }\n"
		"\treturn g;\n"
		"}\n";
	static const char*	szFunction =
		"int F(int i) try { throw i; } catch (int e) { }\n"
		"int main() { return F(7) + 5; }\n";
	static const char*	szMain =
		"int main() try { throw 7; } catch (int e) { }\n";

	AssertInt(71, TestCPPOverloadsRun(szDestructor, TestCPPTarget65C64(), true));
	AssertInt(71, TestCPPOverloadsRun(szDestructor, TestCPPTargetW65C816(), true));
	AssertInt(5, TestCPPOverloadsRun(szFunction, TestCPPTarget65C64(), true));
	AssertInt(5, TestCPPOverloadsRun(szFunction, TestCPPTargetW65C816(), true));
	AssertInt(0, TestCPPOverloadsRun(szMain, TestCPPTarget65C64(), true));
	AssertInt(0, TestCPPOverloadsRun(szMain, TestCPPTargetW65C816(), true));
}


//////////////////////////////////////////////////////////////////////////
//
// Declarations of a function must agree on its exception specification
// ([except.spec] p3, p4), and an override may allow no more than what it
// overrides (p5).  Refused: throw(int) then throw(int, double); an override
// with throw(int, double) of a throw(int) function; a destructor declared
// in its class without one (its implicit one is noexcept) and defined
// noexcept(false).  Taken: throw() and noexcept, either way round;
// noexcept(false) and none, either way round; throw(int, double) and
// throw(double, int); a throw(int) override of a throw(int, double) one.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExceptionsSpecificationsAgree(void)
{
	static const char*	szAgree =
		"void f() throw();\n"
		"void f() noexcept {}\n"
		"void g() noexcept;\n"
		"void g() throw() {}\n"
		"void h() noexcept(false);\n"
		"void h() {}\n"
		"void k();\n"
		"void k() noexcept(false) {}\n"
		"void m() throw(int, double);\n"
		"void m() throw(double, int) {}\n"
		"struct B { virtual int F() throw(int, double) { return 1; } };\n"
		"struct D : B { int F() throw(int) { return 2; } };\n"
		"int main() { f(); g(); h(); k(); m(); D d; B* p = &d; return p->F() + 40; }\n";

	AssertCPPOverloadsRefused("different exception specification",
		"void f() throw(int);\n"
		"void f() throw(int, double) {}\n"
		"int main() { return 1; }\n", true);
	AssertCPPOverloadsRefused("allows exceptions that the virtual function it overrides doesn't",
		"struct B { virtual void f() throw(int) {} };\n"
		"struct D : B { void f() throw(int, double) {} };\n"
		"int main() { D d; return 1; }\n", true);
	AssertCPPOverloadsRefused("different exception specification",
		"struct S { ~S(); };\n"
		"S::~S() noexcept(false) {}\n"
		"int main() { return 1; }\n", true);

	AssertInt(42, TestCPPOverloadsRun(szAgree, TestCPPTarget65C64(), true));
	AssertInt(42, TestCPPOverloadsRun(szAgree, TestCPPTargetW65C816(), true));
}


//////////////////////////////////////////////////////////////////////////
//
// A handler of a pointer to a member takes a thrown nullptr, as a null
// pointer to the member ([except.handle] p3: 1).  throw 0 throws an int,
// which no handler of a pointer, of void* or of a pointer to a member takes:
// the int handler does (2).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExceptionsNullAndZeroHandlers(void)
{
	static const char*	szSource =
		"struct S { int a; };\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\ttry { throw nullptr; } catch (int S::* p) { r += (p == 0) ? 1 : 100; } catch (...) { r += 200; }\n"
		"\ttry { throw 0; } catch (int* p) { r += 100; } catch (void* p) { r += 100; } catch (int S::* p) { r += 100; } catch (int i) { r += 2 + i; }\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(3, TestCPPOverloadsRun(szSource, TestCPPTarget65C64(), true));
	AssertInt(3, TestCPPOverloadsRun(szSource, TestCPPTargetW65C816(), true));
}


//////////////////////////////////////////////////////////////////////////
//
// An exception no handler takes calls std::terminate ([except.handle] p9),
// and whether the stack is unwound first is left to the implementation
// ([except.terminate] p2): here it is, wholly.  Inner's, Outer's and main's
// locals are destroyed, in that order, before the terminate handler ends
// the program with what they wrote (321).  g++ unwinds nothing here.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExceptionsUnwoundBeforeTerminate(void)
{
	static const char*	szSource =
		"#include <exception>\n"
		"#include <stdlib.h>\n"
		"int g;\n"
		"struct L { int k; L(int i) : k(i) {} ~L() { g = g * 10 + k; } };\n"
		"void bye() { _Exit(g); }\n"
		"void Inner() { L c(3); throw 1; }\n"
		"void Outer() { L b(2); Inner(); }\n"
		"int main() { std::set_terminate(bye); L a(1); Outer(); return 99; }\n";

	AssertInt(321, TestCPPOverloadsRun(szSource, TestCPPTarget65C64(), true));
	AssertInt(321, TestCPPOverloadsRun(szSource, TestCPPTargetW65C816(), true));
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's instance is made at the end of the unit, which is
// one of its points of instantiation ([temp.point] p1, p8): the dependent
// call Value(t) in Get<N::X>, used by Early, finds N::Value by argument
// dependent lookup though N::Value is declared after Early.  C++14 makes
// such a program ill-formed, no diagnostic required, since the point just
// after Early would find nothing; g++ gives 51 too.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPTemplatesInstanceSeesEndOfUnit(void)
{
	static const char*	szSource =
		"namespace N { struct X { int v; }; }\n"
		"template<class T> int Get(T t) { return Value(t) + 1; }\n"
		"int Early() { N::X x; x.v = 5; return Get(x); }\n"
		"namespace N { int Value(X x) { return x.v * 10; } }\n"
		"int main() { return Early(); }\n";

	AssertInt(51, TestCPP65Main(szSource));
	AssertInt(51, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
// export is a reserved word that C++14's grammar doesn't use ([lex.key] p1,
// [temp] p1): an exported template is refused.  g++ only warns.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPTemplatesExportRefused(void)
{
	AssertCPPOverloadsRefused("[export]",
		"export template<class T> T F(T t) { return t; }\n"
		"int main() { return F(1); }\n", false);
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit instantiation of a variable gives its type, which must be the
// instance's ([temp.explicit] p3): template long gtValue<int>; is refused.
// g++ takes it, so this isn't a clause case.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPTemplatesExplicitVariableTypeRefused(void)
{
	AssertCPPOverloadsRefused("The explicit instantiation's type isn't the variable's",
		"template<class T> T gtValue = T(3);\n"
		"template long gtValue<int>;\n"
		"int main() { return gtValue<int>; }\n", false);
}


//////////////////////////////////////////////////////////////////////////
//
// An instance declared extern template and used, with no unit making it
// ([temp.explicit] p10, p11: ill-formed, no diagnostic required), fails
// to link: SBox<int>::Get and Twice<int> are missing on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPTemplatesExternTemplateUnlinked(void)
{
	static const char*	szSource =
		"template<class T> struct SBox { T m; T Get(); };\n"
		"template<class T> T SBox<T>::Get() { return m; }\n"
		"template<class T> T Twice(T t) { return t + t; }\n"
		"extern template struct SBox<int>;\n"
		"extern template int Twice<int>(int);\n"
		"int main() { SBox<int> s; s.m = 2; return s.Get() + Twice(3); }\n";
	CCPP65Builder	cBuilder;
	CChars			szErrors;

	cBuilder.Init();
	szErrors.Init();
	AssertFalse(TestCPPOverloadsBuild(&cBuilder, szSource, TestCPPTarget65C64(), false, &szErrors));
	AssertTrue(szErrors.Contains("_SBox__T_i__Get"));
	AssertTrue(szErrors.Contains("_Twice__T_i__Fi"));
	szErrors.Kill();
	cBuilder.Kill();

	cBuilder.Init();
	szErrors.Init();
	AssertFalse(TestCPPOverloadsBuild(&cBuilder, szSource, TestCPPTargetW65C816(), false, &szErrors));
	AssertTrue(szErrors.Contains("_SBox__T_i__Get"));
	AssertTrue(szErrors.Contains("_Twice__T_i__Fi"));
	szErrors.Kill();
	cBuilder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The new handler ([new.handler], [set.new.handler], [get.new.handler]):
// set_new_handler returns the one before, null at first (1), and
// get_new_handler gives the one set (2).  operator new calls the handler
// while malloc has nothing ([new.delete.single] p4): one that sets the
// handler to null on its third call is called three times, then, built
// without exceptions, operator new returns null (4), which C++14 doesn't
// allow (p3), and the handler is null (8).  Allocating 32KB blocks runs out
// after more than one (1000).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLibraryNewHandler(void)
{
	static const char*	szSource =
		"#include <new>\n"
		"int giCalls = 0;\n"
		"void Handler() { giCalls++; if (giCalls == 3) { std::set_new_handler(0); } }\n"
		"int main()\n"
		"{\n"
		"\tstd::new_handler pOld = std::set_new_handler(Handler);\n"
		"\tint r = (pOld == 0) ? 1 : 0;\n"
		"\tr += (std::get_new_handler() == Handler) ? 2 : 0;\n"
		"\tvoid* p = (void*)1;\n"
		"\tint i;\n"
		"\tfor (i = 0; (i < 1000) && p; i++) { p = ::operator new((size_t)0x7FF0); }\n"
		"\tr += (p == 0) ? 4 : 0;\n"
		"\tr += (std::get_new_handler() == 0) ? 8 : 0;\n"
		"\treturn r + giCalls * 100 + ((i > 1) ? 1000 : 0);\n"
		"}\n";

	AssertInt(1315, TestCPPOverloadsRun(szSource, TestCPPTarget65C64(), false));
	AssertInt(1315, TestCPPOverloadsRun(szSource, TestCPPTargetW65C816(), false));
}


//////////////////////////////////////////////////////////////////////////
//
// What each library exception's what() gives, left to the implementation
// ([exception] p7, [bad.exception] p5, [bad.alloc] p5, [new.badlength] p3,
// [bad.cast] p3, [bad.typeid] p3): "std::" and the class's name.  A bit
// for each.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLibraryWhatStrings(void)
{
	static const char*	szSource =
		"#include <new>\n"
		"#include <typeinfo>\n"
		"#include <exception>\n"
		"#include <string.h>\n"
		"int main()\n"
		"{\n"
		"\tint r = 0;\n"
		"\tif (strcmp(std::exception().what(), \"std::exception\") == 0) r |= 1;\n"
		"\tif (strcmp(std::bad_exception().what(), \"std::bad_exception\") == 0) r |= 2;\n"
		"\tif (strcmp(std::bad_alloc().what(), \"std::bad_alloc\") == 0) r |= 4;\n"
		"\tif (strcmp(std::bad_array_new_length().what(), \"std::bad_array_new_length\") == 0) r |= 8;\n"
		"\tif (strcmp(std::bad_cast().what(), \"std::bad_cast\") == 0) r |= 16;\n"
		"\tif (strcmp(std::bad_typeid().what(), \"std::bad_typeid\") == 0) r |= 32;\n"
		"\treturn r;\n"
		"}\n";

	AssertInt(63, TestCPPOverloadsRun(szSource, TestCPPTarget65C64(), true));
	AssertInt(63, TestCPPOverloadsRun(szSource, TestCPPTargetW65C816(), true));
}


//////////////////////////////////////////////////////////////////////////
//
// A program that replaces only the unsized operator delete has replaced
// the sized one too ([new.delete.single] p16, [replacement.functions] p3):
// Libc65's sized form calls the unsized one, and isn't inlined, weak as
// it is, so delete p and ::operator delete(p, sizeof(int)) both reach the
// program's.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLibrarySizedDeleteReplaced(void)
{
	static const char*	szSource =
		"#include <new>\n"
		"#include <stdlib.h>\n"
		"int giCalls = 0;\n"
		"void operator delete(void* p) noexcept { giCalls++; free(p); }\n"
		"int main()\n"
		"{\n"
		"\tint* p = new int(1);\n"
		"\tdelete p;\n"
		"\tint* q = new int(2);\n"
		"\t::operator delete(q, sizeof(int));\n"
		"\treturn giCalls;\n"
		"}\n";

	AssertInt(2, TestCPPOverloadsRun(szSource, TestCPPTarget65C64(), false));
	AssertInt(2, TestCPPOverloadsRun(szSource, TestCPPTargetW65C816(), false));
}


//////////////////////////////////////////////////////////////////////////
//
// What Libc65 lacks is refused: type_info's hash_code() ([type.info] p7),
// a member its <typeinfo> doesn't declare; <memory> and <csetjmp>, files
// that can't be found; and std::atomic of a 3 byte class, whose load is
// refused where it is used (Libc65's atomics are of 1, 2, 4 and 8 bytes).
// C++14 takes each.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLibraryMissingRefused(void)
{
	AssertCPPOverloadsRefused("no member function of that name",
		"#include <typeinfo>\n"
		"int main() { return typeid(int).hash_code() != 0; }\n", false);
	AssertCPPOverloadsRefused("<memory>",
		"#include <memory>\n"
		"int main() { return 0; }\n", false);
	AssertCPPOverloadsRefused("<csetjmp>",
		"#include <csetjmp>\n"
		"int main() { return 0; }\n", false);
	AssertCPPOverloadsRefused("__AtomicAccess",
		"#include <atomic>\n"
		"struct T3 { char a[3]; };\n"
		"int main() { std::atomic<T3> a; T3 t = a.load(); return t.a[0]; }\n", false);
}


//////////////////////////////////////////////////////////////////////////
//
// <cstddef>'s max_align_t is 8 bytes on both processors, aligned to 1 on
// the W65C816 and to 4 on the 65C64 ([support.types] p8); <cstdarg>'s
// va_list is 4 bytes on both.  Size * 100 + alignment * 10 + va_list's size.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLibraryAlignAndVaList(void)
{
	static const char*	szSource =
		"#include <cstddef>\n"
		"#include <cstdarg>\n"
		"int main() { return (int)sizeof(std::max_align_t) * 100 + (int)alignof(std::max_align_t) * 10 + (int)sizeof(va_list); }\n";

	AssertInt(844, TestCPP65Main(szSource));
	AssertInt(814, TestCPP816Run(szSource, false));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPOverloadsAndTemplates(void)
{
	BeginTests();

	TestCPPOverloadsPromotionsByProcessor();
	TestCPPOverloadsOperandsRightFirst();
	TestCPPExceptionsFunctionTryHandlerEnds();
	TestCPPExceptionsSpecificationsAgree();
	TestCPPExceptionsNullAndZeroHandlers();
	TestCPPExceptionsUnwoundBeforeTerminate();
	TestCPPTemplatesInstanceSeesEndOfUnit();
	TestCPPTemplatesExportRefused();
	TestCPPTemplatesExternTemplateUnlinked();
	TestCPPTemplatesExplicitVariableTypeRefused();
	TestCPPLibraryNewHandler();
	TestCPPLibraryWhatStrings();
	TestCPPLibrarySizedDeleteReplaced();
	TestCPPLibraryMissingRefused();
	TestCPPLibraryAlignAndVaList();

	TestStatistics();
}
