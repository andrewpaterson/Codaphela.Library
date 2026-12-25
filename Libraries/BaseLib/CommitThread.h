#ifndef __COMMIT_THREAD_H__
#define __COMMIT_THREAD_H__
#include "Mutex.h"
#include "ConditionVariable.h"
#include "NativeThread.h"
#include "ThreadRole.h"
#include "MapBlock.h"


class CCodabase;
//noinspection LargeClass: most of its functions are CDataConnection's, a form for each way to name a record; its changes are a CWriteSet's.
class CWriteTransaction;


THREAD_NAME(Commit);	//The thread writing a Codabase's sealed commits, CCommitThread::mcThread.


//How far the commit of a session's sealed set is.
enum ESealedCommit
{
	SC_None,
	SC_Asked,
	SC_Committing,
	SC_Committed,
	SC_Failed
};


//Commits a Codabase's direct session's sealed set on a thread of its own.
//Design page: Docs/libraries/baselib/codabase.md
class CCommitThread
{
protected:
	CCodabase*			mpcCodabase;
	THREAD_ROLE(Commit);
	CNativeThread		mcThread;
	CMutex				mcMutex;		//Over the fields below, and over which locks and names each of the session's sets has.
	CConditionVariable	mcChanged;		//meSealed or mbStop has changed.
	ESealedCommit		meSealed;
	CWriteTransaction*	mpcSession;		//Whose sealed set it is, while there is one.
	//noinspection LockConsistency: Run reads it while it commits, when nothing changes it: Take clears it once the commit has ended, and Commit waits for that.
	CMapBlock*			mpcRecords;		//The sealed set's changes.
	int32				miHolds;		//Not 0 from Commit until the sealed set's locks and names are let go of.  Atomic.
	bool				mbHeld;			//The next commit isn't begun until it is false, for a test.
	bool				mbStop;

public:
	void			Init(CCodabase* pcCodabase);
	void			Kill(void);
	bool			Start(void);
	void			Stop(void);

	void			Commit(CWriteTransaction* pcSession, CMapBlock* pcRecords);
	ESealedCommit	Take(void);
	THREAD_WAITS(Commit);
	void			Wait(void);

	void			Hold(bool bHold);

	bool			HoldsResources(void);
	void			Lock(void);
	void			Unlock(void);

protected:
	static void		Run(void* pvCommitThread);
	void			Run(void);
};


#endif // __COMMIT_THREAD_H__

