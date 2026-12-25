#include "BaseLib/BaseParser.h"
#include "BaseLib/CPPIdentifier.h"
#include "BaseLib/CPPString.h"
#include "BaseLib/CPPWhitespace.h"
#include "BaseLib/JSONParser.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLParser.h"
#include "BaseLib/YAMLParser.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A CBaseParser with no derived parser's Init over it: what the base
// class keeps is all it has.
//
//////////////////////////////////////////////////////////////////////////
class CTestBaseParser : public CBaseParser
{
public:
	ETristate	MakeError(const char* szError) { return Error(szError); }
	CLogger*	GetLogger(void) { return mpcLogger; }
	ETextParseError	GetParseError(void) { return mcParser.meError; }
};


//////////////////////////////////////////////////////////////////////////
//
// Init keeps the logger it is given, and an error goes to it with the
// file's name and the place.
//
//////////////////////////////////////////////////////////////////////////
void TestBaseParserLogger(void)
{
	CTestBaseParser	cParser;
	CLogger			cLogger;
	CMemoryFile		cMemory;
	SLogConfig		sLogConfig;
	char			szZero[1] = { 0 };
	const char*		szLog;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cLogger.Init(&cMemory, NULL);
	sLogConfig = cLogger.SetSilent();

	cParser.Init("Hello", "InMemory", &cLogger, SkipCPPWhitespace, ParseCPPString, ParseCPPExactIdentifier, ParseCPPIdentifier);
	AssertPointer(&cLogger, cParser.GetLogger());
	AssertInt(TRIERROR, cParser.MakeError("Expected a greeting"));
	AssertTrue(cMemory.Open(EFM_ReadWrite));  //The logger closed it.
	AssertTrue(cMemory.Seek(0, EFSO_END));
	cMemory.Write(szZero, 1, 1);
	szLog = (const char*)cMemory.GetBufferPointer();
	AssertNotNull(StrIStr(szLog, "InMemory(0,0): Expected a greeting"));
	cParser.Kill();
	AssertNull(cParser.GetLogger());

	cLogger.SetConfig(&sLogConfig);
	cLogger.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parser of each format, given a text: its result, and what it logs.
//
//////////////////////////////////////////////////////////////////////////
template<class PARSER>
ETristate ParseLogged(const char* szText, size uiMaxDepth, CChars* pszLog)
{
	PARSER			cParser;
	CMarkup			cMarkup;
	CLogger			cLogger;
	CMemoryFile		cMemory;
	ETristate		tResult;
	char			szZero[1] = { 0 };

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cLogger.Init(&cMemory, NULL);
	cLogger.SetSilent();
	cMarkup.Init();
	if (uiMaxDepth == 0)
	{
		cParser.Init(szText, "InMemory", &cMarkup, &cLogger);
	}
	else
	{
		cParser.Init(szText, "InMemory", &cMarkup, &cLogger, uiMaxDepth);
	}
	tResult = cParser.Parse();
	AssertTrue(cMemory.Open(EFM_ReadWrite));  //The logger closed it.
	AssertTrue(cMemory.Seek(0, EFSO_END));
	cMemory.Write(szZero, 1, 1);
	pszLog->Init((const char*)cMemory.GetBufferPointer());

	cParser.Kill();
	cMarkup.Kill();
	cLogger.Kill();
	cMemory.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szOpen uiDepth times, then szClose as often: parsed when that is no deeper
// than the limit, which is the default when uiMaxDepth is 0.
//
//////////////////////////////////////////////////////////////////////////
template<class PARSER>
void AssertNesting(size uiDepth, size uiMaxDepth, const char* szOpen, const char* szClose, const char* szExpectedError)
{
	CChars		szText;
	CChars		szLog;
	size		i;
	ETristate	tResult;

	szText.Init();
	for (i = 0; i < uiDepth; i++)
	{
		szText.Append(szOpen);
	}
	for (i = 0; i < uiDepth; i++)
	{
		szText.Append(szClose);
	}
	tResult = ParseLogged<PARSER>(szText.Text(), uiMaxDepth, &szLog);
	if (szExpectedError == NULL)
	{
		AssertTritrue(tResult);
		AssertString("", szLog.Text());
	}
	else
	{
		AssertTristate(TRIERROR, tResult);
		AssertNotNull(StrIStr(szLog.Text(), szExpectedError));
	}
	szLog.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text nested past the limit is an error: each level is a call, and enough
// of them overflowed the stack.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: AssertNesting, a template, asserts.
void TestParsersNesting(void)
{
	CChars	szError;

	szError.Init("Nested more than ");
	szError.Append(PARSER_MAX_DEPTH);
	szError.Append(" deep");
	AssertNesting<CXMLParser>(PARSER_MAX_DEPTH, 0, "<A>", "</A>", NULL);
	AssertNesting<CXMLParser>(PARSER_MAX_DEPTH + 1, 0, "<A>", "</A>", szError.Text());
	AssertNesting<CJSONParser>(PARSER_MAX_DEPTH, 0, "[", "]", NULL);
	AssertNesting<CJSONParser>(PARSER_MAX_DEPTH + 1, 0, "[", "]", szError.Text());
	AssertNesting<CYAMLParser>(PARSER_MAX_DEPTH, 0, "[", "]", NULL);
	AssertNesting<CYAMLParser>(PARSER_MAX_DEPTH + 1, 0, "[", "]", szError.Text());
	AssertNesting<CYAMLParser>(PARSER_MAX_DEPTH, 0, "- ", "", NULL);
	AssertNesting<CYAMLParser>(PARSER_MAX_DEPTH + 1, 0, "- ", "", szError.Text());

	//A limit of the program's own.
	AssertNesting<CXMLParser>(3, 3, "<A>", "</A>", NULL);
	AssertNesting<CXMLParser>(4, 3, "<A>", "</A>", "Nested more than 3 deep");
	AssertNesting<CJSONParser>(3, 6, "{\"A\":[", "]}", NULL);
	AssertNesting<CJSONParser>(4, 6, "{\"A\":[", "]}", "Nested more than 6 deep");
	AssertNesting<CYAMLParser>(4, 3, "[", "]", "Nested more than 3 deep");
	AssertNesting<CJSONParser>(PARSER_MAX_DEPTH + 40, PARSER_MAX_DEPTH + 40, "[", "]", NULL);
	szError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text with a carriage return isn't parsed: Parse says so, whatever was
// made of it.
//
//////////////////////////////////////////////////////////////////////////
void TestParsersCarriageReturn(void)
{
	CChars		szLog;

	AssertTristate(TRIERROR, ParseLogged<CXMLParser>("<A>\r\n</A>", 0, &szLog));
	szLog.Kill();
	AssertTristate(TRIERROR, ParseLogged<CJSONParser>("[1,\r\n2]", 0, &szLog));
	szLog.Kill();
	AssertTristate(TRIERROR, ParseLogged<CYAMLParser>("- 1\r\n- 2\r\n", 0, &szLog));
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The parser, to look at its saved positions.
//
//////////////////////////////////////////////////////////////////////////
class CTestJSONParser : public CJSONParser
{
public:
	size NumSavedPositions(void) { return mcParser.masPositions.NumElements(); }
};


//////////////////////////////////////////////////////////////////////////
//
// Asking for a string where there is none leaves no saved position behind but
// Init's: the JSON parser asks before every number.
//
//////////////////////////////////////////////////////////////////////////
void TestParsersPositions(void)
{
	CMarkup			cMarkup;
	CTestJSONParser	cParser;

	cMarkup.Init();
	cParser.Init("{\"A\": [1, 2, true, \"s\"], \"B\": 3}", "", &cMarkup, NULL);
	AssertTritrue(cParser.Parse());
	AssertSize(1, cParser.NumSavedPositions());
	cParser.Kill();
	cMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An error found at the end of the text is a syntax error too.
//
//////////////////////////////////////////////////////////////////////////
void TestBaseParserErrorKind(void)
{
	CTestBaseParser	cParser;
	SLogConfig		sLogConfig;

	cParser.Init("", "InMemory", &gcLogger, SkipCPPWhitespace, ParseCPPString, ParseCPPExactIdentifier, ParseCPPIdentifier);
	sLogConfig = gcLogger.SetSilent();
	AssertInt(TRIERROR, cParser.MakeError("Expected a greeting"));
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(TPE_SyntaxError, cParser.GetParseError());
	cParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBaseParser(void)
{
	BeginTests();
	DataMemoryInit();

	TestBaseParserLogger();
	TestParsersNesting();
	TestParsersCarriageReturn();
	TestParsersPositions();
	TestBaseParserErrorKind();

	DataMemoryKill();
	TestStatistics();
}
