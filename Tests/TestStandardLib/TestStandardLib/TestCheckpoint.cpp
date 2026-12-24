#include "BaseLib/Codabase.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/String.h"
#include "TestLib/Assert.h"
#include "TestObjectStore.h"


#define CHECKPOINT_DIRECTORY	"Output" _FS_ "Checkpoint"
#define CHECKPOINT_NEVER		((int64)1000 * 60 * 60 * 24)  //Longer than the tests run.


//////////////////////////////////////////////////////////////////////////
//
// The root holds two arrays, Here and There, and Here holds Door.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointWriteWorld(void)
{
	CFileUtil			cFileUtil;
	STestObjectStore	sStore;
	Ptr<CRoot>			pRoot;
	Ptr<CArrayObject>	pHere;
	Ptr<CArrayObject>	pThere;
	Ptr<CString>		pDoor;

	cFileUtil.RemoveDir(CHECKPOINT_DIRECTORY);
	sStore.Init(CHECKPOINT_DIRECTORY);
	//noinspection DuplicatedCode: another small world; only letting go of its pointers and saving it are the same.
	pRoot = ORoot();
	pHere = OPNMalloc<CArrayObject>("Here");
	pThere = OPNMalloc<CArrayObject>("There");
	pDoor = OPNMalloc<CString>("Door", "closed");
	pHere->Add(pDoor);
	pRoot->Add(pHere);
	pRoot->Add(pThere);
	pDoor = NULL;
	pHere = NULL;
	pThere = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Door says in the store as a crash left it.
//
//////////////////////////////////////////////////////////////////////////
void AssertCheckpointDoor(const char* szExpected)
{
	STestObjectStore	sStore;
	Ptr<CString>		pDoor;

	sStore.Init(CHECKPOINT_DIRECTORY);
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertString(szExpected, pDoor->Text());
	pDoor = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A checkpoint is due a set time after the last commit, whoever made that.
// One that isn't due saves nothing and succeeds.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointTime(void)
{
	STestObjectStore	sStore;
	Ptr<CString>		pDoor;

	TestCheckpointWriteWorld();

	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(CHECKPOINT_NEVER, CHECKPOINT_BYTES);
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("not due");
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(pDoor->IsDirty());
	ObjectsDiscard();
	pDoor = NULL;
	sStore.Crash();
	AssertCheckpointDoor("closed");

	//The time is up, and starts again.
	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(2000, CHECKPOINT_BYTES);
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("due");
	ThreadSleep(2050);
	AssertTrue(gcObjects.Checkpoint());
	AssertFalse(pDoor->IsDirty());
	pDoor->Set("too soon");
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(pDoor->IsDirty());
	ObjectsDiscard();
	pDoor = NULL;
	sStore.Crash();
	AssertCheckpointDoor("due");

	//CommitSoFar starts it again too.
	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(2000, CHECKPOINT_BYTES);
	pDoor = gcObjects.Get<CString>("Door");
	ThreadSleep(2050);
	pDoor->Set("committed");
	AssertTrue(gcObjects.CommitSoFar());
	pDoor->Set("too soon");
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(pDoor->IsDirty());
	ObjectsDiscard();
	pDoor = NULL;
	sStore.Crash();
	AssertCheckpointDoor("committed");
}


//////////////////////////////////////////////////////////////////////////
//
// A checkpoint is due once enough bytes wait to be committed.  Those are of
// objects saved as they were freed: one changed in memory isn't counted.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointBytes(void)
{
	STestObjectStore	sStore;
	Ptr<CString>		pDoor;
	char				szLong[2001];

	TestCheckpointWriteWorld();
	memset(szLong, 'x', 2000);
	szLong[2000] = 0;

	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(CHECKPOINT_NEVER, 2000);
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("short");
	pDoor = NULL;
	AssertTrue(sStore.pcDatabase->UncommittedBytes() > 0);
	AssertTrue(sStore.pcDatabase->UncommittedBytes() < 2000);
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(sStore.pcDatabase->UncommittedBytes() > 0);

	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set(szLong);
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(pDoor->IsDirty());

	pDoor = NULL;
	AssertTrue(sStore.pcDatabase->UncommittedBytes() >= 2000);
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(sStore.pcDatabase->UncommittedBytes() == 0);
	sStore.Crash();
	AssertCheckpointDoor(szLong);
}


//////////////////////////////////////////////////////////////////////////
//
// Door is moved from Here to There and the checkpoint stopped at every step
// of its commit: Door is in exactly one of them.  Here is freed before it,
// so it was saved without Door already.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointMoveCrash(void)
{
	STestObjectStore	sStore;
	Ptr<CArrayObject>	pHere;
	Ptr<CArrayObject>	pThere;
	Ptr<CString>		pDoor;
	SLogConfig			sLogConfig;
	size				uiSteps;
	size				uiMoved;
	size				uiNotMoved;
	bool				bCommitted;

	uiMoved = 0;
	uiNotMoved = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		TestCheckpointWriteWorld();
		sStore.Init(CHECKPOINT_DIRECTORY);
		gcObjects.SetCheckpointLimits(0, CHECKPOINT_BYTES);
		pHere = gcObjects.Get<CArrayObject>("Here");
		pThere = gcObjects.Get<CArrayObject>("There");
		pDoor = gcObjects.Get<CString>("Door");
		AssertTrue(pHere->Remove(pDoor));
		AssertTrue(pThere->Add(pDoor));
		pHere = NULL;
		sLogConfig = gcLogger.SetSilent();
		sStore.pcDatabase->StopCommitAfter(uiSteps);
		bCommitted = gcObjects.Checkpoint();
		pThere = NULL;
		pDoor = NULL;
		sStore.Crash();

		sStore.Init(CHECKPOINT_DIRECTORY);
		gcLogger.SetConfig(&sLogConfig);
		pHere = gcObjects.Get<CArrayObject>("Here");
		pThere = gcObjects.Get<CArrayObject>("There");
		AssertSize(1, pHere->NumElements() + pThere->NumElements());
		if (pThere->NumElements() == 1)
		{
			uiMoved++;
		}
		else
		{
			AssertFalse(bCommitted);
			uiNotMoved++;
		}
		pHere = NULL;
		pThere = NULL;
		AssertTrue(ObjectsFlush());
		sStore.Kill();
	}
	AssertTrue(uiMoved > 1);
	AssertTrue(uiNotMoved > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A new object that nothing holds but the stack is left out, and the
// checkpoint succeeds.  So does one with nothing to save.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointUnattached(void)
{
	STestObjectStore	sStore;
	Ptr<CString>		pDoor;
	Ptr<CString>		pLoose;
	OIndex				oiLoose;

	TestCheckpointWriteWorld();
	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(0, CHECKPOINT_BYTES);
	AssertTrue(gcObjects.Checkpoint());
	pLoose = OPMalloc<CString>("loose");
	oiLoose = pLoose->GetIndex();
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("open");
	AssertTrue(gcObjects.Checkpoint());
	AssertFalse(pDoor->IsDirty());
	AssertTrue(pLoose->IsDirty());
	AssertFalse(sStore.pcDatabase->Contains(oiLoose));
	AssertTrue(gcObjects.Checkpoint());
	pDoor = NULL;
	pLoose = NULL;
	sStore.Crash();
	AssertCheckpointDoor("open");

	//With no database there is nothing to save to, and nothing is changed.
	ObjectsInit();
	gcObjects.SetCheckpointLimits(0, 0);
	pLoose = OPMalloc<CString>("loose");
	AssertTrue(gcObjects.Checkpoint());
	AssertTrue(pLoose->IsDirty());
	pLoose = NULL;
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A checkpoint whose commit fails says so, and so does each one after it.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpointFails(void)
{
	STestObjectStore	sStore;
	Ptr<CString>		pDoor;
	SLogConfig			sLogConfig;

	TestCheckpointWriteWorld();
	sStore.Init(CHECKPOINT_DIRECTORY);
	gcObjects.SetCheckpointLimits(0, CHECKPOINT_BYTES);
	pDoor = gcObjects.Get<CString>("Door");
	pDoor->Set("open");
	sLogConfig = gcLogger.SetSilent();
	sStore.pcDatabase->StopCommitAfter(1);
	AssertFalse(gcObjects.Checkpoint());
	AssertTrue(sStore.pcDatabase->IsFailed());
	AssertFalse(gcObjects.Checkpoint());
	pDoor = NULL;
	sStore.Crash();
	gcLogger.SetConfig(&sLogConfig);
	AssertCheckpointDoor("closed");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCheckpoint(void)
{
	CFileUtil	cFileUtil;
	int64		iStart;

	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	//A 65 program with no kernal has no clock: no time passes, so none is ever up.
	iStart = GetDebugTickCount();
	ThreadSleep(50);
	if (GetDebugTickCount() != iStart)
	{
		TestCheckpointTime();
	}
	TestCheckpointBytes();
	TestCheckpointMoveCrash();
	TestCheckpointUnattached();
	TestCheckpointFails();

	cFileUtil.RemoveDir(CHECKPOINT_DIRECTORY);
	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

