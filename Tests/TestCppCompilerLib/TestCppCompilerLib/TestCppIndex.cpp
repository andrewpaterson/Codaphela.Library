#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/HeaderFileMap.h"
#include "CppCompilerLib/HeaderFiles.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/CPPTargetHost.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "TestLib/Assert.h"


struct SCPP65Type;


//////////////////////////////////////////////////////////////////////////
//
// Preprocesses and parses szSource as szFileName and adds it to pcIndex,
// with what the semantic pass resolves when bSemantic.
//
//////////////////////////////////////////////////////////////////////////
static void IndexText(CCPPIndex* pcIndex, char* szFileName, char* szSource, bool bSemantic = false)
{
	CCPPSemanticPass	cPass;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;

	cFile.Init(szFileName, NULL, false);
	cFile.SetContents(szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	if (bSemantic)
	{
		cPass.Check(&cTree);
	}
	pcIndex->AddUnit(&cTokeniser, &cTree, &cPass);
	cPass.Kill();

	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


#define TEST_INDEX_CLASS "\
class CFoo\n\
{\n\
public:\n\
	int		miCount;\n\
	void	Init(void);\n\
	void	Init(int iCount, const char* sz = 0);\n\
	int		Get(void) const;\n\
};\n"


//////////////////////////////////////////////////////////////////////////
//
// Two units that both declare a class are the same symbols.  Overloads
// are kept apart by their parameter types, a definition is found from
// its declarator whatever the parser looked its name up as, and a call
// is the overload its number of arguments fits.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexUnits(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", TEST_INDEX_CLASS "\
void CFoo::Init(void)\n\
{\n\
	miCount = 0;\n\
}\n\
int CFoo::Get(void) const\n\
{\n\
	return miCount;\n\
}\n");
	IndexText(&cIndex, "B.cpp", TEST_INDEX_CLASS "\
void CFoo::Init(int iCount, const char* sz)\n\
{\n\
	Init();\n\
	miCount = iCount;\n\
}\n\
int Use(CFoo* pc)\n\
{\n\
	pc->Init(1);\n\
	return pc->Get();\n\
}\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
CFoo\n\
  A.cpp:1:7 definition\n\
  A.cpp:9:6 reference\n\
  A.cpp:13:5 reference\n\
  B.cpp:1:7 definition\n\
  B.cpp:9:6 reference\n\
  B.cpp:14:9 reference\n\
CFoo::miCount\n\
  A.cpp:4:7 declaration\n\
  A.cpp:11:2 reference\n\
  A.cpp:15:9 reference\n\
  B.cpp:4:7 declaration\n\
  B.cpp:12:2 reference\n\
CFoo::Init()\n\
  A.cpp:5:7 declaration\n\
  A.cpp:9:12 definition\n\
  B.cpp:5:7 declaration\n\
  B.cpp:11:2 reference\n\
CFoo::Init(int, char const*)\n\
  A.cpp:6:7 declaration\n\
  B.cpp:6:7 declaration\n\
  B.cpp:9:12 definition\n\
@A.cpp:6:12:iCount\n\
  A.cpp:6:16 declaration\n\
@A.cpp:6:24:sz\n\
  A.cpp:6:36 declaration\n\
CFoo::Get() const\n\
  A.cpp:7:7 declaration\n\
  A.cpp:13:11 definition\n\
  B.cpp:7:7 declaration\n\
@B.cpp:6:12:iCount\n\
  B.cpp:6:16 declaration\n\
@B.cpp:6:24:sz\n\
  B.cpp:6:36 declaration\n\
@B.cpp:9:17:iCount\n\
  B.cpp:9:21 declaration\n\
  B.cpp:12:12 reference\n\
@B.cpp:9:29:sz\n\
  B.cpp:9:41 declaration\n\
Use(CFoo*)\n\
  B.cpp:14:5 definition\n\
@B.cpp:14:9:pc\n\
  B.cpp:14:15 declaration\n\
  B.cpp:16:2 reference\n\
  B.cpp:17:9 reference\n\
", sz.Text());
	sz.Kill();

	pcSymbol = cIndex.FindSymbol("CFoo::Init(int, char const*)");
	AssertNotNull(pcSymbol);
	psLocation = pcSymbol ? pcSymbol->GetDefinition() : NULL;
	AssertNotNull(psLocation);
	AssertTrue(cIndex.FindSymbolAt(cIndex.GetFileName(0), 4, 7) == cIndex.FindSymbol("CFoo::Init()"));
	AssertNull(cIndex.FindSymbolAt(cIndex.GetFileName(0), 4, 10));
	AssertNull(cIndex.FindSymbolAt(cIndex.GetFileName(0), 3, 1));

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Declarations of the same function spelled differently are one
// symbol: const before or after the type, top level const, (void) and
// (), parameter names and defaults.  Calls an argument count doesn't
// pick an overload by are references to each overload they could be.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexSignatures(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	int					iAmbiguous;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", "\
class CBar;\n\
void Set(const CBar& c, const int i, char* const p);\n\
void Reset(void);\n\
int Print(const char* sz, ...);\n\
void Pick(int a);\n\
void Pick(char c);\n\
void Call(void)\n\
{\n\
	Reset();\n\
	Pick(1);\n\
	Print(\"x\", 1, 2);\n\
}\n");
	IndexText(&cIndex, "B.cpp", "\
class CBar;\n\
void Set(CBar const& cOther, int iOther, char* pOther = 0)\n\
{\n\
}\n\
void Reset()\n\
{\n\
}\n");

	pcSymbol = cIndex.FindSymbol("Set(CBar const&, int, char*)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	AssertNotNull(pcSymbol->GetDeclaration());
	AssertNotNull(pcSymbol->GetDefinition());
	AssertPointer(pcSymbol->GetDeclaration(), pcSymbol->GetDeclarationOrDefinition());

	pcSymbol = cIndex.FindSymbol("Reset()");
	AssertNotNull(pcSymbol);
	AssertSize(3, pcSymbol->NumLocations());

	//Only its definition declares it.
	pcSymbol = cIndex.FindSymbol("Call()");
	AssertNotNull(pcSymbol);
	AssertNull(pcSymbol->GetDeclaration());
	AssertPointer(pcSymbol->GetDefinition(), pcSymbol->GetDeclarationOrDefinition());

	pcSymbol = cIndex.FindSymbol("Print(char const*, ...)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	psLocation = pcSymbol->GetLocation(1);
	AssertInt(CPPIR_Reference, psLocation->uiRole);
	AssertInt(0, psLocation->uiFlags);

	//Pick(1) has one argument, as both Picks do.
	iAmbiguous = 0;
	for (i = 0; i < cIndex.NumSymbols(); i++)
	{
		pcSymbol = cIndex.GetSymbol(i);
		if (pcSymbol->mszKey.StartsWith("Pick(") && (pcSymbol->NumLocations() == 2) && (pcSymbol->GetLocation(1)->uiFlags & CPPIF_AMBIGUOUS))
		{
			iAmbiguous++;
		}
	}
	AssertInt(2, iAmbiguous);
	AssertNotNull(cIndex.FindSymbol("Pick(int)"));
	AssertNotNull(cIndex.FindSymbol("Pick(char)"));

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A constructor defined outside its class, CTank::CTank(int), is that
// constructor's definition (its name finds the class's own name in the
// class, which isn't what is declared): each overload's, by its
// parameters.  The class named before the :: is a use of the class.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexConstructorDefinitions(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", "\
class CTank\n\
{\n\
public:\n\
	int	msSize;\n\
	CTank(void);\n\
	CTank(int iSize);\n\
	void Init(void);\n\
};\n\
CTank::CTank(void) : msSize(0)\n\
{\n\
}\n\
CTank::CTank(int iCapacity) : msSize(iCapacity)\n\
{\n\
}\n\
void CTank::Init(void)\n\
{\n\
}\n");

	pcSymbol = cIndex.FindSymbol("CTank::CTank()");
	AssertNotNull(pcSymbol);
	AssertInt(CPPSK_Function, pcSymbol->meKind);
	AssertSize(2, pcSymbol->NumLocations());
	AssertNotNull(pcSymbol->GetDeclaration());
	psLocation = pcSymbol->GetDefinition();
	AssertNotNull(psLocation);
	AssertInt(8, psLocation->iLine);
	AssertInt(7, psLocation->iColumn);

	pcSymbol = cIndex.FindSymbol("CTank::CTank(int)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	psLocation = pcSymbol->GetDefinition();
	AssertNotNull(psLocation);
	AssertInt(11, psLocation->iLine);
	AssertInt(7, psLocation->iColumn);

	//The class: its definition, and the three names before a ::.
	pcSymbol = cIndex.FindSymbol("CTank");
	AssertNotNull(pcSymbol);
	AssertSize(4, pcSymbol->NumLocations());

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With the semantic pass, members named through objects (pc->Init(1),
// c.miCount) are references, and a call is the one overload the
// argument types pick.  A statement it can't type doesn't stop the
// others, and the names in it are still resolved where they can be.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexSemanticPass(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	cIndex.Init();
	IndexText(&cIndex, "B.cpp", TEST_INDEX_CLASS "\
void Pick(int a);\n\
void Pick(char c);\n\
int Use(CFoo* pc, CFoo& c)\n\
{\n\
	char	x;\n\
\n\
	pc->Init(1);\n\
	c.Init();\n\
	Pick(x);\n\
	Pick(c.miCount);\n\
	Unknown(pc->Get());\n\
	return pc->Get() + c.miCount;\n\
}\n", true);

	//pc->Init(1) is Init(int, char const*); c.Init() is Init().
	pcSymbol = cIndex.FindSymbol("CFoo::Init(int, char const*)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	psLocation = pcSymbol->GetLocation(1);
	AssertInt(CPPIR_Reference, psLocation->uiRole);
	AssertInt(14, psLocation->iLine);
	AssertInt(5, psLocation->iColumn);
	AssertInt(0, psLocation->uiFlags);

	pcSymbol = cIndex.FindSymbol("CFoo::Init()");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	AssertInt(15, pcSymbol->GetLocation(1)->iLine);

	//Pick(x) is Pick(char), Pick(c.miCount) Pick(int): neither ambiguous.
	pcSymbol = cIndex.FindSymbol("Pick(char)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	AssertInt(16, pcSymbol->GetLocation(1)->iLine);
	AssertInt(0, pcSymbol->GetLocation(1)->uiFlags);
	pcSymbol = cIndex.FindSymbol("Pick(int)");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol->NumLocations());
	AssertInt(17, pcSymbol->GetLocation(1)->iLine);
	AssertInt(0, pcSymbol->GetLocation(1)->uiFlags);

	//pc->Get() inside Unknown(...) is still found, as is the one after it.
	pcSymbol = cIndex.FindSymbol("CFoo::Get() const");
	AssertNotNull(pcSymbol);
	AssertSize(3, pcSymbol->NumLocations());
	AssertInt(18, pcSymbol->GetLocation(1)->iLine);
	AssertInt(19, pcSymbol->GetLocation(2)->iLine);

	//c.miCount twice.
	pcSymbol = cIndex.FindSymbol("CFoo::miCount");
	AssertNotNull(pcSymbol);
	AssertSize(3, pcSymbol->NumLocations());

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Check of szSource, whose functions nothing calls.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCppSemanticPassCheck(const char* szSource)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;
	bool				bResult;

	cFile.Init("Queued.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	bResult = cPass.Check(&cTree);
	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Checking one function queues those it calls, a template's instance that
// isn't there yet among them, after the first drain of the queue: they are
// checked, and what is wrong in a plain function among them is found.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassQueued(void)
{
	AssertTrue(TestCppSemanticPassCheck(
		"template<class T> T Twice(T t) { return t + t; }\n"
		"inline int Second(int x) { return Twice(x); }\n"
		"inline int First(int x) { return Second(x); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"inline int Third(int x) { return x + giNotDeclared; }\n"
		"inline int Second(int x) { return Third(x); }\n"
		"inline int First(int x) { return Second(x); }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A variable's declaration is checked as it is compiled (CCPP65TypeChecker::
// CheckDeclared): what the compiler makes isn't an error here (an
// aggregate's default member initialiser that names an earlier member, an
// array of characters from a string in braces or as a member's value, a
// bool initialised directly with nullptr, a reference to an object made
// from a value, string literals for an array of char*), and what it
// refuses is (an object nothing can make, a reference with nothing to
// refer to).
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassDeclarations(void)
{
	AssertTrue(TestCppSemanticPassCheck("struct W { int a = 1; int b = a + 1; int c; };\nint F(void) { W w = { 10 }; return w.b; }\n"));
	AssertTrue(TestCppSemanticPassCheck("struct N { char sz[4]; int i; };\nint F(void) { char c[] = { \"xyz\" }; N n = { \"ab\", 3 }; return c[0] + n.i; }\n"));
	AssertTrue(TestCppSemanticPassCheck("int F(void) { bool b{nullptr}; bool c(nullptr); return b || c; }\n"));
	AssertTrue(TestCppSemanticPassCheck("struct S { int v; S(int a) : v(a) {} };\nint F(void) { const S& r = 4; return r.v; }\n"));
	AssertTrue(TestCppSemanticPassCheck("int F(void) { char* asz[] = { \"one\", \"two\" }; return asz[1][0]; }\n"));
	AssertFalse(TestCppSemanticPassCheck("struct S { int v; S(int a) : v(a) {} };\nint F(void) { S s; return s.v; }\n"));
	AssertFalse(TestCppSemanticPassCheck("struct S { int v; S(int a) : v(a) {} };\nint F(void) { S s(1, 2); return s.v; }\n"));
	AssertFalse(TestCppSemanticPassCheck("int F(void) { int& r; return 0; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Built without exceptions (the options' default), throw and try are
// refused as the compiler refuses them: a try block, and a function-try-
// block of a function or a constructor.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassExceptionsOff(void)
{
	AssertTrue(TestCppSemanticPassCheck("int F(int x) { if (x) { return 1; } return 0; }\n"));
	AssertFalse(TestCppSemanticPassCheck("int F(void) { throw 1; }\n"));
	AssertFalse(TestCppSemanticPassCheck("int F(void) { try { } catch (...) { } return 1; }\n"));
	AssertFalse(TestCppSemanticPassCheck("int F(void) try { return 1; } catch (...) { return 0; }\n"));
	AssertFalse(TestCppSemanticPassCheck("struct S { int v; S() try : v(1) { } catch (...) { } };\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer to a member function is two pointers wide, 16 bytes on the
// host: a value the compiler does, not an integer too wide for it
// (CCPPUnit::Supported).  An __int128 is still one.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassMemberPointers(void)
{
	AssertTrue(TestCppSemanticPassCheck(
		"struct C { int Twice(int a) { return a + a; } };\n"
		"typedef int (C::*CFunc)(int);\n"
		"int Call(C* pc, CFunc fOperation) { return (pc->*fOperation)(1); }\n"
		"int Pass(C* pc, CFunc fOperation) { CFunc fCopy = fOperation; return Call(pc, fCopy); }\n"
		"int F(void) { C c; return Pass(&c, &C::Twice); }\n"));
	AssertFalse(TestCppSemanticPassCheck("int F(void) { __int128 i = 1; return (int)i; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer to a class only declared isn't a pointer to its base: what it
// derives from isn't known until it is defined
// (W65InstructionCycleBuilder.h's forward declarations, which the trial
// check took and g++ doesn't).  Defined, it is; and a pointer to it is
// still a void*.  g++'s NULL, __null, is a null pointer constant: an
// argument a call is checked past (the factories' every BusCycle had it,
// so their conversions weren't looked at).
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassIncompleteBase(void)
{
	AssertFalse(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"struct D;\n"
		"D* Get(void);\n"
		"int Take(B* p) { return p->i; }\n"
		"int F(void) { return Take(Get()); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"struct D;\n"
		"D* Get(void);\n"
		"int Take(B* p, ...);\n"
		"int F(void) { return Take(Get(), 0); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"struct D;\n"
		"D* Get(void);\n"
		"int F(void) { B* p = Get(); return p->i; }\n"));
	AssertTrue(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"struct D : B { int j; };\n"
		"D* Get(void);\n"
		"int Take(B* p, ...);\n"
		"int F(void) { B* p = Get(); return Take(Get(), 0) + p->i; }\n"));
	AssertTrue(TestCppSemanticPassCheck(
		"struct D;\n"
		"D* Get(void);\n"
		"int Take(void* p);\n"
		"int Same(D* p);\n"
		"int F(void) { return Take(Get()) + Same(Get()); }\n"));
	AssertTrue(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"int Take(B* p, ...);\n"
		"int F(void) { B* p = __null; return Take(p, __null) + (p == __null); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"struct B { int i; };\n"
		"struct D;\n"
		"D* Get(void);\n"
		"int Take(B* p, ...);\n"
		"int F(void) { return Take(Get(), __null); }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A lambda's body is checked where the lambda is, whether or not anything
// calls it: what is wrong in it is found, a lambda in it too.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassLambdaBodies(void)
{
	AssertTrue(TestCppSemanticPassCheck(
		"int Take(int (*pf)(int)) { return pf(2); }\n"
		"int First(int x) { auto l = [x](int y) { int z = x + y; return z; }; return Take([](int v) { return v + 1; }) + l(1); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"int First(int x) { auto l = [x](int y) { return x + y + giNotDeclared; }; return 0; }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"int Take(int (*pf)(int)) { return pf(2); }\n"
		"int First(int x) { return Take([](int v) { return v + giNotDeclared; }); }\n"));
	AssertFalse(TestCppSemanticPassCheck(
		"int First(int x) { auto l = [x]() { auto m = [](int y) { return y + giNotDeclared; }; return 1; }; return 0; }\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// A kept check of szSource with szEnum taken as an enum class
// (CCPPSemanticPass::SetRecordedEnum; NULL for none): whether it checked
// without an error, and the kinds (CPPEC_, a digit each, in order of
// kind) of the casts recorded.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCppSemanticPassRecord(const char* szSource, const char* szEnum, CChars* pszKinds)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;
	size				i;
	uint8				uiKind;
	bool				bResult;

	cFile.Init("Recorded.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	cPass.SetRecordedEnum(szEnum);
	bResult = cPass.Check(&cTree, GetCPPHostTarget(), true);
	pszKinds->Clear();
	for (uiKind = CPPEC_TO_OTHER; uiKind <= CPPEC_INCREMENT; uiKind++)
	{
		for (i = 0; i < cPass.NumEnumCasts(); i++)
		{
			if (cPass.GetEnumCast(i)->uiKind == uiKind)
			{
				pszKinds->Append((char)('0' + uiKind));
			}
		}
	}
	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An enum checked as if it were an enum class, for the refactoring that
// makes it one: each place its value would be refused is recorded, not
// reported, and the check goes on, so what follows from a cast is found
// too.  Another enum that is an enum class is still refused.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassRecordedEnum(void)
{
	CChars	szKinds;

	szKinds.Init();

	//Nothing is asked about: an enum's value is an integer.
	AssertTrue(TestCppSemanticPassRecord("enum E { A, B };\nint F(E e) { int i = e; return i + (e + 1); }\n", NULL, &szKinds));
	AssertString("", szKinds.Text());

	//Given to an int, and added to.
	AssertTrue(TestCppSemanticPassRecord("enum E { A, B };\nint F(E e) { int i = e; return i + (e + 1); }\n", "E", &szKinds));
	AssertString("02", szKinds.Text());

	//A condition and a comparison with an integer; a cast, its own values and what a function of its type returns need nothing.
	AssertTrue(TestCppSemanticPassRecord("enum E { A, B };\nE G(int i) { E e = (E)i; if (e) { e = B; } return (e == 1) ? A : e; }\n", "E", &szKinds));
	AssertString("34", szKinds.Text());

	//Returned from a function of another type, and an integer returned as it.
	AssertTrue(TestCppSemanticPassRecord("enum E { A };\nint F(E e) { return e; }\nE G(int i) { return i; }\n", "E", &szKinds));
	AssertString("01", szKinds.Text());

	//Flags: each operator, and what the or gives is an int given to the enum only through its cast.
	AssertTrue(TestCppSemanticPassRecord("enum E { A = 1, B = 2 };\nint F(E e) { e = (E)(e | B); return e & A; }\n", "E", &szKinds));
	AssertString("22", szKinds.Text());

	//An argument for an int parameter still finds the function.
	AssertTrue(TestCppSemanticPassRecord("enum E { A };\nint G(int i) { return i; }\nint F(E e) { return G(e); }\n", "E", &szKinds));
	AssertString("0", szKinds.Text());

	//++ has no cast.
	AssertTrue(TestCppSemanticPassRecord("enum E { A, B };\nvoid F(E e) { e++; }\n", "E", &szKinds));
	AssertString("5", szKinds.Text());

	//An enum in a class, by its name with the class's.
	AssertTrue(TestCppSemanticPassRecord("class C { public: enum E { A }; };\nint F(C::E e) { return e + 1; }\n", "C::E", &szKinds));
	AssertString("2", szKinds.Text());

	//Another enum's value isn't recorded, and one that is an enum class is refused as it always is.
	AssertTrue(TestCppSemanticPassRecord("enum E { A };\nenum F { B };\nint G(F f) { return f + 1; }\n", "E", &szKinds));
	AssertString("", szKinds.Text());
	AssertFalse(TestCppSemanticPassRecord("enum class S { A };\nenum E { B };\nint F(S s, E e) { return (int)(s + e); }\n", "E", &szKinds));

	//What is wrong in an arm of ?: is said (it was typed quietly, and the error lost).
	AssertFalse(TestCppSemanticPassRecord("enum class S { A };\nint F(bool b) { return b ? (int)(S::A + 1) : 0; }\n", NULL, &szKinds));
	AssertTrue(TestCppSemanticPassRecord("enum class S { A };\nint F(bool b) { return b ? (int)S::A + 1 : 0; }\n", NULL, &szKinds));
	AssertTrue(TestCppSemanticPassRecord("enum E { A };\nint F(bool b) { return b ? A + 1 : 0; }\n", "E", &szKinds));
	AssertString("2", szKinds.Text());

	szKinds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A type a declaration names that nothing declares is an error of a
// check, whether or not what is declared is used: one declared further
// down, and one never declared, in a member function's parameter, a
// function's parameter and what it returns, a field, a variable, a base
// class and a member held by value.  A class declared ahead of where it
// is named isn't one, nor is a name in a template that only an instance
// has.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassUndeclaredTypes(void)
{
	//Declared further down.
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: int Use(CLater* pc); };\nclass CLater { public: int mi; };\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: int Use(CLater* pc); };\nclass CLater { public: int mi; };\nint CVat::Use(CLater* pc) { return pc->mi; }\n"));
	AssertFalse(TestCppSemanticPassCheck("int Use(CLater* pc);\nclass CLater { public: int mi; };\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: CLater* mpc; };\nclass CLater { public: int mi; };\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: int Use(void) { CLater c; return c.mi; } };\nclass CLater { public: int mi; };\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: CLater mc; };\nclass CLater { public: int mi; };\n"));

	//Never declared.
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: CNever* mpc; };\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: int Use(CNever* pc); };\n"));
	AssertFalse(TestCppSemanticPassCheck("int Use(CNever* pc);\n"));
	AssertFalse(TestCppSemanticPassCheck("CNever* Make(void);\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat { public: CNever* Make(void); };\n"));
	AssertFalse(TestCppSemanticPassCheck("CNever* gpc;\n"));
	AssertFalse(TestCppSemanticPassCheck("int Use(void) { CNever* pc; return 0; }\n"));
	AssertFalse(TestCppSemanticPassCheck("class CVat : public CNever { public: int mi; };\n"));

	//Declared first: by its definition, and ahead of it.
	AssertTrue(TestCppSemanticPassCheck("class CLater { public: int mi; };\nclass CVat { public: int Use(CLater* pc); CLater* Make(void); CLater mc; };\n"));
	AssertTrue(TestCppSemanticPassCheck("class CLater;\nclass CVat { public: int Use(CLater* pc); CLater* mpc; };\nCLater* Make(void);\nclass CLater { public: int mi; };\n"));
	AssertTrue(TestCppSemanticPassCheck("typedef int Unit;\nstruct SOrder { Unit iUnit; };\nUnit Count(Unit iFirst);\n"));

	//In a template a name may be an instance's: it isn't looked at.
	AssertTrue(TestCppSemanticPassCheck("template<class M> class CHolder { public: M* mp; typename M::SMark msMark; int Use(M* p); };\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// Check of szSource for the host, which nothing is generated for.
//
//////////////////////////////////////////////////////////////////////////
static bool TestCppSemanticPassHostCheck(const char* szSource)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;
	bool				bResult;

	cFile.Init("HostGlobals.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	bResult = cPass.Check(&cTree, GetCPPHostTarget(), true);
	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A global whose start up routine the IR front end writes is no error
// for the host, which has no back end to generate the routine with: a
// struct, or an array of structs, holding a string literal's or a
// variable's address (the tables of CppTokeniser.cpp and
// Punctuators.cpp), and one made by a call.  Each was "This global's
// construction or destruction uses C++ the IR front end doesn't support
// yet".  What is wrong in such an initialiser is still an error.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassHostGlobals(void)
{
	AssertTrue(TestCppSemanticPassHostCheck("struct SEntry { const char* szName; int iValue; };\nstatic SEntry gsOne = { \"one\", 1 };\n"));
	AssertTrue(TestCppSemanticPassHostCheck("struct SEntry { const char* szName; int iValue; };\nstatic SEntry gasTable[] = { { \"one\", 1 }, { \"two\", 2 } };\n"));
	AssertTrue(TestCppSemanticPassHostCheck("struct SPtr { const int* pi; };\nstatic int giValue;\nstatic SPtr gsPtr = { &giValue };\n"));
	AssertTrue(TestCppSemanticPassHostCheck("struct SOnly { const char* sz; };\nint Make(void);\nstatic int giMade = Make();\nstatic SOnly gsMade = { (const char*)0 + Make() };\n"));
	//A pointer to a member function has 16 bytes on a 64 bit host.
	AssertTrue(TestCppSemanticPassHostCheck("class C { public: bool Run(void); };\nstruct SPass { const char* szName; bool (C::*fRun)(void); };\nstatic const SPass gasPasses[] = { { \"one\", &C::Run } };\n"));
	AssertTrue(TestCppSemanticPassHostCheck("class CHeld { public: int mi; CHeld(int i) { mi = i; } ~CHeld() { mi = 0; } };\nstatic CHeld gcHeld(3);\n"));

	AssertFalse(TestCppSemanticPassHostCheck("struct SOnly { const char* sz; };\nstatic SOnly gsBad = { giNotDeclared };\n"));
	AssertFalse(TestCppSemanticPassHostCheck("struct SEntry { const char* szName; int iValue; };\nstatic SEntry gsWrong = { 5, \"five\" };\n"));
}


//////////////////////////////////////////////////////////////////////////
//
// The host's C++ checks without errors: calling conventions in
// declarators (void* __cdecl f()), its compiler's builtins and intrinsics
// (__builtin_va_arg(ap, T) is a T), and its 8 byte pointers and size_t.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassHost(void)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;

	cFile.Init("Host.cpp", NULL, false);
	cFile.SetContents("\
typedef __builtin_va_list va_list;\n\
void* __cdecl Copy(void* pvDest, const void* pvSource, unsigned long long uiSize);\n\
int __stdcall Sum(int iCount, ...)\n\
{\n\
	va_list	ap;\n\
	int		iTotal;\n\
\n\
	iTotal = 0;\n\
	__builtin_va_start(ap, iCount);\n\
	iTotal += __builtin_va_arg(ap, int);\n\
	__builtin_va_end(ap);\n\
	return iTotal;\n\
}\n\
void Use(char* sz, char* szOther)\n\
{\n\
	static_assert(sizeof(sz) == 8, \"8 byte pointers\");\n\
	unsigned long long	uiSize;\n\
\n\
	uiSize = sizeof(sz);\n\
	Copy(sz, szOther, uiSize);\n\
	__debugbreak();\n\
	Sum(2, 1, 2);\n\
}\n");
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	AssertTrue(cPass.Check(&cTree));
	AssertString("", cPass.GetErrors()->Text());
	AssertTrue(cPass.NumResolved() >= 2);
	cPass.Kill();

	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// iCount enumerators named szPrefix0, szPrefix1 ..., the first 1 and each
// after it the one before plus one, as urlmon.h's tagBINDSTATUS's are.
//
//////////////////////////////////////////////////////////////////////////
void TestCppChainedEnumerators(CChars* pszDest, const char* szPrefix, int iCount)
{
	int	i;

	pszDest->Append("\t");
	pszDest->Append(szPrefix);
	pszDest->Append("0 = 1,\n");
	for (i = 1; i < iCount; i++)
	{
		pszDest->Append("\t");
		pszDest->Append(szPrefix);
		pszDest->Append(i);
		pszDest->Append(" = ( ");
		pszDest->Append(szPrefix);
		pszDest->Append(i - 1);
		pszDest->Append(" + 1 ) ,\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The source of an enum whose 78 enumerators are each the one before plus
// one, as urlmon.h's tagBINDSTATUS's are, and of a function with a
// parameter of it (declaring it works out the enum's underlying type).
// szMain is appended after it.
//
//////////////////////////////////////////////////////////////////////////
void TestCppEnumeratorChainSource(CChars* pszDest, const char* szMain)
{
	pszDest->Append("typedef enum tagSTATUS\n{\n");
	TestCppChainedEnumerators(pszDest, "STATUS_", 78);
	pszDest->Append("} STATUS;\n");
	pszDest->Append("enum EMixed { MIXED_A = 5, MIXED_B, MIXED_C = MIXED_B + 10, MIXED_D };\n");
	pszDest->Append("int Status(STATUS eStatus) { return eStatus; }\n");
	pszDest->Append(szMain);
}


//////////////////////////////////////////////////////////////////////////
//
// The enum of chained enumerators is checked in a moment: an enumerator's
// value doesn't work out the values of those before it again, which
// doubled the work with each (TestCPP65IREnumeratorChain has the values).
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassEnumeratorChain(void)
{
	CChars	szSource;

	szSource.Init();
	TestCppEnumeratorChainSource(&szSource, "inline int Last(void) { return Status(STATUS_77); }\n");
	AssertTrue(TestCppSemanticPassCheck(szSource.Text()));
	szSource.Kill();

	//Each value given is folded once, and the chain one fold deep, however long it is.
	szSource.Init();
	szSource.Append("enum ELong\n{\n");
	TestCppChainedEnumerators(&szSource, "LONG_", 1000);
	szSource.Append("};\ninline int Last(void) { return LONG_999; }\n");
	AssertTrue(TestCppSemanticPassCheck(szSource.Text()));
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class whose name a macro makes, as BaseLib's ARRAY_BLOCK made
// CArrayBlock and, included again, CArrayLargeBlock, is defined where the
// macro was used (flagged CPPIF_MACRO), so Go to Class and Go to
// Definition find it.  Names a macro body only uses aren't references.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMacroNames(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	cIndex.Init();
	IndexText(&cIndex, "M.cpp", "\
#define ARRAY_BLOCK CArrayBlock\n\
#define MAKE_COUNT(n) int n(void)\n\
class ARRAY_BLOCK\n\
{\n\
public:\n\
	MAKE_COUNT(Count);\n\
};\n\
#undef ARRAY_BLOCK\n\
#define ARRAY_BLOCK CArrayLargeBlock\n\
class ARRAY_BLOCK\n\
{\n\
};\n\
CArrayBlock gcBlock;\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
#ARRAY_BLOCK\n\
  M.cpp:1:9 definition\n\
  M.cpp:3:7 reference\n\
  M.cpp:8:8 reference\n\
  M.cpp:9:9 definition\n\
  M.cpp:10:7 reference\n\
#MAKE_COUNT\n\
  M.cpp:2:9 definition\n\
  M.cpp:6:2 reference\n\
CArrayBlock\n\
  M.cpp:3:7 definition macro\n\
  M.cpp:13:1 reference\n\
CArrayBlock::Count()\n\
  M.cpp:6:13 declaration\n\
CArrayLargeBlock\n\
  M.cpp:10:7 definition macro\n\
gcBlock\n\
  M.cpp:13:13 declaration\n\
", sz.Text());
	sz.Kill();

	pcSymbol = cIndex.FindSymbol("CArrayBlock");
	AssertNotNull(pcSymbol);
	psLocation = pcSymbol ? pcSymbol->GetDefinition() : NULL;
	AssertNotNull(psLocation);
	if (psLocation)
	{
		AssertInt(2, psLocation->iLine);
		AssertInt(6, psLocation->iColumn);
		AssertInt(11, psLocation->iLength);
		AssertInt(CPPIF_MACRO, psLocation->uiFlags);
	}
	pcSymbol = cIndex.FindSymbol("CArrayLargeBlock");
	AssertNotNull(pcSymbol);
	psLocation = pcSymbol ? pcSymbol->GetDefinition() : NULL;
	AssertNotNull(psLocation);
	if (psLocation)
	{
		AssertInt(9, psLocation->iLine);
		AssertInt(6, psLocation->iColumn);
		AssertInt(CPPIF_MACRO, psLocation->uiFlags);
	}

	//The text written there is the macro's name: the macro comes first at the place.
	AssertTrue(cIndex.FindSymbolAt(cIndex.GetFileName(0), 2, 8) == cIndex.FindSymbol("#ARRAY_BLOCK"));

	cIndex.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// Every place a macro's name is written is a place of "#NAME": the
// #define a definition, the rest references with their usage type.  A
// use in another macro's body is placed once, however often that macro
// is expanded; a pasted name is placed at the use that made it.
//
//////////////////////////////////////////////////////////////////////////
static const char* gaszMacroUsages[] = {"other", "use", "test", "undef"};
void TestCppIndexMacroPlaces(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;

	cIndex.Init();
	IndexText(&cIndex, "P.cpp", "\
#define SIZE 4\n\
#define TWICE (SIZE * 2)\n\
#ifdef SIZE\n\
int	gaiOne[TWICE];\n\
#endif\n\
#if defined(SIZE)\n\
int	gaiTwo[TWICE];\n\
#endif\n\
#undef SIZE\n");

	pcSymbol = cIndex.FindSymbol("#SIZE");
	AssertNotNull(pcSymbol);
	sz.Init();
	if (pcSymbol)
	{
		for (i = 0; i < pcSymbol->masLocations.NumElements(); i++)
		{
			psLocation = pcSymbol->masLocations.Get(i);
			sz.Append(psLocation->iLine + 1);
			sz.Append(':');
			sz.Append(psLocation->iColumn + 1);
			sz.Append(' ');
			sz.Append(psLocation->uiRole == CPPIR_Definition ? "definition" : "reference");
			sz.Append(' ');
			sz.Append(gaszMacroUsages[(psLocation->uiUsage >= CPPUT_MacroUse) ? psLocation->uiUsage - CPPUT_MacroUse + 1 : 0]);
			sz.Append(" length ");
			sz.Append(psLocation->iLength);
			sz.Append(" in ");
			sz.Append(psLocation->iContainer);
			sz.AppendNewLine();
		}
	}
	AssertString("\
1:9 definition other length 4 in -1\n\
2:16 reference use length 4 in -1\n\
3:8 reference test length 4 in -1\n\
6:13 reference test length 4 in -1\n\
9:8 reference undef length 4 in -1\n\
", sz.Text());
	sz.Kill();

	pcSymbol = cIndex.FindSymbol("#TWICE");
	AssertNotNull(pcSymbol);
	AssertSize(3, pcSymbol ? pcSymbol->masLocations.NumElements() : 0);
	AssertTrue(cIndex.FindSymbolAt(cIndex.GetFileName(0), 3, 12) == pcSymbol);
	cIndex.Kill();

	//A name made by ## pasting is placed at the use that made it, as made by a macro; the use itself comes first there.
	cIndex.Init();
	IndexText(&cIndex, "Q.cpp", "\
#define CAT(a, b) a ## b\n\
#define AB 4\n\
int giCat = CAT(A, B);\n");
	pcSymbol = cIndex.FindSymbol("#AB");
	AssertNotNull(pcSymbol);
	AssertSize(2, pcSymbol ? pcSymbol->masLocations.NumElements() : 0);
	psLocation = pcSymbol ? pcSymbol->masLocations.Get(1) : NULL;
	AssertNotNull(psLocation);
	if (psLocation)
	{
		AssertInt(2, psLocation->iLine);
		AssertInt(12, psLocation->iColumn);
		AssertInt(3, psLocation->iLength);
		AssertInt(CPPIF_MACRO, psLocation->uiFlags);
		AssertInt(CPPUT_MacroUse, psLocation->uiUsage);
	}
	AssertTrue(cIndex.FindSymbolAt(cIndex.GetFileName(0), 2, 13) == cIndex.FindSymbol("#CAT"));
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function or variable declared inside extern "C" (braced or not, in a
// namespace too) is flagged CPPIF_C_LINKAGE where it is declared: its
// label is only its name.  Not extern "C++", a class's members, or the
// definition outside it.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexCLinkage(void)
{
	CCPPIndex			cIndex;
	CChars				sz;

	cIndex.Init();
	IndexText(&cIndex, "L.cpp", "\
namespace NOs\n\
{\n\
	extern \"C\"\n\
	{\n\
		int Read(char* sz);\n\
		extern int giCount;\n\
		struct SFile\n\
		{\n\
			void Close(void);\n\
		};\n\
	}\n\
	extern \"C\" void Write(int i);\n\
	extern \"C++\" void Seek(int i);\n\
	void Tell(void);\n\
}\n\
int NOs::Read(char* sz) { return NOs::giCount; }\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
NOs\n\
  L.cpp:1:11 declaration\n\
  L.cpp:16:5 reference\n\
  L.cpp:16:34 reference\n\
NOs::Read(char*)\n\
  L.cpp:5:7 declaration extern-C\n\
  L.cpp:16:10 definition\n\
@L.cpp:5:12:sz\n\
  L.cpp:5:18 declaration\n\
NOs::giCount\n\
  L.cpp:6:14 declaration extern-C\n\
  L.cpp:16:39 reference\n\
NOs::SFile\n\
  L.cpp:7:10 definition\n\
NOs::SFile::Close()\n\
  L.cpp:9:9 declaration\n\
NOs::Write(int)\n\
  L.cpp:12:18 declaration extern-C\n\
@L.cpp:12:24:i\n\
  L.cpp:12:28 declaration\n\
NOs::Seek(int)\n\
  L.cpp:13:20 declaration\n\
@L.cpp:13:25:i\n\
  L.cpp:13:29 declaration\n\
NOs::Tell()\n\
  L.cpp:14:7 declaration\n\
@L.cpp:16:15:sz\n\
  L.cpp:16:21 declaration\n\
", sz.Text());
	sz.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A free function declared static, or in an unnamed namespace, is flagged
// CPPIF_INTERNAL where it is declared and defined: only its own unit can
// call it.  Not a static member, a member of a class in an unnamed
// namespace, a static variable or an extern function.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexInternalLinkage(void)
{
	CCPPIndex			cIndex;
	CChars				sz;

	cIndex.Init();
	IndexText(&cIndex, "I.cpp", "\
static int Count(void);\n\
static int Count(void) { return 1; }\n\
namespace\n\
{\n\
	void Hidden(void) {}\n\
	struct SLocal { void Run(void) {} };\n\
}\n\
struct SShared { static void Make(void); };\n\
void SShared::Make(void) { Hidden(); }\n\
static int giTotal;\n\
int Open(void) { return Count() + giTotal; }\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
Count()\n\
  I.cpp:1:12 declaration internal\n\
  I.cpp:2:12 definition internal\n\
  I.cpp:11:25 reference\n\
(anonymous)::Hidden()\n\
  I.cpp:5:7 definition internal\n\
  I.cpp:9:28 reference\n\
(anonymous)::SLocal\n\
  I.cpp:6:9 definition\n\
(anonymous)::SLocal::Run()\n\
  I.cpp:6:23 definition\n\
SShared\n\
  I.cpp:8:8 definition\n\
  I.cpp:9:6 reference\n\
SShared::Make()\n\
  I.cpp:8:30 declaration\n\
  I.cpp:9:15 definition\n\
giTotal\n\
  I.cpp:10:12 declaration\n\
  I.cpp:11:35 reference\n\
Open()\n\
  I.cpp:11:5 definition\n\
", sz.Text());
	sz.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's private member is flagged CPPIF_PRIVATE where its class
// declares it: a class's members before an access specifier, and those
// after private:.  Not a struct's, a public or protected one, a friend,
// its out-of-class definition or a local.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexPrivateMember(void)
{
	CCPPIndex			cIndex;
	CChars				sz;

	cIndex.Init();
	IndexText(&cIndex, "P.cpp", "\
class CBox\n\
{\n\
	int		msSize;\n\
	void	Grow(void);\n\
public:\n\
	int		Size(void) { return msSize; }\n\
	friend void Swap(CBox* pc);\n\
protected:\n\
	int		miKept;\n\
private:\n\
	static int	siBoxes;\n\
	void	Shrink(void) { int i; i = 0; }\n\
};\n\
struct SBox { int i; };\n\
void CBox::Grow(void) { msSize++; }\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
CBox\n\
  P.cpp:1:7 definition\n\
  P.cpp:7:19 reference\n\
  P.cpp:15:6 reference\n\
CBox::msSize\n\
  P.cpp:3:7 declaration private\n\
  P.cpp:6:27 reference\n\
  P.cpp:15:25 reference\n\
CBox::Grow()\n\
  P.cpp:4:7 declaration private\n\
  P.cpp:15:12 definition\n\
CBox::Size()\n\
  P.cpp:6:7 definition\n\
@P.cpp:7:19:pc\n\
  P.cpp:7:25 declaration\n\
CBox::miKept\n\
  P.cpp:9:7 declaration\n\
CBox::siBoxes\n\
  P.cpp:11:13 declaration private\n\
CBox::Shrink()\n\
  P.cpp:12:7 definition private\n\
@P.cpp:12:26:i\n\
  P.cpp:12:26 declaration\n\
  P.cpp:12:29 reference\n\
SBox\n\
  P.cpp:14:8 definition\n\
SBox::i\n\
  P.cpp:14:19 declaration\n\
", sz.Text());
	sz.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A write whose expression's value is used is flagged CPPIF_WRITE_READ:
// an increment in a condition, an assignment compared.  Not one that is a
// statement of its own, a for's increment or a comma's left side.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexWriteRead(void)
{
	CCPPIndex			cIndex;
	CChars				sz;

	cIndex.Init();
	IndexText(&cIndex, "W.cpp", "\
int Next(void);\n\
int Count(void)\n\
{\n\
	int i;\n\
	int c;\n\
	int j;\n\
	i = 0;\n\
	if (i++ > 3) { return 1; }\n\
	while ((c = Next()) != 0) { }\n\
	for (j = 0; j < 3; j++, i--) { }\n\
	return 0;\n\
}\n");

	sz.Init();
	cIndex.Print(&sz);
	AssertString("\
Next()\n\
  W.cpp:1:5 declaration\n\
  W.cpp:9:14 reference\n\
Count()\n\
  W.cpp:2:5 definition\n\
@W.cpp:4:6:i\n\
  W.cpp:4:6 declaration\n\
  W.cpp:7:2 reference\n\
  W.cpp:8:6 reference write-read\n\
  W.cpp:10:26 reference\n\
@W.cpp:5:6:c\n\
  W.cpp:5:6 declaration\n\
  W.cpp:9:10 reference write-read\n\
@W.cpp:6:6:j\n\
  W.cpp:6:6 declaration\n\
  W.cpp:10:7 reference\n\
  W.cpp:10:14 reference\n\
  W.cpp:10:21 reference\n\
", sz.Text());
	sz.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each place records the class or function definition it is in, where
// Find Usages groups it: a member declared in its class, used in a member
// function and in a free function.
//
//////////////////////////////////////////////////////////////////////////
static char* GetCppIndexContainer(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation)
{
	if (psLocation->iContainer < 0)
	{
		return (char*)"";
	}
	return pcIndex->GetSymbol((size)psLocation->iContainer)->mszKey.Text();
}


static CCPPIndexSymbol* FindCppIndexSymbolStarting(CCPPIndex* pcIndex, const char* szStart)
{
	size	i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (pcIndex->GetSymbol(i)->mszKey.StartsWith(szStart))
		{
			return pcIndex->GetSymbol(i);
		}
	}
	return NULL;
}


//What the declaration of the symbol of a key is in.
static void TestCppIndexContainer(const char* szContainer, CCPPIndex* pcIndex, const char* szKey)
{
	CCPPIndexSymbol*	pcSymbol;

	pcSymbol = FindCppIndexSymbolStarting(pcIndex, szKey);
	AssertNotNull(pcSymbol);
	if (pcSymbol)
	{
		AssertString(szContainer, GetCppIndexContainer(pcIndex, pcSymbol->GetDeclaration()));
	}
}


void TestCppIndexContainers(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;

	cIndex.Init();
	IndexText(&cIndex, "C.cpp", "\
class CFoo\n\
{\n\
public:\n\
	int		miCount;\n\
	void	Init(void);\n\
};\n\
void CFoo::Init(void)\n\
{\n\
	miCount = 0;\n\
}\n\
int Use(CFoo* pc)\n\
{\n\
	return pc->miCount;\n\
}\n\
int giTotal;\n", true);

	pcSymbol = cIndex.FindSymbol("CFoo::miCount");
	AssertNotNull(pcSymbol);
	if (pcSymbol)
	{
		AssertSize(3, pcSymbol->NumLocations());
		AssertString("CFoo", GetCppIndexContainer(&cIndex, pcSymbol->GetLocation(0)));
		AssertString("CFoo::Init()", GetCppIndexContainer(&cIndex, pcSymbol->GetLocation(1)));
		AssertString("Use(CFoo*)", GetCppIndexContainer(&cIndex, pcSymbol->GetLocation(2)));
	}
	pcSymbol = cIndex.FindSymbol("giTotal");
	AssertNotNull(pcSymbol);
	if (pcSymbol)
	{
		AssertString("", GetCppIndexContainer(&cIndex, pcSymbol->GetLocation(0)));
	}
	cIndex.Kill();

	//A function's own parameters are in it: not those of a function's type or declaration written there, or a lambda's.
	cIndex.Init();
	IndexText(&cIndex, "P.cpp", "\
int Call(int i, int (*pf)(int j))\n\
{\n\
	int (*pfOwn)(int k) = pf;\n\
	auto cAdd = [](int l) { return l + 1; };\n\
	return pfOwn(i) + cAdd(i);\n\
}\n", true);
	TestCppIndexContainer("Call(int, int(*)(int))", &cIndex, "@P.cpp:1:10:i");
	TestCppIndexContainer("Call(int, int(*)(int))", &cIndex, "@P.cpp:1:17:pf");
	TestCppIndexContainer("", &cIndex, "@P.cpp:1:27:j");
	TestCppIndexContainer("", &cIndex, "@P.cpp:3:15:k");
	TestCppIndexContainer("", &cIndex, "@P.cpp:4:17:l");
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each place says how it uses its symbol, as Find Usages groups them: the
// declaration a type is named in (a field's, a parameter's, a local's, a
// global's, a function's, a typedef's, a base class), a type in an
// expression, and a variable read, written or a function called.
//
//////////////////////////////////////////////////////////////////////////
//The usage type of the uiNth place (by column) on iLine of a symbol, -1 if it has none there.
static int GetCppIndexUsage(CCPPIndexSymbol* pcSymbol, int iLine, size uiNth)
{
	size				i;
	size				uiFound;
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psBest;
	int					iAfter;

	if (pcSymbol == NULL)
	{
		return -1;
	}
	iAfter = -1;
	psBest = NULL;
	for (uiFound = 0; uiFound <= uiNth; uiFound++)
	{
		psBest = NULL;
		for (i = 0; i < pcSymbol->NumLocations(); i++)
		{
			psLocation = pcSymbol->GetLocation(i);
			if ((psLocation->iLine == iLine) && (psLocation->iColumn > iAfter) && ((psBest == NULL) || (psLocation->iColumn < psBest->iColumn)))
			{
				psBest = psLocation;
			}
		}
		if (psBest == NULL)
		{
			return -1;
		}
		iAfter = psBest->iColumn;
	}
	return psBest->uiUsage;
}


//////////////////////////////////////////////////////////////////////////
//
// The semantic pass keeps what a build would warn of apart from what it
// can't compile: an override not declared override is a warning, a name
// not declared an error.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexSemanticPassWarnings(void)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;

	cFile.Init("Dir/Warned.cpp", NULL, false);
	cFile.SetContents("\
class CBase\n\
{\n\
public:\n\
	virtual int	Get(void) { return 1; }\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	int	Get(void) { return 2; }\n\
};\n\
int Missing(void) { return giMissing; }\n");
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	AssertFalse(cPass.Check(&cTree));
	AssertSize(1, cPass.GetWarnings()->NumErrors());
	AssertTrue(strstr(cPass.GetWarnings()->Text(), "Warned.cpp (9, 6): ") != NULL);
	AssertTrue(strstr(cPass.GetWarnings()->Text(), "isn't declared override") != NULL);
	AssertSize(1, cPass.GetErrors()->NumErrors());
	AssertTrue(strstr(cPass.GetErrors()->Text(), "Warned.cpp (11, ") != NULL);
	AssertTrue(strstr(cPass.GetErrors()->Text(), "isn't declared override") == NULL);
	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();

	//Preprocessed with errors naming files by their full paths, the check's do too.
	cPreprocessor.Init(NULL);
	cPreprocessor.SetFullPathErrors(true);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();
	cPass.Init();
	AssertFalse(cPass.Check(&cTree));
	AssertTrue(strstr(cPass.GetWarnings()->Text(), "Dir/Warned.cpp (9, 6): ") != NULL);
	AssertTrue(strstr(cPass.GetErrors()->Text(), "Dir/Warned.cpp (11, ") != NULL);
	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flags of pcSymbol's first place on iLine (0 based), 0xFFFF if it
// has none there.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetCppIndexFlags(CCPPIndexSymbol* pcSymbol, int iLine)
{
	size				i;
	SCPPIndexLocation*	psLocation;

	for (i = 0; pcSymbol && (i < pcSymbol->NumLocations()); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (psLocation->iLine == iLine)
		{
			return psLocation->uiFlags;
		}
	}
	return 0xFFFF;
}


//////////////////////////////////////////////////////////////////////////
//
// A typedef's and an alias's declarations are marked CPPIF_TYPEDEF, a
// flag past the first eight; a class's and the names' uses aren't.  A
// place is still 24 bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexTypedefFlag(void)
{
	CCPPIndex	cIndex;

	AssertSize(24, sizeof(SCPPIndexLocation));
	cIndex.Init();
	IndexText(&cIndex, "T.cpp", "\
class CFoo { };\n\
typedef CFoo CBar;\n\
using CBaz = CFoo;\n\
template<class T> using TList = T*;\n\
CBar gcBar;\n\
CBaz gcBaz;\n\
TList<CFoo> gpcList;\n", true);

	AssertTrue((GetCppIndexFlags(cIndex.FindSymbol("CBar"), 1) & CPPIF_TYPEDEF) != 0);
	AssertTrue((GetCppIndexFlags(cIndex.FindSymbol("CBaz"), 2) & CPPIF_TYPEDEF) != 0);
	AssertTrue((GetCppIndexFlags(cIndex.FindSymbol("TList"), 3) & CPPIF_TYPEDEF) != 0);
	AssertInt(0, GetCppIndexFlags(cIndex.FindSymbol("CFoo"), 0) & CPPIF_TYPEDEF);
	AssertInt(0, GetCppIndexFlags(cIndex.FindSymbol("CBar"), 4) & CPPIF_TYPEDEF);
	AssertInt(0, GetCppIndexFlags(cIndex.FindSymbol("CBaz"), 5) & CPPIF_TYPEDEF);
	AssertInt(0, GetCppIndexFlags(cIndex.FindSymbol("TList"), 6) & CPPIF_TYPEDEF);
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexUsageTypes(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcFoo;
	CCPPIndexSymbol*	pcCount;

	cIndex.Init();
	IndexText(&cIndex, "U.cpp", "\
class CBase { };\n\
class CFoo : public CBase\n\
{\n\
public:\n\
	CFoo*	mpcNext;\n\
	int		miCount;\n\
	CFoo(int i);\n\
	CFoo*	Get(CFoo* pc);\n\
};\n\
typedef CFoo* PFoo;\n\
CFoo	gcFoo(1);\n\
CFoo::CFoo(int i) : miCount(i)\n\
{\n\
}\n\
CFoo* CFoo::Get(CFoo* pc)\n\
{\n\
	CFoo*	pcLocal;\n\
	pcLocal = (CFoo*)pc;\n\
	miCount++;\n\
	miCount = miCount + 1;\n\
	Get(pcLocal);\n\
	return pcLocal;\n\
}\n", true);

	AssertInt(CPPUT_BaseClass, GetCppIndexUsage(cIndex.FindSymbol("CBase"), 1, 0));

	pcFoo = cIndex.FindSymbol("CFoo");
	AssertNotNull(pcFoo);
	AssertInt(CPPUT_Field, GetCppIndexUsage(pcFoo, 4, 0));
	AssertInt(CPPUT_Function, GetCppIndexUsage(pcFoo, 7, 0));
	AssertInt(CPPUT_Parameter, GetCppIndexUsage(pcFoo, 7, 1));
	AssertInt(CPPUT_Alias, GetCppIndexUsage(pcFoo, 9, 0));
	AssertInt(CPPUT_Global, GetCppIndexUsage(pcFoo, 10, 0));
	AssertInt(CPPUT_Function, GetCppIndexUsage(pcFoo, 14, 0));
	AssertInt(CPPUT_Function, GetCppIndexUsage(pcFoo, 14, 1));
	AssertInt(CPPUT_Parameter, GetCppIndexUsage(pcFoo, 14, 2));
	AssertInt(CPPUT_Local, GetCppIndexUsage(pcFoo, 16, 0));
	AssertInt(CPPUT_TypeInExpression, GetCppIndexUsage(pcFoo, 17, 0));

	pcCount = cIndex.FindSymbol("CFoo::miCount");
	AssertNotNull(pcCount);
	AssertInt(CPPUT_Write, GetCppIndexUsage(pcCount, 11, 0));
	AssertInt(CPPUT_Write, GetCppIndexUsage(pcCount, 18, 0));
	AssertInt(CPPUT_Write, GetCppIndexUsage(pcCount, 19, 0));
	AssertInt(CPPUT_Read, GetCppIndexUsage(pcCount, 19, 1));

	AssertInt(CPPUT_Call, GetCppIndexUsage(FindCppIndexSymbolStarting(&cIndex, "CFoo::Get("), 20, 0));
	cIndex.Kill();

	//A class in a template's arguments, however deep and whatever it is in: a variable's type, a base class, a typedef,
	//a function template's call, sizeof; and as a type parameter's default.  The class beside them is used as itself.
	cIndex.Init();
	IndexText(&cIndex, "T.cpp", "\
class CFoo { public: int miX; };\n\
template<class M> class CHolder { public: M* mp; };\n\
template<class M> M* New(void) { return 0; }\n\
template<class M = CFoo> class CDefault { };\n\
CHolder<CFoo> gcHolder;\n\
CHolder<CHolder<CFoo> > gcNested;\n\
class CDerived : public CHolder<CFoo> { };\n\
typedef CHolder<CFoo> HFoo;\n\
int F(void) { CFoo* p = New<CFoo>(); CHolder<CFoo*> c; return (int)sizeof(CHolder<CFoo>); }\n", true);

	pcFoo = cIndex.FindSymbol("CFoo");
	AssertNotNull(pcFoo);
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 3, 0));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 4, 0));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 5, 0));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 6, 0));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 7, 0));
	AssertInt(CPPUT_Local, GetCppIndexUsage(pcFoo, 8, 0));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 8, 1));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 8, 2));
	AssertInt(CPPUT_TemplateArgument, GetCppIndexUsage(pcFoo, 8, 3));
	AssertInt(CPPUT_Global, GetCppIndexUsage(cIndex.FindSymbol("CHolder"), 4, 0));
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The overrides of a virtual member function are the functions with its
// name and parameters up and down its class's hierarchy, siblings too,
// whichever unit (and whichever class of them) said virtual or override.
// A function no class made virtual has none, and neither has one in an
// unrelated class.
//
//////////////////////////////////////////////////////////////////////////
static size CountCppIndexOverrides(CCPPIndex* pcIndex, const char* szKey)
{
	CArrayInt			aiOverrides;
	CCPPIndexSymbol*	pcSymbol;
	size				uiCount;

	pcSymbol = pcIndex->FindSymbol(szKey);
	AssertNotNull(pcSymbol);
	if (pcSymbol == NULL)
	{
		return 0;
	}
	aiOverrides.Init();
	uiCount = pcIndex->FindOverrides(pcSymbol, &aiOverrides) ? aiOverrides.NumElements() : 0;
	aiOverrides.Kill();
	return uiCount;
}


void TestCppIndexOverrides(void)
{
	CCPPIndex	cIndex;

	cIndex.Init();
	IndexText(&cIndex, "Base.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
	void			Run(char c);\n\
	void			Plain(void);\n\
};\n\
class CMiddle : public CBase\n\
{\n\
public:\n\
	void	Run(int i) override;\n\
	void	Plain(void);\n\
};\n\
class CSibling : public CBase\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n\
class COther\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
};\n");

	IndexText(&cIndex, "Leaf.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
	void			Run(char c);\n\
	void			Plain(void);\n\
};\n\
class CMiddle : public CBase\n\
{\n\
public:\n\
	void	Run(int i) override;\n\
	void	Plain(void);\n\
};\n\
class CLeaf : public CMiddle\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n\
void CLeaf::Run(int i)\n\
{\n\
}\n");

	AssertSize(4, CountCppIndexOverrides(&cIndex, "CLeaf::Run(int)"));
	AssertSize(4, CountCppIndexOverrides(&cIndex, "CBase::Run(int)"));
	AssertSize(4, CountCppIndexOverrides(&cIndex, "CSibling::Run(int)"));
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CBase::Run(char)"));
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CMiddle::Plain()"));
	AssertSize(0, CountCppIndexOverrides(&cIndex, "COther::Run(int)"));
	cIndex.Kill();

	//override and final say a function overrides a virtual one; with none virtual they override nothing (an error),
	//so nothing in the family overrides anything.  With the base's virtual the same family does.
	cIndex.Init();
	IndexText(&cIndex, "Claimed.cpp", "\
class CBase\n\
{\n\
public:\n\
	bool	IsThing(void) const;\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	bool	IsThing(void) const override;\n\
};\n\
class CFinal : public CBase\n\
{\n\
public:\n\
	bool	IsThing(void) const final;\n\
};\n");
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CBase::IsThing() const"));
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CDerived::IsThing() const"));
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CFinal::IsThing() const"));
	cIndex.Kill();

	cIndex.Init();
	IndexText(&cIndex, "Virtual.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual bool	IsThing(void) const;\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	bool	IsThing(void) const override;\n\
};\n\
class CFinal : public CBase\n\
{\n\
public:\n\
	bool	IsThing(void) const final;\n\
};\n");
	AssertSize(3, CountCppIndexOverrides(&cIndex, "CBase::IsThing() const"));
	AssertSize(3, CountCppIndexOverrides(&cIndex, "CDerived::IsThing() const"));
	AssertSize(3, CountCppIndexOverrides(&cIndex, "CFinal::IsThing() const"));
	cIndex.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// AnyBase asks its test of a class and each class above it, however far
// up and down whichever line of bases; IsDerivedFrom is true of the class
// itself and its bases, not of a class beside or below it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCppIndexKeyTest(CCPPIndexSymbol* pcClass, const void* szKey)
{
	return pcClass->mszKey.Equals((const char*)szKey);
}


void TestCppIndexAnyBase(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcLeaf;
	CCPPIndexSymbol*	pcRoot;
	CCPPIndexSymbol*	pcMixin;
	CCPPIndexSymbol*	pcOther;

	cIndex.Init();
	IndexText(&cIndex, "Bases.cpp", "\
class CRoot {};\n\
class CMixin {};\n\
class CMiddle : public CRoot {};\n\
class CLeaf : public CMiddle, public CMixin {};\n\
class COther {};\n");
	pcLeaf = cIndex.FindSymbol("CLeaf");
	pcRoot = cIndex.FindSymbol("CRoot");
	pcMixin = cIndex.FindSymbol("CMixin");
	pcOther = cIndex.FindSymbol("COther");
	AssertNotNull(pcLeaf);
	AssertNotNull(pcRoot);
	AssertNotNull(pcMixin);
	AssertNotNull(pcOther);
	if (pcLeaf && pcRoot && pcMixin && pcOther)
	{
		AssertTrue(cIndex.AnyBase(pcLeaf, IsCppIndexKeyTest, "CRoot"));
		AssertTrue(cIndex.AnyBase(pcLeaf, IsCppIndexKeyTest, "CMixin"));
		AssertTrue(cIndex.AnyBase(pcLeaf, IsCppIndexKeyTest, "CLeaf"));
		AssertFalse(cIndex.AnyBase(pcLeaf, IsCppIndexKeyTest, "COther"));
		AssertFalse(cIndex.AnyBase(pcRoot, IsCppIndexKeyTest, "CLeaf"));
		AssertTrue(cIndex.IsDerivedFrom(pcLeaf, pcRoot));
		AssertTrue(cIndex.IsDerivedFrom(pcLeaf, pcMixin));
		AssertTrue(cIndex.IsDerivedFrom(pcRoot, pcRoot));
		AssertFalse(cIndex.IsDerivedFrom(pcRoot, pcLeaf));
		AssertFalse(cIndex.IsDerivedFrom(pcLeaf, pcOther));
	}
	cIndex.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// A file that changed is forgotten and indexed again: its old places go,
// the other files' stay, and its new ones are found.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexRemoveFile(void)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", "\
int giCount;\n\
int Get(void)\n\
{\n\
	return giCount;\n\
}\n");
	IndexText(&cIndex, "B.cpp", "\
extern int giCount;\n\
int Twice(void)\n\
{\n\
	return giCount + giCount;\n\
}\n");
	pcSymbol = cIndex.FindSymbol("giCount");
	AssertNotNull(pcSymbol);
	if (pcSymbol == NULL)
	{
		cIndex.Kill();
		return;
	}
	AssertSize(5, pcSymbol->NumLocations());
	AssertNotNull(cIndex.FindSymbolAt("A.cpp", 3, 8));

	cIndex.RemoveFile("A.cpp");
	AssertSize(3, pcSymbol->NumLocations());
	AssertNull(cIndex.FindSymbolAt("A.cpp", 3, 8));
	AssertNotNull(cIndex.FindSymbolAt("B.cpp", 3, 8));
	AssertSize(0, cIndex.FindSymbol("Get()")->NumLocations());

	IndexText(&cIndex, "A.cpp", "\
int giCount;\n\
\n\
int Get(void)\n\
{\n\
	return giCount;\n\
}\n");
	AssertSize(5, pcSymbol->NumLocations());
	AssertNull(cIndex.FindSymbolAt("A.cpp", 3, 8));
	AssertNotNull(cIndex.FindSymbolAt("A.cpp", 4, 8));
	AssertSize(1, cIndex.FindSymbol("Get()")->NumLocations());
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file forgotten (RemoveFile) takes its classes' base classes and its
// virtual declarations with it: indexed again without them, nothing
// overrides.  Another file's are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexRemoveFileHierarchy(void)
{
	CCPPIndex	cIndex;

	cIndex.Init();
	IndexText(&cIndex, "Base.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
};\n");
	IndexText(&cIndex, "Derived.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	void	Run(int i) override;\n\
};\n");
	AssertSize(2, CountCppIndexOverrides(&cIndex, "CBase::Run(int)"));

	//Derived.cpp gone: CBase's other declaration, in Base.cpp, is still virtual but nothing derives from it.
	cIndex.RemoveFile("Derived.cpp");
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CBase::Run(int)"));

	//Again, but CDerived no longer derives from CBase.
	IndexText(&cIndex, "Derived.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Run(int i);\n\
};\n\
class CDerived\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n");
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CBase::Run(int)"));

	//Derived again, but nothing says virtual any more.
	cIndex.RemoveFile("Derived.cpp");
	cIndex.RemoveFile("Base.cpp");
	IndexText(&cIndex, "Base.cpp", "\
class CBase\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n");
	IndexText(&cIndex, "Derived.cpp", "\
class CBase\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	void	Run(int i);\n\
};\n");
	AssertSize(0, CountCppIndexOverrides(&cIndex, "CBase::Run(int)"));
	cIndex.Kill();
}


//Writes what a kept check remembers of every expression in a tree, in the order they are written: its source, its
//type as C++ and, for a name, how what it names is changed there.
class CTestKeptCheckPrinter : public CCPPSyntaxChildVisitor
{
public:
	CCPPSemanticPass*	mpcPass;
	CChars*				mpszDest;
	bool				mbDeclare;	//A name's type is written as a declaration of x, and nothing else is written.

	void	Visit(CCPPSyntax* pcChild) override
	{
		SCPP65Type*	psType;
		uint8		uiChanges;

		psType = mpcPass->GetType(pcChild);
		if (psType && mbDeclare)
		{
			if (pcChild->GetKind() == CPPS_IdExpression)
			{
				pcChild->PrettyPrint(mpszDest, 0);
				mpszDest->Append(" : ");
				if (!mpcPass->AppendDeclaration(psType, "x", mpszDest))
				{
					mpszDest->Append("?");
				}
				mpszDest->AppendNewLine();
			}
		}
		else if (psType)
		{
			pcChild->PrettyPrint(mpszDest, 0);
			mpszDest->Append(" : ");
			if (!mpcPass->AppendType(psType, mpszDest))
			{
				mpszDest->Append("?");
			}
			if (pcChild->GetKind() == CPPS_IdExpression)
			{
				uiChanges = mpcPass->FindChanges(pcChild);
				mpszDest->Append((uiChanges & CPPPC_ASSIGNED) ? " assigned" : "");
				mpszDest->Append((uiChanges & CPPPC_REFERENCE) ? " reference" : "");
				mpszDest->Append((uiChanges & CPPPC_ADDRESS) ? " address" : "");
				mpszDest->Append((uiChanges & CPPPC_MEMBER_CALL) ? " member call" : "");
			}
			mpszDest->AppendNewLine();
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Checks szSource with a kept check and prints what it remembers of the
// expressions (CTestKeptCheckPrinter).
//
//////////////////////////////////////////////////////////////////////////
static void TestCppKeptCheckPrint(const char* szSource, CChars* pszDest, bool bDeclare = false)
{
	CTranslationUnit		cFile;
	CCPPPreprocessor		cPreprocessor;
	CCPPTokeniser			cTokeniser;
	CCPPSyntaxTree			cTree;
	CCPPParser				cParser;
	CCPPSemanticPass		cPass;
	CTestKeptCheckPrinter	cPrinter;

	cFile.Init("Kept.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	AssertFalse(cPass.IsKept());
	cPass.Check(&cTree, GetCPPHostTarget(), true);
	AssertString("", cPass.GetErrors()->Text());
	AssertTrue(cPass.IsKept());
	cPrinter.mpcPass = &cPass;
	cPrinter.mpszDest = pszDest;
	cPrinter.mbDeclare = bDeclare;
	cTree.GetRoot()->VisitFields(&cPrinter);
	cPass.Kill();

	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A kept check (CCPPSemanticPass::Check's bKeep) remembers the type of
// every expression, which is written as C++ (a class in its namespace, a
// template's instance with its arguments, an enum by its name), and how
// what a name names is changed where it is used: assigned, bound to a
// reference that isn't const, its address taken, or a member function
// that isn't const called on it - through its members and elements too.
// A check that isn't kept remembers none of it.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassKept(void)
{
	CChars				sz;
	CCPPSemanticPass	cPass;

	sz.Init();
	TestCppKeptCheckPrint("\
namespace NS\n\
{\n\
	class CBar\n\
	{\n\
	public:\n\
		int		miValue;\n\
		void	Set(int i);\n\
		int		Get(void) const;\n\
	};\n\
	enum EKind { K_A, K_B };\n\
}\n\
template<class T, int N> class CList\n\
{\n\
public:\n\
	T*		mpFirst;\n\
	T*		First(void);\n\
	int		Count(void) const;\n\
};\n\
typedef unsigned int uint32;\n\
void Fill(int& i, const NS::CBar& cIn, NS::CBar& cOut);\n\
void Take(int* pi);\n\
int (*gpfCallback)(char);\n\
int Use(NS::CBar* pcBar, CList<NS::CBar, 4>& cList, const char* sz, NS::EKind eKind)\n\
{\n\
	int			i;\n\
	int			j;\n\
	uint32		ui;\n\
	NS::CBar	cBar;\n\
	NS::CBar	cOther;\n\
	char		ac[4];\n\
	float		f;\n\
\n\
	i = pcBar->Get();\n\
	ui = i + 1u;\n\
	f = i * 2.0f;\n\
	Fill(j, cBar, cOther);\n\
	Take(&i);\n\
	cBar.Set(i);\n\
	cBar.Get();\n\
	cOther.miValue = 2;\n\
	ac[1] = sz[0];\n\
	(j)++;\n\
	pcBar->Set(ui);\n\
	return cList.First()->miValue + cList.Count() + gpfCallback(ac[0]) + (eKind == NS::K_B) + (int)f;\n\
}\n", &sz);
	AssertString("\
i = pcBar->Get() : int\n\
i : int assigned\n\
pcBar->Get() : int\n\
pcBar : NS::CBar*\n\
ui = i + 1u : unsigned int\n\
ui : unsigned int assigned\n\
i + 1u : unsigned int\n\
i : int\n\
1u : unsigned int\n\
f = i * 2.0f : float\n\
f : float assigned\n\
i * 2.0f : float\n\
i : int\n\
2.0f : float\n\
Fill(j, cBar, cOther) : void\n\
j : int reference\n\
cBar : NS::CBar\n\
cOther : NS::CBar reference\n\
Take(&i) : void\n\
&i : int*\n\
i : int address\n\
cBar.Set(i) : void\n\
cBar : NS::CBar member call\n\
i : int\n\
cBar.Get() : int\n\
cBar : NS::CBar\n\
cOther.miValue = 2 : int\n\
cOther.miValue : int\n\
cOther : NS::CBar assigned\n\
2 : int\n\
ac[1] = sz[0] : char\n\
ac[1] : char\n\
ac : char* assigned\n\
1 : int\n\
sz[0] : const char\n\
sz : const char*\n\
0 : int\n\
(j)++ : int\n\
(j) : int\n\
j : int assigned\n\
pcBar->Set(ui) : void\n\
pcBar : NS::CBar*\n\
ui : unsigned int\n\
cList.First()->miValue + cList.Count() + gpfCallback(ac[0]) + (eKind == NS::K_B) + (int)f : int\n\
cList.First()->miValue + cList.Count() + gpfCallback(ac[0]) + (eKind == NS::K_B) : int\n\
cList.First()->miValue + cList.Count() + gpfCallback(ac[0]) : int\n\
cList.First()->miValue + cList.Count() : int\n\
cList.First()->miValue : int\n\
cList.First() : NS::CBar*\n\
cList : CList<NS::CBar, 4> member call\n\
cList.Count() : int\n\
cList : CList<NS::CBar, 4>\n\
gpfCallback(ac[0]) : int\n\
gpfCallback : int (*)(char)\n\
ac[0] : char\n\
ac : char*\n\
0 : int\n\
(eKind == NS::K_B) : bool\n\
eKind == NS::K_B : bool\n\
eKind : NS::EKind\n\
NS::K_B : NS::EKind\n\
(int)f : int\n\
f : float\n\
", sz.Text());
	sz.Kill();

	//Declarations: pointers against the type, a pointer to a function or an array in parentheses with the name, an
	//array's sizes after it.  What is in a namespace without a name is written without one; a class without a name
	//can't be written.
	sz.Init();
	TestCppKeptCheckPrint("\
namespace\n\
{\n\
	class CHidden\n\
	{\n\
	public:\n\
		int		mi;\n\
	};\n\
}\n\
typedef struct\n\
{\n\
	int		a;\n\
} SUnnamed;\n\
int Add(int a, int b);\n\
char gac[3][5];\n\
void Use(SUnnamed* psUnnamed)\n\
{\n\
	int					(*pf)(int, int);\n\
	void				(*pfNone)(void);\n\
	CHidden				c;\n\
	const char* const*	ppsz;\n\
	char				(*pac)[5];\n\
	volatile long long	lli;\n\
	unsigned char*		puc;\n\
\n\
	pf = Add;\n\
	pfNone = 0;\n\
	c.mi = 1;\n\
	psUnnamed->a = 2;\n\
	pac = gac;\n\
	ppsz = 0;\n\
	lli = 0;\n\
	puc = 0;\n\
}\n", &sz, true);
	AssertString("\
pf : int (*x)(int, int)\n\
pfNone : void (*x)(void)\n\
c : CHidden x\n\
psUnnamed : ?\n\
pac : char (*x)[5]\n\
gac : char (*x)[5]\n\
ppsz : const char* const* x\n\
lli : volatile long long x\n\
puc : unsigned char* x\n\
", sz.Text());
	sz.Kill();

	//Without a kept check nothing can be written.
	cPass.Init();
	sz.Init();
	AssertFalse(cPass.AppendType(NULL, &sz));
	AssertString("", sz.Text());
	sz.Kill();
	cPass.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A kept check types a template's body as it is written, the template's
// parameters standing for themselves (CCPPCheck::CheckTemplatesAsThemselves):
// M* and CHolder<M, N>*, whatever it is instantiated with, and when
// nothing instantiates it.  What only an argument would have (pv->Init(),
// pv->miCount) has no type; what is around it and in it still has.  Code
// that isn't in a template is typed as ever, an instance by its arguments.
//
//////////////////////////////////////////////////////////////////////////
void TestCppSemanticPassTemplateAsItself(void)
{
	CChars	sz;

	sz.Init();
	TestCppKeptCheckPrint("\
class CFoo\n\
{\n\
public:\n\
	int		miCount;\n\
	void	Init(void);\n\
};\n\
template<class M, int N>\n\
class CHolder\n\
{\n\
public:\n\
	M*		mp;\n\
	M		mItem;\n\
	int		miUsed;\n\
	M		maItems[N];\n\
\n\
	M*				Get(int i) { return &maItems[i]; }\n\
	void			Start(void);\n\
	int				Count(void) const { return miUsed; }\n\
	CHolder<M, N>*	Self(void) { return this; }\n\
};\n\
template<class M, int N>\n\
void CHolder<M, N>::Start(void)\n\
{\n\
	M*	pv;\n\
	int	i;\n\
\n\
	pv = Get(0);\n\
	mp = pv;\n\
	i = Count() + N;\n\
	mItem = *pv;\n\
	pv->Init();\n\
	miUsed = pv->miCount + i;\n\
	Self()->Start();\n\
}\n\
template<class T>\n\
T* Step(T* pt, int iCount)\n\
{\n\
	return pt + iCount;\n\
}\n\
template<class T>\n\
class CNeverUsed\n\
{\n\
public:\n\
	T		mValue;\n\
\n\
	T*		Address(void) { return &mValue; }\n\
};\n\
int Use(void)\n\
{\n\
	CHolder<CFoo, 4>	c;\n\
\n\
	c.Start();\n\
	return c.Count();\n\
}\n", &sz);
	AssertString("\
&maItems[i] : M*\n\
maItems[i] : M\n\
maItems : M* address\n\
i : int\n\
miUsed : const int\n\
this : CHolder<M, N>*\n\
&maItems[i] : M*\n\
maItems[i] : M\n\
maItems : M* address\n\
i : int\n\
miUsed : const int\n\
this : CHolder<M, N>*\n\
pv = Get(0) : M*\n\
pv : M* assigned\n\
Get(0) : M*\n\
0 : int\n\
mp = pv : M*\n\
mp : M* assigned\n\
pv : M*\n\
i = Count() + N : int\n\
i : int assigned\n\
Count() + N : int\n\
Count() : int\n\
N : int\n\
mItem = *pv : M\n\
mItem : M assigned\n\
*pv : M\n\
pv : M*\n\
pv : M*\n\
miUsed : int assigned\n\
pv : M*\n\
i : int\n\
Self()->Start() : void\n\
Self() : CHolder<M, N>*\n\
pt + iCount : T*\n\
pt : T*\n\
iCount : int\n\
&mValue : T*\n\
mValue : T address\n\
&mValue : T*\n\
mValue : T address\n\
4 : int\n\
4 : int\n\
c.Start() : void\n\
c : CHolder<CFoo, 4> member call\n\
c.Count() : int\n\
c : CHolder<CFoo, 4>\n\
", sz.Text());
	sz.Kill();
}


//The files the units indexed so far have indexed, as the IDE's index keeps them (CIDECodeModel::IsIndexedByAnother):
//a unit gathered with these skips their names, but for what its semantic pass resolved.
class CTestIndexedFiles : public CCPPIndexedFiles
{
public:
	CArrayChars	maszFiles;

	bool	IsIndexed(CSourceFile* pcFile) override
	{
		return maszFiles.Contains(pcFile->FullName());
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Indexes szSource as the unit szFileName, which can include pcHeaders'
// files, as the IDE indexes a unit: checked, and gathered without the
// names of the files the units before it indexed.
//
//////////////////////////////////////////////////////////////////////////
static void IndexUnitWithHeaders(CCPPIndex* pcIndex, CTestIndexedFiles* pcIndexed, CHeaderFiles* pcHeaders, const char* szFileName, const char* szSource)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;
	CCPPIndexUnit		cGathered;
	size				i;

	cFile.Init((char*)szFileName, NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	cPreprocessor.AddIncludeDirectory(pcHeaders);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();

	cPass.Init();
	cPass.Check(&cTree);
	AssertString("", cPass.GetErrors()->Text());
	cGathered.Init();
	CCPPIndex::Gather(&cTokeniser, &cTree, &cGathered, &cPass, pcIndexed);
	pcIndex->Merge(&cGathered);
	for (i = 0; i < cGathered.mcFiles.NumElements(); i++)
	{
		if (!pcIndexed->maszFiles.Contains(cGathered.mcFiles.GetKey(i)))
		{
			pcIndexed->maszFiles.Add(cGathered.mcFiles.GetKey(i));
		}
	}
	cGathered.Kill();
	cPass.Kill();

	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The places szKey is named in the file whose name ends szFile, as
// "line:column" each followed by a space, 1 based.
//
//////////////////////////////////////////////////////////////////////////
static void PrintIndexPlacesIn(CCPPIndex* pcIndex, const char* szKey, const char* szFile, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	CChars				szName;

	pcSymbol = pcIndex->FindSymbol(szKey);
	if (!pcSymbol)
	{
		pszDest->Append("no symbol");
		return;
	}
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		szName.Init(pcIndex->GetFileName(psLocation->uiFile));
		if (szName.EndsWith(szFile))
		{
			pszDest->Append(psLocation->iLine + 1)->Append(':')->Append(psLocation->iColumn + 1)->Append(' ');
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The keys of szKey's family (CCPPIndex::FindFamily), each followed by a
// space, then the place it shares with the first of them.
//
//////////////////////////////////////////////////////////////////////////
static void PrintIndexFamily(CCPPIndex* pcIndex, const char* szKey, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiFamily;
	SCPPIndexLocation	sWhere;
	size				i;

	pcSymbol = pcIndex->FindSymbol(szKey);
	if (!pcSymbol)
	{
		pszDest->Append("no symbol");
		return;
	}
	aiFamily.Init();
	if (pcIndex->FindFamily(pcSymbol, &aiFamily, &sWhere) > 0)
	{
		for (i = 0; i < aiFamily.NumElements(); i++)
		{
			pszDest->Append(pcIndex->GetSymbol((size)aiFamily.GetValue(i))->mszKey)->Append(' ');
		}
		pszDest->Append("at ")->Append(sWhere.iLine + 1)->Append(':')->Append(sWhere.iColumn + 1);
	}
	aiFamily.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a name in a template's body names depends on the template's
// arguments: mp->Init() in CHolder<M> is CFoo::Init in CHolder<CFoo> and
// CBar::Init in CHolder<CBar>.  It is a reference of each it is in any
// instance, in whichever unit the instance is, so Find Usages and Rename
// of CFoo::Init or of CBar::Init have it:
//   - when the unit that indexed the template's header has no instance of
//     it (A.cpp), and other units (B.cpp, C.cpp) have one each;
//   - when one unit (D.cpp) has two instances of a template.
// Those a template names by one name are each other's family (FindFamily):
// the template is written once for them all.  A class with the same
// member that no instance of the template uses (CLone) is in no family,
// nor is a member of the template itself.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexTemplateInstances(void)
{
	CCPPIndex			cIndex;
	CTestIndexedFiles	cIndexed;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaders;
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				sz;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");
	cFileUtil.AppendToPath(&szDirectory, "SFT");
	cHeaderFiles.Init();
	cHeaders.Init(szDirectory.Text(), &cHeaderFiles, false, false);
	szDirectory.Kill();
	cHeaders.AddFile("Holder.h")->SetContents("\
template<class M> class CHolder\n\
{\n\
public:\n\
	M*		mp;\n\
\n\
	void	Start(void) { mp->Init(); }\n\
};\n\
\n\
\n\
template<class M> class CKeeper\n\
{\n\
public:\n\
	M*		mp;\n\
\n\
	void	Stop(void) { mp->Kill(); }\n\
};\n\
\n\
\n\
class CFoo\n\
{\n\
public:\n\
	void	Init(void);\n\
	void	Kill(void);\n\
};\n\
\n\
\n\
class CBar\n\
{\n\
public:\n\
	void	Init(void);\n\
	void	Kill(void);\n\
};\n\
\n\
\n\
class CLone\n\
{\n\
public:\n\
	void	Init(void);\n\
};\n");

	cIndex.Init();
	cIndexed.maszFiles.Init();
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "A.cpp", "\
#include \"Holder.h\"\n\
void UseA(void)\n\
{\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "B.cpp", "\
#include \"Holder.h\"\n\
void UseB(void)\n\
{\n\
	CHolder<CFoo>	c;\n\
\n\
	c.Start();\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "C.cpp", "\
#include \"Holder.h\"\n\
void UseC(void)\n\
{\n\
	CHolder<CBar>	c;\n\
\n\
	c.Start();\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "D.cpp", "\
#include \"Holder.h\"\n\
void UseD(void)\n\
{\n\
	CKeeper<CFoo>	cFoo;\n\
	CKeeper<CBar>	cBar;\n\
	CLone			cLone;\n\
\n\
	cFoo.Stop();\n\
	cBar.Stop();\n\
	cLone.Init();\n\
}\n");

	//The header's own names are there once, from the unit that indexed it.
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CHolder", "Holder.h", &sz);
	AssertString("1:25 ", sz.Text());
	sz.Kill();

	//An instance in each of two units that didn't index the header: mp->Init() (6:25) is a reference of both.
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CFoo::Init()", "Holder.h", &sz);
	AssertString("22:7 6:25 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CBar::Init()", "Holder.h", &sz);
	AssertString("30:7 6:25 ", sz.Text());
	sz.Kill();

	//Two instances in one unit: mp->Kill() (15:24) is a reference of both.
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CFoo::Kill()", "Holder.h", &sz);
	AssertString("23:7 15:24 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CBar::Kill()", "Holder.h", &sz);
	AssertString("31:7 15:24 ", sz.Text());
	sz.Kill();

	//The families: CFoo's and CBar's Init by CHolder's mp->Init(), their Kill by CKeeper's mp->Kill().
	sz.Init();
	PrintIndexFamily(&cIndex, "CFoo::Init()", &sz);
	AssertString("CBar::Init() at 6:25", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexFamily(&cIndex, "CBar::Init()", &sz);
	AssertString("CFoo::Init() at 6:25", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexFamily(&cIndex, "CBar::Kill()", &sz);
	AssertString("CFoo::Kill() at 15:24", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexFamily(&cIndex, "CLone::Init()", &sz);
	AssertString("", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexFamily(&cIndex, "CKeeper::Stop()", &sz);
	AssertString("", sz.Text());
	sz.Kill();

	cIndexed.maszFiles.Kill();
	cIndex.Kill();
	cHeaders.Kill();
	cHeaderFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// CNames::Add is declared in a class whose base is an instance of a
// template with a specialisation, both of which have an Add too.  A call
// of it is of CNames's, in a unit that skips the header's names (B.cpp)
// as in the unit that gathers them (A.cpp): it was taken for one of the
// base's of CNames's parameters, CStore::Add(char const*), which there
// isn't, in whichever units found the header indexed.  The base's own Add,
// called through CNames's body, stays the base's.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMemberHidingInstances(void)
{
	CCPPIndex			cIndex;
	CTestIndexedFiles	cIndexed;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaders;
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				sz;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");
	cFileUtil.AppendToPath(&szDirectory, "SFT");
	cHeaderFiles.Init();
	cHeaders.Init(szDirectory.Text(), &cHeaderFiles, false, false);
	szDirectory.Kill();
	cHeaders.AddFile("Names.h")->SetContents("\
template<class M> class CStore\n\
{\n\
public:\n\
	void	Add(M m);\n\
	void	Drop(void);\n\
};\n\
template<class M> class CStore<M*>\n\
{\n\
public:\n\
	void	Add(M* pm);\n\
	void	Drop(void);\n\
};\n\
class CNames : public CStore<int>\n\
{\n\
public:\n\
	void	Add(const char* sz);\n\
	void	Empty(void) { Drop(); }\n\
};\n");

	cIndex.Init();
	cIndexed.maszFiles.Init();
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "A.cpp", "\
#include \"Names.h\"\n\
void UseA(CNames* pc)\n\
{\n\
	pc->Add(\"A\");\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "B.cpp", "\
#include \"Names.h\"\n\
void UseB(CNames* pc)\n\
{\n\
	pc->Add(\"B\");\n\
}\n");

	AssertNull(cIndex.FindSymbol("CStore::Add(char const*)"));
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CNames::Add(char const*)", "Names.h", &sz);
	PrintIndexPlacesIn(&cIndex, "CNames::Add(char const*)", "A.cpp", &sz);
	PrintIndexPlacesIn(&cIndex, "CNames::Add(char const*)", "B.cpp", &sz);
	AssertString("16:7 4:6 4:6 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CStore::Drop()", "Names.h", &sz);
	AssertString("5:7 11:7 17:21 ", sz.Text());
	sz.Kill();

	cIndexed.maszFiles.Kill();
	cIndex.Kill();
	cHeaders.Kill();
	cHeaderFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A macro a macro's body uses, defined only after the body's #define (Size.h
// before Numbers.h), is placed at the body's token when an expansion
// rescans it, though another unit indexed the body's header first
// (Optimise #includes gives the header the #include its macro lacks).
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMacroBodyMacros(void)
{
	CCPPIndex			cIndex;
	CTestIndexedFiles	cIndexed;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaders;
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				sz;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");
	cFileUtil.AppendToPath(&szDirectory, "SFT");
	cHeaderFiles.Init();
	cHeaders.Init(szDirectory.Text(), &cHeaderFiles, false, false);
	szDirectory.Kill();
	cHeaders.AddFile("Size.h")->SetContents("#define SIZE (6 MB)\n");
	cHeaders.AddFile("Numbers.h")->SetContents("#define MB *(1024LL*1024LL)\n");

	cIndex.Init();
	cIndexed.maszFiles.Init();
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "A.cpp", "\
#include \"Size.h\"\n\
void UseA(void)\n\
{\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "B.cpp", "\
#include \"Size.h\"\n\
#include \"Numbers.h\"\n\
long long UseB(void)\n\
{\n\
	return SIZE;\n\
}\n");

	sz.Init();
	PrintIndexPlacesIn(&cIndex, "#MB", "Size.h", &sz);
	AssertString("1:17 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "#SIZE", "B.cpp", &sz);
	AssertString("5:9 ", sz.Text());
	sz.Kill();

	cIndexed.maszFiles.Kill();
	cIndex.Kill();
	cHeaders.Kill();
	cHeaderFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name a macro's body gives its expansions is a reference at the
// body's token in the #define, of what the expansion resolved it to
// (CPPIF_MACRO_BODY), in whichever unit expands it, once however often it
// is expanded: COUNT(x)'s Count.  Where expansions resolve it differently
// they are a family (FindFamily), as a template's names are: CLEAR(o)'s
// Init is CFoo's in B.cpp and CBar's in C.cpp.  A macro the units never
// expand (UNUSED) names nothing, nor does a name made by ## pasting
// (CALL), which is written nowhere.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMacroBodies(void)
{
	CCPPIndex			cIndex;
	CTestIndexedFiles	cIndexed;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaders;
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				sz;
	CCPPIndexSymbol*	pcSymbol;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");
	cFileUtil.AppendToPath(&szDirectory, "SFT");
	cHeaderFiles.Init();
	cHeaders.Init(szDirectory.Text(), &cHeaderFiles, false, false);
	szDirectory.Kill();
	cHeaders.AddFile("Macros.h")->SetContents("\
class CFoo\n\
{\n\
public:\n\
	void	Init(void);\n\
};\n\
class CBar\n\
{\n\
public:\n\
	void	Init(void);\n\
};\n\
int Count(int i);\n\
#define CLEAR(o) (o).Init()\n\
#define COUNT(x) Count(x)\n\
#define UNUSED Count(0)\n\
#define CALL(a, b, x) a##b(x)\n");

	cIndex.Init();
	cIndexed.maszFiles.Init();
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "A.cpp", "\
#include \"Macros.h\"\n\
void UseA(void)\n\
{\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "B.cpp", "\
#include \"Macros.h\"\n\
void UseB(CFoo& cFoo)\n\
{\n\
	CLEAR(cFoo);\n\
	COUNT(1);\n\
	COUNT(2);\n\
	CALL(Co, unt, 4);\n\
}\n");
	IndexUnitWithHeaders(&cIndex, &cIndexed, &cHeaders, "C.cpp", "\
#include \"Macros.h\"\n\
void UseC(CBar& cBar)\n\
{\n\
	CLEAR(cBar);\n\
	COUNT(3);\n\
}\n");

	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CFoo::Init()", "Macros.h", &sz);
	AssertString("4:7 12:22 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "CBar::Init()", "Macros.h", &sz);
	AssertString("9:7 12:22 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "Count(int)", "Macros.h", &sz);
	AssertString("11:5 13:18 ", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexPlacesIn(&cIndex, "Count(int)", "B.cpp", &sz);
	AssertString("", sz.Text());
	sz.Kill();

	pcSymbol = cIndex.FindSymbol("Count(int)");
	AssertNotNull(pcSymbol);
	if (pcSymbol && (pcSymbol->NumLocations() == 2))
	{
		AssertInt(0, pcSymbol->GetLocation(0)->uiFlags & CPPIF_MACRO_BODY);
		AssertInt(CPPIF_MACRO_BODY, pcSymbol->GetLocation(1)->uiFlags & CPPIF_MACRO_BODY);
		AssertInt(CPPIR_Reference, pcSymbol->GetLocation(1)->uiRole);
		AssertFalse(cIndex.IsSharedPlace(pcSymbol->GetLocation(1)));
	}
	pcSymbol = cIndex.FindSymbol("CBar::Init()");
	AssertNotNull(pcSymbol);
	if (pcSymbol && (pcSymbol->NumLocations() == 2))
	{
		AssertTrue(cIndex.IsSharedPlace(pcSymbol->GetLocation(1)));
		AssertFalse(cIndex.IsSharedPlace(pcSymbol->GetLocation(0)));
	}

	sz.Init();
	PrintIndexFamily(&cIndex, "CFoo::Init()", &sz);
	AssertString("CBar::Init() at 12:22", sz.Text());
	sz.Kill();
	sz.Init();
	PrintIndexFamily(&cIndex, "Count(int)", &sz);
	AssertString("", sz.Text());
	sz.Kill();

	cIndexed.maszFiles.Kill();
	cIndex.Kill();
	cHeaders.Kill();
	cHeaderFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit specialisation of a variable template declares the
// template's name: a declaration of the template's symbol, which Rename and
// Find Usages want (a variable's definition is a declaration too).
//
//////////////////////////////////////////////////////////////////////////
static void PrintCppIndexPlaces(CCPPIndex* pcIndex, const char* szKey, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;

	pcSymbol = pcIndex->FindSymbol(szKey);
	AssertNotNull(pcSymbol);
	for (i = 0; pcSymbol && (i < pcSymbol->NumLocations()); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		pszDest->Append(psLocation->iLine);
		pszDest->Append(':');
		pszDest->Append(psLocation->iColumn);
		pszDest->Append((psLocation->uiRole == CPPIR_Definition) ? " definition" : ((psLocation->uiRole == CPPIR_Declaration) ? " declaration" : " reference"));
		pszDest->Append("\n");
	}
}


void TestCppIndexVariableTemplateSpecialisation(void)
{
	CCPPIndex	cIndex;
	CChars		szPlaces;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", "\
template<class M> M gmPi = M(3.14159265);\n\
template<> int gmPi<int> = 3;\n\
int Pi(void) { return gmPi<int>; }\n", true);

	szPlaces.Init();
	PrintCppIndexPlaces(&cIndex, "gmPi", &szPlaces);
	AssertString("0:20 declaration\n1:15 declaration\n2:22 reference\n", szPlaces.Text());
	szPlaces.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A label is a symbol of its function (its scope, [stmt.label] 1): its
// labelled statement declares it, and each goto, before it or after, is a
// reference.  Another function's label of the same name, and a lambda's
// own, are other symbols.
//
//////////////////////////////////////////////////////////////////////////
static void PrintCppIndexLabels(CCPPIndex* pcIndex, const char* szName, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	size				j;
	CChars				szEnd;

	szEnd.Init();
	szEnd.Append(':');
	szEnd.Append(szName);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!pcSymbol->mszKey.EndsWith(szEnd.Text()))
		{
			continue;
		}
		pszDest->Append(pcSymbol->meKind == CPPSK_Label ? "label" : "other");
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			pszDest->Append(' ');
			pszDest->Append(psLocation->iLine);
			pszDest->Append(':');
			pszDest->Append(psLocation->iColumn);
			pszDest->Append((psLocation->uiRole == CPPIR_Reference) ? "r" : "d");
		}
		pszDest->Append("\n");
	}
	szEnd.Kill();
}


void TestCppIndexLabels(void)
{
	CCPPIndex	cIndex;
	CChars		szPlaces;

	cIndex.Init();
	IndexText(&cIndex, "L.cpp", "\
int Find(int* pai, int iCount)\n\
{\n\
	int i;\n\
again:\n\
	for (i = 0; i < iCount; i++) { if (pai[i] == 0) goto found; if (pai[i] < 0) goto again; }\n\
	return -1;\n\
found:\n\
	return i;\n\
}\n\
int Scan(int* pai)\n\
{\n\
	auto f = [](int i) { if (i) goto found; return 0; found: return 1; };\n\
	if (pai[0] == 0) goto found;\n\
	return f(pai[1]);\n\
found:\n\
	return 1;\n\
}\n", true);

	szPlaces.Init();
	PrintCppIndexLabels(&cIndex, "again", &szPlaces);
	PrintCppIndexLabels(&cIndex, "found", &szPlaces);
	AssertString("label 3:0d 4:82r\nlabel 4:54r 6:0d\nlabel 11:34r 11:51d\nlabel 12:23r 14:0d\n", szPlaces.Text());
	szPlaces.Kill();

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// offsetof's member (__builtin_offsetof, as MinGW's and g++'s <stddef.h>
// write it) is a use of the field, each name of a path (p.a[1]) a use of
// its own class's field, and a read.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexOffsetof(void)
{
	CCPPIndex	cIndex;
	CChars		szPlaces;

	cIndex.Init();
	IndexText(&cIndex, "O.cpp", "\
struct SInner { char c; int ai[3]; };\n\
struct SOuter { int iTop; SInner sIn; };\n\
int Offsets(void) { return (int)__builtin_offsetof(SOuter, iTop) + (int)__builtin_offsetof(SOuter, sIn.ai[1]); }\n", true);

	szPlaces.Init();
	PrintCppIndexPlaces(&cIndex, "SOuter::iTop", &szPlaces);
	szPlaces.Append("-\n");
	PrintCppIndexPlaces(&cIndex, "SOuter::sIn", &szPlaces);
	szPlaces.Append("-\n");
	PrintCppIndexPlaces(&cIndex, "SInner::ai", &szPlaces);
	AssertString("1:20 declaration\n2:59 reference\n-\n1:33 declaration\n2:99 reference\n-\n0:28 declaration\n2:103 reference\n", szPlaces.Text());
	szPlaces.Kill();
	AssertInt(CPPUT_Read, GetCppIndexUsage(cIndex.FindSymbol("SOuter::iTop"), 2, 0));

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names in a //noinspection comment, and where they end: before its
// reason, after which another could be added.  Not another comment.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexSuppressedNames(void)
{
	CChars	sz;
	int32	iEnd;

	sz.Init();
	AssertTrue(CCPPIndex::ReadSuppressedNames("//noinspection StubBody", 23, &sz, &iEnd));
	AssertString("StubBody", sz.Text());
	AssertInt(23, iEnd);
	sz.Clear();
	AssertTrue(CCPPIndex::ReadSuppressedNames("// noinspection StubBody, UnusedLocal : its reason.", 51, &sz, &iEnd));
	AssertString("StubBody,UnusedLocal", sz.Text());
	AssertInt(37, iEnd);
	sz.Clear();
	AssertFalse(CCPPIndex::ReadSuppressedNames("//noinspection", 14, &sz));
	AssertFalse(CCPPIndex::ReadSuppressedNames("//No inspection StubBody", 24, &sz));
	AssertString("", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A "//noinspection" comment applies to the outermost declaration or
// statement whose first token is the next: the comments between and the
// blank lines don't matter, and one at the end of a line applies to the
// next line's.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexSuppressions(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	const char*			szSuppressions;

	cIndex.Init();
	IndexText(&cIndex, "S.cpp", "\
//noinspection UnusedStaticFunction\n\
static int A(void) { return 1; }\n\
//////////\n\
// Banner.\n\
\n\
//  noinspection  UnusedLocal ,UnusedStaticFunction\n\
static int B(void)\n\
{\n\
	int i;\n\
	//noinspection UnusedLocal\n\
	int j = 0;\n\
	return j;\n\
}\n\
int C(void) { return 0; }  //noinspection Trailing\n\
int D(void) { return 1; }\n\
//noinspection\n\
int E(void) { return 2; }\n\
// Not noinspection Named\n\
int F(void) { return 3; }\n");

	AssertInt(4, (int)cIndex.NumSuppressions());
	sz.Init();
	cIndex.Print(&sz);
	szSuppressions = strstr(sz.Text(), "//noinspection");
	AssertNotNull(szSuppressions);
	AssertString("\
//noinspection UnusedStaticFunction\n\
  S.cpp:2:1 to 2:32\n\
//noinspection UnusedLocal,UnusedStaticFunction\n\
  S.cpp:7:1 to 13:1\n\
//noinspection UnusedLocal\n\
  S.cpp:11:2 to 11:11\n\
//noinspection Trailing\n\
  S.cpp:15:1 to 15:25\n", szSuppressions);
	sz.Kill();

	cIndex.RemoveFile("S.cpp");
	AssertInt(0, (int)cIndex.NumSuppressions());
	cIndex.Kill();
}


#define TEST_INDEX_THREAD_MARKS "\
#define THREAD_NAME(Name)	struct SThreadName_##Name\n\
#define THREAD_ROLE(Name)	static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread role\")\n\
#define THREAD_RUNS(Name)	static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread runs\")\n\
#define THREAD_WAITS(Name)	static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread waits\")\n\
#define THREAD_ON(Name)		static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread on\")\n\
THREAD_NAME(Window);\n\
THREAD_NAME(Edits);\n\
THREAD_NAME(Runner);\n\
struct CJobs { void Wait(void) {} };\n\
class CModel\n\
{\n\
public:\n\
	THREAD_ROLE(Edits);\n\
	CJobs	mcEdits;\n\
\n\
	//The job goes to the edits thread.\n\
	THREAD_RUNS(Edits);\n\
	int		Run(int (*fJob)(int), int iValue);\n\
	THREAD_WAITS(Runner);\n\
	void	Pause(void);\n\
};\n\
THREAD_ROLE(Runner);\n\
CJobs gcJobs;\n\
THREAD_ON(Window);\n\
THREAD_ON(Edits);\n\
int CModel::Run(int (*fJob)(int), int iValue) { return fJob(iValue); }\n\
void CModel::Pause(void)\n\
{\n\
	THREAD_ON(Window);\n\
	int	i = 0;\n\
	mcEdits.Wait();\n\
}\n\
struct SLast\n\
{\n\
	int	i;\n\
	THREAD_ON(Window);\n\
};\n\
void Last(void)\n\
{\n\
	THREAD_ON(Edits);\n\
}\n"


//////////////////////////////////////////////////////////////////////////
//
// A ThreadRole.h mark applies to the declaration after it and its
// semicolon, as a "//noinspection" comment does, past comments and other
// marks, and is of the first name that declaration declares; one in a
// function's body marks nothing, and is kept as being there for the
// check to report, as is one no declaration follows (a class's } does).
// Its thread is the name it pastes onto SThreadName_.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexThreadMarks(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	const char*			szMarks;
	SCPPIndexThreadMark*	psMark;

	cIndex.Init();
	IndexText(&cIndex, "T.cpp", TEST_INDEX_THREAD_MARKS);

	AssertInt(9, (int)cIndex.NumThreadMarks());
	psMark = cIndex.GetThreadMark(0);
	AssertInt(CPPTM_Role, psMark->uiKind);
	AssertString("Edits", psMark->szThread.Text());
	AssertString("CModel::mcEdits", cIndex.GetSymbol((size)psMark->iSymbol)->mszKey.Text());
	AssertFalse(psMark->bInBody);
	psMark = cIndex.GetThreadMark(6);
	AssertTrue(psMark->bInBody);
	AssertInt(-1, psMark->iSymbol);
	psMark = cIndex.GetThreadMark(7);
	AssertFalse(psMark->bInBody);
	AssertInt(-1, psMark->iSymbol);
	psMark = cIndex.GetThreadMark(8);
	AssertTrue(psMark->bInBody);
	AssertInt(-1, psMark->iSymbol);

	sz.Init();
	cIndex.Print(&sz);
	szMarks = strstr(sz.Text(), "\nTHREAD_");
	AssertNotNull(szMarks);
	AssertString("\
THREAD_ROLE(Edits) T.cpp:13:2\n\
  T.cpp:14:2 to 14:15 CModel::mcEdits\n\
THREAD_RUNS(Edits) T.cpp:17:2\n\
  T.cpp:18:2 to 18:40 CModel::Run(int(*)(int), int)\n\
THREAD_WAITS(Runner) T.cpp:19:2\n\
  T.cpp:20:2 to 20:18 CModel::Pause()\n\
THREAD_ROLE(Runner) T.cpp:22:1\n\
  T.cpp:23:1 to 23:13 gcJobs\n\
THREAD_ON(Window) T.cpp:24:1\n\
  T.cpp:26:1 to 26:70 CModel::Run(int(*)(int), int)\n\
THREAD_ON(Edits) T.cpp:25:1\n\
  T.cpp:26:1 to 26:70 CModel::Run(int(*)(int), int)\n\
THREAD_ON(Window) T.cpp:29:2\n\
  T.cpp:30:2 to 30:11 (in a body)\n\
THREAD_ON(Window) T.cpp:36:2\n\
  T.cpp:36:2 to 36:2 (none)\n\
THREAD_ON(Edits) T.cpp:40:2\n\
  T.cpp:40:2 to 40:2 (in a body)\n", szMarks + 1);
	sz.Kill();

	//Indexed again (as a header two units include is, with no CCPPIndexedFiles), each mark is kept once.
	IndexText(&cIndex, "T.cpp", TEST_INDEX_THREAD_MARKS);
	AssertInt(9, (int)cIndex.NumThreadMarks());

	cIndex.RemoveFile("T.cpp");
	AssertInt(0, (int)cIndex.NumThreadMarks());
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// THREAD_RESUMES marks the function after it, as the other marks do
// (the end of a pause).
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexThreadResumes(void)
{
	CCPPIndex				cIndex;
	SCPPIndexThreadMark*	psMark;

	cIndex.Init();
	IndexText(&cIndex, "R.cpp", "\
#define THREAD_NAME(Name)	struct SThreadName_##Name\n\
#define THREAD_RESUMES(Name)	static_assert(sizeof(SThreadName_##Name*) != 0, \"Thread resumes\")\n\
THREAD_NAME(Runner);\n\
class CRunner\n\
{\n\
public:\n\
	THREAD_RESUMES(Runner);\n\
	void	Resume(void);\n\
};\n");

	AssertInt(1, (int)cIndex.NumThreadMarks());
	psMark = cIndex.GetThreadMark(0);
	AssertInt(CPPTM_Resumes, psMark->uiKind);
	AssertString("THREAD_RESUMES", GetCPPThreadMarkName((ECPPThreadMark)psMark->uiKind));
	AssertString("Runner", psMark->szThread.Text());
	AssertString("CRunner::Resume()", cIndex.GetSymbol((size)psMark->iSymbol)->mszKey.Text());
	AssertFalse(psMark->bInBody);
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body as the DuplicatedCode check sees it: its name and place, its
// tokens (a local written $name, a literal #text), and each statement's
// block, size and place.
//
//////////////////////////////////////////////////////////////////////////
static void PrintIndexBody(CCPPIndex* pcIndex, SCPPIndexBody* psBody, CChars* pszDest)
{
	CCPPIndexBodies*	pcBodies;
	size				i;
	int32				iToken;
	SCPPIndexStatement*	psStatement;

	pcBodies = pcIndex->GetBodies();
	pszDest->Append(psBody->szName.Text());
	pszDest->Append(" ");
	pszDest->Append(psBody->iLine + 1);
	pszDest->Append(":");
	pszDest->Append(psBody->iColumn + 1);
	pszDest->Append("\n ");
	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		pszDest->Append(" ");
		if ((iToken & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Local)
		{
			pszDest->Append("$");
		}
		else if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
		{
			pszDest->Append("#");
		}
		pszDest->Append(pcBodies->GetText(iToken));
	}
	pszDest->Append("\n");
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		pszDest->Append("  block ");
		pszDest->Append(psStatement->iBlock);
		pszDest->Append(" tokens ");
		pszDest->Append(psStatement->iFirst);
		pszDest->Append("-");
		pszDest->Append(psStatement->iLast);
		pszDest->Append(" size ");
		pszDest->Append(psStatement->iSize);
		pszDest->Append(" at ");
		pszDest->Append(psStatement->iLine + 1);
		pszDest->Append(":");
		pszDest->Append(psStatement->iColumn + 1);
		pszDest->Append(" to ");
		pszDest->Append(psStatement->iLastLine + 1);
		pszDest->Append(":");
		pszDest->Append(psStatement->iLastColumn + 1);
		if (psStatement->iFlags & CPPIS_DECLARES_ONLY)
		{
			pszDest->Append(" declares only");
		}
		if (psStatement->iFlags & CPPIS_MACRO)
		{
			pszDest->Append(" macro");
		}
		pszDest->Append("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index keeps each function body's tokens, its locals (parameters
// and variables, written alone) and literals marked, and its blocks'
// statements (those that only declare marked), for the DuplicatedCode
// check.  Merged once, and forgotten
// with the file.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexBodies(void)
{
	CCPPIndex	cIndex;
	CChars		sz;
	size		i;

	cIndex.Init();
	IndexText(&cIndex, "B.cpp", "\
#define TWICE(x) ((x) * 2)\n\
struct SPoint { int x; int Get(void) { return x; } };\n\
int Sum(SPoint* psPoint, int n)\n\
{\n\
	int x = 0;\n\
	for (int i = 0; i < n; i++)\n\
	{\n\
		x += psPoint[i].x + TWICE(i);\n\
	}\n\
	return x + 'a';\n\
}\n\
int Declared(void);\n\
void Locals(void) { int a; int b = 1; }\n");

	sz.Init();
	for (i = 0; i < cIndex.GetBodies()->NumBodies(); i++)
	{
		PrintIndexBody(&cIndex, cIndex.GetBodies()->GetBody(i), &sz);
	}
	AssertString("\
SPoint::Get 2:24\n\
  { return x ; }\n\
  block 0 tokens 1-3 size 1 at 2:40 to 2:48\n\
Sum 3:1\n\
  { int $x = #0 ; for ( int $i = #0 ; $i < $n ; $i ++ ) { $x += $psPoint [ $i ] . x + ( ( $i ) * #2 ) ; } return $x + #'a' ; }\n\
  block 0 tokens 1-5 size 1 at 5:2 to 5:11\n\
  block 0 tokens 6-38 size 2 at 6:2 to 9:2\n\
  block 0 tokens 39-43 size 1 at 10:2 to 10:16\n\
  block 1 tokens 21-37 size 1 at 8:3 to 8:31\n\
Locals 13:1\n\
  { int $a ; int $b = #1 ; }\n\
  block 0 tokens 1-3 size 1 at 13:21 to 13:26 declares only\n\
  block 0 tokens 4-8 size 1 at 13:28 to 13:37\n", sz.Text());
	sz.Kill();

	cIndex.RemoveFile("B.cpp");
	AssertInt(0, (int)cIndex.GetBodies()->NumBodies());
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A statement a macro wrote is one statement, whatever the macro put in
// it, and the statements of a block a macro wrote are none: a run of
// statements is as long as it is written.  The ; after such a macro's use
// is an empty statement, and none.  A statement that only ends at a
// macro's use (a call, CHECK(n);, whose ; is written) is counted as any.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMacroStatements(void)
{
	CCPPIndex	cIndex;
	CChars		sz;
	size		i;

	cIndex.Init();
	IndexText(&cIndex, "M.cpp", "\
#define KILL(p) if (p) { p->Kill(); p->Free(); p = 0; }\n\
#define TRY(x) { int e = x; if (e) { return e; } }\n\
#define CHECK(x) Check(x)\n\
struct SThing { void Kill(void); void Free(void); };\n\
int Check(int i);\n\
int Tidy(SThing* psThing, SThing* psOther, int n)\n\
{\n\
	KILL(psThing);\n\
	KILL(psOther)\n\
	TRY(n);\n\
	CHECK(n);\n\
	if (n)\n\
	{\n\
		KILL(psThing);\n\
		n++;\n\
	}\n\
	return n;\n\
}\n");

	sz.Init();
	for (i = 0; i < cIndex.GetBodies()->NumBodies(); i++)
	{
		PrintIndexBody(&cIndex, cIndex.GetBodies()->GetBody(i), &sz);
	}
	AssertString("\
Tidy 6:1\n\
  { if ( $psThing ) { $psThing -> Kill ( ) ; $psThing -> Free ( ) ; $psThing = #0 ; } ; if ( $psOther ) { $psOther -> Kill ( ) ; $psOther -> Free ( ) ; $psOther = #0 ; } { int $e = $n ; if ( $e ) { return $e ; } } ; Check ( $n ) ; if ( $n ) { if ( $psThing ) { $psThing -> Kill ( ) ; $psThing -> Free ( ) ; $psThing = #0 ; } ; $n ++ ; } return $n ; }\n\
  block 0 tokens 1-22 size 1 at 8:2 to 8:2 macro\n\
  block 0 tokens 23-23 size 0 at 8:15 to 8:15\n\
  block 0 tokens 24-45 size 1 at 9:2 to 9:2 macro\n\
  block 0 tokens 46-61 size 1 at 10:2 to 10:2 macro\n\
  block 0 tokens 62-62 size 0 at 10:8 to 10:8\n\
  block 0 tokens 63-67 size 1 at 11:2 to 11:10\n\
  block 0 tokens 68-99 size 3 at 12:2 to 16:2\n\
  block 0 tokens 100-102 size 1 at 17:2 to 17:10\n\
  block 1 tokens 6-11 size 0 at 8:7 to 8:2 macro\n\
  block 1 tokens 12-17 size 0 at 8:7 to 8:2 macro\n\
  block 1 tokens 18-21 size 0 at 8:7 to 8:2 macro\n\
  block 2 tokens 29-34 size 0 at 9:7 to 9:2 macro\n\
  block 2 tokens 35-40 size 0 at 9:7 to 9:2 macro\n\
  block 2 tokens 41-44 size 0 at 9:7 to 9:2 macro\n\
  block 3 tokens 47-51 size 0 at 10:2 to 10:2 macro\n\
  block 3 tokens 52-60 size 0 at 10:2 to 10:2 macro\n\
  block 4 tokens 57-59 size 0 at 10:2 to 10:2 macro\n\
  block 5 tokens 73-94 size 1 at 14:3 to 14:3 macro\n\
  block 5 tokens 95-95 size 0 at 14:16 to 14:16\n\
  block 5 tokens 96-98 size 1 at 15:3 to 15:6\n\
  block 6 tokens 78-83 size 0 at 14:8 to 14:3 macro\n\
  block 6 tokens 84-89 size 0 at 14:8 to 14:3 macro\n\
  block 6 tokens 90-93 size 0 at 14:8 to 14:3 macro\n", sz.Text());
	sz.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A //noinspection comment above a macro's use applies to the statement
// or declaration the macro wrote, from the macro's name to the last thing
// written in its use; to the name alone if nothing of the use is in it.
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMacroSuppressions(void)
{
	CCPPIndex			cIndex;
	CChars				sz;
	const char*			szSuppressions;

	cIndex.Init();
	IndexText(&cIndex, "S.cpp", "\
#define KILL(p) if (p) { p->Kill(); p = 0; }\n\
#define COUNTER static int giCounter = 0\n\
#define STOP return\n\
struct SThing { void Kill(void); };\n\
//noinspection UnusedStaticFunction\n\
COUNTER;\n\
void Tidy(SThing* psThing, SThing* psOther)\n\
{\n\
	//noinspection DuplicatedCode\n\
	KILL(psThing);\n\
	KILL(psOther);\n\
	//noinspection DeadStore\n\
	STOP;\n\
}\n");

	sz.Init();
	cIndex.Print(&sz);
	szSuppressions = strstr(sz.Text(), "//noinspection");
	AssertNotNull(szSuppressions);
	AssertString("\
//noinspection UnusedStaticFunction\n\
  S.cpp:6:1 to 6:8\n\
//noinspection DuplicatedCode\n\
  S.cpp:10:2 to 10:7\n\
//noinspection DeadStore\n\
  S.cpp:13:2 to 13:6\n", szSuppressions);
	sz.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndexMemberNameStart(void)
{
	AssertSize(6, FindCPPMemberNameStart("CMap::Add(Ptr<CImage>)"));
	AssertSize(21, FindCPPMemberNameStart("CHolder<CA::CB>::CC::Get(int)"));
	AssertSize(8, FindCPPMemberNameStart("ns::CA::operator()()"));
	AssertSize(0, FindCPPMemberNameStart("Free(int)"));
	AssertSize(0, FindCPPMemberNameStart("CMap::miCount"));
	AssertSize(9, FindCPPKeyNameEnd("CMap::Add(Ptr<CImage>)", 6));
	AssertSize(7, FindCPPKeyNameEnd("CHolder<CA::CB>::Get(int)", 0));
	AssertSize(13, FindCPPKeyNameEnd("CMap::miCount", 6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCppIndex(void)
{
	BeginTests();

	TestCppIndexUnits();
	TestCppIndexMemberNameStart();
	TestCppIndexMacroStatements();
	TestCppIndexMacroSuppressions();
	TestCppIndexSignatures();
	TestCppIndexConstructorDefinitions();
	TestCppIndexSemanticPass();
	TestCppSemanticPassQueued();
	TestCppSemanticPassLambdaBodies();
	TestCppSemanticPassDeclarations();
	TestCppSemanticPassExceptionsOff();
	TestCppSemanticPassMemberPointers();
	TestCppSemanticPassIncompleteBase();
	TestCppSemanticPassUndeclaredTypes();
	TestCppSemanticPassRecordedEnum();
	TestCppSemanticPassHost();
	TestCppSemanticPassHostGlobals();
	TestCppSemanticPassEnumeratorChain();
	TestCppSemanticPassKept();
	TestCppSemanticPassTemplateAsItself();
	TestCppIndexTemplateInstances();
	TestCppIndexMemberHidingInstances();
	TestCppIndexMacroBodies();
	TestCppIndexMacroBodyMacros();
	TestCppIndexMacroNames();
	TestCppIndexMacroPlaces();
	TestCppIndexCLinkage();
	TestCppIndexInternalLinkage();
	TestCppIndexPrivateMember();
	TestCppIndexWriteRead();
	TestCppIndexSuppressions();
	TestCppIndexSuppressedNames();
	TestCppIndexThreadMarks();
	TestCppIndexThreadResumes();
	TestCppIndexBodies();
	TestCppIndexContainers();
	TestCppIndexUsageTypes();
	TestCppIndexTypedefFlag();
	TestCppIndexSemanticPassWarnings();
	TestCppIndexOverrides();
	TestCppIndexAnyBase();
	TestCppIndexRemoveFile();
	TestCppIndexRemoveFileHierarchy();
	TestCppIndexVariableTemplateSpecialisation();
	TestCppIndexOffsetof();
	TestCppIndexLabels();

	TestStatistics();
}
