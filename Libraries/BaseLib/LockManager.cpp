#include "ConstructorCall.h"
#include "LockManager.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockEntry::Init(void)
{
	masHolders.Init();
	masWaiters.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockEntry::Kill(void)
{
	masHolders.Kill();
	masWaiters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLockEntry::IsUnused(void) const
{
	return (masHolders.NumElements() == 0) && (masWaiters.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::Init(void)
{
	Init(NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::Init(LockWaitFunction fWaiting, void* pvContext)
{
	mcMutex.Init();
	mcEntries.Init(true);
	mcWaiting.Init(true);
	mfWaiting = fWaiting;
	mpvWaitingContext = pvContext;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::Kill(void)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	CLockEntry*		pcEntry;

	bExists = mcEntries.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		pcEntry = *((CLockEntry**)pvData);
		pcEntry->Kill();
		free(pcEntry);
		bExists = mcEntries.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	mcEntries.Kill();
	mcWaiting.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ELockResult CLockManager::Lock(int64 iTransaction, OIndex oi, ELockMode eMode)
{
	CLockEntry*			pcEntry;
	SLockRequest		sRequest;
	size				iHeld;
	size				iWaiting;
	bool				bConflict;
	bool				bOlderThanAll;
	bool				bWaited;
	CConditionVariable	cWake;
	ELockResult			eResult;

	mcMutex.Lock();
	pcEntry = GetEntry(oi, true);

	//A lock already held at least as strongly is granted straight away.  Otherwise the stronger mode is requested.
	iHeld = FindRequest(&pcEntry->masHolders, iTransaction);
	if (iHeld != ARRAY_ELEMENT_NOT_FOUND)
	{
		if (pcEntry->masHolders.Get(iHeld)->eMode >= eMode)
		{
			mcMutex.Unlock();
			return LR_Granted;
		}
	}

	//An upgrade goes to the front of the queue because it already holds the lock.
	cWake.Init();
	sRequest.iTransaction = iTransaction;
	sRequest.eMode = eMode;
	sRequest.pcWake = &cWake;
	sRequest.bRefused = false;
	if (iHeld != ARRAY_ELEMENT_NOT_FOUND)
	{
		pcEntry->masWaiters.InsertAt(&sRequest, 0);
	}
	else
	{
		pcEntry->masWaiters.Add(&sRequest);
	}

	bWaited = false;
	for (;;)
	{
		iWaiting = FindRequest(&pcEntry->masWaiters, iTransaction);
		if (pcEntry->masWaiters.Get(iWaiting)->bRefused)
		{
			//RefuseIfWaitsForAny found that what this request waits for can never let go.
			pcEntry->masWaiters.RemoveAt(iWaiting);
			eResult = LR_Refused;
			break;
		}

		bConflict = FindConflicts(pcEntry, iTransaction, eMode, iWaiting, &bOlderThanAll, NULL);
		if (!bConflict)
		{
			pcEntry->masWaiters.RemoveAt(iWaiting);
			Grant(pcEntry, iTransaction, eMode);
			eResult = LR_Granted;
			break;
		}

		if (!bOlderThanAll)
		{
			//Wait-die: a younger transaction never waits for an older one, so no cycle of waits can form.
			pcEntry->masWaiters.RemoveAt(iWaiting);
			eResult = LR_Died;
			break;
		}

		if (!bWaited)
		{
			//Who waits for whom has gained this request.  Whoever is to know of it is told with the mutex let go of, as
			//it takes mutexes that come before this one, so whether the lock can be had is looked at again before the
			//wait.  The entry stays: this request is in it.
			bWaited = true;
			mcWaiting.Put(iTransaction, &oi);
			if (mfWaiting != NULL)
			{
				mcMutex.Unlock();
				mfWaiting(mpvWaitingContext);
				mcMutex.Lock();
				continue;
			}
		}
		cWake.Wait(&mcMutex);
	}
	if (bWaited)
	{
		mcWaiting.Remove(iTransaction);
	}

	//The queue changed, so the requests behind this one may be able to go on.
	WakeWaiters(pcEntry);
	RemoveEntryIfUnused(oi, pcEntry);
	mcMutex.Unlock();
	cWake.Kill();
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::ReleaseAll(int64 iTransaction)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	CArrayOIndex	aoiLocked;

	//Every entry is looked at.  A transaction that knows what it locked uses Release instead.
	aoiLocked.Init();
	mcMutex.Lock();
	bExists = mcEntries.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		aoiLocked.Add(*((OIndex*)pvKey));
		bExists = mcEntries.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	mcMutex.Unlock();

	Release(iTransaction, &aoiLocked);
	aoiLocked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::Release(int64 iTransaction, CArrayOIndex* paoiLocked)
{
	lsize		i;
	OIndex		oi;
	CLockEntry*	pcEntry;
	lsize		uiNumElements;

	mcMutex.Lock();
	uiNumElements = paoiLocked->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		oi = paoiLocked->GetValue(i);
		pcEntry = GetEntry(oi, false);
		if (pcEntry != NULL)
		{
			ReleaseFromEntry(oi, pcEntry, iTransaction);
		}
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ELockMode CLockManager::GetMode(int64 iTransaction, OIndex oi)
{
	CLockEntry*	pcEntry;
	size		iHeld;
	ELockMode	eMode;

	mcMutex.Lock();
	eMode = LM_None;
	pcEntry = GetEntry(oi, false);
	if (pcEntry != NULL)
	{
		iHeld = FindRequest(&pcEntry->masHolders, iTransaction);
		if (iHeld != ARRAY_ELEMENT_NOT_FOUND)
		{
			eMode = pcEntry->masHolders.Get(iHeld)->eMode;
		}
	}
	mcMutex.Unlock();
	return eMode;
}


//////////////////////////////////////////////////////////////////////////
//
// Every transaction that iTransaction waits for, through any number of
// steps: those its waiting request conflicts with, those that they wait
// for, and so on.  None if it isn't waiting.
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::WaitedFor(int64 iTransaction, CArrayInt64* paiWaitedFor)
{
	mcMutex.Lock();
	WaitedForLocked(iTransaction, paiWaitedFor);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iTransaction waits, through any number of steps, for one of
// paiTransactions.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::WaitsForAny(int64 iTransaction, CArrayInt64* paiTransactions)
{
	bool	bWaits;

	mcMutex.Lock();
	bWaits = WaitsForAnyLocked(iTransaction, paiTransactions);
	mcMutex.Unlock();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
// If iTransaction waits, through any number of steps, for one of
// paiTransactions, its waiting request is marked refused and woken: its
// Lock takes it out of the queue and returns LR_Refused.  The look and
// the mark are under one hold of the mutex, so the request refused is the
// one that was seen to wait.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::RefuseIfWaitsForAny(int64 iTransaction, CArrayInt64* paiTransactions)
{
	bool			bWaits;
	SLockRequest*	psRequest;
	CLockEntry*		pcEntry;
	size			iWaitPosition;

	mcMutex.Lock();
	bWaits = WaitsForAnyLocked(iTransaction, paiTransactions);
	if (bWaits)
	{
		psRequest = FindWaitingRequest(iTransaction, &pcEntry, &iWaitPosition);
		psRequest->bRefused = true;
		psRequest->pcWake->WakeOne();
	}
	mcMutex.Unlock();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLockManager::NumLocked(void)
{
	size	uiNumLocked;

	mcMutex.Lock();
	uiNumLocked = mcEntries.NumElements();
	mcMutex.Unlock();
	return uiNumLocked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::IsCompatible(ELockMode eHeld, ELockMode eRequested)
{
	//Only shared locks may be held with each other, and one update lock with shared ones.
	if ((eHeld == LM_Shared) && ((eRequested == LM_Shared) || (eRequested == LM_Update)))
	{
		return true;
	}
	if ((eHeld == LM_Update) && (eRequested == LM_Shared))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLockEntry* CLockManager::GetEntry(OIndex oi, bool bCreate)
{
	CLockEntry**	ppcEntry;
	CLockEntry*		pcEntry;

	ppcEntry = mcEntries.Get(oi);
	if (ppcEntry != NULL)
	{
		return *ppcEntry;
	}
	if (!bCreate)
	{
		return NULL;
	}

	pcEntry = NewMalloc<CLockEntry>();
	pcEntry->Init();
	mcEntries.Put(oi, &pcEntry);
	return pcEntry;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::RemoveEntryIfUnused(OIndex oi, CLockEntry* pcEntry)
{
	if ((pcEntry != NULL) && pcEntry->IsUnused())
	{
		pcEntry->Kill();
		free(pcEntry);
		mcEntries.Remove(oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLockManager::FindRequest(CArrayLockRequest* pasRequests, int64 iTransaction)
{
	size	i;
	size	uiNumElements;

	uiNumElements = pasRequests->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		if (pasRequests->Get(i)->iTransaction == iTransaction)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::FindConflicts(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode, size iWaitPosition, bool* pbOlderThanAll, CArrayInt64* paiConflicts)
{
	size			i;
	SLockRequest*	psRequest;
	bool			bConflict;
	size			uiNumHolders;

	//The conflicts are the other holders and the waiters ahead of this request that cannot share with it.
	bConflict = false;
	*pbOlderThanAll = true;
	uiNumHolders = pcEntry->masHolders.NumElements();
	for (i = 0; i < uiNumHolders; i++)
	{
		psRequest = pcEntry->masHolders.Get(i);
		if ((psRequest->iTransaction != iTransaction) && !IsCompatible(psRequest->eMode, eMode))
		{
			bConflict = true;
			if (iTransaction > psRequest->iTransaction)
			{
				*pbOlderThanAll = false;
			}
			if (paiConflicts != NULL)
			{
				paiConflicts->AddIfUnique(psRequest->iTransaction);
			}
		}
	}
	for (i = 0; i < iWaitPosition; i++)
	{
		psRequest = pcEntry->masWaiters.Get(i);
		if ((psRequest->iTransaction != iTransaction) && (!IsCompatible(psRequest->eMode, eMode) || !IsCompatible(eMode, psRequest->eMode)))
		{
			bConflict = true;
			if (iTransaction > psRequest->iTransaction)
			{
				*pbOlderThanAll = false;
			}
			if (paiConflicts != NULL)
			{
				paiConflicts->AddIfUnique(psRequest->iTransaction);
			}
		}
	}
	return bConflict;
}


//////////////////////////////////////////////////////////////////////////
//
// iTransaction's waiting request, with its entry and its place in the
// queue, or NULL if it isn't waiting.  mcMutex must be locked.
//
//////////////////////////////////////////////////////////////////////////
SLockRequest* CLockManager::FindWaitingRequest(int64 iTransaction, CLockEntry** ppcEntry, size* piWaitPosition)
{
	OIndex*		poi;
	CLockEntry*	pcEntry;
	size		iWaiting;

	poi = mcWaiting.Get(iTransaction);
	if (poi == NULL)
	{
		return NULL;
	}
	pcEntry = GetEntry(*poi, false);
	if (pcEntry == NULL)
	{
		return NULL;
	}
	iWaiting = FindRequest(&pcEntry->masWaiters, iTransaction);
	if (iWaiting == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	*ppcEntry = pcEntry;
	*piWaitPosition = iWaiting;
	return pcEntry->masWaiters.Get(iWaiting);
}


//////////////////////////////////////////////////////////////////////////
//
// mcMutex must be locked.  The list is its own queue of what is still to
// be followed: each transaction in it is asked in turn what it waits
// for, and one that is in the list already isn't added again, so a
// circle ends.  A loop, not a function that calls itself: a thread's
// stack may be small.
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::WaitedForLocked(int64 iTransaction, CArrayInt64* paiWaitedFor)
{
	size			iNext;
	int64			iWaiter;
	SLockRequest*	psRequest;
	CLockEntry*		pcEntry;
	size			iWaitPosition;
	bool			bOlderThanAll;
	size			iItself;

	iWaiter = iTransaction;
	iNext = 0;
	for (;;)
	{
		psRequest = FindWaitingRequest(iWaiter, &pcEntry, &iWaitPosition);
		if (psRequest != NULL)
		{
			FindConflicts(pcEntry, iWaiter, psRequest->eMode, iWaitPosition, &bOlderThanAll, paiWaitedFor);
		}
		if (iNext >= paiWaitedFor->NumElements())
		{
			break;
		}
		iWaiter = paiWaitedFor->GetValue(iNext);
		iNext++;
	}

	//A circle that comes back to iTransaction itself isn't a wait for another.
	iItself = paiWaitedFor->Find(iTransaction);
	if (iItself != ARRAY_ELEMENT_NOT_FOUND)
	{
		paiWaitedFor->RemoveAt(iItself);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// mcMutex must be locked.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::WaitsForAnyLocked(int64 iTransaction, CArrayInt64* paiTransactions)
{
	CArrayInt64	aiWaitedFor;
	size		i;
	size		uiNumElements;
	bool		bWaits;

	//Nothing is listed for a transaction that doesn't wait, which is the usual case.
	if (mcWaiting.Get(iTransaction) == NULL)
	{
		return false;
	}

	aiWaitedFor.Init();
	WaitedForLocked(iTransaction, &aiWaitedFor);
	bWaits = false;
	uiNumElements = paiTransactions->NumElements();
	for (i = 0; (i < uiNumElements) && !bWaits; i++)
	{
		bWaits = aiWaitedFor.Find(paiTransactions->GetValue(i)) != ARRAY_ELEMENT_NOT_FOUND;
	}
	aiWaitedFor.Kill();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::ReleaseFromEntry(OIndex oi, CLockEntry* pcEntry, int64 iTransaction)
{
	size	iIndex;

	//mcMutex must be locked.
	iIndex = FindRequest(&pcEntry->masHolders, iTransaction);
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		pcEntry->masHolders.RemoveAt(iIndex);
		WakeWaiters(pcEntry);
	}
	RemoveEntryIfUnused(oi, pcEntry);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::WakeWaiters(CLockEntry* pcEntry)
{
	size	i;
	size	uiNumWaiters;

	//mcMutex must be locked.  Each waiter checks again whether it can have the lock.
	uiNumWaiters = pcEntry->masWaiters.NumElements();
	for (i = 0; i < uiNumWaiters; i++)
	{
		pcEntry->masWaiters.Get(i)->pcWake->WakeOne();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::Grant(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode)
{
	size			iHeld;
	SLockRequest	sRequest;

	iHeld = FindRequest(&pcEntry->masHolders, iTransaction);
	if (iHeld != ARRAY_ELEMENT_NOT_FOUND)
	{
		if (pcEntry->masHolders.Get(iHeld)->eMode < eMode)
		{
			pcEntry->masHolders.Get(iHeld)->eMode = eMode;
		}
	}
	else
	{
		sRequest.iTransaction = iTransaction;
		sRequest.eMode = eMode;
		sRequest.pcWake = NULL;
		sRequest.bRefused = false;
		pcEntry->masHolders.Add(&sRequest);
	}
}

