/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ThreadLib

Codaphela ThreadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ThreadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ThreadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifdef _WIN32
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/WindowsHeaders.h"
#include "BaseLib/WindowsError.h"
#include "BaseLib/Timer.h"
#include "ProcessFork.h"
#include "Process.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether szExecutable is cmd.exe, which doesn't read its command line as
// a C program does.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCommandInterpreter(const char* szExecutable)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	bool		bResult;

	szName.Init();
	cFileUtil.GetFileName(&szName, szExecutable);
	bResult = (StringInsensitiveCompare(szName.Text(), "cmd.exe") == 0) || (StringInsensitiveCompare(szName.Text(), "cmd") == 0);
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// cmd.exe's /C and the command after it, paszArguments' from uiFirst on
// as they are written, a space between each: cmd.exe takes what follows
// /C as the command, its quotes its own, so they aren't escaped as a C
// program's are (\"), which it would run as written.  /S takes exactly the
// outer quotes off, whatever is between them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendCommandInterpreterCommand(CChars* pszCommandLine, CArrayChars* paszArguments, size uiFirst)
{
	size	i;

	pszCommandLine->Append("/S /C \"");
	for (i = uiFirst; i < paszArguments->NumElements(); i++)
	{
		if (i != uiFirst)
		{
			pszCommandLine->Append(' ');
		}
		pszCommandLine->Append(paszArguments->GetText(i));
	}
	pszCommandLine->Append('"');
}


//When AskGroupToStop last sent a Ctrl+C, GetDebugTickCount's, and whether TakeSentCtrlC has had it.
static int64			giCtrlCSentAt = 0;
static volatile LONG	giCtrlCTaken = 0;


//////////////////////////////////////////////////////////////////////////
//
// The Ctrl+C AskGroupToStop sends reaches this process too, attached to
// the program's console as it is sent; it is taken, not acted on (a
// process's own Ctrl+C would end it).  Another, later, is left to the
// process's other handlers.
//
//////////////////////////////////////////////////////////////////////////
static BOOL WINAPI TakeSentCtrlC(DWORD uiType)
{
	if ((uiType == CTRL_C_EVENT) && (GetDebugTickCount() - giCtrlCSentAt < 5000))
	{
		InterlockedExchange(&giCtrlCTaken, 1);
		return TRUE;
	}
	return FALSE;
}


//////////////////////////////////////////////////////////////////////////
//
// A job object of its own holding hProcess, started suspended so that it
// hasn't started anything outside it yet; NULL if it can't have one.
// Closing the job doesn't stop what is in it unless bStopOnClose: then
// it does, and as this process alone has the handle (not inherited), so
// does this process ending, however it ends.
//
//////////////////////////////////////////////////////////////////////////
static HANDLE PutInJob(HANDLE hProcess, bool bStopOnClose)
{
	HANDLE								hJob;
	JOBOBJECT_EXTENDED_LIMIT_INFORMATION	sLimits;

	hJob = CreateJobObject(NULL, NULL);
	if (!hJob)
	{
		return NULL;
	}
	if (bStopOnClose)
	{
		ZeroMemory(&sLimits, sizeof(sLimits));
		sLimits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		if (!SetInformationJobObject(hJob, JobObjectExtendedLimitInformation, &sLimits, sizeof(sLimits)))
		{
			CloseHandle(hJob);
			return NULL;
		}
	}
	if (!AssignProcessToJobObject(hJob, hProcess))
	{
		CloseHandle(hJob);
		return NULL;
	}
	return hJob;
}


//////////////////////////////////////////////////////////////////////////
//
// The environment CreateProcess is given, each variable ended by a '\0'
// and the last by another: this process's but what is given another
// value, then what is given.  Nothing if nothing is given (the program
// then has this process's).
//
//////////////////////////////////////////////////////////////////////////
void CProcess::AppendEnvironment(CChars* pszDest)
{
	char*	szVariables;
	char*	szVariable;
	size	i;

	if (maszEnvironment.NumElements() == 0)
	{
		return;
	}
	szVariables = GetEnvironmentStringsA();
	for (szVariable = szVariables; szVariable && (*szVariable != '\0'); szVariable += strlen(szVariable) + 1)
	{
		if (!IsEnvironmentReplaced(szVariable))
		{
			pszDest->Append(szVariable, strlen(szVariable) + 1);
		}
	}
	if (szVariables)
	{
		FreeEnvironmentStringsA(szVariables);
	}
	for (i = 0; i < maszEnvironment.NumElements(); i++)
	{
		pszDest->Append(maszEnvironment.GetText(i), strlen(maszEnvironment.GetText(i)) + 1);
	}
	pszDest->Append("\0", 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The program writes its output and errors into one pipe this process
// reads, or into a pipe each if they are captured, and reads its input
// from nothing (NUL).  It has no console window: a console of its own
// without one.  Given a group of its own it is put in a job object
// before it runs; one that can't be runs without a group.
//
//////////////////////////////////////////////////////////////////////////
bool CProcess::StartProcess(const char* szExecutable, CArrayChars* paszArguments, const char* szWorkingDirectory, bool bCapture)
{
	SECURITY_ATTRIBUTES		sInherited;
	HANDLE					hRead;
	HANDLE					hWrite;
	HANDLE					hErrorsRead;
	HANDLE					hErrorsWrite;
	HANDLE					hNull;
	STARTUPINFO				sStartUpInfo;
	PROCESS_INFORMATION		sProcessInformation;
	CChars					szCommandLine;
	CChars					szEnvironment;
	size					i;
	bool					bResult;
	bool					bCommandInterpreter;

	ZeroMemory(&sInherited, sizeof(sInherited));
	sInherited.nLength = sizeof(sInherited);
	sInherited.bInheritHandle = TRUE;
	if (!CreatePipe(&hRead, &hWrite, &sInherited, 0))
	{
		gcLogger.Error2(__METHOD__, "CreatePipe failed [", WindowsErrorCodeToString(GetLastError()), "].", NULL);
		return false;
	}
	hErrorsRead = NULL;
	hErrorsWrite = hWrite;
	if (bCapture)
	{
		if (!CreatePipe(&hErrorsRead, &hErrorsWrite, &sInherited, 0))
		{
			gcLogger.Error2(__METHOD__, "CreatePipe failed [", WindowsErrorCodeToString(GetLastError()), "].", NULL);
			CloseHandle(hRead);
			CloseHandle(hWrite);
			return false;
		}
		SetHandleInformation(hErrorsRead, HANDLE_FLAG_INHERIT, 0);
	}

	//Only the program's end of the pipe is passed to it.
	SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);
	hNull = CreateFile("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sInherited, OPEN_EXISTING, 0, NULL);

	szCommandLine.Init();
	AppendQuotedArgument(&szCommandLine, (char*)szExecutable);
	bCommandInterpreter = IsCommandInterpreter(szExecutable);
	for (i = 0; i < paszArguments->NumElements(); i++)
	{
		szCommandLine.Append(' ');
		if (bCommandInterpreter && (StringInsensitiveCompare(paszArguments->GetText(i), "/c") == 0))
		{
			AppendCommandInterpreterCommand(&szCommandLine, paszArguments, i + 1);
			break;
		}
		AppendQuotedArgument(&szCommandLine, paszArguments->GetText(i));
	}

	ZeroMemory(&sStartUpInfo, sizeof(sStartUpInfo));
	sStartUpInfo.cb = sizeof(sStartUpInfo);
	sStartUpInfo.dwFlags = STARTF_USESTDHANDLES;
	sStartUpInfo.hStdInput = hNull;
	sStartUpInfo.hStdOutput = hWrite;
	sStartUpInfo.hStdError = hErrorsWrite;
	ZeroMemory(&sProcessInformation, sizeof(sProcessInformation));

	//A group is asked to stop with a Ctrl+C, which a program started by one that ignores Ctrl+C (a background job's)
	//would ignore too, inheriting it: so this process stops ignoring it first, and the program inherits that.
	if (mbOwnGroup)
	{
		SetConsoleCtrlHandler(NULL, FALSE);
	}
	szEnvironment.Init();
	AppendEnvironment(&szEnvironment);
	bResult = CreateProcess(NULL, szCommandLine.Text(), NULL, NULL, TRUE, CREATE_NO_WINDOW | ((mbOwnGroup || mbEndsWithThis) ? CREATE_SUSPENDED : 0), szEnvironment.Empty() ? NULL : szEnvironment.Text(), szWorkingDirectory, &sStartUpInfo, &sProcessInformation) != 0;
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, "CreateProcess failed [", WindowsErrorCodeToString(GetLastError()), "] for [", szCommandLine.Text(), "].", NULL);
	}
	szEnvironment.Kill();
	szCommandLine.Kill();

	//The program has its own copies; when it (and what it starts) closes them, the pipe ends.
	CloseHandle(hWrite);
	if (bCapture)
	{
		CloseHandle(hErrorsWrite);
	}
	if (hNull != INVALID_HANDLE_VALUE)
	{
		CloseHandle(hNull);
	}
	if (!bResult)
	{
		CloseHandle(hRead);
		if (bCapture)
		{
			CloseHandle(hErrorsRead);
		}
		return false;
	}

	mpvGroup = NULL;
	mpvLifetime = NULL;
	if (mbOwnGroup)
	{
		mpvGroup = PutInJob(sProcessInformation.hProcess, mbEndsWithThis);
	}
	else if (mbEndsWithThis)
	{
		mpvLifetime = PutInJob(sProcessInformation.hProcess, true);
	}
	if (mbOwnGroup || mbEndsWithThis)
	{
		ResumeThread(sProcessInformation.hThread);
	}
	CloseHandle(sProcessInformation.hThread);
	mpvProcess = sProcessInformation.hProcess;
	mpvOutput = hRead;
	mpvErrors = hErrorsRead;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads what is in pvPipe now, without waiting for more.  0 if nothing
// is, or pvPipe is NULL.
//
//////////////////////////////////////////////////////////////////////////
size CProcess::ReadPipe(void* pvPipe, char* pcBuffer, size uiMaxLength)
{
	DWORD	uiAvailable;
	DWORD	uiRead;

	if (!pvPipe)
	{
		return 0;
	}
	if (!PeekNamedPipe((HANDLE)pvPipe, NULL, 0, NULL, &uiAvailable, NULL) || (uiAvailable == 0))
	{
		return 0;
	}
	if (!ReadFile((HANDLE)pvPipe, pcBuffer, (uiAvailable < uiMaxLength) ? uiAvailable : (DWORD)uiMaxLength, &uiRead, NULL))
	{
		return 0;
	}
	return (size)uiRead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProcess::ClosePipe(void* pvPipe)
{
	CloseHandle((HANDLE)pvPipe);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CProcess::HasExited(int* piExitCode)
{
	DWORD	uiExitCode;

	if (WaitForSingleObject((HANDLE)mpvProcess, 0) != WAIT_OBJECT_0)
	{
		return false;
	}
	if (mbStopping)
	{
		//What it started that is still running was asked to stop with it.
		StopGroup();
	}
	GetExitCodeProcess((HANDLE)mpvProcess, &uiExitCode);
	*piExitCode = (int)uiExitCode;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its exit code is 1.
//
//////////////////////////////////////////////////////////////////////////
void CProcess::TerminateProcess(void)
{
	::TerminateProcess((HANDLE)mpvProcess, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A Ctrl+C on the program's console, to every program on it (MSBuild
// cancels its build on it; a compiler deletes what it was writing).  This
// process attaches to that console to send it, so a console of its own is
// let go first and its parent's taken after (a test run in a terminal):
// only one thread may ask at a time.  Attaching to a console forgets the
// handlers set before, so TakeSentCtrlC is set after, and the console is
// let go only once it has taken the Ctrl+C: it comes on a thread of its
// own, and a Ctrl+C with no handler set would end this process.  False if
// it couldn't be sent (the program has exited, so its console has gone).
//
//////////////////////////////////////////////////////////////////////////
bool CProcess::AskGroupToStop(void)
{
	DWORD	uiProcessId;
	bool	bHadConsole;
	bool	bSent;
	int		i;

	uiProcessId = GetProcessId((HANDLE)mpvProcess);
	bHadConsole = false;
	if (!AttachConsole(uiProcessId))
	{
		if (GetLastError() != ERROR_ACCESS_DENIED)
		{
			return false;
		}
		bHadConsole = true;
		FreeConsole();
		if (!AttachConsole(uiProcessId))
		{
			AttachConsole(ATTACH_PARENT_PROCESS);
			return false;
		}
	}
	SetConsoleCtrlHandler(TakeSentCtrlC, FALSE);
	SetConsoleCtrlHandler(TakeSentCtrlC, TRUE);
	giCtrlCSentAt = GetDebugTickCount();
	InterlockedExchange(&giCtrlCTaken, 0);
	bSent = GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0) != 0;
	for (i = 0; bSent && (i < 1000) && (giCtrlCTaken == 0); i++)
	{
		Sleep(1);
	}
	FreeConsole();
	if (bHadConsole)
	{
		AttachConsole(ATTACH_PARENT_PROCESS);
	}
	return bSent;
}


//////////////////////////////////////////////////////////////////////////
//
// Every program in the job, the program too, exit code 1.
//
//////////////////////////////////////////////////////////////////////////
void CProcess::StopGroup(void)
{
	if (mpvGroup)
	{
		TerminateJobObject((HANDLE)mpvGroup, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProcess::CloseProcess(void)
{
	if (mpvOutput)
	{
		ClosePipe(mpvOutput);
		mpvOutput = NULL;
	}
	if (mpvErrors)
	{
		ClosePipe(mpvErrors);
		mpvErrors = NULL;
	}
	if (mpvProcess)
	{
		CloseHandle((HANDLE)mpvProcess);
		mpvProcess = NULL;
	}
	if (mpvGroup)
	{
		CloseHandle((HANDLE)mpvGroup);
		mpvGroup = NULL;
	}
	if (mpvLifetime)
	{
		CloseHandle((HANDLE)mpvLifetime);
		mpvLifetime = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A moment between looks at a program being waited for.
//
//////////////////////////////////////////////////////////////////////////
void CProcess::Pause(void)
{
	Sleep(5);
}


#endif // _WIN32

