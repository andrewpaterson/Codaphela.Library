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


//////////////////////////////////////////////////////////////////////////
//
// The program writes its output and errors into one pipe this process
// reads, or into a pipe each if they are captured, and reads its input
// from nothing (NUL).  It has no console window.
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
	bResult = CreateProcess(NULL, szCommandLine.Text(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, szWorkingDirectory, &sStartUpInfo, &sProcessInformation) != 0;
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, "CreateProcess failed [", WindowsErrorCodeToString(GetLastError()), "] for [", szCommandLine.Text(), "].", NULL);
	}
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

