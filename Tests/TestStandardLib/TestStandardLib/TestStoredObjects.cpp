#include "BaseLib/DataOrderers.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/LayeredConnection.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/IndexObject.h"
#include "StandardLib/MapObject.h"
#include "StandardLib/Objects.h"
#include "StandardLib/String.h"
#include "StandardLib/Root.h"
#include "StandardLib/SetObject.h"
#include "StandardLib/WeakPointer.h"
#include "TestLib/Assert.h"
#include "ChunkFileObjectWriterTestClasses.h"
#include "TestObjectFreeOrdering.h"
#include "TestObjectStore.h"


#define STORED_OBJECTS_DIRECTORY	"Output" _FS_ "StoredObjects"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
struct STestStoredObjects : public STestObjectStore
{
	void Init(void)
	{
		STestObjectStore::Init(STORED_OBJECTS_DIRECTORY);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The root holds a Door, saved to the database.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsWriteDoor(void)
{
	STestStoredObjects	sStore;
	Ptr<CRoot>			pRoot;
	Ptr<CString>		pDoor;

	sStore.Init();
	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	AssertFalse(pDoor->IsStored());
	pRoot->Add(pDoor);
	pDoor = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertStoredDoor(const char* szExpected)
{
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;

	sStore.Init();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertString(szExpected, pDoor->Text());
	pDoor = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object loaded by name alone (its holder, the root, is only in the
// database) has no path to the root.  It is stored, so Flush saves it and
// freeing it saves it first.  An object that never reached the database
// is freed without being saved.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsWithoutPathToRoot(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;
	Ptr<CString>		pTransient;
	int64				iNumIndices;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteDoor();

	//Flush saves a changed stored object without a path to the root.
	sStore.Init();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertTrue(pDoor->IsStored());
	AssertFalse(pDoor->IsDirty());
	AssertInt(UNATTACHED_DIST_TO_ROOT, pDoor->GetDistToRoot());
	pDoor->Set("opened");
	AssertTrue(pDoor->IsDirty());
	AssertTrue(ObjectsFlush());
	AssertFalse(pDoor->IsDirty());
	pDoor = NULL;
	sStore.Kill();
	AssertStoredDoor("opened");

	//Freeing a changed stored object saves it first.
	sStore.Init();
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("shut");
	pDoor = NULL;
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertStoredDoor("shut");

	//An object that never reached the database is not saved when it is freed.
	sStore.Init();
	iNumIndices = sStore.pcDatabase->NumIndices();
	pTransient = OPMalloc<CString>("transient");
	AssertFalse(pTransient->IsStored());
	AssertTrue(pTransient->IsDirty());
	pTransient = NULL;
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertLong(iNumIndices, sStore.pcDatabase->NumIndices());

	//Saving an object makes it stored.
	pTransient = OPMalloc<CString>("saved");
	AssertTrue(gcObjects.ForceSave((CBaseObject*)pTransient.Object()));
	AssertTrue(pTransient->IsStored());
	pTransient = NULL;
	AssertLong(iNumIndices + 1, sStore.pcDatabase->NumIndices());
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Evicting saves the dirty objects that are stored or can find the root
// first, and drops unreachable objects that never reached the database.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsEvict(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;
	Ptr<CString>		pWindow;
	Ptr<CString>		pTransient;
	Ptr<CRoot>			pRoot;
	int64				iNumIndices;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteDoor();

	sStore.Init();
	iNumIndices = sStore.pcDatabase->NumIndices();

	//Stored, with no path to the root.
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("ajar");

	//Rooted, never saved.
	pRoot = ORoot();
	pWindow = OPNMalloc<CString>("Window", "open");
	pRoot->Add(pWindow);

	//Unreachable, never saved.
	pTransient = OPMalloc<CString>("transient");

	pDoor = NULL;
	pWindow = NULL;
	pRoot = NULL;
	AssertTrue(gcObjects.UnloadAll());
	pTransient = NULL;
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertLong(iNumIndices + 1, sStore.pcDatabase->NumIndices());

	pWindow = gcObjects.Get<CString>("Window");
	AssertTrue(pWindow.IsNotNull());
	AssertString("open", pWindow->Text());
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pWindow = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertStoredDoor("ajar");

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// ObjectsFlush or ObjectsDiscard comes before ObjectsKill: a dirty object
// that Flush would save (stored, or able to find the root) is reported.
// Discarding throws the changes away.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsKillChecksDirty(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;
	Ptr<CString>		pLamp;
	Ptr<CString>		pTransient;
	Ptr<CRoot>			pRoot;
	SLogConfig			sLogConfig;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteDoor();

	//A dirty stored object with no path to the root, discarded.
	sStore.Init();
	AssertTrue(gcObjects.ValidateNoDirty());
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("discarded");
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(gcObjects.ValidateNoDirty());
	gcLogger.SetConfig(&sLogConfig);
	ObjectsDiscard();
	AssertFalse(pDoor->IsDirty());
	AssertTrue(gcObjects.ValidateNoDirty());
	pDoor = NULL;

	//A dirty object held only on the stack, that never reached the database, is not one Flush would save.
	pTransient = OPMalloc<CString>("transient");
	AssertTrue(pTransient->IsDirty());
	AssertTrue(gcObjects.ValidateNoDirty());
	pTransient = NULL;

	//A dirty rooted object, flushed.
	pRoot = ORoot();
	pLamp = OPNMalloc<CString>("Lamp", "on");
	pRoot->Add(pLamp);
	pLamp = NULL;
	pRoot = NULL;
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(gcObjects.ValidateNoDirty());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.ValidateNoDirty());
	sStore.Kill();

	AssertStoredDoor("closed");

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Kill frees from memory.  A stored object's holders keep it: their
// pointers go to a hollow that loads it again, and they are not changed.
// An object that was never stored has its pointers cleared, as before.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsKillLeavesHollow(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CString>			pWindow;
	Ptr<CString>			pTransient;
	Ptr<CTestNamedString>	pHolder;
	Ptr<CRoot>				pRoot;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	pWindow = OPNMalloc<CString>("Window", "open");
	pHolder = OPNMalloc<CTestNamedString>("Holder", pWindow, Null(), "holder");
	pRoot->Add(pDoor);
	pRoot->Add(pHolder);
	pDoor = NULL;
	pWindow = NULL;
	pHolder = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());

	//A changed stored object is saved, and its holder points to a hollow of it.
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	pWindow = pHolder->mszString;
	pWindow->Set("shut");
	pWindow->Kill();
	pWindow = NULL;
	AssertTrue(pHolder->mszString.IsNotNull());
	AssertTrue(pHolder->mszString.IsHollow());
	AssertFalse(pHolder->mszString.IsDirty());
	AssertFalse(pHolder->IsDirty());
	AssertString("shut", pHolder->mszString->Text());
	AssertTrue(gcObjects.CommitSoFar());

	//The root's collection keeps Door.
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Kill();
	pDoor = NULL;
	AssertLong(2, pRoot->NumObjects());
	pDoor = gcObjects.Get<CString>("Door");
	AssertString("closed", pDoor->Text());

	//An object that was never stored is freed and the pointers to it cleared.
	pTransient = OPMalloc<CString>("transient");
	pHolder->mszString = pTransient;
	pTransient->Kill();
	AssertTrue(pHolder->mszString.IsNull());

	ObjectsDiscard();
	pDoor = NULL;
	pHolder = NULL;
	pRoot = NULL;
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	AssertString("shut", pHolder->mszString->Text());
	pHolder = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Destroy deletes an object from the database.  None of its holders is in
// memory: they aren't loaded, and their records aren't changed.  The
// objects it held are left in the database, neither loaded nor saved.  A
// pointer to an object that is not in the database is loaded as NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroy(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CString>			pLamp;
	Ptr<CString>			pGhost;
	Ptr<CTestNamedString>	pHolder;
	Ptr<CTestNamedString>	pLampHolder;
	Ptr<CTestNamedString>	pGhostHolder;
	Ptr<CRoot>				pRoot;
	OIndex					oiDoor;
	OIndex					oiGhost;
	OIndex					oiHolder;
	OIndex					oiLamp;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);

	//The root holds Door, a Holder of Door, a LampHolder of Lamp and a GhostHolder of Ghost.
	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	pLamp = OPNMalloc<CString>("Lamp", "on");
	pGhost = OPNMalloc<CString>("Ghost", "boo");
	pHolder = OPNMalloc<CTestNamedString>("Holder", pDoor, Null(), "holder");
	pLampHolder = OPNMalloc<CTestNamedString>("LampHolder", pLamp, Null(), "lamp holder");
	pGhostHolder = OPNMalloc<CTestNamedString>("GhostHolder", pGhost, Null(), "ghost holder");
	pRoot->Add(pDoor);
	pRoot->Add(pHolder);
	pRoot->Add(pLampHolder);
	pRoot->Add(pGhostHolder);
	oiDoor = pDoor->GetIndex();
	oiGhost = pGhost->GetIndex();
	oiHolder = pHolder->GetIndex();
	oiLamp = pLamp->GetIndex();
	pDoor = NULL;
	pLamp = NULL;
	pGhost = NULL;
	pHolder = NULL;
	pLampHolder = NULL;
	pGhostHolder = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//Door is loaded by name alone: none of its holders is in memory.
	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertTrue(pDoor->Destroy());
	AssertFalse(sStore.pcDatabase->Contains(oiDoor));
	AssertFalse(sStore.pcDatabase->Contains("Door"));
	AssertTrue(gcObjects.TestGetFromMemory(oiHolder).IsNull());
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	AssertTrue(pHolder->mszString.IsNull());
	AssertFalse(pHolder->IsDirty());
	pRoot = ORoot();
	AssertLong(3, pRoot->NumObjects());

	//Destroying LampHolder, which has Lamp as a hollow, leaves Lamp in the database and frees the hollow.
	pLampHolder = gcObjects.Get<CTestNamedString>("LampHolder");
	AssertTrue(pLampHolder->mszString.IsHollow());
	AssertTrue(pLampHolder->Destroy());
	AssertTrue(gcObjects.TestGetFromMemory(oiLamp).IsNull());
	AssertLong(2, pRoot->NumObjects());
	AssertTrue(sStore.pcDatabase->Contains("Lamp"));
	AssertFalse(sStore.pcDatabase->Contains("LampHolder"));
	pLamp = gcObjects.Get<CString>("Lamp");
	AssertString("on", pLamp->Text());
	AssertFalse(pLamp->IsDirty());
	pLamp = NULL;
	pDoor = NULL;
	pHolder = NULL;
	pLampHolder = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNull());
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	AssertTrue(pHolder->mszString.IsNull());
	pLamp = gcObjects.Get<CString>("Lamp");
	AssertString("on", pLamp->Text());

	//Ghost removed from the database by hand: GhostHolder's pointer to it is loaded as NULL, and nothing has changed.
	AssertTrue(sStore.pcDatabase->Remove(oiGhost));
	pGhostHolder = gcObjects.Get<CTestNamedString>("GhostHolder");
	AssertTrue(pGhostHolder->mszString.IsNull());
	AssertString("ghost holder", pGhostHolder->mszEmbedded.Text());
	AssertFalse(pGhostHolder->IsDirty());

	pHolder = NULL;
	pLamp = NULL;
	pGhostHolder = NULL;
	pRoot = NULL;
	ObjectsDiscard();
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A tiny garbage collection: B, held by A from the root, holds a Leaf and
// a cycle C -> D -> E -> C that nothing else holds.  Loading forward from
// B finds all of them, and destroying them together deletes them all and
// leaves A pointing to nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyForward(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CString>			pLeaf;
	Ptr<CTestNamedString>	pA;
	Ptr<CTestNamedString>	pB;
	Ptr<CTestNamedString>	pC;
	Ptr<CTestNamedString>	pD;
	Ptr<CTestNamedString>	pE;
	CArrayOIndex			aoiForward;
	OIndex					aoiExpected[5];
	int64					iNumIndices;
	SLogConfig				sLogConfig;
	size					i;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);

	//root -> A -> B -> C -> D -> E -> C, and B -> Leaf.
	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	pLeaf = OPNMalloc<CString>("Leaf", "leaf");
	pE = OPNMalloc<CTestNamedString>("E", Null(), Null(), "e");
	pD = OPNMalloc<CTestNamedString>("D", Null(), pE, "d");
	pC = OPNMalloc<CTestNamedString>("C", Null(), pD, "c");
	pE->mpAnother = pC;
	pB = OPNMalloc<CTestNamedString>("B", pLeaf, pC, "b");
	pA = OPNMalloc<CTestNamedString>("A", Null(), pB, "a");
	pRoot->Add(pA);
	aoiExpected[0] = pB->GetIndex();
	aoiExpected[1] = pC->GetIndex();
	aoiExpected[2] = pD->GetIndex();
	aoiExpected[3] = pE->GetIndex();
	aoiExpected[4] = pLeaf->GetIndex();
	pLeaf = NULL;
	pA = NULL;
	pB = NULL;
	pC = NULL;
	pD = NULL;
	pE = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	iNumIndices = sStore.pcDatabase->NumIndices();

	//B is loaded by name alone: A, its holder, is not in memory.
	pB = gcObjects.Get<CTestNamedString>("B");
	AssertTrue(pB.IsNotNull());

	//The walk is limited.
	aoiForward.Init();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(gcObjects.LoadForward((CBaseObject*)pB.Object(), &aoiForward, 3));
	gcLogger.SetConfig(&sLogConfig);
	aoiForward.Kill();

	aoiForward.Init();
	AssertTrue(gcObjects.LoadForward((CBaseObject*)pB.Object(), &aoiForward, 100));
	AssertLong(5, aoiForward.NumElements());
	AssertLong(aoiExpected[0], aoiForward.GetValue(0));
	for (i = 0; i < 5; i++)
	{
		AssertTrue(aoiForward.Find(aoiExpected[i]) != ARRAY_LARGE_ELEMENT_NOT_FOUND);
	}

	pB = NULL;
	AssertTrue(gcObjects.Destroy(&aoiForward));
	aoiForward.Kill();

	for (i = 0; i < 5; i++)
	{
		AssertFalse(sStore.pcDatabase->Contains(aoiExpected[i]));
	}
	AssertFalse(sStore.pcDatabase->Contains("B"));
	AssertFalse(sStore.pcDatabase->Contains("C"));
	AssertFalse(sStore.pcDatabase->Contains("Leaf"));
	AssertLong(iNumIndices - 5, sStore.pcDatabase->NumIndices());
	for (i = 0; i < 5; i++)
	{
		AssertTrue(gcObjects.TestGetFromMemory(aoiExpected[i]).IsNull());
	}
	pA = gcObjects.Get<CTestNamedString>("A");
	AssertTrue(pA->mpAnother.IsNull());
	AssertFalse(pA->IsDirty());
	pA = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(1, pRoot->NumObjects());
	pA = gcObjects.Get<CTestNamedString>("A");
	AssertTrue(pA->mpAnother.IsNull());
	AssertTrue(gcObjects.Get<CTestNamedString>("C").IsNull());
	AssertTrue(gcObjects.Get<CString>("Leaf").IsNull());
	pA = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The database, counting the indices it is asked for and doesn't have: as a
// record is read each pointer to an object that isn't in memory is asked
// for, and one the database has no record of is loaded as NULL.
//
//////////////////////////////////////////////////////////////////////////
class CTestMissingConnection : public CLayeredConnection
{
public:
	size	muiMissing;

	bool	HasRecord(OIndex oi) override
	{
		bool	bHas;

		bHas = CLayeredConnection::HasRecord(oi);
		if (!bHas)
		{
			muiMissing++;
		}
		return bHas;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// How many pointers in the database's records point at an index it has no
// record of.  Each object is loaded with nothing else in memory.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
size NumStoredPointersToMissing(void)
{
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CTestMissingConnection	cConnection;
	SIndexTreeFileIterator	sIter;
	CArrayOIndex			aoiRecords;
	CPointer				pObject;
	OIndex					oi;
	lsize					i;
	size					uiMissing;

	pcSequence = CSequenceFactory::Create(STORED_OBJECTS_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(STORED_OBJECTS_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	cConnection.Init(pcDatabase, pcSequence);
	ObjectsInit(&cConnection, pcSequence);
	gcObjects.AddConstructor<CTestNamedString>();

	aoiRecords.Init();
	oi = pcDatabase->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		if (oi < FIRST_RESERVED_O_INDEX)
		{
			aoiRecords.Add(oi);
		}
		oi = pcDatabase->IndexIterate(&sIter, NULL, NULL, 0);
	}

	cConnection.muiMissing = 0;
	for (i = 0; i < aoiRecords.NumElements(); i++)
	{
		pObject = gcObjects.Get(aoiRecords.GetValue(i));
		AssertTrue(pObject.IsNotNull());
		pObject = NULL;
	}
	aoiRecords.Kill();

	ObjectsDiscard();
	ObjectsKill(false);
	uiMissing = cConnection.muiMissing;
	cConnection.Kill();
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	return uiMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// The root holds First and Second, both CTestNamedStrings, and First holds
// Door.  Second holds nothing.  All of it is saved.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsWriteHolders(void)
{
	STestStoredObjects		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pSecond;

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	pFirst = OPNMalloc<CTestNamedString>("First", pDoor, Null(), "first");
	pSecond = OPNMalloc<CTestNamedString>("Second", Null(), Null(), "second");
	pRoot->Add(pFirst);
	pRoot->Add(pSecond);
	pDoor = NULL;
	pFirst = NULL;
	pSecond = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Second is pointed at Door while Door is a hollow.  Destroying Door with
// First and Second not in memory leaves both their records pointing at it,
// and both are loaded with a NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyHeldWhileHollow(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pSecond;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pSecond = gcObjects.Get<CTestNamedString>("Second");
	AssertTrue(pFirst->mszString.IsHollow());
	pSecond->mszString = pFirst->mszString;
	AssertTrue(pSecond->mszString.IsHollow());
	AssertTrue(pFirst->mszString.IsHollow());
	pFirst = NULL;
	pSecond = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertSize(0, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor->Destroy());
	pDoor = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertSize(2, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pSecond = gcObjects.Get<CTestNamedString>("Second");
	AssertTrue(pFirst->mszString.IsNull());
	AssertTrue(pSecond->mszString.IsNull());
	AssertString("second", pSecond->mszEmbedded.Text());
	AssertFalse(pSecond->IsDirty());
	pFirst = NULL;
	pSecond = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The collections as they are loaded when the database no longer has some of
// their members: an array and a set lose the element, a map the entry whose
// key it was, and an index the key.  A map's value becomes NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsMissingMembers(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CRoot>			pRoot;
	Ptr<CArrayObject>	pArray;
	Ptr<CSetObject>		pSet;
	Ptr<CMapObject>		pMap;
	Ptr<CIndexObject>	pIndex;
	Ptr<CString>		pKept;
	Ptr<CString>		pGone;
	Ptr<CString>		pLast;
	OIndex				oiGone;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	sStore.Init();
	pRoot = ORoot();
	pKept = OPNMalloc<CString>("Kept", "kept");
	pGone = OPNMalloc<CString>("Gone", "gone");
	pLast = OPNMalloc<CString>("Last", "last");
	oiGone = pGone->GetIndex();
	pArray = OPNMalloc<CArrayObject>("Array");
	pArray->Add(pGone);
	pArray->Add(pKept);
	pArray->Add(pGone);
	pArray->Add(pLast);
	pSet = OPNMalloc<CSetObject>("Set");
	pSet->Add(pKept);
	pSet->Add(pGone);
	pSet->Add(pLast);
	pMap = OPNMalloc<CMapObject>("Map");
	AssertTrue(pMap->Put(pKept, pLast));
	AssertTrue(pMap->Put(pGone, pKept));
	AssertTrue(pMap->Put(pLast, pGone));
	pIndex = OPNMalloc<CIndexObject>("Index");
	AssertTrue(pIndex->Put("a kept", pKept));
	AssertTrue(pIndex->Put("a gone", pGone));
	AssertTrue(pIndex->Put("last", pLast));
	pRoot->Add(pArray);
	pRoot->Add(pSet);
	pRoot->Add(pMap);
	pRoot->Add(pIndex);
	//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
	pArray = NULL;
	pSet = NULL;
	pMap = NULL;
	pIndex = NULL;
	pKept = NULL;
	pGone = NULL;
	pLast = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(sStore.pcDatabase->Remove(oiGone));
	sStore.Kill();

	sStore.Init();
	pArray = gcObjects.Get<CArrayObject>("Array");
	pSet = gcObjects.Get<CSetObject>("Set");
	pMap = gcObjects.Get<CMapObject>("Map");
	pIndex = gcObjects.Get<CIndexObject>("Index");
	pKept = gcObjects.Get<CString>("Kept");
	pLast = gcObjects.Get<CString>("Last");
	AssertTrue(gcObjects.Get<CString>("Gone").IsNull());

	AssertSize(2, pArray->NumElements());
	AssertPointer(pKept.Object(), pArray->Get(0).Object());
	AssertPointer(pLast.Object(), pArray->Get(1).Object());

	AssertSize(2, pSet->NumElements());
	AssertTrue(pSet->Contains(pKept));
	AssertTrue(pSet->Contains(pLast));

	AssertSize(2, pMap->NumElements());
	AssertPointer(pLast.Object(), pMap->Get(pKept).Object());
	AssertTrue(pMap->Get(pLast).IsNull());

	AssertSize(2, pIndex->NumElements());
	AssertPointer(pKept.Object(), pIndex->Get("a kept").Object());
	AssertPointer(pLast.Object(), pIndex->Get("last").Object());
	AssertTrue(pIndex->Get("a gone").IsNull());

	//They can be changed, saved and read again.
	AssertTrue(pMap->Put(pLast, pKept));
	pGone = OPNMalloc<CString>("Gone", "again");
	AssertTrue(pIndex->Put("a gone", pGone));
	AssertTrue(pSet->Add(pGone));
	AssertTrue(pArray->Add(pGone));
	pGone = NULL;
	pArray = NULL;
	pSet = NULL;
	pMap = NULL;
	pIndex = NULL;
	pKept = NULL;
	pLast = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertSize(0, NumStoredPointersToMissing());

	sStore.Init();
	pArray = gcObjects.Get<CArrayObject>("Array");
	pSet = gcObjects.Get<CSetObject>("Set");
	pMap = gcObjects.Get<CMapObject>("Map");
	pIndex = gcObjects.Get<CIndexObject>("Index");
	pLast = gcObjects.Get<CString>("Last");
	AssertSize(3, pArray->NumElements());
	AssertSize(3, pSet->NumElements());
	AssertSize(2, pMap->NumElements());
	AssertString("kept", ((CString*)pMap->Get(pLast).Object())->Text());
	AssertSize(3, pIndex->NumElements());
	AssertString("again", pIndex->Get<CString>("a gone")->Text());
	pArray = NULL;
	pSet = NULL;
	pMap = NULL;
	pIndex = NULL;
	pLast = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Only a whole world is committed.  Door is destroyed, and its holder is in
// memory (bHeld) and left dirty, or isn't.  A commit with no flush is refused, and closing after the
// changes are discarded, or with them neither flushed nor discarded,
// commits none of it.  Flushed, it is committed.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyCommitted(bool bDiscard, bool bHeld)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	SLogConfig				sLogConfig;
	CMemoryFile				cLog;
	char					szLog[1024];

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	if (bHeld)
	{
		pFirst = gcObjects.Get<CTestNamedString>("First");
	}
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor->Destroy());
	pDoor = NULL;
	pFirst = NULL;
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(sStore.pcDatabase->CommitSoFar());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Cannot commit part of the objects' changes.") != NULL);
	if (bDiscard)
	{
		ObjectsDiscard();
		sStore.Close(true);
	}
	else
	{
		StartCapturingLog(&cLog, &sLogConfig);
		sStore.Close(false);
		StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
		AssertTrue(strstr(szLog, "Dropped part of the objects' changes") != NULL);
	}
	AssertSize(0, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	AssertString("closed", pFirst->mszString->Text());
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor->Destroy());
	pDoor = NULL;
	AssertTrue(pFirst->mszString.IsNull());
	pFirst = NULL;
	AssertTrue(gcObjects.CommitSoFar());
	sStore.Kill();
	AssertSize(0, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	AssertTrue(gcObjects.Get<CString>("Door").IsNull());
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Discarding drops what was saved into the session since the last commit.
// That is said, and is no success, when some of it had been flushed.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDiscardAfterFlush(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;
	SLogConfig			sLogConfig;
	CMemoryFile			cLog;
	char				szLog[1024];

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteDoor();

	//Nothing saved since the flush: what was flushed is committed.
	sStore.Init();
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("flushed");
	AssertTrue(ObjectsFlush());
	pDoor->Set("discarded");
	ObjectsDiscard();
	pDoor = NULL;
	sStore.Kill();
	AssertStoredDoor("flushed");

	//Door is saved again as it is freed, over what was flushed.
	sStore.Init();
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("flushed again");
	AssertTrue(ObjectsFlush());
	pDoor->Set("freed");
	pDoor = NULL;
	ObjectsDiscard();
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(gcObjects.CommitSoFar());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "the rest of them were discarded") != NULL);
	StartCapturingLog(&cLog, &sLogConfig);
	sStore.Close(false);
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Dropped the objects flushed since the last commit") != NULL);
	AssertStoredDoor("flushed");

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An object saved as it is freed into a new store, with nothing flushed: the
// store's schema is part of what is dropped, and that is no error.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDiscardFirstSave(void)
{
	CFileUtil			cFileUtil;
	STestStoredObjects	sStore;
	Ptr<CString>		pDoor;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	sStore.Init();
	pDoor = OPNMalloc<CString>("Door", "closed");
	AssertTrue(gcObjects.ForceSave((CBaseObject*)pDoor.Object()));
	pDoor = NULL;
	ObjectsDiscard();
	sStore.Kill();

	sStore.Init();
	AssertTrue(gcObjects.Get<CString>("Door").IsNull());
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Door is moved from First to Second and First is freed, which saves it
// without Door.  Nothing commits that until Second is saved too.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsMoved(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pSecond;
	size					uiFlush;

	for (uiFlush = 0; uiFlush < 2; uiFlush++)
	{
		cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
		TestStoredObjectsWriteHolders();

		sStore.Init();
		gcObjects.AddConstructor<CTestNamedString>();
		pFirst = gcObjects.Get<CTestNamedString>("First");
		pSecond = gcObjects.Get<CTestNamedString>("Second");
		pSecond->mszString = pFirst->mszString;
		pFirst->mszString = Null();
		pFirst = NULL;
		if (uiFlush == 1)
		{
			AssertTrue(ObjectsFlush());
		}
		ObjectsDiscard();
		pSecond = NULL;
		sStore.Kill();

		sStore.Init();
		gcObjects.AddConstructor<CTestNamedString>();
		pFirst = gcObjects.Get<CTestNamedString>("First");
		pSecond = gcObjects.Get<CTestNamedString>("Second");
		AssertBool(uiFlush == 1, pFirst->mszString.IsNull());
		AssertBool(uiFlush == 0, pSecond->mszString.IsNull());
		pFirst = NULL;
		pSecond = NULL;
		AssertTrue(ObjectsFlush());
		sStore.Kill();
	}

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What takes a stored object that points at new ones out of memory, or
// saves it where it is.
//
//////////////////////////////////////////////////////////////////////////
enum ETestSaveNew
{
	TSN_Kill,		//With a holder, so a hollow takes its place.
	TSN_Free,		//The last pointer to it goes.
	TSN_NewHeld,	//The same, with the first new object held from the stack.
	TSN_Flush,		//It stays, held from the stack only, so nothing here can find the root.
	TSN_Evict,
	TSN_UnloadAll,
	TSN_Num
};


//////////////////////////////////////////////////////////////////////////
//
// First, which is stored, is pointed at a new object that points at another,
// that at a third and that back at the first of them.  However First is
// saved they are all saved, and none is saved before something stored
// points at it.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsSaveNew(ETestSaveNew eSaveNew)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pNew;
	Ptr<CTestNamedString>	pLoose;
	Ptr<CRoot>				pRoot;
	int64					iNumIndices;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	iNumIndices = sStore.pcDatabase->NumIndices();
	if ((eSaveNew == TSN_Kill) || (eSaveNew == TSN_Evict))
	{
		pRoot = ORoot();
		AssertLong(2, pRoot->NumObjects());
	}
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pNew = OPMalloc<CTestNamedString>(Null(), Null(), "new 3");
	pNew = OPMalloc<CTestNamedString>(OPMalloc<CString>("held by 2"), pNew, "new 2");
	pNew = OPMalloc<CTestNamedString>(Null(), pNew, "new 1");
	pNew->mpAnother->mpAnother->mpAnother = pNew;
	pLoose = OPMalloc<CTestNamedString>(Null(), pNew, "loose");
	AssertFalse(pNew->NeedsSaving());
	pFirst->mpAnother = pNew;
	AssertFalse(pNew->IsHeldByRecord());
	if (eSaveNew != TSN_NewHeld)
	{
		pNew = NULL;
		pLoose = NULL;
	}

	switch (eSaveNew)
	{
	case TSN_Kill:
		pFirst->Kill();
		break;
	case TSN_Evict:
		AssertTrue(pFirst->Evict());
		AssertTrue(pFirst.IsHollow());
		break;
	case TSN_Flush:
		AssertTrue(ObjectsFlush());
		AssertTrue(pFirst->mpAnother->IsStored());
		AssertFalse(pFirst->mpAnother->IsDirty());
		break;
	case TSN_UnloadAll:
		AssertTrue(gcObjects.UnloadAll());
		break;
	default:
		break;
	}
	pFirst = NULL;
	if (eSaveNew == TSN_NewHeld)
	{
		AssertTrue(pNew->IsHeldByRecord());
		AssertTrue(pNew->NeedsSaving());
	}
	pRoot = NULL;

	//The loose object, which nothing stored points at, isn't saved and isn't an error.
	AssertTrue(ObjectsFlush());
	pNew = NULL;
	pLoose = NULL;
	AssertLong(iNumIndices + 4, sStore.pcDatabase->NumIndices());
	sStore.Kill();
	AssertSize(0, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pNew = pFirst->mpAnother;
	AssertString("new 1", pNew->mszEmbedded.Text());
	AssertString("new 2", pNew->mpAnother->mszEmbedded.Text());
	AssertString("held by 2", pNew->mpAnother->mszString->Text());
	AssertString("new 3", pNew->mpAnother->mpAnother->mszEmbedded.Text());
	AssertPointer(pNew.Object(), pNew->mpAnother->mpAnother->mpAnother.Object());
	pFirst = NULL;
	pNew = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A new object marked as held by a record, and killed or destroyed before it
// is saved: nothing in the database is left pointing at it.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsNewGoneBeforeSaved(bool bDestroy)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CString>			pNew;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pNew = OPMalloc<CString>("new");
	pFirst->mszString = pNew;
	pFirst = NULL;
	AssertTrue(pNew->IsHeldByRecord());
	if (bDestroy)
	{
		AssertTrue(pNew->Destroy());
	}
	else
	{
		pNew->Kill();
	}
	pNew = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	AssertSize(bDestroy ? 1 : 0, NumStoredPointersToMissing());

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pFirst = gcObjects.Get<CTestNamedString>("First");
	AssertBool(bDestroy, pFirst->mszString.IsNull());
	pFirst = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit of a destroy and of new objects, stopped at every step: Door is
// there and First points at it, or it is gone and First points at the new
// object, which is there.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsCrash(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	SLogConfig				sLogConfig;
	size					uiSteps;
	size					uiKept;
	bool					bCommitted;

	uiKept = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
		TestStoredObjectsWriteHolders();

		sStore.Init();
		gcObjects.AddConstructor<CTestNamedString>();
		pDoor = gcObjects.Get<CString>("Door");
		AssertTrue(pDoor->Destroy());
		pDoor = NULL;
		pFirst = gcObjects.Get<CTestNamedString>("First");
		pFirst->mszString = OPMalloc<CString>("new");
		pFirst = NULL;
		sLogConfig = gcLogger.SetSilent();
		sStore.pcDatabase->StopCommitAfter(uiSteps);
		bCommitted = gcObjects.CommitSoFar();
		sStore.Crash();
		gcLogger.SetConfig(&sLogConfig);

		AssertSize(0, NumStoredPointersToMissing());
		sStore.Init();
		gcObjects.AddConstructor<CTestNamedString>();
		pDoor = gcObjects.Get<CString>("Door");
		pFirst = gcObjects.Get<CTestNamedString>("First");
		if (pDoor.IsNotNull())
		{
			AssertFalse(bCommitted);
			AssertPointer(pDoor.Object(), pFirst->mszString.Dereference());
			uiKept++;
		}
		else
		{
			AssertString("new", pFirst->mszString->Text());
		}
		pDoor = NULL;
		pFirst = NULL;
		AssertTrue(ObjectsFlush());
		sStore.Kill();
	}
	AssertTrue(uiKept > 0);
	AssertTrue(uiKept < uiSteps - 1);

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A destroyed object's pointers go wherever they are: in a holder that was
// never stored, in a transient one, on the stack.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyUnstoredHolders(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CString>			pDoorAgain;
	Ptr<CTestNamedString>	pNew;
	Ptr<CTestNamedString>	pTransient;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	pDoorAgain = pDoor;
	pNew = OPMalloc<CTestNamedString>(pDoor, Null(), "new");
	pTransient = OTMalloc<CTestNamedString>(pDoor, Null(), "transient");
	AssertTrue(pDoor->Destroy());
	AssertTrue(pDoor.IsNull());
	AssertTrue(pDoorAgain.IsNull());
	AssertTrue(pNew->mszString.IsNull());
	AssertTrue(pTransient->mszString.IsNull());
	AssertTrue(gcObjects.Get<CString>("Door").IsNull());
	pNew = NULL;
	pTransient = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
	//First, which wasn't in memory.
	AssertSize(1, NumStoredPointersToMissing());

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A holder that can't be loaded, as its record is damaged, doesn't stop
// Door being destroyed.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyHolderUnloadable(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	OIndex					oiFirst;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	oiFirst = sStore.pcDatabase->GetIndex("First");
	AssertTrue(sStore.pcDatabase->Set(oiFirst, (void*)"damaged", 8));
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor->Destroy());
	AssertTrue(pDoor.IsNull());
	AssertTrue(ObjectsFlush());
	AssertFalse(sStore.pcDatabase->Contains("Door"));
	AssertTrue(sStore.pcDatabase->Contains(oiFirst));
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A record once had a list of the object's holders after its fields.  A
// record that still has one is read as one without: the list is neither
// read nor checked (Door's names an object that was never there), and it is
// gone once the object is saved again.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsOldHoldersList(void)
{
	//Its length, what it is, one holder: a pointer's header of index 0x77, one object, embedded at 0.
	static const uint8	auiList[] = { 28, 0, 0, 0, 'H', 'E', 'A', 0, 1, 0, 0, 0, 'I', 'D', 'X', 0, 0x77, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 };
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	OIndex					oiDoor;
	uint8					auiRecord[512];
	lsize					uiRecord;
	lsize					uiSaved;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	oiDoor = sStore.pcDatabase->GetIndex("Door");
	uiRecord = 0;
	AssertTrue(sStore.pcDatabase->Get(oiDoor, &uiRecord, auiRecord, sizeof(auiRecord) - sizeof(auiList)));
	AssertTrue(uiRecord != 0);
	memcpy(&auiRecord[(size)uiRecord], auiList, sizeof(auiList));
	AssertTrue(sStore.pcDatabase->Set(oiDoor, auiRecord, uiRecord + sizeof(auiList)));
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertString("closed", pDoor->Text());
	AssertFalse(pDoor->IsDirty());
	AssertSize(0, pDoor->NumHeapFroms());
	pFirst = gcObjects.Get<CTestNamedString>("First");
	AssertTrue(pFirst->mszString == pDoor);
	AssertSize(1, pDoor->NumHeapFroms());
	uiSaved = 0;
	AssertTrue(sStore.pcDatabase->Get(oiDoor, &uiSaved, auiRecord, sizeof(auiRecord)));
	AssertLSize(uiRecord + sizeof(auiList), uiSaved);

	pDoor->Set("opened");
	pDoor = NULL;
	pFirst = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(sStore.pcDatabase->Get(oiDoor, &uiSaved, auiRecord, sizeof(auiRecord)));
	AssertLSize(uiRecord, uiSaved);
	sStore.Kill();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	AssertString("opened", pDoor->Text());
	pDoor = NULL;
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What a destroyed object points to is neither loaded, changed nor saved.
// One Shed holds a hollow no other object in memory holds, one that Second
// holds too, and one that is loaded and Second holds.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsDestroyPointsTo(bool bTogether)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CArrayObject>		pShed;
	Ptr<CArrayObject>		pOther;
	Ptr<CArrayObject>		pSecond;
	Ptr<CString>			pOnly;
	Ptr<CString>			pShared;
	Ptr<CString>			pLoaded;
	OIndex					oiShed;
	OIndex					oiOther;
	OIndex					oiOnly;
	OIndex					oiShared;
	OIndex					oiLoaded;
	CArrayOIndex			aoiDestroyed;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	sStore.Init();
	pRoot = ORoot();
	pOnly = OPMalloc<CString>("only");
	pShared = OPMalloc<CString>("shared");
	pLoaded = OPNMalloc<CString>("Loaded", "loaded");
	pShed = OPNMalloc<CArrayObject>("Shed");
	pOther = OPNMalloc<CArrayObject>("Other");
	pSecond = OPNMalloc<CArrayObject>("Second");
	pShed->Add(pOnly);
	pShed->Add(pShared);
	pShed->Add(pLoaded);
	pShed->Add(pOther);
	pOther->Add(pShed);
	pOther->Add(pOnly);
	pSecond->Add(pShared);
	pSecond->Add(pLoaded);
	pRoot->Add(pShed);
	pRoot->Add(pOther);
	pRoot->Add(pSecond);
	oiOnly = pOnly.GetIndex();
	oiShared = pShared.GetIndex();
	oiLoaded = pLoaded.GetIndex();
	oiShed = pShed.GetIndex();
	oiOther = pOther.GetIndex();
	pOnly = NULL;
	pShared = NULL;
	pLoaded = NULL;
	pShed = NULL;
	pOther = NULL;
	pSecond = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	sStore.Init();
	pRoot = ORoot();
	AssertLong(3, pRoot->NumObjects());
	pSecond = gcObjects.Get<CArrayObject>("Second");
	pLoaded = gcObjects.Get<CString>("Loaded");
	pShed = gcObjects.Get<CArrayObject>("Shed");
	AssertTrue(gcObjects.TestGetFromMemory(oiOnly).IsHollow());
	AssertTrue(gcObjects.TestGetFromMemory(oiShared).IsHollow());
	AssertFalse(pLoaded->IsDirty());

	aoiDestroyed.Init();
	aoiDestroyed.Add(oiShed);
	if (bTogether)
	{
		//Other, which holds Shed and is held by it, is a hollow till now.
		aoiDestroyed.Add(oiOther);
	}
	AssertTrue(gcObjects.Destroy(&aoiDestroyed));
	aoiDestroyed.Kill();
	AssertTrue(pShed.IsNull());

	AssertTrue(gcObjects.TestGetFromMemory(oiOnly).IsNull());
	AssertTrue(gcObjects.TestGetFromMemory(oiShared).IsHollow());
	AssertString("loaded", pLoaded->Text());
	AssertFalse(pLoaded->IsDirty());
	AssertFalse(pSecond->IsDirty());
	AssertLong(bTogether ? 1 : 2, pRoot->NumObjects());
	AssertFalse(sStore.pcDatabase->Contains(oiShed));
	AssertBool(!bTogether, sStore.pcDatabase->Contains(oiOther));
	AssertTrue(sStore.pcDatabase->Contains(oiOnly));
	AssertTrue(sStore.pcDatabase->Contains(oiShared));
	AssertTrue(sStore.pcDatabase->Contains(oiLoaded));
	pLoaded = NULL;
	pSecond = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//Other's record alone still points at Shed.
	AssertSize(bTogether ? 0 : 1, NumStoredPointersToMissing());

	sStore.Init();
	pRoot = ORoot();
	AssertLong(bTogether ? 1 : 2, pRoot->NumObjects());
	pSecond = gcObjects.Get<CArrayObject>("Second");
	AssertSize(2, pSecond->NumElements());
	AssertString("shared", pSecond->Get<CString>(0)->Text());
	AssertString("loaded", pSecond->Get<CString>(1)->Text());
	pOther = gcObjects.Get<CArrayObject>("Other");
	AssertBool(bTogether, pOther.IsNull());
	if (!bTogether)
	{
		AssertSize(1, pOther->NumElements());
		AssertString("only", pOther->Get<CString>(0)->Text());
	}
	pOther = NULL;
	pSecond = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Holds an object weakly and a transient one, and counts the times one of it is freed.
//
//////////////////////////////////////////////////////////////////////////
class CTestWeakString : public CObject
{
CONSTRUCTABLE(CTestWeakString)
DESTRUCTABLE(CTestWeakString)
public:
	Weak<CString>	mwString;
	Ptr<CString>	mpTransient;
	int32			mi;

	static int		miFreed;

	void Init(void)
	{
		PreInit();
		mi = 7;
		PostInit();
	}

	void Class(void) override
	{
		W_Pointer(mwString);
		M_TransientPointer(mpTransient);
		U_Int32(mi);
	}

	void Free(void) override
	{
		miFreed++;
	}
};
int CTestWeakString::miFreed = 0;


//////////////////////////////////////////////////////////////////////////
//
// Evict saves an object and frees its memory, and what points at it loads it
// again when it is used.
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsEvictOne(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pFirst;
	Ptr<CTestNamedString>	pSecond;
	Ptr<CTestNamedString>	pNew;
	Ptr<CTestWeakString>	pWeak;
	OIndex					oiNew;
	int64					iNumIndexes;
	int						iDistToRoot;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	gcObjects.AddConstructor<CTestWeakString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pFirst = gcObjects.Get<CTestNamedString>("First");
	pSecond = gcObjects.Get<CTestNamedString>("Second");

	//Unchanged and held from the heap and the stack: both point at the hollow, which is as far from the root.
	iDistToRoot = pFirst->GetDistToRoot();
	AssertTrue(pFirst->Evict());
	AssertTrue(pFirst.IsHollow());
	AssertInt(iDistToRoot, pFirst.BaseObject()->GetDistToRoot());
	AssertTrue(gcObjects.TestGetFromMemory("First").IsHollow());
	AssertString("first", pFirst->mszEmbedded.Text());
	AssertFalse(pFirst.IsHollow());

	//Changed: what is loaded again is what was saved.  Evicted again, it is still out.
	pFirst->mszString->Set("ajar");
	pFirst->SetDirty(true);
	AssertTrue(pFirst->Evict());
	AssertTrue(pFirst.BaseObject()->Evict());
	AssertTrue(pFirst.IsHollow());
	AssertString("ajar", pFirst->mszString->Text());
	AssertFalse(pFirst->IsDirty());

	//Never stored, but the root can be found from it.  What only it holds goes with it, and what another holds stays.
	pDoor = pFirst->mszString;
	pNew = OPMalloc<CTestNamedString>(OPMalloc<CString>("alone"), pSecond, "new");
	oiNew = pNew->GetIndex();
	pSecond->mszString = pDoor;
	pSecond->mpAnother = pNew;
	iNumIndexes = gcObjects.NumMemoryIndexes();
	AssertTrue(pNew->Evict());
	AssertTrue(pNew.IsHollow());
	AssertTrue(sStore.pcDatabase->Contains(oiNew));
	AssertLong(iNumIndexes - 1, gcObjects.NumMemoryIndexes());
	AssertFalse(pSecond.IsHollow());
	AssertFalse(pDoor.IsHollow());
	AssertString("alone", pNew->mszString->Text());
	AssertPointer(pSecond.Object(), pNew->mpAnother.Object());

	//Its holder lets go of it while it is out: the hollow goes, and its record stays, as when it is in memory.
	AssertTrue(pNew->Evict());
	pNew = NULL;
	pSecond->mpAnother = Null();
	AssertLong(iNumIndexes - 2, gcObjects.NumMemoryIndexes());
	AssertTrue(sStore.pcDatabase->Contains(oiNew));

	//A weak pointer to it finds it again.  A weak pointer in it is lost, and so is a pointer to a transient object, and
	//Free is called.
	pWeak = OPNMalloc<CTestWeakString>("Weak");
	pRoot->Add(pWeak);
	pWeak->mpTransient = OTMalloc<CString>("transient");
	pWeak->mwString = pDoor;
	AssertTrue(pDoor->Evict());
	AssertTrue(pWeak->mwString.IsNotNull());
	AssertString("ajar", pWeak->mwString.Get()->Text());
	CTestWeakString::miFreed = 0;
	AssertTrue(pWeak->Evict());
	AssertInt(1, CTestWeakString::miFreed);
	AssertInt(7, pWeak->mi);
	AssertTrue(pWeak->mwString.IsNull());
	AssertTrue(pWeak->mpTransient.IsNull());

	//Destroyed while it is out.
	AssertTrue(pWeak->Evict());
	AssertTrue(pWeak->Destroy());
	AssertTrue(pWeak.IsNull());
	AssertTrue(pDoor->Evict());
	AssertTrue(gcObjects.Destroy(pDoor.BaseObject()));
	AssertTrue(pDoor.IsNull());
	AssertTrue(pFirst->mszString.IsNull());
	AssertTrue(pSecond->mszString.IsNull());

	pFirst = NULL;
	pSecond = NULL;
	pRoot = NULL;
	AssertTrue(gcObjects.CommitSoFar());
	sStore.Kill();
	AssertSize(0, NumStoredPointersToMissing());

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// What can't be evicted stays as it is, and why is logged.
//
//////////////////////////////////////////////////////////////////////////
void AssertNotEvicted(CPointer pObject, const char* szExpected)
{
	SLogConfig	sLogConfig;
	CMemoryFile	cLog;
	char		szLog[1024];

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(pObject.BaseObject()->Evict());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, szExpected) != NULL);
	AssertFalse(pObject.IsHollow());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjectsEvictRefused(void)
{
	CFileUtil				cFileUtil;
	STestStoredObjects		sStore;
	Ptr<CRoot>				pRoot;
	Ptr<CTestNamedString>	pTransient;
	Ptr<CTestNamedString>	pLoose;

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
	TestStoredObjectsWriteHolders();

	sStore.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	AssertNotEvicted(pRoot, "Cannot evict the root.");

	pTransient = OTMalloc<CTestNamedString>(Null(), Null(), "transient");
	pRoot->Add(pTransient);
	AssertNotEvicted(pTransient, "it is transient");
	AssertString("transient", pTransient->mszEmbedded.Text());

	pLoose = OPMalloc<CTestNamedString>(Null(), Null(), "loose");
	AssertNotEvicted(pLoose, "it was never stored");
	AssertString("loose", pLoose->mszEmbedded.Text());

	pLoose = NULL;
	pRoot->Remove(pTransient);
	pTransient = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(STORED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStoredObjects(void)
{
	int	i;

	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();
	DataOrderersInit();

	TestStoredObjectsWithoutPathToRoot();
	TestStoredObjectsEvict();
	TestStoredObjectsKillChecksDirty();
	TestStoredObjectsKillLeavesHollow();
	TestStoredObjectsDestroy();
	TestStoredObjectsDestroyForward();
	TestStoredObjectsDestroyHeldWhileHollow();
	TestStoredObjectsDestroyCommitted(false, false);
	TestStoredObjectsDestroyCommitted(true, false);
	TestStoredObjectsDestroyCommitted(false, true);
	TestStoredObjectsDestroyCommitted(true, true);
	TestStoredObjectsMissingMembers();
	TestStoredObjectsDiscardAfterFlush();
	TestStoredObjectsDiscardFirstSave();
	TestStoredObjectsMoved();
	for (i = 0; i < TSN_Num; i++)
	{
		TestStoredObjectsSaveNew((ETestSaveNew)i);
	}
	TestStoredObjectsNewGoneBeforeSaved(false);
	TestStoredObjectsNewGoneBeforeSaved(true);
	TestStoredObjectsCrash();
	TestStoredObjectsDestroyUnstoredHolders();
	TestStoredObjectsDestroyHolderUnloadable();
	TestStoredObjectsOldHoldersList();
	TestStoredObjectsDestroyPointsTo(false);
	TestStoredObjectsDestroyPointsTo(true);
	TestStoredObjectsEvictOne();
	TestStoredObjectsEvictRefused();

	DataOrderersKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

