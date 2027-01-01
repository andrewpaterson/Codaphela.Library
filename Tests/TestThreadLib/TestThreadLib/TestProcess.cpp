#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include "BaseLib/WindowsHeaders.h"
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#endif
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Codabase.h"
#include "ThreadLib/ProcessFork.h"
#include "ThreadLib/Process.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
// The "parent" program, asked to stop (a Ctrl+C on its console, SIGTERM),
// says so and exits with 3.
//
//////////////////////////////////////////////////////////////////////////
#ifdef _WIN32
static BOOL WINAPI TestProcessAskedToStop(DWORD uiType)
{
	if (uiType == CTRL_C_EVENT)
	{
		printf("asked to stop\n");
		fflush(stdout);
		ExitProcess(3);
	}
	return FALSE;
}
#else
static void TestProcessAskedToStop(int iSignal)
{
	(void)iSignal;
	if (write(1, "asked to stop\n", 14) != 14)
	{
		_exit(4);
	}
	_exit(3);
}
#endif // _WIN32


//////////////////////////////////////////////////////////////////////////
//
// "parent", "late" and "stubborn" (TestProcessGroup).  "parent marker ms"
// starts "late marker ms" (this program again), says "started" and waits
// to be stopped, or with "exit" after them exits at once; with "ends"
// after them the program it starts ends with it (SetEndsWithThis).  "late" writes
// the file marker after ms milliseconds.  "stubborn" ignores being asked
// to stop, says "waiting" and sleeps.
//
//////////////////////////////////////////////////////////////////////////
static int TestProcessGroupMain(int argc, char* argv[])
{
	CProcess		cLate;
	CArrayChars		aszArguments;
	CChars			szExecutable;
	CFileUtil		cFileUtil;
	bool			bStarted;

	if (strcmp(argv[0], "late") == 0)
	{
		ThreadSleep(atoi(argv[2]));
		cFileUtil.Touch(argv[1]);
		return 0;
	}
	if (strcmp(argv[0], "stubborn") == 0)
	{
#ifdef _WIN32
		SetConsoleCtrlHandler(NULL, TRUE);
#else
		signal(SIGTERM, SIG_IGN);
#endif // _WIN32
		printf("waiting\n");
		fflush(stdout);
		ThreadSleep(30000);
		return 0;
	}

	//"parent".
#ifdef _WIN32
	SetConsoleCtrlHandler(TestProcessAskedToStop, TRUE);
#else
	signal(SIGTERM, TestProcessAskedToStop);
#endif // _WIN32
	szExecutable.Init();
	GetThisExecutable(&szExecutable);
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("late");
	aszArguments.Add(argv[1]);
	aszArguments.Add(argv[2]);
	cLate.Init();
	if ((argc >= 4) && (strcmp(argv[3], "ends") == 0))
	{
		cLate.SetEndsWithThis(true);
	}
	bStarted = cLate.Start(szExecutable.Text(), &aszArguments);
	aszArguments.Kill();
	szExecutable.Kill();
	if (!bStarted)
	{
		cLate.Kill();
		return 5;
	}
	printf("started\n");
	fflush(stdout);
	if ((argc >= 4) && (strcmp(argv[3], "exit") == 0))
	{
		//noinspection KillPaths: left running, as Killing the process would stop it.
		return 0;
	}
	ThreadSleep(30000);
	//noinspection KillPaths: this process is stopped as it sleeps, and is not to stop the other itself.
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The program TestProcess runs (this one, --test-process-output).  With
// "wait" it says so and sleeps until it is stopped.  With "bytes" it
// writes bytes a line splitter would change: a '\0', a carriage return
// and line feed, and a line feed, and an error.  With "environment" and
// names it writes each variable's value, or that it isn't set, a line,
// then whether it has a terminal.  With "codabase" and a directory it
// starts the Codabase there and "wait"s.  Otherwise it writes
// a line to its output, one to its errors, its working directory and its
// arguments one a line, then "three" with no line end, and exits with
// its first argument.
//
//////////////////////////////////////////////////////////////////////////
int TestProcessOutputMain(int argc, char* argv[])
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	int			i;

	if ((argc >= 2) && (strcmp(argv[0], "codabase") == 0) && (CCodabaseFactory::Create(argv[1], DS_No) == NULL))
	{
		return 6;
	}
	if ((argc >= 1) && ((strcmp(argv[0], "wait") == 0) || (strcmp(argv[0], "codabase") == 0)))
	{
		printf("waiting\n");
		fflush(stdout);
		ThreadSleep(30000);
		return 0;
	}
	if ((argc >= 1) && ((strcmp(argv[0], "parent") == 0) || (strcmp(argv[0], "late") == 0) || (strcmp(argv[0], "stubborn") == 0)))
	{
		return TestProcessGroupMain(argc, argv);
	}
	if ((argc >= 1) && (strcmp(argv[0], "bytes") == 0))
	{
#ifdef _WIN32
		_setmode(_fileno(stdout), _O_BINARY);
#endif
		fwrite("a\0b\r\nc\n", 1, 7, stdout);
		fflush(stdout);
		fprintf(stderr, "bad");
		fflush(stderr);
		return 1;
	}

	if ((argc >= 1) && (strcmp(argv[0], "environment") == 0))
	{
		for (i = 1; i < argc; i++)
		{
			printf("%s=%s\n", argv[i], getenv(argv[i]) ? getenv(argv[i]) : "(not set)");
		}
#ifdef _WIN32
		printf("no terminal\n");
#else
		i = open("/dev/tty", O_RDWR);
		printf("%s, %s\n", (i >= 0) ? "a terminal" : "no terminal", (getsid(0) == getpid()) ? "its own session" : "its parent's session");
#endif // _WIN32
		return 0;
	}

	printf("one\n");
	fflush(stdout);
	fprintf(stderr, "two\n");
	fflush(stderr);
	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	printf("directory %s\n", szDirectory.Text());
	szDirectory.Kill();
	for (i = 1; i < argc; i++)
	{
		printf("argument %s\n", argv[i]);
	}
	printf("three");
	fflush(stdout);
	return (argc >= 1) ? atoi(argv[0]) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The output and errors are one stream of lines; the last line needn't
// end.  Arguments with spaces are one argument each.  The program runs in
// the directory it is given and its exit code is kept.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessOutput(void)
{
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;
	CChars			szExecutable;
	CChars			szDirectory;
	CChars			szExpected;
	CFileUtil		cFileUtil;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	cFileUtil.MakeDir("Output");
	szDirectory.Init("Output");
	cFileUtil.FullPath(&szDirectory);

	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("3");
	aszArguments.Add("a b");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments, szDirectory.Text()));
	AssertTrue(cProcess.IsRunning());
	AssertFalse(cProcess.Start(szExecutable.Text(), &aszArguments, szDirectory.Text()));
	cProcess.Wait(&aszLines);
	AssertFalse(cProcess.IsRunning());
	AssertFalse(cProcess.Poll(&aszLines));
	AssertInt(3, cProcess.GetExitCode());

	szExpected.Init("directory ");
	szExpected.Append(szDirectory);
	AssertSize(5, aszLines.NumElements());
	AssertString("one", aszLines.GetText(0));
	AssertString("two", aszLines.GetText(1));
	AssertString(szExpected.Text(), aszLines.GetText(2));
	AssertString("argument a b", aszLines.GetText(3));
	AssertString("three", aszLines.GetText(4));
	szExpected.Kill();
	cProcess.Kill();

	//Once it has exited another can be started.
	aszLines.ReInit();
	cProcess.Init();
	aszArguments.ReInit();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("0");
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Wait(&aszLines);
	AssertInt(0, cProcess.GetExitCode());
	AssertSize(4, aszLines.NumElements());
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Wait(&aszLines);
	AssertSize(8, aszLines.NumElements());
	cProcess.Kill();

	aszLines.Kill();
	aszArguments.Kill();
	szDirectory.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Output is read while the program runs, without waiting for it to exit,
// and a program can be stopped.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessTerminate(void)
{
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;
	CChars			szExecutable;
	int				i;
	bool			bRunning;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("wait");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));

	//Its line arrives while it sleeps.
	bRunning = true;
	for (i = 0; (i < 1000) && (aszLines.NumElements() == 0) && bRunning; i++)
	{
		bRunning = cProcess.Poll(&aszLines);
		ThreadSleep(10);
	}
	AssertTrue(bRunning);
	AssertSize(1, aszLines.NumElements());
	AssertString("waiting", aszLines.GetText(0));

	cProcess.Terminate();
	cProcess.Wait(&aszLines);
	AssertFalse(cProcess.IsRunning());
	AssertTrue(cProcess.GetExitCode() != 0);
	cProcess.Kill();

	//Killing a process stops its program.
	cProcess.Init();
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Kill();
	Pass();

	aszLines.Kill();
	aszArguments.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Codabase's directory is refused while another program has it, and not
// once that program is stopped, which doesn't kill its Codabase.  Nor does
// a program started by the one that has it keep it.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessCodabaseInUse(void)
{
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;
	CChars			szExecutable;
	CFileUtil		cFileUtil;
	CCodabase*		pcCodabase;
	SLogConfig		sLogConfig;
	int				i;
	bool			bRunning;

	cFileUtil.RemoveDir("Output" _FS_ "ProcessCodabase");
	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("codabase");
	aszArguments.Add("Output" _FS_ "ProcessCodabase");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	bRunning = true;
	for (i = 0; (i < 1000) && (aszLines.NumElements() == 0) && bRunning; i++)
	{
		bRunning = cProcess.Poll(&aszLines);
		ThreadSleep(10);
	}
	AssertTrue(bRunning);

	sLogConfig = gcLogger.SetSilent();
	pcCodabase = CCodabaseFactory::Create("Output" _FS_ "ProcessCodabase", DS_No);
	gcLogger.SetConfig(&sLogConfig);
	AssertNull(pcCodabase);

	cProcess.Terminate();
	cProcess.Wait(&aszLines);
	pcCodabase = CCodabaseFactory::Create("Output" _FS_ "ProcessCodabase", DS_No);
	AssertNotNull(pcCodabase);

	//Started while this program has the Codabase, "wait" outlives its hold on it.
	aszArguments.ReInit();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("wait");
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	SafeKill(pcCodabase);
	pcCodabase = CCodabaseFactory::Create("Output" _FS_ "ProcessCodabase", DS_No);
	AssertNotNull(pcCodabase);
	SafeKill(pcCodabase);
	cProcess.Kill();

	aszLines.Kill();
	aszArguments.Kill();
	szExecutable.Kill();
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "ProcessCodabase"));
}


//////////////////////////////////////////////////////////////////////////
//
// Captured, the output is kept byte for byte and the errors apart from
// it.  A process can capture one program and read the lines of the next.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessCapture(void)
{
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;
	CChars			szExecutable;
	CChars			szOutput;
	CChars			szErrors;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("bytes");
	szOutput.Init();
	szErrors.Init();
	cProcess.Init();
	AssertTrue(cProcess.StartCapture(szExecutable.Text(), &aszArguments));
	AssertTrue(cProcess.IsRunning());
	AssertFalse(cProcess.StartCapture(szExecutable.Text(), &aszArguments));
	cProcess.WaitCapture(&szOutput, &szErrors);
	AssertFalse(cProcess.IsRunning());
	AssertFalse(cProcess.PollCapture(&szOutput, &szErrors));
	AssertInt(1, cProcess.GetExitCode());
	AssertSize(7, szOutput.Length());
	AssertMemory("a\0b\r\nc\n", szOutput.Text(), 7);
	AssertString("bad", szErrors.Text());

	//The next program's output and errors are lines again.
	aszLines.Init();
	aszArguments.ReInit();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("0");
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Wait(&aszLines);
	AssertSize(4, aszLines.NumElements());
	AssertString("two", aszLines.GetText(1));

	//And captured again, its errors don't go into its output.
	szOutput.Clear();
	szErrors.Clear();
	AssertTrue(cProcess.StartCapture(szExecutable.Text(), &aszArguments));
	cProcess.WaitCapture(&szOutput, &szErrors);
	AssertInt(0, cProcess.GetExitCode());
	AssertTrue(szOutput.StartsWith("one"));
	AssertTrue(szOutput.EndsWith("three"));
	AssertTrue(szErrors.StartsWith("two"));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, szOutput.Find("two"));
	cProcess.Kill();

	aszLines.Kill();
	szErrors.Kill();
	szOutput.Kill();
	aszArguments.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program that isn't there can't be started on Windows; on Linux it is
// started and exits with 127, as a shell's does.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessMissing(void)
{
	CProcess		cProcess;
	CArrayChars		aszLines;
#ifdef _WIN32
	SLogConfig		sLogConfig;
#endif

	aszLines.Init();
	cProcess.Init();
#ifdef _WIN32
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cProcess.Start("no-such-program-for-test-process.exe", NULL));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(cProcess.IsRunning());
#else
	AssertTrue(cProcess.Start("no-such-program-for-test-process", NULL));
	cProcess.Wait(&aszLines);
	AssertInt(127, cProcess.GetExitCode());
#endif
	cProcess.Kill();
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program has this process's environment with the variables added to it,
// one given twice as it was given last, one of this process's with
// another value; this process's own isn't changed.  With a session of its
// own it has no terminal, and with a group too is stopped with it.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessEnvironment(void)
{
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;
	CChars			szExecutable;

#ifdef _WIN32
	_putenv("TEST_PROCESS_KEPT=kept");
	_putenv("TEST_PROCESS_REPLACED=before");
#else
	setenv("TEST_PROCESS_KEPT", "kept", 1);
	setenv("TEST_PROCESS_REPLACED", "before", 1);
#endif // _WIN32
	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("environment");
	aszArguments.Add("TEST_PROCESS_KEPT");
	aszArguments.Add("TEST_PROCESS_REPLACED");
	aszArguments.Add("TEST_PROCESS_NEW");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Wait(&aszLines);
	AssertSize(4, aszLines.NumElements());
	AssertString("TEST_PROCESS_KEPT=kept", aszLines.GetText(0));
	AssertString("TEST_PROCESS_REPLACED=before", aszLines.GetText(1));
	AssertString("TEST_PROCESS_NEW=(not set)", aszLines.GetText(2));

	aszLines.ReInit();
	cProcess.SetEnvironment("TEST_PROCESS_REPLACED", "after");
	cProcess.SetEnvironment("TEST_PROCESS_NEW", "first");
	cProcess.SetEnvironment("TEST_PROCESS_NEW", "a = b");
	cProcess.SetOwnSession(true);
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Wait(&aszLines);
	AssertInt(0, cProcess.GetExitCode());
	AssertSize(4, aszLines.NumElements());
	AssertString("TEST_PROCESS_KEPT=kept", aszLines.GetText(0));
	AssertString("TEST_PROCESS_REPLACED=after", aszLines.GetText(1));
	AssertString("TEST_PROCESS_NEW=a = b", aszLines.GetText(2));
#ifdef _WIN32
	AssertString("no terminal", aszLines.GetText(3));
#else
	AssertString("no terminal, its own session", aszLines.GetText(3));
#endif // _WIN32
	AssertString("before", getenv("TEST_PROCESS_REPLACED"));
	AssertNull(getenv("TEST_PROCESS_NEW"));

	//Stopped with its group, asked as soon as it is started.
	aszLines.ReInit();
	aszArguments.ReInit();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("wait");
	cProcess.SetOwnGroup(true);
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	cProcess.Terminate();
	cProcess.Wait(&aszLines);
	AssertTrue(cProcess.GetExitCode() != 0);
	cProcess.Kill();

	aszLines.Kill();
	aszArguments.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On Windows cmd.exe is given what follows /c as it is written, its quotes
// its own (a Makefile project's build command): escaped as a C program's
// they were printed as \"a b\", and an if exist "..." found nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessCommandInterpreter(void)
{
#ifdef _WIN32
	CProcess		cProcess;
	CArrayChars		aszArguments;
	CArrayChars		aszLines;

	aszArguments.Init();
	aszArguments.Add("/c");
	aszArguments.Add("echo \"a b\"& if exist \"C:\\Windows\" echo found \"it\"");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start("cmd.exe", &aszArguments));
	cProcess.Wait(&aszLines);
	AssertInt(0, cProcess.GetExitCode());
	AssertSize(2, aszLines.NumElements());
	AssertString("\"a b\"", aszLines.GetText(0));
	AssertString("found \"it\"", aszLines.GetText(1));
	cProcess.Kill();

	//Words after /c are the command too, a space between each.
	aszLines.ReInit();
	aszArguments.ReInit();
	aszArguments.Add("/C");
	aszArguments.Add("echo");
	aszArguments.Add("two");
	aszArguments.Add("words");
	cProcess.Init();
	AssertTrue(cProcess.Start("cmd.exe", &aszArguments));
	cProcess.Wait(&aszLines);
	AssertSize(1, aszLines.NumElements());
	AssertString("two words", aszLines.GetText(0));
	cProcess.Kill();

	aszLines.Kill();
	aszArguments.Kill();
#endif
}


//////////////////////////////////////////////////////////////////////////
//
// Polls pcProcess until szLine is among paszLines, or it has exited.
//
//////////////////////////////////////////////////////////////////////////
static bool TestProcessGroupWaitFor(CProcess* pcProcess, CArrayChars* paszLines, const char* szLine)
{
	size	i;

	for (i = 0; i < 1000; i++)
	{
		if (paszLines->Contains(szLine))
		{
			return true;
		}
		if (!pcProcess->Poll(paszLines))
		{
			return paszLines->Contains(szLine);
		}
		ThreadSleep(10);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Starts "parent", grouped, with the marker szMarker late by iLate
// milliseconds, and waits for it to say it has started "late".
//
//////////////////////////////////////////////////////////////////////////
static void TestProcessGroupStartParent(CProcess* pcProcess, CArrayChars* paszLines, const char* szExecutable, const char* szMarker, int iLate, const char* szHow, bool bOwnGroup)
{
	CArrayChars		aszArguments;
	CChars			szLate;
	CFileUtil		cFileUtil;

	cFileUtil.Delete(szMarker);
	szLate.Init();
	szLate.Append(iLate);
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("parent");
	aszArguments.Add(szMarker);
	aszArguments.Add(szLate.Text());
	if (szHow)
	{
		aszArguments.Add(szHow);
	}
	pcProcess->Init();
	pcProcess->SetOwnGroup(bOwnGroup);
	AssertTrue(pcProcess->Start(szExecutable, &aszArguments));
	AssertTrue(TestProcessGroupWaitFor(pcProcess, paszLines, "started"));
	aszArguments.Kill();
	szLate.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program with a group of its own is stopped with what it started.
// Terminate asks first, and the program can stop itself, though it was
// started by one that ignores Ctrl+C (Windows); the program it started,
// which writes a file late, is stopped too and the file never written
// (it is with the group taken out).  With no grace the group is
// stopped outright.  One that ignores being asked is stopped outright
// once the grace time has passed.  One that ends by itself leaves what it
// started running, unless it was made to end with it (SetEndsWithThis):
// then it is stopped however the one that started it ends.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessGroup(void)
{
	CProcess		cProcess;
	CArrayChars		aszLines;
	CArrayChars		aszArguments;
	CChars			szExecutable;
	CChars			szMarker;
	CFileUtil		cFileUtil;
	int64			iStart;
	int64			iTook;
	int				i;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	cFileUtil.MakeDir("Output");
	szMarker.Init("Output");
	cFileUtil.FullPath(&szMarker);
	cFileUtil.AppendToPath(&szMarker, "GroupMarker.txt");

#ifdef _WIN32
	//Ctrl+C ignored here, as a background job's programs ignore it: the group still hears it.
	SetConsoleCtrlHandler(NULL, TRUE);
#endif // _WIN32

	//Asked: the program says so and exits; what it started is stopped as it exits.
	aszLines.Init();
	TestProcessGroupStartParent(&cProcess, &aszLines, szExecutable.Text(), szMarker.Text(), 1500, NULL, true);
	iStart = GetDebugTickCount();
	cProcess.Terminate();
	cProcess.Wait(&aszLines);
	iTook = GetDebugTickCount() - iStart;
	AssertTrue(iTook < 2500);
	AssertTrue(aszLines.Contains("asked to stop"));
	AssertInt(3, cProcess.GetExitCode());
	cProcess.Kill();
	ThreadSleep(2500);
	AssertFalse(cFileUtil.Exists(szMarker.Text()));
	aszLines.Kill();

	//No grace: stopped outright, not asked.
	aszLines.Init();
	TestProcessGroupStartParent(&cProcess, &aszLines, szExecutable.Text(), szMarker.Text(), 1500, NULL, true);
	cProcess.SetStopGrace(0);
	cProcess.Terminate();
	cProcess.Wait(&aszLines);
	AssertFalse(aszLines.Contains("asked to stop"));
	AssertTrue(cProcess.GetExitCode() != 0);
	AssertTrue(cProcess.GetExitCode() != 3);
	cProcess.Kill();
	ThreadSleep(2500);
	AssertFalse(cFileUtil.Exists(szMarker.Text()));
	aszLines.Kill();

	//Ignoring being asked: stopped outright once the grace time has passed.
	aszLines.Init();
	aszArguments.Init();
	aszArguments.Add("--test-process-output");
	aszArguments.Add("stubborn");
	cProcess.Init();
	cProcess.SetOwnGroup(true);
	cProcess.SetStopGrace(500);
	AssertTrue(cProcess.Start(szExecutable.Text(), &aszArguments));
	AssertTrue(TestProcessGroupWaitFor(&cProcess, &aszLines, "waiting"));
	iStart = GetDebugTickCount();
	cProcess.Terminate();
	AssertTrue(cProcess.IsRunning());
	cProcess.Wait(&aszLines);
	iTook = GetDebugTickCount() - iStart;
	AssertTrue(iTook >= 400);
	AssertTrue(iTook < 5000);
	AssertTrue(cProcess.GetExitCode() != 0);
	cProcess.Kill();
	aszArguments.Kill();
	aszLines.Kill();

	//Ending by itself: what it started goes on, and writes the file.
	aszLines.Init();
	TestProcessGroupStartParent(&cProcess, &aszLines, szExecutable.Text(), szMarker.Text(), 500, "exit", true);
	cProcess.Wait(&aszLines);
	AssertInt(0, cProcess.GetExitCode());
	cProcess.Kill();
	for (i = 0; (i < 500) && !cFileUtil.Exists(szMarker.Text()); i++)
	{
		ThreadSleep(10);
	}
	AssertTrue(cFileUtil.Exists(szMarker.Text()));
	cFileUtil.Delete(szMarker.Text());
	aszLines.Kill();

	//Ending with the program that started it: that program killed outright, as a crash would end it, without a
	//group to stop what it started, and what it started is stopped with it all the same; the file is never written.
	aszLines.Init();
	TestProcessGroupStartParent(&cProcess, &aszLines, szExecutable.Text(), szMarker.Text(), 1500, "ends", false);
	cProcess.Kill();
	ThreadSleep(2500);
	AssertFalse(cFileUtil.Exists(szMarker.Text()));
	aszLines.Kill();

	szMarker.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The least time in microseconds it takes to start a program, of several
// tries: the least is what starting one costs, the rest what else the
// machine was doing.
//
//////////////////////////////////////////////////////////////////////////
#ifdef LINUX_GNU
static int64 TestProcessStartTime(void)
{
	CProcess		cProcess;
	CArrayChars		aszLines;
	struct timespec	sStart;
	struct timespec	sEnd;
	int64			iLeast;
	int64			iTime;
	int				i;

	iLeast = 0;
	aszLines.Init();
	cProcess.Init();
	for (i = 0; i < 10; i++)
	{
		clock_gettime(CLOCK_MONOTONIC, &sStart);
		AssertTrue(cProcess.Start("true", NULL));
		clock_gettime(CLOCK_MONOTONIC, &sEnd);
		cProcess.Wait(&aszLines);
		AssertInt(0, cProcess.GetExitCode());
		iTime = (int64)(sEnd.tv_sec - sStart.tv_sec) * 1000000 + (sEnd.tv_nsec - sStart.tv_nsec) / 1000;
		if ((i == 0) || (iTime < iLeast))
		{
			iLeast = iTime;
		}
	}
	cProcess.Kill();
	aszLines.Kill();
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// Starting a program costs no more from a process that holds a lot of
// memory: an IDE with its index starts a compiler for every file.  Forked,
// its page tables were copied each time (5 ms for the 512 MB here, and
// well over 50 ms for an IDE's gigabytes).
//
//////////////////////////////////////////////////////////////////////////
void TestProcessLargeParent(void)
{
	char*	pcMemory;
	size	uiSize;
	size	ui;
	int64	iTime;

	uiSize = (size)512 * 1024 * 1024;
	pcMemory = (char*)mmap(NULL, uiSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	AssertTrue(pcMemory != (char*)MAP_FAILED);
	madvise(pcMemory, uiSize, MADV_NOHUGEPAGE);
	for (ui = 0; ui < uiSize; ui += 4096)
	{
		pcMemory[ui] = 1;
	}
	iTime = TestProcessStartTime();
	munmap(pcMemory, uiSize);
	AssertTrue(iTime < 2500);
}


//////////////////////////////////////////////////////////////////////////
//
// A program started hears the signals this process catches or this thread
// holds back as any program does, and starting one changes neither here.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessSignals(void)
{
	CProcess			cProcess;
	CArrayChars			aszArguments;
	CArrayChars			aszLines;
	struct sigaction	sCaught;
	struct sigaction	sBefore;
	struct sigaction	sAfter;
	sigset_t			sHeld;
	sigset_t			sSignals;

	memset(&sCaught, 0, sizeof(sCaught));
	sCaught.sa_handler = TestProcessAskedToStop;
	sigemptyset(&sCaught.sa_mask);
	sigaction(SIGUSR1, &sCaught, &sBefore);
	sigemptyset(&sHeld);
	sigaddset(&sHeld, SIGUSR2);
	pthread_sigmask(SIG_BLOCK, &sHeld, &sSignals);

	aszArguments.Init();
	aszArguments.Add("-c");
	aszArguments.Add("kill -USR1 $$; echo heard nothing");
	aszLines.Init();
	cProcess.Init();
	AssertTrue(cProcess.Start("sh", &aszArguments));
	cProcess.Wait(&aszLines);
	AssertInt(128 + SIGUSR1, cProcess.GetExitCode());
	AssertSize(0, aszLines.NumElements());
	cProcess.Kill();

	sigaction(SIGUSR1, NULL, &sAfter);
	AssertTrue(sAfter.sa_handler == TestProcessAskedToStop);
	sigaction(SIGUSR1, &sBefore, NULL);
	pthread_sigmask(SIG_SETMASK, &sSignals, &sHeld);
	AssertTrue(sigismember(&sHeld, SIGUSR2) == 1);
	AssertTrue(sigismember(&sHeld, SIGUSR1) == 0);
	aszLines.Kill();
	aszArguments.Kill();
}
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProcess(void)
{
	BeginTests();

	TestProcessOutput();
	TestProcessTerminate();
	TestProcessCodabaseInUse();
	TestProcessCapture();
	TestProcessMissing();
	TestProcessEnvironment();
	TestProcessCommandInterpreter();
	TestProcessGroup();
#ifdef LINUX_GNU
	TestProcessLargeParent();
	TestProcessSignals();
#endif // LINUX_GNU

	TestStatistics();
}

