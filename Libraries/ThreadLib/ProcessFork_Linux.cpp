#ifdef LINUX_GNU
#include <errno.h>
#include <limits.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StackMemory.h"
#include "BaseLib/LinuxError.h"
#include "BaseLib/NativeThread.h"
#include "ProcessFork.h"


extern char** environ;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ReapProcess(void* pvProcess)
{
	waitpid((pid_t)(size_t)pvProcess, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool GetThisExecutable(CChars* pszDest)
{
	char	szExecutable[PATH_MAX + 1];
	ssize_t	iLength;

	iLength = readlink("/proc/self/exe", szExecutable, PATH_MAX);
	if (iLength == -1)
	{
		gcLogger.Error2(__METHOD__, "readlink failed [", LinuxErrorCodeToString(errno), "].", NULL);
		return false;
	}
	szExecutable[iLength] = '\0';
	pszDest->Append(szExecutable);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ForkProcess(CArrayChars* paszParameters, bool bWaitForProcessToExit)
{
	CChars	szExecutable;
	char**	aszArguments;
	CStackMemory<>	cArguments;
	size	uiNumParameters;
	size	i;
	pid_t	iProcess;
	int		iResult;
	CNativeThread	cReaper;

	szExecutable.Init();
	if (!GetThisExecutable(&szExecutable))
	{
		szExecutable.Kill();
		return false;
	}

	//argv is the program followed by the parameters, and ends with NULL.
	uiNumParameters = paszParameters->NumElements();
	aszArguments = (char**)cArguments.Init((uiNumParameters + 2) * sizeof(char*));
	aszArguments[0] = szExecutable.Text();
	for (i = 0; i < uiNumParameters; i++)
	{
		aszArguments[i + 1] = paszParameters->GetText(i);
	}
	aszArguments[uiNumParameters + 1] = NULL;

	// Start the child process.
	iResult = posix_spawn(&iProcess, szExecutable.Text(), NULL, NULL, aszArguments, environ);
	cArguments.Kill();
	szExecutable.Kill();
	if (iResult != 0)
	{
		gcLogger.Error2(__METHOD__, "posix_spawn failed [", LinuxErrorCodeToString(iResult), "].", NULL);
		return false;
	}

	if (bWaitForProcessToExit)
	{
		// Wait until child process exits.
		waitpid(iProcess, NULL, 0);
	}
	else
	{
		//Windows forgets the child once its handles are closed.  A Linux child
		//stays a zombie until it is waited for, so wait for it in the background.
		cReaper.Init();
		cReaper.Start(ReapProcess, (void*)(size_t)iProcess);
		cReaper.Detach();
		cReaper.Kill();
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//	xdg-open, or szProgram, found on the PATH and started in a session of
//	its own, so it isn't ended with this program's; reaped in the
//	background as ForkProcess's are.
//
//////////////////////////////////////////////////////////////////////////
bool OpenFileWithSystemProgram(const char* szFileName, const char* szProgram)
{
	char*				aszArguments[3];
	posix_spawnattr_t	sAttributes;
	pid_t				iProcess;
	int					iResult;
	CNativeThread		cReaper;

	if (szFileName == NULL)
	{
		return false;
	}
	if (szProgram == NULL)
	{
		szProgram = "xdg-open";
	}
	aszArguments[0] = (char*)szProgram;
	aszArguments[1] = (char*)szFileName;
	aszArguments[2] = NULL;
	posix_spawnattr_init(&sAttributes);
	posix_spawnattr_setflags(&sAttributes, POSIX_SPAWN_SETSID);
	iResult = posix_spawnp(&iProcess, szProgram, NULL, &sAttributes, aszArguments, environ);
	posix_spawnattr_destroy(&sAttributes);
	if (iResult != 0)
	{
		return false;
	}
	cReaper.Init();
	cReaper.Start(ReapProcess, (void*)(size_t)iProcess);
	cReaper.Detach();
	cReaper.Kill();
	return true;
}


#endif // LINUX_GNU

