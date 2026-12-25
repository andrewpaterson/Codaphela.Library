#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LayeredConnection.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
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


#define GARBAGE_DIRECTORY		"Output" _FS_ "Garbage"
#define GARBAGE_TOP_DIRECTORY	"Output" _FS_ "GarbageTop"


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
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageCollector(void)
{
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

	DataOrderersKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

