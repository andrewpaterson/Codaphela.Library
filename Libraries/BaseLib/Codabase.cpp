#include "Logger.h"
#include "NativeThread.h"
#include "MapHelper.h"
#include "WriteTransaction.h"
#include "ReadTransaction.h"
#include "IndexTreeHelper.h"
#include "Codabase.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: Start makes mcNamedIndexedData and sets mbStarted, which whatever reads it asks for first.
void CCodabase::Init(const char* szDirectory, EDurableSync eSync, CLifeInit<CIndexedDataConfig> cIndexConfig, CLifeInit<CNamedIndexesConfig> cNamedConfig)
{
	CIndexTreeHelper	cHelper;
	CFileUtil			cFileUtil;
	CChars				szLock;
	bool				bPaths;

	bPaths = cHelper.Init(szDirectory, "Primary", "Backup", false);
	bPaths = cFileUtil.InitPathIn(&szLock, szDirectory, CODABASE_LOCK_FILE) && bPaths;
	mcLockFile.Init(szLock);
	bPaths = !StrEmpty(mcLockFile.GetFilename()) && bPaths;
	szLock.Kill();

	//A previous session that crashed during a commit is recovered by Start.  Without its paths it isn't started.
	mbControllerInitialised = mcFileController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory()) && bPaths;
	mcFileController.SetSync(eSync);
	mcIndexConfig = cIndexConfig;
	mcNamedConfig = cNamedConfig;
	mbStarted = false;
	mcMutex.Init();
	mbFailed = false;
	mbWriting = false;
	mbWritesHeld = false;
	mcVersions.Init();
	miCommitNumber = 0;
	maiSnapshots.Init();
	mcLocks.Init(LockWaiting, this);
	mcReservedNames.Init(true, true);
	miLastStartNumber = 0;
	mapcWriters.Init();
	mapcReaders.Init();
	mcSessionMutex.Init();
	mcWritten.Init();
	mcSessionFinished.Init();
	mcDirectCallEnded.Init();
	mcCommitThread.Init(this);
	mpcSession = NULL;
	miSessionThread = 0;
	mbDirectCall = false;
	mbIterationRefused = false;
	miDirectCallThread = 0;
	miDirectCallsWaiting = 0;
	miOpensWaiting = 0;

	cHelper.Kill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Start(void)
{
	bool	bResult;

	if (mbStarted)
	{
		return gcLogger.Error2(__METHOD__, " Codabase has already been started.", NULL);
	}
	if (!mbControllerInitialised)
	{
		return gcLogger.Error2(__METHOD__, " Codabase file controller could not be initialised.", NULL);
	}
	if (mcIndexConfig.GetLife() == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Codabase could not be started before.  Kill it and make another.", NULL);
	}

	if (!LockDirectory())
	{
		return gcLogger.Error2(__METHOD__, " Codabase could not be started: [", mcLockFile.GetFilename(), "] could not be locked.  Another program, or another Codabase in this one, has the directory, or it can't be written to.", NULL);
	}

	mcMutex.Lock();
	bResult = mcFileController.Recover();
	if (!bResult)
	{
		mcMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " Codabase could not recover from an incomplete commit.", NULL);
	}

	//The bracket stays open from here on so the store can always be read.  Commits end it and begin the next one.
	bResult = mcFileController.Begin();
	if (bResult)
	{
		//Its configs are mcNamedIndexedData's to release from here on, whatever its Init returns.
		bResult = mcNamedIndexedData.Init(&mcFileController, mcIndexConfig, mcNamedConfig);
		mcIndexConfig.Null();
		mcNamedConfig.Null();
		if (!bResult)
		{
			//Nothing has been written: what Init made is thrown away with the bracket.
			AbandonStart();
			return gcLogger.Error2(__METHOD__, " Codabase [", mcFileController.GetDirectory(), "] could not be read.  Its files are left as they were.", NULL);
		}
		bResult = mcFileController.End();
		bResult = bResult && mcFileController.Begin();
		if (!bResult)
		{
			//What End wrote before it failed is put back, or finished, by the next Start's Recover.
			AbandonStart();
			return gcLogger.Error2(__METHOD__, " Codabase [", mcFileController.GetDirectory(), "] could not be written.", NULL);
		}
		mbStarted = true;
	}
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::AbandonStart(void)
{
	mcFileController.Abort();
	mcNamedIndexedData.Kill();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The lock file is never deleted: another program may have opened it and
// be about to lock it, and a third would then make and lock a new one.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::LockDirectory(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.TouchDir(mcLockFile.GetFilename(), true);
	if (!mcLockFile.Open(EFM_ReadWrite_Create))
	{
		return false;
	}
	if (!mcLockFile.Lock())
	{
		mcLockFile.Close();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Ends what a config holds for an index tree that was never made.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::KillTreeObjects(CLifeInit<CIndexTreeDataOrderer> cOrderer, CLifeInit<CIndexTreeEvictionStrategy> cStrategy)
{
	CLife<CIndexTreeDataOrderer>		cOrdererLife;
	CLife<CIndexTreeEvictionStrategy>	cStrategyLife;
	CIndexTreeDataOrderer*				pcOrderer;
	CIndexTreeEvictionStrategy*			pcStrategy;

	cOrderer.ConfigureLife(&cOrdererLife, &pcOrderer);
	cOrdererLife.Kill();
	cStrategy.ConfigureLife(&cStrategyLife, &pcStrategy);
	cStrategyLife.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::Kill(void)
{
	CLife<CIndexedDataConfig>		cIndexLife;
	CLife<CNamedIndexesConfig>		cNamedLife;
	CIndexedDataConfig*				pcIndexConfig;
	CNamedIndexesConfig*			pcNamedConfig;

	//A commit the session started is made: it was told it would be.
	mcCommitThread.Stop();
	if (mpcSession != NULL)
	{
		//A session that was not closed is aborted.
		SafeKill(mpcSession);
	}
	DetachTransactions();

	if (mbStarted)
	{
		//The open bracket is thrown away: whatever was not committed is lost, as in a crash.
		mcFileController.Abort();
		mcNamedIndexedData.Kill();
	}
	else
	{
		//The configs were never handed to mcNamedIndexedData so they must be released here, with what the index trees
		//would have taken from them.
		mcIndexConfig.ConfigureLife(&cIndexLife, &pcIndexConfig);
		if (pcIndexConfig != NULL)
		{
			KillTreeObjects(pcIndexConfig->GetIndexTreeDataOrderer(), pcIndexConfig->GetEvictionStrategy());
		}
		cIndexLife.Kill();
		mcNamedConfig.ConfigureLife(&cNamedLife, &pcNamedConfig);
		if (pcNamedConfig != NULL)
		{
			KillTreeObjects(pcNamedConfig->GetIndexTreeDataOrderer(), pcNamedConfig->GetEvictionStrategy());
		}
		cNamedLife.Kill();
	}
	mcFileController.Kill();
	mcLockFile.Kill();
	mcVersions.Kill();
	maiSnapshots.Kill();
	mcLocks.Kill();
	mcReservedNames.Kill();
	mapcWriters.Kill();
	mapcReaders.Kill();
	mcCommitThread.Kill();
	mcDirectCallEnded.Kill();
	mcSessionFinished.Kill();
	mcSessionMutex.Kill();
	mcWritten.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Open(void)
{
	CWriteTransaction*	pcSession;

	if (!mbStarted)
	{
		return gcLogger.Error2(__METHOD__, " Cannot open a Codabase that is not started.", NULL);
	}
	if (HasWriterOnThisThread())
	{
		return gcLogger.Error2(__METHOD__, " This thread already has a write transaction.  The session could wait for it for ever.", NULL);
	}

	//Only one session at a time.  It is an implicit write transaction with start number 0, the oldest.  A direct call
	//under way has looked for the session and found none, so the session isn't made under it.
	mcSessionMutex.Lock();
	if ((mpcSession != NULL) && (miSessionThread == CurrentThreadId()))
	{
		mcSessionMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " This thread already has the Codabase open.  Waiting for itself would never end.", NULL);
	}
	while ((mpcSession != NULL) || mbDirectCall)
	{
		miOpensWaiting++;
		mcSessionFinished.Wait(&mcSessionMutex);
		miOpensWaiting--;
	}
	if (IsFailed())
	{
		mcSessionMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " A commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
	}

	pcSession = NewMalloc<CWriteTransaction>();
	if ((pcSession == NULL) || !pcSession->Init(this, 0))
	{
		mcSessionMutex.Unlock();
		SafeKill(pcSession);
		return gcLogger.Error2(__METHOD__, " There is no memory for the session.", NULL);
	}
	mpcSession = pcSession;
	miSessionThread = CurrentThreadId();
	mcSessionMutex.Unlock();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Close(void)
{
	bool				bResult;
	CWriteTransaction*	pcSession;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession == NULL)
	{
		EndDirectCall();
		return gcLogger.Error2(__METHOD__, " Cannot close a Codabase that is not open.", NULL);
	}

	//The commit is a direct call as any other.  Open and BeginWriteTransaction read the session's fields under the
	//mutex, so they change under it; the Opens that wait are woken as the call ends.
	bResult = mpcSession->Commit();
	mcSessionMutex.Lock();
	pcSession = mpcSession;
	mpcSession = NULL;
	miSessionThread = 0;
	mcSessionMutex.Unlock();
	SafeKill(pcSession);
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWriteTransaction* CCodabase::BeginWriteTransaction(void)
{
	CWriteTransaction*	pcTransaction;
	int64				iStartNumber;
	bool				bSessionThread;
	bool				bResult;

	if (!mbStarted)
	{
		gcLogger.Error2(__METHOD__, " Cannot begin a write transaction on a Codabase that is not started.", NULL);
		return NULL;
	}

	mcSessionMutex.Lock();
	bSessionThread = (mpcSession != NULL) && (miSessionThread == CurrentThreadId());
	mcSessionMutex.Unlock();
	if (bSessionThread)
	{
		gcLogger.Error2(__METHOD__, " This thread has the Codabase open.  The session could wait for the transaction for ever.", NULL);
		return NULL;
	}

	//Write transactions do not wait for each other here.  They wait, or die, when they lock objects.
	mcMutex.Lock();
	if (mbFailed)
	{
		mcMutex.Unlock();
		gcLogger.Error2(__METHOD__, " A commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
		return NULL;
	}
	miLastStartNumber++;
	iStartNumber = miLastStartNumber;
	pcTransaction = NewMalloc<CWriteTransaction>();
	bResult = (pcTransaction != NULL) && pcTransaction->Init(this, iStartNumber) && mapcWriters.Add(pcTransaction);
	mcMutex.Unlock();
	if (!bResult)
	{
		SafeKill(pcTransaction);
		gcLogger.Error2(__METHOD__, " There is no memory for the transaction.", NULL);
		return NULL;
	}
	return pcTransaction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CReadTransaction* CCodabase::BeginReadTransaction(void)
{
	CReadTransaction*	pcTransaction;
	int64				iSnapshot;
	bool				bResult;

	if (!mbStarted)
	{
		gcLogger.Error2(__METHOD__, " Cannot begin a read transaction on a Codabase that is not started.", NULL);
		return NULL;
	}

	//Reading never waits for a writer, only for a commit that is being written.  The snapshot is the last published one.
	LockWritten();
	iSnapshot = miCommitNumber;
	pcTransaction = NewMalloc<CReadTransaction>();
	bResult = (pcTransaction != NULL) && maiSnapshots.Add(iSnapshot);
	if (bResult && !mapcReaders.Add(pcTransaction))
	{
		maiSnapshots.RemoveAt(maiSnapshots.NumElements() - 1);
		bResult = false;
	}
	if (bResult)
	{
		pcTransaction->Init(this, iSnapshot);
	}
	mcMutex.Unlock();
	if (!bResult)
	{
		SafeFree(pcTransaction);
		gcLogger.Error2(__METHOD__, " There is no memory for the transaction.", NULL);
		return NULL;
	}
	return pcTransaction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCodabase::NumVersions(void)
{
	lsize	uiNumVersions;

	mcMutex.Lock();
	uiNumVersions = mcVersions.NumVersions();
	mcMutex.Unlock();
	return uiNumVersions;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCodabase::NumUnread(void)
{
	uint32	uiNumUnread;

	mcMutex.Lock();
	uiNumUnread = mcNamedIndexedData.NumUnread();
	mcMutex.Unlock();
	return uiNumUnread;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::IsFailed(void)
{
	bool	bFailed;

	mcMutex.Lock();
	bFailed = mbFailed;
	mcMutex.Unlock();
	return bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the next commit stop after uiSteps of CDurableSet::End's steps, as
// a crash there would, for a test.  It fails, and the store is read only
// until it is started again.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::StopCommitAfter(size uiSteps)
{
	LockWritten();
	mcFileController.StopEndAfter(uiSteps);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps what StartCommit starts from being begun until this is called with false,
// for a test.  Waiting for it meanwhile (CommitSoFar, Close, another StartCommit)
// never ends.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::HoldStartedCommits(bool bHold)
{
	mcCommitThread.Hold(bHold);
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps a commit from writing the files, from when it would begin to, until this is
// called with false: a test reads the store meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::HoldWrites(bool bHold)
{
	mcMutex.Lock();
	mbWritesHeld = bHold;
	mcWritten.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a commit is writing the files, or is held just before it does, for a test.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::IsWriting(void)
{
	bool	bWriting;

	mcMutex.Lock();
	bWriting = mbWriting;
	mcMutex.Unlock();
	return bWriting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::CommitLocked(void)
{
	bool	bResult;

	//mcMutex must be locked.  The open bracket is committed and the next one begun.
	if (mbFailed)
	{
		return gcLogger.Error2(__METHOD__, " A commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
	}

	bResult = mcNamedIndexedData.Flush(false);
	bResult = bResult && EndBracketLocked();
	bResult = bResult && mcFileController.Begin();
	if (!bResult)
	{
		//The files may be part way through the commit and the caches may not match them.  Start recovers.
		mbFailed = true;
		return gcLogger.Error2(__METHOD__, " Commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
	}

	//Publish the commit only once it is durable.  Read transactions that start from now on see it.
	miCommitNumber++;
	RemoveOldVersions();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the bracket's changes to the files without the store mutex, so that other
// threads can read the store meanwhile: the caches have no more changes, and a file
// is read as its log has it (CDurableSet::StartEnd).  What would change the store
// waits (LockWritten).
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::EndBracketLocked(void)
{
#ifdef __LIBC65__
	//The HCP65's files can't be open to be read and to be written at once.
	return mcFileController.End();
#else
	bool	bResult;

	if (!mcFileController.StartEnd(true))
	{
		return false;
	}

	//noinspection HiddenArgumentMember: it is for the other threads, which LockWritten holds back, not for what is called here.
	mbWriting = true;
	while (mbWritesHeld)
	{
		mcWritten.Wait(&mcMutex);
	}
	mcMutex.Unlock();
	bResult = mcFileController.WriteFiles();
	mcMutex.Lock();
	mbWriting = false;
	mcWritten.WakeAll();

	if (bResult)
	{
		mcFileController.FinishEnd();
	}
	return bResult;
#endif // __LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
// Locks the store mutex once no commit is being written: for whatever changes the
// store, or mustn't see a commit that isn't durable yet.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::LockWritten(void)
{
	mcMutex.Lock();
	while (mbWriting)
	{
		mcWritten.Wait(&mcMutex);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLockManager* CCodabase::GetLockManager(void)
{
	return &mcLocks;
}



//////////////////////////////////////////////////////////////////////////
//
// Every direct call, and Close, begins with it and ends with EndDirectCall:
// the calls that look for the session and go through it run one at a
// time.  It waits while another thread's call is under way.  False, and no
// call begun, if that wait could never end: the call under way waits for
// a record's lock, through any number of transactions, of a write
// transaction that this thread began.
//
// The session mutex is held only to look at mbDirectCall and to change
// it, never through the call, which may wait for a record's lock.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::BeginDirectCall(void)
{
	int				iThread;
	CArrayLockOwner	asOwners;
	bool			bHasWriter;
	bool			bRefused;

	iThread = CurrentThreadId();
	bRefused = false;
	mcSessionMutex.Lock();

	//Only a thread with a write transaction can be what the call under way waits for.
	bHasWriter = mbDirectCall && HasWriterOnThisThread();
	while (mbDirectCall)
	{
		if (bHasWriter)
		{
			//Others' transactions come and go while this thread waits, so they are listed for each look.
			asOwners.Init();
			LockOwners(&asOwners);
			bRefused = mcLocks.WaitsForThread(0, iThread, &asOwners);
			asOwners.Kill();
			if (bRefused)
			{
				break;
			}
		}

		//LockWaiting wakes this wait when who waits for whom has gained something, to look again.
		miDirectCallsWaiting++;
		mcDirectCallEnded.Wait(&mcSessionMutex);
		miDirectCallsWaiting--;
	}
	if (!bRefused)
	{
		mbDirectCall = true;
		miDirectCallThread = iThread;
	}
	mcSessionMutex.Unlock();

	//The session is the call's from here on.
	if (!bRefused && (mpcSession != NULL))
	{
		mpcSession->SettleSealed();
	}
	return !bRefused;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::EndDirectCall(void)
{
	mcSessionMutex.Lock();
	mbDirectCall = false;
	miDirectCallThread = 0;
	if (miDirectCallsWaiting > 0)
	{
		mcDirectCallEnded.WakeOne();
	}
	if (miOpensWaiting > 0)
	{
		//An Open waits for the call as well as for the session, so it looks again now that the call has ended.
		mcSessionFinished.WakeAll();
	}
	mcSessionMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Logs why BeginDirectCall refused the call, as an error of szMethod.
// __METHOD__ is built in a buffer that is not thread safe, so it is only
// made for the error.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::RefusedDirectCall(const char* szMethod)
{
	return gcLogger.Error2(szMethod, " Another thread's direct call waits for a write transaction of this thread.  Waiting for that call would never end.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The write transactions and the threads that began them.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a walk of mapcWriters under the store mutex, as RemoveWriter's is; this lists the transactions and that takes one out.
void CCodabase::LockOwners(CArrayLockOwner* pasOwners)
{
	size				i;
	size				uiNumElements;
	CWriteTransaction*	pcWriter;
	SLockOwner			sOwner;

	mcMutex.Lock();
	uiNumElements = mapcWriters.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcWriter = *mapcWriters.Get(i);
		sOwner.iTransaction = pcWriter->GetStartNumber();
		sOwner.iThread = pcWriter->GetThread();
		pasOwners->Add(&sOwner);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// What mcLocks calls, with its mutex let go of, when a request that has
// to wait has joined a queue: who waits for whom has gained something,
// and a circle through a thread may have closed.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::LockWaiting(void* pvCodabase)
{
	((CCodabase*)pvCodabase)->LockWaiting();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::LockWaiting(void)
{
	CArrayLockOwner	asOwners;

	//The session mutex is always taken, so that this can't fall between a waiting call's look and its wait.
	mcSessionMutex.Lock();
	asOwners.Init();
	LockOwners(&asOwners);
	if (mbDirectCall)
	{
		//The call under way: if the session now waits, through any number of transactions, for a write transaction of
		//the thread that makes the call, only that thread could end the wait and it is the one waiting.  The session's
		//request is refused, which may be the request that has just joined its queue.
		mcLocks.RefuseIfWaitsForThread(0, miDirectCallThread, &asOwners);

		//The calls that wait for it look again.
		if (miDirectCallsWaiting > 0)
		{
			mcDirectCallEnded.WakeAll();
		}
	}

	//The same without a direct call: a write transaction's request that waits for another transaction of its own thread.
	mcLocks.RefuseOwnCircles(&asOwners);
	asOwners.Kill();
	mcSessionMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::NeedsSession(const char* szMethod)
{
	return gcLogger.Error2(szMethod, " Writing directly to a Codabase needs Open first.  Use a write transaction otherwise.", NULL);
}



//////////////////////////////////////////////////////////////////////////
//
// Whether there is a store to read: Start makes it.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::IsStarted(const char* szMethod)
{
	if (!mbStarted)
	{
		return gcLogger.Error2(szMethod, " Cannot read a Codabase that is not started.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the transactions still alive when the Codabase is killed.  Whoever began
// them still kills them.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::DetachTransactions(void)
{
	size	i;
	size	uiNumElements;

	uiNumElements = mapcWriters.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		(*mapcWriters.Get(i))->Detach();
	}
	uiNumElements = mapcReaders.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		(*mapcReaders.Get(i))->Detach();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iTransaction, asking for oi's lock on this thread, would wait for a
// younger write transaction of the same thread, which could then never let go of
// it.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::WouldWaitForThisThread(int64 iTransaction, OIndex oi, ELockMode eMode)
{
	size				i;
	size				uiNumElements;
	int					iThread;
	CWriteTransaction*	pcWriter;
	ELockMode			eHeld;
	bool				bWaits;

	iThread = CurrentThreadId();
	bWaits = false;
	mcMutex.Lock();
	uiNumElements = mapcWriters.NumElements();
	for (i = 0; (i < uiNumElements) && !bWaits; i++)
	{
		pcWriter = *mapcWriters.Get(i);
		if ((pcWriter->GetThread() == iThread) && (pcWriter->GetStartNumber() > iTransaction))
		{
			eHeld = mcLocks.GetMode(pcWriter->GetStartNumber(), oi);
			bWaits = (eHeld != LM_None) && !CLockManager::IsCompatible(eHeld, eMode);
		}
	}
	mcMutex.Unlock();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::HasWriterOnThisThread(void)
{
	size	i;
	int		iThread;
	bool	bFound;
	size	uiNumElements;

	iThread = CurrentThreadId();
	bFound = false;
	mcMutex.Lock();
	uiNumElements = mapcWriters.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		if ((*mapcWriters.Get(i))->GetThread() == iThread)
		{
			bFound = true;
			break;
		}
	}
	mcMutex.Unlock();
	return bFound;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::RemoveWriter(CWriteTransaction* pcTransaction)
{
	size	i;
	size	uiNumElements;

	mcMutex.Lock();
	uiNumElements = mapcWriters.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		if (*mapcWriters.Get(i) == pcTransaction)
		{
			mapcWriters.RemoveAt(i);
			break;
		}
	}
	mcMutex.Unlock();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::ReserveName(const char* szName, CWriteTransaction* pcTransaction)
{
	int64*	piOwner;
	int64	iTransaction;
	OIndex	oiStored;

	//The check of the committed names and the reservation are made together, so no other transaction can add the name
	//in between.  The first transaction to add a name owns it until it commits or aborts.  A name the transaction
	//removed itself can be added again.
	iTransaction = pcTransaction->GetStartNumber();
	mcMutex.Lock();
	oiStored = mcNamedIndexedData.GetIndex(szName);
	if ((oiStored != INVALID_O_INDEX) && !pcTransaction->RemovesStored(oiStored))
	{
		mcMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " Cannot Add Name [", szName, "].  It already exists.", NULL);
	}
	piOwner = mcReservedNames.Get(szName);
	if ((piOwner != NULL) && (*piOwner != iTransaction))
	{
		mcMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " Cannot Add Name [", szName, "].  Another transaction is adding it.", NULL);
	}
	if ((piOwner == NULL) && !mcReservedNames.Put(szName, &iTransaction))
	{
		mcMutex.Unlock();
		return gcLogger.Error2(__METHOD__, " Cannot Add Name [", szName, "].  There is no memory to reserve it.", NULL);
	}
	mcMutex.Unlock();
	return true;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::ReleaseNames(CArrayChars* paszNames, CArrayChars* paszKept, int64 iTransaction)
{
	size	i;
	int64*	piOwner;
	char*	szName;
	size	uiNumElements;

	mcMutex.Lock();
	uiNumElements = paszNames->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		szName = paszNames->GetText(i);
		if ((paszKept != NULL) && (paszKept->FindInSorted(szName) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		piOwner = mcReservedNames.Get(szName);
		if ((piOwner != NULL) && (*piOwner == iTransaction))
		{
			mcReservedNames.Remove(szName);
		}
	}
	mcMutex.Unlock();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredGet(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	bool	bResult;

	//The committed store, whether or not a session is open.
	mcMutex.Lock();
	bResult = mcNamedIndexedData.Get(oi, puiDataSize, pvData, uiMaxDataSize);
	mcMutex.Unlock();
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredGet(OIndex oi, void* pvData)
{
	bool	bResult;

	//The committed store, whether or not a session is open.
	mcMutex.Lock();
	bResult = mcNamedIndexedData.Get(oi, pvData);
	mcMutex.Unlock();
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredContains(OIndex oi)
{
	bool	bResult;

	//The committed store, whether or not a session is open.
	mcMutex.Lock();
	bResult = mcNamedIndexedData.Contains(oi);
	mcMutex.Unlock();
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredGetName(OIndex oi, CChars* pszName)
{
	bool	bResult;

	//The committed store, whether or not a session is open.
	mcMutex.Lock();
	bResult = mcNamedIndexedData.GetName(oi, pszName);
	mcMutex.Unlock();
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::StoredGetIndex(const char* szName)
{
	OIndex	bResult;

	//The committed store, whether or not a session is open.
	mcMutex.Lock();
	bResult = mcNamedIndexedData.GetIndex(szName);
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotGet(int64 iSnapshot, OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize, bool bAllData)
{
	bool	bResult;

	mcMutex.Lock();
	bResult = SnapshotGetLocked(iSnapshot, oi, puiDataSize, pvData, uiMaxDataSize, bAllData);
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotContains(int64 iSnapshot, OIndex oi)
{
	bool	bResult;

	mcMutex.Lock();
	bResult = SnapshotContainsLocked(iSnapshot, oi);
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotGetName(int64 iSnapshot, OIndex oi, CChars* pszName)
{
	CVersion*	pcVersion;
	bool		bResult;

	mcMutex.Lock();
	pcVersion = mcVersions.FindRecord(oi, iSnapshot);
	if (pcVersion == NULL)
	{
		bResult = mcNamedIndexedData.GetName(oi, pszName);
	}
	else if (pcVersion->bExists)
	{
		bResult = AppendName(pszName, pcVersion->GetName(), pcVersion->iNameLength);
	}
	else
	{
		bResult = false;
	}
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::SnapshotGetIndex(int64 iSnapshot, const char* szName)
{
	OIndex	oi;

	mcMutex.Lock();
	oi = SnapshotGetIndexLocked(iSnapshot, szName);
	mcMutex.Unlock();
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotIndices(int64 iSnapshot, CArrayOIndex* paoi)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	lsize					iDataSize;
	CArrayOIndex			aoiVersioned;
	lsize					i;
	lsize					uiNumElements;
	bool					bAll;
	uint32					uiNumUnread;

	//The indices that existed at the snapshot: those in the store that have not been added since, and those that have
	//been removed since.
	bAll = true;
	mcMutex.Lock();
	uiNumUnread = mcNamedIndexedData.NumUnread();
	oi = mcNamedIndexedData.StartIndexIteration(&sIter, NULL, &iDataSize, 0);
	while (oi != INVALID_O_INDEX)
	{
		if (SnapshotContainsLocked(iSnapshot, oi))
		{
			bAll = paoi->Add(oi) && bAll;
		}
		oi = mcNamedIndexedData.IndexIterate(&sIter, NULL, &iDataSize, 0);
	}

	bAll = bAll && sIter.HasGivenAll();
	sIter.Kill();

	aoiVersioned.Init();
	bAll = mcVersions.GetIndices(&aoiVersioned) && bAll;
	uiNumElements = aoiVersioned.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		oi = aoiVersioned.GetValue(i);
		if (!mcNamedIndexedData.Contains(oi) && SnapshotContainsLocked(iSnapshot, oi))
		{
			bAll = paoi->Add(oi) && bAll;
		}
	}
	aoiVersioned.Kill();
	//One whose node couldn't be read was taken for one that isn't there.
	bAll = bAll && (mcNamedIndexedData.NumUnread() == uiNumUnread);
	mcMutex.Unlock();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotNames(int64 iSnapshot, CArrayChars* paszNames)
{
	CArrayChars	aszNames;
	size		i;
	char*		szName;
	size		uiNumElements;
	bool		bAll;
	uint32		uiNumUnread;

	//The stored names and the names changed since the snapshot, if the name existed at the snapshot.
	aszNames.Init();
	bAll = StoredNames(&aszNames);
	mcMutex.Lock();
	uiNumUnread = mcNamedIndexedData.NumUnread();
	bAll = mcVersions.GetNames(&aszNames) && bAll;
	uiNumElements = aszNames.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		szName = aszNames.GetText(i);
		if (SnapshotGetIndexLocked(iSnapshot, szName) != INVALID_O_INDEX)
		{
			bAll = (paszNames->Add(szName) != NULL) && bAll;
		}
	}
	//One whose node couldn't be read was taken for one that isn't there.
	bAll = bAll && (mcNamedIndexedData.NumUnread() == uiNumUnread);
	mcMutex.Unlock();
	aszNames.Kill();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotGetLocked(int64 iSnapshot, OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize, bool bAllData)
{
	CVersion*	pcVersion;
	lsize		uiCopySize;

	//mcMutex must be locked.  A version means the object changed after the snapshot.  Without one the store still has
	//it as it was.
	pcVersion = mcVersions.FindRecord(oi, iSnapshot);
	if (pcVersion == NULL)
	{
		if (bAllData)
		{
			return mcNamedIndexedData.Get(oi, pvData);
		}
		return mcNamedIndexedData.Get(oi, puiDataSize, pvData, uiMaxDataSize);
	}

	if (!pcVersion->bExists)
	{
		return false;
	}
	SafeAssign(puiDataSize, pcVersion->uiDataSize);
	if (pvData)
	{
		uiCopySize = bAllData ? pcVersion->uiDataSize : MinDataSize(pcVersion->uiDataSize, uiMaxDataSize);
		memcpy(pvData, pcVersion->GetData(), uiCopySize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::SnapshotContainsLocked(int64 iSnapshot, OIndex oi)
{
	CVersion*	pcVersion;

	//mcMutex must be locked.
	pcVersion = mcVersions.FindRecord(oi, iSnapshot);
	if (pcVersion == NULL)
	{
		return mcNamedIndexedData.Contains(oi);
	}
	return pcVersion->bExists;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::SnapshotGetIndexLocked(int64 iSnapshot, const char* szName)
{
	OIndex	oi;

	//mcMutex must be locked.
	if (StrEmpty(szName))
	{
		return INVALID_O_INDEX;
	}
	if (mcVersions.FindName(szName, iSnapshot, &oi))
	{
		return oi;
	}
	return mcNamedIndexedData.GetIndex(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ELockResult CCodabase::LockObject(int64 iTransaction, OIndex oi, ELockMode eMode)
{
	return mcLocks.Lock(iTransaction, oi, eMode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::ReleaseLocks(int64 iTransaction, CArrayOIndex* paoiLocked)
{
	mcLocks.Release(iTransaction, paoiLocked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::ReleaseLock(int64 iTransaction, OIndex oi)
{
	mcLocks.Release(iTransaction, oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::CommitWriteSet(CMapBlock* pcRecords)
{
	bool	bResult;

	LockWritten();
	if (mbFailed)
	{
		bResult = gcLogger.Error2(__METHOD__, " A commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
	}
	else
	{
		//Removals go first so a name removed from one object can be given to another.
		bResult = ApplyLocked(pcRecords, true) && ApplyLocked(pcRecords, false);
		if (bResult)
		{
			bResult = CommitLocked();
		}
		else
		{
			//Some of the changes may already be in the caches, so nothing more may be written.
			mbFailed = true;
			gcLogger.Error2(__METHOD__, " Could not apply the transaction.  The Codabase is read only until it is initialised and started again.", NULL);
		}
	}
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::ApplyLocked(CMapBlock* pcRecords, bool bRemovals)
{
	SMapIterator		sIter;
	void*				pvKey;
	void*				pvData;
	size				iKeySize;
	size				iDataSize;
	bool				bExists;
	OIndex				oi;
	CWriteRecord*		pcRecord;
	bool				bResult;
	bool				bSaveVersions;
	int64				iValidUntil;
	uint32				uiNumUnread;

	//mcMutex must be locked.  Open read transactions need the versions before this commit.  None can begin while the
	//mutex is held, so without any open the versions are not kept.
	bSaveVersions = maiSnapshots.NumElements() > 0;
	iValidUntil = miCommitNumber + 1;
	uiNumUnread = mcNamedIndexedData.NumUnread();
	bExists = pcRecords->StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		oi = *((OIndex*)pvKey);
		pcRecord = (CWriteRecord*)pvData;
		bResult = true;
		if (bRemovals)
		{
			if ((pcRecord->bRemoved || pcRecord->bReplacesStored) && mcNamedIndexedData.Contains(oi))
			{
				if (bSaveVersions)
				{
					bResult = mcVersions.SaveRecord(iValidUntil, oi, &mcNamedIndexedData);
				}
				bResult = bResult && mcNamedIndexedData.Remove(oi);
			}
		}
		else if (!pcRecord->bRemoved)
		{
			if (bSaveVersions)
			{
				bResult = mcVersions.SaveRecord(iValidUntil, oi, &mcNamedIndexedData);
				if (pcRecord->iNameLength > 0)
				{
					bResult = bResult && mcVersions.SaveName(iValidUntil, pcRecord->GetName(), &mcNamedIndexedData);
				}
			}
			if (!bResult)
			{
				//The record isn't changed: the open read transactions couldn't be given it as it was.
			}
			else if (mcNamedIndexedData.Contains(oi))
			{
				bResult = mcNamedIndexedData.Set(oi, pcRecord->GetData(), pcRecord->uiDataSize);
			}
			else if (pcRecord->iNameLength > 0)
			{
				bResult = mcNamedIndexedData.Add(oi, pcRecord->GetName(), pcRecord->GetData(), pcRecord->uiDataSize);
			}
			else
			{
				bResult = mcNamedIndexedData.Add(oi, pcRecord->GetData(), pcRecord->uiDataSize);
			}
		}

		if (mcNamedIndexedData.NumUnread() != uiNumUnread)
		{
			//A record or a name that is there was taken for one that isn't.
			bResult = gcLogger.Error2(__METHOD__, " Could not read the indices for Index [", IndexToString(oi), "].", NULL);
		}
		if (!bResult)
		{
			return gcLogger.Error2(__METHOD__, " Could not apply the change to Index [", IndexToString(oi), "].", NULL);
		}
		bExists = pcRecords->Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::RemoveOldVersions(void)
{
	size	i;
	int64	iOldest;
	int64	iSnapshot;
	size	uiNumElements;

	//mcMutex must be locked.  Versions that no open read transaction can see are thrown away.
	iOldest = miCommitNumber;
	uiNumElements = maiSnapshots.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		iSnapshot = maiSnapshots.GetValue(i);
		if (iSnapshot < iOldest)
		{
			iOldest = iSnapshot;
		}
	}
	mcVersions.RemoveUpTo(iOldest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::EndRead(CReadTransaction* pcTransaction)
{
	size	iIndex;

	mcMutex.Lock();
	iIndex = mapcReaders.Find(pcTransaction);
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcReaders.RemoveAt(iIndex);
	}
	iIndex = maiSnapshots.Find(pcTransaction->GetSnapshot());
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		maiSnapshots.RemoveAt(iIndex);
	}
	RemoveOldVersions();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// False if some couldn't be read, with those that could in paoi.  The walk
// passes over a node of the index it can't read, and ends at a record.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredIndices(CArrayOIndex* paoi)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	lsize					iDataSize;
	bool					bAll;

	bAll = true;
	mcMutex.Lock();
	oi = mcNamedIndexedData.StartIndexIteration(&sIter, NULL, &iDataSize, 0);
	while (oi != INVALID_O_INDEX)
	{
		bAll = paoi->Add(oi) && bAll;
		oi = mcNamedIndexedData.IndexIterate(&sIter, NULL, &iDataSize, 0);
	}
	mcMutex.Unlock();

	bAll = bAll && sIter.HasGivenAll();
	sIter.Kill();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// As StoredIndices.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StoredNames(CArrayChars* paszNames)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	char					szKey[MAX_KEY_SIZE + 1];
	bool					bExists;
	bool					bAll;

	bAll = true;
	mcMutex.Lock();
	memset(szKey, 0, MAX_KEY_SIZE + 1);
	bExists = mcNamedIndexedData.StartNameIteration(&sIter, szKey, &oi);
	while (bExists)
	{
		bAll = (paszNames->Add(szKey) != NULL) && bAll;
		memset(szKey, 0, MAX_KEY_SIZE + 1);
		bExists = mcNamedIndexedData.NameIterate(&sIter, szKey, &oi);
	}
	mcMutex.Unlock();

	bAll = bAll && sIter.HasGivenAll();
	sIter.Kill();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::ValidateConfigInitialised(void)
{
	bool	bResult;

	LockWritten();
	bResult = mbStarted && mcNamedIndexedData.ValidateConfigInitialised();
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Asked after Kill, so there is no mutex to lock (and no other thread to lock it against).
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::ValidateConfigKilled(void)
{
	return mcNamedIndexedData.ValidateConfigKilled();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::ValidateIdentifiers(void)
{
	bool	bResult;

	LockWritten();
	bResult = mbStarted && mcNamedIndexedData.ValidateIdentifiers();
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Add(OIndex oi, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Add(oi, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Add(oi, szName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Add(oi, pszName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(OIndex oi, void* pvData)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(oi, pvData);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(OIndex oi, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(oi, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(const char* szName, void* pvData)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(szName, pvData);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(const char* szName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(szName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(CChars* pszName, void* pvData)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(pszName, pvData);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Set(CChars* pszName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Set(pszName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Put(oi, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Put(oi, szName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Put(oi, pszName, pvData, uiDataSize);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(OIndex oi, void* pvData)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(oi, pvData);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(oi, pvData);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(oi, puiDataSize, pvData, uiMaxDataSize);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(oi, puiDataSize, pvData, uiMaxDataSize);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(const char* szName, void* pvData)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(szName, pvData);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(szName, pvData);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(szName, puiDataSize, pvData, uiMaxDataSize);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(szName, puiDataSize, pvData, uiMaxDataSize);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(CChars* pszName, void* pvData)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(pszName, pvData);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(pszName, pvData);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Get(pszName, puiDataSize, pvData, uiMaxDataSize);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Get(pszName, puiDataSize, pvData, uiMaxDataSize);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::GetName(OIndex oi, CChars* pszName)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->GetName(oi, pszName);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.GetName(oi, pszName);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->GetName(oi, szName, puiNameLength, uiMaxNameLength);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.GetName(oi, szName, puiNameLength, uiMaxNameLength);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::GetIndex(const char* szName)
{
	OIndex	oiResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return INVALID_O_INDEX;
	}
	if (mpcSession != NULL)
	{
		oiResult = mpcSession->GetIndex(szName);
	}
	else if (!IsStarted(__METHOD__))
	{
		oiResult = INVALID_O_INDEX;
	}
	else
	{
		LockWritten();
		oiResult = mcNamedIndexedData.GetIndex(szName);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return oiResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::GetIndex(CChars* pszName)
{
	OIndex	oiResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return INVALID_O_INDEX;
	}
	if (mpcSession != NULL)
	{
		oiResult = mpcSession->GetIndex(pszName);
	}
	else if (!IsStarted(__METHOD__))
	{
		oiResult = INVALID_O_INDEX;
	}
	else
	{
		LockWritten();
		oiResult = mcNamedIndexedData.GetIndex(pszName);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return oiResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Contains(OIndex oi)
{
	return ContainsInside(oi, true);
}


//////////////////////////////////////////////////////////////////////////
//
// As Contains, but a session takes no lock on the record, so asking about
// many costs it nothing to remember and nothing to give up.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::HasRecord(OIndex oi)
{
	return ContainsInside(oi, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: every direct call begins, asks the session or else the store, and ends.
bool CCodabase::ContainsInside(OIndex oi, bool bLock)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall("CCodabase::Contains");
	}
	if (mpcSession != NULL)
	{
		bResult = bLock ? mpcSession->Contains(oi) : mpcSession->HasRecord(oi);
	}
	else if (!IsStarted("CCodabase::Contains"))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Contains(oi);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Contains(const char* szName)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Contains(szName);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Contains(szName);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Contains(CChars* pszName)
{
	bool	bResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Contains(pszName);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.Contains(pszName);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Remove(OIndex oi)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Remove(oi);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Remove(const char* szName)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Remove(szName);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Remove(CChars* pszName)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->Remove(pszName);
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Flush(void)
{
	bool	bResult;

	if (!IsStarted(__METHOD__))
	{
		return false;
	}
	LockWritten();
	bResult = mcNamedIndexedData.Flush(false);
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::Flush(bool bClearCache)
{
	bool	bResult;

	if (!IsStarted(__METHOD__))
	{
		return false;
	}
	LockWritten();
	bResult = mcNamedIndexedData.Flush(bClearCache);
	mcMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the direct session has written so far committed, durably, and
// the session going on: Close then Open, without another thread's
// session between.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::CommitSoFar(void)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->CommitSoFar();
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As CommitSoFar, but the commit thread writes it while the session goes on.
// CommitProgress says when it is done.  One started before is waited for, and if
// that failed this is false.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StartCommit(void)
{
	bool	bResult;

	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->StartCommit();
	}
	else
	{
		bResult = NeedsSession(__METHOD__);
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECommitProgress CCodabase::CommitProgress(void)
{
	ECommitProgress	eProgress;

	eProgress = CP_None;
	if (BeginDirectCall())
	{
		if (mpcSession != NULL)
		{
			eProgress = mpcSession->CommitProgress();
		}
		EndDirectCall();
	}
	return eProgress;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCodabase::UncommittedBytes(void)
{
	lsize	uiBytes;

	uiBytes = 0;
	if (BeginDirectCall())
	{
		if (mpcSession != NULL)
		{
			uiBytes = mpcSession->UncommittedBytes();
		}
		EndDirectCall();
	}
	return uiBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// The session's: with none open there is nothing to commit.
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::SetWorldState(EWorldState eWorldState)
{
	if (BeginDirectCall())
	{
		if (mpcSession != NULL)
		{
			mpcSession->SetWorldState(eWorldState);
		}
		EndDirectCall();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumIndices(void)
{
	int64			iResult;
	SWriteCounts	sCounts;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumIndices() : 0;

	//A session counts its own changes.
	if (mpcSession != NULL)
	{
		mpcSession->CountChangesLocked(&sCounts, 0);
		iResult += sCounts.iIndices;
	}
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects the open session adds, which are counted as cached though they
// are in the session until Close.  0 with no session.
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumSessionNewIndicesLocked(void)
{
	SWriteCounts	sCounts;

	if (mpcSession == NULL)
	{
		return 0;
	}
	mpcSession->CountChangesLocked(&sCounts, 0);
	return sCounts.iNewIndices;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumIndicesCached(void)
{
	int64	iResult;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumIndicesCached() : 0;
	iResult += NumSessionNewIndicesLocked();
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumDataCached(void)
{
	int64	iResult;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumDataCached() : 0;
	iResult += NumSessionNewIndicesLocked();
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumDataCached(lsize iSize)
{
	int64			iResult;
	SWriteCounts	sCounts;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumDataCached(iSize) : 0;

	//A session's new objects are counted as cached, though they are in the session until Close.
	if (mpcSession != NULL)
	{
		mpcSession->CountChangesLocked(&sCounts, iSize);
		iResult += sCounts.iNewIndicesOfSize;
	}
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumNames(void)
{
	int64			iResult;
	SWriteCounts	sCounts;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumNames() : 0;

	//A session counts its own changes.
	if (mpcSession != NULL)
	{
		mpcSession->CountChangesLocked(&sCounts, 0);
		iResult += sCounts.iNames;
	}
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCodabase::NumNamesCached(void)
{
	int64			iResult;
	SWriteCounts	sCounts;

	if (!BeginDirectCall())
	{
		RefusedDirectCall(__METHOD__);
		return 0;
	}
	LockWritten();
	iResult = mbStarted ? mcNamedIndexedData.NumNamesCached() : 0;

	//A session's new objects are counted as cached, though they are in the session until Close.
	if (mpcSession != NULL)
	{
		mpcSession->CountChangesLocked(&sCounts, 0);
		iResult += sCounts.iNewNames;
	}
	mcMutex.Unlock();
	EndDirectCall();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::Dump(void)
{
	LockWritten();
	if (mbStarted)
	{
		mcNamedIndexedData.Dump();
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oiResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		SetIterationRefused(true);
		RefusedDirectCall(__METHOD__);
		return INVALID_O_INDEX;
	}
	SetIterationRefused(false);
	if (mpcSession != NULL)
	{
		oiResult = mpcSession->StartIndexIteration(psIterator, pvData, piDataSize, iMaxDataSize);
	}
	else if (!IsStarted(__METHOD__))
	{
		oiResult = INVALID_O_INDEX;
	}
	else
	{
		LockWritten();
		oiResult = mcNamedIndexedData.StartIndexIteration(psIterator, pvData, piDataSize, iMaxDataSize);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return oiResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CCodabase::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oiResult;

	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		SetIterationRefused(true);
		RefusedDirectCall(__METHOD__);
		return INVALID_O_INDEX;
	}
	if (mpcSession != NULL)
	{
		oiResult = mpcSession->IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
	}
	else if (!IsStarted(__METHOD__))
	{
		oiResult = INVALID_O_INDEX;
	}
	else
	{
		LockWritten();
		oiResult = mcNamedIndexedData.IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return oiResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A walk of the committed store that ends at a record it can't read isn't
// told of here.
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::HasIterationFailed(void)
{
	bool	bResult;

	mcSessionMutex.Lock();
	bResult = mbIterationRefused || ((mpcSession != NULL) && mpcSession->HasIterationFailed());
	mcSessionMutex.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodabase::SetIterationRefused(bool bRefused)
{
	mcSessionMutex.Lock();
	mbIterationRefused = bRefused;
	mcSessionMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The committed store's next index, whether a session is open or not: what a
// session has changed isn't seen.  False in bPassedOver at the end says all
// were given.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: every direct call is begun, locked and ended so, and this one never asks the session.
OIndex CCodabase::NextStoredIndex(SIndexTreeFileIterator* psIterator)
{
	OIndex	oi;

	if (!BeginDirectCall())
	{
		psIterator->bPassedOver = true;
		RefusedDirectCall(__METHOD__);
		return INVALID_O_INDEX;
	}
	if (!IsStarted(__METHOD__))
	{
		psIterator->bPassedOver = true;
		oi = INVALID_O_INDEX;
	}
	else
	{
		LockWritten();
		oi = mcNamedIndexedData.NextIndex(psIterator);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	bool	bResult;

	SafeAssign(poi, INVALID_O_INDEX);
	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->StartNameIteration(psIterator, szKey, poi);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.StartNameIteration(psIterator, szKey, poi);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCodabase::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	bool	bResult;

	SafeAssign(poi, INVALID_O_INDEX);
	//A session sees its own changes.  Without one the committed store is read.
	if (!BeginDirectCall())
	{
		return RefusedDirectCall(__METHOD__);
	}
	if (mpcSession != NULL)
	{
		bResult = mpcSession->NameIterate(psIterator, szKey, poi);
	}
	else if (!IsStarted(__METHOD__))
	{
		bResult = false;
	}
	else
	{
		LockWritten();
		bResult = mcNamedIndexedData.NameIterate(psIterator, szKey, poi);
		mcMutex.Unlock();
	}
	EndDirectCall();
	return bResult;
}

