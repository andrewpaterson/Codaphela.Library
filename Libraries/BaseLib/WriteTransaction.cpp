#include "Logger.h"
#include "StringHelper.h"
#include "PointerRemapper.h"
#include "IndexedGeneral.h"
#include "NativeThread.h"
#include "NamedIndexedHeader.h"
#include "Codabase.h"
#include "WriteTransaction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CWriteRecord::GetName(void) const
{
	return (char*)RemapSinglePointer(this, sizeof(CWriteRecord));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CWriteRecord::GetData(void) const
{
	return mpvData;
}


//////////////////////////////////////////////////////////////////////////
//
// What the change says: its index, its name and its data.  A removal has the
// index only, so no change is 0 bytes.
//
//////////////////////////////////////////////////////////////////////////
lsize CWriteRecord::NumBytes(void) const
{
	return (lsize)sizeof(OIndex) + iNameLength + uiDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteRecord::FreeData(void)
{
	SafeFree(mpvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Init(CCodabase* pcCodabase, int64 iStartNumber)
{
	mpcCodabase = pcCodabase;
	miStartNumber = iStartNumber;
	miThread = CurrentThreadId();
	mcRecords.Init(true);
	mcNames.Init(true, true);
	maszReserved.Init();
	mcLocked.Init(true);
	mbActive = true;
	mbDied = false;
	muiRecordBytes = 0;
	meWorldState = WS_Whole;
	mbWholeWaiting = false;
	mcIteration.Init();
	mbIterationFailed = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Kill(void)
{
	//Killing a transaction that has not committed aborts it.
	Abort();
	if (mpcCodabase != NULL)
	{
		mpcCodabase->RemoveWriter(this);
	}
	mcIteration.Kill();
	mcLocked.Kill();
	maszReserved.Kill();
	mcNames.Kill();
	FreeRecords();
	mcRecords.Kill();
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
	return mbActive ? muiRecordBytes : 0;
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
		mbWholeWaiting = (mcRecords.NumElements() > 0);
	}
	meWorldState = eWorldState;
}


//////////////////////////////////////////////////////////////////////////
//
// Its changes committed in one durable commit, then its names and locks
// released, only once the commit is durable.  With bGoOn and the commit
// made, it goes on, empty; otherwise it is finished.
//
// Changes that aren't a whole world aren't committed.  With bGoOn they are
// kept, for the flush that completes them.  Otherwise they are dropped,
// which is an error unless the user discarded the rest.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::CommitRecords(bool bGoOn)
{
	bool	bResult;

	if (!CheckActive())
	{
		return false;
	}

	if (meWorldState != WS_Whole)
	{
		if (bGoOn && (meWorldState == WS_Discarded))
		{
			return gcLogger.Error2(__METHOD__, " Cannot commit the objects' changes: the rest of them were discarded.  Close the connection.", NULL);
		}
		if (bGoOn)
		{
			return gcLogger.Error2(__METHOD__, " Cannot commit part of the objects' changes.  Flush the objects first (CObjects::CommitSoFar does both).", NULL);
		}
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

	//With no changes the store is what it was: there is nothing to write to the disk.
	bResult = ((mcRecords.NumElements() == 0) && !mpcCodabase->IsFailed()) || mpcCodabase->CommitWriteSet(&mcRecords);
	ReleaseResources();
	if (bGoOn && bResult)
	{
		ClearRecords();
	}
	else
	{
		Finish();
	}
	return bResult;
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
		if (mbDied)
		{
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
bool CWriteTransaction::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (!CheckActive())
	{
		return false;
	}
	if (!IsValidIndex(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "].", NULL);
	}
	if (!LockOrDie(oi, LM_Exclusive))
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

	if (!CheckActive())
	{
		return false;
	}
	if (!IsValidIndex(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "].", NULL);
	}
	if (!LockOrDie(oi, LM_Exclusive))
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

	pcRecord = GetRecord(oi);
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

	pcRecord = GetRecord(oi);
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
		memcpy(pvData, pcRecord->GetData(), (pcRecord->uiDataSize < uiMaxDataSize) ? pcRecord->uiDataSize : uiMaxDataSize);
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
bool CWriteTransaction::IsWriteThrough(void)
{
	return (mpcCodabase != NULL) && mpcCodabase->IsWriteThrough();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CWriteTransaction::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CArrayOIndex*	paoi;
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvRecord;
	size			iKeySize;
	size			iRecordSize;
	bool			bExists;

	//The transaction iterates its own records; the iterator is only made safe to Kill.
	psIterator->Init();
	mbIterationFailed = false;
	//The stored indices and the ones this transaction changed.  Removed ones are skipped when iterating.
	paoi = mcIteration.StartIndices();
	mpcCodabase->StoredIndices(paoi);
	bExists = mcRecords.StartIteration(&sIter, &pvKey, &iKeySize, &pvRecord, &iRecordSize);
	while (bExists)
	{
		paoi->Add(*((OIndex*)pvKey));
		bExists = mcRecords.Iterate(&sIter, &pvKey, &iKeySize, &pvRecord, &iRecordSize);
	}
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

	while (mbActive && !mbIterationFailed && mcIteration.NextIndex(&oi))
	{
		if (Get(oi, &uiDataSize, pvData, iMaxDataSize))
		{
			SafeAssign(piDataSize, uiDataSize);
			return oi;
		}
		mbIterationFailed = (mcLocked.Get(oi) == NULL) || Exists(oi);
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::HasIterationFailed(void)
{
	return mbIterationFailed || mbDied;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	CArrayChars*	paszNames;
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvIndex;
	size			iKeySize;
	size			iIndexSize;
	bool			bExists;

	//The transaction iterates its own records; the iterator is only made safe to Kill.
	psIterator->Init();
	//The stored names and the ones this transaction added or removed.  Removed ones are skipped when iterating.  String
	//map keys keep their terminating zero.
	paszNames = mcIteration.StartNames();
	mpcCodabase->StoredNames(paszNames);
	bExists = mcNames.StartIteration(&sIter, &pvKey, &iKeySize, &pvIndex, &iIndexSize);
	while (bExists)
	{
		paszNames->Add((char*)pvKey);
		bExists = mcNames.Iterate(&sIter, &pvKey, &iKeySize, &pvIndex, &iIndexSize);
	}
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

	while (mbActive)
	{
		szName = mcIteration.NextName();
		if (szName == NULL)
		{
			break;
		}

		oi = FindName(szName);
		if (oi != INVALID_O_INDEX)
		{
			if (szKey)
			{
				StrCpySafe(szKey, szName, MAX_KEY_SIZE);
			}
			SafeAssign(poi, oi);
			return true;
		}
	}

	//As the store does: the index is set to INVALID_O_INDEX at the end, and some callers only test that.
	SafeAssign(poi, INVALID_O_INDEX);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::CountChanges(SWriteCounts* psCounts, lsize iCachedSize)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	CWriteRecord*	pcRecord;
	bool			bStored;
	OIndex			oi;

	memset(psCounts, 0, sizeof(SWriteCounts));
	bExists = mcRecords.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		pcRecord = (CWriteRecord*)pvData;
		bStored = mpcCodabase->StoredContains(*((OIndex*)pvKey));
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
		bExists = mcRecords.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}

	//String map keys keep their terminating zero.
	bExists = mcNames.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		oi = *((OIndex*)pvData);
		bStored = mpcCodabase->StoredGetIndex((char*)pvKey) != INVALID_O_INDEX;
		if ((oi != INVALID_O_INDEX) && !bStored)
		{
			psCounts->iNames++;
			psCounts->iNewNames++;
		}
		else if ((oi == INVALID_O_INDEX) && bStored)
		{
			psCounts->iNames--;
		}
		bExists = mcNames.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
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
	return gcLogger.Error2(__METHOD__, " The write transaction has already been committed or aborted.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::LockOrDie(OIndex oi, ELockMode eMode)
{
	ELockMode*	peHeld;
	ELockResult	eResult;

	//A lock already held strongly enough needs nothing from the lock manager.
	peHeld = mcLocked.Get(oi);
	if ((peHeld != NULL) && (*peHeld >= eMode))
	{
		return true;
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

	if (peHeld != NULL)
	{
		*peHeld = eMode;
	}
	else
	{
		mcLocked.Put(oi, &eMode);
	}
	return true;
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
	ClearRecords();
	mbActive = false;
	mbDied = true;
}


//////////////////////////////////////////////////////////////////////////
//
// No change kept: its records and the names it changed taken out.
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::ClearRecords(void)
{
	FreeRecords();
	mcRecords.Kill();
	mcRecords.Init(true);
	muiRecordBytes = 0;
	mcNames.Kill();
	mcNames.Init(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::ReleaseResources(void)
{
	CArrayOIndex	aoiLocked;
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;

	mpcCodabase->ReleaseNames(&maszReserved, miStartNumber);
	maszReserved.ReInit();

	//Only the objects this transaction locked are released.
	aoiLocked.Init();
	bExists = mcLocked.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		aoiLocked.Add(*((OIndex*)pvKey));
		bExists = mcLocked.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	mpcCodabase->ReleaseLocks(miStartNumber, &aoiLocked);
	aoiLocked.Kill();
	mcLocked.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::ReserveNewName(const char* szName)
{
	OIndex*	poiChanged;
	bool	bRemovedHere;
	CChars	szReserved;

	//A name this transaction removed can be added again.
	poiChanged = mcNames.Get(szName);
	bRemovedHere = (poiChanged != NULL) && (*poiChanged == INVALID_O_INDEX);
	if (!mpcCodabase->ReserveName(szName, miStartNumber, bRemovedHere))
	{
		return false;
	}

	if (maszReserved.FindInSorted(szName) == ARRAY_ELEMENT_NOT_FOUND)
	{
		szReserved.Init(szName);
		maszReserved.InsertIntoSorted(&szReserved);
		szReserved.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWriteRecord* CWriteTransaction::GetRecord(OIndex oi)
{
	return (CWriteRecord*)mcRecords.Get(&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// Removes oi's record and frees its data.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::RemoveRecord(OIndex oi)
{
	CWriteRecord*	pcRecord;

	pcRecord = GetRecord(oi);
	if (pcRecord)
	{
		muiRecordBytes -= pcRecord->NumBytes();
		pcRecord->FreeData();
	}
	return mcRecords.Remove(&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// Frees every record's data (before the records are killed).
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::FreeRecords(void)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;

	bExists = mcRecords.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		((CWriteRecord*)pvData)->FreeData();
		bExists = mcRecords.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::PutRecord(OIndex oi, bool bRemoved, bool bReplacesStored, const char* szName, void* pvData, lsize uiDataSize)
{
	CWriteRecord*	pcRecord;
	int32			iNameLength;
	void*			pvCopy;

	//szName and pvData may point into the record being replaced, so the data is copied before it is removed.
	pvCopy = NULL;
	if (uiDataSize > 0)
	{
		pvCopy = malloc(uiDataSize);
		if (pvCopy == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Could not allocate the change to Index [", IndexToString(oi), "].", NULL);
		}
		memcpy(pvCopy, pvData, uiDataSize);
	}

	iNameLength = szName ? (int32)strlen(szName) : 0;
	RemoveRecord(oi);
	pcRecord = (CWriteRecord*)mcRecords.Put(&oi, sizeof(OIndex), (size)(sizeof(CWriteRecord) + iNameLength + 1));
	if (pcRecord == NULL)
	{
		SafeFree(pvCopy);
		return gcLogger.Error2(__METHOD__, " Could not store the change to Index [", IndexToString(oi), "].", NULL);
	}

	pcRecord->bRemoved = bRemoved;
	pcRecord->bReplacesStored = bReplacesStored;
	pcRecord->iNameLength = iNameLength;
	pcRecord->uiDataSize = uiDataSize;
	pcRecord->mpvData = pvCopy;
	memcpy(pcRecord->GetName(), szName ? szName : "", iNameLength + 1);
	muiRecordBytes += pcRecord->NumBytes();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteTransaction::Exists(OIndex oi)
{
	CWriteRecord*	pcRecord;

	pcRecord = GetRecord(oi);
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
	OIndex*	poi;

	if (StrEmpty(szName))
	{
		return INVALID_O_INDEX;
	}

	//Names this transaction added or removed come first.
	poi = mcNames.Get(szName);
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

	pcRecord = GetRecord(oi);
	if (pcRecord != NULL)
	{
		if (pcRecord->bRemoved)
		{
			return false;
		}
		pszName->Append(pcRecord->GetName(), pcRecord->iNameLength);
		return true;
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

	pcRecord = GetRecord(oi);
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
	GetCurrentName(oi, &szName);
	pcRecord = GetRecord(oi);
	bReplacesStored = (pcRecord != NULL) ? pcRecord->bReplacesStored : false;
	bResult = PutRecord(oi, false, bReplacesStored, szName.Empty() ? NULL : szName.Text(), pvData, uiDataSize);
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
	bReplacesStored = mpcCodabase->StoredContains(oi);
	if (!PutRecord(oi, false, bReplacesStored, szName, pvData, uiDataSize))
	{
		return false;
	}
	if (!StrEmpty(szName))
	{
		mcNames.Put(szName, &oi);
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
	OIndex	oiRemoved;

	//The object is locked exclusively.
	if (!Exists(oi))
	{
		return false;
	}

	szName.Init();
	GetCurrentName(oi, &szName);
	if (!szName.Empty())
	{
		oiRemoved = INVALID_O_INDEX;
		mcNames.Put(szName.Text(), &oiRemoved);
	}
	szName.Kill();

	if (mpcCodabase->StoredContains(oi))
	{
		return PutRecord(oi, true, false, NULL, NULL, 0);
	}
	else
	{
		//The object was only ever added by this transaction.
		return RemoveRecord(oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteTransaction::Finish(void)
{
	mbActive = false;
}

