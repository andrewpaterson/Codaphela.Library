#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LayeredConnection.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MD5.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/GarbageCollector.h"
#include "StandardLib/IndexObject.h"
#include "StandardLib/MapObject.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/SetObject.h"
#include "StandardLib/String.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"
#include "ChunkFileObjectWriterTestClasses.h"
#include "EmbeddedObjectTestClasses.h"
#include "TestObjectStore.h"


#define GARBAGE_DIRECTORY			"Output" _FS_ "Garbage"
#define GARBAGE_TOP_DIRECTORY		"Output" _FS_ "GarbageTop"
#define GARBAGE_BACKUP_DIRECTORY	"Output" _FS_ "GarbageBackup"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
struct STestGarbageStore : public STestObjectStore
{
	void Init(const char* szDirectory = GARBAGE_DIRECTORY)
	{
		STestObjectStore::Init(szDirectory);
		AddConstructors();
	}

	static void AddConstructors(void)
	{
		gcObjects.AddConstructor<CString>();
		gcObjects.AddConstructor<CTestNamedString>();
		gcObjects.AddConstructor<CEmbeddedTest>();
		gcObjects.AddConstructor<CEmbeddedContainer>();
		gcObjects.AddConstructor<CArrayObject>();
		gcObjects.AddConstructor<CSetObject>();
		gcObjects.AddConstructor<CMapObject>();
		gcObjects.AddConstructor<CIndexObject>();
	}
};


//The objects of a test's store: those the root reaches, and those it doesn't.
struct STestGarbageWorld
{
	CArrayOIndex	aoiLive;
	CArrayOIndex	aoiGarbage;

	void Init(void) { aoiLive.Init(); aoiGarbage.Init(); }
	void Kill(void) { aoiLive.Kill(); aoiGarbage.Kill(); }

	Ptr<CString> String(const char* sz, CArrayOIndex* paoi)
	{
		Ptr<CString>	pString;

		pString = OPMalloc<CString>(sz);
		paoi->Add(pString->GetIndex());
		return pString;
	}

	void Revive(OIndex oi)
	{
		lsize	uiIndex;

		uiIndex = aoiGarbage.Find(oi);
		AssertTrue(uiIndex < aoiGarbage.NumElements());
		aoiGarbage.RemoveAt(uiIndex);
		aoiLive.Add(oi);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A store with an object held in every way there is, and garbage that was
// let go of once it was stored: a named object, a cycle it holds, and what
// is held only by the value of a map's entry whose key was destroyed.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageWriteWorld(STestGarbageWorld* psWorld)
{
	CFileUtil				cFileUtil;
	STestGarbageStore		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pSecond;
	Ptr<CString>			pString;
	Ptr<CString>			pKey;
	Ptr<CArrayObject>		pArray;
	Ptr<CSetObject>			pSet;
	Ptr<CMapObject>			pMap;
	Ptr<CIndexObject>		pIndex;
	Ptr<CEmbeddedContainer>	pContainer;
	Ptr<CEmbeddedTest>		pEmbedded;

	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
	psWorld->Init();
	sStore.Init();
	pRoot = ORoot();
	psWorld->aoiLive.Add(pRoot->GetIndex());
	psWorld->aoiLive.Add(pRoot->TestGetSet()->GetIndex());

	//Two objects that hold each other, and one by its name.
	pFirst = OPNMalloc<CTestNamedString>("First", psWorld->String("first", &psWorld->aoiLive), Null(), "1");
	pSecond = OPMalloc<CTestNamedString>(psWorld->String("second", &psWorld->aoiLive), pFirst, "2");
	pFirst->mpAnother = pSecond;
	pRoot->Add(pSecond);
	psWorld->aoiLive.Add(pFirst->GetIndex());
	psWorld->aoiLive.Add(pSecond->GetIndex());

	//Members of each collection.
	pArray = OPMalloc<CArrayObject>();
	pString = psWorld->String("in array", &psWorld->aoiLive);
	pArray->Add(pString);
	pRoot->Add(pArray);
	psWorld->aoiLive.Add(pArray->GetIndex());

	pSet = OPMalloc<CSetObject>();
	pString = psWorld->String("in set", &psWorld->aoiLive);
	pSet->Add(pString);
	pArray->Add(pSet);
	psWorld->aoiLive.Add(pSet->GetIndex());

	pMap = OPMalloc<CMapObject>();
	pKey = psWorld->String("key", &psWorld->aoiLive);
	pString = psWorld->String("value", &psWorld->aoiLive);
	pMap->Put(pKey, pString);
	pKey = OPNMalloc<CString>("Lost key", "lost key");
	pString = psWorld->String("value of a lost key", &psWorld->aoiGarbage);
	pMap->Put(pKey, pString);
	pArray->Add(pMap);
	psWorld->aoiLive.Add(pMap->GetIndex());

	pIndex = OPMalloc<CIndexObject>();
	pString = psWorld->String("in index", &psWorld->aoiLive);
	pIndex->Put("one", pString);
	pArray->Add(pIndex);
	psWorld->aoiLive.Add(pIndex->GetIndex());

	//A pointer into an object, which holds the whole of it: what its other embedded object points at too.
	pContainer = OPMalloc<CEmbeddedContainer>();
	pContainer->mcOne.mpTest = psWorld->String("held by one", &psWorld->aoiLive);
	pContainer->mcTwo.mpTest = psWorld->String("held by two", &psWorld->aoiLive);
	psWorld->aoiLive.Add(pContainer->GetIndex());
	pEmbedded = pContainer->GetTwo();
	pArray->Add(pEmbedded);

	//The garbage.
	pFirst = OPNMalloc<CTestNamedString>("Lost", psWorld->String("lost", &psWorld->aoiGarbage), Null(), "3");
	pSecond = OPMalloc<CTestNamedString>(psWorld->String("lost too", &psWorld->aoiGarbage), pFirst, "4");
	pFirst->mpAnother = pSecond;
	pRoot->Add(pFirst);
	psWorld->aoiGarbage.Add(pFirst->GetIndex());
	psWorld->aoiGarbage.Add(pSecond->GetIndex());
	AssertTrue(ObjectsFlush());
	pRoot->Remove(pFirst);

	pEmbedded = NULL;
	pContainer = NULL;
	pIndex = NULL;
	pMap = NULL;
	pSet = NULL;
	pArray = NULL;
	pKey = NULL;
	pString = NULL;
	pSecond = NULL;
	pFirst = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//The key is destroyed while the map isn't in memory, so the map's record still has the entry.
	sStore.Init();
	pKey = gcObjects.Get<CString>("Lost key");
	AssertTrue(pKey->Destroy());
	pKey = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertGarbage(STestGarbageWorld* psWorld, CGarbageCollector* pcCollector)
{
	lsize	i;

	for (i = 0; i < psWorld->aoiLive.NumElements(); i++)
	{
		AssertFalse(pcCollector->IsGarbage(psWorld->aoiLive.GetValue(i)));
	}
	for (i = 0; i < psWorld->aoiGarbage.NumElements(); i++)
	{
		AssertTrue(pcCollector->IsGarbage(psWorld->aoiGarbage.GetValue(i)));
	}
	AssertLong((int64)psWorld->aoiLive.NumElements(), pcCollector->NumLive());
	AssertLong((int64)psWorld->aoiGarbage.NumElements(), pcCollector->NumGarbage());
}


//////////////////////////////////////////////////////////////////////////
//
// What the root reaches is live, however it is held, and the rest is garbage,
// whatever holds it.  Looking changes nothing.  A work list of one object
// finds the same as one that holds them all.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageMark(lsize uiWorkListSize)
{
	CFileUtil			cFileUtil;
	STestGarbageStore	sStore;
	STestGarbageWorld	sWorld;
	CGarbageCollector	cCollector;

	TestGarbageWriteWorld(&sWorld);

	sStore.Init();
	cCollector.Init(&gcObjects);
	cCollector.SetWorkListSize(uiWorkListSize);
	AssertTrue(cCollector.Mark());
	AssertGarbage(&sWorld, &cCollector);
	AssertLong(1, cCollector.NumMissing());
	AssertLong(4096, (int64)cCollector.NumMarkBytes());
	AssertFalse(cCollector.IsGarbage(INVALID_O_INDEX));
	AssertFalse(cCollector.IsGarbage(1000000));

	//Nothing is left in memory or waits to be written, and it can be made again.
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertLong(0, (int64)sStore.pcDatabase->UncommittedBytes());
	AssertTrue(cCollector.Mark());
	AssertGarbage(&sWorld, &cCollector);
	cCollector.Kill();
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Mark fails, and says why.  Nothing is left in memory that wasn't there, and nothing waits to be written.
//
//////////////////////////////////////////////////////////////////////////
static void AssertMarkRefused(const char* szWhy, CDataConnection* pcConnection, CMallocator* pcMalloc = &gcSystemAllocator)
{
	CGarbageCollector	cCollector;
	SLogConfig			sLogConfig;
	CMemoryFile			cLog;
	CFileBasic			cBasicLog;
	char				szLog[4096];
	size				uiInMemory;
	lsize				uiUncommitted;

	uiInMemory = gcObjects.NumMemoryIndexes();
	uiUncommitted = pcConnection->UncommittedBytes();
	memset(szLog, 0, sizeof(szLog));
	sLogConfig = gcLogger.SetSilent();
	cLog.Init();
	gcLogger.AddOutput(&cLog);
	cCollector.Init(&gcObjects, pcMalloc);
	AssertFalse(cCollector.Mark());
	cCollector.Kill();
	gcLogger.RemoveOutput(&cLog);
	gcLogger.SetConfig(&sLogConfig);

	cLog.Open(EFM_Read);
	cBasicLog.Init(&cLog);
	cBasicLog.ReadStringChars(szLog, (size)((cBasicLog.Size() < (filePos)sizeof(szLog) - 1) ? cBasicLog.Size() : (filePos)sizeof(szLog) - 1));
	cLog.Close();
	cBasicLog.Kill();
	cLog.Kill();
	if (strstr(szLog, szWhy) == NULL)
	{
		AssertString(szWhy, szLog);
	}

	AssertSize(uiInMemory, gcObjects.NumMemoryIndexes());
	AssertLong((int64)uiUncommitted, (int64)pcConnection->UncommittedBytes());
}


//////////////////////////////////////////////////////////////////////////
//
// A store that can't be collected is left alone.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageMarkRefused(void)
{
	CFileUtil				cFileUtil;
	STestGarbageStore		sStore;
	STestGarbageWorld		sWorld;
	Ptr<CTestNamedString>	pFirst;
	CTestFailingAllocator	cAllocator;
	CGarbageCollector		cCollector;
	OIndex					oi;

	TestGarbageWriteWorld(&sWorld);

	//An object in memory, and then a change that isn't committed.
	sStore.Init();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	oi = pFirst->mszString->GetIndex();
	AssertMarkRefused("there are objects in memory", sStore.pcDatabase);
	pFirst->mszEmbedded.Set("changed");
	pFirst->SetDirty(true);
	pFirst = NULL;
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertMarkRefused("it has changes that aren't committed", sStore.pcDatabase);
	AssertTrue(gcObjects.CommitSoFar());

	//No memory for the marks: it is known before an object is read.
	cAllocator.Init();
	cAllocator.FailAfter(0);
	AssertMarkRefused("there isn't enough memory for its marks", sStore.pcDatabase, &cAllocator);
	AssertInt(0, cAllocator.miAllocations);

	//A record that isn't an object's.
	AssertTrue(sStore.pcDatabase->Put(oi, (void*)"not an object", 14));
	AssertTrue(gcObjects.CommitSoFar());
	AssertMarkRefused("an object in it can't be read", sStore.pcDatabase);
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//Another program's.
	sStore.Init();
	gcObjects.SetSchemaIdentity("Another", 7, 0);
	AssertMarkRefused("its schema isn't this program's", sStore.pcDatabase);
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);

	//Objects, but none is the root; then the root alone.
	sStore.Init();
	AssertTrue(gcObjects.ForceSave((CBaseObject*)OPMalloc<CString>("alone").Object()));
	AssertTrue(gcObjects.CommitSoFar());
	AssertMarkRefused("it has no root", sStore.pcDatabase);
	ORoot();
	AssertTrue(gcObjects.UnloadAll());
	AssertTrue(gcObjects.CommitSoFar());
	cCollector.Init(&gcObjects);
	AssertTrue(cCollector.Mark());
	AssertLong(2, cCollector.NumLive());  //The root and its set.
	AssertLong(1, cCollector.NumGarbage());
	cCollector.Kill();
	sStore.Kill();

	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A stack of layers is refused, and so is the top of one opened alone once
// it has removed an object of the store below it: what the store below
// holds would look like garbage.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageMarkRefusesLayers(void)
{
	CFileUtil			cFileUtil;
	STestGarbageWorld	sWorld;
	STestGarbageStore	sStore;
	CCodabase*			pcLevel;
	CSequence*			pcLevelSequence;
	CCodabase*			pcTop;
	CSequence*			pcTopSequence;
	CLayeredConnection	cLayered;
	Ptr<CString>		pString;

	TestGarbageWriteWorld(&sWorld);
	cFileUtil.RemoveDir(GARBAGE_TOP_DIRECTORY);
	pcLevelSequence = CSequenceFactory::Create(GARBAGE_DIRECTORY, DS_No);
	pcLevel = CCodabaseFactory::CreateSmall(GARBAGE_DIRECTORY, DS_No);
	pcTopSequence = CSequenceFactory::Create(GARBAGE_TOP_DIRECTORY, DS_No);
	pcTop = CCodabaseFactory::CreateSmall(GARBAGE_TOP_DIRECTORY, DS_No);
	AssertTrue(pcTop->Open());
	cLayered.Init(pcTop, pcTopSequence);
	AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
	ObjectsInit(&cLayered, cLayered.GetSequence());
	STestGarbageStore::AddConstructors();
	AssertMarkRefused("it is a stack of layers", &cLayered);

	pString = gcObjects.Get<CTestNamedString>("First")->mszString;
	AssertTrue(pString->Destroy());
	pString = NULL;
	AssertTrue(gcObjects.UnloadAll());
	ObjectsKill(false);
	AssertTrue(pcTop->Close());
	cLayered.Kill();
	SafeKill(pcTop);
	SafeKill(pcTopSequence);
	SafeKill(pcLevel);
	SafeKill(pcLevelSequence);

	sStore.Init(GARBAGE_TOP_DIRECTORY);
	AssertMarkRefused("it is a layer of a stack", sStore.pcDatabase);
	sStore.Kill();

	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_TOP_DIRECTORY);
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The store's records are the live objects' and no garbage object's, it is
// whole, and every live object loads.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCollected(STestGarbageWorld* psWorld, STestGarbageStore* psStore)
{
	lsize		i;
	OIndex		oi;
	CFileUtil	cFileUtil;

	for (i = 0; i < psWorld->aoiLive.NumElements(); i++)
	{
		oi = psWorld->aoiLive.GetValue(i);
		AssertTrue(psStore->pcDatabase->HasRecord(oi));
		CPointer	pObject = gcObjects.Get(oi);
		AssertTrue(pObject.IsNotNull());
	}
	for (i = 0; i < psWorld->aoiGarbage.NumElements(); i++)
	{
		AssertFalse(psStore->pcDatabase->HasRecord(psWorld->aoiGarbage.GetValue(i)));
	}
	AssertLong((int64)psWorld->aoiLive.NumElements() + 1, psStore->pcDatabase->NumIndices());  //And the schema's.
	AssertFalse(psStore->pcDatabase->HasRecord(GARBAGE_RUN_O_INDEX));
	AssertFalse(cFileUtil.Exists(GARBAGE_DIRECTORY _FS_ GARBAGE_MARKS_FILE));
	AssertTrue(psStore->pcDatabase->ValidateIdentifiers());
}


//////////////////////////////////////////////////////////////////////////
//
// The garbage is deleted with its names, in any number of commits, and what
// is alive is as it was.  A second run finds nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageCollect(lsize uiBatchSize)
{
	CFileUtil				cFileUtil;
	STestGarbageStore		sStore;
	STestGarbageWorld		sWorld;
	CGarbageCollector		cCollector;
	Ptr<CTestNamedString>	pFirst;
	int64					iRecords;

	TestGarbageWriteWorld(&sWorld);
	sStore.Init();
	iRecords = sStore.pcDatabase->NumIndices();
	cCollector.Init(&gcObjects);
	cCollector.SetBatchSize(uiBatchSize);
	AssertTrue(cCollector.Collect(GARBAGE_DIRECTORY));
	AssertLong((int64)sWorld.aoiGarbage.NumElements(), cCollector.NumRemoved());
	AssertLong((int64)sWorld.aoiLive.NumElements(), cCollector.NumLive());
	AssertLong(iRecords - cCollector.NumRemoved(), sStore.pcDatabase->NumIndices());
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertTrue(cCollector.Collect(GARBAGE_DIRECTORY));
	AssertLong(0, cCollector.NumRemoved());
	cCollector.Kill();
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	AssertCollected(&sWorld, &sStore);
	pFirst = gcObjects.Get<CTestNamedString>("First");
	AssertString("first", pFirst->mszString->Text());
	AssertString("second", pFirst->mpAnother->mszString->Text());
	pFirst = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
// The MD5 of the store's files, one after the other in the order of their
// names.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageHashStore(uint8* puiMD5)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	CDiskFile	cFile;
	SMD5Context	sMD5;
	size		i;
	lsize		uiRead;
	uint8		auiBytes[512];

	aszFiles.Init();
	cFileUtil.FindAllFiles(GARBAGE_DIRECTORY, &aszFiles, true);
	aszFiles.QuickSort();
	AssertTrue(aszFiles.NumElements() > 4);
	MD5Init(&sMD5);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		MD5Update(&sMD5, (uint8*)aszFiles.GetText(i), (uint32)strlen(aszFiles.GetText(i)));
		cFile.Init(aszFiles.GetText(i));
		AssertTrue(cFile.Open(EFM_Read));
		do
		{
			uiRead = cFile.Read(auiBytes, 1, sizeof(auiBytes));
			MD5Update(&sMD5, auiBytes, (uint32)uiRead);
		}
		while (uiRead == sizeof(auiBytes));
		cFile.Close();
		cFile.Kill();
	}
	MD5Final(&sMD5);
	memcpy(puiMD5, sMD5.digest, 16);
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run that can't read a live object, however late it comes to it, has
// deleted nothing: the store's files are as they were, byte for byte.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageCollectRefused(void)
{
	CFileUtil			cFileUtil;
	STestGarbageStore	sStore;
	STestGarbageWorld	sWorld;
	CGarbageCollector	cCollector;
	SLogConfig			sLogConfig;
	uint8				auiBefore[16];
	uint8				auiAfter[16];
	lsize				i;

	TestGarbageWriteWorld(&sWorld);
	for (i = 0; i < sWorld.aoiLive.NumElements(); i++)
	{
		sStore.Init();
		AssertTrue(sStore.pcDatabase->Put(sWorld.aoiLive.GetValue(i), (void*)"not an object", 14));
		AssertTrue(gcObjects.CommitSoFar());
		sStore.Kill();
		TestGarbageHashStore(auiBefore);

		sStore.Init();
		sLogConfig = gcLogger.SetSilent();
		cCollector.Init(&gcObjects);
		AssertFalse(cCollector.Collect(GARBAGE_DIRECTORY));
		AssertLong(0, cCollector.NumRemoved());
		cCollector.Kill();
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(ObjectsFlush());
		sStore.Kill();
		TestGarbageHashStore(auiAfter);
		AssertInt(0, memcmp(auiBefore, auiAfter, sizeof(auiAfter)));

		sWorld.Kill();
		TestGarbageWriteWorld(&sWorld);
	}
	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}
#endif // !__LIBC65__


//////////////////////////////////////////////////////////////////////////
//
// The store, with one of the commits that write to it stopped after some of
// its steps, as a crash there would.
//
//////////////////////////////////////////////////////////////////////////
class CTestStoppedConnection : public CLayeredConnection
{
public:
	CCodabase*	mpcDatabase;
	size		muiCommit;  //The one to stop, counted down.
	size		muiSteps;

	bool CommitSoFar(void) override
	{
		if (UncommittedBytes() != 0)
		{
			if (muiCommit == 0)
			{
				mpcDatabase->StopCommitAfter(muiSteps);
			}
			muiCommit--;
		}
		return CLayeredConnection::CommitSoFar();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Collects the store, a garbage object to a commit, with commit uiCommit
// stopped after uiSteps steps.  True if it wasn't stopped, and then
// *pbCommitted is whether there was such a commit.
//
//////////////////////////////////////////////////////////////////////////
static bool TestGarbageCollectStopped(size uiCommit, size uiSteps, bool* pbCommitted)
{
	STestGarbageStore		sStore;
	CTestStoppedConnection	cConnection;
	CGarbageCollector		cCollector;
	SLogConfig				sLogConfig;
	bool					bResult;

	sLogConfig = gcLogger.SetSilent();
	sStore.Init();
	ObjectsKill(false);
	cConnection.Init(sStore.pcDatabase, sStore.pcSequence);
	cConnection.mpcDatabase = sStore.pcDatabase;
	cConnection.muiCommit = uiCommit;
	cConnection.muiSteps = uiSteps;
	ObjectsInit(&cConnection, sStore.pcSequence);
	STestGarbageStore::AddConstructors();

	cCollector.Init(&gcObjects);
	cCollector.SetBatchSize(1);
	bResult = cCollector.Collect(GARBAGE_DIRECTORY);
	cCollector.Kill();
	*pbCommitted = (cConnection.muiCommit > uiCommit);
	sStore.Crash();
	cConnection.Kill();
	gcLogger.SetConfig(&sLogConfig);
	//noinspection KillPaths: Crash kills the store.
	return bResult;
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
// A program uses the store between one run and the next: what is alive all
// loads, and it makes objects of its own.  bHoldLost: it finds the named
// garbage, if that is still there, and holds it, which makes all that it
// holds alive.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageUseStore(STestGarbageWorld* psWorld, bool bHoldLost)
{
	STestGarbageStore		sStore;
	Ptr<CArrayObject>		pArray;
	Ptr<CString>			pString;
	Ptr<CTestNamedString>	pLost;
	lsize					i;

	sStore.Init();
	for (i = 0; i < psWorld->aoiLive.NumElements(); i++)
	{
		CPointer	pObject = gcObjects.Get(psWorld->aoiLive.GetValue(i));
		AssertTrue(pObject.IsNotNull());
	}

	pString = psWorld->String("made since", &psWorld->aoiLive);
	pArray = OPNMalloc<CArrayObject>("Since");
	psWorld->aoiLive.Add(pArray->GetIndex());
	pArray->Add(pString);
	ORoot()->Add(pArray);

	if (bHoldLost && (sStore.pcDatabase->GetIndex("Lost") != INVALID_O_INDEX))
	{
		pLost = gcObjects.Get<CTestNamedString>("Lost");
		pArray->Add(pLost);
		psWorld->Revive(pLost->GetIndex());
		psWorld->Revive(pLost->mszString->GetIndex());
		psWorld->Revive(pLost->mpAnother->GetIndex());
		psWorld->Revive(pLost->mpAnother->mszString->GetIndex());
	}
	pLost = NULL;
	pArray = NULL;
	pString = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}
#endif // !__LIBC65__


//////////////////////////////////////////////////////////////////////////
//
// The run that comes after one that was stopped leaves what is alive and
// nothing else.  True if it went on with the other's marks.
//
//////////////////////////////////////////////////////////////////////////
static bool TestGarbageCollectRest(STestGarbageWorld* psWorld)
{
	STestGarbageStore	sStore;
	CGarbageCollector	cCollector;
	bool				bContinued;

	sStore.Init();
	cCollector.Init(&gcObjects);
	AssertTrue(cCollector.Collect(GARBAGE_DIRECTORY));
	bContinued = (cCollector.NumLive() == 0);
	cCollector.Kill();
	AssertCollected(psWorld, &sStore);
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	return bContinued;
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
// The store is put back from a backup made before the run, with the run's
// marks file still beside it.  In the backup the named garbage is there, and
// a program holds it before the next run: the marks file's word would be
// that what it holds is garbage.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageCollectRestored(void)
{
	CFileUtil			cFileUtil;
	STestGarbageWorld	sWorld;
	bool				bCommitted;

	cFileUtil.RemoveDir(GARBAGE_BACKUP_DIRECTORY);
	TestGarbageWriteWorld(&sWorld);
	AssertTrue(cFileUtil.CopyDir(GARBAGE_DIRECTORY, GARBAGE_BACKUP_DIRECTORY));
	AssertFalse(TestGarbageCollectStopped(4, 0, &bCommitted));
	AssertTrue(cFileUtil.Exists(GARBAGE_DIRECTORY _FS_ GARBAGE_MARKS_FILE));

	AssertTrue(cFileUtil.RemoveDir(GARBAGE_DIRECTORY _FS_ "Primary"));
	AssertTrue(cFileUtil.RemoveDir(GARBAGE_DIRECTORY _FS_ "Backup"));
	AssertTrue(cFileUtil.CopyDir(GARBAGE_BACKUP_DIRECTORY _FS_ "Primary", GARBAGE_DIRECTORY _FS_ "Primary"));
	AssertTrue(cFileUtil.CopyDir(GARBAGE_BACKUP_DIRECTORY _FS_ "Backup", GARBAGE_DIRECTORY _FS_ "Backup"));
	TestGarbageUseStore(&sWorld, true);
	AssertLong(1, (int64)sWorld.aoiGarbage.NumElements());
	AssertFalse(TestGarbageCollectRest(&sWorld));

	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_BACKUP_DIRECTORY);
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Every step of every commit is where a run stops.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageCollectStoppedAnywhere(bool bHoldLost)
{
	CFileUtil			cFileUtil;
	STestGarbageWorld	sWorld;
	size				uiCommit;
	size				uiSteps;
	size				uiContinued;
	size				uiMarked;
	bool				bStopped;
	bool				bCommitted;

	uiContinued = 0;
	uiMarked = 0;
	uiCommit = 0;
	do
	{
		uiSteps = 0;
		do
		{
			TestGarbageWriteWorld(&sWorld);
			bStopped = !TestGarbageCollectStopped(uiCommit, uiSteps, &bCommitted);
			if (bStopped)
			{
				TestGarbageUseStore(&sWorld, bHoldLost);
				if (TestGarbageCollectRest(&sWorld))
				{
					uiContinued++;
				}
				else
				{
					uiMarked++;
				}
			}
			sWorld.Kill();
			cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
			uiSteps++;
		}
		while (bStopped);
		uiCommit++;
	}
	while (bCommitted);

	//The named garbage's, the run's record, one for each of the other four, and the record's removal.
	AssertSize(8, uiCommit);
	AssertTrue(uiMarked > uiContinued / 5);
	AssertTrue(uiContinued > uiMarked);
}
#endif // !__LIBC65__


//////////////////////////////////////////////////////////////////////////
//
// A stopped run's marks aren't used if the file isn't the one the store's
// record was made with, or if the store has been evolved since.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageCollectMarksAgain(bool bDamage)
{
	CFileUtil			cFileUtil;
	STestGarbageStore	sStore;
	STestGarbageWorld	sWorld;
	SGarbageRun			sRun;
	CDiskFile			cFile;
	bool				bCommitted;
	uint8				uiByte;

	TestGarbageWriteWorld(&sWorld);
	AssertFalse(TestGarbageCollectStopped(4, 0, &bCommitted));
	AssertTrue(cFileUtil.Exists(GARBAGE_DIRECTORY _FS_ GARBAGE_MARKS_FILE));
	if (bDamage)
	{
		//A live object marked as garbage.
		cFile.Init(GARBAGE_DIRECTORY _FS_ GARBAGE_MARKS_FILE);
		AssertTrue(cFile.Open(EFM_ReadWrite));
		AssertLong((int64)sizeof(SGarbagePage), (int64)cFile.Size());
		uiByte = 0x55;
		AssertTrue(cFile.Seek(sizeof(int64), EFSO_SET));
		AssertLong(1, (int64)cFile.Write(&uiByte, 1, 1));
		AssertTrue(cFile.Close());
		cFile.Kill();
	}
	else
	{
		sStore.Init();
		AssertTrue(sStore.pcDatabase->Get(GARBAGE_RUN_O_INDEX, &sRun));
		sRun.uiMajorVersion++;
		AssertTrue(sStore.pcDatabase->Set(GARBAGE_RUN_O_INDEX, &sRun));
		AssertTrue(ObjectsFlush());
		sStore.Kill();
	}
	AssertFalse(TestGarbageCollectRest(&sWorld));
	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// uiObjects arrays, which point at each other at random: to nothing, to
// themselves, twice to the same and round in circles.  Some are the root's
// and some have names.  What the root reaches is worked out from the
// pointers here, and the collector is to find the same, in as many commits
// and with as long a work list as it likes.
//
//////////////////////////////////////////////////////////////////////////
static void TestGarbageRandomGraph(int32 iSeed, size uiObjects, int32 iMostPointers)
{
	CFileUtil						cFileUtil;
	STestGarbageStore				sStore;
	STestGarbageWorld				sWorld;
	CGarbageCollector				cCollector;
	CRandom							cRandom;
	CArrayInt						aiFrom;
	CArrayInt						aiTo;
	CArrayInt						aiReached;
	CArrayInt						aiWork;
	CArrayOIndex					aoi;
	size							i;
	int								j;
	int								iPointers;
	int								iObject;
	char							szName[16];

	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
	cRandom.Init(iSeed);
	sWorld.Init();
	aiFrom.Init();
	aiTo.Init();
	aiReached.Init();
	aiWork.Init();
	aoi.Init();
	sStore.Init();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CArrayObject>	pAll;
		Ptr<CArrayObject>	pFrom;
		Ptr<CArrayObject>	pTo;

		//They are all held until they are stored, and then only by the root and each other.
		pRoot = ORoot();
		sWorld.aoiLive.Add(pRoot->GetIndex());
		sWorld.aoiLive.Add(pRoot->TestGetSet()->GetIndex());
		pAll = OPMalloc<CArrayObject>();
		sWorld.aoiGarbage.Add(pAll->GetIndex());
		pRoot->Add(pAll);
		for (i = 0; i < uiObjects; i++)
		{
			if (cRandom.Next(0, 9) == 0)
			{
				snprintf(szName, sizeof(szName), "Named %i", (int)i);
				pFrom = OPNMalloc<CArrayObject>(szName);
			}
			else
			{
				pFrom = OPMalloc<CArrayObject>();
			}
			pAll->Add(pFrom);
			aoi.Add(pFrom->GetIndex());
			aiReached.Add(0);
			if (cRandom.Next(0, 19) == 0)
			{
				pRoot->Add(pFrom);
				aiReached.SetValue(i, 1);
				aiWork.Add((int)i);
			}
		}
		for (i = 0; i < uiObjects; i++)
		{
			pFrom = pAll->Get(i);
			iPointers = cRandom.Next(0, iMostPointers);
			for (j = 0; j < iPointers; j++)
			{
				iObject = cRandom.Next(0, (int32)uiObjects - 1);
				pTo = pAll->Get((size)iObject);
				pFrom->Add(pTo);
				aiFrom.Add((int)i);
				aiTo.Add(iObject);
			}
		}
		pFrom = NULL;
		pTo = NULL;
		AssertTrue(ObjectsFlush());
		pRoot->Remove(pAll);
	}
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	while (aiWork.NumElements() > 0)
	{
		iObject = aiWork.Pop();
		for (i = 0; i < aiFrom.NumElements(); i++)
		{
			if ((aiFrom.GetValue(i) == iObject) && (aiReached.GetValue((size)aiTo.GetValue(i)) == 0))
			{
				aiReached.SetValue((size)aiTo.GetValue(i), 1);
				aiWork.Add(aiTo.GetValue(i));
			}
		}
	}
	for (i = 0; i < uiObjects; i++)
	{
		((aiReached.GetValue(i) == 1) ? &sWorld.aoiLive : &sWorld.aoiGarbage)->Add(aoi.GetValue(i));
	}

	sStore.Init();
	cCollector.Init(&gcObjects);
	cCollector.SetWorkListSize((lsize)cRandom.Next(0, 20));
	cCollector.SetBatchSize((lsize)cRandom.Next(1, 50));
	AssertTrue(cCollector.Mark());
	AssertGarbage(&sWorld, &cCollector);
	AssertLong(0, cCollector.NumMissing());
	AssertTrue(cCollector.Collect(GARBAGE_DIRECTORY));
	AssertLong((int64)sWorld.aoiGarbage.NumElements(), cCollector.NumRemoved());
	cCollector.Kill();
	AssertCollected(&sWorld, &sStore);
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	aoi.Kill();
	aiWork.Kill();
	aiReached.Kill();
	aiTo.Kill();
	aiFrom.Kill();
	cRandom.Kill();
	sWorld.Kill();
	cFileUtil.RemoveDir(GARBAGE_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageCollector(void)
{
#ifndef __LIBC65__
	int	i;
#endif // !__LIBC65__

	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();
	DataOrderersInit();

	TestGarbageMark(GARBAGE_WORK_LIST_SIZE);
	TestGarbageMark(1);
	TestGarbageMark(0);
	TestGarbageMarkRefused();
	TestGarbageMarkRefusesLayers();
	TestGarbageCollect(GARBAGE_BATCH_SIZE);
	TestGarbageCollect(1);
	TestGarbageCollect(2);
	TestGarbageCollectMarksAgain(true);
	TestGarbageCollectMarksAgain(false);
#ifdef __LIBC65__
	TestGarbageRandomGraph(1001, 40, 3);
#else
	//Each makes a store a hundred times and more, which is hours on a simulated CPU.
	TestGarbageCollectRefused();
	TestGarbageCollectRestored();
	TestGarbageCollectStoppedAnywhere(false);
	TestGarbageCollectStoppedAnywhere(true);
	for (i = 0; i < 12; i++)
	{
		TestGarbageRandomGraph(1000 + i, 200, i % 4);
	}
#endif // __LIBC65__

	DataOrderersKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

