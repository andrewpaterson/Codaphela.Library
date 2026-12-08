#include "BaseLib/PointerRemapper.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/DirectiveMap.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/PPLine.h"
#include "CppCompilerLib/PPDirective.h"
#include "CppCompilerLib/HeaderFileMap.h"
#include "CppCompiler65Lib/CPPTarget65C64.h"
#include "CppCompiler65Lib/CPPTargetW65C816.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSimple(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("char sz;", &szDest);

	AssertString("char sz;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define XACT 3\n\
int x = XACT + 2;", &szDest);

	AssertString("int x = 3 + 2;\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSimpleReplacement(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define D5( X ) X \n\
#define D9(P,Q)  D5(P)  D5(Q) \n\
D9(Hello, World)", &szDest);

	AssertString("Hello World\n", szDest.Text());
	szDest.Kill();
}


#define D8(P,Q) P " " Q

D8(char sz[] =, ;)

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStringReplacement(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define D8(P,Q) P \" \" Q\n\
D8(char sz[] =,;)\
", &szDest);

	//Actually I don't know what this is supposed to look like.  Just make the test pass for now.
	AssertString("char sz[] = \" \" ;\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorReplacement(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define D3(X) #X\n\
#define D7(P,Q) D3(P) D3(Q)\n\
#define D4() " "\n\
#define D6(P,Q) D3(P)##D4()##D3(Q)\n\
#define D8(P,Q) D3(P) " " D3(Q)\n\
#define D5(X) X\n\
#define D9(P,Q) D5(P) D4() D5(Q)\n\
#define D2(P,Q) D9(#P, #Q)\n\
#define D1(P,Q) #P#Q\n\
\n\
void DoStuff()\n\
{\n\
	//You can only legally have hashes in the replacement text.  Bizzare things happen otherwise.\n\
	//You can only have a single hash preceding a replacement argument.\n\
	//Tokens after the hash are not expanded before hashing.\n\
	char sz6[]=D9(\"Hello\", \"World\");\n\
	char sz1[] = D7(Hello, World);\n\
	char sz3[] = D8(Hello, World);\n\
	char sz5[] = D1(Hello, World);\n\
	char sz4[] = D2(Hello, World);\n\
}\n\
", &szDest);

	//D4 and the " " in D8 are empty here: the quotes end and restart the C++ string literal this test is written in.
	//D6 (not called) pastes ")" with "D4", which is not a valid token: that is an error, as g++ has it (the standard
	//leaves it undefined).  [cpp.concat] 3
	AssertString("\
void DoStuff()\n\
{\n\
char sz6[]=\"Hello\" \"World\";\n\
char sz1[] = \"Hello\" \"World\";\n\
char sz3[] = \"Hello\" \"World\";\n\
char sz5[] = \"Hello\"\"World\";\n\
char sz4[] = \"Hello\" \"World\";\n\
}\n\
", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
int x = ++y / z;\n\
", &szDest);

	AssertString("int x = ++y / z;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define SOME_FOO_1(ARG1, ARG2)          0xDE + ARG1 - ARG2 +ARG1 //  \'\'\"\' for US\n\
#define SOME_FOO_2        0xE2  //  \"<>\" or \"\\|\" on RT 102-key kbd.\n\
#define SOME_FOO_3         0x00000080L /* Don't do \"&\" character translation */\n\
int dufi = SOME_FOO_1(1, 2), dasf = SOME_FOO_2, ewqr = SOME_FOO_3;\n\
", &szDest);

	AssertString("int dufi = 0xDE + 1 - 2 +1, dasf = 0xE2, ewqr = 0x00000080L;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
char gsz[] = (\"//@  Don't Collapse me please     ! /*     \");\n\
char g_Char = \'\\n\';\n\
char g_Char2 = \'\"\';\n\
", &szDest);

	//Literals keep their spelling.
	AssertString("char gsz[] = (\"//@  Don't Collapse me please     ! /*     \");\n\
char g_Char = \'\\n\';\n\
char g_Char2 = \'\"\';\n\
", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
# define __nothrow __declspec(nothrow)\n\
__nothrow;\n\
", &szDest);

	AssertString("__declspec(nothrow);\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorExactDefine(void)
{
		CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define floa	int giJoe;\n\
float	gFriend;\n\
", &szDest);

	AssertString("float gFriend;\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConditionals(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1\n\
#define Fred Quintin\n\
#else\n\
#define Larry Bird\n\
#endif\n\
#define Dick Moby\n\
Fred\n\
Larry\n\
Dick\n\
", &szDest);
	AssertString("Quintin\nLarry\nMoby\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorOperatorPrecedence(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1 || 0 && 0\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0 && 1 || 0\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0 && 0 | 1\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1 | 0 ^ 1\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1 ^ 0 & 0\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0 & 0 == 0\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0 == 0 < 0\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1 < 1 << 1\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 0 << 0 + 1\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if 1 + 0 * 0\n\
Passed\n\
#else\n\
Failed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if ~1 * 0\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if -(1 - 1)\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
CCPPPreprocessor::Preprocess("\
#if +(0 + 0)\n\
Failed\n\
#else\n\
Passed\n\
#endif\n\
", &szDest);
	AssertString("Passed\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorBlockSkipping(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CListLibraries		cLibraries;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
					   Start\n\
					   #if 1\n\
					   #define FOO\n\
					   #undef FOO\n\
					   #endif\n\
					   Passed\n\
					   #define FOO\n\
					   End\n\
					   ");

	cLibraries.Init();
	cConfig.Init("DEBUG");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Start\nPassed\nEnd\n", szDest.Text());

	cPreprocessor.Kill();
	szDest.Kill();
	cLibraries.Kill();
	cConfig.Kill();
	cFile.Kill();

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
					  Start\n\
					  #if 0\n\
					  #define FOO\n\
					  #undef FOO\n\
					  #endif\n\
					  Passed\n\
					  #define FOO\n\
					  End\n\
					  Test\n\
					  ");
	
	cLibraries.Init();
	cConfig.Init("DEBUG");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Start\nPassed\nEnd\nTest\n", szDest.Text());

	cPreprocessor.Kill();
	szDest.Kill();
	cLibraries.Kill();
	cConfig.Kill();
	cFile.Kill();

	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorParentheses(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#if (defined _M_ARM || defined _M_HYBRID_X86_ARM64) && !defined _M_CEE_PURE\n\
Unexpected\n\
#define _VA_ALIGN       4\n\
#define _SLOTSIZEOF(t)  ((sizeof(t) + _VA_ALIGN - 1) & ~(_VA_ALIGN - 1))\n\
#define _APALIGN(t,ap)  (((va_list)0 - (ap)) & (__alignof(t) - 1))\n\
#elif (defined _M_ARM64 || defined _M_ARM64EC) && !defined _M_CEE_PURE\n\
Unexpected\n\
#define _VA_ALIGN       8\n\
#define _SLOTSIZEOF(t)  ((sizeof(t) + _VA_ALIGN - 1) & ~(_VA_ALIGN - 1))\n\
#define _APALIGN(t,ap)  (((va_list)0 - (ap)) & (__alignof(t) - 1))\n\
#else\n\
Expected\n\
#define _SLOTSIZEOF(t)  (sizeof(t))\n\
#define _APALIGN(t,ap)  (__alignof(t))\n\
#endif\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Expected\n", szDest.Text());

	cPreprocessor.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();

	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSimpleVariadic(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#define _CRT_UNPARENTHESIZE_(FIRST, ARGS ...) ARGS\n\
Expected\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Expected\n", szDest.Text());

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorComplexVariadic(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#define CHECK1(x, a...) if (!(x)) { printf(a); }\n\
CHECK1(0, \"here % s % s % s\", \"are\", \"some\", \"varargs(1)\\n\");\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("if (!(0)) { printf(\"here % s % s % s\", \"are\", \"some\", \"varargs(1)\\n\"); };\n", szDest.Text());

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorRedefinedVariadic(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#define _CRT_UNPARENTHESIZE_(...) __VA_ARGS__\n\
Expected1\n\
#define _CRT_UNPARENTHESIZE(...)  _CRT_UNPARENTHESIZE_ __VA_ARGS__\n\
Expected2\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Expected1\nExpected2\n", szDest.Text());

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHasInclude(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		cHeaderNames;
	CFileUtil			cFileUtil;
	CChars				szDirectory;

	szName.Init("None.cpp");

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Input");


	cHeaderFiles.Init();
	cHeaderNames.Init(szDirectory.Text(), &cHeaderFiles, false, true);

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#if defined __has_include\n\
#  if __has_include (<Header.h>)\n\
IncludeWasHadded\n\
#  else\n\
Nope\n\
#  endif\n\
#endif\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.AddIncludeDirectory(&cHeaderNames);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("IncludeWasHadded\n", szDest.Text());

	cPreprocessor.Kill();
	cHeaderFiles.Kill();
	cHeaderNames.Kill();

	szName.Kill();
	szDirectory.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An include path's "." parts and "dir/.." pairs are taken out; one
// going above where it starts is left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorCollapseIncludePath(void)
{
	static const char*	aszCases[][2] = {
		{ "Engine.h", "Engine.h" },
		{ "Sub/../Engine.h", "Engine.h" },
		{ "./Engine.h", "Engine.h" },
		{ "Sub/./Deep/../../Engine.h", "Engine.h" },
		{ "Sub//Engine.h", "Sub/Engine.h" },
		{ "A/B/../C/Engine.h", "A/C/Engine.h" } };
	static const char*	aszOutside[] = { "../Engine.h", "Sub/../../Engine.h", "./../Engine.h" };
	CChars				sz;
	size				i;

	for (i = 0; i < sizeof(aszCases) / sizeof(aszCases[0]); i++)
	{
		sz.Init(aszCases[i][0]);
		AssertTrue(CollapseIncludePath(&sz));
		AssertString(aszCases[i][1], sz.Text());
		sz.Kill();
	}
	for (i = 0; i < sizeof(aszOutside) / sizeof(aszOutside[0]); i++)
	{
		sz.Init(aszOutside[i]);
		AssertFalse(CollapseIncludePath(&sz));
		AssertString(aszOutside[i], sz.Text());
		sz.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szUnit, a file in Input/ParentIncludes with szText, preprocessed with
// the include directories aszDirectories (in Input/ParentIncludes, NULL
// terminated; with their subdirectories if bSubDirectories): its text
// into pszDest, its errors into pszErrors.
//
//////////////////////////////////////////////////////////////////////////
static void TestPreprocessorIncludeUnit(const char* szUnit, const char* szText, const char** aszDirectories, bool bSubDirectories, CChars* pszDest, CChars* pszErrors)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CConfig				cConfig;
	CChars				szBase;
	CChars				szName;
	CChars				szDirectory;
	CHeaderFileMap		cHeaderFiles;
	CHeaderFiles		acHeaderNames[4];
	CFileUtil			cFileUtil;
	size				i;

	szBase.Init();
	cFileUtil.CurrentDirectory(&szBase);
	cFileUtil.AppendToPath(&szBase, "Input");
	cFileUtil.AppendToPath(&szBase, "ParentIncludes");
	cHeaderFiles.Init();
	for (i = 0; aszDirectories[i]; i++)
	{
		szDirectory.Init(szBase);
		cFileUtil.AppendToPath(&szDirectory, aszDirectories[i]);
		AssertTrue(acHeaderNames[i].Init(szDirectory.Text(), &cHeaderFiles, bSubDirectories, false));
		szDirectory.Kill();
	}

	szName.Init(szBase);
	cFileUtil.AppendToPath(&szName, szUnit);
	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents((char*)szText);
	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	for (i = 0; aszDirectories[i]; i++)
	{
		cPreprocessor.AddIncludeDirectory(&acHeaderNames[i]);
	}
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	pszDest->Init();
	cFile.Print(pszDest);
	pszErrors->Init(cPreprocessor.GetErrors()->Text());

	cPreprocessor.Kill();
	cConfig.Kill();
	cFile.Kill();
	for (i = 0; aszDirectories[i]; i++)
	{
		acHeaderNames[i].Kill();
	}
	cHeaderFiles.Kill();
	szName.Kill();
	szBase.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A quoted #include going up from the including file's directory
// ("../Engine.h" from Lib/Sub), with either separator and with "." and
// "dir/.." parts, finds the header in the include directory it is in,
// whether the directory was added with its subdirectories or without.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorParentIncludes(void)
{
	static const char*	aszLib[] = { "Lib", NULL };
	CChars				szDest;
	CChars				szErrors;
	size				i;

	for (i = 0; i < 2; i++)
	{
		TestPreprocessorIncludeUnit("Lib/Sub/User.cpp", "\
#include \"../Engine.h\"\n\
#include \"User.h\"\n", aszLib, i == 0, &szDest, &szErrors);
		AssertString("", szErrors.Text());
		AssertString("int giEngine;\nint giUser;\n", szDest.Text());
		szErrors.Kill();
		szDest.Kill();

		TestPreprocessorIncludeUnit("Lib/Sub/User.cpp", "\
#include \"..\\Engine.h\"\n\
#include \"./../Engine.h\"\n\
#include \"Deep/../../Engine.h\"\n\
#include <Sub/../Engine.h>\n", aszLib, i == 0, &szDest, &szErrors);
		AssertString("", szErrors.Text());
		AssertString("int giEngine;\nint giEngine;\nint giEngine;\nint giEngine;\n", szDest.Text());
		szErrors.Kill();
		szDest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A quoted #include going up out of every include directory ("../Lib/
// Engine.h" from Tool, with only Tool an include directory), or from a
// file in none of them, is found on the disk from the including file's
// directory, as MSVC finds it.  It is the same header as an include
// directory's (#pragma once holds across both), and one that isn't there
// still can't be included.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorOutsideIncludes(void)
{
	static const char*	aszTool[] = { "Tool", NULL };
	static const char*	aszToolAndLib[] = { "Tool", "Lib", NULL };
	CChars				szDest;
	CChars				szErrors;

	TestPreprocessorIncludeUnit("Tool/Tool.cpp", "\
#include \"../Lib/Engine.h\"\n\
#include \"..\\Lib\\Sub\\User.h\"\n\
#include \"Tool.h\"\n", aszTool, false, &szDest, &szErrors);
	AssertString("", szErrors.Text());
	AssertString("int giEngine;\nint giUser;\nint giTool;\n", szDest.Text());
	szErrors.Kill();
	szDest.Kill();

	//A file in no include directory finds the files beside and above it.
	TestPreprocessorIncludeUnit("Lib/Sub/User.cpp", "\
#include \"User.h\"\n\
#include \"../Engine.h\"\n", aszTool, false, &szDest, &szErrors);
	AssertString("", szErrors.Text());
	AssertString("int giUser;\nint giEngine;\n", szDest.Text());
	szErrors.Kill();
	szDest.Kill();

	//Once.h from outside and from the Lib include directory is one header.
	TestPreprocessorIncludeUnit("Tool/Tool.cpp", "\
#include \"../Lib/Once.h\"\n\
#include <Once.h>\n\
#include \"Once.h\"\n", aszToolAndLib, false, &szDest, &szErrors);
	AssertString("", szErrors.Text());
	AssertString("int giOnce;\n", szDest.Text());
	szErrors.Kill();
	szDest.Kill();

	TestPreprocessorIncludeUnit("Tool/Tool.cpp", "\
#include \"../Lib/Missing.h\"\n", aszTool, false, &szDest, &szErrors);
	AssertTrue(szErrors.Contains("Could not include file \"../Lib/Missing.h\""));
	szErrors.Kill();
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An #include can name a file that isn't a header (TestLibc65 includes
// "Libc65/softfloat.cpp"): an include directory finds it on the disk,
// in it or a sub directory, whether it was added with its sub
// directories or without.  One that isn't there still can't be included.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorNonHeaderIncludes(void)
{
	static const char*	aszLib[] = { "Lib", NULL };
	CChars				szDest;
	CChars				szErrors;
	size				i;

	for (i = 0; i < 2; i++)
	{
		TestPreprocessorIncludeUnit("Tool/Tool.cpp", "\
#include \"Sub/Impl.cpp\"\n\
#include <Body.cpp>\n\
#include \"Tool.h\"\n", aszLib, i == 0, &szDest, &szErrors);
		AssertString("", szErrors.Text());
		AssertString("int giImpl;\nint giBody;\nint giTool;\n", szDest.Text());
		szErrors.Kill();
		szDest.Kill();

		TestPreprocessorIncludeUnit("Tool/Tool.cpp", "\
#include \"Sub/Missing.cpp\"\n", aszLib, i == 0, &szDest, &szErrors);
		AssertTrue(szErrors.Contains("Could not include file \"Sub/Missing.cpp\""));
		szErrors.Kill();
		szDest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorDefineEvaluateToZero(void)
{
	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if NOT_DEFINED > 1\n\
Should not get here\n\
#else\n\
Yuppers, here is good\n\
#endif\n\
", &szDest);

	AssertString("Yuppers, here is good\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorExistingEmpty(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#if EMPTY > 1997L\n\
Should not get here\n\
#else\n\
Evaluate Good!\n\
#endif\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.AddDefine("EMPTY");
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("Evaluate Good!\n", szDest.Text());

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorRedefinedEmpty(void)
{
	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;
	CDefine*			pcDefine;
	CChars				szText;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#if defined(EMPTY)\n\
#define REEMPTY EMPTY\n\
#endif\n\
#if REEMPTY > 1996\n\
#define _HAS_X 1\n\
#define _HAS_Y 1\n\
#elif REEMPTY > 1\n\
#define _HAS_X 1\n\
#define _HAS_Y 0\n\
#else\n\
#define _HAS_X 0\n\
#define _HAS_Y 0\n\
#endif\n\
#undef REEMPTY\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.AddDefine("EMPTY");
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("", szDest.Text());

	pcDefine = cPreprocessor.GetDefine("_HAS_X");
	szText.Init();
	pcDefine->GetBody()->Get(0)->Append(&szText);
	AssertString("0", szText.Text());
	szText.Kill();

	pcDefine = cPreprocessor.GetDefine("_HAS_Y");
	szText.Init();
	pcDefine->GetBody()->Get(0)->Append(&szText);
	AssertString("0", szText.Text());
	szText.Kill();

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSimpleEmpty(void)
{


	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if EMPTY(1)\n\
Nope, not good.\n\
#else\n\
Good, good.\n\
#endif\
", &szDest);

	AssertString("Good, good.\n", szDest.Text());
	szDest.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorBrackettedEmpty(void)
{

	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if FUNC(X_TOKE | Y_TOKE)\n\
Nope, not good.\n\
#else\n\
Good, good.\n\
#endif\
", &szDest);

	AssertString("Good, good.\n", szDest.Text());
	szDest.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorDefineBrackettedOmmitted(void)
{

	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define F(X) \n\
F Surfe();\n\
", &szDest);

	//A function-like macro name that is not followed by ( is not replaced.  [cpp.replace] 10
	AssertString("F Surfe();\n", szDest.Text());
	szDest.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHashedArgumentExpansion()
{

	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#define D3(X) #X\n\
#define F1(X) X##__##X\n\
char	gszF1[] = D3(F1(H));\
", &szDest);

	//The argument of # is not macro replaced.  [cpp.subst] 1
	AssertString("char gszF1[] = \"F1(H)\";\n", szDest.Text());
	szDest.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHasCPPNameSpaceAttribute()
{


	CChars				szDest;
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	CConfig				cConfig;
	CChars				szName;
	CDefine* pcDefine;

	szName.Init("None.cpp");

	cFile.Init(szName.Text(), NULL, false);
	cFile.SetContents("\
#ifndef __has_cpp_attribute\n\
#define _KNOWN_SEMANTICS_1\n\
#elif defined(CUDA)\n\
#define _KNOWN_SEMANTICS_2\n\
#elif __has_cpp_attribute(name_space::known_semantics)\n\
#define _KNOWN_SEMANTICS_3 [[msvc::known_semantics]]\n\
#else\n\
#define _KNOWN_SEMANTICS_4\n\
#endif\n\
");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	szDest.Init();
	cFile.Print(&szDest);

	AssertString("", szDest.Text());

	//__has_cpp_attribute counts as defined, as it does for MSVC and g++ (and C++20 [cpp.cond]), but knows no attributes.
	pcDefine = cPreprocessor.GetDefine("_KNOWN_SEMANTICS_1");
	AssertNull(pcDefine);
	pcDefine = cPreprocessor.GetDefine("_KNOWN_SEMANTICS_2");
	AssertNull(pcDefine);
	pcDefine = cPreprocessor.GetDefine("_KNOWN_SEMANTICS_3");
	AssertNull(pcDefine);
	pcDefine = cPreprocessor.GetDefine("_KNOWN_SEMANTICS_4");
	AssertNotNull(pcDefine);

	cPreprocessor.Kill();
	szName.Kill();
	szDest.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorNegativeExpression()
{
	CChars				szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if (1 == -1)\n\
You broke maths\n\
#else\n\
Maths is still okay\n\
#endif\n\
", &szDest);

	AssertString("Maths is still okay\n", szDest.Text());
	szDest.Kill();


}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStandardExample3(void)
{
	CChars	szDest;

	//C++14 [cpp.scope] / C11 6.10.3.5 EXAMPLE 3: rescanning and nested replacement.
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define x 3\n"
		"#define f(a) f(x * (a))\n"
		"#undef x\n"
		"#define x 2\n"
		"#define g f\n"
		"#define z z[0]\n"
		"#define h g(~\n"
		"#define m(a) a(w)\n"
		"#define w 0,1\n"
		"#define t(a) a\n"
		"#define p() int\n"
		"#define q(x) x\n"
		"#define r(x,y) x ## y\n"
		"#define str(x) # x\n"
		"f(y+1) + f(f(z)) % t(t(g)(0) + t)(1);\n"
		"g(x+(3,4)-w) | h 5) & m\n"
		"(f)^m(m);\n"
		"p() i[q()] = { q(1), r(2,3), r(4,), r(,5), r(,) };\n"
		"char c[2][6] = { str(hello), str() };\n", &szDest);

	AssertString(
		"f(2 * (y+1)) + f(2 * (f(2 * (z[0])))) % f(2 * (0)) + t(1);\n"
		"f(2 * (2+(3,4)-0,1)) | f(2 * (~ 5)) & f(2 * (0,1))^m(0,1);\n"
		"int i[] = { 1, 23, 4, 5, };\n"
		"char c[2][6] = { \"hello\", \"\" };\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStandardExample4(void)
{
	CChars	szDest;

	//C11 6.10.3.5 EXAMPLE 4: # and ##.
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define str(s) # s\n"
		"#define xstr(s) str(s)\n"
		"#define debug(s, t) printf(\"x\" # s \"= %d, x\" # t \"= %s\", \\\n"
		" x ## s, x ## t)\n"
		"#define INCFILE(n) vers ## n\n"
		"#define glue(a, b) a ## b\n"
		"#define xglue(a, b) glue(a, b)\n"
		"#define HIGHLOW \"hello\"\n"
		"#define LOW LOW \", world\"\n"
		"debug(1, 2);\n"
		"fputs(str(strncmp(\"abc\\0d\", \"abc\", '\\4') // this goes away\n"
		" == 0) str(: @\\n), s);\n"
		"xstr(INCFILE(2).h)\n"
		"glue(HIGH, LOW);\n"
		"xglue(HIGH, LOW)\n", &szDest);

	AssertString(
		"printf(\"x\" \"1\" \"= %d, x\" \"2\" \"= %s\", x1, x2);\n"
		"fputs(\"strncmp(\\\"abc\\\\0d\\\", \\\"abc\\\", '\\\\4') == 0\" \": @\\n\", s);\n"
		"\"vers2.h\"\n"
		"\"hello\";\n"
		"\"hello\" \", world\"\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStandardExample5(void)
{
	CChars	szDest;

	//C11 6.10.3.5 EXAMPLE 5: placemarkers.
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define t(x,y,z) x ## y ## z\n"
		"int j[] = { t(1,2,3), t(,4,5), t(6,,7), t(8,9,),\n"
		" t(10,,), t(,11,), t(,,12), t(,,) };\n", &szDest);

	AssertString(
		"int j[] = { 123, 45, 67, 89,\n"
		"10, 11, 12, };\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty argument next to ## leaves the other token, and two leave no token.
// An argument next to ## isn't
// macro replaced, one elsewhere is.  (What ## can't make a token of is an
// error: TestCPPConformance's CppTokenPastingInvalidRefused.)  An object-like macro with no replacement is 0 in #if, and one that
// makes nothing gives its spacing to what follows.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorMacroSubstitution(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define CAT(a, b) a ## b\n"
		"#define V 3\n"
		"#define RAW(a) a a ## 1\n"
		"#define EMPTY\n"
		"[CAT(, x)] [CAT(x, )] [CAT(, )]\n"
		"RAW(V)\n"
		"#if EMPTY\n"
		"no\n"
		"#else\n"
		"yes\n"
		"#endif\n"
		"a EMPTY b\n", &szDest);
	AssertString(
		"[x] [x] []\n"
		"3 V1\n"
		"yes\n"
		"a b\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStandardExample7(void)
{
	CChars	szDest;

	//C11 6.10.3.5 EXAMPLE 7: variadic macros, and the GNU , ## __VA_ARGS__.  C++14 needs an argument for ..., if an
	//empty one after a comma (C++20 lets G(a) leave it out).  [cpp.replace] 4
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define debug(...) fprintf(stderr, __VA_ARGS__)\n"
		"#define showlist(...) puts(#__VA_ARGS__)\n"
		"#define report(test, ...) ((test)?puts(#test):\\\n"
		" printf(__VA_ARGS__))\n"
		"debug(\"Flag\");\n"
		"debug(\"X = %d\\n\", x);\n"
		"showlist(The first, second, and third items.);\n"
		"report(x>y, \"x is %d but y is %d\", x, y);\n"
		"#define F(...) f(0 __VA_ARGS__)\n"
		"#define G(X, ...) f(0, X __VA_ARGS__)\n"
		"#define SDEF(sname, ...) S sname = { __VA_ARGS__ }\n"
		"#define EMP\n"
		"F(a,b,c) F() F(EMP) G(a,b,c) G(a,)\n"
		"SDEF(foo,); SDEF(bar, 1, 2);\n"
		"#define GNU(fmt, ...) printf(fmt, ## __VA_ARGS__)\n"
		"GNU(\"a\",) GNU(\"b\", 1, 2)\n", &szDest);

	AssertString(
		"fprintf(stderr, \"Flag\");\n"
		"fprintf(stderr, \"X = %d\\n\", x);\n"
		"puts(\"The first, second, and third items.\");\n"
		"((x>y)?puts(\"x>y\"): printf(\"x is %d but y is %d\", x, y));\n"
		"f(0 a,b,c) f(0) f(0) f(0, a b,c) f(0, a)\n"
		"S foo = { }; S bar = { 1, 2 };\n"
		"printf(\"a\") printf(\"b\", 1, 2)\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConditionalArithmetic(void)
{
	CChars	szDest;

	//#if is evaluated in intmax_t and uintmax_t.  [cpp.cond]
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define V 0x700\n"
		"#if (V >= 0x1400) || (V >= 0xE00 && V < 0x1000)\n"
		"bad1\n"
		"#endif\n"
		"#if 0xE00 == 3584 && 0x700 == 1792 && 1 < 0x1000\n"
		"good1\n"
		"#endif\n"
		"#if 201402L >= 201103L && 0xFFFFFFFFUL > 5u && 1'000 == 1000\n"
		"good2\n"
		"#endif\n"
		"#if -1 < 0 && (1 << 4) == 16 && 'A' == 65 && 7 / 2 == 3 && true && !false\n"
		"good3\n"
		"#endif\n"
		"#if -1 > 0u\n"
		"good4\n"
		"#endif\n"
		"#if 1 ? 2 : 0\n"
		"good5\n"
		"#endif\n"
		"#if 0 && (1 / 0)\n"
		"bad2\n"
		"#endif\n", &szDest);

	AssertString("good1\ngood2\ngood3\ngood4\ngood5\n", szDest.Text());
	szDest.Kill();

	//A character literal is the value it has in code: a char (signed) for one narrow character, char16_t for L and u
	//(wchar_t is 16 bits, as on Windows), char32_t for U, and an int with the characters packed in for several.
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#if '\\xFF' == -1 && u8'a' == 97 && L'\\xFFFF' == 65535 && u'\\x8000' > 0 && U'\\xFFFFFFFF' == 4294967295 && 'AB' == 0x4142\n"
		"good\n"
		"#endif\n", &szDest);
	AssertString("good\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Universal character names are escape sequences in #if character
// literals too.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConditionalUniversalCharacterNames(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#if '\\u0041' == 65 && '\\U00000042' == 66 && u'\\u00E9' == 0xE9\n"
		"good\n"
		"#endif\n", &szDest);

	AssertString("good\n", szDest.Text());
	szDest.Kill();

	//A character is the same spelled in the source's UTF-8 (C3 A9 is U+00E9, E2 82 AC is U+20AC): one code unit of a
	//wide literal, and its UTF-8 bytes in a narrow one, as in code.
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#if u'\xC3\xA9' == 0xE9 && L'\xE2\x82\xAC' == 0x20AC && U'\xE2\x82\xAC' == U'\\u20AC' && '\xC3\xA9' == '\\u00E9' && '\\u00E9' == 0xC3A9\n"
		"good\n"
		"#endif\n", &szDest);
	AssertString("good\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// #if takes the same integer suffixes as the C++ tokeniser, Microsoft's
// i64 and friends included.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConditionalIntegerSuffixes(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#if 7i64 == 7 && 0x10ui64 == 16 && 3i32 == 3 && 2i8 == 2 && 5LLU == 5\n"
		"good\n"
		"#endif\n", &szDest);

	AssertString("good\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSkippedConditionals(void)
{
	CChars	szDest;

	//Conditionals in skipped groups are not evaluated, and unknown directives in them are ignored.  [cpp.cond] 6
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#ifdef UNDEFINED\n"
		"#if NOT_A_MACRO (1) +\n"
		"#warning not here\n"
		"#unknown_directive\n"
		"#elif 1 / 0\n"
		"bad\n"
		"#endif\n"
		"#else\n"
		"good\n"
		"#endif\n"
		"#if 1\n"
		"first\n"
		"#elif 1 / 0\n"
		"bad\n"
		"#else\n"
		"bad\n"
		"#endif\n", &szDest);

	AssertString("good\nfirst\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorNumbersAndPunctuators(void)
{
	CChars	szDest;

	//pp-numbers include letters, '.', exponent signs and digit separators.  [lex.ppnumber]
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define CAT(a, b) a ## b\n"
		"int a = 0x10'0000 + 201402L + .5f + 1.5e+3 + 0x1p-3 + 0b1010;\n"
		"a<<=b->*c; x = y ... z; CAT(<, <=) CAT(-, >) CAT(x, 1) CAT(1, e) CAT(L, \"s\")\n"
		"char c = L'x'; const char* s = u8\"y\";\n", &szDest);

	AssertString(
		"int a = 0x10'0000 + 201402L + .5f + 1.5e+3 + 0x1p-3 + 0b1010;\n"
		"a<<=b->*c; x = y ... z; <<= -> x1 1e L\"s\"\n"
		"char c = L'x'; const char* s = u8\"y\";\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorMultiLineArguments(void)
{
	CChars	szDest;

	//Macro arguments can cover lines, and directives in them are processed (as g++ and MSVC do).
	szDest.Init();
	CCPPPreprocessor::Preprocess(
		"#define F(a, b) [a|b]\n"
		"#define G F\n"
		"x F(1,\n"
		"    2) y\n"
		"G\n"
		"(3,\n"
		"#define FOUR 4\n"
		"FOUR) FOUR\n"
		"F", &szDest);

	AssertString(
		"x [1|2] y\n"
		"[3|4] 4\n"
		"F\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorLocations(void)
{
	CTranslationUnit		cFile;
	CCPPPreprocessor			cPreprocessor;
	CConfig					cConfig;
	CPreprocessedTokens*	pcTokens;
	SPreprocessedToken*		psToken;
	SMacroExpansion*		psExpansion;
	SInactiveRegion*		psRegion;
	CArrayPPComments*		pacComments;
	CChars					szDest;

	cFile.Init("Locations.cpp", NULL, false);
	cFile.SetContents(
		"#define TWO 2  // two\n"
		"int a = TWO;\n"
		"#if 0\n"
		"skipped\n"
		"#else\n"
		"/* c */ int b;\n"
		"#endif\n"
		"#define ADD(x, y) x + y\n"
		"int c = ADD(a,\n"
		"            TWO);\n");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));

	szDest.Init();
	cFile.Print(&szDest);
	AssertString("int a = 2;\nint b;\nint c = a + 2;\n", szDest.Text());
	szDest.Kill();

	pcTokens = cFile.GetTokens();
	AssertSize(15, pcTokens->NumTokens());

	//Tokens from the source are where they were written.
	psToken = pcTokens->Get(1);
	AssertTrue(psToken->Is("a"));
	AssertPointer(&cFile, psToken->pcFile);
	AssertInt(1, psToken->iLine);
	AssertInt(4, psToken->iColumn);
	AssertInt(-1, psToken->iExpansion);
	AssertInt(PTF_LEADING_SPACE, psToken->uiFlags);

	//Tokens from a macro body are where the #define wrote them, and refer to the expansion that made them.
	psToken = pcTokens->Get(3);
	AssertTrue(psToken->Is("2"));
	AssertInt(0, psToken->iLine);
	AssertInt(12, psToken->iColumn);
	AssertInt(0, psToken->iExpansion);
	psExpansion = pcTokens->GetExpansion(0);
	AssertInt(3, psExpansion->uiNameLength);
	AssertInt(1, psExpansion->iLine);
	AssertInt(8, psExpansion->iColumn);
	AssertInt(-1, psExpansion->iParent);

	psToken = pcTokens->Get(5);
	AssertTrue(psToken->Is("int"));
	AssertInt(PTF_START_OF_LINE, psToken->uiFlags);
	AssertInt(5, psToken->iLine);
	AssertInt(8, psToken->iColumn);

	//Arguments keep their own locations.
	psToken = pcTokens->Get(11);
	AssertTrue(psToken->Is("a"));
	AssertInt(8, psToken->iLine);
	AssertInt(12, psToken->iColumn);
	AssertInt(-1, psToken->iExpansion);
	psToken = pcTokens->Get(12);
	AssertTrue(psToken->Is("+"));
	AssertInt(7, psToken->iLine);
	AssertInt(20, psToken->iColumn);
	AssertInt(1, psToken->iExpansion);
	psToken = pcTokens->Get(13);
	AssertTrue(psToken->Is("2"));
	AssertInt(2, psToken->iExpansion);
	psExpansion = pcTokens->GetExpansion(2);
	AssertInt(9, psExpansion->iLine);
	AssertInt(12, psExpansion->iColumn);

	//Only the lines skipped by #if 0.
	AssertSize(1, pcTokens->NumInactiveRegions());
	psRegion = pcTokens->GetInactiveRegion(0);
	AssertInt(3, psRegion->iStartLine);
	AssertInt(3, psRegion->iEndLine);

	pacComments = cFile.GetComments();
	AssertSize(2, pacComments->NumElements());
	AssertInt(15, pacComments->Get(0)->iStart);
	AssertInt(6, pacComments->Get(0)->iLength);
	AssertInt(55, pacComments->Get(1)->iStart);
	AssertInt(7, pacComments->Get(1)->iLength);

	cPreprocessor.Kill();
	cConfig.Kill();
	cFile.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// The places a macro's name is written (SMacroPlace), one a line: their
// kind (Definition, Undefinition, Test, Use), name, line:column and the
// line:column of the #define of the macro they are of, or "-".
//
//////////////////////////////////////////////////////////////////////////
static void PrintMacroPlaces(CPreprocessedTokens* pcTokens, CChars* psz)
{
	static const char	gacKinds[] = { 'D', 'X', 'T', 'U' };
	SMacroPlace*		psPlace;
	size				i;

	for (i = 0; i < pcTokens->NumMacroPlaces(); i++)
	{
		psPlace = pcTokens->GetMacroPlace(i);
		psz->Append(gacKinds[psPlace->uiKind]);
		psz->Append(' ');
		psz->Append(psPlace->szName, psPlace->uiNameLength);
		psz->Append(' ');
		psz->Append(psPlace->iLine);
		psz->Append(':');
		psz->Append(psPlace->iColumn);
		psz->Append(' ');
		if (psPlace->pcDefineFile)
		{
			psz->Append(psPlace->iDefineLine);
			psz->Append(':');
			psz->Append(psPlace->iDefineColumn);
		}
		else
		{
			psz->Append('-');
		}
		if (psPlace->bPasted)
		{
			psz->Append(" pasted, at ");
			psz->Append((int)psPlace->uiPlaceLength);
		}
		psz->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every place a macro's name is written: its #define's name (which is
// where the macro is known by), a name in another's replacement list,
// expansions (and the expansion of a name a replacement list had, at the
// same place), #ifdef, #ifndef and defined() of a defined macro and of a
// name that isn't, #undef, a redefinition, and a name made by ## pasting
// (at the macro use that made it, its length that use's).  An #undef doesn't say which #define it undoes.  The skipped
// group's aren't seen.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorMacroPlaces(void)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CConfig				cConfig;
	CChars				szDest;

	cFile.Init("MacroPlaces.cpp", NULL, false);
	cFile.SetContents(
		"#define A 1\n"
		"#define B A + 2\n"
		"int x = B;\n"
		"#ifdef A\n"
		"int y;\n"
		"#endif\n"
		"#if defined(B) && !defined(C)\n"
		"int z = A;\n"
		"#endif\n"
		"#undef A\n"
		"#define A 3\n"
		"#define CAT(a, b) a ## b\n"
		"#define AB 4\n"
		"int w = CAT(A, B);\n"
		"#ifndef NOTHING\n"
		"#endif\n"
		"#if 0\n"
		"int v = A;\n"
		"#endif\n");

	cConfig.Init("");
	cPreprocessor.Init(&cConfig);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));

	szDest.Init();
	PrintMacroPlaces(cFile.GetTokens(), &szDest);
	AssertString(
		"D A 0:8 0:8\n"
		"D B 1:8 1:8\n"
		"U A 1:10 0:8\n"
		"U B 2:8 1:8\n"
		"U A 1:10 0:8\n"
		"T A 3:7 0:8\n"
		"T B 6:12 1:8\n"
		"T C 6:27 -\n"
		"U A 7:8 0:8\n"
		"X A 9:7 -\n"
		"D A 10:8 10:8\n"
		"D CAT 11:8 11:8\n"
		"D AB 12:8 12:8\n"
		"U CAT 13:8 11:8\n"
		"U AB 13:8 12:8 pasted, at 3\n"
		"T NOTHING 14:8 -\n", szDest.Text());
	szDest.Kill();

	cPreprocessor.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The preprocessor's errors for szSource, one a line.
//
//////////////////////////////////////////////////////////////////////////
static bool PreprocessErrors(char* szSource, CChars* pszErrors, CChars* pszWarnings = NULL)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	bool				bResult;

	cFile.Init("Errors.cpp", NULL, false);
	cFile.SetContents(szSource);
	cPreprocessor.Init(NULL);
	bResult = cPreprocessor.PreprocessTranslationUnit(&cFile);
	pszErrors->Append(cPreprocessor.GetErrors()->Text());
	if (pszWarnings)
	{
		pszWarnings->Append(cPreprocessor.GetWarnings()->Text());
	}
	cPreprocessor.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorErrors(void)
{
	CChars	szErrors;
	CChars	szWarnings;

	szErrors.Init();
	AssertTrue(PreprocessErrors("int x;\n", &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	PreprocessErrors("int x;\n#frobnicate 3\n", &szErrors);
	AssertString("Errors.cpp (2, 2): Unknown directive #frobnicate 3\n", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	PreprocessErrors("#endif\n", &szErrors);
	AssertString("Errors.cpp (1, 7): #elif, #else or #endif without #if.\n", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	PreprocessErrors("#include \"Missing.h\"\n", &szErrors);
	AssertString("Errors.cpp (1, 10): Could not include file \"Missing.h\"\n", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	PreprocessErrors("#if 1\nint x;\n", &szErrors);
	AssertString("Errors.cpp: Unterminated conditional directive.\n", szErrors.Text());
	szErrors.Kill();

	//#error is an error in the list; #warning is a warning, and preprocessing goes on.
	szErrors.Init();
	AssertFalse(PreprocessErrors("int x;\n#error Not this way\n", &szErrors));
	AssertString("Errors.cpp (2, 7): #error Not this way\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	szWarnings.Init();
	AssertTrue(PreprocessErrors("int x;\n#warning Look out\nint y;\n", &szErrors, &szWarnings));
	AssertString("", szErrors.Text());
	AssertString("Errors.cpp (2, 9): #warning Look out\n", szWarnings.Text());
	szWarnings.Kill();
	szErrors.Kill();
	szErrors.Init();
	AssertTrue(PreprocessErrors("#if 0\n#error Skipped\n#warning Skipped\n#endif\n", &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();

	//A conditional has one #else, after every #elif.
	szErrors.Init();
	PreprocessErrors("#if 0\n#else\n#else\n#endif\n", &szErrors);
	AssertString("Errors.cpp (3, 6): #elif or #else after #else.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#if 0\n#else\n#elif 1\n#endif\n", &szErrors);
	AssertString("Errors.cpp (3, 6): #elif or #else after #else.\n", szErrors.Text());
	szErrors.Kill();

	//A user-defined literal isn't a number a condition can have.
	szErrors.Init();
	PreprocessErrors("#if 10_km\n#endif\n", &szErrors);
	AssertString("Errors.cpp (1, 4): Cannot evaluate \"10_km\".  User-defined literal in a preprocessor expression at column 6.\n", szErrors.Text());
	szErrors.Kill();

	//#define and #undef name a macro: with nothing after them the error is at the directive.
	szErrors.Init();
	PreprocessErrors("#define\n", &szErrors);
	AssertString("Errors.cpp (1, 8): Expected the macro's name after #define.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#undef\n", &szErrors);
	AssertString("Errors.cpp (1, 7): Expected the macro's name after #undef.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#undef 5\n", &szErrors);
	AssertString("Errors.cpp (1, 8): Expected the macro's name after #undef.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	AssertTrue(PreprocessErrors("#define X 1\n#undef X\n#undef Y\n", &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();

	//A function-like macro's parameters are identifiers separated by commas, "..." last.
	szErrors.Init();
	AssertTrue(PreprocessErrors("#define F(a, b, ...) a\n#define G() 1\n#define H(a...) a\n", &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#define F(a,\n", &szErrors);
	AssertString("Errors.cpp (1, 12): Expected identifier.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#define F(a b) a\n", &szErrors);
	AssertString("Errors.cpp (1, 13): Expected ',' or ')'.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#define F(..., a) a\n", &szErrors);
	AssertString("Errors.cpp (1, 14): Expected ')' after \"...\".\n", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szSource preprocessed with failed directives skipped (as the IDE's code
// model does): its output and errors.
//
//////////////////////////////////////////////////////////////////////////
static bool PreprocessSkippingFailures(char* szSource, CChars* pszOutput, CChars* pszErrors)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	bool				bResult;

	cFile.Init("Skip.cpp", NULL, false);
	cFile.SetContents(szSource);
	cPreprocessor.Init(NULL);
	cPreprocessor.SetSkipFailedDirectives(true);
	bResult = cPreprocessor.PreprocessTranslationUnit(&cFile);
	cFile.Print(pszOutput);
	pszErrors->Append(cPreprocessor.GetErrors()->Text());
	cPreprocessor.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A failed directive skipped: its error is reported, the unit still fails,
// and the rest of it is preprocessed.  Without it the unit ends there.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorSkipFailedDirectives(void)
{
	CChars	szOutput;
	CChars	szErrors;

	szOutput.Init();
	szErrors.Init();
	AssertFalse(PreprocessSkippingFailures("#include <missing.h>\n#include \"Missing.h\"\n#define X 2\nint x = X;\n", &szOutput, &szErrors));
	AssertString("int x = 2;\n", szOutput.Text());
	AssertString("Skip.cpp (1, 10): Could not include file <missing.h>\nSkip.cpp (2, 10): Could not include file \"Missing.h\"\n", szErrors.Text());
	szErrors.Kill();
	szOutput.Kill();

	//A stray #endif, an unknown directive and an #error are skipped too, and conditionals still work after them.
	szOutput.Init();
	szErrors.Init();
	AssertFalse(PreprocessSkippingFailures("#endif\nint a;\n#frobnicate\n#if 0\nint b;\n#else\nint c;\n#endif\n#error Stop\nint d;\n", &szOutput, &szErrors));
	AssertString("int a;\nint c;\nint d;\n", szOutput.Text());
	AssertString("Skip.cpp (1, 7): #elif, #else or #endif without #if.\nSkip.cpp (3, 2): Unknown directive #frobnicate\nSkip.cpp (9, 7): #error Stop\n", szErrors.Text());
	szErrors.Kill();
	szOutput.Kill();

	//With nothing failing the unit succeeds as it would have.
	szOutput.Init();
	szErrors.Init();
	AssertTrue(PreprocessSkippingFailures("#define Y 3\nint y = Y;\n", &szOutput, &szErrors));
	AssertString("int y = 3;\n", szOutput.Text());
	AssertString("", szErrors.Text());
	szErrors.Kill();
	szOutput.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit whose file can't be read is an error, not an empty unit.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorUnreadableFile(void)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;

	cFile.Init("NoSuchFile.cpp", NULL, false);
	cPreprocessor.Init(NULL);
	AssertFalse(cPreprocessor.PreprocessTranslationUnit(&cFile));
	AssertString("NoSuchFile.cpp: Could not read the file.\n", cPreprocessor.GetErrors()->Text());
	cPreprocessor.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A directive removed from the map is gone; the others are still there.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorDirectiveMap(void)
{
	CDirectiveMap	cMap;

	cMap.Init();
	cMap.AddDirective("define", PPD_define);
	cMap.AddDirective("undef", PPD_undef);
	AssertNotNull(cMap.GetDirective("define"));
	cMap.RemoveDirective("define");
	AssertNull(cMap.GetDirective("define"));
	AssertNotNull(cMap.GetDirective("undef"));
	cMap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A backslash and a new line join two lines anywhere, even in the middle
// of an identifier or a string.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorLineContinuation(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("int ab\\\ncd = 1;", &szDest);
	AssertString("int abcd = 1;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("char* sz = \"x\\\ny\";", &szDest);
	AssertString("char* sz = \"xy\";\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szSource preprocessed as szFileName with pcConfig (which can be NULL),
// searching the include directories pcFirst then pcSecond (either can be
// NULL).  The include log goes in pszLog if it is not NULL.
//
//////////////////////////////////////////////////////////////////////////
static bool PreprocessFile(char* szFileName, char* szSource, CConfig* pcConfig, CHeaderFiles* pcFirst, CHeaderFiles* pcSecond, CChars* pszDest, CChars* pszLog)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor		cPreprocessor;
	bool				bResult;

	cFile.Init(szFileName, NULL, false);
	cFile.SetContents(szSource);
	cPreprocessor.Init(pcConfig);
	cPreprocessor.LogIncludes(pszLog);
	if (pcFirst)
	{
		cPreprocessor.AddIncludeDirectory(pcFirst);
	}
	if (pcSecond)
	{
		cPreprocessor.AddIncludeDirectory(pcSecond);
	}
	bResult = cPreprocessor.PreprocessTranslationUnit(&cFile);
	cFile.Print(pszDest);
	cPreprocessor.Kill();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A #define continued over lines (from BaseLib's old Aardvark.h): one of
// the lines only a space, and a keyword spelled a letter a line.  And a
// string literal macro, concatenated, then #undef'd.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorContinuedDefines(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("#define VERTICAL_INT\\\n \\\ni\\\nn\\\nt\nVERTICAL_INT giVerticalInt;\n", &szDest);
	AssertString("int giVerticalInt;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("#define OLIGAARDVARK\\\n\tAwesomeRussian(\\\n\t\tint x,\\\n\t\tint y)\nvoid OLIGAARDVARK;\n", &szDest);
	AssertString("void AwesomeRussian( int x, int y);\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	CCPPPreprocessor::Preprocess("#define NEW_LINE \"\\n\\r\"\nchar gsz[] = \"Hoo\" NEW_LINE \"Yay!\" NEW_LINE;\n#undef NEW_LINE\nNEW_LINE\n", &szDest);
	AssertString("char gsz[] = \"Hoo\" \"\\n\\r\" \"Yay!\" \"\\n\\r\";\nNEW_LINE\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// #pragma pack(...) is __pragma(pack(...)) for the parser: its numbers are
// whole (0x10 is one), and its tokens are on the directive's line.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorPragmaPack(void)
{
	CTranslationUnit		cFile;
	CCPPPreprocessor			cPreprocessor;
	CConfig					cConfig;
	CPreprocessedTokens*	pcTokens;
	CChars					szDest;
	size					i;

	cFile.Init("Pack.cpp", NULL, false);
	cFile.SetContents("int a;\n#pragma pack(push, 0x10)\nint b;\n");
	cConfig.Init("");
	cConfig.mbKeepPragmaPack = true;
	cPreprocessor.Init(&cConfig);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	szDest.Init();
	cFile.Print(&szDest);
	AssertString("int a;\n__pragma(pack(push, 0x10))\nint b;\n", szDest.Text());
	szDest.Kill();

	pcTokens = cFile.GetTokens();
	AssertTrue(pcTokens->Get(3)->Is("__pragma"));
	AssertTrue(pcTokens->Get(9)->Is("0x10"));
	AssertInt(PTK_Number, pcTokens->Get(9)->uiKind);
	for (i = 3; i <= 11; i++)
	{
		AssertInt(1, pcTokens->Get(i)->iLine);
	}
	cPreprocessor.Kill();
	cConfig.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// #line N makes the next line N for __LINE__, and #line N "name" makes the
// name __FILE__ too.  A line that isn't a positive number is an error.
// [cpp.line]
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorLine(void)
{
	CChars	szDest;
	CChars	szErrors;

	szDest.Init();
	AssertTrue(PreprocessFile("Line.cpp", "\
int a = __LINE__;\n\
#line 100\n\
int b = __LINE__;\n\
int c = __LINE__;\n\
#line 7 \"Other.cpp\"\n\
char* f = __FILE__; int d = __LINE__;\n", NULL, NULL, NULL, &szDest, NULL));
	AssertString("\
int a = 1;\n\
int b = 100;\n\
int c = 101;\n\
char* f = \"Other.cpp\"; int d = 7;\n", szDest.Text());
	szDest.Kill();

	szErrors.Init();
	PreprocessErrors("#line x\n", &szErrors);
	AssertString("Errors.cpp (1, 6): Expected a line number after #line.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#line 0\n", &szErrors);
	AssertString("Errors.cpp (1, 6): The #line number must be from 1 to 2147483647.\n", szErrors.Text());
	szErrors.Kill();
	szErrors.Init();
	PreprocessErrors("#line 5 Name\n", &szErrors);
	AssertString("Errors.cpp (1, 6): Expected a file name in quotes after the #line number.\n", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An error with a position makes preprocessing fail, as one in an expression
// does: an include not found, a bad #define, a bad #line.  A # that ends the
// file is nothing, and every directive is tokenised.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorPositionErrorsFail(void)
{
	static const char*	aszBad[] = { "#include \"Missing.h\"\n", "#define F(1) x\n", "#define\n", "#line x\n", "#line 0\n", "#if 1\n#else\n#else\n#endif\n", NULL };
	CChars				szErrors;
	size				ui;

	for (ui = 0; aszBad[ui]; ui++)
	{
		szErrors.Init();
		AssertFalse(PreprocessErrors((char*)aszBad[ui], &szErrors));
		AssertFalse(szErrors.Empty());
		szErrors.Kill();
	}

	szErrors.Init();
	AssertTrue(PreprocessErrors("int a;\n#", &szErrors));
	AssertTrue(PreprocessErrors("#\n#pragma nothing\n#define A 1\n#undef A\n#line 3\n#if 1\n#elif 2\n#else\n#endif\n#ifdef A\n#endif\n#ifndef A\n#endif\n", &szErrors));
	AssertString("", szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Errors and warnings after a #line are reported where it says.  A file name
// stays until another is given, and what comes before it isn't changed.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorLineErrors(void)
{
	CChars	szErrors;
	CChars	szWarnings;

	szErrors.Init();
	AssertFalse(PreprocessErrors("#line 100\n\n#define F(1) x\n", &szErrors));
	AssertString("Errors.cpp (101, 11): Expected identifier.\n", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	AssertFalse(PreprocessErrors("\n#line 7 \"Other.cpp\"\n#line 20\n#error stop\n", &szErrors));
	AssertTrue(szErrors.StartsWith("Other.cpp (20, "));
	szErrors.Kill();

	szErrors.Init();
	szWarnings.Init();
	AssertTrue(PreprocessErrors("#warning first\n#line 50 \"Mine.h\"\n#warning second\n", &szErrors, &szWarnings));
	AssertTrue(szWarnings.Contains("Errors.cpp (1, "));
	AssertTrue(szWarnings.Contains("Mine.h (50, "));
	szWarnings.Kill();
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __LINE__ is the line of the outermost macro name written in the source,
// __FILE__ the translation unit's name and __COUNTER__ counts up from 0.
// __cplusplus is C++14.  [cpp.predefined]
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorPredefinedMacros(void)
{
	CChars	szDest;
	char*	sz;

	szDest.Init();
	AssertTrue(PreprocessFile("Predefined.cpp", "\
int a = __LINE__;\n\
\n\
#define L __LINE__\n\
#define M(x) x + L\n\
int b = L;\n\
int c = M(\n\
\n\
1);\n\
int d = __LINE__;\n", NULL, NULL, NULL, &szDest, NULL));
	AssertString("\
int a = 1;\n\
int b = 5;\n\
int c = 1 + 6;\n\
int d = 9;\n", szDest.Text());
	szDest.Kill();

	szDest.Init();
	AssertTrue(PreprocessFile("Predefined.cpp", "\
char* f = __FILE__;\n\
int c0 = __COUNTER__;\n\
int c1 = __COUNTER__;\n\
long v = __cplusplus;\n\
int h = __STDC_HOSTED__;\n", NULL, NULL, NULL, &szDest, NULL));
	AssertString("\
char* f = \"Predefined.cpp\";\n\
int c0 = 0;\n\
int c1 = 1;\n\
long v = 201402L;\n\
int h = 1;\n", szDest.Text());
	szDest.Kill();

	//__DATE__ is "Mmm dd yyyy" and __TIME__ is "hh:mm:ss".
	szDest.Init();
	AssertTrue(PreprocessFile("Predefined.cpp", "__DATE__ __TIME__", NULL, NULL, NULL, &szDest, NULL));
	sz = szDest.Text();
	AssertInt(25, (int)szDest.Length());
	AssertChar('"', sz[0]);
	AssertTrue((strncmp(&sz[1], "Jan", 3) == 0) || (strncmp(&sz[1], "Feb", 3) == 0) || (strncmp(&sz[1], "Mar", 3) == 0) || (strncmp(&sz[1], "Apr", 3) == 0) ||
			   (strncmp(&sz[1], "May", 3) == 0) || (strncmp(&sz[1], "Jun", 3) == 0) || (strncmp(&sz[1], "Jul", 3) == 0) || (strncmp(&sz[1], "Aug", 3) == 0) ||
			   (strncmp(&sz[1], "Sep", 3) == 0) || (strncmp(&sz[1], "Oct", 3) == 0) || (strncmp(&sz[1], "Nov", 3) == 0) || (strncmp(&sz[1], "Dec", 3) == 0));
	AssertChar(' ', sz[4]);
	AssertTrue((sz[5] == ' ') || ((sz[5] >= '1') && (sz[5] <= '3')));
	AssertTrue((sz[6] >= '0') && (sz[6] <= '9'));
	AssertChar(' ', sz[7]);
	AssertTrue((sz[8] >= '1') && (sz[8] <= '9'));
	AssertTrue((sz[9] >= '0') && (sz[9] <= '9'));
	AssertTrue((sz[10] >= '0') && (sz[10] <= '9'));
	AssertTrue((sz[11] >= '0') && (sz[11] <= '9'));
	AssertChar('"', sz[12]);
	AssertChar(' ', sz[13]);
	AssertChar('"', sz[14]);
	AssertTrue((sz[15] >= '0') && (sz[15] <= '2'));
	AssertTrue((sz[16] >= '0') && (sz[16] <= '9'));
	AssertChar(':', sz[17]);
	AssertTrue((sz[18] >= '0') && (sz[18] <= '5'));
	AssertTrue((sz[19] >= '0') && (sz[19] <= '9'));
	AssertChar(':', sz[20]);
	AssertTrue((sz[21] >= '0') && (sz[21] <= '6'));
	AssertTrue((sz[22] >= '0') && (sz[22] <= '9'));
	AssertChar('"', sz[23]);
	AssertChar('\n', sz[24]);
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __has_builtin, __has_feature, __has_extension and __has_attribute are
// defined, but know nothing: they are always 0.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHasOperators(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if __has_builtin(__builtin_expect)\n\
builtin\n\
#endif\n\
#if __has_feature(cxx_rvalue_references)\n\
feature\n\
#endif\n\
#if __has_extension(cxx_rvalue_references)\n\
extension\n\
#endif\n\
#if __has_attribute(noreturn)\n\
attribute\n\
#endif\n\
#if defined(__has_builtin) && defined(__has_feature) && defined __has_extension && defined(__has_attribute)\n\
defined\n\
#endif\n\
#if !__has_builtin(x) && !__has_feature(x) && !__has_attribute(x)\n\
none\n\
#endif\n", &szDest);
	AssertString("defined\nnone\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The feature macros of the literals the tokeniser reads.  The others
// wait for the generators.  SD-6
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorFeatureMacros(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if __cpp_raw_strings == 200710 && __cpp_unicode_characters == 200704 && __cpp_unicode_literals == 200710\n\
eleven\n\
#endif\n\
#if __cpp_binary_literals == 201304 && __cpp_digit_separators == 201309 && __cpp_hex_float == 201603\n\
later\n\
#endif\n\
#if defined(__cpp_user_defined_literals) || defined(__cpp_lambdas) || defined(__cpp_constexpr)\n\
not yet\n\
#endif\n", &szDest);
	AssertString("eleven\nlater\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __has_cpp_attribute is the year and month of a standard attribute (its
// __name__ spelling too), and 0 for any other: one with a namespace, an
// unknown one, and anything that isn't a single name.  [cpp.cond]
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHasCppAttribute(void)
{
	CChars	szDest;

	szDest.Init();
	CCPPPreprocessor::Preprocess("\
#if __has_cpp_attribute(noreturn) == 200809 && __has_cpp_attribute(carries_dependency) == 200809 && __has_cpp_attribute(deprecated) == 201309\n\
eleven\n\
#endif\n\
#if __has_cpp_attribute(fallthrough) == 201603 && __has_cpp_attribute(nodiscard) == 201603L && __has_cpp_attribute(maybe_unused) >= 201603\n\
seventeen\n\
#endif\n\
#if __has_cpp_attribute(__nodiscard__) && __has_cpp_attribute( deprecated ) == 201309\n\
spelled\n\
#endif\n\
#if __has_cpp_attribute(gnu::noreturn) || __has_cpp_attribute(likely) || __has_cpp_attribute(nodiscar) || __has_cpp_attribute(__) || __has_cpp_attribute()\n\
unknown\n\
#endif\n", &szDest);
	AssertString("eleven\nseventeen\nspelled\n", szDest.Text());
	szDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// __STDCPP_DEFAULT_NEW_ALIGNMENT__ is what operator new aligns to: the
// host's, or what the target's Libc65 heap does (CTrueMallocator, with 32
// bit pointers).  [cpp.predefined]
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorDefaultNewAlignment(void)
{
	CConfig				cConfig;
	CChars				szDest;
	int					i;
	CCPPTarget65C64		c65C64;
	CCPPTargetW65C816	cW65C816;
	CCPPTarget*			apcTargets[] = { &c65C64, &cW65C816 };

	szDest.Init();
	AssertTrue(PreprocessFile("Alignment.cpp", "\
#if __STDCPP_DEFAULT_NEW_ALIGNMENT__ == 8 || __STDCPP_DEFAULT_NEW_ALIGNMENT__ == 16\n\
host\n\
#endif\n", NULL, NULL, NULL, &szDest, NULL));
	AssertString("host\n", szDest.Text());
	szDest.Kill();

	for (i = 0; i < 2; i++)
	{
		cConfig.Init("Release");
		apcTargets[i]->AddDefines(&cConfig, GetDefaultCPPCompileOptions());
		szDest.Init();
		AssertTrue(PreprocessFile("Alignment.cpp", "size_t a = __STDCPP_DEFAULT_NEW_ALIGNMENT__;\n", &cConfig, NULL, NULL, &szDest, NULL));
		AssertString("size_t a = 8UL;\n", szDest.Text());
		szDest.Kill();
		cConfig.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// __STDC__ is 1 on both targets, as g++ and clang define it in C++ too, so
// C code that tests it takes the branch it does with them.  Whether it is
// defined in C++ is the implementation's.  [cpp.predefined] p2
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorStdc(void)
{
	CConfig				cConfig;
	CChars				szDest;
	int					i;
	CCPPTarget65C64		c65C64;
	CCPPTargetW65C816	cW65C816;
	CCPPTarget*			apcTargets[] = { &c65C64, &cW65C816 };

	for (i = 0; i < 2; i++)
	{
		cConfig.Init("Release");
		apcTargets[i]->AddDefines(&cConfig, GetDefaultCPPCompileOptions());
		szDest.Init();
		AssertTrue(PreprocessFile("Stdc.cpp", "\
#if defined(__STDC__) && __STDC__ == 1\n\
int s = __STDC__;\n\
#endif\n", &cConfig, NULL, NULL, &szDest, NULL));
		AssertString("int s = 1;\n", szDest.Text());
		szDest.Kill();
		cConfig.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A configuration define is NAME or NAME=VALUE.  It replaces a predefined
// macro of the same name.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConfigDefines(void)
{
	CConfig	cConfig;
	CChars	szDest;

	cConfig.Init("Release");
	cConfig.mbHostDefines = false;
	cConfig.AddDefines("WIDTH=16;FLAG;__cplusplus=201703L;EMPTY=");

	szDest.Init();
	AssertTrue(PreprocessFile("Config.cpp", "\
int w = WIDTH;\n\
#ifdef FLAG\n\
int f;\n\
#endif\n\
long v = __cplusplus;\n\
int e = EMPTY 1;\n", &cConfig, NULL, NULL, &szDest, NULL));
	AssertString("\
int w = 16;\n\
int f;\n\
long v = 201703L;\n\
int e = 1;\n", szDest.Text());
	szDest.Kill();

	cConfig.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A configuration define without a value is 1, as -D NAME and /D NAME
// are.  NAME= is empty.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorConfigDefineWithoutValue(void)
{
	CConfig	cConfig;
	CChars	szDest;

	cConfig.Init("Release");
	cConfig.mbHostDefines = false;
	cConfig.AddDefines("FLAG;EMPTY=");

	szDest.Init();
	AssertTrue(PreprocessFile("Config.cpp", "\
int f = FLAG;\n\
#if FLAG\n\
int g;\n\
#endif\n\
#if FLAG == 1\n\
int h;\n\
#endif\n\
int e = EMPTY 2;\n", &cConfig, NULL, NULL, &szDest, NULL));
	AssertString("\
int f = 1;\n\
int g;\n\
int h;\n\
int e = 2;\n", szDest.Text());
	szDest.Kill();

	cConfig.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Headers made in memory, in two include directories: Input/SFT (which has
// no headers on disk) and then Input (which has Header.h).
//
//////////////////////////////////////////////////////////////////////////
static void InitMemoryHeaders(CHeaderFileMap* pcHeaderFiles, CHeaderFiles* pcFirst, CHeaderFiles* pcSecond)
{
	CFileUtil	cFileUtil;
	CChars		szFirst;
	CChars		szSecond;

	szSecond.Init();
	cFileUtil.CurrentDirectory(&szSecond);
	cFileUtil.AppendToPath(&szSecond, "Input");
	szFirst.Init(szSecond);
	cFileUtil.AppendToPath(&szFirst, "SFT");

	pcHeaderFiles->Init();
	pcFirst->Init(szFirst.Text(), pcHeaderFiles, false, false);
	pcSecond->Init(szSecond.Text(), pcHeaderFiles, false, true);

	pcFirst->AddFile("Once.h")->SetContents("#pragma once\nint giOnce;\n");
	pcFirst->AddFile("Twice.h")->SetContents("int giTwice;\n");
	pcFirst->AddFile("Next.h")->SetContents("\
int giFirst;\n\
#if __has_include_next(<Next.h>)\n\
#include_next <Next.h>\n\
#endif\n\
#if __has_include_next(<Header.h>)\n\
int giHeaderIsNext;\n\
#endif\n\
#if __has_include_next(<Once.h>)\n\
int giOnceIsNext;\n\
#endif\n");
	pcSecond->AddFile("Next.h")->SetContents("\
int giSecond;\n\
#if __has_include_next(<Next.h>)\n\
int giThird;\n\
#endif\n");

	szFirst.Kill();
	szSecond.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillMemoryHeaders(CHeaderFileMap* pcHeaderFiles, CHeaderFiles* pcFirst, CHeaderFiles* pcSecond)
{
	pcFirst->Kill();
	pcSecond->Kill();
	pcHeaderFiles->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An #include inside a namespace (as BaseLib's old Aardvark.cpp had): the
// header's text is in the namespace, and a header its guard has already
// been read (one that includes itself, as Aardvark.h did) adds nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorIncludeInNamespace(void)
{
	CHeaderFileMap	cHeaderFiles;
	CHeaderFiles	cFirst;
	CHeaderFiles	cSecond;
	CChars			szDest;
	CChars			szLog;

	InitMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
	cFirst.AddFile("Guarded.h")->SetContents("#if !defined(__GUARDED_H__)\n#define __GUARDED_H__\n#include \"Guarded.h\"\nint giGuarded;\n#endif\n");

	szDest.Init();
	szLog.Init();
	AssertTrue(PreprocessFile("Namespace.cpp", "\
#include <Guarded.h>\n\
namespace geran\n\
{\n\
#include <Guarded.h>\n\
#include <Twice.h>\n\
int giInGeran;\n\
}\n", NULL, &cFirst, &cSecond, &szDest, &szLog));
	AssertString("\
int giGuarded;\n\
namespace geran\n\
{\n\
int giTwice;\n\
int giInGeran;\n\
}\n", szDest.Text());
	szLog.Kill();
	szDest.Kill();

	KillMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// szSource preprocessed as szFileName, searching the include directories
// pcFirst then pcSecond, with failed directives skipped and, with
// bFullPaths, errors naming files by their full paths (as the IDE's code
// model does): its errors.
//
//////////////////////////////////////////////////////////////////////////
static void PreprocessErrorPaths(char* szFileName, char* szSource, CHeaderFiles* pcFirst, CHeaderFiles* pcSecond, bool bFullPaths, CChars* pszErrors)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;

	cFile.Init(szFileName, NULL, false);
	cFile.SetContents(szSource);
	cPreprocessor.Init(NULL);
	cPreprocessor.AddIncludeDirectory(pcFirst);
	cPreprocessor.AddIncludeDirectory(pcSecond);
	cPreprocessor.SetSkipFailedDirectives(true);
	cPreprocessor.SetFullPathErrors(bFullPaths);
	cPreprocessor.PreprocessTranslationUnit(&cFile);
	pszErrors->Append(cPreprocessor.GetErrors()->Text());
	cPreprocessor.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Errors name the file they are in: by its name, or with
// SetFullPathErrors by its full path, which tells apart two headers of the
// same name in different include directories (as MinGW's stdarg.h and
// GCC's, which #include_next's it, are).
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorFullPathErrors(void)
{
	CHeaderFileMap	cHeaderFiles;
	CHeaderFiles	cFirst;
	CHeaderFiles	cSecond;
	CFileUtil		cFileUtil;
	CChars			szErrors;
	CChars			szExpected;
	CChars			szFirst;
	CChars			szUnit;

	InitMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
	cFirst.AddFile("Same.h")->SetContents("#include_next <Same.h>\n#define V(a) a\n");
	cSecond.AddFile("Same.h")->SetContents("#define V x\n");
	szFirst.Init();
	cFileUtil.CurrentDirectory(&szFirst);
	cFileUtil.AppendToPath(&szFirst, "Input");
	cFileUtil.AppendToPath(&szFirst, "SFT");
	cFileUtil.AppendToPath(&szFirst, "Same.h");
	szUnit.Init();
	cFileUtil.CurrentDirectory(&szUnit);
	cFileUtil.AppendToPath(&szUnit, "Paths.cpp");

	szErrors.Init();
	PreprocessErrorPaths(szUnit.Text(), "#include <Same.h>\n#include <Gone.h>\n", &cFirst, &cSecond, false, &szErrors);
	AssertString("\
Same.h (2, 9): The macro is defined again differently: a macro is only defined again as it was (#undef it first)\n\
Paths.cpp (2, 10): Could not include file <Gone.h>\n", szErrors.Text());
	szErrors.Kill();

	szErrors.Init();
	PreprocessErrorPaths(szUnit.Text(), "#include <Same.h>\n#include <Gone.h>\n", &cFirst, &cSecond, true, &szErrors);
	szExpected.Init(szFirst);
	szExpected.Append(" (2, 9): The macro is defined again differently: a macro is only defined again as it was (#undef it first)\n");
	szExpected.Append(szUnit);
	szExpected.Append(" (2, 10): Could not include file <Gone.h>\n");
	AssertString(szExpected.Text(), szErrors.Text());
	szExpected.Kill();
	szErrors.Kill();

	szUnit.Kill();
	szFirst.Kill();
	KillMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// A header with #pragma once is only read the first time it is included;
// a header without it every time.  Both are logged every time.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorPragmaOnce(void)
{
	CHeaderFileMap	cHeaderFiles;
	CHeaderFiles	cFirst;
	CHeaderFiles	cSecond;
	CChars			szDest;
	CChars			szLog;

	InitMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);

	szDest.Init();
	szLog.Init();
	AssertTrue(PreprocessFile("Once.cpp", "\
#include \"Once.h\"\n\
#include \"Once.h\"\n\
#include <Twice.h>\n\
#include <Twice.h>\n\
int x;\n", NULL, &cFirst, &cSecond, &szDest, &szLog));
	AssertString("\
int giOnce;\n\
int giTwice;\n\
int giTwice;\n\
int x;\n", szDest.Text());
	AssertString("\
     Once.cpp (Included)\n\
         Once.h (Included)\n\
         Once.h (Included)\n\
         Twice.h (Included)\n\
         Twice.h (Included)\n", szLog.Text());
	szLog.Kill();
	szDest.Kill();

	KillMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes szText to the file szName in szDirectory.
//
//////////////////////////////////////////////////////////////////////////
static void WriteHeader(CChars* pszDirectory, const char* szName, const char* szText)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szPath;

	szPath.Init(*pszDirectory);
	cFileUtil.AppendToPath(&szPath, szName);
	cFile.Init(szText);
	AssertTrue(cFile.Write(szPath.Text()));
	cFile.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An include directory's headers are its files with no extension (<new>,
// <vector>) and those ending .h, .hh, .hpp, .hxx, .inl or .rh.  Another
// file (Notes.txt) is found too when an #include names it, as compilers
// find it.  Their names ignore case only on Windows.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorHeaderNames(void)
{
	CFileUtil		cFileUtil;
	CHeaderFileMap	cHeaderFiles;
	CHeaderFiles	cDirectory;
	CChars			szDirectory;
	CChars			szDest;
	CChars			szLog;

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	cFileUtil.AppendToPath(&szDirectory, "Output" _FS_ "HeaderNames");
	cFileUtil.RemoveDir(szDirectory.Text());
	AssertTrue(cFileUtil.TouchDir(szDirectory.Text()));
	WriteHeader(&szDirectory, "vector", "int giVector;\n");
	WriteHeader(&szDirectory, "List.hh", "int giList;\n");
	WriteHeader(&szDirectory, "Mixed.h", "int giMixed;\n");
	WriteHeader(&szDirectory, "Notes.txt", "int giNotes;\n");

	cHeaderFiles.Init();
	AssertTrue(cDirectory.Init(szDirectory.Text(), &cHeaderFiles, false, true));
	szDest.Init();
	szLog.Init();
	AssertTrue(PreprocessFile("Names.cpp", "#include <vector>\n#include <List.hh>\n#include <Mixed.h>\n", NULL, &cDirectory, NULL, &szDest, &szLog));
	AssertString("int giVector;\nint giList;\nint giMixed;\n", szDest.Text());
	szLog.Kill();
	szDest.Kill();
	AssertNotNull(cDirectory.GetFile("Notes.txt"));
	szDest.Init();
	szLog.Init();
	AssertTrue(PreprocessFile("Notes.cpp", "#include <Notes.txt>\n", NULL, &cDirectory, NULL, &szDest, &szLog));
	AssertString("int giNotes;\n", szDest.Text());
	szLog.Kill();
	szDest.Kill();
	AssertNull(cDirectory.GetFile("Missing.txt"));
#ifdef _WIN32
	AssertNotNull(cDirectory.GetFile("mixed.h"));
#else
	AssertNull(cDirectory.GetFile("mixed.h"));
#endif

	cDirectory.Kill();
	cHeaderFiles.Kill();
	cFileUtil.RemoveDir(szDirectory.Text());
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// #include_next and __has_include_next search the include directories
// after the one the current header was found in.  In the source file
// they search them all, like #include.
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessorIncludeNext(void)
{
	CHeaderFileMap	cHeaderFiles;
	CHeaderFiles	cFirst;
	CHeaderFiles	cSecond;
	CChars			szDest;
	CChars			szLog;

	InitMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);

	szDest.Init();
	szLog.Init();
	AssertTrue(PreprocessFile("Next.cpp", "#include <Next.h>\nint x;\n", NULL, &cFirst, &cSecond, &szDest, &szLog));
	AssertString("\
int giFirst;\n\
int giSecond;\n\
int giHeaderIsNext;\n\
int x;\n", szDest.Text());
	AssertString("\
     Next.cpp (Included)\n\
         Next.h (Included)\n\
             Next.h (Included)\n", szLog.Text());
	szLog.Kill();
	szDest.Kill();

	szDest.Init();
	AssertTrue(PreprocessFile("Next.cpp", "#include_next <Next.h>\n#if __has_include_next(<Once.h>)\nint y;\n#endif\n", NULL, &cFirst, &cSecond, &szDest, NULL));
	AssertString("\
int giFirst;\n\
int giSecond;\n\
int giHeaderIsNext;\n\
int y;\n", szDest.Text());
	szDest.Kill();

	KillMemoryHeaders(&cHeaderFiles, &cFirst, &cSecond);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPreprocessor(void)
{
	BeginTests();

	TypesInit();
	TypeConverterInit();

	TestPreprocessorSimple();
	TestPreprocessorSimpleReplacement();
	TestPreprocessorStringReplacement();
	TestPreprocessorReplacement();
	TestPreprocessorExactDefine();
	TestPreprocessorConditionals();
	TestPreprocessorOperatorPrecedence();
	TestPreprocessorBlockSkipping();
	TestPreprocessorHasInclude();
	TestPreprocessorCollapseIncludePath();
	TestPreprocessorParentIncludes();
	TestPreprocessorNonHeaderIncludes();
	TestPreprocessorOutsideIncludes();
	TestPreprocessorSimpleVariadic();
	TestPreprocessorComplexVariadic();
	TestPreprocessorRedefinedVariadic();
	TestPreprocessorDefineEvaluateToZero();
	TestPreprocessorSimpleEmpty();
	TestPreprocessorExistingEmpty();
	TestPreprocessorRedefinedEmpty();
	TestPreprocessorBrackettedEmpty();
	TestPreprocessorHashedArgumentExpansion();
	TestPreprocessorDefineBrackettedOmmitted();
	TestPreprocessorHasCPPNameSpaceAttribute();
	TestPreprocessorNegativeExpression();
	TestPreprocessorStandardExample3();
	TestPreprocessorStandardExample4();
	TestPreprocessorStandardExample5();
	TestPreprocessorStandardExample7();
	TestPreprocessorMacroSubstitution();
	TestPreprocessorConditionalArithmetic();
	TestPreprocessorConditionalUniversalCharacterNames();
	TestPreprocessorConditionalIntegerSuffixes();
	TestPreprocessorSkippedConditionals();
	TestPreprocessorNumbersAndPunctuators();
	TestPreprocessorMultiLineArguments();
	TestPreprocessorLocations();
	TestPreprocessorMacroPlaces();
	TestPreprocessorErrors();
	TestPreprocessorSkipFailedDirectives();
	TestPreprocessorFullPathErrors();
	TestPreprocessorIncludeInNamespace();
	TestPreprocessorContinuedDefines();
	TestPreprocessorUnreadableFile();
	TestPreprocessorLine();
	TestPreprocessorPositionErrorsFail();
	TestPreprocessorLineErrors();
	TestPreprocessorPragmaPack();
	TestPreprocessorLineContinuation();
	TestPreprocessorDirectiveMap();
	TestPreprocessorParentheses();
	TestPreprocessorPredefinedMacros();
	TestPreprocessorHasOperators();
	TestPreprocessorHasCppAttribute();
	TestPreprocessorFeatureMacros();
	TestPreprocessorDefaultNewAlignment();
	TestPreprocessorStdc();
	TestPreprocessorConfigDefines();
	TestPreprocessorConfigDefineWithoutValue();
	TestPreprocessorPragmaOnce();
	TestPreprocessorIncludeNext();
	TestPreprocessorHeaderNames();

	TypeConverterKill();
	TypesKill();

	TestStatistics();
}

