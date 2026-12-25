#ifndef __LOCK_MANAGER_H__
#define __LOCK_MANAGER_H__
#include "Mutex.h"
#include "ConditionVariable.h"
#include "ArrayTemplate.h"
#include "MapLongTemplate.h"
#include "ArrayInt64.h"
#include "IndexedGeneral.h"


enum ELockMode
{
	LM_None,
	LM_Shared,		//I read it.
	LM_Update,		//I read it and will probably write it.  Readers may continue; only one transaction may hold it.
	LM_Exclusive	//I am writing it.
};


enum ELockResult
{
	LR_Granted,
	LR_Died,	//The requester is younger than a transaction it conflicts with, so it must abort (wait-die).
	LR_Refused,	//The request was taken out of the queue as it waited: what it waited for could never let go.
	LR_NoMemory	//There was no memory for the request.
};


//One transaction's request for a lock on a record, held or waiting.
struct SLockRequest
{
	int64				iTransaction;	//The transaction's start number.  Lower is older.
	ELockMode			eMode;
	CConditionVariable*	pcWake;			//A waiting request's own condition, woken when its entry changes.  NULL for holders.
	bool				bRefused;		//A waiting request that Lock is to take out of the queue and return LR_Refused for.
	int					iThread;		//The thread that a waiting request holds up.  0 for holders.
};


//A transaction and the thread that began it, which is the one that can end it.
struct SLockOwner
{
	//noinspection LockConsistency: each list of these is one call's own, on its stack, and no other thread sees it.
	int64	iTransaction;
	//noinspection LockConsistency: as iTransaction.
	int		iThread;
};


//What a lock manager calls, with none of its mutexes held, when a request that has to wait has joined a queue.
typedef void (*LockWaitFunction)(void* pvContext);


typedef CArrayTemplate<SLockRequest>	CArrayLockRequest;
typedef CArrayTemplate<SLockOwner>		CArrayLockOwner;


//The transactions that hold one record's lock and those waiting for it.
class CLockEntry
{
public:
	CArrayLockRequest	masHolders;
	CArrayLockRequest	masWaiters;	//In the order they will be granted.

	void	Init(void);
	void	Kill(void);
	bool	IsUnused(void) const;
};


//Locks records by index for write transactions, with wait-die.
class CLockManager
{
protected:
	CMutex							mcMutex;
	CMapLongTemplate<CLockEntry*>	mcEntries;
	CMapLongTemplate<OIndex>		mcWaiting;			//The record each transaction that waits is waiting for.
	LockWaitFunction				mfWaiting;			//Told of each request that has to wait, or NULL.
	void*							mpvWaitingContext;

public:
	void			Init(void);
	void			Init(LockWaitFunction fWaiting, void* pvContext);
	void			Kill(void);

	ELockResult		Lock(int64 iTransaction, OIndex oi, ELockMode eMode);
	void			Release(int64 iTransaction, CArrayOIndex* paoiLocked);
	void			Release(int64 iTransaction, OIndex oi);
	void			ReleaseAll(int64 iTransaction);

	ELockMode		GetMode(int64 iTransaction, OIndex oi);
	size			NumLocked(void);

	void			WaitedFor(int64 iTransaction, CArrayInt64* paiWaitedFor);
	//noinspection DataClump: a question about one transaction and one thread, among those listed; nothing keeps the three together.
	bool			WaitsForThread(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners);
	bool			RefuseIfWaitsForThread(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners);
	void			RefuseOwnCircles(CArrayLockOwner* pasOwners);

	static bool		IsCompatible(ELockMode eHeld, ELockMode eRequested);

protected:
	CLockEntry*		GetEntry(OIndex oi, bool bCreate);
	void			RemoveEntryIfUnused(OIndex oi, CLockEntry* pcEntry);
	size			FindRequest(CArrayLockRequest* pasRequests, int64 iTransaction);
	bool			FindConflicts(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode, size iWaitPosition, bool* pbOlderThanAll, CArrayInt64* paiConflicts);
	SLockRequest*	FindWaitingRequest(int64 iTransaction, CLockEntry** ppcEntry, size* piWaitPosition);
	bool			FollowWait(int64 iTransaction, int iThread, CArrayInt64* paiWaitedFor);
	void			WaitedForLocked(int64 iTransaction, CArrayLockOwner* pasOwners, CArrayInt64* paiWaitedFor);
	bool			WaitsForThreadLocked(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners);
	bool			RefuseIfWaitsForThreadLocked(int64 iTransaction, int iThread, CArrayLockOwner* pasOwners);
	bool			Grant(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode);
	void			WakeWaiters(CLockEntry* pcEntry);
	void			ReleaseFromEntry(OIndex oi, CLockEntry* pcEntry, int64 iTransaction);
};


#endif // __LOCK_MANAGER_H__

