#include "BaseLib/MemoryFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DebugOutputFile.h"
#include "TestLib/Assert.h"

#ifdef LINUX_GNU
#include <fcntl.h>
#include <unistd.h>
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLoggerMemoryOutput(void)
{
	CFileUtil		cFileUtil;
	CMemoryFile		cMemory;
	CFileBasic		cBasicMemory;
	char			sz[1024];

	gcLogger.Kill();

	cFileUtil.TouchDir("Output" _FS_ "Logger");
	gcLogger.Init("Output" _FS_ "Logger" _FS_ "Log.txt");
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);

	gcLogger.Info("Hello");
	gcLogger.Info("World");

	gcLogger.RemoveOutput(&cMemory);

	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	memset(sz, 0, 1024);
	cBasicMemory.ReadStringChars(sz, (int)cBasicMemory.Size());
	cMemory.Close();
	cBasicMemory.Kill();
	cMemory.Kill();
	gcLogger.Kill();

	AssertString("INFO: Hello\n"
				 "INFO: World\n", sz);

	cFileUtil.RemoveDir("Output" _FS_ "Logger");

	gcLogger.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// BASELIB_BREAK's values, and what each does to the logger's breaks: "0"
// turns both off, "1" both on, anything else leaves them as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestLoggerBreakSwitch(void)
{
	SLogConfig	sSaved;
	SLogConfig	sConfig;

	AssertInt(BSW_AsBuilt, ParseBreakSwitch(NULL));
	AssertInt(BSW_AsBuilt, ParseBreakSwitch(""));
	AssertInt(BSW_AsBuilt, ParseBreakSwitch("2"));
	AssertInt(BSW_AsBuilt, ParseBreakSwitch("00"));
	AssertInt(BSW_Off, ParseBreakSwitch("0"));
	AssertInt(BSW_On, ParseBreakSwitch("1"));

	gcLogger.GetConfig(&sSaved);

	gcLogger.SetBreakOnError(true);
	gcLogger.SetBreakOnWarning(false);
	gcLogger.ApplyBreakSwitch(BSW_AsBuilt);
	gcLogger.GetConfig(&sConfig);
	AssertTrue(sConfig.bBreakOnError);
	AssertFalse(sConfig.bBreakOnWarning);

	gcLogger.ApplyBreakSwitch(BSW_Off);
	gcLogger.GetConfig(&sConfig);
	AssertFalse(sConfig.bBreakOnError);
	AssertFalse(sConfig.bBreakOnWarning);

	gcLogger.ApplyBreakSwitch(BSW_On);
	gcLogger.GetConfig(&sConfig);
	AssertTrue(sConfig.bBreakOnError);
	AssertTrue(sConfig.bBreakOnWarning);

	gcLogger.SetConfig(&sSaved);
}


//////////////////////////////////////////////////////////////////////////
//
// An output added twice is written to once, and freed once with a logger
// that frees it.  Removing one that was never added does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestLoggerOutputs(void)
{
	CLogger			cLogger;
	CMemoryFile		cMemory;
	CMemoryFile		cOther;
	CMemoryFile*	pcFreed;
	CChars			sz;

	cMemory.Init();
	cOther.Init();
	pcFreed = NewMalloc<CMemoryFile>();
	pcFreed->Init();
	pcFreed->mbBasicFileMustFree = true;

	cLogger.Init();
	cLogger.AddOutput(&cMemory);
	cLogger.AddOutput(&cMemory);
	cLogger.RemoveOutput(&cOther);
	cLogger.Add("once");
	sz.Init();
	sz.Append((char*)cMemory.GetBufferPointer(), (size)cMemory.GetBufferSize());
	AssertString("once", sz.Text());
	sz.Kill();
	cLogger.RemoveOutput(&cMemory);
	cLogger.Add("twice");
	AssertInt(4, (int)cMemory.GetBufferSize());

	cLogger.AddOutput(pcFreed);
	cLogger.AddOutput(pcFreed);
	cLogger.Kill();
	cMemory.Kill();
	cOther.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An argument that can't be a text ends the message, at every level.
//
//////////////////////////////////////////////////////////////////////////
void TestLoggerArguments(void)
{
	CMemoryFile		cMemory;
	CFileBasic		cBasicMemory;
	SLogConfig		sSaved;
	char			sz[1024];

	gcLogger.GetConfig(&sSaved);
	gcLogger.SetBreakOnError(false);
	gcLogger.SetBreakOnWarning(false);
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);
	gcLogger.Error2("a", (char*)1, "b", NULL);
	gcLogger.Warning2("a", (char*)1, "b", NULL);
	gcLogger.Info2("a", (char*)1, "b", NULL);
	gcLogger.Debug2("a", (char*)1, "b", NULL);
	gcLogger.Info2("a", "b", "c", NULL);
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sSaved);

	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	memset(sz, 0, 1024);
	cBasicMemory.ReadStringChars(sz, (int)cBasicMemory.Size());
	cMemory.Close();
	cBasicMemory.Kill();
	cMemory.Kill();
	AssertString("ERROR: a:Error args corrupt!\n"
				 "WARNING: a:Error args corrupt!\n"
				 "INFO: a:Error args corrupt!\n"
				 "DEBUG: a:Error args corrupt!\n"
				 "INFO: abc\n", sz);
}


//////////////////////////////////////////////////////////////////////////
//
// Both Inits set the breaks alike.
//
//////////////////////////////////////////////////////////////////////////
void TestLoggerInitBreaks(void)
{
	CLogger			cNamed;
	CLogger			cGiven;
	SLogConfig		sNamed;
	SLogConfig		sGiven;
	CFileUtil		cFileUtil;

	memset((void*)&cNamed, 0xff, sizeof(CLogger));
	memset((void*)&cGiven, 0xff, sizeof(CLogger));
	cFileUtil.MakeDir("Output");
	cNamed.Init("Output" _FS_ "Breaks.txt");
	cGiven.Init(MemoryFile(), "Given");
	cNamed.GetConfig(&sNamed);
	cGiven.GetConfig(&sGiven);
	AssertBool(sNamed.bBreakOnError, sGiven.bBreakOnError);
	AssertBool(sNamed.bBreakOnWarning, sGiven.bBreakOnWarning);
	AssertBool(GetBreakSwitch() == BSW_On, sGiven.bBreakOnWarning);
	cNamed.Kill();
	cGiven.Kill();
	cFileUtil.Delete("Output" _FS_ "Breaks.txt");
}


//////////////////////////////////////////////////////////////////////////
//
// The debug output is given only the bytes written, though no zero ends them, and more than it copies at a time.
//
//////////////////////////////////////////////////////////////////////////
void TestDebugOutputFileUnterminated(void)
{
#ifdef LINUX_GNU
	CDebugOutputFile	cFile;
	CFileUtil			cFileUtil;
	char				szText[600];
	char				szRead[700];
	int					iOldOut;
	int					iFile;
	ssize_t				iRead;

	memset(szText, 'a', 600);
	memcpy(szText, "Hello, World", 12);
	cFileUtil.TouchDir("Output" _FS_ "Logger");
	cFile.mbBasicFileMustFree = true;
	cFile.Init();
	AssertFalse(cFile.mbBasicFileMustFree);
	AssertTrue(cFile.Open(EFM_Write_Create));

	iFile = open("Output" _FS_ "Logger" _FS_ "DebugOutput.txt", O_RDWR | O_CREAT | O_TRUNC, 0600);
	fflush(stdout);
	iOldOut = dup(STDOUT_FILENO);
	dup2(iFile, STDOUT_FILENO);
	AssertSize(5, cFile.Write(szText, 1, 5));
	AssertSize(299, cFile.Write(&szText[1], 2, 299));
	fflush(stdout);
	dup2(iOldOut, STDOUT_FILENO);
	close(iOldOut);

	iRead = pread(iFile, szRead, 700, 0);
	close(iFile);
	AssertSize(603, iRead);
	AssertInt(0, memcmp(szRead, szText, 5));
	AssertInt(0, memcmp(&szRead[5], &szText[1], 598));
	AssertSize(603, cFile.Tell());
	cFile.Close();
	cFile.Kill();
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogger(void)
{
	BeginTests();

	TestLoggerMemoryOutput();
	TestLoggerBreakSwitch();
	TestLoggerOutputs();
	TestLoggerArguments();
	TestLoggerInitBreaks();
	TestDebugOutputFileUnterminated();

	TestStatistics();
}

