#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/HeaderFileMap.h"
#include "CppCompilerLib/HeaderFiles.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPHeaderIndex.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "TestLib/Assert.h"


//How a unit uses the header index it is parsed with.
enum ETestLazyUnit
{
	TLU_Whole,		//It has none.
	TLU_Records,	//It parses everything, and adds what its headers declare.
	TLU_Reads,		//It leaves unparsed what the index has, and adds nothing.
	TLU_Both,		//Both, as a build's units do.
};


//Headers held in memory, and the index of their declarations.
struct STestLazyHeaders
{
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaders;
	CCPPHeaderIndex		cIndex;

	void	Init(void);
	void	Kill(void);
	void	Add(const char* szFileName, const char* szText);
};


//A unit parsed, and checked if it is asked to be.
struct STestLazyUnit
{
	CTranslationUnit	cFile;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;

	void	Init(STestLazyHeaders* psHeaders, ETestLazyUnit eUnit, const char* szSource, CArrayChars* paszWhole = NULL);
	void	Kill(void);
	void	Places(const char* szFile, CChars* pszDest);
	void	Types(CChars* pszDest);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestLazyHeaders::Init(void)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");
	cFileUtil.AppendToPath(&szDirectory, "SFT");
	cHeaderFiles.Init();
	cHeaders.Init(szDirectory.Text(), &cHeaderFiles, false, false);
	szDirectory.Kill();
	cIndex.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestLazyHeaders::Kill(void)
{
	cIndex.Kill();
	cHeaders.Kill();
	cHeaderFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestLazyHeaders::Add(const char* szFileName, const char* szText)
{
	cHeaders.AddFile((char*)szFileName)->SetContents((char*)szText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestLazyUnit::Init(STestLazyHeaders* psHeaders, ETestLazyUnit eUnit, const char* szSource, CArrayChars* paszWhole)
{
	CCPPPreprocessor	cPreprocessor;

	cFile.Init("Unit.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	cPreprocessor.AddIncludeDirectory(&psHeaders->cHeaders);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	if (eUnit != TLU_Whole)
	{
		cParser.SetHeaderIndex(&psHeaders->cIndex, eUnit != TLU_Records, eUnit != TLU_Reads);
	}
	cParser.SetWholeHeaders(paszWhole);
	cParser.Parse();
	cPass.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestLazyUnit::Kill(void)
{
	cPass.Kill();
	cParser.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The unit is checked, and what is named in the file whose name ends szFile
// is written: a line each, sorted, "line:column symbol".
//
//////////////////////////////////////////////////////////////////////////
void STestLazyUnit::Places(const char* szFile, CChars* pszDest)
{
	CCPPIndex			cIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CArrayChars			aszLines;
	CChars				sz;
	size				i;
	size				j;

	cPass.Check(&cTree);
	cIndex.Init();
	cIndex.AddUnit(&cTokeniser, &cTree, &cPass);
	aszLines.Init();
	for (i = 0; i < cIndex.NumSymbols(); i++)
	{
		pcSymbol = cIndex.GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			sz.Init(cIndex.GetFileName(psLocation->uiFile));
			if (sz.EndsWith(szFile))
			{
				sz.Clear();
				sz.Append(psLocation->iLine + 1)->Append(':')->Append(psLocation->iColumn + 1)->Append(' ')->Append(pcSymbol->mszKey);
				aszLines.Add(sz.Text());
			}
			sz.Kill();
		}
	}
	aszLines.QuickSort();
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszDest->Append(aszLines.GetText(i))->AppendNewLine();
	}
	aszLines.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The types of the expressions under pcNode, in their order.
//
//////////////////////////////////////////////////////////////////////////
static void TestCppLazyTypes(CCPPSemanticPass* pcPass, CCPPSyntax* pcNode, CChars* pszDest)
{
	SCPP65Type*	psType;
	size		i;

	psType = pcPass->GetType(pcNode);
	if (psType)
	{
		pcPass->AppendType(psType, pszDest);
		pszDest->Append("; ");
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		if (pcNode->GetChild(i))
		{
			TestCppLazyTypes(pcPass, pcNode->GetChild(i), pszDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The unit is checked and the check kept: the types it gives the
// expressions of the unit's own last declaration.
//
//////////////////////////////////////////////////////////////////////////
void STestLazyUnit::Types(CChars* pszDest)
{
	CCPPSyntax*	pcRoot;

	cPass.Check(&cTree, NULL, true);
	pcRoot = (CCPPSyntax*)cTree.GetRoot();
	TestCppLazyTypes(&cPass, pcRoot->GetChild(pcRoot->NumChildren() - 1), pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// szSource, a unit of the headers, names the same things in the file whose
// name ends szFile and has the same errors parsed whole and leaving
// unparsed what the header index has.  How many declarations it left, how
// many of those it used and how many of those it read are given, to say the
// comparison was of a lazy unit.
//
//////////////////////////////////////////////////////////////////////////
static void TestCppLazySame(STestLazyHeaders* psHeaders, const char* szSource, const char* szFile, size uiSkipped, size uiLoaded, size uiRead)
{
	STestLazyUnit	sWhole;
	STestLazyUnit	sLazy;
	CChars			szWhole;
	CChars			szLazy;

	szWhole.Init();
	szLazy.Init();
	sWhole.Init(psHeaders, TLU_Whole, szSource);
	sWhole.Places(szFile, &szWhole);
	sLazy.Init(psHeaders, TLU_Reads, szSource);
	sLazy.Places(szFile, &szLazy);
	AssertString(szWhole.Text(), szLazy.Text());
	AssertString(sWhole.cPass.GetErrors()->Text(), sLazy.cPass.GetErrors()->Text());
	AssertInt(sWhole.cParser.NumErrors(), sLazy.cParser.NumErrors());
	AssertSize(uiSkipped, sLazy.cParser.NumLazySkipped());
	AssertSize(uiLoaded, sLazy.cParser.NumLazyLoaded());
	AssertSize(uiRead, sLazy.cParser.NumLazyRead());
	sLazy.Kill();
	sWhole.Kill();
	szLazy.Kill();
	szWhole.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szPlace (as Places writes it) is named in the file whose name ends szFile
// by szSource parsed whole, and by it leaving its headers unparsed.
//
//////////////////////////////////////////////////////////////////////////
static void TestCppLazyNames(STestLazyHeaders* psHeaders, const char* szSource, const char* szFile, const char* szPlace)
{
	STestLazyUnit	sUnit;
	CChars			sz;

	sz.Init();
	sUnit.Init(psHeaders, TLU_Whole, szSource);
	sUnit.Places(szFile, &sz);
	AssertTrue(sz.Contains(szPlace));
	sUnit.Kill();
	sz.Clear();
	sUnit.Init(psHeaders, TLU_Reads, szSource);
	sUnit.Places(szFile, &sz);
	AssertTrue(sz.Contains(szPlace));
	AssertTrue(sUnit.cParser.NumLazyLoaded() < sUnit.cParser.NumLazySkipped());
	sUnit.Kill();
	sz.Kill();
}


#define TEST_LAZY_FOO "\
class CFoo\n\
{\n\
public:\n\
	int		miCount;\n\
	void	Init(void);\n\
	void	Init(int iCount);\n\
	int		Get(void) const { return miCount; }\n\
};\n\
class CBar\n\
{\n\
public:\n\
	CFoo	mcFoo;\n\
	void	Init(void) { mcFoo.Init(2); }\n\
};\n\
enum EKind { KIND_ONE, KIND_TWO };\n\
template<class M> class CHolder\n\
{\n\
public:\n\
	M*		mp;\n\
	CFoo	mcOwn;\n\
	void	Start(void) { mp->Init(); mcOwn.Init(); }\n\
	M*		Get(void);\n\
};\n\
template<class M> M* CHolder<M>::Get(void) { return mp; }\n\
inline int Pick(int i) { return i; }\n\
inline int Pick(CFoo* pc) { return pc->Get(); }\n"


//////////////////////////////////////////////////////////////////////////
//
// A unit that only records its headers' declarations leaves none unparsed,
// even one the index has.  One that only reads leaves those unparsed, and
// parses a header the index hasn't without adding to it: what it leaves
// doesn't depend on the units before it but for the ones that recorded.
// One that does both, as a build's do, adds what it parses.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersModes(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;
	size				uiRecorded;

	sHeaders.Init();
	sHeaders.Add("Foo.h", TEST_LAZY_FOO);
	sHeaders.Add("Other.h", "struct SOther { int i; };\nstruct SAnother { int i; };\n");

	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n");
	AssertSize(0, sUnit.cParser.NumLazySkipped());
	uiRecorded = sHeaders.cIndex.NumDeclarations();
	AssertSize(7, uiRecorded);
	sUnit.Kill();

	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n");
	AssertSize(0, sUnit.cParser.NumLazySkipped());
	AssertSize(uiRecorded, sHeaders.cIndex.NumDeclarations());
	sUnit.Kill();

	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Other.h\"\n");
	AssertSize(7, sUnit.cParser.NumLazySkipped());
	AssertSize(uiRecorded, sHeaders.cIndex.NumDeclarations());
	sUnit.Kill();

	sUnit.Init(&sHeaders, TLU_Both, "#include \"Foo.h\"\n#include \"Other.h\"\n");
	AssertSize(7, sUnit.cParser.NumLazySkipped());
	AssertSize(uiRecorded + 2, sHeaders.cIndex.NumDeclarations());
	sUnit.Kill();

	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Other.h\"\n");
	AssertSize(9, sUnit.cParser.NumLazySkipped());
	sUnit.Kill();
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A header said to be parsed whole is, though the index has it, and its own
// code is checked in a unit that doesn't use it.  The unit's other headers
// are left unparsed all the same, but what the whole one uses of them.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersWhole(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;
	CArrayChars			aszWhole;
	CChars				sz;

	sHeaders.Init();
	sHeaders.Add("Foo.h", TEST_LAZY_FOO);
	sHeaders.Add("Edited.h", "struct SEdited { CFoo c; void Init(void) { c.Init(); } };\nstruct SOther { int i; };\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n#include \"Edited.h\"\n");
	sUnit.Kill();

	sz.Init();
	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Edited.h\"\n");
	AssertSize(9, sUnit.cParser.NumLazySkipped());
	sUnit.Places("Edited.h", &sz);
	AssertString("", sz.Text());
	sUnit.Kill();

	aszWhole.Init();
	aszWhole.Add("NoSuchHeader.h");
	aszWhole.Add(sHeaders.cHeaders.GetFile((char*)"Edited.h")->FullName());
	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Edited.h\"\n", &aszWhole);
	AssertSize(7, sUnit.cParser.NumLazySkipped());
	sUnit.Places("Edited.h", &sz);
	AssertTrue(sz.Contains("1:46 CFoo::Init()"));
	AssertTrue(sz.Contains("2:8 SOther"));
	AssertSize(1, sUnit.cParser.NumLazyLoaded());
	sUnit.Kill();
	aszWhole.Kill();
	sz.Kill();
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit that leaves its headers' declarations unparsed until it uses them
// names the same things as one that parses them all, and its check finds
// the same: members through an object, overloads, a template's instance,
// members defined outside their class, and a class nothing names before
// the check is in the body of a function.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersNames(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;

	sHeaders.Init();
	sHeaders.Add("Foo.h", TEST_LAZY_FOO);
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n");
	sUnit.Kill();

	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\nvoid CFoo::Init(void) { miCount = 0; }\nvoid Use(CFoo* pc) { pc->Init(); pc->Init(1); pc->miCount = pc->Get(); }\n", "Unit.cpp", 7, 1, 1);
	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\nint Use(void) { CBar c; c.Init(); c.mcFoo.Init(); return Pick(&c.mcFoo) + Pick(KIND_TWO); }\n", "Unit.cpp", 7, 5, 5);
	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\nvoid Use(void) { CHolder<CBar> c; c.Start(); c.Get()->Init(); }\n", "Unit.cpp", 7, 4, 4);
	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\nint Use(void) { return 1; }\n", "Unit.cpp", 7, 0, 0);

	//What is wrong in the unit is as wrong.
	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\nint Use(CFoo* pc) { pc->Init(pc, 1); return pc->Get(3); }\n", "Unit.cpp", 7, 1, 1);
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A header's own code is checked in the units that use it: mcOwn.Init() in
// the template and mcFoo.Init(2) in CBar are resolved where the unit names
// them, the first of them only while the unit is checked, and not in one
// that doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersOwnCode(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;
	CChars				sz;

	sHeaders.Init();
	sHeaders.Add("Foo.h", TEST_LAZY_FOO);
	sHeaders.Add("Uses.h", "inline void UseHolder(void) { CHolder<CBar> c; c.Start(); }\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n#include \"Uses.h\"\n");
	sUnit.Kill();

	sz.Init();
	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Uses.h\"\nvoid Use(CFoo* pc) { pc->Init(); }\n");
	sUnit.Places("Foo.h", &sz);
	AssertFalse(sz.Contains("21:39 "));
	AssertFalse(sz.Contains("13:26 "));
	sUnit.Kill();
	sz.Clear();

	//UseHolder is named by nothing until its call is checked.
	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Foo.h\"\n#include \"Uses.h\"\nvoid Use(void) { UseHolder(); }\n");
	sUnit.Places("Foo.h", &sz);
	AssertTrue(sz.Contains("21:39 CFoo::Init()"));
	AssertTrue(sz.Contains("21:25 CBar::Init()"));
	AssertTrue(sz.Contains("13:26 CFoo::Init(int)"));
	sUnit.Kill();
	sz.Kill();

	TestCppLazySame(&sHeaders, "#include \"Foo.h\"\n#include \"Uses.h\"\nvoid Use(void) { UseHolder(); EKind e; e = KIND_ONE; Pick(e); }\n", "Foo.h", 8, 8, 8);
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Area is found by its argument's class (Draw::SPoint) and by nothing else,
// so it is parsed while the call is checked, and SWork, which it uses, with
// it.  (The call is in a member function, which is checked once everything
// is declared.)  The check takes them in: SWork's member function is checked, and so is
// SLater's, of which there is only a pointer, as they are when everything was
// parsed at the start.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersInCheck(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;

	sHeaders.Init();
	sHeaders.Add("Draw.h", "\
namespace Draw\n\
{\n\
struct SPoint { int x; };\n\
struct SInner { void Go(void); void Go(int i); };\n\
struct SWork { SInner sInner; void Do(void) { sInner.Go(2); } };\n\
template<class T> struct SKeep { T* mp; SInner sInner; void Do(void) { sInner.Go(); mp->Do(); } };\n\
struct SLater { SInner sInner; void Do(void) { sInner.Go(4); } };\n\
inline int Area(SPoint p) { SWork s; SKeep<SWork> k; SLater* pLater; pLater = 0; s.Do(); k.Do(); return p.x; }\n\
struct SUnused { SInner sInner; void Do(void) { sInner.Go(3); } };\n\
}\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Draw.h\"\n");
	sUnit.Kill();
	TestCppLazySame(&sHeaders, "#include \"Draw.h\"\nstruct SUser { int Use(Draw::SPoint p) { return Area(p); } };\n", "Unit.cpp", 7, 6, 6);
	TestCppLazyNames(&sHeaders, "#include \"Draw.h\"\nstruct SUser { int Use(Draw::SPoint p) { return Area(p); } };\n", "Draw.h", "5:54 Draw::SInner::Go(int)\n");
	TestCppLazyNames(&sHeaders, "#include \"Draw.h\"\nstruct SUser { int Use(Draw::SPoint p) { return Area(p); } };\n", "Draw.h", "7:55 Draw::SInner::Go(int)\n");
	TestCppLazyNames(&sHeaders, "#include \"Draw.h\"\nstruct SUser { int Use(Draw::SPoint p) { return Area(p); } };\n", "Draw.h", "6:79 Draw::SInner::Go()\n");
	TestCppLazyNames(&sHeaders, "#include \"Draw.h\"\nstruct SUser { int Use(Draw::SPoint p) { return Area(p); } };\n", "Draw.h", "6:89 Draw::SWork::Do()\n");

	//A function better than one declared where the call is, a function template, and the functions of a range for.
	sHeaders.Add("More.h", "\
namespace More\n\
{\n\
struct SMore { int a[3]; };\n\
inline int Size(const SMore& s) { return s.a[0]; }\n\
template<class T> T Twice(T t, int i) { t.a[i] = Size(t); return t; }\n\
inline int* begin(SMore& s) { return s.a; }\n\
inline int* end(SMore& s) { return s.a + 3; }\n\
}\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"More.h\"\n");
	sUnit.Kill();
	TestCppLazySame(&sHeaders, "#include \"More.h\"\nstruct SAny { int i; SAny(const More::SMore& s) : i(1) {} };\nint Size(SAny s) { return s.i; }\nint Use(More::SMore s) { return Size(s); }\n", "Unit.cpp", 5, 2, 2);
	TestCppLazySame(&sHeaders, "#include \"More.h\"\nint Use(More::SMore s) { return Twice(s, 1).a[1]; }\n", "Unit.cpp", 5, 3, 3);
	TestCppLazySame(&sHeaders, "#include \"More.h\"\nint Use(More::SMore s) { int n; n = 0; for (int i : s) { n += i; } return n; }\n", "Unit.cpp", 5, 3, 3);
	TestCppLazySame(&sHeaders, "#include \"More.h\"\ntemplate<class T> int Any(T t) { return Size(t); }\nint Use(More::SMore s) { return Any(s) + sizeof(Size(s)); }\n", "Unit.cpp", 5, 2, 2);
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A kept check of a unit that left its headers unparsed gives its
// expressions the types a whole tree's gives them.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersTypes(void)
{
	static const char*	szSource = "#include \"Foo.h\"\nint Use(CHolder<CBar>* pc) { pc->Start(); return pc->Get()->mcFoo.Get() + Pick(&pc->mcOwn) + KIND_TWO; }\n";
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;
	CChars				szWhole;
	CChars				szLazy;

	sHeaders.Init();
	sHeaders.Add("Foo.h", TEST_LAZY_FOO);
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Foo.h\"\n");
	sUnit.Kill();

	szWhole.Init();
	sUnit.Init(&sHeaders, TLU_Whole, szSource);
	sUnit.Types(&szWhole);
	sUnit.Kill();
	szLazy.Init();
	sUnit.Init(&sHeaders, TLU_Reads, szSource);
	sUnit.Types(&szLazy);
	AssertTrue(sUnit.cParser.NumLazySkipped() > 0);
	sUnit.Kill();
	AssertTrue(szWhole.Contains("CBar*; CHolder<CBar>*; "));
	AssertString(szWhole.Text(), szLazy.Text());
	szLazy.Kill();
	szWhole.Kill();
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A header declaration with something wrong in it is parsed by every unit
// that includes it, and each says so, whether or not it uses it: which
// units didn't parse is then the same as with every header parsed.
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersWrong(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;

	sHeaders.Init();
	sHeaders.Add("Wrong.h", "struct SRight { int i; };\ninline int Wrong(void) { int i; i = ; return 1; }\nstruct SAfter { int i; };\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Wrong.h\"\n");
	AssertInt(1, sUnit.cParser.NumErrors());
	sUnit.Kill();
	sUnit.Init(&sHeaders, TLU_Reads, "#include \"Wrong.h\"\nint Use(void) { return 2; }\n");
	AssertInt(1, sUnit.cParser.NumErrors());
	AssertSize(2, sUnit.cParser.NumLazySkipped());
	sUnit.Kill();
	TestCppLazySame(&sHeaders, "#include \"Wrong.h\"\nint Use(void) { SAfter s; s.i = Wrong(); return s.i; }\n", "Unit.cpp", 2, 1, 1);
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration is read back from what the unit that recorded it found only
// where its names outside itself still mean the same.  Where the unit has
// declared another of the name before it, nearer or first, it is parsed
// there, and means what a whole parse of the unit says.  One declared after
// it changes nothing.  (The outer one is read where the names are compared,
// so it is used too.  The namespace is opened by the first header, as a
// block finds the namespace it is in by where it was first opened.)
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeadersNearerName(void)
{
	STestLazyHeaders	sHeaders;
	STestLazyUnit		sUnit;

	sHeaders.Init();
	sHeaders.Add("Size.h", "struct SSize { int iWidth; };\nenum { LIMIT = 3 };\nvoid Take(char c);\nnamespace Draw { struct SFirst { int i; }; }\n");
	sHeaders.Add("Shape.h", "namespace Draw\n{\nstruct SShape { SSize sSize; };\ninline int Limit(void) { return LIMIT; }\ninline void Give(void) { Take(1); }\n}\n");
	sUnit.Init(&sHeaders, TLU_Records, "#include \"Size.h\"\n#include \"Shape.h\"\n");
	sUnit.Kill();

	//Nothing nearer.
	TestCppLazySame(&sHeaders, "#include \"Size.h\"\n#include \"Shape.h\"\nint Use(Draw::SShape* ps) { return ps->sSize.iWidth; }\n", "Unit.cpp", 7, 2, 2);

	//Another class.
	TestCppLazySame(&sHeaders, "#include \"Size.h\"\nnamespace Draw { struct SSize { char c; int iWidth; }; }\n#include \"Shape.h\"\nint Use(Draw::SShape* ps) { return ps->sSize.iWidth + ps->sSize.c; }\n", "Unit.cpp", 7, 2, 1);

	//Another kind of thing, and another function.
	TestCppLazyNames(&sHeaders, "#include \"Size.h\"\nnamespace Draw { int LIMIT; }\n#include \"Shape.h\"\nint Use(void) { return Draw::Limit(); }\n", "Shape.h", "4:33 Draw::LIMIT\n");
	TestCppLazyNames(&sHeaders, "#include \"Size.h\"\nnamespace Draw { void Take(int i); }\n#include \"Shape.h\"\nvoid Use(void) { Draw::Give(); }\n", "Shape.h", "5:26 Draw::Take(int)\n");

	//One after it.
	TestCppLazySame(&sHeaders, "#include \"Size.h\"\n#include \"Shape.h\"\nnamespace Draw { struct SSize { char c; }; }\nint Use(Draw::SShape* ps) { return ps->sSize.iWidth; }\n", "Unit.cpp", 7, 2, 2);
	sHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCppLazyHeaders(void)
{
	BeginTests();

	TestCppLazyHeadersModes();
	TestCppLazyHeadersWhole();
	TestCppLazyHeadersNames();
	TestCppLazyHeadersOwnCode();
	TestCppLazyHeadersInCheck();
	TestCppLazyHeadersTypes();
	TestCppLazyHeadersWrong();
	TestCppLazyHeadersNearerName();

	TestStatistics();
}
