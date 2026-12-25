#include "ConstructorCall.h"
#include "NativeThread.h"
#include "PointerFunctions.h"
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
	bool				bResult;
	CConditionVariable	cWake;
	ELockResult			eResult;

	mcMutex.Lock();
	pcEntry = GetEntry(oi, true);
	if (pcEntry == NULL)
	{
		mcMutex.Unlock();
		return LR_NoMemory;
	}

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
	sRequest.iThread = CurrentThreadId();
	if (iHeld != ARRAY_ELEMENT_NOT_FOUND)
	{
		bResult = pcEntry->masWaiters.InsertAt(&sRequest, 0) != NULL;
	}
	else
	{
		bResult = pcEntry->masWaiters.Add(&sRequest) != NULL;
	}
	if (!bResult)
	{
		RemoveEntryIfUnused(oi, pcEntry);
		mcMutex.Unlock();
		cWake.Kill();
		return LR_NoMemory;
	}

	bWaited = false;
	for (;;)
	{
		iWaiting = FindRequest(&pcEntry->masWaiters, iTransaction);
		if (pcEntry->masWaiters.Get(iWaiting)->bRefused)
		{
			//RefuseIfWaitsForThread found that what this request waits for can never let go.
			pcEntry->masWaiters.RemoveAt(iWaiting);
			eResult = LR_Refused;
			break;
		}

		bConflict = FindConflicts(pcEntry, iTransaction, eMode, iWaiting, &bOlderThanAll, NULL);
		if (!bConflict)
		{
			pcEntry->masWaiters.RemoveAt(iWaiting);
			eResult = Grant(pcEntry, iTransaction, eMode) ? LR_Granted : LR_NoMemory;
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
			if (!mcWaiting.Put(iTransaction, &oi))
			{
				//A wait that nobody can know of could be one that never ends.
				pcEntry->masWaiters.RemoveAt(iWaiting);
				eResult = LR_NoMemory;
				break;
			}
			bWaited = true;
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

	//The last first: they come in order, and an entry taken from the end of the sorted map moves none of the others.
	mcMutex.Lock();
	for (i = paoiLocked->NumElements(); i > 0; i--)
	{
		oi = paoiLocked->GetValue(i - 1);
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
void CLockManager::Release(int64 iTransaction, OIndex oi)
{
	CLockEntry*	pcEntry;

	mcMutex.Lock();
	pcEntry = GetEntry(oi, false);
	if (pcEntry != NULL)
	{
		ReleaseFromEntry(oi, pcEntry, iTransaction);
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
	WaitedForLocked(iTransaction, NULL, paiWaitedFor);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iTransaction waits, through any number of steps, for a
// transaction that thread iThread began.  pasOwners has the transactions
// and who began them, so that a step can also go from a transaction to
// the thread that is to end it and on to what holds that thread up.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::WaitsForThread(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners)
{
	bool	bWaits;

	mcMutex.Lock();
	bWaits = WaitsForThreadLocked(iTransaction, iThread, pasOwners);
	mcMutex.Unlock();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
// If iTransaction waits as WaitsForThread says, its waiting request is
// marked refused and woken: its Lock takes it out of the queue and
// returns LR_Refused.  The look and the mark are under one hold of the
// mutex, so the request refused is the one that was seen to wait.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::RefuseIfWaitsForThread(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners)
{
	bool	bRefused;

	mcMutex.Lock();
	bRefused = RefuseIfWaitsForThreadLocked(iTransaction, iThread, pasOwners);
	mcMutex.Unlock();
	return bRefused;
}


//////////////////////////////////////////////////////////////////////////
//
// Refuses each of pasOwners' waiting requests that holds up the thread
// that would have to end what it waits for.  One request is enough to
// open a circle, and those after it are looked at without it.
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::RefuseOwnCircles(CArrayLockOwner* pasOwners)
{
	size			i;
	size			uiNumElements;
	SLockRequest*	psRequest;
	CLockEntry*		pcEntry;
	size			iWaitPosition;
	int64			iTransaction;

	mcMutex.Lock();
	uiNumElements = pasOwners->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		iTransaction = pasOwners->Get(i)->iTransaction;
		psRequest = FindWaitingRequest(iTransaction, &pcEntry, &iWaitPosition);
		if (psRequest != NULL)
		{
			RefuseIfWaitsForThreadLocked(iTransaction, psRequest->iThread, pasOwners);
		}
	}
	mcMutex.Unlock();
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
	if (pcEntry == NULL)
	{
		return NULL;
	}
	pcEntry->Init();
	if (!mcEntries.Put(oi, &pcEntry))
	{
		SafeKill(pcEntry);
		return NULL;
	}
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

	//The conflicts are the other holders and the waiters ahead of this request that cannot share with it.  A waiter that
	//has been refused is about to leave the queue.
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
		if (!psRequest->bRefused && (psRequest->iTransaction != iTransaction) && (!IsCompatible(psRequest->eMode, eMode) || !IsCompatible(eMode, psRequest->eMode)))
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
// Adds what iTransaction's waiting request conflicts with to
// paiWaitedFor.  False if it isn't waiting, or not on thread iThread
// (0 for any).  mcMutex must be locked.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::FollowWait(int64 iTransaction, int iThread, CArrayInt64* paiWaitedFor)
{
	SLockRequest*	psRequest;
	CLockEntry*		pcEntry;
	size			iWaitPosition;
	bool			bOlderThanAll;

	//One that has been refused is about to stop waiting.
	psRequest = FindWaitingRequest(iTransaction, &pcEntry, &iWaitPosition);
	if ((psRequest == NULL) || psRequest->bRefused || ((iThread != 0) && (psRequest->iThread != iThread)))
	{
		return false;
	}
	FindConflicts(pcEntry, iTransaction, psRequest->eMode, iWaitPosition, &bOlderThanAll, paiWaitedFor);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// mcMutex must be locked.  The list is its own queue of what is still to
// be followed: each transaction in it is asked in turn what it waits
// for, and one that is in the list already isn't added again, so a
// circle ends.  A loop, not a function that calls itself: a thread's
// stack may be small.
//
// A transaction that waits for nothing itself can't end either while the
// thread that began it is held up by another's request.  With pasOwners
// that request is followed too.
//
//////////////////////////////////////////////////////////////////////////
void CLockManager::WaitedForLocked(int64 iTransaction, CArrayLockOwner* pasOwners, CArrayInt64* paiWaitedFor)
{
	size		iNext;
	size		i;
	size		uiNumOwners;
	int64		iWaiter;
	int			iThread;
	size		iItself;

	uiNumOwners = (pasOwners != NULL) ? pasOwners->NumElements() : 0;
	FollowWait(iTransaction, 0, paiWaitedFor);
	for (iNext = 0; iNext < paiWaitedFor->NumElements(); iNext++)
	{
		iWaiter = paiWaitedFor->GetValue(iNext);
		if (FollowWait(iWaiter, 0, paiWaitedFor))
		{
			continue;
		}

		iThread = 0;
		for (i = 0; (i < uiNumOwners) && (iThread == 0); i++)
		{
			if (pasOwners->Get(i)->iTransaction == iWaiter)
			{
				iThread = pasOwners->Get(i)->iThread;
			}
		}
		for (i = 0; (i < uiNumOwners) && (iThread != 0); i++)
		{
			FollowWait(pasOwners->Get(i)->iTransaction, iThread, paiWaitedFor);
		}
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
bool CLockManager::WaitsForThreadLocked(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners)
{
	CArrayInt64	aiWaitedFor;
	size		i;
	size		uiNumOwners;
	SLockOwner*	psOwner;
	bool		bOwnsOther;
	bool		bWaits;

	//Nothing is listed for a transaction that doesn't wait, or a thread that has no other: the usual cases.
	bOwnsOther = false;
	uiNumOwners = pasOwners->NumElements();
	for (i = 0; (i < uiNumOwners) && !bOwnsOther; i++)
	{
		psOwner = pasOwners->Get(i);
		bOwnsOther = (psOwner->iThread == iThread) && (psOwner->iTransaction != iTransaction);
	}
	if (!bOwnsOther || (mcWaiting.Get(iTransaction) == NULL))
	{
		return false;
	}

	aiWaitedFor.Init();
	WaitedForLocked(iTransaction, pasOwners, &aiWaitedFor);
	bWaits = false;
	for (i = 0; (i < uiNumOwners) && !bWaits; i++)
	{
		psOwner = pasOwners->Get(i);
		bWaits = (psOwner->iThread == iThread) && (aiWaitedFor.Find(psOwner->iTransaction) != ARRAY_ELEMENT_NOT_FOUND);
	}
	aiWaitedFor.Kill();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
// mcMutex must be locked.
//
//////////////////////////////////////////////////////////////////////////
bool CLockManager::RefuseIfWaitsForThreadLocked(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners)
{
	SLockRequest*	psRequest;
	CLockEntry*		pcEntry;
	size			iWaitPosition;

	if (!WaitsForThreadLocked(iTransaction, iThread, pasOwners))
	{
		return false;
	}
	psRequest = FindWaitingRequest(iTransaction, &pcEntry, &iWaitPosition);
	psRequest->bRefused = true;
	psRequest->pcWake->WakeOne();
	return true;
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
bool CLockManager::Grant(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode)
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
		return true;
	}
	else
	{
		sRequest.iTransaction = iTransaction;
		sRequest.eMode = eMode;
		sRequest.pcWake = NULL;
		sRequest.bRefused = false;
		sRequest.iThread = 0;
		return pcEntry->masHolders.Add(&sRequest) != NULL;
	}
}

