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
#ifndef __PROCESS_H__
#define __PROCESS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"


//Another program run with its output read back, like a compiler run by a build.  Started with Start its standard
//output and error are one stream, read a line at a time without waiting (Poll) so whatever runs it can carry on, such
//as a window's tick.  Started with StartCapture its output is kept exactly as it was written, every byte, and its
//errors apart from it (PollCapture), for output that is data, like a file's contents from git.  Its standard input is
//empty.  Output after the program exits, from programs it started that are still running, isn't waited for.
//
//Given a group of its own (SetOwnGroup), the program and every program it starts are stopped together: a job object
//on Windows, a process group on Linux.  Terminate then asks them to stop first (a Ctrl+C on the program's console,
//SIGTERM to the group), so a build's tools can delete what they were half way through writing, and Poll stops them
//outright once the grace time has passed, or once the program has exited with others of its group still running.  A
//program that ends by itself leaves what it started running (a compiler's shared server, mspdbsrv.exe, outlives it).
//On Windows a program inherits ignoring Ctrl+C, so starting one with a group of its own makes this process stop
//ignoring it (a background job's programs do) for the program to hear the request.
//
//Made to end with this process (SetEndsWithThis), the program is stopped when this process ends however it ends, a
//crash or being killed too, with what it started on Windows: an emulator a debugger started, which would otherwise
//run on with nothing attached.  A job object that stops what it holds when closed on Windows; on Linux the program
//is sent SIGKILL when the thread that started it ends (PR_SET_PDEATHSIG), so start it from the main thread.
//
//The program has this process's environment, with the variables added to it (SetEnvironment).  Given a session of its
//own (SetOwnSession) it has no terminal on Linux, so nothing it runs can ask a question on the one this process was
//started from, which nobody may be looking at; on Windows it never has (its console has no window).
class CProcess
{
protected:
	void*	mpvProcess;		//The process's handle (Windows) or id (Linux).
	void*	mpvOutput;		//The read end of its output's pipe.
	void*	mpvErrors;		//The read end of its errors' pipe, NULL unless captured.
	CChars	mszPartial;		//Output after the last line end.
	int		miExitCode;
	bool	mbRunning;
	bool	mbOwnGroup;		//The next program started is given a group of its own (SetOwnGroup).
	bool	mbEndsWithThis;	//The next program started is stopped when this process ends (SetEndsWithThis).
	bool	mbOwnSession;	//The next program started is given a session of its own (SetOwnSession).
	CArrayChars	maszEnvironment;  //What the programs started have added to this process's environment, "NAME=value".
	void*	mpvGroup;		//The running program's job object (Windows), NULL if it has no group of its own.
	void*	mpvLifetime;	//The job object that stops the running program when this process ends (Windows), NULL if
						//it hasn't one or its group's job does (SetEndsWithThis with SetOwnGroup).
	bool	mbStopping;		//Terminate has asked its group to stop; Poll stops it outright from miStopAt on.
	int64	miStopAt;		//GetDebugTickCount's milliseconds.
	int32	miStopGrace;	//How long a group asked to stop has before it is stopped outright, in milliseconds.

public:
	void	Init(void);
	void	Kill(void);

	bool	Start(const char* szExecutable, CArrayChars* paszArguments, const char* szWorkingDirectory = NULL);
	bool	Poll(CArrayChars* paszLines);
	void	Wait(CArrayChars* paszLines);

	bool	StartCapture(const char* szExecutable, CArrayChars* paszArguments, const char* szWorkingDirectory = NULL);
	bool	PollCapture(CChars* pszOutput, CChars* pszErrors);
	void	WaitCapture(CChars* pszOutput, CChars* pszErrors);

	void	SetOwnGroup(bool bOwnGroup);
	void	SetEndsWithThis(bool bEndsWithThis);
	void	SetOwnSession(bool bOwnSession);
	void	SetEnvironment(const char* szName, const char* szValue);
	void	SetStopGrace(int32 iMilliseconds);
	void	Terminate(void);

	bool	IsRunning(void) const;
	int		GetExitCode(void) const;

protected:
	bool	Start(const char* szExecutable, CArrayChars* paszArguments, const char* szWorkingDirectory, bool bCapture);
	bool	Exited(void);
	void	StopGroupLate(void);
	void	ReadLines(CArrayChars* paszLines);
	void	ReadCaptured(CChars* pszOutput, CChars* pszErrors);
	void	ReadAll(void* pvPipe, CChars* pszDest);
	void	AppendOutput(const char* szOutput, size uiLength, CArrayChars* paszLines);
	void	EndOutput(CArrayChars* paszLines);
	bool	IsEnvironmentReplaced(const char* szVariable);

	//By platform.
	bool	StartProcess(const char* szExecutable, CArrayChars* paszArguments, const char* szWorkingDirectory, bool bCapture);
	size	ReadPipe(void* pvPipe, char* szBuffer, size uiMaxLength);
	void	ClosePipe(void* pvPipe);
	bool	HasExited(int* piExitCode);
	void	TerminateProcess(void);
	bool	AskGroupToStop(void);
	void	StopGroup(void);
	void	CloseProcess(void);
	void	Pause(void);
#ifdef _WIN32
	void	AppendEnvironment(CChars* pszDest);
#endif // _WIN32
};


#endif // __PROCESS_H__

