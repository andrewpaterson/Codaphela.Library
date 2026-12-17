#include "BaseLib/BaseParser.h"
#include "BaseLib/CPPIdentifier.h"
#include "BaseLib/CPPString.h"
#include "BaseLib/CPPWhitespace.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StringHelper.h"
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
//
//////////////////////////////////////////////////////////////////////////
void TestBaseParser(void)
{
	BeginTests();

	TestBaseParserLogger();

	TestStatistics();
}
