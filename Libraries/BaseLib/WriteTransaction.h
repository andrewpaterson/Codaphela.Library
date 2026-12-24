#ifndef __WRITE_TRANSACTION_H__
#define __WRITE_TRANSACTION_H__
#include "DataConnection.h"
#include "MapBlock.h"
#include "MapStringTemplate.h"
#include "MapLongTemplate.h"
#include "ArrayChars.h"
#include "LockManager.h"
#include "TransactionIteration.h"


class CCodabase;


//The change a write transaction makes to one record, its name after it.
class CWriteRecord
{
public:
	bool	bRemoved;			//The object is removed when the transaction commits.
	bool	bReplacesStored;	//The stored object was removed and this one added in its place.
	int32	iNameLength;
	lsize	uiDataSize;
	void*	mpvData;			//NULL when uiDataSize is 0.

	char*	GetName(void) const;
	void*	GetData(void) const;
	lsize	NumBytes(void) const;
	void	FreeData(void);
};


//How a write transaction's commit will change the store's counts.
struct SWriteCounts
{
	int64	iIndices;
	int64	iNames;
	int64	iNewIndices;
	int64	iNewIndicesOfSize;
	int64	iNewNames;
};


//Changes to a Codabase kept private until Commit applies them in one commit.
class CWriteTransaction : public CDataConnection
{
protected:
	CCodabase*					mpcCodabase;
	int64						miStartNumber;	//Lower is older.  0 is the direct session.
	int							miThread;
	CMapBlock					mcRecords;		//OIndex to CWriteRecord.
	CMapStringTemplate<OIndex>	mcNames;		//Names added or removed by the transaction.  INVALID_O_INDEX means removed.
	CArrayChars					maszReserved;	//Names this transaction has reserved.
	CMapLongTemplate<ELockMode>	mcLocked;		//The objects this transaction has locked, and how strongly.
	bool						mbActive;
	bool						mbDied;
	lsize						muiRecordBytes;	//Of the changes in mcRecords (CWriteRecord::NumBytes).
	EWorldState					meWorldState;	//Only a whole world is committed.
	bool						mbWholeWaiting;	//What isn't whole was written over a whole world that was never committed.
	CTransactionIteration		mcIteration;
	bool						mbIterationFailed;	//The index iteration ended at a record it couldn't lock or read.

public:
	void	Init(CCodabase* pcCodabase, int64 iStartNumber);
	void	Kill(void) override;
	void	Detach(void);

	bool	Commit(void);
	bool	CommitSoFar(void) override;
	lsize	UncommittedBytes(void) override;
	void	SetWorldState(EWorldState eWorldState) override;
	void	Abort(void);
	bool	IsActive(void) const;
	bool	HasDied(void) const;
	bool	Restart(void);
	int64	GetStartNumber(void) const;
	int		GetThread(void) const;

	bool	Lock(OIndex oi, ELockMode eMode);

	bool	Add(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Set(OIndex oi, void* pvData) override;
	bool	Set(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Set(const char* szName, void* pvData) override;
	bool	Set(const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Set(CChars* pszName, void* pvData) override;
	bool	Set(CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Put(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Get(OIndex oi, void* pvData) override;
	bool	Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool	Get(const char* szName, void* pvData) override;
	bool	Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool	Get(CChars* pszName, void* pvData) override;
	bool	Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;

	bool	GetName(OIndex oi, CChars* pszName) override;
	bool	GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength) override;
	OIndex	GetIndex(const char* szName) override;
	OIndex	GetIndex(CChars* pszName) override;

	bool	Contains(OIndex oi) override;
	bool	HasRecord(OIndex oi) override;
	bool	Contains(const char* szName) override;
	bool	Contains(CChars* pszName) override;

	bool	Remove(OIndex oi) override;
	bool	Remove(const char* szName) override;
	bool	Remove(CChars* pszName) override;

	bool	Flush(void) override;
	bool	Flush(bool bClearCache) override;
	bool	IsWriteThrough(void) override;

	OIndex	StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	OIndex	IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	bool	HasIterationFailed(void) override;
	bool	StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;
	bool	NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;

	void	CountChanges(SWriteCounts* psCounts, lsize iCachedSize);

protected:
	bool			CheckActive(void);
	bool			LockOrDie(OIndex oi, ELockMode eMode);
	bool			FindAndLock(const char* szName, ELockMode eMode, OIndex* poi);
	void			Die(void);
	bool			CommitRecords(bool bGoOn);
	void			ClearRecords(void);
	void			ReleaseResources(void);
	bool			ReserveNewName(const char* szName);
	CWriteRecord*	GetRecord(OIndex oi);
	bool			PutRecord(OIndex oi, bool bRemoved, bool bReplacesStored, const char* szName, void* pvData, lsize uiDataSize);
	bool			RemoveRecord(OIndex oi);
	void			FreeRecords(void);
	bool			Exists(OIndex oi);
	OIndex			FindName(const char* szName);
	bool			GetCurrentName(OIndex oi, CChars* pszName);
	bool			GetDataSize(OIndex oi, lsize* puiDataSize);
	bool			SetData(OIndex oi, void* pvData, lsize uiDataSize);
	bool			AddLocked(OIndex oi, const char* szName, void* pvData, lsize uiDataSize);
	bool			SetLocked(OIndex oi, void* pvData, lsize uiDataSize);
	bool			RemoveLocked(OIndex oi);
	void			Finish(void);
};


#endif // __WRITE_TRANSACTION_H__

