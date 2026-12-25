#include <stdio.h>
#ifdef LINUX_GNU
#include <sys/stat.h>
#endif // LINUX_GNU
#include "BaseLib/DataMemory.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/WriteTransaction.h"
#include "TestLib/Assert.h"
#include "TestTransactionHelper.h"


#define WRITE_TRANSACTION_DIR	"Output" _FS_ "WriteTransaction"


//Volatile, so that a compiler can't warn of the size.
#ifdef BUILD_64
static volatile lsize	guiTooMuchMemory = MAX_LSIZE / 2;
#else
static volatile lsize	guiTooMuchMemory = 0xF0000000;
#endif // BUILD_64


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionCommit(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	char				szUno[] = "Uno";
	char				szThree[] = "Three";
	char				szName[64];
	size				uiNameLength;

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertNotNull(pcTransaction);
	AssertTrue(pcTransaction->IsActive());
	AssertTrue(pcTransaction->Set(1LL, szUno, strlen(szUno) + 1));
	AssertTrue(pcTransaction->Add(3LL, "Gamma", szThree, strlen(szThree) + 1));
	AssertTrue(pcTransaction->Remove(2LL));

	//The transaction sees its own changes.
	AssertTransactionString(pcTransaction, 1LL, szUno);
	AssertTransactionString(pcTransaction, 3LL, szThree);
	AssertFalse(pcTransaction->Contains(2LL));
	AssertLong(3LL, pcTransaction->GetIndex("Gamma"));
	AssertTrue(pcTransaction->GetName(1LL, szName, &uiNameLength, 64));
	AssertString("Alpha", szName);

	//Nobody else sees them before the commit.
	AssertStoredString(pcDatabase, 1LL, "One");
	AssertFalse(pcDatabase->Contains(3LL));
	AssertTrue(pcDatabase->Contains(2LL));

	AssertTrue(pcTransaction->Commit());
	AssertFalse(pcTransaction->IsActive());
	SafeKill(pcTransaction);

	AssertStoredString(pcDatabase, 1LL, szUno);
	AssertStoredString(pcDatabase, 3LL, szThree);
	AssertFalse(pcDatabase->Contains(2LL));
	AssertLong(3LL, pcDatabase->GetIndex("Gamma"));
	SafeKill(pcDatabase);

	//The commit is durable.
	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertNotNull(pcDatabase);
	AssertStoredString(pcDatabase, 1LL, szUno);
	AssertStoredString(pcDatabase, 3LL, szThree);
	AssertFalse(pcDatabase->Contains(2LL));
	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionAbort(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	char				szChanged[] = "Changed";
	SLogConfig			sLogConfig;

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(1LL, szChanged, strlen(szChanged) + 1));
	AssertTrue(pcTransaction->Remove(2LL));
	pcTransaction->Abort();
	AssertFalse(pcTransaction->IsActive());

	//A finished transaction cannot be changed or committed.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Set(1LL, szChanged, strlen(szChanged) + 1));
	AssertFalse(pcTransaction->Commit());
	gcLogger.SetConfig(&sLogConfig);
	SafeKill(pcTransaction);
	AssertStoredString(pcDatabase, 1LL, "One");
	AssertTrue(pcDatabase->Contains(2LL));

	//Killing a transaction before it commits aborts it and lets the next writer in.
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Remove(1LL));
	SafeKill(pcTransaction);
	AssertTrue(pcDatabase->Contains(1LL));

	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertNotNull(pcTransaction);
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertStoredString(pcDatabase, 1LL, "One");
	AssertTrue(pcDatabase->Contains(2LL));
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionRules(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	SLogConfig			sLogConfig;
	char				szBad[] = "Bad";
	char				szNew[] = "New";
	char				szLonger[] = "Longer data";
	char				szReplaced[] = "Replaced";
	char				szResult[256];
	lsize				uiDataSize;

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Add(1LL, szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Add(5LL, "Alpha", szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Add(INVALID_O_INDEX, szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Add(5LL, NULL, 0));
	AssertFalse(pcTransaction->Set(9LL, szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Set("Missing", szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Put(1LL, "Beta", szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Put(2LL, "Alpha", szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Put(1LL, (char*)NULL, szBad, strlen(szBad) + 1));
	AssertFalse(pcTransaction->Remove(9LL));
	gcLogger.SetConfig(&sLogConfig);

	//A name added in the transaction cannot be added again.
	AssertTrue(pcTransaction->Add(5LL, "Epsilon", szNew, strlen(szNew) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Add(6LL, "Epsilon", szNew, strlen(szNew) + 1));
	gcLogger.SetConfig(&sLogConfig);

	//Set with no size keeps the size, Put changes an existing object.
	AssertTrue(pcTransaction->Set(5LL, szBad));
	AssertTrue(pcTransaction->Get(5LL, &uiDataSize, NULL, 0));
	AssertLSize(4, uiDataSize);
	AssertTrue(pcTransaction->Put(5LL, "Epsilon", szLonger, strlen(szLonger) + 1));
	AssertTrue(pcTransaction->Get("Epsilon", &uiDataSize, szResult, 256));
	AssertLSize(12, uiDataSize);
	AssertString(szLonger, szResult);

	//An object added and removed in the same transaction never reaches the Codabase.
	AssertTrue(pcTransaction->Add(7LL, szNew, strlen(szNew) + 1));
	AssertTrue(pcTransaction->Remove(7LL));
	AssertFalse(pcTransaction->Contains(7LL));

	//A stored object removed and added again with another name replaces it.  Its old name is free to use.
	AssertTrue(pcTransaction->Remove("Alpha"));
	AssertFalse(pcTransaction->Contains("Alpha"));
	AssertTrue(pcTransaction->Add(1LL, "Omega", szReplaced, strlen(szReplaced) + 1));
	AssertTrue(pcTransaction->Add(8LL, "Alpha", szNew, strlen(szNew) + 1));
	AssertTrue(pcTransaction->Add(9LL, szNew, strlen(szNew) + 1));

	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);

	AssertStoredString(pcDatabase, 1LL, szReplaced);
	AssertLong(1LL, pcDatabase->GetIndex("Omega"));
	AssertLong(8LL, pcDatabase->GetIndex("Alpha"));
	AssertLong(5LL, pcDatabase->GetIndex("Epsilon"));
	AssertFalse(pcDatabase->Contains(7LL));
	AssertStoredString(pcDatabase, 9LL, szNew);
	AssertLong(5, pcDatabase->NumIndices());
	AssertLong(3, pcDatabase->NumNames());
	AssertTrue(pcDatabase->ValidateIdentifiers());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionIteration(void)
{
	CCodabase*				pcDatabase;
	CWriteTransaction*		pcTransaction;
	CFileUtil				cFileUtil;
	SIndexTreeFileIterator	sIter;
	char					szData[256];
	char					szKey[MAX_KEY_SIZE + 1];
	lsize					iDataSize;
	OIndex					oi;
	char					szUno[] = "Uno";
	char					szThree[] = "Three";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(1LL, szUno, strlen(szUno) + 1));
	AssertTrue(pcTransaction->Add(3LL, "Gamma", szThree, strlen(szThree) + 1));
	AssertTrue(pcTransaction->Remove(2LL));

	//Iteration shows the transaction's own changes, in index order.
	memset(szData, 0, 256);
	oi = pcTransaction->StartIndexIteration(&sIter, szData, &iDataSize, 256);
	AssertLong(1LL, oi);
	AssertString(szUno, szData);
	AssertLSize(4, iDataSize);
	memset(szData, 0, 256);
	oi = pcTransaction->IndexIterate(&sIter, szData, &iDataSize, 256);
	AssertLong(3LL, oi);
	AssertString(szThree, szData);
	AssertLong(INVALID_O_INDEX, pcTransaction->IndexIterate(&sIter, szData, &iDataSize, 256));

	//Names are in name order.  A removed name is not shown.
	AssertTrue(pcTransaction->StartNameIteration(&sIter, szKey, &oi));
	AssertString("Alpha", szKey);
	AssertLong(1LL, oi);
	AssertTrue(pcTransaction->NameIterate(&sIter, szKey, &oi));
	AssertString("Gamma", szKey);
	AssertLong(3LL, oi);
	AssertFalse(pcTransaction->NameIterate(&sIter, szKey, &oi));

	AssertTrue(pcTransaction->Remove("Alpha"));
	AssertTrue(pcTransaction->StartNameIteration(&sIter, szKey, &oi));
	AssertString("Gamma", szKey);
	AssertFalse(pcTransaction->NameIterate(&sIter, szKey, &oi));
	sIter.Kill();

	pcTransaction->Abort();
	SafeKill(pcTransaction);
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionDirectSession(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	SLogConfig			sLogConfig;
	char				szDirect[] = "Direct";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	//Writing directly needs a session.  Reading does not.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Add(9LL, szDirect, strlen(szDirect) + 1));
	AssertFalse(pcDatabase->Close());
	gcLogger.SetConfig(&sLogConfig);
	AssertStoredString(pcDatabase, 1LL, "One");

	//The thread that has the session cannot begin a transaction, or open a second session: it would wait for itself.
	AssertTrue(pcDatabase->Open());
	sLogConfig = gcLogger.SetSilent();
	AssertNull(pcDatabase->BeginWriteTransaction());
	AssertFalse(pcDatabase->Open());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcDatabase->Add(9LL, szDirect, strlen(szDirect) + 1));
	AssertTrue(pcDatabase->Close());

	//Nor can the thread with a transaction open a session.
	pcTransaction = pcDatabase->BeginWriteTransaction();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Open());
	AssertFalse(pcDatabase->Add(10LL, szDirect, strlen(szDirect) + 1));
	gcLogger.SetConfig(&sLogConfig);
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertStoredString(pcDatabase, 9LL, szDirect);
	AssertFalse(pcDatabase->Contains(10LL));
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// CommitSoFar commits what a transaction or the direct session has
// written, durably, releases its locks and goes on: what it writes after
// is the next commit's, and what it committed isn't committed again.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionCommitSoFar(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CWriteTransaction*	pcOther;
	CFileUtil			cFileUtil;
	SLogConfig			sLogConfig;
	char				szUno[] = "Uno";
	char				szOther[] = "Other";
	char				szThree[] = "Three";
	char				szDirect[] = "Direct";
	char				szLost[] = "Lost";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(1LL, szUno, strlen(szUno) + 1));
	AssertTrue(pcTransaction->CommitSoFar());
	AssertTrue(pcTransaction->IsActive());
	AssertStoredString(pcDatabase, 1LL, szUno);

	//Its lock on 1 is released: a younger transaction changes it without dying.
	pcOther = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcOther->Set(1LL, szOther, strlen(szOther) + 1));
	AssertTrue(pcOther->Commit());
	AssertFalse(pcOther->HasDied());
	SafeKill(pcOther);

	//What it committed isn't committed again.
	//noinspection DuplicatedCode: a test's steps read as the case they check; TestWriteTransactionCommit's are its own.
	AssertTrue(pcTransaction->Add(3LL, "Gamma", szThree, strlen(szThree) + 1));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	AssertStoredString(pcDatabase, 1LL, szOther);
	AssertStoredString(pcDatabase, 3LL, szThree);

	//The direct session: without one there is nothing to commit.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->CommitSoFar());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(9LL, szDirect, strlen(szDirect) + 1));
	AssertTrue(pcDatabase->CommitSoFar());
	AssertTrue(pcDatabase->Set(9LL, szLost, strlen(szLost) + 1));
	AssertTrue(pcDatabase->Add(10LL, szLost, strlen(szLost) + 1));
	AssertStoredString(pcDatabase, 9LL, szLost);

	//Killed without Close, as in a crash: only the commit so far is kept.
	SafeKill(pcDatabase);
	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertNotNull(pcDatabase);
	AssertStoredString(pcDatabase, 9LL, szDirect);
	AssertFalse(pcDatabase->Contains(10LL));
	AssertStoredString(pcDatabase, 1LL, szOther);
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionCommitFails(void)
{
#ifdef LINUX_GNU
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	SLogConfig			sLogConfig;
	char				szLost[] = "Lost";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	//The commit cannot create its start mark, so it fails part way.
	chmod(WRITE_TRANSACTION_DIR _FS_ "Primary", 0555);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(1LL, szLost, strlen(szLost) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Commit());
	gcLogger.SetConfig(&sLogConfig);
	SafeKill(pcTransaction);
	chmod(WRITE_TRANSACTION_DIR _FS_ "Primary", 0755);

	//The Codabase is read only until it is initialised and started again.
	AssertTrue(pcDatabase->IsFailed());
	sLogConfig = gcLogger.SetSilent();
	AssertNull(pcDatabase->BeginWriteTransaction());
	AssertFalse(pcDatabase->Open());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcDatabase->Contains(2LL));
	SafeKill(pcDatabase);

	//Starting again recovers the state before the failed commit.
	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertNotNull(pcDatabase);
	AssertFalse(pcDatabase->IsFailed());
	AssertStoredString(pcDatabase, 1LL, "One");
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertNotNull(pcTransaction);
	AssertTrue(pcTransaction->Set(1LL, szLost, strlen(szLost) + 1));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	AssertStoredString(pcDatabase, 1LL, szLost);
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
// A Put of no bytes on a new index is refused, and the commit goes on without
// it.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionPutEmpty(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	char				szData[] = "Data";
	SLogConfig			sLogConfig;
	CFileUtil			cFileUtil;

	pcDatabase = CreateTransactionTestCodabase("Output" _FS_ "WriteTransactionEmpty", DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Put(7LL, szData, 0));
	AssertFalse(pcTransaction->Put(8LL, NULL, 5));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcTransaction->Contains(7LL));
	AssertTrue(pcTransaction->Put(9LL, szData, 5));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	//noinspection DuplicatedCode: a test's steps read as the case they check.
	AssertFalse(pcDatabase->IsFailed());
	AssertStoredString(pcDatabase, 9LL, szData);
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "WriteTransactionEmpty"));
}


//////////////////////////////////////////////////////////////////////////
//
// An index no record can have is refused at once, and the commit goes on
// without it.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionPutBadIndex(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	char				szData[] = "Data";
	SLogConfig			sLogConfig;
	CFileUtil			cFileUtil;

	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Put(INVALID_O_INDEX, szData, 5));
	AssertFalse(pcTransaction->Put(NULL_O_INDEX, szData, 5));
	AssertFalse(pcTransaction->Put(INVALID_O_INDEX, "Bad", szData, 5));
	AssertFalse(pcTransaction->Put(NULL_O_INDEX, "Bad", szData, 5));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcTransaction->Put(9LL, szData, 5));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	AssertStoredString(pcDatabase, 9LL, szData);
	AssertFalse(pcDatabase->IsFailed());
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// The longest name can be added, found and committed; one longer is refused
// when it is added, not when the transaction commits.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionLongName(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	char				szData[] = "Data";
	SLogConfig			sLogConfig;
	CFileUtil			cFileUtil;
	CChars				szName;
	CChars				szLonger;

	szName.Init('N', MAX_KEY_SIZE - 1);
	szLonger.Init('L', MAX_KEY_SIZE);

	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Add(9LL, szLonger.Text(), szData, 5));
	AssertFalse(pcTransaction->Put(9LL, szLonger.Text(), szData, 5));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcTransaction->Contains(9LL));
	AssertTrue(pcTransaction->Add(9LL, szName.Text(), szData, 5));
	AssertLong(9LL, pcTransaction->GetIndex(szName.Text()));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	AssertFalse(pcDatabase->IsFailed());
	AssertLong(9LL, pcDatabase->GetIndex(szName.Text()));
	SafeKill(pcDatabase);

	szLonger.Kill();
	szName.Kill();
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// Empties the directory's file of the smallest records with the extension:
// a file is named after its records' size.
//
//////////////////////////////////////////////////////////////////////////
void WriteTransactionEmptySmallest(const char* szSubDirectory, const char* szExtension)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	CChars		szName;
	size		i;
	size		uiSmallest;
	int			iSize;
	int			iSmallest;
	FILE*		psFile;

	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(szSubDirectory, szExtension, &aszFiles);
	uiSmallest = 0;
	iSmallest = 0;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szName.Init();
		cFileUtil.GetFileName(&szName, aszFiles.GetText(i));
		iSize = atoi(szName.Text());
		if ((iSmallest == 0) || (iSize < iSmallest))
		{
			iSmallest = iSize;
			uiSmallest = i;
		}
		szName.Kill();
	}
	AssertTrue(iSmallest > 0);
	if (iSmallest > 0)
	{
		psFile = fopen(aszFiles.GetText(uiSmallest), "wb");
		AssertNotNull(psFile);
		fclose(psFile);
	}
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An iteration of a store that can't all be read doesn't pass for a whole
// one.  bIndices: the store's index is whole all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionIterationUnread(const char* szSubDirectory, const char* szExtension, bool bNames, bool bIndices)
{
	CCodabase*				pcDatabase;
	CWriteTransaction*		pcTransaction;
	CReadTransaction*		pcRead;
	SIndexTreeFileIterator	sIter;
	SLogConfig				sLogConfig;
	CFileUtil				cFileUtil;
	OIndex					oi;
	int						iRecords;
	int						iStored;
	char					szUno[] = "Uno";

	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertLong(1LL, pcTransaction->StartIndexIteration(&sIter, NULL, NULL, 0));
	AssertLong(2LL, pcTransaction->IndexIterate(&sIter, NULL, NULL, 0));
	AssertLong(INVALID_O_INDEX, pcTransaction->IndexIterate(&sIter, NULL, NULL, 0));
	AssertFalse(pcTransaction->HasIterationFailed());
	AssertTrue(pcTransaction->StartNameIteration(&sIter, NULL, &oi));
	AssertFalse(pcTransaction->NameIterate(&sIter, NULL, &oi));
	AssertFalse(pcTransaction->HasIterationFailed());
	sIter.Init();
	AssertLong(1LL, pcDatabase->NextStoredIndex(&sIter));
	AssertLong(2LL, pcDatabase->NextStoredIndex(&sIter));
	AssertLong(INVALID_O_INDEX, pcDatabase->NextStoredIndex(&sIter));
	AssertFalse(sIter.bPassedOver);
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	SafeKill(pcDatabase);

	WriteTransactionEmptySmallest(szSubDirectory, szExtension);
	pcDatabase = CCodabaseFactory::Create(WRITE_TRANSACTION_DIR, DS_No);
	AssertNotNull(pcDatabase);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	sLogConfig = gcLogger.SetSilent();
	iRecords = 0;
	if (bNames)
	{
		if (pcTransaction->StartNameIteration(&sIter, NULL, &oi))
		{
			iRecords++;
		}
	}
	else
	{
		oi = pcTransaction->StartIndexIteration(&sIter, NULL, NULL, 0);
		while (oi != INVALID_O_INDEX)
		{
			iRecords++;
			oi = pcTransaction->IndexIterate(&sIter, NULL, NULL, 0);
		}
	}

	//The walk of the index alone doesn't read the records.
	sIter.Init();
	iStored = 0;
	while (pcDatabase->NextStoredIndex(&sIter) != INVALID_O_INDEX)
	{
		iStored++;
	}
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(bIndices ? 2 : 0, iStored);
	AssertBool(!bIndices, sIter.bPassedOver);
	AssertTrue(iRecords < (bNames ? 1 : 2));
	AssertTrue(pcTransaction->HasIterationFailed());

	//A read transaction tells of it too, until an iteration of the kind that failed is started again.
	pcRead = pcDatabase->BeginReadTransaction();
	AssertNotNull(pcRead);
	AssertFalse(pcRead->HasIterationFailed());
	sLogConfig = gcLogger.SetSilent();
	if (bNames)
	{
		AssertFalse(pcRead->StartNameIteration(&sIter, NULL, &oi));
		AssertTrue(pcRead->HasIterationFailed());
		pcRead->StartIndexIteration(&sIter, NULL, NULL, 0);
	}
	else
	{
		iRecords = 0;
		oi = pcRead->StartIndexIteration(&sIter, NULL, NULL, 0);
		while (oi != INVALID_O_INDEX)
		{
			iRecords++;
			oi = pcRead->IndexIterate(&sIter, NULL, NULL, 0);
		}
		AssertTrue(iRecords < 2);
		AssertTrue(pcRead->HasIterationFailed());
		pcRead->StartNameIteration(&sIter, NULL, &oi);
	}
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcRead->HasIterationFailed());
	pcTransaction->Abort();
	SafeKill(pcTransaction);

	if (bNames)
	{
		//The open read transaction can't be given the name as it was, so the record isn't changed.
		pcTransaction = pcDatabase->BeginWriteTransaction();
		sLogConfig = gcLogger.SetSilent();
		AssertTrue(pcTransaction->Set(1LL, szUno, strlen(szUno) + 1));
		AssertFalse(pcTransaction->Commit());
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(pcDatabase->IsFailed());
		SafeKill(pcTransaction);
		AssertStoredString(pcDatabase, 1LL, "One");
	}
	SafeKill(pcRead);
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// An iteration that comes to a record it isn't given the lock of ends there,
// and says so.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionIterationRefused(void)
{
	CCodabase*				pcDatabase;
	CWriteTransaction*		pcTransaction;
	CWriteTransaction*		pcHolder;
	SIndexTreeFileIterator	sIter;
	SLogConfig				sLogConfig;
	CFileUtil				cFileUtil;

	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	pcHolder = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcHolder->Lock(1LL, LM_Exclusive));

	//The older transaction would wait for one of its own thread.
	sLogConfig = gcLogger.SetSilent();
	AssertLong(INVALID_O_INDEX, pcTransaction->StartIndexIteration(&sIter, NULL, NULL, 0));
	AssertTrue(pcTransaction->HasIterationFailed());
	AssertFalse(pcTransaction->HasDied());
	AssertLong(INVALID_O_INDEX, pcTransaction->IndexIterate(&sIter, NULL, NULL, 0));
	gcLogger.SetConfig(&sLogConfig);
	pcHolder->Abort();
	SafeKill(pcHolder);

	//A record that was removed is passed over, and the iteration reaches the end.
	AssertTrue(pcTransaction->Remove(1LL));
	AssertLong(2LL, pcTransaction->StartIndexIteration(&sIter, NULL, NULL, 0));
	AssertLong(INVALID_O_INDEX, pcTransaction->IndexIterate(&sIter, NULL, NULL, 0));
	AssertFalse(pcTransaction->HasIterationFailed());

	pcTransaction->Abort();
	SafeKill(pcTransaction);
	sIter.Kill();
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// Transactions still alive when their Codabase is killed end with it.  They do
// nothing more, and can still be killed.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionCodabaseKilled(void)
{
	CCodabase*				pcDatabase;
	CWriteTransaction*		pcWriter;
	CWriteTransaction*		pcCommitted;
	CReadTransaction*		pcReader;
	char					szData[] = "Data";
	char					szResult[256];
	SLogConfig				sLogConfig;
	SIndexTreeFileIterator	sIter;
	lsize					uiSize;
	OIndex					oi;
	CChars					szName;
	CFileUtil				cFileUtil;

	pcDatabase = CreateTransactionTestCodabase("Output" _FS_ "CodabaseKilledFirst", DS_No);
	pcCommitted = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcCommitted->Put(100LL, "Name", szData, 5));
	AssertTrue(pcCommitted->Commit());
	pcReader = pcDatabase->BeginReadTransaction();
	AssertTrue(pcReader->Get(100LL, szResult));
	pcWriter = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcWriter->Set(100LL, szData, 5));
	SafeKill(pcDatabase);

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcWriter->IsActive());
	AssertFalse(pcWriter->HasDied());
	AssertFalse(pcWriter->Get(100LL, szResult));
	AssertFalse(pcWriter->Set(100LL, szData, 5));
	AssertFalse(pcWriter->Commit());
	AssertFalse(pcWriter->Restart());
	AssertFalse(pcCommitted->Commit());
	AssertLong(INVALID_O_INDEX, pcWriter->StartIndexIteration(&sIter, szResult, &uiSize, 256));
	sIter.Kill();
	oi = 100LL;
	AssertFalse(pcWriter->StartNameIteration(&sIter, szResult, &oi));
	AssertLong(INVALID_O_INDEX, oi);
	sIter.Kill();
	AssertFalse(pcReader->Get(100LL, szResult));
	AssertFalse(pcReader->Get(100LL, &uiSize, szResult, 256));
	AssertFalse(pcReader->Contains(100LL));
	AssertFalse(pcReader->Contains("Name"));
	AssertLong(INVALID_O_INDEX, pcReader->GetIndex("Name"));
	szName.Init();
	AssertFalse(pcReader->GetName(100LL, &szName));
	szName.Kill();
	AssertLong(INVALID_O_INDEX, pcReader->StartIndexIteration(&sIter, szResult, &uiSize, 256));
	sIter.Kill();
	oi = 100LL;
	AssertFalse(pcReader->StartNameIteration(&sIter, szResult, &oi));
	AssertLong(INVALID_O_INDEX, oi);
	sIter.Kill();
	gcLogger.SetConfig(&sLogConfig);
	//noinspection DuplicatedCode: a test's steps read as the case they check.
	SafeKill(pcWriter);
	SafeKill(pcCommitted);
	SafeKill(pcReader);
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseKilledFirst"));
}


//////////////////////////////////////////////////////////////////////////
//
// A session is told whether what it holds is a whole world, and commits only
// one that is.  Another is kept by CommitSoFar and dropped by Close.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionWorldState(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;
	char		szWhole[] = "Whole";
	char		szPart[] = "Part";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);

	//With no session there is nothing to tell.
	pcDatabase->SetWorldState(WS_Partial);

	//Part of a change isn't committed until it is whole.
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(20LL, szPart, strlen(szPart) + 1));
	pcDatabase->SetWorldState(WS_Partial);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->CommitSoFar());
	gcLogger.SetConfig(&sLogConfig);
	AssertStoredString(pcDatabase, 20LL, szPart);
	AssertTrue(pcDatabase->Set(20LL, szWhole, strlen(szWhole) + 1));
	pcDatabase->SetWorldState(WS_Whole);
	AssertTrue(pcDatabase->CommitSoFar());

	//Closed with part of a change: none of it is stored, and that is an error.
	pcDatabase->SetWorldState(WS_Partial);
	AssertTrue(pcDatabase->Set(20LL, szPart, strlen(szPart) + 1));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Close());
	gcLogger.SetConfig(&sLogConfig);
	AssertStoredString(pcDatabase, 20LL, szWhole);
	AssertFalse(pcDatabase->IsFailed());

	//The rest discarded, it isn't an error.  Nothing makes the session whole again.
	AssertTrue(pcDatabase->Open());
	pcDatabase->SetWorldState(WS_Partial);
	AssertTrue(pcDatabase->Remove(20LL));
	pcDatabase->SetWorldState(WS_Discarded);
	pcDatabase->SetWorldState(WS_Whole);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->CommitSoFar());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pcDatabase->Close());
	AssertStoredString(pcDatabase, 20LL, szWhole);

	//A whole world with nothing written since is committed though the rest is discarded.
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(21LL, szWhole, strlen(szWhole) + 1));
	pcDatabase->SetWorldState(WS_Whole);
	pcDatabase->SetWorldState(WS_Discarded);
	AssertTrue(pcDatabase->Close());
	AssertStoredString(pcDatabase, 21LL, szWhole);

	//Part of a change written over a whole world: both are dropped, and that is an error.
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(22LL, szWhole, strlen(szWhole) + 1));
	pcDatabase->SetWorldState(WS_Partial);
	AssertTrue(pcDatabase->Remove(21LL));
	pcDatabase->SetWorldState(WS_Discarded);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Close());
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcDatabase->Contains(22LL));
	AssertStoredString(pcDatabase, 21LL, szWhole);

	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// HasRecord answers as Contains does, and locks nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionHasRecord(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	char				szNew[] = "New";

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	AssertTrue(pcDatabase->HasRecord(1LL));
	AssertFalse(pcDatabase->HasRecord(30LL));

	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->HasRecord(1LL));
	AssertFalse(pcDatabase->HasRecord(30LL));
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	AssertTrue(pcDatabase->Contains(1LL));
	AssertSize(1, pcDatabase->GetLockManager()->NumLocked());
	AssertTrue(pcDatabase->Remove(1LL));
	AssertTrue(pcDatabase->Add(30LL, szNew, strlen(szNew) + 1));
	AssertFalse(pcDatabase->HasRecord(1LL));
	AssertTrue(pcDatabase->HasRecord(30LL));
	AssertTrue(pcDatabase->Close());
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());

	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->HasRecord(30LL));
	AssertFalse(pcTransaction->HasRecord(1LL));
	AssertSize(0, pcDatabase->GetLockManager()->NumLocked());
	//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
	SafeKill(pcTransaction);

	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes that wait for a commit: each change's index, name and data.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionUncommittedBytes(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	lsize				uiIndex;
	char				szTen[] = "0123456789";

	uiIndex = sizeof(OIndex);
	//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	AssertTrue(pcDatabase->UncommittedBytes() == 0);

	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->UncommittedBytes() == 0);
	AssertTrue(pcDatabase->Add(40LL, szTen, 10));
	AssertTrue(pcDatabase->UncommittedBytes() == uiIndex + 10);
	AssertTrue(pcDatabase->Add(41LL, "Four", szTen, 10));
	AssertTrue(pcDatabase->UncommittedBytes() == uiIndex * 2 + 24);

	//Written again, a record counts once.  One that was never stored is forgotten when it is removed.
	AssertTrue(pcDatabase->Set(40LL, szTen, 3));
	AssertTrue(pcDatabase->UncommittedBytes() == uiIndex * 2 + 17);
	AssertTrue(pcDatabase->Remove(40LL));
	AssertTrue(pcDatabase->UncommittedBytes() == uiIndex + 14);
	AssertTrue(pcDatabase->Remove(1LL));
	AssertTrue(pcDatabase->UncommittedBytes() == uiIndex * 2 + 14);
	AssertTrue(pcDatabase->CommitSoFar());
	AssertTrue(pcDatabase->UncommittedBytes() == 0);

	AssertTrue(pcDatabase->Close());

	//Another transaction's aren't the session's.
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Set(41LL, szTen, 10));
	AssertTrue(pcTransaction->UncommittedBytes() == uiIndex + 14);
	AssertTrue(pcDatabase->UncommittedBytes() == 0);
	pcTransaction->Abort();
	AssertTrue(pcTransaction->UncommittedBytes() == 0);
	SafeKill(pcTransaction);

	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A record found by its name whose lock is refused isn't said not to exist.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionSetNameRefused(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CWriteTransaction*	pcHolder;
	SLogConfig			sLogConfig;
	CMemoryFile			cLog;
	CFileUtil			cFileUtil;
	char				szData[] = "Data";
	char				szLog[1024];

	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcTransaction->Put(100LL, "Name", szData, 5));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	pcHolder = pcDatabase->BeginWriteTransaction();
	AssertTrue(pcHolder->Lock(100LL, LM_Exclusive));

	//The older transaction would wait for one of its own thread.
	sLogConfig = gcLogger.SetSilent();
	cLog.Init();
	gcLogger.AddOutput(&cLog);
	AssertFalse(pcTransaction->Set("Name", szData, 5));
	AssertFalse(pcTransaction->Set("Missing", szData, 5));
	gcLogger.RemoveOutput(&cLog);
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcTransaction->HasDied());

	memset(szLog, 0, sizeof(szLog));
	AssertTrue(cLog.Open(EFM_Read));
	cLog.Read(szLog, 1, sizeof(szLog) - 1);
	AssertTrue(cLog.Close());
	cLog.Kill();
	AssertNotNull(strstr(szLog, "Cannot lock Index [100]"));
	AssertNull(strstr(szLog, "Cannot Set Name [Name]"));
	AssertNotNull(strstr(szLog, "Cannot Set Name [Missing].  It does not exist."));

	pcHolder->Abort();
	SafeKill(pcHolder);
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	AssertFalse(pcDatabase->IsFailed());
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A change there is no memory for leaves the transaction as it was, the names
// with it: one it hadn't changed, and one it had removed.
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransactionNoMemory(void)
{
	CCodabase*			pcDatabase;
	CWriteTransaction*	pcTransaction;
	CFileUtil			cFileUtil;
	SLogConfig			sLogConfig;
	char				szUno[] = "Uno";
	char				szThree[] = "Three";
	lsize				uiMaxDebugAllocatorSize;

	cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR);
	pcDatabase = CreateTransactionTestCodabase(WRITE_TRANSACTION_DIR, DS_No);
	pcTransaction = pcDatabase->BeginWriteTransaction();
	AssertNotNull(pcTransaction);
	AssertTrue(pcTransaction->Set(2LL, szUno, strlen(szUno) + 1));
	AssertTrue(pcTransaction->Remove(1LL));

	//A debug build breaks on an allocation as big as these.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcTransaction->Set(2LL, szUno, guiTooMuchMemory));
	AssertFalse(pcTransaction->Add(3LL, "Gamma", szThree, guiTooMuchMemory));
	AssertFalse(pcTransaction->Add(3LL, "Alpha", szThree, guiTooMuchMemory));
	gcLogger.SetConfig(&sLogConfig);
	InitAllocatorDebug(uiMaxDebugAllocatorSize);

	AssertTransactionString(pcTransaction, 2LL, szUno);
	AssertFalse(pcTransaction->Contains(3LL));
	AssertFalse(pcTransaction->Contains("Gamma"));
	AssertFalse(pcTransaction->Contains("Alpha"));

	AssertTrue(pcTransaction->Add(3LL, "Alpha", szThree, strlen(szThree) + 1));
	AssertTrue(pcTransaction->Commit());
	SafeKill(pcTransaction);
	AssertStoredString(pcDatabase, 2LL, szUno);
	AssertStoredString(pcDatabase, 3LL, szThree);
	AssertLong(3LL, pcDatabase->GetIndex("Alpha"));
	AssertFalse(pcDatabase->Contains("Gamma"));
	AssertFalse(pcDatabase->Contains(1LL));
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(WRITE_TRANSACTION_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWriteTransaction(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestWriteTransactionCommit();
	TestWriteTransactionAbort();
	TestWriteTransactionRules();
	TestWriteTransactionIteration();
	TestWriteTransactionDirectSession();
	TestWriteTransactionCommitSoFar();
	TestWriteTransactionWorldState();
	TestWriteTransactionHasRecord();
	TestWriteTransactionUncommittedBytes();
	TestWriteTransactionCommitFails();
	TestWriteTransactionPutEmpty();
	TestWriteTransactionPutBadIndex();
	TestWriteTransactionLongName();
	TestWriteTransactionIterationRefused();
	TestWriteTransactionIterationUnread(WRITE_TRANSACTION_DIR _FS_"Primary" _FS_"Index", "IDAT", false, false);
	TestWriteTransactionIterationUnread(WRITE_TRANSACTION_DIR _FS_"Primary" _FS_"Index", "DAT", false, true);
	TestWriteTransactionIterationUnread(WRITE_TRANSACTION_DIR _FS_"Primary" _FS_"Names", "IDAT", true, true);
	TestWriteTransactionCodabaseKilled();
	TestWriteTransactionSetNameRefused();
	TestWriteTransactionNoMemory();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

