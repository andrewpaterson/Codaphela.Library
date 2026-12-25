#ifndef __CODABASE_H__
#define __CODABASE_H__
#include "Killable.h"
#include "NamedIndexedData.h"
#include "DiskFile.h"
#include "DataConnection.h"
#include "Mutex.h"
#include "ConditionVariable.h"
#include "CodabaseVersions.h"
#include "LockManager.h"
#include "CommitThread.h"
#include "MapStringTemplate.h"
#include "ArrayInt64.h"
#include "ArrayTemplatePtr.h"


#define CODABASE_LOCK_FILE	"Codabase.lock"		//In the Codabase's directory, beside Primary and Backup.


class CWriteTransaction;
class CReadTransaction;


typedef CArrayTemplatePtr<CWriteTransaction> CArrayWriteTransaction;
typedef CArrayTemplatePtr<CReadTransaction> CArrayReadTransaction;


//A durable database of records kept by index and name, with transactions.
//Design page: Docs/libraries/baselib/codabase.md
class CCodabase : public CDataConnection, public CKillable
{
friend class CWriteTransaction;
friend class CReadTransaction;
friend class CCommitThread;
protected:
	//noinspection LockConsistency: used with mcMutex held, which a commit takes by LockWritten and lets go of only to write the files.
	CNamedIndexedData				mcNamedIndexedData;
	//noinspection LockConsistency: used with mcMutex held, but by EndBracketLocked, which has mbWriting hold back whatever would change the store.
	CDurableFileController			mcFileController;
	CLifeInit<CIndexedDataConfig>	mcIndexConfig;
	CLifeInit<CNamedIndexesConfig>	mcNamedConfig;
	CDiskFile						mcLockFile;			//Locked from Start to Kill, so nothing else starts on the directory.
	//noinspection LockConsistency: set once, by Start, before any other thread has the Codabase.
	bool							mbStarted;
	bool							mbControllerInitialised;
	CMutex							mcMutex;			//Held for each operation.  Even reads change the caches.
	//noinspection LockConsistency: waited on and woken with mcMutex held, which EndBracketLocked's callers lock.
	CConditionVariable				mcWritten;			//What LockWritten waits on.
	//noinspection LockConsistency: read and written with mcMutex held, as mcWritten.
	bool							mbWriting;			//A commit is writing the files, without mcMutex.  The store may be read and not changed.
	bool							mbWritesHeld;		//For a test: it waits before it writes them.
	bool							mbFailed;			//A commit failed part way.  No more writes until it is initialised and started again.
	//noinspection LockConsistency: as mcNamedIndexedData.
	CCodabaseVersions				mcVersions;			//Old versions for read transactions.
	//noinspection LockConsistency: as mcNamedIndexedData.
	int64							miCommitNumber;		//The last commit.  The commit in progress is miCommitNumber + 1.
	CArrayInt64						maiSnapshots;		//The snapshot of every open read transaction.
	CLockManager					mcLocks;
	CMapStringTemplate<int64>		mcReservedNames;	//Names being added by uncommitted write transactions, and which one.
	int64							miLastStartNumber;  //Write transactions are numbered from 1.  The session is 0, the oldest.
	CArrayWriteTransaction			mapcWriters;	//Every write transaction that has not been killed.
	CArrayReadTransaction			mapcReaders;	//And every read transaction.
	CMutex							mcSessionMutex;		//Guards the session's and the direct calls' fields.  Never held through a call.
	CConditionVariable				mcSessionFinished;	//What an Open waits on.
	CConditionVariable				mcDirectCallEnded;	//What a direct call waits on while another is under way.
	//noinspection LockConsistency: it locks its own mutex over its fields.
	CCommitThread					mcCommitThread;		//Commits what the session has sealed (StartCommit).
	CWriteTransaction*				mpcSession;
	int								miSessionThread;
	bool							mbDirectCall;		//A direct call is under way.  They run one at a time.
	bool							mbIterationRefused;	//A direct call of the index iteration was refused, which ended it.
	int								miDirectCallThread;	//The thread that makes it.
	int								miDirectCallsWaiting;
	int								miOpensWaiting;

public:
	void	Init(const char* szDirectory, EDurableSync eSync, CLifeInit<CIndexedDataConfig> cIndexConfig, CLifeInit<CNamedIndexesConfig> cNamedConfig);
	bool	Start(void);
	void	Kill(void) override;

	bool	Open(void);
	bool	Close(void);

	CWriteTransaction*	BeginWriteTransaction(void);
	CReadTransaction*	BeginReadTransaction(void);
	CLockManager*		GetLockManager(void);
	bool				IsFailed(void);
	void				StopCommitAfter(size uiSteps);
	void				HoldStartedCommits(bool bHold);
	void				HoldWrites(bool bHold);
	bool				IsWriting(void);
	lsize				NumVersions(void);
	uint32				NumUnread(void);

	bool	ValidateConfigInitialised(void);
	bool	ValidateConfigKilled(void);
	bool	ValidateIdentifiers(void);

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
	bool	CommitSoFar(void) override;
	bool	StartCommit(void) override;
	ECommitProgress	CommitProgress(void) override;
	lsize	UncommittedBytes(void) override;
	void	SetWorldState(EWorldState eWorldState) override;

	int64	NumIndices(void);
	//While a session is open the cached counts include the objects and names it has added (not ones it changed).
	int64	NumIndicesCached(void);
	int64	NumDataCached(void);
	int64	NumDataCached(lsize iSize);
	int64	NumNames(void);
	int64	NumNamesCached(void);

	void	Dump(void);

	//Each iteration call is locked, but an iteration may miss or see changes other threads make between its calls.
	OIndex	StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	OIndex	IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	bool	HasIterationFailed(void) override;
	OIndex	NextStoredIndex(SIndexTreeFileIterator* psIterator) override;
	bool	StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;
	bool	NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;

protected:
	void		AbandonStart(void);
	bool		LockDirectory(void);
	int64		NumSessionNewIndicesLocked(void);
	void		KillTreeObjects(CLifeInit<CIndexTreeDataOrderer> cOrderer, CLifeInit<CIndexTreeEvictionStrategy> cStrategy);

	//Used by the transactions.  Each takes the locks it needs.
	bool		StoredGet(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);
	bool		StoredGet(OIndex oi, void* pvData);
	bool		StoredContains(OIndex oi);
	bool		ContainsInside(OIndex oi, bool bLock);
	bool		StoredGetName(OIndex oi, CChars* pszName);
	OIndex		StoredGetIndex(const char* szName);
	bool		StoredIndices(CArrayOIndex* paoi);
	bool		StoredNames(CArrayChars* paszNames);

	bool		SnapshotGet(int64 iSnapshot, OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize, bool bAllData);
	bool		SnapshotContains(int64 iSnapshot, OIndex oi);
	bool		SnapshotGetName(int64 iSnapshot, OIndex oi, CChars* pszName);
	OIndex		SnapshotGetIndex(int64 iSnapshot, const char* szName);
	bool		SnapshotIndices(int64 iSnapshot, CArrayOIndex* paoi);
	bool		SnapshotNames(int64 iSnapshot, CArrayChars* paszNames);
	void		EndRead(CReadTransaction* pcTransaction);
	void		DetachTransactions(void);

	ELockResult	LockObject(int64 iTransaction, OIndex oi, ELockMode eMode);
	void		ReleaseLocks(int64 iTransaction, CArrayOIndex* paoiLocked);
	void		ReleaseLock(int64 iTransaction, OIndex oi);
	bool		ReserveName(const char* szName, CWriteTransaction* pcTransaction);
	void		ReleaseNames(CArrayChars* paszNames, CArrayChars* paszKept, int64 iTransaction);
	bool		CommitWriteSet(CMapBlock* pcRecords);
	void		RemoveWriter(CWriteTransaction* pcTransaction);

	bool		CommitLocked(void);
	bool		EndBracketLocked(void);
	void		LockWritten(void);
	bool		ApplyLocked(CMapBlock* pcRecords, bool bRemovals);
	bool		BeginDirectCall(void);
	void		EndDirectCall(void);
	bool		RefusedDirectCall(const char* szMethod);
	void		SetIterationRefused(bool bRefused);
	void		LockOwners(CArrayLockOwner* pasOwners);
	void		LockWaiting(void);
	static void	LockWaiting(void* pvCodabase);
	bool		NeedsSession(const char* szMethod);
	bool		IsStarted(const char* szMethod);
	bool		HasWriterOnThisThread(void);
	bool		WouldWaitForThisThread(int64 iTransaction, OIndex oi, ELockMode eMode);
	void		RemoveOldVersions(void);
	bool		SnapshotGetLocked(int64 iSnapshot, OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize, bool bAllData);
	bool		SnapshotContainsLocked(int64 iSnapshot, OIndex oi);
	OIndex		SnapshotGetIndexLocked(int64 iSnapshot, const char* szName);
};


#endif // __CODABASE_H__

