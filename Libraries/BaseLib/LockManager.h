#ifndef __LOCK_MANAGER_H__
#define __LOCK_MANAGER_H__
#include "Mutex.h"
#include "ConditionVariable.h"
#include "ArrayTemplate.h"
#include "MapLongTemplate.h"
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
	LR_Died		//The requester is younger than a transaction it conflicts with, so it must abort (wait-die).
};


//One transaction's request for a lock on a record, held or waiting.
struct SLockRequest
{
	int64				iTransaction;	//The transaction's start number.  Lower is older.
	ELockMode			eMode;
	CConditionVariable*	pcWake;			//A waiting request's own condition, woken when its entry changes.  NULL for holders.
};


typedef CArrayTemplate<SLockRequest>	CArrayLockRequest;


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

public:
	void			Init(void);
	void			Kill(void);

	ELockResult		Lock(int64 iTransaction, OIndex oi, ELockMode eMode);
	void			Release(int64 iTransaction, CArrayOIndex* paoiLocked);
	void			ReleaseAll(int64 iTransaction);

	ELockMode		GetMode(int64 iTransaction, OIndex oi);
	size			NumLocked(void);

	static bool		IsCompatible(ELockMode eHeld, ELockMode eRequested);

protected:
	CLockEntry*		GetEntry(OIndex oi, bool bCreate);
	void			RemoveEntryIfUnused(OIndex oi, CLockEntry* pcEntry);
	size			FindRequest(CArrayLockRequest* pasRequests, int64 iTransaction);
	bool			FindConflicts(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode, size iWaitPosition, bool* pbOlderThanAll);
	void			Grant(CLockEntry* pcEntry, int64 iTransaction, ELockMode eMode);
	void			WakeWaiters(CLockEntry* pcEntry);
	void			ReleaseFromEntry(OIndex oi, CLockEntry* pcEntry, int64 iTransaction);
};


#endif // __LOCK_MANAGER_H__

