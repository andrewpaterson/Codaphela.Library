#include "Logger.h"
#include "StringHelper.h"
#include "PointerRemapper.h"
#include "MapHelper.h"
#include "IndexedGeneral.h"
#include "NativeThread.h"
#include "NamedIndexedHeader.h"
#include "Codabase.h"
#include "WriteTransaction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CWriteSet* NewWriteSet(void)
{
	CWriteSet*	pcSet;

	pcSet = NewMalloc<CWriteSet>();
	if (pcSet != NULL)
	{
		pcSet->Init();
	}
	return pcSet;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Init(CCodabase* pcCodabase, int64 iStartNumber)
{
	mpcCodabase = pcCodabase;
	miStartNumber = iStartNumber;
	miThread = CurrentThreadId();
	mpcSet = NewWriteSet();
	mpcSealed = NULL;
	mbActive = (mpcSet != NULL);
	mbDied = false;
	mbCommitFailed = false;
	meWorldState = WS_Whole;
	mbWholeWaiting = false;
	mcIteration.Init();
	mbIterationFailed = false;
	mbStoreUnread = false;
	return mbActive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Kill(void)
{
	//Killing a transaction that has not committed aborts it.  A sealed set's commit has been asked for and is waited for.
	WaitForSealed();
	Abort();
	if (mpcCodabase != NULL)
	{
		mpcCodabase->RemoveWriter(this);
	}
	mcIteration.Kill();
	SafeKill(mpcSet);
	mpcCodabase = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Aborts the transaction as its Codabase is being killed.  Its owner still kills
// it.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Detach(void)
{
	Abort();
	mbDied = false;
	mpcCodabase = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Commit(void)
{
	return CommitRecords(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Its changes so far committed in one durable commit, as Commit commits
// them, and its names and locks released.  It goes on, empty, with its
// start number: what it does from here is the next commit's.  False, and
// finished, if the commit fails.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::CommitSoFar(void)
{
	return CommitRecords(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CWriteTransaction::UncommittedBytes(void)
{
	return mbActive ? mpcSet->NumBytes() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A discarded world stays so until the transaction ends: what is saved after
// the discard doesn't make up for what was thrown away.  A world that is
// whole when the rest is discarded has nothing missing.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::SetWorldState(EWorldState eWorldState)
{
	if (meWorldState == WS_Discarded)
	{
		return;
	}
	if ((eWorldState == WS_Discarded) && (meWorldState == WS_Whole))
	{
		return;
	}
	if (eWorldState == WS_Whole)
	{
		mbWholeWaiting = false;
	}
	else if ((eWorldState == WS_Partial) && (meWorldState == WS_Whole))
	{
		mbWholeWaiting = (mpcSet->NumRecords() > 0);
	}
	meWorldState = eWorldState;
}


//////////////////////////////////////////////////////////////////////////
//
// Its changes committed in one durable commit, then its names and locks
// released, only once the commit is durable.  With bGoOn and the commit
// made, it goes on, empty; otherwise it is finished.  A sealed set's commit
// is waited for first.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::CommitRecords(bool bGoOn)
{
	bool	bResult;

	if (!CheckActive() || !WaitForSealed())
	{
		return false;
	}
	if (meWorldState != WS_Whole)
	{
		return bGoOn ? RefusePartOfWorld() : DropPartOfWorld();
	}

	//With no changes the store is what it was: there is nothing to write to the disk.
	bResult = ((mpcSet->NumRecords() == 0) && !mpcCodabase->IsFailed()) || mpcCodabase->CommitWriteSet(mpcSet->GetRecords());
	ReleaseResources();
	if (bGoOn && bResult)
	{
		mpcSet->ClearRecords();
	}
	else
	{
		mbCommitFailed = !bResult;
		Finish();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Changes that aren't a whole world aren't committed.  A transaction that goes
// on keeps them, for the flush that completes them.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::RefusePartOfWorld(void)
{
	if (meWorldState == WS_Discarded)
	{
		return gcLogger.Error2(__METHOD__, " Cannot commit the objects' changes: the rest of them were discarded.  Close the connection.", NULL);
	}
	return gcLogger.Error2(__METHOD__, " Cannot commit part of the objects' changes.  Flush the objects first (CObjects::CommitSoFar does both).", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Finishes a transaction whose changes aren't a whole world, which drops them:
// an error unless the user discarded the rest.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::DropPartOfWorld(void)
{
	bool	bResult;

	bResult = (meWorldState == WS_Discarded) && !mbWholeWaiting;
	ReleaseResources();
	Finish();
	if (!bResult && (meWorldState == WS_Discarded))
	{
		gcLogger.Error2(__METHOD__, " Dropped the objects flushed since the last commit with the changes discarded after them.  Commit what is to be kept (CObjects::CommitSoFar) before changing more.", NULL);
	}
	else if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Dropped part of the objects' changes rather than commit it without the rest.  The objects weren't flushed, nor discarded.", NULL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As CommitSoFar, but it doesn't wait for the disk: its changes are sealed, the
// Codabase's commit thread commits them, and the transaction goes on with an
// empty set.  Only the direct session's: any other transaction's commit is done
// when this returns.  It waits for the one before, and is false if that failed.
//
// What it does from here is seen over the sealed set, and that over the store.
// The sealed set's locks and names are kept until its commit is durable, then
// those the new set hasn't taken are let go of.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::StartCommit(void)
{
	CWriteSet*	pcSet;

	if (!CheckActive() || !WaitForSealed())
	{
		return false;
	}
	if ((miStartNumber != 0) || (meWorldState != WS_Whole) || (mpcSet->NumRecords() == 0) || !mpcCodabase->mcCommitThread.Start())
	{
		return CommitSoFar();
	}

	pcSet = NewWriteSet();
	if (pcSet == NULL)
	{
		return CommitSoFar();
	}
	mpcSealed = mpcSet;
	mpcSet = pcSet;
	mpcCodabase->mcCommitThread.Commit(this, mpcSealed->GetRecords());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What StartCommit started: whether it is still being written, or failed.
//
//////////////////////////////////////////////////////////////////////////
ECommitProgress CWriteTransaction::CommitProgress(void)
{
	if (mbCommitFailed)
	{
		return CP_Failed;
	}
	return (mpcSealed != NULL) ? CP_UnderWay : CP_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Lets go of the sealed set once its commit has ended.  If that failed, this
// is finished.  Every direct call begins with it, and inside one only a wait for
// the commit does it, so what a call reads from the sealed set stays.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::SettleSealed(void)
{
	ESealedCommit	eSealed;

	if (mpcSealed == NULL)
	{
		return;
	}
	eSealed = mpcCodabase->mcCommitThread.Take();
	if ((eSealed == SC_Asked) || (eSealed == SC_Committing))
	{
		return;
	}

	if (eSealed == SC_Failed)
	{
		ReleaseSet(mpcSealed, mpcSet);
	}
	SafeKill(mpcSealed);
	if (eSealed == SC_Failed)
	{
		mbCommitFailed = true;
		Abort();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits until the sealed set's commit, if there is one, has ended.  False if it
// failed, when this is finished.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::WaitForSealed(void)
{
	if (mpcSealed != NULL)
	{
		mpcCodabase->mcCommitThread.Wait();
		SettleSealed();
	}
	return !mbCommitFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Lets go of what the sealed set locked and reserved and the new set hasn't: its
// commit is durable.  The commit thread calls it with its mutex locked, which the
// session locks to take either.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::ReleaseSealed(void)
{
	ReleaseSet(mpcSealed, mpcSet);
}


//////////////////////////////////////////////////////////////////////////
//
// The sealed set while it still has its locks and names, else NULL.  Without them
// the store has its changes, and another transaction's over them maybe.  What
// the store is asked for as well is asked for after this: it can be committed
// between the two, never the other way.
//
//////////////////////////////////////////////////////////////////////////
CWriteSet* CWriteTransaction::GetSealed(void)
{
	return ((mpcSealed != NULL) && mpcCodabase->mcCommitThread.HoldsResources()) ? mpcSealed : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Abort(void)
{
	if (mbActive)
	{
		ReleaseResources();
		Finish();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::IsActive(void) const
{
	return mbActive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::HasDied(void) const
{
	return mbDied;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Restart(void)
{
	if (!mbDied)
	{
		return gcLogger.Error2(__METHOD__, " Only a write transaction that died can be restarted.", NULL);
	}

	//The start number is kept, so the transaction is older than every one begun since it first started.
	mbDied = false;
	mbActive = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CWriteTransaction::GetStartNumber(void) const
{
	return miStartNumber;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CWriteTransaction::GetThread(void) const
{
	return miThread;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Lock(OIndex oi, ELockMode eMode)
{
	if (!CheckActive())
	{
		return false;
	}
	return LockOrDie(oi, eMode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Add(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Add(oi, (const char*)NULL, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	if (!CheckActive())
	{
		return false;
	}
	if (!IsValidIndex(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Add Index [", IndexToString(oi), "].", NULL);
	}
	if ((pvData == NULL) || (uiDataSize == 0))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Add Index [", IndexToString(oi), "] with empty data.", NULL);
	}
	if (!LockOrDie(oi, LM_Exclusive))
	{
		return false;
	}
	return AddLocked(oi, szName, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Add(oi, pszName ? pszName->Text() : NULL, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(OIndex oi, void* pvData)
{
	return Set(oi, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (!CheckActive())
	{
		return false;
	}
	if (!LockOrDie(oi, LM_Exclusive))
	{
		return false;
	}
	return SetLocked(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(const char* szName, void* pvData)
{
	return Set(szName, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(const char* szName, void* pvData, lsize uiDataSize)
{
	OIndex	oi;

	if (!CheckActive())
	{
		return false;
	}
	if (!FindAndLock(szName, LM_Exclusive, &oi))
	{
		if (oi != INVALID_O_INDEX)
		{
			//It exists: the transaction died, or LockOrDie has logged why it wasn't given the lock.
			return false;
		}
		return gcLogger.Error2(__METHOD__, " Cannot Set Name [", StringToString(szName), "].  It does not exist.", NULL);
	}
	return SetLocked(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(CChars* pszName, void* pvData)
{
	return Set(pszName ? pszName->Text() : NULL, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Set(CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Set(pszName ? pszName->Text() : NULL, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::LockForPut(OIndex oi)
{
	if (!CheckActive())
	{
		return false;
	}
	if (!IsValidIndex(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "].", NULL);
	}
	return LockOrDie(oi, LM_Exclusive);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (!LockForPut(oi))
	{
		return false;
	}

	if (Exists(oi))
	{
		return SetLocked(oi, pvData, uiDataSize);
	}
	else
	{
		if ((pvData == NULL) || (uiDataSize == 0))
		{
			return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "] with empty data.", NULL);
		}
		return AddLocked(oi, NULL, pvData, uiDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	OIndex	oiExisting;
	bool	bExists;

	if (!LockForPut(oi))
	{
		return false;
	}

	//The same rules as CNamedIndexedData::Put.
	oiExisting = FindName(szName);
	bExists = Exists(oi);
	if (bExists && (oiExisting != INVALID_O_INDEX))
	{
		if (oiExisting != oi)
		{
			return gcLogger.Error2(__METHOD__, " Put Index [", IndexToString(oi), "] not equal to existing index [", IndexToString(oiExisting), "] for name [", szName, "].", NULL);
		}
		return SetLocked(oi, pvData, uiDataSize);
	}
	else if (!bExists && (oiExisting == INVALID_O_INDEX))
	{
		if ((pvData == NULL) || (uiDataSize == 0))
		{
			return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "] with empty data.", NULL);
		}
		return AddLocked(oi, szName, pvData, uiDataSize);
	}
	else if (oiExisting != INVALID_O_INDEX)
	{
		return gcLogger.Error2(__METHOD__, " Index [", IndexToString(oi), "] does not have an existing name [", szName, "].", NULL);
	}
	else if (StrEmpty(szName))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put existing Index [", IndexToString(oi), "] with an empty name.", NULL);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Name [", szName, "] does not have an existing index.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Put(oi, pszName ? pszName->Text() : NULL, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(OIndex oi, void* pvData)
{
	CWriteRecord*	pcRecord;

	if (!CheckActive() || !LockOrDie(oi, LM_Shared))
	{
		return false;
	}

	pcRecord = FindRecord(oi);
	if (pcRecord == NULL)
	{
		return mpcCodabase->StoredGet(oi, pvData);
	}
	if (pcRecord->bRemoved)
	{
		return false;
	}
	memcpy(pvData, pcRecord->GetData(), pcRecord->uiDataSize);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	CWriteRecord*	pcRecord;

	if (!CheckActive() || !LockOrDie(oi, LM_Shared))
	{
		return false;
	}

	pcRecord = FindRecord(oi);
	if (pcRecord == NULL)
	{
		return mpcCodabase->StoredGet(oi, puiDataSize, pvData, uiMaxDataSize);
	}
	if (pcRecord->bRemoved)
	{
		return false;
	}
	SafeAssign(puiDataSize, pcRecord->uiDataSize);
	if (pvData)
	{
		memcpy(pvData, pcRecord->GetData(), MinDataSize(pcRecord->uiDataSize, uiMaxDataSize));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(const char* szName, void* pvData)
{
	OIndex	oi;

	if (!CheckActive() || !FindAndLock(szName, LM_Shared, &oi))
	{
		return false;
	}
	return Get(oi, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	OIndex	oi;

	if (!CheckActive() || !FindAndLock(szName, LM_Shared, &oi))
	{
		return false;
	}
	return Get(oi, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(CChars* pszName, void* pvData)
{
	return Get(pszName ? pszName->Text() : NULL, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return Get(pszName ? pszName->Text() : NULL, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::GetName(OIndex oi, CChars* pszName)
{
	if (!CheckActive() || !LockOrDie(oi, LM_Shared))
	{
		return false;
	}
	if (!Exists(oi))
	{
		return false;
	}
	return GetCurrentName(oi, pszName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	CChars	sz;
	bool	bResult;

	sz.Init();
	bResult = CopyTransactionName(&sz, GetName(oi, &sz), szName, puiNameLength, uiMaxNameLength);
	sz.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::GetIndex(const char* szName)
{
	if (!CheckActive())
	{
		return INVALID_O_INDEX;
	}
	return FindName(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::GetIndex(CChars* pszName)
{
	return GetIndex(pszName ? pszName->Text() : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Contains(OIndex oi)
{
	if (!CheckActive() || !LockOrDie(oi, LM_Shared))
	{
		return false;
	}
	return Exists(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::HasRecord(OIndex oi)
{
	return CheckActive() && Exists(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Contains(const char* szName)
{
	return GetIndex(szName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Contains(CChars* pszName)
{
	return GetIndex(pszName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Remove(OIndex oi)
{
	if (!CheckActive() || !LockOrDie(oi, LM_Exclusive))
	{
		return false;
	}
	return RemoveLocked(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Remove(const char* szName)
{
	OIndex	oi;

	if (!CheckActive() || !FindAndLock(szName, LM_Exclusive, &oi))
	{
		return false;
	}
	return RemoveLocked(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Remove(CChars* pszName)
{
	return Remove(pszName ? pszName->Text() : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Flush(void)
{
	//Nothing reaches the Codabase before Commit.
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Flush(bool bClearCache)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CArrayOIndex*	paoi;
	CWriteSet*		pcSealed;

	//The transaction iterates its own records; the iterator is only made safe to Kill.
	psIterator->Init();
	mbIterationFailed = false;
	if (!CheckActive())
	{
		return INVALID_O_INDEX;
	}
	//The stored indices and the ones this transaction changed.  Removed ones are skipped when iterating.
	paoi = mcIteration.StartIndices();
	mbStoreUnread |= !mpcSet->GetChangedIndices(paoi);
	pcSealed = GetSealed();
	if (pcSealed != NULL)
	{
		mbStoreUnread |= !pcSealed->GetChangedIndices(paoi);
	}
	mbStoreUnread |= !mpcCodabase->StoredIndices(paoi);
	mcIteration.SortIndices();
	return IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// A record is passed over only if it isn't there any more.  One that can't
// be locked or read ends the iteration (HasIterationFailed).
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oi;
	lsize	uiDataSize;
	uint32	uiNumUnread;

	//No room for the bytes copies none, where a Get's maximum of 0 is no maximum.
	if (iMaxDataSize == 0)
	{
		pvData = NULL;
	}
	while (mbActive && !mbIterationFailed && mcIteration.NextIndex(&oi))
	{
		uiNumUnread = mpcCodabase->NumUnread();
		if (Get(oi, &uiDataSize, pvData, iMaxDataSize))
		{
			SafeAssign(piDataSize, uiDataSize);
			return oi;
		}
		mbIterationFailed = (mpcSet->GetLocked(oi) == LM_None) || Exists(oi) || (mpcCodabase->NumUnread() != uiNumUnread);
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::HasIterationFailed(void)
{
	return mbIterationFailed || mbStoreUnread || mbDied || mbCommitFailed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	CArrayChars*	paszNames;
	CWriteSet*		pcSealed;

	//The transaction iterates its own records; the iterator is only made safe to Kill.
	psIterator->Init();
	if (!CheckActive())
	{
		SafeAssign(poi, INVALID_O_INDEX);
		return false;
	}
	//The stored names and the ones this transaction added or removed.  Removed ones are skipped when iterating.
	paszNames = mcIteration.StartNames();
	mbStoreUnread |= !mpcSet->GetChangedNames(paszNames);
	pcSealed = GetSealed();
	if (pcSealed != NULL)
	{
		mbStoreUnread |= !pcSealed->GetChangedNames(paszNames);
	}
	mbStoreUnread |= !mpcCodabase->StoredNames(paszNames);
	mcIteration.SortNames();
	return NameIterate(psIterator, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	char*	szName;
	OIndex	oi;
	uint32	uiNumUnread;

	while (mbActive)
	{
		szName = mcIteration.NextName();
		if (szName == NULL)
		{
			break;
		}

		uiNumUnread = mpcCodabase->NumUnread();
		oi = FindName(szName);
		if (oi != INVALID_O_INDEX)
		{
			if (szKey)
			{
				StrCpySafe(szKey, szName, MAX_KEY_SIZE + 1);
			}
			SafeAssign(poi, oi);
			return true;
		}
		mbStoreUnread |= (mpcCodabase->NumUnread() != uiNumUnread);
	}

	//As the store does: the index is set to INVALID_O_INDEX at the end, and some callers only test that.
	SafeAssign(poi, INVALID_O_INDEX);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How the changes, the sealed set's under the new one's, change the store's
// counts.  The store mutex must be locked, with the count they are added to
// read under the same lock: the sealed set can be committed at any time.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::CountChangesLocked(SWriteCounts* psCounts, lsize iCachedSize)
{
	CWriteSet*	pcSealed;

	memset(psCounts, 0, sizeof(SWriteCounts));
	CountSetLocked(psCounts, mpcSet, NULL, iCachedSize);
	pcSealed = GetSealed();
	if (pcSealed != NULL)
	{
		CountSetLocked(psCounts, pcSealed, mpcSet, iCachedSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what pcSet changes and pcOver, if it is given, doesn't.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::CountSetLocked(SWriteCounts* psCounts, CWriteSet* pcSet, CWriteSet* pcOver, lsize iCachedSize)
{
	CNamedIndexedData*	pcStore;
	SMapIterator		sIter;
	void*				pvKey;
	void*				pvData;
	size				iKeySize;
	size				iDataSize;
	bool				bExists;
	CWriteRecord*		pcRecord;
	bool				bStored;
	OIndex				oi;

	pcStore = &mpcCodabase->mcNamedIndexedData;
	bExists = pcSet->GetRecords()->StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		oi = *((OIndex*)pvKey);
		if ((pcOver == NULL) || (pcOver->GetRecord(oi) == NULL))
		{
			pcRecord = (CWriteRecord*)pvData;
			bStored = pcStore->Contains(oi);
			if (!pcRecord->bRemoved && !bStored)
			{
				psCounts->iIndices++;
				psCounts->iNewIndices++;
				if (NamedIndexedHeaderSize((int)pcRecord->iNameLength, pcRecord->uiDataSize) == iCachedSize)
				{
					psCounts->iNewIndicesOfSize++;
				}
			}
			else if (pcRecord->bRemoved && bStored)
			{
				psCounts->iIndices--;
			}
		}
		bExists = pcSet->GetRecords()->Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}

	//String map keys keep their terminating zero.
	bExists = pcSet->GetNames()->StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		if ((pcOver == NULL) || (pcOver->GetName((char*)pvKey) == NULL))
		{
			oi = *((OIndex*)pvData);
			bStored = pcStore->GetIndex((char*)pvKey) != INVALID_O_INDEX;
			if ((oi != INVALID_O_INDEX) && !bStored)
			{
				psCounts->iNames++;
				psCounts->iNewNames++;
			}
			else if ((oi == INVALID_O_INDEX) && bStored)
			{
				psCounts->iNames--;
			}
		}
		bExists = pcSet->GetNames()->Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::CheckActive(void)
{
	//__METHOD__ is only used when there is an error.  It is built in a buffer that is not thread safe.
	if (mbActive)
	{
		return true;
	}
	if (mbDied)
	{
		//Not an error.  The caller sees HasDied and restarts.
		return false;
	}
	if (mbCommitFailed)
	{
		return gcLogger.Error2(__METHOD__, " A commit failed.  The Codabase is read only until it is initialised and started again.", NULL);
	}
	return gcLogger.Error2(__METHOD__, " The write transaction has already been committed or aborted.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::LockOrDie(OIndex oi, ELockMode eMode)
{
	ELockResult	eResult;
	ELockMode	eHeld;

	//A lock already held strongly enough needs nothing from the lock manager.
	eHeld = HeldLock(oi);
	if (eHeld >= eMode)
	{
		return true;
	}

	//Its place in the set is made before the lock is asked for: one that was granted and isn't in the set would never be
	//given back.
	if (!PutLocked(oi, eHeld))
	{
		return gcLogger.Error2(__METHOD__, " Cannot lock Index [", IndexToString(oi), "].  There is no memory to list it.", NULL);
	}

	if (mpcCodabase->WouldWaitForThisThread(miStartNumber, oi, eMode))
	{
		return gcLogger.Error2(__METHOD__, " Cannot lock Index [", IndexToString(oi), "].  A write transaction of this thread has it locked, and waiting for it would never end.", NULL);
	}
	eResult = mpcCodabase->LockObject(miStartNumber, oi, eMode);
	if (eResult == LR_Died)
	{
		Die();
		return false;
	}
	if (eResult == LR_Refused)
	{
		//The transaction, or the session, lives on, with what it has written and locked.
		return gcLogger.Error2(__METHOD__, " Cannot lock Index [", IndexToString(oi), "].  It waits, through other transactions, for a write transaction of the thread that asks for it, and waiting for it would never end.", NULL);
	}
	if (eResult == LR_NoMemory)
	{
		return gcLogger.Error2(__METHOD__, " Cannot lock Index [", IndexToString(oi), "].  There is no memory for the lock.", NULL);
	}

	PutLocked(oi, eMode);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How strongly oi is locked.  A lock the sealed set holds becomes the new set's
// too, so it is kept when the sealed set's are let go of.
//
//////////////////////////////////////////////////////////////////////////
ELockMode CWriteTransaction::HeldLock(OIndex oi)
{
	ELockMode	eHeld;

	eHeld = mpcSet->GetLocked(oi);
	if ((eHeld == LM_None) && (mpcSealed != NULL))
	{
		mpcCodabase->mcCommitThread.Lock();
		if (mpcCodabase->mcCommitThread.HoldsResources())
		{
			eHeld = mpcSealed->GetLocked(oi);
			if ((eHeld != LM_None) && !mpcSet->PutLocked(oi, eHeld))
			{
				//Given back when the sealed set's are, so it isn't this one's.
				eHeld = LM_None;
			}
		}
		mpcCodabase->mcCommitThread.Unlock();
	}
	return eHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// The commit thread reads the new set's locks as it lets go of the sealed
// set's.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::PutLocked(OIndex oi, ELockMode eMode)
{
	bool	bResult;

	if (mpcSealed == NULL)
	{
		return mpcSet->PutLocked(oi, eMode);
	}
	mpcCodabase->mcCommitThread.Lock();
	bResult = mpcSet->PutLocked(oi, eMode);
	mpcCodabase->mcCommitThread.Unlock();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::FindAndLock(const char* szName, ELockMode eMode, OIndex* poi)
{
	OIndex	oi;

	//The name may move to another object while the lock is waited for, so it is looked up again once locked.
	for (;;)
	{
		oi = FindName(szName);
		*poi = oi;
		if (oi == INVALID_O_INDEX)
		{
			return false;
		}
		if (!LockOrDie(oi, eMode))
		{
			return false;
		}
		if (FindName(szName) == oi)
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Die(void)
{
	//Wait-die: a younger transaction never waits for an older one.  Everything it did is thrown away.
	ReleaseResources();
	mpcSet->ClearRecords();
	mbActive = false;
	mbDied = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Lets go of what the new set locked and reserved.  What the sealed set has too is
// kept until that is committed.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::ReleaseResources(void)
{
	if (mpcSealed == NULL)
	{
		ReleaseSet(mpcSet, NULL);
		mpcSet->ClearResources();
	}
	else
	{
		mpcCodabase->mcCommitThread.Lock();
		ReleaseSet(mpcSet, GetSealed());
		mpcSet->ClearResources();
		mpcCodabase->mcCommitThread.Unlock();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lets go of the names and the locks pcSet has and pcKept, if it is given,
// hasn't.  Only the objects this transaction locked are released.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::ReleaseSet(CWriteSet* pcSet, CWriteSet* pcKept)
{
	SMapIterator	sIter;
	CArrayOIndex	aoiLocked;
	OIndex			oi;
	bool			bExists;

	mpcCodabase->ReleaseNames(pcSet->GetReserved(), (pcKept != NULL) ? pcKept->GetReserved() : NULL, miStartNumber);

	//They are listed to be released together.  One there is no memory to list is released on its own: every later
	//transaction that wanted it would wait for it for ever.
	aoiLocked.Init();
	bExists = pcSet->StartLocked(&sIter, &oi);
	while (bExists)
	{
		if (((pcKept == NULL) || (pcKept->GetLocked(oi) == LM_None)) && !aoiLocked.Add(oi))
		{
			mpcCodabase->ReleaseLock(miStartNumber, oi);
		}
		bExists = pcSet->IterateLocked(&sIter, &oi);
	}
	mpcCodabase->ReleaseLocks(miStartNumber, &aoiLocked);
	aoiLocked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reserves the name for this transaction to add.  With a sealed set it is all
// done with the commit mutex locked, as the commit thread lets go of the sealed
// set's names that the new set hasn't reserved.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::ReserveNewName(const char* szName)
{
	bool	bReserved;

	if (mpcSealed != NULL)
	{
		mpcCodabase->mcCommitThread.Lock();
	}
	//It is listed first: one that was reserved and isn't in the set would never be given back.  One listed that isn't
	//this transaction's is passed over then.
	bReserved = mpcSet->AddReserved(szName);
	if (bReserved)
	{
		bReserved = mpcCodabase->ReserveName(szName, this);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Cannot Add Name [", szName, "].  There is no memory to list it.", NULL);
	}
	if (mpcSealed != NULL)
	{
		mpcCodabase->mcCommitThread.Unlock();
	}
	return bReserved;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the record the store has at oi goes when the changes are committed, so
// the name it has there can be given to another.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::RemovesStored(OIndex oi)
{
	CWriteSet*	pcSealed;

	pcSealed = GetSealed();
	return mpcSet->RemovesStored(oi) || ((pcSealed != NULL) && pcSealed->RemovesStored(oi));
}


//////////////////////////////////////////////////////////////////////////
//
// The change to oi that is seen: the new set's, else the sealed set's.  NULL if
// neither changes it, when the store has it as it is.
//
//////////////////////////////////////////////////////////////////////////
CWriteRecord* CWriteTransaction::FindRecord(OIndex oi)
{
	CWriteRecord*	pcRecord;
	CWriteSet*		pcSealed;

	pcRecord = mpcSet->GetRecord(oi);
	if (pcRecord == NULL)
	{
		pcSealed = GetSealed();
		pcRecord = (pcSealed != NULL) ? pcSealed->GetRecord(oi) : NULL;
	}
	return pcRecord;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Exists(OIndex oi)
{
	CWriteRecord*	pcRecord;

	pcRecord = FindRecord(oi);
	if (pcRecord != NULL)
	{
		return !pcRecord->bRemoved;
	}
	return mpcCodabase->StoredContains(oi);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether oi is there without the new set's changes: when they are committed the
// sealed set's will have been.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::ExistsBelow(OIndex oi)
{
	CWriteRecord*	pcRecord;
	CWriteSet*		pcSealed;

	pcSealed = GetSealed();
	pcRecord = (pcSealed != NULL) ? pcSealed->GetRecord(oi) : NULL;
	if (pcRecord != NULL)
	{
		return !pcRecord->bRemoved;
	}
	return mpcCodabase->StoredContains(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::FindName(const char* szName)
{
	OIndex*		poi;
	CWriteSet*	pcSealed;

	if (StrEmpty(szName))
	{
		return INVALID_O_INDEX;
	}

	//Names this transaction added or removed come first.
	poi = mpcSet->GetName(szName);
	if (poi == NULL)
	{
		pcSealed = GetSealed();
		poi = (pcSealed != NULL) ? pcSealed->GetName(szName) : NULL;
	}
	if (poi != NULL)
	{
		return *poi;
	}
	return mpcCodabase->StoredGetIndex(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::GetCurrentName(OIndex oi, CChars* pszName)
{
	CWriteRecord*	pcRecord;

	pcRecord = FindRecord(oi);
	if (pcRecord != NULL)
	{
		if (pcRecord->bRemoved)
		{
			return false;
		}
		return AppendName(pszName, pcRecord->GetName(), pcRecord->iNameLength);
	}
	return mpcCodabase->StoredGetName(oi, pszName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::GetDataSize(OIndex oi, lsize* puiDataSize)
{
	CWriteRecord*	pcRecord;

	pcRecord = FindRecord(oi);
	if (pcRecord != NULL)
	{
		*puiDataSize = pcRecord->uiDataSize;
		return !pcRecord->bRemoved;
	}
	return mpcCodabase->StoredGet(oi, puiDataSize, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::SetData(OIndex oi, void* pvData, lsize uiDataSize)
{
	CChars			szName;
	CWriteRecord*	pcRecord;
	bool			bReplacesStored;
	bool			bResult;

	//The name is copied because the record it may come from is replaced.
	szName.Init();
	if (!GetCurrentName(oi, &szName))
	{
		szName.Kill();
		return gcLogger.Error2(__METHOD__, " Cannot Set Index [", IndexToString(oi), "].  Its name can't be read.", NULL);
	}
	pcRecord = mpcSet->GetRecord(oi);
	bReplacesStored = (pcRecord != NULL) ? pcRecord->bReplacesStored : false;
	bResult = mpcSet->PutRecord(oi, false, bReplacesStored, szName.Empty() ? NULL : szName.Text(), pvData, uiDataSize);
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::AddLocked(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	bool	bReplacesStored;
	OIndex*	poiName;
	bool	bNameChanged;
	OIndex	oiName;

	//The object is locked exclusively.
	if (Exists(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Add Index [", IndexToString(oi), "].  It already exists.", NULL);
	}
	if (!StrEmpty(szName))
	{
		//A map's key is a name with its zero.  The store would refuse a longer one, but only at the commit.
		if (strlen(szName) >= MAX_KEY_SIZE)
		{
			return gcLogger.Error2(__METHOD__, " Cannot Add Index [", IndexToString(oi), "].  Its name is longer than [", SizeToString(MAX_KEY_SIZE - 1), "] characters.", NULL);
		}
		if (FindName(szName) != INVALID_O_INDEX)
		{
			return gcLogger.Error2(__METHOD__, " Cannot Add Name [", szName, "] with Index [", IndexToString(oi), "].  The name already exists.", NULL);
		}
		if (!ReserveNewName(szName))
		{
			return false;
		}
	}

	//A stored object that does not exist any more was removed by this transaction.
	bReplacesStored = ExistsBelow(oi);
	if (StrEmpty(szName))
	{
		return mpcSet->PutRecord(oi, false, bReplacesStored, szName, pvData, uiDataSize);
	}

	//The name goes first, as taking it back needs no memory: the record and its name change together or not at all.
	poiName = mpcSet->GetName(szName);
	bNameChanged = poiName != NULL;
	oiName = bNameChanged ? *poiName : INVALID_O_INDEX;
	if (!mpcSet->PutName(szName, oi))
	{
		return false;
	}
	if (!mpcSet->PutRecord(oi, false, bReplacesStored, szName, pvData, uiDataSize))
	{
		mpcSet->RestoreName(szName, bNameChanged, oiName);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::SetLocked(OIndex oi, void* pvData, lsize uiDataSize)
{
	//The object is locked exclusively.
	if (!Exists(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Set Index [", IndexToString(oi), "].  It does not exist.", NULL);
	}
	if (pvData == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot Set Index [", IndexToString(oi), "] with empty data.", NULL);
	}

	//A size of zero keeps the current size.
	if (uiDataSize == 0)
	{
		if (!GetDataSize(oi, &uiDataSize))
		{
			return false;
		}
	}
	return SetData(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::RemoveLocked(OIndex oi)
{
	CChars	szName;
	OIndex*	poiName;
	bool	bNameChanged;
	OIndex	oiName;
	bool	bResult;

	//The object is locked exclusively.
	if (!Exists(oi))
	{
		return false;
	}

	szName.Init();
	if (!GetCurrentName(oi, &szName))
	{
		szName.Kill();
		return gcLogger.Error2(__METHOD__, " Cannot Remove Index [", IndexToString(oi), "].  Its name can't be read.", NULL);
	}
	poiName = mpcSet->GetName(szName.Text());
	bNameChanged = poiName != NULL;
	oiName = bNameChanged ? *poiName : INVALID_O_INDEX;
	if (!szName.Empty() && !mpcSet->PutName(szName.Text(), INVALID_O_INDEX))
	{
		szName.Kill();
		return false;
	}

	if (ExistsBelow(oi))
	{
		bResult = mpcSet->PutRecord(oi, true, false, NULL, NULL, 0);
	}
	else
	{
		//The object was only ever added by this transaction.
		bResult = mpcSet->RemoveRecord(oi);
	}
	if (!bResult && !szName.Empty())
	{
		mpcSet->RestoreName(szName.Text(), bNameChanged, oiName);
	}
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Finish(void)
{
	mbActive = false;
}

