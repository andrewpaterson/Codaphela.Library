#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/LockManager.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/WriteTransaction.h"
#include "BaseLib/ReadTransaction.h"
#include "TestLib/Assert.h"
#include "TestTransactionHelper.h"


#define CONCURRENCY_DIR	"Output" _FS_ "TransactionConcurrency"
#define CONCURRENCY_STACK		0x2000	//The HCP65's thread stacks: a transaction's
#define CONCURRENCY_BANK_STACK	0x1C00	//commit needs about 6KB, more than the 3KB default; the bank's six threads
										//share bank 0 with main's stack, so 7KB each.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillConcurrencyCodabase(CCodabase* pcDatabase)
{
	CFileUtil	cFileUtil;

	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(CONCURRENCY_DIR));
}


struct SLockWaiter
{
	CLockManager*		pcLocks;
	//noinspection LockConsistency: a CTestStage has a lock of its own.
	CTestStage			cStage;
	ELockResult			eResult;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LockWaiter(void* pvData)
{
	SLockWaiter*	psWaiter;

	psWaiter = (SLockWaiter*)pvData;
	psWaiter->cStage.Set(1);
	psWaiter->eResult = psWaiter->pcLocks->Lock(1, 100LL, LM_Exclusive);
	psWaiter->cStage.Set(2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLockManagerRules(void)
{
	CLockManager	cLocks;
	CNativeThread	cThread;
	SLockWaiter		sWaiter;
	CArrayOIndex	aoiLocked;

	AssertTrue(CLockManager::IsCompatible(LM_Shared, LM_Shared));
	AssertTrue(CLockManager::IsCompatible(LM_Shared, LM_Update));
	AssertTrue(CLockManager::IsCompatible(LM_Update, LM_Shared));
	AssertFalse(CLockManager::IsCompatible(LM_Update, LM_Update));
	AssertFalse(CLockManager::IsCompatible(LM_Shared, LM_Exclusive));
	AssertFalse(CLockManager::IsCompatible(LM_Exclusive, LM_Shared));
	AssertFalse(CLockManager::IsCompatible(LM_Update, LM_Exclusive));

	cLocks.Init();

	//Shared locks are shared.  A younger transaction that conflicts dies.
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Shared));
	AssertInt(LR_Granted, cLocks.Lock(6, 100LL, LM_Shared));
	AssertInt(LR_Died, cLocks.Lock(7, 100LL, LM_Exclusive));
	AssertInt(LM_None, cLocks.GetMode(7, 100LL));

	//Only one update lock.  Holding a stronger lock grants a weaker one.
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Update));
	AssertInt(LM_Update, cLocks.GetMode(5, 100LL));
	AssertInt(LR_Died, cLocks.Lock(8, 100LL, LM_Update));
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Shared));
	AssertInt(LM_Update, cLocks.GetMode(5, 100LL));

	//An upgrade only conflicts with the other holders.
	cLocks.ReleaseAll(6);
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Exclusive));
	AssertInt(LM_Exclusive, cLocks.GetMode(5, 100LL));
	cLocks.ReleaseAll(5);
	AssertSize(0, cLocks.NumLocked());

	//An older transaction waits.  A younger one behind a waiting writer dies even though it could share with the holder.
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Shared));
	sWaiter.pcLocks = &cLocks;
	sWaiter.cStage.Init();
	cThread.Init();
	AssertTrue(cThread.Start(LockWaiter, &sWaiter, CONCURRENCY_STACK));
	sWaiter.cStage.WaitFor(1);
	ThreadSleep(50);
	AssertInt(1, sWaiter.cStage.Get());
	AssertInt(LR_Died, cLocks.Lock(3, 100LL, LM_Shared));
	cLocks.ReleaseAll(5);
	cThread.Join();
	cThread.Kill();
	AssertInt(2, sWaiter.cStage.Get());
	AssertInt(LR_Granted, sWaiter.eResult);
	AssertInt(LM_Exclusive, cLocks.GetMode(1, 100LL));
	sWaiter.cStage.Kill();
	cLocks.ReleaseAll(1);
	AssertSize(0, cLocks.NumLocked());

	//Release only frees the objects it is given.
	AssertInt(LR_Granted, cLocks.Lock(9, 200LL, LM_Shared));
	AssertInt(LR_Granted, cLocks.Lock(9, 201LL, LM_Exclusive));
	AssertInt(LR_Granted, cLocks.Lock(9, 202LL, LM_Update));
	aoiLocked.Init();
	aoiLocked.Add(200LL);
	aoiLocked.Add(201LL);
	cLocks.Release(9, &aoiLocked);
	aoiLocked.Kill();
	AssertSize(1, cLocks.NumLocked());
	AssertInt(LM_None, cLocks.GetMode(9, 200LL));
	AssertInt(LM_Update, cLocks.GetMode(9, 202LL));
	cLocks.ReleaseAll(9);
	AssertSize(0, cLocks.NumLocked());

	cLocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDie(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcOlder;
	CWriteTransaction*	pcYounger;
	CWriteTransaction*	pcYoungest;
	char				szOlder[] = "Older";
	char				szYounger[] = "Younger";
	char				szResult[256];
	int64				iStartNumber;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);

	//Transactions that do not conflict both commit.
	pcOlder = pcDatabase->BeginWriteTransaction();
	pcYounger = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcOlder->GetStartNumber() < pcYounger->GetStartNumber());
	AssertTrue(pcOlder->Set(1LL, szOlder, strlen(szOlder) + 1));
	AssertTrue(pcYounger->Set(2LL, szYounger, strlen(szYounger) + 1));
	AssertTrue(pcYounger->Commit());
	AssertTrue(pcOlder->Commit());
	SafeKill(pcOlder);
	SafeKill(pcYounger);
	AssertStoredString(pcDatabase, 1LL, szOlder);
	AssertStoredString(pcDatabase, 2LL, szYounger);

	//Readers share.  A younger transaction that conflicts with an older one dies and loses its changes.
	pcOlder = pcDatabase->BeginWriteTransaction();
	pcYounger = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcOlder->Get(1LL, szResult));
	AssertTrue(pcYounger->Get(1LL, szResult));
	AssertTrue(pcYounger->Set(2LL, szOlder, strlen(szOlder) + 1));
	AssertFalse(pcYounger->Set(1LL, szYounger, strlen(szYounger) + 1));
	AssertTrue(pcYounger->HasDied());
	AssertFalse(pcYounger->IsActive());
	AssertFalse(pcYounger->Get(1LL, szResult));
	AssertFalse(pcYounger->Commit());

	//Restarting keeps the start number.  Once the older one has committed the restarted one succeeds.
	iStartNumber = pcYounger->GetStartNumber();
	AssertTrue(pcOlder->Set(1LL, szOlder, strlen(szOlder) + 1));
	AssertTrue(pcOlder->Commit());
	AssertTrue(pcYounger->Restart());
	AssertLong(iStartNumber, pcYounger->GetStartNumber());
	pcYoungest = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcYoungest->Get(2LL, szResult));
	AssertTrue(pcYounger->Set(1LL, szYounger, strlen(szYounger) + 1));
	AssertTrue(pcYounger->Commit());
	SafeKill(pcYoungest);
	SafeKill(pcOlder);
	SafeKill(pcYounger);
	AssertStoredString(pcDatabase, 1LL, szYounger);
	AssertStoredString(pcDatabase, 2LL, szYounger);

	//An update lock lets readers in but not another updater.
	pcOlder = pcDatabase->BeginWriteTransaction();
	pcYounger = pcDatabase->BeginWriteTransaction();
	pcYoungest = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcOlder->Lock(1LL, LM_Update));
	AssertTrue(pcYounger->Get(1LL, szResult));
	AssertFalse(pcYoungest->Lock(1LL, LM_Update));
	AssertTrue(pcYoungest->HasDied());
	pcOlder->Abort();
	pcYounger->Abort();
	SafeKill(pcOlder);
	SafeKill(pcYounger);
	SafeKill(pcYoungest);

	KillConcurrencyCodabase(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyNames(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcFirst;
	CWriteTransaction*	pcSecond;
	SLogConfig			sLogConfig;
	char				szFirst[] = "First";
	char				szSecond[] = "Second";

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);

	//The second transaction to add a name fails straight away.  It does not die and does not wait.
	pcFirst = pcDatabase->BeginWriteTransaction();
	pcSecond = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcFirst->Add(5LL, "Epsilon", szFirst, strlen(szFirst) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcSecond->Add(6LL, "Epsilon", szSecond, strlen(szSecond) + 1));
	AssertFalse(pcSecond->Add(7LL, "Alpha", szSecond, strlen(szSecond) + 1));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcSecond->HasDied());
	AssertTrue(pcSecond->IsActive());

	//Once the first aborts the name is free.
	pcFirst->Abort();
	AssertTrue(pcSecond->Add(6LL, "Epsilon", szSecond, strlen(szSecond) + 1));
	AssertTrue(pcSecond->Commit());
	SafeKill(pcFirst);
	SafeKill(pcSecond);
	AssertLong(6LL, pcDatabase->GetIndex("Epsilon"));
	AssertFalse(pcDatabase->Contains(5LL));

	KillConcurrencyCodabase(pcDatabase);
}


struct SConcurrencyThread
{
	CCodabase*			pcDatabase;
	CTestStage			cStage;
	bool				bResult;
	bool				bDied;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a test's thread, its steps written out in their order as the test's own are.
void OlderTransactionThread(void* pvData)
{
	SConcurrencyThread*	psData;
	CWriteTransaction*	pcTransaction;
	char				szOlder[] = "Older";

	//Begun before the main thread's transaction, so it is older and waits for it.
	psData = (SConcurrencyThread*)pvData;
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->cStage.Set(1);
	psData->cStage.WaitFor(2);
	psData->bResult = pcTransaction->Set(1LL, szOlder, strlen(szOlder) + 1);
	psData->bResult = psData->bResult && pcTransaction->Commit();
	SafeKill(pcTransaction);
	psData->cStage.Set(3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyOlderWaits(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcYounger;
	CNativeThread		cThread;
	SConcurrencyThread	sData;
	char				szYounger[] = "Younger";

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);

	sData.pcDatabase = pcDatabase;
	sData.cStage.Init();
	cThread.Init();
	AssertTrue(cThread.Start(OlderTransactionThread, &sData, CONCURRENCY_STACK));
	sData.cStage.WaitFor(1);

	pcYounger = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcYounger->Set(1LL, szYounger, strlen(szYounger) + 1));
	sData.cStage.Set(2);
	ThreadSleep(50);
	AssertInt(2, sData.cStage.Get());

	//The older transaction was waiting for this one.  It goes on once this one commits.
	AssertTrue(pcYounger->Commit());
	SafeKill(pcYounger);
	cThread.Join();
	cThread.Kill();
	AssertInt(3, sData.cStage.Get());
	AssertTrue(sData.bResult);
	AssertStoredString(pcDatabase, 1LL, "Older");
	sData.cStage.Kill();

	KillConcurrencyCodabase(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void HoldingTransactionThread(void* pvData)
{
	SConcurrencyThread*	psData;
	CWriteTransaction*	pcTransaction;
	char				szHeld[] = "Held";

	psData = (SConcurrencyThread*)pvData;
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->bResult = pcTransaction->Set(1LL, szHeld, strlen(szHeld) + 1);
	psData->cStage.Set(1);
	ThreadSleep(100);
	psData->cStage.Set(2);
	psData->bResult = psData->bResult && pcTransaction->Commit();
	SafeKill(pcTransaction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void YoungerThanSessionThread(void* pvData)
{
	SConcurrencyThread*	psData;
	CWriteTransaction*	pcTransaction;
	char				szResult[256];

	psData = (SConcurrencyThread*)pvData;
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->bResult = pcTransaction->Get(1LL, szResult);
	psData->bDied = pcTransaction->HasDied();
	SafeKill(pcTransaction);
	psData->cStage.Set(1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencySession(void)
{
	CCodabase*			pcDatabase;
	CNativeThread		cThread;
	SConcurrencyThread	sData;
	char				szSession[] = "Session";

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);

	//The session is always the oldest.  It waits for a transaction that has the object it wants.
	sData.pcDatabase = pcDatabase;
	sData.cStage.Init();
	cThread.Init();
	AssertTrue(cThread.Start(HoldingTransactionThread, &sData, CONCURRENCY_STACK));
	sData.cStage.WaitFor(1);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Set(1LL, szSession, strlen(szSession) + 1));
	AssertInt(2, sData.cStage.Get());
	AssertTrue(pcDatabase->Close());
	cThread.Join();
	cThread.Kill();
	AssertTrue(sData.bResult);
	AssertStoredString(pcDatabase, 1LL, szSession);
	sData.cStage.Kill();

	//A transaction that wants an object the session has dies.
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Set(1LL, szSession, strlen(szSession) + 1));
	sData.cStage.Init();
	sData.bDied = false;
	cThread.Init();
	AssertTrue(cThread.Start(YoungerThanSessionThread, &sData, CONCURRENCY_STACK));
	cThread.Join();
	cThread.Kill();
	AssertFalse(sData.bResult);
	AssertTrue(sData.bDied);
	AssertTrue(pcDatabase->Close());
	sData.cStage.Kill();

	KillConcurrencyCodabase(pcDatabase);
}


#define BANK_ACCOUNTS			8
#define BANK_START_BALANCE		1000
#define BANK_TELLERS			4
#define BANK_TRANSFERS			150
#define BANK_AUDITORS			2


struct SBankThread
{
	CCodabase*			pcDatabase;
	CTestStage*			pcTellersFinished;
	int					iSeed;
	int					iCommitted;
	int					iDeaths;
	int					iWrongTotals;
	int					iAudits;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void BankTeller(void* pvData)
{
	SBankThread*		psData;
	CWriteTransaction*	pcTransaction;
	int					i;
	int					iFrom;
	int					iTo;
	int					iAmount;
	int					iFromBalance;
	int					iToBalance;
	bool				bResult;
	uint32				uiRandom;

	psData = (SBankThread*)pvData;
	uiRandom = (uint32)psData->iSeed;
	for (i = 0; i < BANK_TRANSFERS; i++)
	{
		uiRandom = uiRandom * 1103515245u + 12345u;
		iFrom = (int)((uiRandom >> 16) % BANK_ACCOUNTS);
		uiRandom = uiRandom * 1103515245u + 12345u;
		iTo = (int)((uiRandom >> 16) % BANK_ACCOUNTS);
		uiRandom = uiRandom * 1103515245u + 12345u;
		iAmount = (int)((uiRandom >> 16) % 50);
		if (iFrom == iTo)
		{
			continue;
		}

		//A transaction that dies is restarted until it commits.
		pcTransaction = psData->pcDatabase->BeginWriteTransaction();
		for (;;)
		{
			bResult = pcTransaction->Get((OIndex)(iFrom + 1), &iFromBalance);
			bResult = bResult && pcTransaction->Get((OIndex)(iTo + 1), &iToBalance);
			if (bResult)
			{
				iFromBalance -= iAmount;
				iToBalance += iAmount;
				bResult = pcTransaction->Set((OIndex)(iFrom + 1), &iFromBalance, sizeof(int));
				bResult = bResult && pcTransaction->Set((OIndex)(iTo + 1), &iToBalance, sizeof(int));
				bResult = bResult && pcTransaction->Commit();
			}
			if (bResult)
			{
				psData->iCommitted++;
				break;
			}
			if (!pcTransaction->HasDied())
			{
				break;
			}
			psData->iDeaths++;
			pcTransaction->Restart();
			ThreadYield();
		}
		SafeKill(pcTransaction);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void BankAuditor(void* pvData)
{
	SBankThread*		psData;
	CReadTransaction*	pcRead;
	int					i;
	int					iBalance;
	int					iTotal;

	//Every snapshot must hold all the money, however the transfers interleave.
	psData = (SBankThread*)pvData;
	do
	{
		pcRead = psData->pcDatabase->BeginReadTransaction();
		iTotal = 0;
		for (i = 0; i < BANK_ACCOUNTS; i++)
		{
			iBalance = 0;
			pcRead->Get((OIndex)(i + 1), &iBalance);
			iTotal += iBalance;
			ThreadYield();
		}
		SafeKill(pcRead);
		if (iTotal != BANK_ACCOUNTS * BANK_START_BALANCE)
		{
			psData->iWrongTotals++;
		}
		psData->iAudits++;
	}
	while (psData->pcTellersFinished->Get() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyBank(void)
{
	CCodabase*			pcDatabase;
	CFileUtil			cFileUtil;
	CWriteTransaction*	pcTransaction;
	CNativeThread		acTellers[BANK_TELLERS];
	CNativeThread		acAuditors[BANK_AUDITORS];
	SBankThread			asTellers[BANK_TELLERS];
	SBankThread			asAuditors[BANK_AUDITORS];
	CTestStage			cTellersFinished;
	int					i;
	int					iBalance;
	int					iTotal;
	int					iCommitted;

	cFileUtil.RemoveDir(CONCURRENCY_DIR);
	pcDatabase = CCodabaseFactory::Create(CONCURRENCY_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	iBalance = BANK_START_BALANCE;
	for (i = 0; i < BANK_ACCOUNTS; i++)
	{
		AssertTrue(pcTransaction->Add((OIndex)(i + 1), &iBalance, sizeof(int)));
	}
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);

	cTellersFinished.Init();
	for (i = 0; i < BANK_AUDITORS; i++)
	{
		memset(&asAuditors[i], 0, sizeof(SBankThread));
		asAuditors[i].pcDatabase = pcDatabase;
		asAuditors[i].pcTellersFinished = &cTellersFinished;
		acAuditors[i].Init();
		AssertTrue(acAuditors[i].Start(BankAuditor, &asAuditors[i], CONCURRENCY_BANK_STACK));
	}
	for (i = 0; i < BANK_TELLERS; i++)
	{
		memset(&asTellers[i], 0, sizeof(SBankThread));
		asTellers[i].pcDatabase = pcDatabase;
		asTellers[i].iSeed = i * 7919 + 1;
		acTellers[i].Init();
		AssertTrue(acTellers[i].Start(BankTeller, &asTellers[i], CONCURRENCY_BANK_STACK));
	}

	iCommitted = 0;
	for (i = 0; i < BANK_TELLERS; i++)
	{
		acTellers[i].Join();
		acTellers[i].Kill();
		iCommitted += asTellers[i].iCommitted;
	}
	cTellersFinished.Set(1);
	for (i = 0; i < BANK_AUDITORS; i++)
	{
		acAuditors[i].Join();
		acAuditors[i].Kill();
		AssertInt(0, asAuditors[i].iWrongTotals);
		AssertTrue(asAuditors[i].iAudits > 0);
	}
	cTellersFinished.Kill();
	AssertTrue(iCommitted > 0);

	//No money was made or lost.
	iTotal = 0;
	for (i = 0; i < BANK_ACCOUNTS; i++)
	{
		iBalance = 0;
		AssertTrue(pcDatabase->Get((OIndex)(i + 1), &iBalance));
		iTotal += iBalance;
	}
	AssertInt(BANK_ACCOUNTS * BANK_START_BALANCE, iTotal);
	AssertLSize(0, pcDatabase->NumVersions());

	KillConcurrencyCodabase(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void OpenSessionThread(void* pvData)
{
	SConcurrencyThread*	psData;

	psData = (SConcurrencyThread*)pvData;
	psData->bResult = psData->pcDatabase->Open();
	psData->cStage.Set(1);
	psData->cStage.WaitFor(2);
	psData->bResult = psData->bResult && psData->pcDatabase->Close();
}


//////////////////////////////////////////////////////////////////////////
//
// A thread never waits for a lock that a transaction of its own has: it couldn't
// let go of it.  The call that would is refused, and can be made again once the
// other transaction has ended.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyOneThread(void)
{
	CCodabase*				pcDatabase;
	CWriteTransaction*		pcOlder;
	CWriteTransaction*		pcYounger;
	CNativeThread			cThread;
	SConcurrencyThread		sData;
	char					szOlder[] = "Older";
	char					szYounger[] = "Younger";
	char					szDirect[] = "Direct";
	char					szResult[256];
	SLogConfig				sLogConfig;
	SIndexTreeFileIterator	sIter;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);

	pcOlder = pcDatabase->BeginWriteTransaction();
	pcYounger = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcYounger->Set(1LL, szYounger, strlen(szYounger) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcOlder->Set(1LL, szOlder, strlen(szOlder) + 1));
	AssertFalse(pcOlder->Get(1LL, szResult));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcOlder->IsActive());
	AssertFalse(pcOlder->HasDied());
	AssertTrue(pcYounger->Commit());
	AssertTrue(pcOlder->Get(1LL, szResult));
	AssertString(szYounger, szResult);
	AssertTrue(pcOlder->Set(1LL, szOlder, strlen(szOlder) + 1));
	AssertTrue(pcOlder->Commit());
	//noinspection DuplicatedCode: a test's steps read as the case they check.
	SafeKill(pcOlder);
	SafeKill(pcYounger);
	AssertStoredString(pcDatabase, 1LL, szOlder);

	//A direct call uses the session, which another thread opened.
	sData.pcDatabase = pcDatabase;
	sData.cStage.Init();
	cThread.Init();
	AssertTrue(cThread.Start(OpenSessionThread, &sData, CONCURRENCY_STACK));
	sData.cStage.WaitFor(1);
	pcYounger = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcYounger->Set(1LL, szYounger, strlen(szYounger) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Set(1LL, szDirect, strlen(szDirect) + 1));
	AssertLong(INVALID_O_INDEX, pcDatabase->StartIndexIteration(&sIter, NULL, NULL, 0));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcDatabase->HasIterationFailed());
	AssertTrue(pcYounger->Commit());
	SafeKill(pcYounger);
	AssertLong(1LL, pcDatabase->StartIndexIteration(&sIter, NULL, NULL, 0));
	AssertFalse(pcDatabase->HasIterationFailed());
	AssertTrue(pcDatabase->Set(1LL, szDirect, strlen(szDirect) + 1));
	sData.cStage.Set(2);
	cThread.Join();
	cThread.Kill();
	AssertTrue(sData.bResult);
	sData.cStage.Kill();
	AssertStoredString(pcDatabase, 1LL, szDirect);

	KillConcurrencyCodabase(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits until transaction iTransaction waits for a lock (0 is the direct
// session).  False if it doesn't within about five seconds.
//
//////////////////////////////////////////////////////////////////////////
bool WaitForLockWaiter(CLockManager* pcLocks, int64 iTransaction)
{
	CArrayInt64	aiWaitedFor;
	int			i;
	bool		bWaits;

	bWaits = false;
	for (i = 0; (i < 5000) && !bWaits; i++)
	{
		aiWaitedFor.Init();
		pcLocks->WaitedFor(iTransaction, &aiWaitedFor);
		bWaits = aiWaitedFor.NumElements() > 0;
		aiWaitedFor.Kill();
		if (!bWaits)
		{
			ThreadSleep(1);
		}
	}
	return bWaits;
}


static bool	gbLockRequesterAbandoned = false;


struct SLockRequester
{
	CLockManager*		pcLocks;
	int64				iTransaction;
	OIndex				oi;
	ELockMode			eMode;
	CTestStage			cStage;
	ELockResult			eResult;
	CNativeThread		cThread;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LockRequester(void* pvData)
{
	SLockRequester*	psRequester;

	psRequester = (SLockRequester*)pvData;
	psRequester->eResult = psRequester->pcLocks->Lock(psRequester->iTransaction, psRequester->oi, psRequester->eMode);
	psRequester->cStage.Set(1);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts a thread that asks for a lock, and waits until it waits for it.
//
//////////////////////////////////////////////////////////////////////////
void LockRequesterStart(SLockRequester* psRequester, CLockManager* pcLocks, int64 iTransaction, OIndex oi, ELockMode eMode)
{
	psRequester->pcLocks = pcLocks;
	psRequester->iTransaction = iTransaction;
	psRequester->oi = oi;
	psRequester->eMode = eMode;
	psRequester->eResult = LR_Died;
	psRequester->cStage.Init();
	psRequester->cThread.Init();
	AssertTrue(psRequester->cThread.Start(LockRequester, psRequester, CONCURRENCY_STACK));
	AssertTrue(WaitForLockWaiter(pcLocks, iTransaction));
	AssertInt(0, psRequester->cStage.Get());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LockRequesterEnd(SLockRequester* psRequester, ELockResult eExpected)
{
	int64	iTransaction;

	psRequester->cStage.WaitFor(1);
	AssertInt(1, psRequester->cStage.Get());
	if (psRequester->cStage.Get() < 1)
	{
		//It still waits, which the test didn't expect.  With every lock released nothing is left to wait for.
		for (iTransaction = 0; iTransaction < 10; iTransaction++)
		{
			psRequester->pcLocks->ReleaseAll(iTransaction);
		}
		psRequester->cStage.WaitFor(1);
	}
	if (psRequester->cStage.Get() < 1)
	{
		//Its thread can't be joined, nor what it uses freed.
		psRequester->cThread.Detach();
		gbLockRequesterAbandoned = true;
		return;
	}
	psRequester->cThread.Join();
	psRequester->cThread.Kill();
	psRequester->cStage.Kill();
	AssertInt(eExpected, psRequester->eResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertWaitedFor(CLockManager* pcLocks, int64 iTransaction, const char* szExpected)
{
	CArrayInt64	aiWaitedFor;
	CChars		sz;
	size		i;

	aiWaitedFor.Init();
	pcLocks->WaitedFor(iTransaction, &aiWaitedFor);
	aiWaitedFor.QuickSort();
	sz.Init();
	for (i = 0; i < aiWaitedFor.NumElements(); i++)
	{
		if (i > 0)
		{
			sz.Append(' ');
		}
		sz.Append(aiWaitedFor.GetValue(i));
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
	aiWaitedFor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CountLockWait(void* pvContext)
{
	CTestStage*	pcCalls;

	pcCalls = (CTestStage*)pvContext;
	pcCalls->Set(pcCalls->Get() + 1);
}


#define LOCK_OWNER_THREAD	(-2)	//No thread's number.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddLockOwner(CArrayLockOwner* pasOwners, int64 iTransaction, int iThread)
{
	SLockOwner	sOwner;

	sOwner.iTransaction = iTransaction;
	sOwner.iThread = iThread;
	pasOwners->Add(&sOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// Who waits for whom, as the lock manager lists it by itself, and a
// waiting request refused.
//
//////////////////////////////////////////////////////////////////////////
void TestLockManagerWaitedFor(void)
{
	static CLockManager		cLocks;		//Static, as a thread that had to be abandoned goes on using them.
	static SLockRequester	sFirst;
	static SLockRequester	sSecond;
	static SLockRequester	sThird;
	static CTestStage		cCalls;
	CArrayLockOwner			asOwners;

	//It is told of each request that has to wait, and of no other.
	cCalls.Init();
	cLocks.Init(CountLockWait, &cCalls);

	//None: nothing waits.
	AssertInt(LR_Granted, cLocks.Lock(5, 100LL, LM_Exclusive));
	AssertInt(LR_Granted, cLocks.Lock(3, 200LL, LM_Exclusive));
	AssertWaitedFor(&cLocks, 5, "");
	AssertWaitedFor(&cLocks, 3, "");
	AssertWaitedFor(&cLocks, 9, "");
	AssertInt(0, cCalls.Get());

	//One step: 3 waits for 5, which has record 100.
	LockRequesterStart(&sFirst, &cLocks, 3, 100LL, LM_Exclusive);
	AssertWaitedFor(&cLocks, 3, "5");
	AssertWaitedFor(&cLocks, 5, "");
	AssertInt(1, cCalls.Get());

	//Several steps: 1 waits for 3, which has record 200, and so for 5.
	LockRequesterStart(&sSecond, &cLocks, 1, 200LL, LM_Exclusive);
	AssertWaitedFor(&cLocks, 1, "3 5");
	AssertWaitedFor(&cLocks, 3, "5");
	AssertInt(2, cCalls.Get());

	//A waiter waits for the waiters ahead of it that it can't share with, as well as for the holders.
	LockRequesterStart(&sThird, &cLocks, 0, 200LL, LM_Shared);
	AssertWaitedFor(&cLocks, 0, "1 3 5");
	AssertInt(3, cCalls.Get());

	//The threads that began them are made up: no request is made on one.
	asOwners.Init();
	AddLockOwner(&asOwners, 9, LOCK_OWNER_THREAD);
	AssertFalse(cLocks.WaitsForThread(0, LOCK_OWNER_THREAD, &asOwners));
	AssertFalse(cLocks.WaitsForThread(5, LOCK_OWNER_THREAD, &asOwners));
	AssertFalse(cLocks.RefuseIfWaitsForThread(0, LOCK_OWNER_THREAD, &asOwners));
	AddLockOwner(&asOwners, 5, LOCK_OWNER_THREAD);
	AssertTrue(cLocks.WaitsForThread(0, LOCK_OWNER_THREAD, &asOwners));
	AssertTrue(cLocks.WaitsForThread(3, LOCK_OWNER_THREAD, &asOwners));
	AssertFalse(cLocks.WaitsForThread(0, LOCK_OWNER_THREAD - 1, &asOwners));
	AssertFalse(cLocks.WaitsForThread(5, LOCK_OWNER_THREAD, &asOwners));
	AssertFalse(cLocks.WaitsForThread(7, LOCK_OWNER_THREAD, &asOwners));
	AssertInt(0, sThird.cStage.Get());

	//A waiting request refused: its Lock returns, and it waits for nothing.  The others wait on.
	AssertTrue(cLocks.RefuseIfWaitsForThread(1, LOCK_OWNER_THREAD, &asOwners));
	LockRequesterEnd(&sSecond, LR_Refused);
	AssertWaitedFor(&cLocks, 1, "");
	AssertInt(LM_None, cLocks.GetMode(1, 200LL));
	AssertWaitedFor(&cLocks, 0, "3 5");
	AssertInt(0, sThird.cStage.Get());
	AssertInt(0, sFirst.cStage.Get());
	asOwners.Kill();

	cLocks.ReleaseAll(5);
	LockRequesterEnd(&sFirst, LR_Granted);
	AssertWaitedFor(&cLocks, 0, "3");
	cLocks.ReleaseAll(3);
	LockRequesterEnd(&sThird, LR_Granted);
	AssertWaitedFor(&cLocks, 0, "");
	cLocks.ReleaseAll(0);
	AssertSize(0, cLocks.NumLocked());

	//The request behind a refused one goes on: 2 shares record 300 with its holder and waited only for 4's request
	//ahead of it.
	AssertInt(LR_Granted, cLocks.Lock(6, 300LL, LM_Shared));
	LockRequesterStart(&sFirst, &cLocks, 4, 300LL, LM_Exclusive);
	LockRequesterStart(&sSecond, &cLocks, 2, 300LL, LM_Shared);
	AssertWaitedFor(&cLocks, 4, "6");
	AssertWaitedFor(&cLocks, 2, "4 6");
	asOwners.Init();
	AddLockOwner(&asOwners, 6, LOCK_OWNER_THREAD);
	AssertTrue(cLocks.RefuseIfWaitsForThread(4, LOCK_OWNER_THREAD, &asOwners));
	asOwners.Kill();
	LockRequesterEnd(&sFirst, LR_Refused);
	LockRequesterEnd(&sSecond, LR_Granted);
	AssertInt(LM_Shared, cLocks.GetMode(2, 300LL));
	AssertInt(LM_None, cLocks.GetMode(4, 300LL));

	//A request to make a lock stronger that is refused leaves the lock as it was held.
	LockRequesterStart(&sFirst, &cLocks, 2, 300LL, LM_Exclusive);
	AssertWaitedFor(&cLocks, 2, "6");
	asOwners.Init();
	AddLockOwner(&asOwners, 6, LOCK_OWNER_THREAD);
	AssertTrue(cLocks.RefuseIfWaitsForThread(2, LOCK_OWNER_THREAD, &asOwners));
	asOwners.Kill();
	LockRequesterEnd(&sFirst, LR_Refused);
	AssertInt(LM_Shared, cLocks.GetMode(2, 300LL));
	cLocks.ReleaseAll(2);
	cLocks.ReleaseAll(6);
	AssertSize(0, cLocks.NumLocked());
	AssertInt(6, cCalls.Get());

	AssertFalse(gbLockRequesterAbandoned);
	if (!gbLockRequesterAbandoned)
	{
		cLocks.Kill();
		cCalls.Kill();
	}
}


enum EActorStep
{
	AS_End,
	AS_Begin,			//Begins the actor's write transaction.
	AS_BeginAnother,	//Begins a second one.
	AS_Set,				//Sets a record to the actor's name in its transaction.
	AS_Get,				//Gets a record in its transaction.
	AS_Lock,			//Locks a record in its transaction.
	AS_Commit,
	AS_SetAnother,		//The same in its second one.
	AS_GetAnother,
	AS_CommitAnother,
	AS_DirectGet,		//Gets a record from the Codabase directly.
	AS_DirectSet		//Sets a record to the actor's name directly.
};


struct SActorStep
{
	EActorStep	eStep;
	OIndex		oi;
	ELockMode	eMode;
};


#define ACTOR_STEPS		8
#define ACTOR_VALUE		16


//A thread that does its steps one at a time, each when the test's main thread allows it.
struct SActor
{
	CCodabase*			pcDatabase;
	char				szName[ACTOR_VALUE];		//What it sets a record to.
	SActorStep			asSteps[ACTOR_STEPS + 1];
	CTestStage			cAllowed;					//The step the main thread has allowed.
	CTestStage			cReached;					//The step it has finished.
	CWriteTransaction*	pcTransaction;				//Its own, which the main thread aborts to undo a knot.
	CWriteTransaction*	pcAnother;
	bool				abResults[ACTOR_STEPS];
	char				szRead[ACTOR_VALUE];		//What its last get read.
	CNativeThread		cThread;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ActorWaitsForLock(SActor* psActor, CWriteTransaction* pcTransaction)
{
	CArrayInt64	aiWaitedFor;
	bool		bWaits;

	aiWaitedFor.Init();
	psActor->pcDatabase->GetLockManager()->WaitedFor(pcTransaction->GetStartNumber(), &aiWaitedFor);
	bWaits = aiWaitedFor.NumElements() > 0;
	aiWaitedFor.Kill();
	return bWaits;
}


//////////////////////////////////////////////////////////////////////////
//
// One whose own call waits for a lock is left: its thread is using it.
//
//////////////////////////////////////////////////////////////////////////
void ActorAbort(SActor* psActor, CWriteTransaction* pcTransaction)
{
	if ((pcTransaction != NULL) && pcTransaction->IsActive() && !ActorWaitsForLock(psActor, pcTransaction))
	{
		pcTransaction->Abort();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ActorThread(void* pvData)
{
	SActor*		psActor;
	SActorStep*	psStep;
	int			i;
	bool		bResult;

	psActor = (SActor*)pvData;
	for (i = 0; psActor->asSteps[i].eStep != AS_End; i++)
	{
		//However long the test takes to allow the step: ActorsEnd allows every step, so this ends.
		while (psActor->cAllowed.Get() < i + 1)
		{
			psActor->cAllowed.WaitFor(i + 1);
		}
		psStep = &psActor->asSteps[i];
		bResult = false;
		switch (psStep->eStep)
		{
		case AS_Begin:
			psActor->pcTransaction = psActor->pcDatabase->BeginWriteTransaction();
			bResult = psActor->pcTransaction != NULL;
			break;
		case AS_BeginAnother:
			psActor->pcAnother = psActor->pcDatabase->BeginWriteTransaction();
			bResult = psActor->pcAnother != NULL;
			break;
		case AS_Set:
			bResult = psActor->pcTransaction->Set(psStep->oi, psActor->szName, ACTOR_VALUE);
			break;
		case AS_Get:
			bResult = psActor->pcTransaction->Get(psStep->oi, psActor->szRead);
			break;
		case AS_Lock:
			bResult = psActor->pcTransaction->Lock(psStep->oi, psStep->eMode);
			break;
		case AS_Commit:
			bResult = psActor->pcTransaction->Commit();
			break;
		case AS_SetAnother:
			bResult = psActor->pcAnother->Set(psStep->oi, psActor->szName, ACTOR_VALUE);
			break;
		case AS_GetAnother:
			bResult = psActor->pcAnother->Get(psStep->oi, psActor->szRead);
			break;
		case AS_CommitAnother:
			bResult = psActor->pcAnother->Commit();
			break;
		case AS_DirectGet:
			bResult = psActor->pcDatabase->Get(psStep->oi, psActor->szRead);
			break;
		case AS_DirectSet:
			bResult = psActor->pcDatabase->Set(psStep->oi, psActor->szName, ACTOR_VALUE);
			break;
		default:
			break;
		}
		psActor->abResults[i] = bResult;
		psActor->cReached.Set(i + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ActorStart(SActor* psActor, CCodabase* pcDatabase, const char* szName, SActorStep* pasSteps)
{
	int		i;

	memset(psActor, 0, sizeof(SActor));
	psActor->pcDatabase = pcDatabase;
	StrCpySafe(psActor->szName, szName, ACTOR_VALUE);
	for (i = 0; (i < ACTOR_STEPS) && (pasSteps[i].eStep != AS_End); i++)
	{
		psActor->asSteps[i] = pasSteps[i];
	}
	psActor->asSteps[i].eStep = AS_End;
	psActor->cAllowed.Init();
	psActor->cReached.Init();
	psActor->cThread.Init();
	AssertTrue(psActor->cThread.Start(ActorThread, psActor, CONCURRENCY_STACK));
}


//////////////////////////////////////////////////////////////////////////
//
// Allows the actor its step iStep (from 1) and waits for it to finish it.
// False if it hasn't within WaitFor's limit: it waits for something.
//
//////////////////////////////////////////////////////////////////////////
bool ActorDo(SActor* psActor, int iStep)
{
	psActor->cAllowed.Set(iStep);
	psActor->cReached.WaitFor(iStep);
	return psActor->cReached.Get() >= iStep;
}


//////////////////////////////////////////////////////////////////////////
//
// The actors of a test, which outlive it if they have to be abandoned.
//
//////////////////////////////////////////////////////////////////////////
SActor* ActorsAllocate(int iNumActors)
{
	return (SActor*)malloc(sizeof(SActor) * iNumActors);
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the test's actors and frees them.  One that hasn't finished its
// steps waits for something that the test didn't expect: the test fails,
// and the knot is undone from here by aborting the write transactions
// that are waited for, so that the threads end.  False if they still
// don't: they are abandoned, with the Codabase, which the test must not
// touch again, as a call of the main thread's could wait behind theirs
// for ever.  So a test that fails can't hang the suite.
//
//////////////////////////////////////////////////////////////////////////
bool ActorsEnd(SActor* pasActors, int iNumActors)
{
	int		i;
	int		iSteps;
	int		iRound;
	bool	bAllEnded;
	SActor*	psActor;

	for (i = 0; i < iNumActors; i++)
	{
		pasActors[i].cAllowed.Set(ACTOR_STEPS + 1);
	}
	bAllEnded = false;
	for (iRound = 0; (iRound < 4) && !bAllEnded; iRound++)
	{
		bAllEnded = true;
		for (i = 0; i < iNumActors; i++)
		{
			psActor = &pasActors[i];
			for (iSteps = 0; psActor->asSteps[iSteps].eStep != AS_End; iSteps++)
			{
			}
			psActor->cReached.WaitFor(iSteps);
			bAllEnded = bAllEnded && (psActor->cReached.Get() >= iSteps);
		}
		AssertTrue(bAllEnded);
		if (!bAllEnded)
		{
			for (i = 0; i < iNumActors; i++)
			{
				psActor = &pasActors[i];
				ActorAbort(psActor, psActor->pcTransaction);
				ActorAbort(psActor, psActor->pcAnother);
			}
		}
	}

	for (i = 0; i < iNumActors; i++)
	{
		psActor = &pasActors[i];
		if (!bAllEnded)
		{
			psActor->cThread.Detach();
			continue;
		}
		psActor->cThread.Join();
		psActor->cThread.Kill();
		SafeKill(psActor->pcTransaction);
		SafeKill(psActor->pcAnother);
		psActor->cAllowed.Kill();
		psActor->cReached.Kill();
	}
	if (bAllEnded)
	{
		free(pasActors);
	}
	return bAllEnded;
}


//////////////////////////////////////////////////////////////////////////
//
// Two threads' direct calls that would wait for each other.  A direct
// call waits for a record that thread B's write transaction has.  Thread
// B's own direct call would wait for that call, which could then never
// end: it is refused, B commits, and the first call reads what B wrote.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallCircle(void)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psA;
	SActor*		psB;
	SActorStep	asA[] = { {AS_DirectGet, 1LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_DirectGet, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_DirectGet, 2LL, LM_None}, {AS_End, 0LL, LM_None} };
	SLogConfig	sLogConfig;
	bool		bEnded;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	pasActors = ActorsAllocate(2);
	psA = &pasActors[0];
	psB = &pasActors[1];
	ActorStart(psA, pcDatabase, "A", asA);
	ActorStart(psB, pcDatabase, "B", asB);

	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	AssertTrue(psB->abResults[1]);
	psA->cAllowed.Set(1);
	AssertTrue(WaitForLockWaiter(pcDatabase->GetLockManager(), 0));
	AssertInt(0, psA->cReached.Get());

	sLogConfig = gcLogger.SetSilent();
	bEnded = ActorDo(psB, 3);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	AssertFalse(psB->abResults[2]);
	AssertInt(0, psA->cReached.Get());

	AssertTrue(ActorDo(psB, 4));
	AssertTrue(psB->abResults[3]);
	AssertTrue(ActorDo(psA, 1));
	AssertTrue(psA->abResults[0]);
	AssertString("B", psA->szRead);

	//Once its transaction has ended, B's direct call is as any other.
	AssertTrue(ActorDo(psB, 5));
	AssertTrue(psB->abResults[4]);
	AssertString("Two", psB->szRead);

	if (ActorsEnd(pasActors, 2))
	{
		AssertTrue(pcDatabase->Close());
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A circle that closes after the direct call has begun to wait.  A's
// direct call waits for C's transaction, and B's direct call waits for
// A's.  Then C's transaction asks for a record that B's has: now nothing
// could end, so B's call, which waits for the other call, is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallCircleLater(void)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psA;
	SActor*		psB;
	SActor*		psC;
	SActorStep	asA[] = { {AS_DirectGet, 1LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 2LL, LM_None}, {AS_DirectGet, 3LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_DirectGet, 3LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_Get, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SLogConfig	sLogConfig;
	bool		bEnded;
	char		szThree[] = "Three";

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(3LL, szThree, strlen(szThree) + 1));
	pasActors = ActorsAllocate(3);
	psA = &pasActors[0];
	psB = &pasActors[1];
	psC = &pasActors[2];
	ActorStart(psA, pcDatabase, "A", asA);
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);

	//C's transaction is the older.
	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	AssertTrue(psC->pcTransaction->GetStartNumber() < psB->pcTransaction->GetStartNumber());

	//A's direct call waits for C's transaction, and B's for A's call: no circle yet.
	psA->cAllowed.Set(1);
	AssertTrue(WaitForLockWaiter(pcDatabase->GetLockManager(), 0));
	sLogConfig = gcLogger.SetSilent();
	psB->cAllowed.Set(3);
	ThreadSleep(50);
	AssertInt(2, psB->cReached.Get());
	AssertInt(0, psA->cReached.Get());

	//C's transaction waits for B's, which closes it.
	psC->cAllowed.Set(3);
	psB->cReached.WaitFor(3);
	bEnded = psB->cReached.Get() >= 3;
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	AssertFalse(psB->abResults[2]);
	AssertInt(0, psA->cReached.Get());
	AssertInt(2, psC->cReached.Get());

	//B commits, so C goes on and commits, so A's call reads what C wrote.
	AssertTrue(ActorDo(psB, 4));
	AssertTrue(psB->abResults[3]);
	AssertTrue(ActorDo(psC, 3));
	AssertTrue(psC->abResults[2]);
	AssertString("B", psC->szRead);
	AssertTrue(ActorDo(psC, 4));
	AssertTrue(psC->abResults[3]);
	AssertTrue(ActorDo(psA, 1));
	AssertTrue(psA->abResults[0]);
	AssertString("C", psA->szRead);
	AssertTrue(ActorDo(psB, 5));
	AssertTrue(psB->abResults[4]);
	AssertString("Three", psB->szRead);

	if (ActorsEnd(pasActors, 3))
	{
		AssertTrue(pcDatabase->Close());
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The direct call that could never end is the only one under way.  C's
// transaction waits for B's, and B's direct call asks for a record that
// C's has.  Only B could end that wait, and B is what waits: its call is
// refused.
//
// bCallFirst: B's call asks first and waits, and is refused as it waits,
// when C's transaction comes to wait for B's.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallOwnCircle(bool bCallFirst)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psB;
	SActor*		psC;
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 2LL, LM_None}, {AS_DirectGet, 1LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_DirectGet, 1LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_Get, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SLogConfig	sLogConfig;
	bool		bEnded;
	int64		iC;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	pasActors = ActorsAllocate(2);
	psB = &pasActors[0];
	psC = &pasActors[1];
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);

	//C's transaction is the older, so it waits for B's.
	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	iC = psC->pcTransaction->GetStartNumber();

	sLogConfig = gcLogger.SetSilent();
	if (bCallFirst)
	{
		psB->cAllowed.Set(3);
		bEnded = WaitForLockWaiter(pcDatabase->GetLockManager(), 0);
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(bEnded);
		AssertInt(2, psB->cReached.Get());
		sLogConfig = gcLogger.SetSilent();
		psC->cAllowed.Set(3);
		psB->cReached.WaitFor(3);
	}
	else
	{
		psC->cAllowed.Set(3);
		bEnded = WaitForLockWaiter(pcDatabase->GetLockManager(), iC);
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(bEnded);
		sLogConfig = gcLogger.SetSilent();
		psB->cAllowed.Set(3);
		psB->cReached.WaitFor(3);
	}
	bEnded = psB->cReached.Get() >= 3;
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	AssertFalse(psB->abResults[2]);
	AssertInt(2, psC->cReached.Get());

	//The session isn't ended by the refusal, and holds no lock that it didn't have: B commits, C goes on and commits,
	//and B's call, made again, reads what C wrote.
	AssertTrue(ActorDo(psB, 4));
	AssertTrue(psB->abResults[3]);
	AssertTrue(ActorDo(psC, 3));
	AssertTrue(psC->abResults[2]);
	AssertString("B", psC->szRead);
	AssertTrue(ActorDo(psC, 4));
	AssertTrue(psC->abResults[3]);
	AssertTrue(ActorDo(psB, 5));
	AssertTrue(psB->abResults[4]);
	AssertString("C", psB->szRead);

	if (ActorsEnd(pasActors, 2))
	{
		AssertTrue(pcDatabase->Close());
		AssertStoredString(pcDatabase, 1LL, "C");
		AssertStoredString(pcDatabase, 2LL, "B");
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't a circle isn't refused.  A's direct call waits for C's
// transaction.  B, which has a write transaction of its own that nothing
// waits for, makes a direct call, which waits for A's and then succeeds;
// while it waits, D's lock is made stronger at once, and C begins a
// second write transaction without waiting for the call.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallNoCircle(void)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psA;
	SActor*		psB;
	SActor*		psC;
	SActor*		psD;
	SActorStep	asA[] = { {AS_DirectGet, 1LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Get, 2LL, LM_None}, {AS_DirectGet, 1LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_BeginAnother, 0LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asD[] = { {AS_Begin, 0LL, LM_None}, {AS_Get, 2LL, LM_None}, {AS_Lock, 2LL, LM_Update}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	pasActors = ActorsAllocate(4);
	psA = &pasActors[0];
	psB = &pasActors[1];
	psC = &pasActors[2];
	psD = &pasActors[3];
	ActorStart(psA, pcDatabase, "A", asA);
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);
	ActorStart(psD, pcDatabase, "D", asD);

	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	AssertTrue(ActorDo(psD, 1));
	AssertTrue(ActorDo(psD, 2));

	//A's direct call waits for C's transaction, and B's for A's.
	psA->cAllowed.Set(1);
	AssertTrue(WaitForLockWaiter(pcDatabase->GetLockManager(), 0));
	psB->cAllowed.Set(3);
	ThreadSleep(50);
	AssertInt(2, psB->cReached.Get());

	//D's lock is made stronger at once, and C begins another write transaction: neither waits, and nothing is refused.
	AssertTrue(ActorDo(psD, 3));
	AssertTrue(psD->abResults[2]);
	AssertInt(LM_Update, pcDatabase->GetLockManager()->GetMode(psD->pcTransaction->GetStartNumber(), 2LL));
	AssertTrue(ActorDo(psC, 3));
	AssertTrue(psC->abResults[2]);
	ThreadSleep(50);
	AssertInt(0, psA->cReached.Get());
	AssertInt(2, psB->cReached.Get());

	//C commits: A's call ends, and then B's.
	AssertTrue(ActorDo(psC, 4));
	AssertTrue(psC->abResults[3]);
	AssertTrue(ActorDo(psA, 1));
	AssertTrue(psA->abResults[0]);
	AssertString("C", psA->szRead);
	AssertTrue(ActorDo(psB, 3));
	AssertTrue(psB->abResults[2]);
	AssertString("C", psB->szRead);
	AssertTrue(ActorDo(psB, 4));
	AssertTrue(psB->abResults[3]);
	AssertTrue(ActorDo(psD, 4));
	AssertTrue(psD->abResults[3]);

	if (ActorsEnd(pasActors, 4))
	{
		AssertTrue(pcDatabase->Close());
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No direct call at all.  B's older transaction asks for a record that
// C's has, and C's waits for one that B's younger transaction has: only
// B could end that, and B is what waits.  B's call is refused, and its
// transaction goes on.
//
// bCallFirst: B's call asks first and waits, and is refused as it waits,
// when C's transaction comes to wait for B's younger one.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyOwnCircle(bool bCallFirst)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psB;
	SActor*		psC;
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 3LL, LM_None}, {AS_BeginAnother, 0LL, LM_None}, {AS_SetAnother, 2LL, LM_None}, {AS_Get, 1LL, LM_None}, {AS_CommitAnother, 0LL, LM_None}, {AS_Get, 1LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_Get, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActor*		psFirst;
	SActor*		psSecond;
	SLogConfig	sLogConfig;
	bool		bEnded;
	char		szThree[] = "Three";

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(3LL, szThree, strlen(szThree) + 1));
	AssertTrue(pcDatabase->Close());
	pasActors = ActorsAllocate(2);
	psB = &pasActors[0];
	psC = &pasActors[1];
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);

	//C's transaction is younger than B's first and older than B's second.
	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psB, 3));
	AssertTrue(ActorDo(psB, 4));
	AssertTrue(psB->abResults[3]);

	//B's fifth step and C's third, in either order.
	psFirst = bCallFirst ? psB : psC;
	psSecond = bCallFirst ? psC : psB;
	sLogConfig = gcLogger.SetSilent();
	psFirst->cAllowed.Set(bCallFirst ? 5 : 3);
	bEnded = WaitForLockWaiter(pcDatabase->GetLockManager(), psFirst->pcTransaction->GetStartNumber());
	psSecond->cAllowed.Set(bCallFirst ? 3 : 5);
	psB->cReached.WaitFor(5);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	bEnded = psB->cReached.Get() >= 5;
	AssertTrue(bEnded);
	if (bEnded)
	{
		AssertFalse(psB->abResults[4]);
		AssertFalse(psB->pcTransaction->HasDied());
		AssertTrue(psB->pcTransaction->IsActive());
		AssertInt(LM_Exclusive, pcDatabase->GetLockManager()->GetMode(psB->pcTransaction->GetStartNumber(), 3LL));
		AssertInt(2, psC->cReached.Get());

		//Once B's younger one has committed, C's goes on, and B's call, made again, reads what C wrote.
		AssertTrue(ActorDo(psB, 6));
		AssertTrue(psB->abResults[5]);
		AssertTrue(ActorDo(psC, 3));
		AssertTrue(psC->abResults[2]);
		AssertString("B", psC->szRead);
		AssertTrue(ActorDo(psC, 4));
		AssertTrue(psC->abResults[3]);
		AssertTrue(ActorDo(psB, 7));
		AssertTrue(psB->abResults[6]);
		AssertString("C", psB->szRead);
		AssertTrue(ActorDo(psB, 8));
		AssertTrue(psB->abResults[7]);
	}

	if (ActorsEnd(pasActors, 2))
	{
		AssertStoredString(pcDatabase, 1LL, "C");
		AssertStoredString(pcDatabase, 2LL, "B");
		AssertStoredString(pcDatabase, 3LL, "B");
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two threads with two transactions each, 1 and 4 of B's, and 2 and 3 of
// C's.  1 waits for 2, and 3 for 4.  No transaction waits for one of its
// own thread's from record to record, but each holds up the thread that
// has to end the other: B's call is refused, and C's goes on once B's 4
// commits.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyTwoThreadsCircle(void)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psB;
	SActor*		psC;
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_BeginAnother, 0LL, LM_None}, {AS_SetAnother, 2LL, LM_None}, {AS_Get, 1LL, LM_None}, {AS_CommitAnother, 0LL, LM_None}, {AS_Get, 1LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_BeginAnother, 0LL, LM_None}, {AS_GetAnother, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_CommitAnother, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SLogConfig	sLogConfig;
	bool		bEnded;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	pasActors = ActorsAllocate(2);
	psB = &pasActors[0];
	psC = &pasActors[1];
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);

	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psC, 3));
	AssertTrue(ActorDo(psB, 2));
	AssertTrue(ActorDo(psB, 3));
	AssertTrue(psB->abResults[2]);

	//C's 3 waits for B's 4, which is no circle yet.
	psC->cAllowed.Set(4);
	AssertTrue(WaitForLockWaiter(pcDatabase->GetLockManager(), psC->pcAnother->GetStartNumber()));
	ThreadSleep(50);
	AssertInt(3, psC->cReached.Get());

	sLogConfig = gcLogger.SetSilent();
	bEnded = ActorDo(psB, 4);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	if (bEnded)
	{
		AssertFalse(psB->abResults[3]);
		AssertTrue(psB->pcTransaction->IsActive());
		AssertInt(3, psC->cReached.Get());

		AssertTrue(ActorDo(psB, 5));
		AssertTrue(psB->abResults[4]);
		AssertTrue(ActorDo(psC, 4));
		AssertTrue(psC->abResults[3]);
		AssertString("B", psC->szRead);
		AssertTrue(ActorDo(psC, 5));
		AssertTrue(psC->abResults[4]);
		AssertTrue(ActorDo(psB, 6));
		AssertTrue(psB->abResults[5]);
		AssertString("C", psB->szRead);
		AssertTrue(ActorDo(psC, 6));
		AssertTrue(psC->abResults[5]);
		AssertTrue(ActorDo(psB, 7));
		AssertTrue(psB->abResults[6]);
	}

	if (ActorsEnd(pasActors, 2))
	{
		KillConcurrencyCodabase(pcDatabase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same with a direct call: B's waits for C's transaction, whose
// thread is held up by its other one, which waits for B's.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallTwoThreadsCircle(void)
{
	CCodabase*	pcDatabase;
	SActor*		pasActors;
	SActor*		psB;
	SActor*		psC;
	SActorStep	asB[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 2LL, LM_None}, {AS_DirectGet, 1LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_DirectGet, 1LL, LM_None}, {AS_End, 0LL, LM_None} };
	SActorStep	asC[] = { {AS_Begin, 0LL, LM_None}, {AS_Set, 1LL, LM_None}, {AS_BeginAnother, 0LL, LM_None}, {AS_GetAnother, 2LL, LM_None}, {AS_Commit, 0LL, LM_None}, {AS_CommitAnother, 0LL, LM_None}, {AS_End, 0LL, LM_None} };
	SLogConfig	sLogConfig;
	bool		bEnded;

	pcDatabase = CreateTransactionTestCodabase(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	pasActors = ActorsAllocate(2);
	psB = &pasActors[0];
	psC = &pasActors[1];
	ActorStart(psB, pcDatabase, "B", asB);
	ActorStart(psC, pcDatabase, "C", asC);

	AssertTrue(ActorDo(psC, 1));
	AssertTrue(ActorDo(psC, 2));
	AssertTrue(ActorDo(psC, 3));
	AssertTrue(ActorDo(psB, 1));
	AssertTrue(ActorDo(psB, 2));
	psC->cAllowed.Set(4);
	AssertTrue(WaitForLockWaiter(pcDatabase->GetLockManager(), psC->pcAnother->GetStartNumber()));

	sLogConfig = gcLogger.SetSilent();
	bEnded = ActorDo(psB, 3);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bEnded);
	if (bEnded)
	{
		AssertFalse(psB->abResults[2]);
		AssertInt(3, psC->cReached.Get());
		AssertTrue(ActorDo(psB, 4));
		AssertTrue(psB->abResults[3]);
		AssertTrue(ActorDo(psC, 4));
		AssertTrue(psC->abResults[3]);
		AssertTrue(ActorDo(psC, 5));
		AssertTrue(psC->abResults[4]);
		AssertTrue(ActorDo(psB, 5));
		AssertTrue(psB->abResults[4]);
		AssertString("C", psB->szRead);
	}

	if (ActorsEnd(pasActors, 2))
	{
		AssertTrue(pcDatabase->Close());
		KillConcurrencyCodabase(pcDatabase);
	}
}


#define MIX_ACCOUNTS	6
#define MIX_START		1000
#define MIX_TELLERS		4
#define MIX_ROUNDS		80


struct SMixThread
{
	CCodabase*			pcDatabase;
	CTestStage*			pcStop;				//Set when the tellers have ended, or are given up on.
	CTestStage			cEnded;
	CMutex				cMutex;				//Guards pcTransaction, which the main thread aborts to undo a knot.
	CWriteTransaction*	pcTransaction;
	int					iSeed;
	int					iCommitted;
	int					iDeaths;
	int					iDirectReads;
	int					iRefused;
	int					iFailed;
	CNativeThread		cThread;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 MixRandom(uint32* puiRandom, uint32 uiBelow)
{
	*puiRandom = *puiRandom * 1103515245u + 12345u;
	return (*puiRandom >> 16) % uiBelow;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves money between two accounts in a write transaction and, while the
// transaction has their locks, reads a third directly.
//
//////////////////////////////////////////////////////////////////////////
void MixTeller(void* pvData)
{
	SMixThread*			psData;
	CWriteTransaction*	pcTransaction;
	int					i;
	int					iFrom;
	int					iTo;
	int					iOther;
	int					iAmount;
	int					iFromBalance;
	int					iToBalance;
	int					iOtherBalance;
	bool				bResult;
	uint32				uiRandom;

	psData = (SMixThread*)pvData;
	uiRandom = (uint32)psData->iSeed;
	for (i = 0; (i < MIX_ROUNDS) && (psData->pcStop->Get() == 0); i++)
	{
		iFrom = (int)MixRandom(&uiRandom, MIX_ACCOUNTS);
		iTo = (iFrom + 1 + (int)MixRandom(&uiRandom, MIX_ACCOUNTS - 1)) % MIX_ACCOUNTS;
		do
		{
			iOther = (int)MixRandom(&uiRandom, MIX_ACCOUNTS);
		}
		while ((iOther == iFrom) || (iOther == iTo));
		iAmount = (int)MixRandom(&uiRandom, 50);

		pcTransaction = psData->pcDatabase->BeginWriteTransaction();
		psData->cMutex.Lock();
		psData->pcTransaction = pcTransaction;
		psData->cMutex.Unlock();
		for (;;)
		{
			bResult = pcTransaction->Get((OIndex)(iFrom + 1), &iFromBalance);
			bResult = bResult && pcTransaction->Get((OIndex)(iTo + 1), &iToBalance);
			if (bResult)
			{
				iFromBalance -= iAmount;
				iToBalance += iAmount;
				bResult = pcTransaction->Set((OIndex)(iFrom + 1), &iFromBalance, sizeof(int));
				bResult = bResult && pcTransaction->Set((OIndex)(iTo + 1), &iToBalance, sizeof(int));
			}
			if (bResult)
			{
				//Refused if waiting for it could never end.
				if (psData->pcDatabase->Get((OIndex)(iOther + 1), &iOtherBalance))
				{
					psData->iDirectReads++;
				}
				else
				{
					psData->iRefused++;
				}
				bResult = pcTransaction->Commit();
			}
			if (bResult)
			{
				psData->iCommitted++;
				break;
			}
			if (!pcTransaction->HasDied())
			{
				psData->iFailed++;
				break;
			}
			psData->iDeaths++;
			pcTransaction->Restart();
			ThreadYield();
		}
		psData->cMutex.Lock();
		psData->pcTransaction = NULL;
		psData->cMutex.Unlock();
		SafeKill(pcTransaction);
	}
	psData->cEnded.Set(1);
}


//////////////////////////////////////////////////////////////////////////
//
// Commits the session again and again, which lets go of the locks that
// the tellers' direct reads took in it.
//
//////////////////////////////////////////////////////////////////////////
void MixCommitter(void* pvData)
{
	SMixThread*	psData;

	psData = (SMixThread*)pvData;
	while (psData->pcStop->Get() == 0)
	{
		if (psData->pcDatabase->CommitSoFar())
		{
			psData->iCommitted++;
		}
		else
		{
			psData->iFailed++;
		}
		ThreadYield();
	}
	psData->cEnded.Set(1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the threads have all ended, waiting up to about iSeconds for
// them.  The count of sleeps is 32 bits: an int is 16 on the W65C816.
//
//////////////////////////////////////////////////////////////////////////
bool MixAllEnded(SMixThread* pasThreads, int iNumThreads, int iSeconds)
{
	int32	i;
	int32	iSleeps;
	int		iThread;
	bool	bAllEnded;

	iSleeps = (int32)iSeconds * 1000;
	bAllEnded = false;
	for (i = 0; (i < iSleeps) && !bAllEnded; i++)
	{
		bAllEnded = true;
		for (iThread = 0; iThread < iNumThreads; iThread++)
		{
			bAllEnded = bAllEnded && (pasThreads[iThread].cEnded.Get() == 1);
		}
		if (!bAllEnded)
		{
			ThreadSleep(1);
		}
	}
	return bAllEnded;
}


//////////////////////////////////////////////////////////////////////////
//
// Threads that use write transactions and the Codabase directly at the
// same time, many times over: every one of them ends, whatever is
// refused on the way, and no money is made or lost.
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrencyDirectCallMix(void)
{
	CCodabase*			pcDatabase;
	CFileUtil			cFileUtil;
	SMixThread*			pasThreads;
	SMixThread*			psThread;
	CTestStage*			pcStop;
	CArrayInt64			aiWaitedFor;
	SLogConfig			sLogConfig;
	int					i;
	int					iRound;
	int					iBalance;
	int					iTotal;
	int					iCommitted;
	int					iFailed;
	bool				bAllEnded;
	bool				bWaits;

	cFileUtil.RemoveDir(CONCURRENCY_DIR);
	pcDatabase = CCodabaseFactory::Create(CONCURRENCY_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	iBalance = MIX_START;
	for (i = 0; i < MIX_ACCOUNTS; i++)
	{
		AssertTrue(pcDatabase->Add((OIndex)(i + 1), &iBalance, sizeof(int)));
	}
	AssertTrue(pcDatabase->CommitSoFar());

	//The tellers and, last, the committer.  They outlive the test if they have to be abandoned.
	pasThreads = (SMixThread*)malloc(sizeof(SMixThread) * (MIX_TELLERS + 1));
	pcStop = (CTestStage*)malloc(sizeof(CTestStage));
	pcStop->Init();
	sLogConfig = gcLogger.SetSilent();
	for (i = 0; i <= MIX_TELLERS; i++)
	{
		psThread = &pasThreads[i];
		memset(psThread, 0, sizeof(SMixThread));
		psThread->pcDatabase = pcDatabase;
		psThread->pcStop = pcStop;
		psThread->cEnded.Init();
		psThread->cMutex.Init();
		psThread->iSeed = i * 7919 + 1;
		psThread->cThread.Init();
		psThread->cThread.Start((i < MIX_TELLERS) ? MixTeller : MixCommitter, psThread, CONCURRENCY_BANK_STACK);
	}

	//A knot is undone as ActorsEnd undoes one.
	bAllEnded = MixAllEnded(pasThreads, MIX_TELLERS, 60);
	for (iRound = 0; (iRound < 4) && !bAllEnded; iRound++)
	{
		pcStop->Set(1);
		for (i = 0; i < MIX_TELLERS; i++)
		{
			psThread = &pasThreads[i];
			psThread->cMutex.Lock();
			if ((psThread->pcTransaction != NULL) && psThread->pcTransaction->IsActive())
			{
				aiWaitedFor.Init();
				pcDatabase->GetLockManager()->WaitedFor(psThread->pcTransaction->GetStartNumber(), &aiWaitedFor);
				bWaits = aiWaitedFor.NumElements() > 0;
				aiWaitedFor.Kill();
				if (!bWaits)
				{
					psThread->pcTransaction->Abort();
				}
			}
			psThread->cMutex.Unlock();
		}
		bAllEnded = MixAllEnded(pasThreads, MIX_TELLERS, 5);
	}
	pcStop->Set(1);
	bAllEnded = bAllEnded && MixAllEnded(pasThreads, MIX_TELLERS + 1, 5);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bAllEnded);
	if (!bAllEnded)
	{
		for (i = 0; i <= MIX_TELLERS; i++)
		{
			pasThreads[i].cThread.Detach();
		}
		return;
	}

	iCommitted = 0;
	iFailed = 0;
	for (i = 0; i <= MIX_TELLERS; i++)
	{
		psThread = &pasThreads[i];
		psThread->cThread.Join();
		psThread->cThread.Kill();
		psThread->cEnded.Kill();
		psThread->cMutex.Kill();
		if (i < MIX_TELLERS)
		{
			iCommitted += psThread->iCommitted;
			AssertInt(MIX_ROUNDS, psThread->iDirectReads + psThread->iRefused);
		}
		iFailed += psThread->iFailed;
	}
	AssertInt(MIX_TELLERS * MIX_ROUNDS, iCommitted);
	AssertInt(0, iFailed);
	pcStop->Kill();
	free(pcStop);
	free(pasThreads);

	//No money was made or lost.
	AssertTrue(pcDatabase->Close());
	iTotal = 0;
	for (i = 0; i < MIX_ACCOUNTS; i++)
	{
		iBalance = 0;
		AssertTrue(pcDatabase->Get((OIndex)(i + 1), &iBalance));
		iTotal += iBalance;
	}
	AssertInt(MIX_ACCOUNTS * MIX_START, iTotal);

	KillConcurrencyCodabase(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransactionConcurrency(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestLockManagerRules();
	TestTransactionConcurrencyDie();
	TestTransactionConcurrencyNames();
	TestTransactionConcurrencyOlderWaits();
	TestTransactionConcurrencySession();
	TestTransactionConcurrencyBank();
	TestTransactionConcurrencyOneThread();
	TestLockManagerWaitedFor();
	TestTransactionConcurrencyDirectCallCircle();
	TestTransactionConcurrencyDirectCallCircleLater();
	TestTransactionConcurrencyDirectCallOwnCircle(false);
	TestTransactionConcurrencyDirectCallOwnCircle(true);
	TestTransactionConcurrencyDirectCallNoCircle();
	TestTransactionConcurrencyOwnCircle(false);
	TestTransactionConcurrencyOwnCircle(true);
	TestTransactionConcurrencyTwoThreadsCircle();
	TestTransactionConcurrencyDirectCallTwoThreadsCircle();
	TestTransactionConcurrencyDirectCallMix();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

