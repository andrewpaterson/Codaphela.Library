#include <stdio.h>
#include "BaseLib/ArrayInt64.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/ReadTransaction.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/WriteTransaction.h"
#include "TestLib/Assert.h"
#include "TestTransactionHelper.h"


#define SEALED_DIR			"Output" _FS_ "SealedCommit"
#define SEALED_STACK		0x2000	//As TestTransactionConcurrency.cpp's.
#define SEALED_OBJECTS		40
#define SEALED_NAMES		20
#define SEALED_MAX_INTS		30

#ifdef __LIBC65__
#define SEALED_STEPS		150
#define SEALED_TRANSFERS	20
#define SEALED_TELLERS		2
#else
#define SEALED_STEPS		6000
#define SEALED_TRANSFERS	1500
#define SEALED_TELLERS		3
#endif // __LIBC65__

#define SEALED_ACCOUNTS		8
#define SEALED_BALANCE		1000

#define SEALED_LOADED		300
#define SEALED_LOADED_SIZE	700


//////////////////////////////////////////////////////////////////////////
//
// The HCP65 has no commit thread: StartCommit there is CommitSoFar, and what is read
// and written after it has to be the same.
//
//////////////////////////////////////////////////////////////////////////
void AssertCommitUnderWay(CCodabase* pcDatabase)
{
#ifdef __LIBC65__
	AssertInt(CP_None, pcDatabase->CommitProgress());
#else
	AssertInt(CP_UnderWay, pcDatabase->CommitProgress());
#endif // __LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool AddSealedString(CCodabase* pcDatabase, OIndex oi, const char* szName, const char* szText)
{
	return pcDatabase->Add(oi, szName, (void*)szText, strlen(szText) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SetSealedString(CCodabase* pcDatabase, OIndex oi, const char* szText)
{
	return pcDatabase->Set(oi, (void*)szText, strlen(szText) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What the session's index iteration finds, as a sum of 1 << index: each once.
//
//////////////////////////////////////////////////////////////////////////
int64 SumSealedIndices(CCodabase* pcDatabase)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	int64					iSum;

	iSum = 0;
	oi = pcDatabase->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		iSum += (int64)1 << (int)oi;
		oi = pcDatabase->IndexIterate(&sIter, NULL, NULL, 0);
	}
	AssertFalse(pcDatabase->HasIterationFailed());
	return iSum;
}


//////////////////////////////////////////////////////////////////////////
//
// And its name iteration, the same of the indices the names have.
//
//////////////////////////////////////////////////////////////////////////
int64 SumSealedNames(CCodabase* pcDatabase)
{
	SIndexTreeFileIterator	sIter;
	char					szName[MAX_KEY_SIZE + 1];
	OIndex					oi;
	int64					iSum;
	bool					bExists;

	iSum = 0;
	bExists = pcDatabase->StartNameIteration(&sIter, szName, &oi);
	while (bExists)
	{
		AssertLong(oi, pcDatabase->GetIndex(szName));
		iSum += (int64)1 << (int)oi;
		bExists = pcDatabase->NameIterate(&sIter, szName, &oi);
	}
	return iSum;
}


//////////////////////////////////////////////////////////////////////////
//
// "One" (Alpha), "Two" and "Three" (Gamma) stored.
//
//////////////////////////////////////////////////////////////////////////
CCodabase* CreateSealedCodabase(void)
{
	CCodabase*	pcDatabase;

	pcDatabase = CreateTransactionTestCodabase(SEALED_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	AssertTrue(AddSealedString(pcDatabase, 3LL, "Gamma", "Three"));
	AssertTrue(pcDatabase->CommitSoFar());
	return pcDatabase;
}


//////////////////////////////////////////////////////////////////////////
//
// What TestSealedCommitSees sealed, seen through the session.
//
//////////////////////////////////////////////////////////////////////////
void AssertSealedSeen(CCodabase* pcDatabase)
{
	AssertStoredString(pcDatabase, 1LL, "One sealed");
	AssertStoredString(pcDatabase, 2LL, "Two");
	AssertFalse(pcDatabase->Contains(3LL));
	AssertFalse(pcDatabase->HasRecord(3LL));
	AssertTrue(pcDatabase->GetIndex("Gamma") == INVALID_O_INDEX);
	AssertStoredString(pcDatabase, 4LL, "Four");
	AssertLong(1LL, pcDatabase->GetIndex("Alpha"));
	AssertLong(4LL, pcDatabase->GetIndex("Delta"));
	AssertLong(3, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());
	AssertLong((1 << 1) + (1 << 2) + (1 << 4), SumSealedIndices(pcDatabase));
	AssertLong((1 << 1) + (1 << 4), SumSealedNames(pcDatabase));
	AssertLSize(0, pcDatabase->UncommittedBytes());
}


//////////////////////////////////////////////////////////////////////////
//
// And with the changes made over it.
//
//////////////////////////////////////////////////////////////////////////
void AssertSealedChanged(CCodabase* pcDatabase)
{
	AssertStoredString(pcDatabase, 1LL, "One again");
	AssertStoredString(pcDatabase, 2LL, "Two changed");
	AssertStoredString(pcDatabase, 3LL, "Three again");
	AssertFalse(pcDatabase->Contains(4LL));
	AssertStoredString(pcDatabase, 5LL, "Five");
	AssertFalse(pcDatabase->Contains(6LL));
	AssertLong(1LL, pcDatabase->GetIndex("Alpha"));
	AssertLong(3LL, pcDatabase->GetIndex("Delta"));
	AssertLong(5LL, pcDatabase->GetIndex("Gamma"));
	AssertLong(4, pcDatabase->NumIndices());
	AssertLong(3, pcDatabase->NumNames());
	AssertLong((1 << 1) + (1 << 2) + (1 << 3) + (1 << 5), SumSealedIndices(pcDatabase));
	AssertLong((1 << 1) + (1 << 3) + (1 << 5), SumSealedNames(pcDatabase));
}


//////////////////////////////////////////////////////////////////////////
//
// The session goes on over what it has sealed as if that were in the store: read,
// changed, removed, added again with another's name, counted and iterated.  Then
// the program ends without a commit (the sealed set is in the store and no more),
// or with one (all of it is).
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitSees(bool bCommit)
{
	CCodabase*			pcDatabase;
	CReadTransaction*	pcRead;
	int					i;

	pcDatabase = CreateSealedCodabase();
	AssertInt(CP_None, pcDatabase->CommitProgress());
	pcDatabase->HoldStartedCommits(true);
	AssertTrue(SetSealedString(pcDatabase, 1LL, "One sealed"));
	AssertTrue(pcDatabase->Remove(3LL));
	AssertTrue(AddSealedString(pcDatabase, 4LL, "Delta", "Four"));
	AssertTrue(pcDatabase->UncommittedBytes() > 0);
	AssertTrue(pcDatabase->StartCommit());
	AssertCommitUnderWay(pcDatabase);
	AssertSealedSeen(pcDatabase);

#ifndef __LIBC65__
	//Nobody else sees it before it is committed.
	pcRead = pcDatabase->BeginReadTransaction();
	AssertReadString(pcRead, 1LL, "One");
	AssertTrue(pcRead->Contains(3LL));
	AssertFalse(pcRead->Contains(4LL));
	SafeKill(pcRead);
#endif // __LIBC65__

	AssertTrue(SetSealedString(pcDatabase, 1LL, "One again"));
	AssertTrue(SetSealedString(pcDatabase, 2LL, "Two changed"));
	AssertTrue(pcDatabase->Remove("Delta"));
	AssertTrue(AddSealedString(pcDatabase, 3LL, "Delta", "Three again"));
	AssertTrue(AddSealedString(pcDatabase, 5LL, "Gamma", "Five"));
	AssertTrue(AddSealedString(pcDatabase, 6LL, NULL, "Six"));
	AssertTrue(pcDatabase->Remove(6LL));
	AssertSealedChanged(pcDatabase);
	AssertCommitUnderWay(pcDatabase);

	//The commit is made under it and nothing looks different.
	pcDatabase->HoldStartedCommits(false);
	for (i = 0; i < 20; i++)
	{
		AssertSealedChanged(pcDatabase);
	}
	while (pcDatabase->CommitProgress() == CP_UnderWay)
	{
		ThreadYield();
	}
	AssertInt(CP_None, pcDatabase->CommitProgress());
	AssertSealedChanged(pcDatabase);
	pcRead = pcDatabase->BeginReadTransaction();
	AssertReadString(pcRead, 1LL, "One sealed");
	AssertFalse(pcRead->Contains(3LL));
	AssertReadString(pcRead, 4LL, "Four");
	SafeKill(pcRead);

	if (bCommit)
	{
		AssertTrue(pcDatabase->StartCommit());
		AssertSealedChanged(pcDatabase);
		AssertTrue(pcDatabase->Close());
		AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	}
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
	if (bCommit)
	{
		AssertSealedChanged(pcDatabase);
	}
	else
	{
		AssertSealedSeen(pcDatabase);
	}
	SafeKill(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
// A Codabase killed while a commit waits to be begun makes it: StartCommit said it
// would.  What came after isn't kept.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitKilled(void)
{
	CCodabase*	pcDatabase;

	pcDatabase = CreateSealedCodabase();
	pcDatabase->HoldStartedCommits(true);
	AssertTrue(SetSealedString(pcDatabase, 1LL, "One sealed"));
	AssertTrue(pcDatabase->Remove(3LL));
	AssertTrue(AddSealedString(pcDatabase, 4LL, "Delta", "Four"));
	AssertTrue(pcDatabase->StartCommit());
	AssertTrue(SetSealedString(pcDatabase, 2LL, "Two lost"));
	AssertTrue(pcDatabase->Remove(1LL));
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
	AssertSealedSeen(pcDatabase);
	SafeKill(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
// What there is to commit, and who may ask.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitRules(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	SLogConfig			sLogConfig;

	pcDatabase = CreateSealedCodabase();

	//Nothing: there is nothing to wait for.
	AssertTrue(pcDatabase->StartCommit());
	AssertInt(CP_None, pcDatabase->CommitProgress());

	//Part of a world is refused and kept.
	AssertTrue(SetSealedString(pcDatabase, 1LL, "One part"));
	pcDatabase->SetWorldState(WS_Partial);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->StartCommit());
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(CP_None, pcDatabase->CommitProgress());
	AssertStoredString(pcDatabase, 1LL, "One part");
	pcDatabase->SetWorldState(WS_Whole);
	AssertTrue(pcDatabase->StartCommit());
	AssertTrue(pcDatabase->Close());
	AssertInt(CP_None, pcDatabase->CommitProgress());

	//Without a session there is nobody's to start.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->StartCommit());
	gcLogger.SetConfig(&sLogConfig);

	//Any other transaction's is made before it returns.
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(1LL, (void*)"One begun", 10));
	AssertTrue(pcTransaction->StartCommit());
	AssertInt(CP_None, pcTransaction->CommitProgress());
	AssertStoredString(pcDatabase, 1LL, "One begun");
	SafeKill(pcTransaction);
	SafeKill(pcDatabase);
}


struct SSealedOther
{
	CCodabase*	pcDatabase;
	bool		abLocked[4];	//By index, 1 to 3.
	bool		bEpsilon;		//Whether the names could be added.
	bool		bZeta;
};


//////////////////////////////////////////////////////////////////////////
//
// What another thread's transactions can have, each let go of at once.
//
//////////////////////////////////////////////////////////////////////////
void SealedOther(void* pvData)
{
	SSealedOther*		psData;
	CWriteTransaction*	pcTransaction;
	int					i;

	psData = (SSealedOther*)pvData;
	for (i = 1; i <= 3; i++)
	{
		pcTransaction = psData->pcDatabase->BeginWriteTransaction();
		psData->abLocked[i] = pcTransaction->Lock((OIndex)i, LM_Exclusive);
		SafeKill(pcTransaction);
	}
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->bEpsilon = pcTransaction->Add(20LL, "Epsilon", (void*)"E", 2);
	SafeKill(pcTransaction);
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->bZeta = pcTransaction->Add(21LL, "Zeta", (void*)"Z", 2);
	SafeKill(pcTransaction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void RunSealedOther(SSealedOther* psData)
{
	CNativeThread	cThread;
	SLogConfig		sLogConfig;

	sLogConfig = gcLogger.SetSilent();
	cThread.Init();
	AssertTrue(cThread.Start(SealedOther, psData, SEALED_STACK));
	cThread.Join();
	cThread.Kill();
	gcLogger.SetConfig(&sLogConfig);
}


//////////////////////////////////////////////////////////////////////////
//
// The sealed set's locks and names are nobody else's until it is committed.  Then
// those the session has taken again are still its own and the rest are free.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitLocks(void)
{
	CCodabase*		pcDatabase;
	SSealedOther	sOther;

	pcDatabase = CreateSealedCodabase();
	sOther.pcDatabase = pcDatabase;
	pcDatabase->HoldStartedCommits(true);
	AssertTrue(SetSealedString(pcDatabase, 1LL, "One sealed"));
	AssertTrue(SetSealedString(pcDatabase, 2LL, "Two sealed"));
	AssertTrue(AddSealedString(pcDatabase, 10LL, "Epsilon", "Ten"));
	AssertTrue(AddSealedString(pcDatabase, 11LL, "Zeta", "Eleven"));
	AssertTrue(pcDatabase->Remove(10LL));
	AssertTrue(pcDatabase->Remove(11LL));
	AssertTrue(pcDatabase->StartCommit());

#ifndef __LIBC65__
	RunSealedOther(&sOther);
	AssertFalse(sOther.abLocked[1]);
	AssertFalse(sOther.abLocked[2]);
	AssertTrue(sOther.abLocked[3]);
	AssertFalse(sOther.bEpsilon);
	AssertFalse(sOther.bZeta);
#endif // __LIBC65__

	//Reading 1 keeps its lock, and adding Epsilon again its name.
	AssertStoredString(pcDatabase, 1LL, "One sealed");
	AssertTrue(AddSealedString(pcDatabase, 12LL, "Epsilon", "Twelve"));
	pcDatabase->HoldStartedCommits(false);
	while (pcDatabase->CommitProgress() == CP_UnderWay)
	{
		ThreadYield();
	}
	RunSealedOther(&sOther);
	AssertFalse(sOther.abLocked[1]);
	AssertTrue(sOther.abLocked[2]);
	AssertTrue(sOther.abLocked[3]);
	AssertFalse(sOther.bEpsilon);
	AssertTrue(sOther.bZeta);

	AssertTrue(pcDatabase->Close());
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	RunSealedOther(&sOther);
	AssertTrue(sOther.abLocked[1]);
	AssertFalse(sOther.bEpsilon);	//Stored by now.
	SafeKill(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit made as it is called that fails is told of like one made on the thread.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitSoFarFails(void)
{
	CCodabase*	pcDatabase;
	SLogConfig	sLogConfig;

	pcDatabase = CreateSealedCodabase();
	AssertTrue(SetSealedString(pcDatabase, 1LL, "One lost"));
	pcDatabase->StopCommitAfter(1);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->CommitSoFar());
	AssertInt(CP_Failed, pcDatabase->CommitProgress());
	AssertTrue(pcDatabase->IsFailed());
	AssertFalse(pcDatabase->StartCommit());
	AssertFalse(SetSealedString(pcDatabase, 1LL, "One again"));
	AssertInt(CP_Failed, pcDatabase->CommitProgress());
	SafeKill(pcDatabase);
	gcLogger.SetConfig(&sLogConfig);
}


//////////////////////////////////////////////////////////////////////////
//
// A started commit stopped at every step.  StartCommit can't know; the next one, or
// CommitSoFar, does.  The store then has all of the sealed set or none of it, and
// never what came after.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitCrash(void)
{
	CCodabase*	pcDatabase;
	SLogConfig	sLogConfig;
	size		uiSteps;
	size		uiBefore;
	size		uiAfter;
	bool		bCommitted;

	uiBefore = 0;
	uiAfter = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		pcDatabase = CreateSealedCodabase();
		sLogConfig = gcLogger.SetSilent();
		pcDatabase->HoldStartedCommits(true);
		AssertTrue(SetSealedString(pcDatabase, 1LL, "One sealed"));
		AssertTrue(pcDatabase->Remove(3LL));
		AssertTrue(AddSealedString(pcDatabase, 4LL, "Delta", "Four"));
		pcDatabase->StopCommitAfter(uiSteps);
		bCommitted = pcDatabase->StartCommit();
#ifndef __LIBC65__
		AssertTrue(bCommitted);
		AssertTrue(SetSealedString(pcDatabase, 2LL, "Two lost"));
#endif // __LIBC65__
		pcDatabase->HoldStartedCommits(false);
		while (pcDatabase->CommitProgress() == CP_UnderWay)
		{
			ThreadYield();
		}
		bCommitted = bCommitted && (pcDatabase->CommitProgress() == CP_None);
		AssertBool(!bCommitted, pcDatabase->IsFailed());
		if (!bCommitted)
		{
			AssertFalse(pcDatabase->StartCommit());
			AssertFalse(pcDatabase->CommitSoFar());
			AssertFalse(SetSealedString(pcDatabase, 2LL, "Two late"));
			AssertLSize(0, pcDatabase->UncommittedBytes());
			AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
			AssertFalse(pcDatabase->Close());
		}
		SafeKill(pcDatabase);

		pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
		gcLogger.SetConfig(&sLogConfig);
		AssertNotNull(pcDatabase);
		if (pcDatabase->Contains(4LL))
		{
			AssertSealedSeen(pcDatabase);
			uiAfter++;
		}
		else
		{
			AssertFalse(bCommitted);
			AssertStoredString(pcDatabase, 1LL, "One");
			AssertStoredString(pcDatabase, 2LL, "Two");
			AssertStoredString(pcDatabase, 3LL, "Three");
			AssertLong(3LL, pcDatabase->GetIndex("Gamma"));
			AssertLong(3, pcDatabase->NumIndices());
			uiBefore++;
		}
		SafeKill(pcDatabase);
	}
	AssertTrue(uiBefore > 1);
	AssertTrue(uiAfter > 1);
}


//What the store should hold: each object's value (0: none) and name (-1: none).
struct SSealedModel
{
	int	aiValues[SEALED_OBJECTS];
	int	aiNames[SEALED_OBJECTS];

	int FindName(int iName)
	{
		int	i;

		for (i = 0; i < SEALED_OBJECTS; i++)
		{
			if ((aiValues[i] != 0) && (aiNames[i] == iName))
			{
				return i;
			}
		}
		return -1;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int SealedRandom(uint32* puiRandom, int iRange)
{
	*puiRandom = *puiRandom * 1103515245u + 12345u;
	return (int)((*puiRandom >> 16) % (uint32)iRange);
}


//////////////////////////////////////////////////////////////////////////
//
// A record is its value so many times over.
//
//////////////////////////////////////////////////////////////////////////
lsize FillSealedRecord(int* aiData, int iValue)
{
	int	i;
	int	iNum;

	iNum = 1 + iValue % SEALED_MAX_INTS;
	for (i = 0; i < iNum; i++)
	{
		aiData[i] = iValue;
	}
	return (lsize)iNum * sizeof(int);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SealedName(char* szDest, int iName)
{
	snprintf(szDest, 16, "Name%d", iName);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything asked of the Codabase is as the model has it.
//
//////////////////////////////////////////////////////////////////////////
bool IsSealedModel(CCodabase* pcDatabase, SSealedModel* psModel)
{
	int		aiExpected[SEALED_MAX_INTS];
	int		aiData[SEALED_MAX_INTS];
	char	szName[16];
	CChars	szStored;
	lsize	uiExpected;
	lsize	uiSize;
	int64	iIndices;
	int64	iNames;
	int64	iNumIndices;
	int64	iNumNames;
	int		i;
	int		iHolder;
	bool	bResult;

	bResult = true;
	iIndices = 0;
	iNames = 0;
	iNumIndices = 0;
	iNumNames = 0;
	for (i = 0; i < SEALED_OBJECTS; i++)
	{
		if (psModel->aiValues[i] == 0)
		{
			bResult = bResult && !pcDatabase->Contains((OIndex)(i + 1));
			continue;
		}
		uiExpected = FillSealedRecord(aiExpected, psModel->aiValues[i]);
		uiSize = 0;
		bResult = bResult && pcDatabase->Get((OIndex)(i + 1), &uiSize, aiData, sizeof(aiData));
		bResult = bResult && (uiSize == uiExpected) && (memcmp(aiData, aiExpected, (size)uiExpected) == 0);
		iIndices += (int64)1 << (i + 1);
		iNumIndices++;
		szStored.Init();
		bResult = bResult && pcDatabase->GetName((OIndex)(i + 1), &szStored);
		if (psModel->aiNames[i] >= 0)
		{
			SealedName(szName, psModel->aiNames[i]);
			bResult = bResult && szStored.Equals(szName);
			iNames += (int64)1 << (i + 1);
			iNumNames++;
		}
		else
		{
			bResult = bResult && szStored.Empty();
		}
		szStored.Kill();
	}
	for (i = 0; i < SEALED_NAMES; i++)
	{
		SealedName(szName, i);
		iHolder = psModel->FindName(i);
		bResult = bResult && (pcDatabase->GetIndex(szName) == ((iHolder == -1) ? INVALID_O_INDEX : (OIndex)(iHolder + 1)));
	}
	bResult = bResult && (pcDatabase->NumIndices() == iNumIndices);
	bResult = bResult && (pcDatabase->NumNames() == iNumNames);
	bResult = bResult && (SumSealedIndices(pcDatabase) == iIndices);
	bResult = bResult && (SumSealedNames(pcDatabase) == iNames);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One change at random, made to the model too.
//
//////////////////////////////////////////////////////////////////////////
bool ChangeSealed(CCodabase* pcDatabase, SSealedModel* psModel, uint32* puiRandom)
{
	int		aiData[SEALED_MAX_INTS];
	char	szName[16];
	lsize	uiSize;
	int		i;
	int		iValue;
	int		iName;

	i = SealedRandom(puiRandom, SEALED_OBJECTS);
	iValue = 1 + SealedRandom(puiRandom, 30000);
	uiSize = FillSealedRecord(aiData, iValue);
	if (psModel->aiValues[i] == 0)
	{
		iName = SealedRandom(puiRandom, SEALED_NAMES);
		if ((SealedRandom(puiRandom, 3) == 0) || (psModel->FindName(iName) != -1))
		{
			iName = -1;
		}
		SealedName(szName, iName);
		psModel->aiValues[i] = iValue;
		psModel->aiNames[i] = iName;
		return pcDatabase->Add((OIndex)(i + 1), (iName == -1) ? NULL : szName, aiData, uiSize);
	}
	if (SealedRandom(puiRandom, 2) == 0)
	{
		psModel->aiValues[i] = 0;
		return pcDatabase->Remove((OIndex)(i + 1));
	}
	psModel->aiValues[i] = iValue;
	return pcDatabase->Set((OIndex)(i + 1), aiData, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Changes at random with commits started between them, some held back for a while and
// some not: the session always sees every change, and the program ending at any
// time leaves the store as the last StartCommit had it.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitRandom(uint32 uiRandom)
{
	CCodabase*		pcDatabase;
	CFileUtil		cFileUtil;
	SSealedModel	sModel;
	SSealedModel	sStarted;
	int				i;
	int				iAction;
	int				iUnderWay;
	bool			bResult;

	cFileUtil.RemoveDir(SEALED_DIR);
	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	memset(&sModel, 0, sizeof(SSealedModel));
	sStarted = sModel;
	iUnderWay = 0;
	bResult = true;
	for (i = 0; (i < SEALED_STEPS) && bResult; i++)
	{
		iAction = SealedRandom(&uiRandom, 200);
		if (iAction < 20)
		{
			//One held back would never end while this waits for it.
			pcDatabase->HoldStartedCommits(false);
			bResult = pcDatabase->StartCommit();
			sStarted = sModel;
		}
		else if (iAction < 30)
		{
			pcDatabase->HoldStartedCommits((iAction % 2) == 0);
		}
		else if (iAction < 50)
		{
			iUnderWay += (pcDatabase->CommitProgress() == CP_UnderWay) ? 1 : 0;
			bResult = IsSealedModel(pcDatabase, &sModel);
		}
		else if (iAction == 50)
		{
			SafeKill(pcDatabase);
			pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
			bResult = IsSealedModel(pcDatabase, &sStarted) && pcDatabase->Open();
			sModel = sStarted;
		}
		else if (iAction == 51)
		{
			pcDatabase->HoldStartedCommits(false);
			bResult = pcDatabase->Close();
			sStarted = sModel;
			bResult = bResult && IsSealedModel(pcDatabase, &sModel) && pcDatabase->Open();
		}
		else
		{
			bResult = ChangeSealed(pcDatabase, &sModel, &uiRandom);
		}
	}
	AssertTrue(bResult);
#ifndef __LIBC65__
	AssertTrue(iUnderWay > 0);
#endif // __LIBC65__
	pcDatabase->HoldStartedCommits(false);
	AssertTrue(pcDatabase->Close());
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	AssertTrue(IsSealedModel(pcDatabase, &sModel));
	SafeKill(pcDatabase);
}


struct SSealedChanger
{
	CCodabase*	pcDatabase;
	CTestStage*	pcRemoved;
	bool		bRemoved;
	bool		bWaited;
	bool		bChanged;
	bool		bCommitted;
};


//////////////////////////////////////////////////////////////////////////
//
// Removes object 1 and, once the session waits for its lock, has the sealed commit
// made and changes object 2 as soon as it can be.  Then the session goes on.
//
//////////////////////////////////////////////////////////////////////////
void SealedChanger(void* pvData)
{
	SSealedChanger*		psData;
	CWriteTransaction*	pcRemoving;
	CWriteTransaction*	pcChanging;
	CArrayInt64			aiWaitedFor;
	int					i;

	psData = (SSealedChanger*)pvData;
	pcRemoving = psData->pcDatabase->BeginWriteTransaction();
	psData->bRemoved = pcRemoving->Remove(1LL);
	psData->pcRemoved->Set(1);

	for (i = 0; (i < 5000) && !psData->bWaited; i++)
	{
		aiWaitedFor.Init();
		psData->pcDatabase->GetLockManager()->WaitedFor(0, &aiWaitedFor);
		psData->bWaited = aiWaitedFor.NumElements() != 0;
		aiWaitedFor.Kill();
		ThreadSleep(1);
	}
	psData->pcDatabase->HoldStartedCommits(false);

	pcChanging = psData->pcDatabase->BeginWriteTransaction();
	psData->bChanged = true;
	while (psData->bChanged && !(pcChanging->Set(2LL, (void*)"Theirs", 7) && pcChanging->Commit()))
	{
		psData->bChanged = pcChanging->HasDied();
		pcChanging->Restart();
		ThreadSleep(1);
	}
	SafeKill(pcChanging);

	psData->bCommitted = pcRemoving->Commit();
	SafeKill(pcRemoving);
}


//////////////////////////////////////////////////////////////////////////
//
// The sealed commit ends, and another transaction changes what it wrote, while a call
// of the session waits for a lock.  The call goes on to read the store and not
// the sealed set, which is old by then.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitChangedInCall(void)
{
	CCodabase*				pcDatabase;
	SSealedChanger			sChanger;
	CTestStage				cRemoved;
	CNativeThread			cThread;
	SIndexTreeFileIterator	sIter;
	char					szData[16];
	lsize					uiSize;

	pcDatabase = CreateSealedCodabase();
	pcDatabase->HoldStartedCommits(true);
	AssertTrue(SetSealedString(pcDatabase, 2LL, "Sealed"));
	AssertTrue(pcDatabase->StartCommit());

	cRemoved.Init();
	memset(&sChanger, 0, sizeof(SSealedChanger));
	sChanger.pcDatabase = pcDatabase;
	sChanger.pcRemoved = &cRemoved;
	cThread.Init();
	AssertTrue(cThread.Start(SealedChanger, &sChanger, SEALED_STACK));
	cRemoved.WaitFor(1);

	uiSize = 0;
	memset(szData, 0, 16);
	AssertLong(2LL, pcDatabase->StartIndexIteration(&sIter, szData, &uiSize, 16));
	AssertString("Theirs", szData);
	AssertLSize(7, uiSize);
	AssertLong(3LL, pcDatabase->IndexIterate(&sIter, szData, &uiSize, 16));
	AssertLong(INVALID_O_INDEX, pcDatabase->IndexIterate(&sIter, szData, &uiSize, 16));

	cThread.Join();
	cThread.Kill();
	cRemoved.Kill();
	AssertTrue(sChanger.bRemoved);
	AssertTrue(sChanger.bWaited);
	AssertTrue(sChanger.bChanged);
	AssertTrue(sChanger.bCommitted);
	AssertTrue(pcDatabase->Close());
	AssertStoredString(pcDatabase, 2LL, "Theirs");
	AssertFalse(pcDatabase->Contains(1LL));
	SafeKill(pcDatabase);
}


struct SSealedBankThread
{
	CCodabase*		pcDatabase;
	CTestStage*		pcFinished;
	CNativeThread	cThread;
	uint32			uiRandom;
	int				iCommitted;
	int				iFailed;
	int				iWrong;
	int				iAudits;
};


//////////////////////////////////////////////////////////////////////////
//
// Moves money from one account to another, through the session or a transaction.
//
//////////////////////////////////////////////////////////////////////////
bool MoveSealedMoney(CDataConnection* pcConnection, uint32* puiRandom)
{
	int		iFrom;
	int		iTo;
	int		iAmount;
	int		iFromBalance;
	int		iToBalance;
	bool	bResult;

	iFrom = SealedRandom(puiRandom, SEALED_ACCOUNTS);
	iTo = (iFrom + 1 + SealedRandom(puiRandom, SEALED_ACCOUNTS - 1)) % SEALED_ACCOUNTS;
	iAmount = SealedRandom(puiRandom, 50);
	bResult = pcConnection->Get((OIndex)(iFrom + 1), &iFromBalance);
	bResult = bResult && pcConnection->Get((OIndex)(iTo + 1), &iToBalance);
	iFromBalance -= iAmount;
	iToBalance += iAmount;
	bResult = bResult && pcConnection->Set((OIndex)(iFrom + 1), &iFromBalance, sizeof(int));
	return bResult && pcConnection->Set((OIndex)(iTo + 1), &iToBalance, sizeof(int));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SealedTeller(void* pvData)
{
	SSealedBankThread*	psData;
	CWriteTransaction*	pcTransaction;
	uint32				uiRandom;

	psData = (SSealedBankThread*)pvData;
	while (psData->pcFinished->Get() == 0)
	{
		uiRandom = psData->uiRandom;
		pcTransaction = psData->pcDatabase->BeginWriteTransaction();
		while (!MoveSealedMoney(pcTransaction, &uiRandom) || !pcTransaction->Commit())
		{
			if (!pcTransaction->HasDied())
			{
				psData->iFailed++;
				break;
			}
			pcTransaction->Restart();
			uiRandom = psData->uiRandom;
			ThreadYield();
		}
		psData->uiRandom = uiRandom;
		psData->iCommitted++;
		SafeKill(pcTransaction);
		ThreadYield();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every snapshot has all the money.
//
//////////////////////////////////////////////////////////////////////////
void SealedAuditor(void* pvData)
{
	SSealedBankThread*	psData;

	psData = (SSealedBankThread*)pvData;
	do
	{
		psData->iWrong += (CountAccounts(psData->pcDatabase, SEALED_ACCOUNTS) != SEALED_ACCOUNTS * SEALED_BALANCE) ? 1 : 0;
		psData->iAudits++;
	}
	while (psData->pcFinished->Get() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The session moves money and starts commits while other threads' transactions move
// the same money and others count it: none is made or lost, so the session never
// reads its sealed set once another transaction can have changed the store.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitBank(void)
{
	CCodabase*			pcDatabase;
	CFileUtil			cFileUtil;
	SSealedBankThread	asThreads[SEALED_TELLERS + 1];
	CTestStage			cFinished;
	uint32				uiRandom;
	int					i;
	int					iBalance;
	int					iTotal;
	int					iCommitted;
	bool				bResult;

	cFileUtil.RemoveDir(SEALED_DIR);
	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No);
	AssertTrue(pcDatabase->Open());
	iBalance = SEALED_BALANCE;
	for (i = 0; i < SEALED_ACCOUNTS; i++)
	{
		AssertTrue(pcDatabase->Add((OIndex)(i + 1), &iBalance, sizeof(int)));
	}
	AssertTrue(pcDatabase->CommitSoFar());

	cFinished.Init();
	for (i = 0; i <= SEALED_TELLERS; i++)
	{
		memset(&asThreads[i], 0, sizeof(SSealedBankThread));
		asThreads[i].pcDatabase = pcDatabase;
		asThreads[i].pcFinished = &cFinished;
		asThreads[i].uiRandom = (uint32)i * 7919u + 1u;
		asThreads[i].cThread.Init();
		AssertTrue(asThreads[i].cThread.Start((i < SEALED_TELLERS) ? SealedTeller : SealedAuditor, &asThreads[i], SEALED_STACK));
	}

	uiRandom = 4242;
	bResult = true;
	for (i = 0; (i < SEALED_TRANSFERS) && bResult; i++)
	{
		bResult = MoveSealedMoney(pcDatabase, &uiRandom);
		if (SealedRandom(&uiRandom, 3) == 0)
		{
			bResult = bResult && pcDatabase->StartCommit();
		}
		if (SealedRandom(&uiRandom, 8) == 0)
		{
			ThreadYield();
		}
	}
	AssertTrue(bResult);
	AssertTrue(pcDatabase->Close());
	cFinished.Set(1);

	iCommitted = 0;
	for (i = 0; i <= SEALED_TELLERS; i++)
	{
		asThreads[i].cThread.Join();
		asThreads[i].cThread.Kill();
		AssertInt(0, asThreads[i].iFailed);
		AssertInt(0, asThreads[i].iWrong);
		iCommitted += asThreads[i].iCommitted;
	}
	AssertTrue(iCommitted > 0);
	AssertTrue(asThreads[SEALED_TELLERS].iAudits > 0);
	cFinished.Kill();

	iTotal = 0;
	for (i = 0; i < SEALED_ACCOUNTS; i++)
	{
		AssertTrue(pcDatabase->Get((OIndex)(i + 1), &iBalance));
		iTotal += iBalance;
	}
	AssertInt(SEALED_ACCOUNTS * SEALED_BALANCE, iTotal);
	AssertLSize(0, pcDatabase->NumVersions());
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	SafeKill(pcDatabase);
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FillSealedLoaded(char* acData, int iObject, int iVersion)
{
	memset(acData, 'a' + (iObject + iVersion) % 26, SEALED_LOADED_SIZE);
	snprintf(acData, 32, "Object %d version %d", iObject, iVersion);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SetSealedLoaded(CDataConnection* pcConnection, int iObject, int iVersion)
{
	char	acData[SEALED_LOADED_SIZE];

	FillSealedLoaded(acData, iObject, iVersion);
	return pcConnection->Put((OIndex)iObject, acData, SEALED_LOADED_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every object from iFirst on is as it was first written.
//
//////////////////////////////////////////////////////////////////////////
bool AreSealedLoaded(CDataReader* pcReader, int iFirst)
{
	char	acExpected[SEALED_LOADED_SIZE];
	char	acData[SEALED_LOADED_SIZE];
	lsize	uiSize;
	int		i;
	bool	bResult;

	bResult = true;
	for (i = iFirst; i <= SEALED_LOADED; i++)
	{
		FillSealedLoaded(acExpected, i, 0);
		uiSize = 0;
		bResult = bResult && pcReader->Get((OIndex)i, &uiSize, acData, SEALED_LOADED_SIZE);
		bResult = bResult && (uiSize == SEALED_LOADED_SIZE) && (memcmp(acExpected, acData, SEALED_LOADED_SIZE) == 0);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSealedLoaded(CDataReader* pcReader, int iObject, int iVersion)
{
	char	acExpected[SEALED_LOADED_SIZE];
	char	acData[SEALED_LOADED_SIZE];
	lsize	uiSize;

	FillSealedLoaded(acExpected, iObject, iVersion);
	return pcReader->Get((OIndex)iObject, &uiSize, acData, SEALED_LOADED_SIZE) && (memcmp(acExpected, acData, SEALED_LOADED_SIZE) == 0);
}


struct SSealedLater
{
	CCodabase*	pcDatabase;
	CTestStage*	pcStage;
	bool		bSet;
	bool		bRead;
	bool		bCommitted;
	bool		bSnapshot;
};


//////////////////////////////////////////////////////////////////////////
//
// A transaction reads and changes objects while the commit is written, but its own
// commit waits for that one to end, as does a snapshot.
//
//////////////////////////////////////////////////////////////////////////
void SealedLater(void* pvData)
{
	SSealedLater*		psData;
	CWriteTransaction*	pcTransaction;
	CReadTransaction*	pcRead;

	psData = (SSealedLater*)pvData;
	pcTransaction = psData->pcDatabase->BeginWriteTransaction();
	psData->bRead = IsSealedLoaded(pcTransaction, 10, 0);
	psData->bSet = SetSealedLoaded(pcTransaction, 11, 1);
	psData->pcStage->Set(1);
	psData->bCommitted = pcTransaction->Commit();
	psData->pcStage->Set(2);
	SafeKill(pcTransaction);

	pcRead = psData->pcDatabase->BeginReadTransaction();
	psData->bSnapshot = IsSealedLoaded(pcRead, 1, 1) && IsSealedLoaded(pcRead, 11, 1) && !pcRead->Contains(2LL);
	SafeKill(pcRead);
}


//////////////////////////////////////////////////////////////////////////
//
// While a commit writes the files the store is read, from the files as the caches
// are small, and is not changed.  With uiSteps the commit fails after so many of
// its steps, and what is read stays right.
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommitReadsWhileWritten(size uiSteps)
{
	CCodabase*			pcDatabase;
	CReadTransaction*	pcRead;
	CFileUtil			cFileUtil;
	SSealedLater		sLater;
	CTestStage			cStage;
	CNativeThread		cThread;
	SLogConfig			sLogConfig;
	int					i;
	bool				bFails;

	bFails = uiSteps != SIZE_MAX;
	cFileUtil.RemoveDir(SEALED_DIR);
	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No, 8 KB, 64 KB, 64 KB);
	AssertTrue(pcDatabase->Open());
	for (i = 1; i <= SEALED_LOADED; i++)
	{
		AssertTrue(SetSealedLoaded(pcDatabase, i, 0));
	}
	AssertTrue(pcDatabase->CommitSoFar());
	pcRead = pcDatabase->BeginReadTransaction();

	AssertTrue(SetSealedLoaded(pcDatabase, 1, 1));
	AssertTrue(pcDatabase->Remove(2LL));
	AssertTrue(AddSealedString(pcDatabase, SEALED_LOADED + 1, "Added", "Added"));
	pcDatabase->HoldWrites(true);
	if (bFails)
	{
		pcDatabase->StopCommitAfter(uiSteps);
	}
	AssertTrue(pcDatabase->StartCommit());
	while (!pcDatabase->IsWriting())
	{
		ThreadYield();
	}

	//Not the first ones: reading locks them, and the other transaction wants them.
	AssertTrue(AreSealedLoaded(pcDatabase, 12));
	AssertTrue(IsSealedLoaded(pcDatabase, 1, 1));
	AssertFalse(pcDatabase->Contains(2LL));
	AssertLong(SEALED_LOADED + 1, pcDatabase->GetIndex("Added"));
	AssertTrue(AreSealedLoaded(pcRead, 1));
	AssertFalse(pcRead->Contains((OIndex)(SEALED_LOADED + 1)));
	AssertTrue(SetSealedLoaded(pcDatabase, 3, 1));
	AssertTrue(IsSealedLoaded(pcDatabase, 3, 1));
	AssertInt(CP_UnderWay, pcDatabase->CommitProgress());

	if (!bFails)
	{
		memset(&sLater, 0, sizeof(SSealedLater));
		cStage.Init();
		sLater.pcDatabase = pcDatabase;
		sLater.pcStage = &cStage;
		cThread.Init();
		AssertTrue(cThread.Start(SealedLater, &sLater, SEALED_STACK));
		cStage.WaitFor(1);
		AssertTrue(sLater.bRead);
		AssertTrue(sLater.bSet);
		ThreadSleep(20);
		AssertInt(1, cStage.Get());
		AssertTrue(pcDatabase->IsWriting());

		pcDatabase->HoldWrites(false);
		AssertTrue(AreSealedLoaded(pcDatabase, 12));
		cThread.Join();
		cThread.Kill();
		cStage.Kill();
		AssertTrue(sLater.bCommitted);
		AssertTrue(sLater.bSnapshot);
		AssertTrue(AreSealedLoaded(pcRead, 1));
		SafeKill(pcRead);
		AssertTrue(IsSealedLoaded(pcDatabase, 11, 1));
		AssertTrue(pcDatabase->Close());
		AssertFalse(pcDatabase->IsWriting());
	}
	else
	{
		sLogConfig = gcLogger.SetSilent();
		pcDatabase->HoldWrites(false);
		while (pcDatabase->CommitProgress() == CP_UnderWay)
		{
			ThreadYield();
		}
		AssertInt(CP_Failed, pcDatabase->CommitProgress());
		AssertTrue(pcDatabase->IsFailed());
		AssertTrue(AreSealedLoaded(pcRead, 1));
		SafeKill(pcRead);
	}
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create(SEALED_DIR, DS_No, 8 KB, 64 KB, 64 KB);
	if (bFails)
	{
		gcLogger.SetConfig(&sLogConfig);
	}
	AssertNotNull(pcDatabase);
	AssertTrue(AreSealedLoaded(pcDatabase, 12));
	AssertTrue(IsSealedLoaded(pcDatabase, 3, bFails ? 0 : 1));
	if (!bFails)
	{
		AssertTrue(IsSealedLoaded(pcDatabase, 1, 1));
		AssertFalse(pcDatabase->Contains(2LL));
		AssertTrue(IsSealedLoaded(pcDatabase, 11, 1));
	}
	SafeKill(pcDatabase);
}
#endif // __LIBC65__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSealedCommit(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	TypeConverterInit();
	MemoryInit();

	TestSealedCommitSees(false);
	TestSealedCommitSees(true);
	TestSealedCommitKilled();
	TestSealedCommitRules();
	TestSealedCommitLocks();
	TestSealedCommitSoFarFails();
	TestSealedCommitCrash();
	TestSealedCommitRandom(1);
	TestSealedCommitRandom(20261225);
	TestSealedCommitChangedInCall();
#ifndef __LIBC65__
	TestSealedCommitReadsWhileWritten(SIZE_MAX);
	TestSealedCommitReadsWhileWritten(0);
	TestSealedCommitReadsWhileWritten(3);
	TestSealedCommitReadsWhileWritten(12);
#endif // __LIBC65__
	TestSealedCommitBank();
	AssertTrue(cFileUtil.RemoveDir(SEALED_DIR));

	MemoryKill();
	TypeConverterKill();
	TestStatistics();
}

