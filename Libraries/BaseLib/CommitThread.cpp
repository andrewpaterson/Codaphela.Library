/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "Atomic.h"
#include "Codabase.h"
#include "WriteTransaction.h"
#include "CommitThread.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Init(CCodabase* pcCodabase)
{
	mpcCodabase = pcCodabase;
	mcThread.Init();
	mcMutex.Init();
	mcChanged.Init();
	meSealed = SC_None;
	mpcSession = NULL;
	mpcRecords = NULL;
	miHolds = 0;
	mbHeld = false;
	mbStop = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Kill(void)
{
	Stop();
	mcChanged.Kill();
	mcMutex.Kill();
	mcThread.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the thread if it isn't running yet.  Only the session's direct calls ask,
// one at a time.  False if there can be no thread, when the caller commits.
//
//////////////////////////////////////////////////////////////////////////
bool CCommitThread::Start(void)
{
#ifdef __LIBC65__
	//The disk is written on the thread that commits: a second one would share the only processor.
	return false;
#else
	if (mcThread.IsStarted())
	{
		return true;
	}
	return mcThread.Start(Run, this);
#endif // __LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the thread.  A commit it has been asked for is made first.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Stop(void)
{
	if (mcThread.IsStarted())
	{
		mcMutex.Lock();
		mbStop = true;
		mcChanged.WakeAll();
		mcMutex.Unlock();
		mcThread.Join();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Asks the thread to commit pcRecords, pcSession's sealed set.  The one before must
// have been taken.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Commit(CWriteTransaction* pcSession, CMapBlock* pcRecords)
{
	mcMutex.Lock();
	mpcSession = pcSession;
	mpcRecords = pcRecords;
	AtomicStore(&miHolds, 1);
	meSealed = SC_Asked;
	mcChanged.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// How far the commit is.  One that has ended is told of once: the session has its
// sealed set back.
//
//////////////////////////////////////////////////////////////////////////
ESealedCommit CCommitThread::Take(void)
{
	ESealedCommit	eSealed;

	mcMutex.Lock();
	eSealed = meSealed;
	if ((eSealed == SC_Committed) || (eSealed == SC_Failed))
	{
		meSealed = SC_None;
		mpcSession = NULL;
		mpcRecords = NULL;
		AtomicStore(&miHolds, 0);
	}
	mcMutex.Unlock();
	return eSealed;
}


//////////////////////////////////////////////////////////////////////////
//
// Waits until the commit asked for has ended.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Wait(void)
{
	mcMutex.Lock();
	while ((meSealed == SC_Asked) || (meSealed == SC_Committing))
	{
		mcChanged.Wait(&mcMutex);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the thread from beginning a commit until it is called with false, so that a
// test can use the session over a sealed set for as long as it likes.  Stop lets
// it go on.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Hold(bool bHold)
{
	mcMutex.Lock();
	mbHeld = bHold;
	mcChanged.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the sealed set still has its locks and names.  Once it hasn't the store
// has its changes, and another transaction may have changed them since.
//
//////////////////////////////////////////////////////////////////////////
bool CCommitThread::HoldsResources(void)
{
	return AtomicLoad(&miHolds) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the thread from letting go of the sealed set's locks and names while the
// session takes any for its new set.  The store mutex and the lock manager's are
// taken inside it, never the other way.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Lock(void)
{
	mcMutex.Lock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Unlock(void)
{
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Run(void* pvCommitThread)
{
	((CCommitThread*)pvCommitThread)->Run();
}


//////////////////////////////////////////////////////////////////////////
//
// Commits each sealed set asked for until it is stopped.  The locks and the names of
// one that failed are kept, for the session to let go of as it ends: its changes
// were never made.
//
//////////////////////////////////////////////////////////////////////////
void CCommitThread::Run(void)
{
	bool		bResult;
	CMapBlock*	pcRecords;

	mcMutex.Lock();
	for (;;)
	{
		while (((meSealed != SC_Asked) || mbHeld) && !mbStop)
		{
			mcChanged.Wait(&mcMutex);
		}
		if (meSealed != SC_Asked)
		{
			break;
		}

		meSealed = SC_Committing;
		pcRecords = mpcRecords;
		mcMutex.Unlock();
		bResult = mpcCodabase->CommitWriteSet(pcRecords);
		mcMutex.Lock();

		if (bResult)
		{
			AtomicStore(&miHolds, 0);
			mpcSession->ReleaseSealed();
		}
		meSealed = bResult ? SC_Committed : SC_Failed;
		mcChanged.WakeAll();
	}
	mcMutex.Unlock();
}

