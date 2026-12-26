//The 65C64 and the W65C816 run one thread (and their compiler is given every test's source).
#if !defined(__LIBC65__) || defined(__HCP65_THREADS__)
#include <string.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/DataIO.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/HollowObject.h"
#include "StandardLib/ObjectsThreads.h"
#include "StandardLib/ObjectsWorker.h"
#include "StandardLib/ArrayWeakObject.h"
#include "StandardLib/IndexObject.h"
#include "StandardLib/MapObject.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/SetObject.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Integer.h"
#include "StandardLib/Object.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/Objects.h"
#include "StandardLib/String.h"
#include "StandardLib/WeakPointer.h"
#include "TestLib/Assert.h"
#include "UnknownTestClasses.h"
#include "TestObjectFreeOrdering.h"


//Objects used from several threads at once.  Each test starts its threads with the locking on, has them register, and
//ends with the object system checked and every object accounted for.  They are
//run under ThreadSanitizer too (a TestStandardLib built with -DBASELIB_TSAN=ON).

#ifdef __W65C816__
#define TEST_OBJECTS_THREADS			4		//The HCP65's bank 0 holds four of TEST_OBJECTS_THREADS_STACK beside main's stack.
#else
#define TEST_OBJECTS_THREADS			8
#endif // __W65C816__
#ifdef __W65C816__
#define TEST_OBJECTS_THREADS_STEPS		200		//The HCP65's processor, time sliced, runs a tenth of the steps in minutes.
#define TEST_OBJECTS_THREADS_DIRTY_ROUNDS	2000
#define TEST_OBJECTS_THREADS_FIRSTS		2
#else
#define TEST_OBJECTS_THREADS_FIRSTS		50		//Times the threads all add a first object at once.
#define TEST_OBJECTS_THREADS_STEPS		2000
#define TEST_OBJECTS_THREADS_DIRTY_ROUNDS	200000	//TestObjectsThreadsDirtyAgainstWriter's marks against the writer.
#endif // __W65C816__
#define TEST_OBJECTS_THREADS_SLOTS		16
#define TEST_OBJECTS_THREADS_LIVE		0x11FE
#define TEST_OBJECTS_THREADS_FREED		0xDEAD
#define TEST_OBJECTS_THREADS_DIRECTORY	"Output" _FS_ "ObjectsThreads"
#define TEST_OBJECTS_THREADS_COUNTERS	64
#define TEST_OBJECTS_THREADS_HALF_LOADED	100		//Milliseconds a load stops half way for a thread that would see it.
#define TEST_OBJECTS_THREADS_ASSIGNS	20
#define TEST_OBJECTS_THREADS_STACK		0x2000	//The HCP65's thread stacks: those of
														//TestObjectsRunThreads free objects, 5.4KB deep at most (measured), past
														//the 3KB default.
#define TEST_OBJECTS_THREAD_STACK		0x2000	//And the tests' one or two threads, which load and save Codabases.


static int32	giTestThreadNodesFreed = 0;
static int32	giTestThreadNodesFreedOffHome = 0;	//Freed on a thread that isn't its object system's home: none should be.
static int32	giTestThreadNeedersFreedLate = 0;	//Freed after what they need: none should be.


class CTestThreadNode : public CObject
{
CONSTRUCTABLE(CTestThreadNode)
DESTRUCTABLE(CTestThreadNode)
public:
	Ptr<CTestThreadNode>	mpNext;
	Ptr<CTestThreadNode>	mpOther;
	Weak<CTestThreadNode>	mwWeak;
	int32					miState;	//TEST_OBJECTS_THREADS_LIVE until it is freed.

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	IsLive(void);
};


void CTestThreadNode::Init(void)
{
	PreInit();
	miState = TEST_OBJECTS_THREADS_LIVE;
	PostInit();
}


void CTestThreadNode::Class(void)
{
	M_Pointer(mpNext);
	M_Pointer(mpOther);
	W_Pointer(mwWeak);
	U_Int32(miState);
}


void CTestThreadNode::Free(void)
{
	miState = TEST_OBJECTS_THREADS_FREED;
	AtomicAdd(&giTestThreadNodesFreed, 1);
	if (!GetObjectsOrDefault()->IsHomeThread())
	{
		AtomicAdd(&giTestThreadNodesFreedOffHome, 1);
	}
}


//A node that a thread holds a Ptr to is never a freed one.
bool CTestThreadNode::IsLive(void)
{
	return miState == TEST_OBJECTS_THREADS_LIVE;
}


//An object with a primitive field: assigning it marks the object dirty, without the lock.
class CTestThreadCounter : public CObject
{
CONSTRUCTABLE(CTestThreadCounter)
DESTRUCTABLE(CTestThreadCounter)
public:
	Int32	miCount;
	Int32	miOther;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


void CTestThreadCounter::Init(void)
{
	PreInit();
	miCount = 0;
	miOther = 0;
	PostInit();
}


void CTestThreadCounter::Class(void)
{
	M_Int32(miCount);
	M_Int32(miOther);
}


void CTestThreadCounter::Free(void)
{
}


//An object whose fields threads write under its own fields lock while flushes save it: every save holds the lock
//while it reads them.
static int32	giTestObjectsLockedSaves = 0;	//How many times one was saved,
static int32	giTestObjectsLockedFrees = 0;	//freed,
static int32	giTestObjectsLockedAsked = 0;	//and asked for its fields lock (by a flush, before it takes it, and by a save).


class CTestThreadLocked : public CObject
{
CONSTRUCTABLE(CTestThreadLocked)
DESTRUCTABLE(CTestThreadLocked)
public:
	Int32						miValue;
	Ptr<CTestThreadLocked>		mpOther;
	CObjectsFieldsLock			mcFieldsLock;	//Not saved: all zeros, unlocked, as loaded.

	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;
	bool					Save(CObjectWriter* pcFile) override;
	CObjectsFieldsLock*		FieldsLock(void) override;
};


void CTestThreadLocked::Init(void)
{
	PreInit();
	miValue = 0;
	mcFieldsLock.Init();
	PostInit();
}


void CTestThreadLocked::Class(void)
{
	M_Int32(miValue);
	M_Pointer(mpOther);
}


void CTestThreadLocked::Free(void)
{
	AtomicAdd(&giTestObjectsLockedFrees, 1);
}


bool CTestThreadLocked::Save(CObjectWriter* pcFile)
{
	AtomicAdd(&giTestObjectsLockedSaves, 1);
	return true;
}


CObjectsFieldsLock* CTestThreadLocked::FieldsLock(void)
{
	AtomicAdd(&giTestObjectsLockedAsked, 1);
	return &mcFieldsLock;
}


//An object whose Save assigns the field it has just written, once: as another thread's assignment would that lands
//after a save has read the fields and before it has finished.
class CTestThreadBumped : public CObject
{
CONSTRUCTABLE(CTestThreadBumped)
DESTRUCTABLE(CTestThreadBumped)
public:
	Int32	miValue;
	bool	mbBump;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
};


void CTestThreadBumped::Init(void)
{
	PreInit();
	miValue = 0;
	mbBump = false;
	PostInit();
}


void CTestThreadBumped::Class(void)
{
	M_Int32(miValue);
	U_Bool(mbBump);
}


void CTestThreadBumped::Free(void)
{
}


bool CTestThreadBumped::Save(CObjectWriter* pcFile)
{
	if (mbBump)
	{
		mbBump = false;
		miValue = miValue + 1;
	}
	return true;
}


//An object that needs another to be there when it is freed (a Nes pointer): it is freed first.
class CTestThreadNeeder : public CObject
{
CONSTRUCTABLE(CTestThreadNeeder)
DESTRUCTABLE(CTestThreadNeeder)
public:
	Ptr<CTestThreadNode>	mpNeeds;

	void	Init(Ptr<CTestThreadNode> pNeeds);
	void	Class(void) override;
	void	Free(void) override;
};


void CTestThreadNeeder::Init(Ptr<CTestThreadNode> pNeeds)
{
	PreInit();
	mpNeeds = pNeeds;
	PostInit();
}


void CTestThreadNeeder::Class(void)
{
	Nes(M_Pointer(mpNeeds));
}


void CTestThreadNeeder::Free(void)
{
	if (mpNeeds.IsNull() || !mpNeeds->IsLive() || !GetObjectsOrDefault()->IsHomeThread())
	{
		AtomicAdd(&giTestThreadNeedersFreedLate, 1);
	}
}


//An object whose Free lets go of the one it holds.
class CTestThreadLetsGo : public CObject
{
CONSTRUCTABLE(CTestThreadLetsGo)
DESTRUCTABLE(CTestThreadLetsGo)
public:
	Ptr<CTestThreadNode>	mpHeld;

	void	Init(Ptr<CTestThreadNode> pHeld);
	void	Class(void) override;
	void	Free(void) override;
};


void CTestThreadLetsGo::Init(Ptr<CTestThreadNode> pHeld)
{
	PreInit();
	mpHeld = pHeld;
	PostInit();
}


void CTestThreadLetsGo::Class(void)
{
	M_Pointer(mpHeld);
}


void CTestThreadLetsGo::Free(void)
{
	mpHeld = NULL;
}


static int32	giTestObjectsHalfLoaded = 0;	//CTestThreadHalfLoaded's Load has begun, and waits half way,
static int32	giTestObjectsHalfSeen = 0;		//for the other thread to have looked at the object.
static bool		gbTestObjectsHalfFails = false;	//Load fails.
static bool		gbTestObjectsHalfUsesOthers = false;	//Load uses other objects (TestObjectsHalfLoadedUses).
static int32	giTestObjectsHalfOther = 0;		//The state of the stored one it loaded.
static CPointer*	gppTestObjectsHalfOnStack = NULL;	//A Ptr to the object being loaded, for Load to clear.


//An object that isn't whole until its Load ends, which gives another thread time to look at it before.
class CTestThreadHalfLoaded : public CObject
{
CONSTRUCTABLE(CTestThreadHalfLoaded)
DESTRUCTABLE(CTestThreadHalfLoaded)
public:
	int32						miState;	//Load's.
	Ptr<CTestThreadHalfLoaded>	mpNext;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


void CTestThreadHalfLoaded::Init(void)
{
	PreInit();
	miState = TEST_OBJECTS_THREADS_LIVE;
	PostInit();
}


void CTestThreadHalfLoaded::Class(void)
{
	U_Unknown(int32, miState);
	M_Pointer(mpNext);
}


void CTestThreadHalfLoaded::Free(void)
{
	miState = TEST_OBJECTS_THREADS_FREED;
}


bool CTestThreadHalfLoaded::Save(CObjectWriter* pcFile)
{
	return pcFile->WriteInt32(miState);
}


//From inside a load: a stored object is loaded, used and let go of, in a Ptr and in a set, which frees it, and the Ptrs
//and the set's member that point to the object being loaded let go of it.
static void TestObjectsHalfLoadedUses(void)
{
	Ptr<CTestThreadNode>		pOther;
	Ptr<CTestThreadHalfLoaded>	pHolder;
	Ptr<CSetObject>				pSet;

	gbTestObjectsHalfUsesOthers = false;
	pOther = ORoot()->Get("Other");
	giTestObjectsHalfOther = pOther->miState;
	pOther = NULL;

	pHolder = ORoot()->Get("Holder");
	pHolder->mpNext = NULL;
	pSet = ORoot()->Get("Holders");
	pSet->RemoveAll();
	*gppTestObjectsHalfOnStack = NULL;
}


bool CTestThreadHalfLoaded::Load(CObjectReader* pcFile)
{
	int		i;

	AtomicStore(&giTestObjectsHalfLoaded, 1);
	for (i = 0; (i < TEST_OBJECTS_THREADS_HALF_LOADED) && (AtomicLoad(&giTestObjectsHalfSeen) == 0); i++)
	{
		ThreadSleep(1);
	}
	if (gbTestObjectsHalfUsesOthers)
	{
		TestObjectsHalfLoadedUses();
	}
	return pcFile->ReadInt32(&miState) && !gbTestObjectsHalfFails;
}


struct STestObjectsThread
{
	CNativeThread			cThread;
	NativeThreadFunction	fRun;			//What the thread does, registered.
	int32*					piStarted;		//How many of the threads have registered,
	int32*					piFinished;		//and how many are done with objects.
	uint32					uiSeed;
	CMutex*					pcMutex;		//The test's own, over the fields the threads share.
	CTestThreadNode*		pcShared;
	CArrayObject*			pcArray;
	int						iErrors;
	bool					bRegistered;
	bool					bUnregistered;
};


//////////////////////////////////////////////////////////////////////////
//
// A thread of a test: it registers (as a worker if the test says), waits until every thread of the test has (so they all run at once however
// quickly the first would have finished), does its work and is done with objects.
//
//////////////////////////////////////////////////////////////////////////
static bool	gbTestObjectsThreadsWorkers = false;	//The threads are workers, each with an object system of its own.


static void TestObjectsThread(void* pvThread)
{
	STestObjectsThread*		psThread;

	psThread = (STestObjectsThread*)pvThread;
	psThread->bRegistered = gbTestObjectsThreadsWorkers ? ObjectsWorkerInit() : ObjectsThreadInit();
	AtomicAdd(psThread->piStarted, 1);
	while (AtomicLoad(psThread->piStarted) < TEST_OBJECTS_THREADS)
	{
		ThreadYield();
	}

	psThread->fRun(psThread);
	psThread->bUnregistered = ObjectsThreadKill();
	AtomicAdd(psThread->piFinished, 1);
}


typedef void (*TestObjectsHomeWork)(void);
static TestObjectsHomeWork	gfTestObjectsThreadsWaiting = NULL;	//What the home thread does over and over while it waits.


//////////////////////////////////////////////////////////////////////////
//
// Runs TEST_OBJECTS_THREADS threads on fRun (the last on fLast, if it isn't NULL) and waits for them.  Returns the
// errors they counted; a thread that couldn't register, or ended still holding a Ptr, is one.
//
// While it waits this thread, the home thread, does gfTestObjectsThreadsWaiting over and over if it is set: with
// ObjectsCollect it frees what the threads let go of, as one with a tick would.  Without it nothing is freed until the
// threads are done, which is what some tests are there to see, and is no way to wait for threads that let go of
// objects by the thousand.
//
//////////////////////////////////////////////////////////////////////////
static int TestObjectsRunThreads(NativeThreadFunction fRun, NativeThreadFunction fLast, CMutex* pcMutex, CTestThreadNode* pcShared, CArrayObject* pcArray)
{
	STestObjectsThread	asThreads[TEST_OBJECTS_THREADS];
	int32				iStarted;
	int32				iFinished;
	int					iErrors;
	size				i;

	iStarted = 0;
	iFinished = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		asThreads[i].fRun = (fLast && (i == TEST_OBJECTS_THREADS - 1)) ? fLast : fRun;
		asThreads[i].piStarted = &iStarted;
		asThreads[i].piFinished = &iFinished;
		asThreads[i].uiSeed = 1000 + (uint32)i * 7919;
		asThreads[i].pcMutex = pcMutex;
		asThreads[i].pcShared = pcShared;
		asThreads[i].pcArray = pcArray;
		asThreads[i].iErrors = 0;
		asThreads[i].bRegistered = false;
		asThreads[i].bUnregistered = false;
		asThreads[i].cThread.Init();
		asThreads[i].cThread.Start(TestObjectsThread, &asThreads[i], TEST_OBJECTS_THREADS_STACK);
	}

	while ((gfTestObjectsThreadsWaiting != NULL) && (AtomicLoad(&iFinished) < TEST_OBJECTS_THREADS))
	{
		gfTestObjectsThreadsWaiting();
		ThreadYield();
	}

	iErrors = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		asThreads[i].cThread.Join();
		asThreads[i].cThread.Kill();
		iErrors += asThreads[i].iErrors;
		if (!asThreads[i].bRegistered || !asThreads[i].bUnregistered)
		{
			iErrors++;
		}
	}
	return iErrors;
}


static void TestObjectsThreadsBegin(void)
{
	ObjectsInit();
	gcObjects.DisableValidation();
	giTestThreadNodesFreed = 0;
	giTestThreadNodesFreedOffHome = 0;
	giTestThreadNeedersFreedLate = 0;
	AssertTrue(ObjectsLocking(true));
}


//The threads are done: the locking goes off, the object system is checked and only uiObjects are left.  Whatever was
//freed, was freed by this thread.
static void TestObjectsThreadsEnd(size uiObjects)
{
	AssertInt(0, giTestThreadNodesFreedOffHome);
	AssertInt(0, giTestThreadNeedersFreedLate);
	AssertSize(0, ObjectsNumThreadErrors());
	AssertSize(0, ObjectsNumThreads());
	AssertTrue(ObjectsLocking(false));
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertLong((int64)uiObjects, gcObjects.NumMemoryIndexes());
	AssertSize(0, gcStackPointers.NumElements());
	ObjectsFlush();
	ObjectsKill();
}


static int32	giTestObjectsThreadsRelease = 0;	//Set for the registered thread to finish.


static void TestObjectsThreadsRegisteredThread(void* pvRegistered)
{
	*((bool*)pvRegistered) = ObjectsThreadInit();
	while (AtomicLoad(&giTestObjectsThreadsRelease) == 0)
	{
		ThreadYield();
	}
	if (*((bool*)pvRegistered))
	{
		ObjectsThreadKill();
	}
}


static void TestObjectsThreadsSwitchThread(void* pvSwitched)
{
	*((bool*)pvSwitched) = ObjectsLocking(true);
}


//A thread that would end holding a Ptr is told so by ObjectsThreadKill, which lets go of it for the thread: the Ptr
//is NULL after.
static void TestObjectsThreadsHoldingThread(void* pvThread)
{
	STestObjectsThread*		psThread;

	psThread = (STestObjectsThread*)pvThread;
	psThread->bRegistered = ObjectsThreadInit();
	{
		Ptr<CTestThreadNode>	pHeld = psThread->pcShared;

		if (ObjectsThreadKill() || pHeld.IsNotNull())
		{
			psThread->iErrors++;
		}
	}
	psThread->bRegistered = psThread->bRegistered && ObjectsThreadInit();
	psThread->bUnregistered = ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The locking is the home thread's to switch, threads register only while it is on, and it can't go off (nor the
// objects be killed) while one is registered.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsRegistration(void)
{
	CNativeThread			cThread;
	STestObjectsThread		sHolding;
	Ptr<CTestThreadNode>	pNode;
	bool					bRegistered;
	bool					bSwitched;
	SLogConfig				sLogConfig;

	ObjectsInit();
	AssertFalse(IsObjectsLocking());
	AssertSize(0, ObjectsNumThreads());

	//No registering while the locking is off, and no switching it on from another thread.
	sLogConfig = gcLogger.SetSilent();
	AtomicStore(&giTestObjectsThreadsRelease, 1);
	bRegistered = true;
	cThread.Init();
	cThread.Start(TestObjectsThreadsRegisteredThread, &bRegistered, TEST_OBJECTS_THREAD_STACK);
	cThread.Join();
	cThread.Kill();
	AssertFalse(bRegistered);

	bSwitched = true;
	cThread.Init();
	cThread.Start(TestObjectsThreadsSwitchThread, &bSwitched, TEST_OBJECTS_THREAD_STACK);
	cThread.Join();
	cThread.Kill();
	AssertFalse(bSwitched);
	AssertFalse(IsObjectsLocking());

	//The home thread isn't one of the registered, and doesn't register.
	AssertTrue(ObjectsLocking(true));
	AssertTrue(IsObjectsLocking());
	AssertFalse(ObjectsThreadInit());
	AssertFalse(ObjectsThreadKill());
	gcLogger.SetConfig(&sLogConfig);

	AtomicStore(&giTestObjectsThreadsRelease, 0);
	bRegistered = false;
	cThread.Init();
	cThread.Start(TestObjectsThreadsRegisteredThread, &bRegistered, TEST_OBJECTS_THREAD_STACK);
	while (ObjectsNumThreads() == 0)
	{
		ThreadYield();
	}
	AssertSize(1, ObjectsNumThreads());
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(ObjectsLocking(false));
	AssertTrue(IsObjectsLocking());
	ObjectsKill();
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(gbObjects);
	AtomicStore(&giTestObjectsThreadsRelease, 1);
	cThread.Join();
	cThread.Kill();
	AssertTrue(bRegistered);
	AssertSize(0, ObjectsNumThreads());

	pNode = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pNode);
	sHolding.pcShared = &pNode;
	sHolding.iErrors = 0;
	sHolding.bRegistered = false;
	sHolding.bUnregistered = false;
	sLogConfig = gcLogger.SetSilent();
	cThread.Init();
	cThread.Start(TestObjectsThreadsHoldingThread, &sHolding, TEST_OBJECTS_THREAD_STACK);
	cThread.Join();
	cThread.Kill();
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(sHolding.bRegistered);
	AssertTrue(sHolding.bUnregistered);
	AssertInt(0, sHolding.iErrors);
	AssertSize(1, pNode.NumStackFroms());
	AssertTrue(pNode->IsLive());
	pNode = NULL;

	//Killing the objects switches the locking off.
	AssertTrue(IsObjectsLocking());
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	AssertFalse(gbObjects);
	AssertFalse(IsObjectsLocking());
}


//Adds a transient object to the root, which the root keeps.
static void TestObjectsThreadsAddTransient(void* pvThread)
{
	Ptr<CTestThreadNode>	pNode;

	pNode = OTMalloc<CTestThreadNode>();
	ORoot()->Add(pNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The root makes its set of transient objects when the first is added,
// with the lock held (a Debug build says if it isn't).  Of several threads
// that each add the first at once, one makes it and none is lost.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsRootTransient(void)
{
	Ptr<CTestThreadNode>	pNode;
	size					i;

	TestObjectsThreadsBegin();
	pNode = OTMalloc<CTestThreadNode>();
	ORoot()->Add(pNode);
	pNode = NULL;
	AssertSize(0, ObjectsNumThreadErrors());
	AssertSize(1, ORoot()->GetAllTransient()->NumElements());
	AssertTrue(ORoot()->RemoveAll());

	for (i = 0; i < TEST_OBJECTS_THREADS_FIRSTS; i++)
	{
		AssertTrue(ORoot()->GetAllTransient().IsNull());
		AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsAddTransient, NULL, NULL, NULL, NULL));
		AssertSize(TEST_OBJECTS_THREADS, ORoot()->GetAllTransient()->NumElements());
		AssertTrue(ORoot()->RemoveAll());
	}
	TestObjectsThreadsEnd(2);
}


static void TestObjectsThreadsCopyPointers(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	Ptr<CTestThreadNode>	pShared = psThread->pcShared;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pCopy = pShared;
		Ptr<CTestThreadNode>	pNext = pCopy->mpNext;

		if (!pCopy->IsLive() || !pNext->IsLive())
		{
			psThread->iErrors++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Threads take and drop Ptrs to the same objects, attached to the root, at once: each object's stack froms are what
// they were when the threads have gone.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsSharedObject(void)
{
	Ptr<CTestThreadNode>	pShared;
	Ptr<CTestThreadNode>	pNext;

	TestObjectsThreadsBegin();
	pShared = OPMalloc<CTestThreadNode>();
	pNext = OPMalloc<CTestThreadNode>();
	pShared->mpNext = pNext;
	ORoot()->Add(pShared);

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsCopyPointers, NULL, NULL, &pShared, NULL));

	AssertSize(1, pShared.NumStackFroms());
	AssertSize(1, pNext.NumStackFroms());
	AssertSize(1, pNext.NumHeapFroms());
	AssertInt(0, giTestThreadNodesFreed);
	pShared = NULL;
	pNext = NULL;
	TestObjectsThreadsEnd(4);
}


//Takes the shared object off the root and puts it back, over and over: each is a write, and between the two the
//object is held by stack pointers alone.
static void TestObjectsThreadsReRoot(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pShared;
	Ptr<CRoot>				pRoot;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	pShared = psThread->pcShared;
	pRoot = ORoot();
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		if (!pRoot->Remove(pShared))
		{
			psThread->iErrors++;
		}
		pRoot->Add(pShared);
	}
}


//Puts one of the array's objects (each thread its own) in the root and takes it out again, over and over: the object
//is held by the array throughout, and how far it is from the root changes each time.
static void TestObjectsThreadsRootOwn(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pOwn;
	Ptr<CRoot>				pRoot;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	pOwn = psThread->pcArray->Get((psThread->uiSeed - 1000) / 7919);
	pRoot = ORoot();
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		pRoot->Add(pOwn);
		if (!pRoot->Remove(pOwn))
		{
			psThread->iErrors++;
		}
	}
}


//Takes and drops a Ptr to each of the array's objects in turn, over and over.
static void TestObjectsThreadsCopyEach(void* pvThread)
{
	STestObjectsThread*		psThread;
	CTestThreadNode*		apcNodes[TEST_OBJECTS_THREADS];
	size					i;
	size					j;

	psThread = (STestObjectsThread*)pvThread;
	for (j = 0; j < TEST_OBJECTS_THREADS; j++)
	{
		apcNodes[j] = (CTestThreadNode*)psThread->pcArray->GetPlain(j);
	}
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS; j++)
		{
			Ptr<CTestThreadNode>	pCopy = apcNodes[j];

			if (!pCopy->IsLive())
			{
				psThread->iErrors++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Readers against writers that never rest: what a reader reads (how far an object is from the root) is what the
// writers write, and ThreadSanitizer says if a reader ever reads while one writes.
//
// First the other threads take and drop Ptrs to an object while one keeps taking it off the root and putting it
// back: every Ptr taken meets the lock held, or the object off the root, or neither.  Then one thread takes and drops
// Ptrs while all the others write, each handing the lock straight to the next: the reader waits for the lock to be
// let go, over and over, and must look again each time before it reads.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsReadersAndWriter(void)
{
	Ptr<CTestThreadNode>	pShared;
	Ptr<CTestThreadNode>	pNext;
	Ptr<CArrayObject>		pArray;
	size					i;

	TestObjectsThreadsBegin();
	pShared = OPMalloc<CTestThreadNode>();
	pNext = OPMalloc<CTestThreadNode>();
	pShared->mpNext = pNext;
	ORoot()->Add(pShared);

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsCopyPointers, TestObjectsThreadsReRoot, NULL, &pShared, NULL));

	ObjectsCollect();
	AssertSize(1, pShared.NumStackFroms());
	AssertSize(1, pShared.NumHeapFroms());
	AssertSize(1, pNext.NumStackFroms());
	AssertInt(0, giTestThreadNodesFreed);
	AssertTrue(pShared->IsLive());
	pShared = NULL;
	pNext = NULL;

	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pArray);
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		pNext = OPMalloc<CTestThreadNode>();
		pArray->Add(pNext);
	}
	pNext = NULL;

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsRootOwn, TestObjectsThreadsCopyEach, NULL, NULL, &pArray));

	ObjectsCollect();
	AssertSize(TEST_OBJECTS_THREADS, pArray->NumElements());
	AssertSize(2, ORoot()->NumObjects());
	AssertInt(0, giTestThreadNodesFreed);
	pArray = NULL;
	TestObjectsThreadsEnd(5 + TEST_OBJECTS_THREADS);
}


static void TestObjectsThreadsBuildGraphs(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pFirst = OPMalloc<CTestThreadNode>();
		Ptr<CTestThreadNode>	pSecond = OPMalloc<CTestThreadNode>();
		Ptr<CTestThreadNode>	pThird = OPMalloc<CTestThreadNode>();

		//A cycle, with a way back across it: nothing holds it but this thread's Ptrs.
		pFirst->mpNext = pSecond;
		pSecond->mpNext = pThird;
		pThird->mpNext = pFirst;
		pThird->mpOther = pSecond;
		pFirst->mwWeak = pThird;
		if (!pFirst->IsLive() || !pSecond->IsLive() || !pThird->IsLive() || (pFirst->mwWeak.Get() != pThird))
		{
			psThread->iErrors++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each thread builds graphs of its own, cycles and all, and lets them go: every object is freed, once.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsOwnGraphs(void)
{
	TestObjectsThreadsBegin();
	ORoot();

	gfTestObjectsThreadsWaiting = ObjectsCollect;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsBuildGraphs, NULL, NULL, NULL, NULL));
	gfTestObjectsThreadsWaiting = NULL;

	//The threads found them dead; this thread, the home thread, freed them as it waited, and frees the last now.
	ObjectsCollect();
	AssertInt((int32)TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_STEPS * 3, giTestThreadNodesFreed);
	ObjectsCollect();
	AssertInt((int32)TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_STEPS * 3, giTestThreadNodesFreed);
	TestObjectsThreadsEnd(2);
}


static void TestObjectsThreadsLeaveMany(void* pvThread)
{
	Ptr<CTestThreadNode>	pNeeded = OPMalloc<CTestThreadNode>();
	Ptr<CTestThreadNode>	pHeld = OPMalloc<CTestThreadNode>();

	//The first this thread lets go of point at the last, which this thread still holds.
	OPMalloc<CTestThreadNeeder>(pNeeded);
	OPMalloc<CTestThreadLetsGo>(pHeld);
	TestObjectsThreadsBuildGraphs(pvThread);
}


//////////////////////////////////////////////////////////////////////////
//
// The home thread does nothing until the threads are done, so that everything they let go of waits for it at once:
// more than one array holds where a size is 16 bits (BASELIB_SIZE16), which lost those past it.  Every object is
// freed, once, those that need others before them, and those whose Free lets go of one still waiting too.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsManyWaiting(void)
{
	TestObjectsThreadsBegin();
	ORoot();

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsLeaveMany, NULL, NULL, NULL, NULL));
	AssertInt(0, giTestThreadNodesFreed);

	ObjectsCollect();
	AssertInt((int32)TEST_OBJECTS_THREADS * (TEST_OBJECTS_THREADS_STEPS * 3 + 2), giTestThreadNodesFreed);
	ObjectsCollect();
	AssertInt((int32)TEST_OBJECTS_THREADS * (TEST_OBJECTS_THREADS_STEPS * 3 + 2), giTestThreadNodesFreed);
	TestObjectsThreadsEnd(2);
}


//One thread points the fields of the array's nodes at new nodes, which frees the old ones unless another thread holds
//them.  The fields are the test's to guard: its mutex is held for each read and write of one.
static void TestObjectsThreadsRepoint(void* pvThread)
{
	STestObjectsThread*		psThread;
	CRandom					cRandom;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	cRandom.Init(psThread->uiSeed);
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pNew = OPMalloc<CTestThreadNode>();
		Ptr<CTestThreadNode>	pSlot = psThread->pcArray->Get((size)cRandom.Next(0, TEST_OBJECTS_THREADS_SLOTS - 1));

		psThread->pcMutex->Lock();
		pSlot->mpNext = pNew;
		psThread->pcMutex->Unlock();
	}
	cRandom.Kill();
}


static void TestObjectsThreadsHoldNeighbours(void* pvThread)
{
	STestObjectsThread*		psThread;
	CRandom					cRandom;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	cRandom.Init(psThread->uiSeed);
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pSlot = psThread->pcArray->Get((size)cRandom.Next(0, TEST_OBJECTS_THREADS_SLOTS - 1));
		Ptr<CTestThreadNode>	pHeld;

		psThread->pcMutex->Lock();
		pHeld = pSlot->mpNext;
		psThread->pcMutex->Unlock();

		//Held: whatever the other thread does with the field now, this node stays.  Letting go of it may well free it.
		ThreadYield();
		if (!pHeld->IsLive() || !pSlot->IsLive())
		{
			psThread->iErrors++;
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Objects are freed by one thread's changes while other threads take Ptrs to them and to their neighbours: a Ptr
// never holds a freed object, and every object that was replaced is freed, once.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFreedWhileHeld(void)
{
	Ptr<CArrayObject>		pArray;
	Ptr<CTestThreadNode>	pSlot;
	CMutex					cMutex;
	size					i;

	TestObjectsThreadsBegin();
	cMutex.Init();
	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pArray);
	for (i = 0; i < TEST_OBJECTS_THREADS_SLOTS; i++)
	{
		pSlot = OPMalloc<CTestThreadNode>();
		pSlot->mpNext = OPMalloc<CTestThreadNode>();
		pArray->Add(pSlot);
	}
	pSlot = NULL;

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsHoldNeighbours, TestObjectsThreadsRepoint, &cMutex, NULL, &pArray));

	//One thread replaced a node at every step: the ones it replaced are freed and the last in each slot is not.
	ObjectsCollect();
	AssertInt(TEST_OBJECTS_THREADS_STEPS, giTestThreadNodesFreed);
	AssertSize(TEST_OBJECTS_THREADS_SLOTS, pArray->NumElements());
	pArray = NULL;
	cMutex.Kill();
	TestObjectsThreadsEnd(3 + 2 * TEST_OBJECTS_THREADS_SLOTS);
}


//One thread keeps replacing what the shared node holds strongly and weakly.
static void TestObjectsThreadsReplaceWeak(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	Ptr<CTestThreadNode>	pShared = psThread->pcShared;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pNew = OPMalloc<CTestThreadNode>();

		pShared->mpNext = pNew;
		pShared->mwWeak = pNew;
	}
}


static void TestObjectsThreadsGetWeak(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	Ptr<CTestThreadNode>	pShared = psThread->pcShared;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pHeld = pShared->mwWeak.Get();

		//NULL (what it pointed at has just been freed) or an object that stays while it is held.
		if (pHeld.IsNotNull())
		{
			ThreadYield();
			if (!pHeld->IsLive())
			{
				psThread->iErrors++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A weak pointer read on one thread, while the last strong pointer to its object goes on another, gives NULL or an
// object that is kept: never one that is freed under the Ptr.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWeak(void)
{
	Ptr<CTestThreadNode>	pShared;

	TestObjectsThreadsBegin();
	pShared = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pShared);

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsGetWeak, TestObjectsThreadsReplaceWeak, NULL, &pShared, NULL));

	ObjectsCollect();
	AssertInt(TEST_OBJECTS_THREADS_STEPS - 1, giTestThreadNodesFreed);
	AssertTrue(pShared->mwWeak.Get() == pShared->mpNext);
	AssertTrue(pShared->mpNext->IsLive());
	pShared = NULL;
	TestObjectsThreadsEnd(4);
}


//One thread adds to and removes from the array (under the test's mutex, which guards what is in the array).
static void TestObjectsThreadsChangeArray(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pNew = OPMalloc<CTestThreadNode>();

		psThread->pcMutex->Lock();
		psThread->pcArray->Add(pNew);
		if (psThread->pcArray->NumElements() > TEST_OBJECTS_THREADS_SLOTS)
		{
			psThread->pcArray->Remove((size)0);
		}
		psThread->pcMutex->Unlock();
	}
}


static void TestObjectsThreadsHoldMembers(void* pvThread)
{
	STestObjectsThread*		psThread;
	CRandom					cRandom;
	size					uiElements;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	cRandom.Init(psThread->uiSeed);
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pHeld;

		psThread->pcMutex->Lock();
		uiElements = psThread->pcArray->NumElements();
		if (uiElements > 0)
		{
			pHeld = psThread->pcArray->Get((size)cRandom.Next(0, (int32)uiElements - 1));
		}
		psThread->pcMutex->Unlock();

		if (pHeld.IsNotNull())
		{
			ThreadYield();
			if (!pHeld->IsLive())
			{
				psThread->iErrors++;
			}
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A collection changed by one thread while others hold its members: a member that is removed stays for as long as a
// thread holds it.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsCollection(void)
{
	Ptr<CArrayObject>	pArray;
	CMutex				cMutex;

	TestObjectsThreadsBegin();
	cMutex.Init();
	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pArray);

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsHoldMembers, TestObjectsThreadsChangeArray, &cMutex, NULL, &pArray));

	AssertSize(TEST_OBJECTS_THREADS_SLOTS, pArray->NumElements());
	ObjectsCollect();
	AssertInt(TEST_OBJECTS_THREADS_STEPS - TEST_OBJECTS_THREADS_SLOTS, giTestThreadNodesFreed);
	pArray = NULL;
	cMutex.Kill();
	TestObjectsThreadsEnd(3 + TEST_OBJECTS_THREADS_SLOTS);
}


static void TestObjectsThreadsLetGo(void* pvThread)
{
	STestObjectsThread*		psThread;

	psThread = (STestObjectsThread*)pvThread;
	Ptr<CTestThreadNode>	pShared = psThread->pcShared;
	{
		Ptr<CTestThreadNode>	pNeeded = OPMalloc<CTestThreadNode>();
		Ptr<CTestThreadNeeder>	pNeeder = OPMalloc<CTestThreadNeeder>(pNeeded);
		Ptr<CTestThreadNode>	pOther = OPMalloc<CTestThreadNode>();

		//Held weakly by an object every thread shares (each thread's assignment replaces the last's, so what the weak
		//pointer gives is another thread's object, or nothing, as often as this one's), and by each other.
		pOther->mpNext = pNeeded;
		pShared->mwWeak = pOther;
	}

	//This thread has let go of them: they are not freed (the home thread will free them), but nothing reaches them.
	if (AtomicLoad(&giTestThreadNodesFreed) != 0)
	{
		psThread->iErrors++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Objects a thread lets go of are freed by the home thread, when it next uses objects or collects: each once, on the
// home thread, an object that needs another before the one it needs.  Until then nothing reaches them: a weak pointer
// to one is NULL at once.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFreedOnHomeThread(void)
{
	Ptr<CTestThreadNode>	pShared;

	TestObjectsThreadsBegin();
	pShared = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pShared);

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsLetGo, NULL, NULL, &pShared, NULL));

	//Nothing has been freed, and this thread hasn't touched an object since.  Its next use of one frees them all.
	AssertInt(0, giTestThreadNodesFreed);
	AssertTrue(pShared->mwWeak.Get().IsNull());
	AssertInt(TEST_OBJECTS_THREADS * 2, giTestThreadNodesFreed);
	AssertInt(0, giTestThreadNeedersFreedLate);
	AssertInt(0, giTestThreadNodesFreedOffHome);
	AssertLSize(0, gcObjects.NumWaitingToBeFreed());

	pShared = NULL;
	TestObjectsThreadsEnd(3);
}


static bool	gbTestThreadCheckerAllowed = true;


//An object whose Free() does what a class with a lock of its own does before it takes the lock.
class CTestThreadChecker : public CObject
{
CONSTRUCTABLE(CTestThreadChecker)
DESTRUCTABLE(CTestThreadChecker)
public:
	void	Init(void) { PreInit(); PostInit(); }
	void	Class(void) override {}
	void	Free(void) override { gbTestThreadCheckerAllowed = ObjectsAssertNoFree(__METHOD__); }
};


//////////////////////////////////////////////////////////////////////////
//
// A class can find out that its own lock is being taken inside a Free() (a Debug build tells it).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAssertNoFree(void)
{
	Ptr<CTestThreadChecker>	pChecker;
	CMemoryFile				cLog;
	SLogConfig				sLogConfig;
	char					szLog[1024];

	ObjectsInit();
	AssertTrue(ObjectsAssertNoFree(__METHOD__));

	gbTestThreadCheckerAllowed = true;
	pChecker = OPMalloc<CTestThreadChecker>();
	StartCapturingLog(&cLog, &sLogConfig);
	pChecker = NULL;
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
#ifdef OBJECTS_THREAD_CHECKS
	AssertFalse(gbTestThreadCheckerAllowed);
	AssertTrue(strstr(szLog, "was reached from inside an object's Free()") != NULL);
#else
	AssertTrue(gbTestThreadCheckerAllowed);
	AssertString("", szLog);
#endif // OBJECTS_THREAD_CHECKS
	AssertTrue(ObjectsAssertNoFree(__METHOD__));

	ObjectsFlush();
	ObjectsKill();
}


//Runs statement, which is uiWaysIn ways into the object system and nothing more, and checks that each took the object
//system's lock once and held it throughout: a way in that has lost its guard takes the lock for each thing it calls,
//or not at all, and reaches the machinery behind it without the lock.
#define AssertWaysIn(uiWaysIn, statement) \
	do \
	{ \
		size	uiLocksTaken = ObjectsNumWaysIn(); \
		statement; \
		AssertSize(uiLocksTaken + (uiWaysIn), ObjectsNumWaysIn()); \
		AssertSize(0, ObjectsNumThreadErrors()); \
	} \
	while (false)


#define AssertWayIn(statement)	AssertWaysIn(1, statement)


//The same, for a way in that returns a pointer.  The pointer returned is assigned to pointer after the lock is
//counted, as assigning it, and letting go of what was returned, are ways in of their own.
#define AssertWayInReturning(pointer, expression) \
	do \
	{ \
		size	uiLocksTaken = ObjectsNumWaysIn(); \
		{ \
			auto&&	pReturned = (expression); \
			AssertSize(uiLocksTaken + 1, ObjectsNumWaysIn()); \
			pointer = pReturned; \
		} \
		AssertSize(0, ObjectsNumThreadErrors()); \
	} \
	while (false)


//////////////////////////////////////////////////////////////////////////
//
// The pointers' ways in.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsThreadsEveryPointerWayIn(void)
{
	Ptr<CTestThreadNode>	pNode;
	Ptr<CTestThreadNode>	pOther;
	Ptr<CTestThreadNode>	pHeld;
	Ptr<CTestThreadCounter>	pCounter;
	CTestThreadCounter*		pcCounter;
	CTestThreadNode*		pcNode;
	CTestThreadNode*		pcOther;
	CEmbeddedObject*		pcReturned;
	CPointer*				ppFirst;
	CPointer*				ppSecond;
	CPointer*				ppThird;
	CChars					sz;
	size					uiCount;
	size					uiBefore;
	size					uiReads;
	int32					iFreed;
	int						iDist;
	bool					bDirty;

	pNode = OPMalloc<CTestThreadNode>();
	pOther = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pNode);
	ORoot()->Add(pOther);
	pcNode = &pNode;
	pcOther = &pOther;

	//Made with new so that each constructor, and the destructor, is a statement of its own.  The objects are held by
	//the root, so each of a stack pointer's ways in is taken as a reader, without the lock (level 2).
	uiReads = ObjectsNumReads();
	AssertWayIn(ppFirst = new CPointer(pcNode));
	AssertSize(uiReads + 1, ObjectsNumReads());
	AssertWayIn(ppSecond = new CPointer(*ppFirst));
	AssertWayIn(ppThird = new CPointer((const CPointer&)*ppFirst));
	AssertWayIn(*ppSecond = pcOther);
	AssertWayIn(*ppSecond = *ppFirst);
	AssertWayIn(*ppSecond = (const CPointer&)*ppThird);
	AssertWayIn(pcReturned = ppSecond->Return());
	AssertPointer(pcNode, pcReturned);
	AssertWayIn(ppSecond->AssignObject(pcOther));
	AssertWayIn(ppSecond->PointToNull());
	ppSecond->AssignObject(pcOther);
	AssertWayIn(uiCount = ppThird->NumStackFroms());
	AssertSize(3, uiCount);
	AssertWayIn(uiCount = ppThird->NumHeapFroms());
	AssertSize(1, uiCount);
	AssertWayIn(uiCount = ppThird->NumEmbedded());
	AssertSize(1, uiCount);
	AssertWayIn(uiCount = ppThird->NumPointerTos());
	AssertSize(0, uiCount);
	AssertWayIn(iDist = ppThird->GetDistToRoot());
	AssertInt(2, iDist);
	AssertWayIn(bDirty = ppThird->IsDirty());
	AssertBool(pcNode->IsDirty(), bDirty);
	AssertWayIn(delete ppSecond);
	AssertWayIn(delete ppThird);
	uiReads = ObjectsNumReads();
	AssertWayIn(delete ppFirst);
	AssertSize(uiReads + 1, ObjectsNumReads());

	//The same ways in with an object the root doesn't hold, which a stack pointer taken or let go of can free: each
	//is taken with the lock, and so is a pointer between it and one the root does hold.
	pHeld = OPMalloc<CTestThreadNode>();
	uiReads = ObjectsNumReads();
	iFreed = giTestThreadNodesFreed;
	AssertWayIn(ppFirst = new CPointer(&pHeld));
	AssertWayIn(ppSecond = new CPointer(*ppFirst));
	AssertWayIn(*ppSecond = pcNode);
	AssertWayIn(*ppSecond = *ppFirst);
	AssertWayIn(ppSecond->PointToNull());
	AssertWayIn(ppSecond->AssignObject(&pHeld));
	AssertWayIn(delete ppSecond);
	AssertWayIn(delete ppFirst);
	AssertSize(uiReads, ObjectsNumReads());
	AssertInt(iFreed, giTestThreadNodesFreed);
	AssertWayIn(pHeld = NULL);
	AssertInt(iFreed + 1, giTestThreadNodesFreed);

	//A field, and a weak one.
	AssertWayIn(pNode->mpNext = pOther);
	AssertWayIn(pNode->mwWeak = pOther);
	AssertWayIn(pNode->mwWeak = pcNode);
	AssertWayIn(pOther->mwWeak = pNode->mwWeak);
	AssertWayInReturning(pHeld, pNode->mwWeak.Get());
	AssertTrue(pHeld == pNode);
	pHeld = NULL;

	//An object's own: its Init (the end of it), and being cleaned (a writer's), dirtied (no way in at all: step 37),
	//marked stored and killed.
	pHeld = OPMallocNoI<CTestThreadNode>();
	AssertWayIn(pHeld->Init());
	AssertWayIn(pHeld->SetDirty(false));
	AssertWaysIn(0, pHeld->SetDirty(true));
	AssertTrue(pHeld->IsDirty());
	AssertWayIn(pHeld->SetStored(true));
	AssertWayIn(pHeld->SetStored(false));
	AssertWayIn(pHeld->Kill());
	AssertTrue(pHeld.IsNull());

	//A primitive assigned a new value: marking its object dirty is no way in, the first time or after it, and no read.
	pCounter = OPMalloc<CTestThreadCounter>();
	ORoot()->Add(pCounter);
	pcCounter = &pCounter;
	pcCounter->SetDirty(false);
	uiReads = ObjectsNumReads();
	AssertWaysIn(0, pcCounter->miCount = 1);
	AssertSize(uiReads, ObjectsNumReads());
	AssertTrue(pcCounter->IsDirty());
	AssertWaysIn(0, pcCounter->miCount = 2);
	AssertSize(uiReads, ObjectsNumReads());
	AssertWaysIn(0, pcCounter->miCount = 2);
	AssertInt(2, pcCounter->miCount);
	ORoot()->Remove(pCounter);
	pCounter = NULL;

	//A pointer whose object is killed through it, and a pointer's objects swapped for another's.
	pHeld = OPMalloc<CTestThreadNode>();
	//noinspection KillPaths: another object is made for each Kill.
	AssertWayIn(pHeld.Kill());
	pHeld = OPMalloc<CTestThreadNode>();
	pNode->mpOther = pHeld;
	AssertWayIn(uiCount = pHeld.MorphInto(pcOther));
	AssertSize(2, uiCount);
	AssertTrue(pNode->mpOther == pOther);
	pHeld = NULL;

	//An object on the stack: its class is completed in the shared classes, and its destructor unhooks it.
	uiBefore = ObjectsNumWaysIn();
	{
		CTestThreadNode		cOnStack;

		AssertWaysIn(2, cOnStack.Init());  //Its PreInit and its PostInit.
		AssertWayIn(cOnStack.mpNext = pNode);
	}
	AssertSize(uiBefore + 5, ObjectsNumWaysIn());  //And its destructor, which kills it and then unhooks it.

	//What points at an object, and what it points at, written out.
	sz.Init();
	AssertWayIn(pcNode->PrintFroms(&sz));
	AssertWayIn(pcNode->PrintPointerTos(&sz));
	AssertWayIn(pcNode->PrintHeapFroms(&sz));
	AssertTrue(sz.Contains("Total Heap Froms [1], Stack Froms [1]"));
	sz.Kill();

	pNode = NULL;
	pOther = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The collections' ways in, and the root's.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsThreadsEveryCollectionWayIn(void)
{
	Ptr<CTestThreadNode>	apNodes[4];
	Ptr<CTestThreadNode>	pHeld;
	Ptr<CTestThreadNode>	pOther;
	Ptr<CArrayObject>		pArray;
	Ptr<CArrayObject>		pOtherArray;
	Ptr<CSetObject>			pSet;
	Ptr<CIndexObject>		pIndex;
	Ptr<CMapObject>			pMap;
	Ptr<CArrayWeakObject>	pWeakArray;
	Ptr<CString>			pTransient;
	Ptr<CString>			pOtherTransient;
	Ptr<CRoot>				pRoot;
	Ptr<CSetObject>			pAll;
	CPointer				pFound;
	SSetIterator			sIter;
	size					uiCount;
	bool					bHollow;
	size					i;

	pRoot = ORoot();
	for (i = 0; i < 4; i++)
	{
		apNodes[i] = OPMalloc<CTestThreadNode>();
	}
	pArray = OPMalloc<CArrayObject>();
	pOtherArray = OPMalloc<CArrayObject>();
	pSet = OPMalloc<CSetObject>();
	pIndex = OPMalloc<CIndexObject>();
	pMap = OPMalloc<CMapObject>();
	pWeakArray = OPMalloc<CArrayWeakObject>();

	AssertWayIn(pRoot->Add(pArray));
	pRoot->Add(pOtherArray);
	pRoot->Add(pSet);
	pRoot->Add(pIndex);
	pRoot->Add(pMap);
	pRoot->Add(pWeakArray);

	//Arrays.
	AssertWayIn(pArray->Add(apNodes[0]));
	AssertWayIn(pArray->CArrayCommonObject::Add((CEmbeddedObject*)&apNodes[1]));
	AssertWayIn(pArray->Insert(0, apNodes[2]));
	AssertWayIn(pArray->Set(1, apNodes[3]));
	AssertWayIn(pOtherArray->CArrayCommonObject::AddAll(&pArray));
	AssertSize(3, pOtherArray->NumElements());
	AssertWayIn(pArray->Remove((size)0));
	AssertWayIn(pArray->Remove(apNodes[1]));
	AssertWayIn(pArray->CArrayCommonObject::Remove((CEmbeddedObject*)&apNodes[3]));
	AssertSize(0, pArray->NumElements());
	AssertWayIn(pArray->CArrayCommonObject::RemoveAll(&pOtherArray));
	AssertWayIn(pOtherArray->RemoveEnd(1));
	AssertSize(1, pOtherArray->NumElements());
	AssertWayIn(pOtherArray->TouchAll());
	AssertWayIn(pOtherArray->RemoveAll());
	pHeld = OPMalloc<CTestThreadNode>();
	pOther = OPMalloc<CTestThreadNode>();
	pOtherArray->Add(pHeld);
	pOtherArray->Add(pOther);
	pHeld = NULL;
	pOther = NULL;
	AssertWayIn(pOtherArray->KillAll());

	//A set.
	pSet->Add(apNodes[0]);
	pSet->Add(apNodes[1]);
	AssertWayIn(pSet->TouchAll());
	pSet->StartIteration(&sIter);
	AssertWayIn(pSet->RemoveDuringIteration(&sIter));
	AssertSize(1, pSet->NumElements());

	//An index and a map.
	AssertWayIn(pIndex->Put("First", apNodes[0]));
	AssertWayIn(pIndex->Put((uint8*)"Second", 6, apNodes[1]));
	AssertWayIn(pIndex->TouchAll());
	AssertWayIn(pIndex->Remove("First"));
	AssertWayIn(pIndex->Remove((uint8*)"Second", 6));
	pHeld = OPMalloc<CTestThreadNode>();
	pOther = OPMalloc<CTestThreadNode>();
	pIndex->Put("Killed", pHeld);
	pIndex->Put("Too", pOther);
	pHeld = NULL;
	pOther = NULL;
	AssertWayIn(pIndex->KillAll());
	AssertWayIn(pMap->Put(apNodes[0], apNodes[1]));
	AssertWayIn(pMap->TouchAll());
	AssertWayIn(pMap->Remove(apNodes[0]));
	pHeld = OPMalloc<CTestThreadNode>();
	pOther = OPMalloc<CTestThreadNode>();
	pMap->Put(pHeld, pOther);
	pHeld = NULL;
	pOther = NULL;
	AssertWayIn(pMap->KillAll());

	//An array of weak pointers.
	AssertWayIn(pWeakArray->Add(&apNodes[0]));
	AssertWayIn(pWeakArray->Add(apNodes[1]));
	AssertWayInReturning(pHeld, pWeakArray->Get(0));
	AssertTrue(pHeld == apNodes[0]);
	pHeld = NULL;
	AssertWayIn(pWeakArray->RemoveAt(0));
	AssertWayIn(pWeakArray->Remove(&apNodes[0]));
	AssertWayIn(pWeakArray->Compact());
	pWeakArray->Add(apNodes[2]);
	AssertWayIn(pWeakArray->RemoveAll());

	//The root.
	AssertWayIn(uiCount = pRoot->NumObjects());
	AssertSize(6, uiCount);
	AssertWayInReturning(pFound, pRoot->UnsafeGet(0));
	AssertTrue(pFound.IsNotNull());
	AssertWayInReturning(pFound, pRoot->Get("Nothing by this name"));
	AssertTrue(pFound.IsNull());
	AssertWayInReturning(pAll, pRoot->GetAll());
	AssertSize(6, pAll->NumElements());
	pAll = NULL;
	AssertWayIn(bHollow = pRoot->IsSetHollow());
	AssertFalse(bHollow);
	AssertWayIn(pRoot->TouchAll());
	AssertWayIn(pRoot->Remove(pOtherArray));
	AssertWayIn(pRoot->Remove((CBaseObject*)&pWeakArray));

	//The first transient object added makes the set they are in: looked for, made and added to under the one lock.
	pTransient = OLMalloc<CString>(LT_Transient, "One");
	pOtherTransient = OLMalloc<CString>(LT_Transient, "Two");
	AssertWayIn(pRoot->Add(pTransient));
	AssertWayIn(pRoot->Add(pOtherTransient));
	AssertWayIn(pRoot->Remove(pTransient));
	AssertWayIn(pRoot->Remove((CBaseObject*)&pOtherTransient));

	for (i = 0; i < 4; i++)
	{
		apNodes[i] = NULL;
	}
	pArray = NULL;
	pOtherArray = NULL;
	pSet = NULL;
	pIndex = NULL;
	pMap = NULL;
	pTransient = NULL;
	pOtherTransient = NULL;
	pWeakArray = NULL;
	AssertWayIn(pRoot->RemoveAll());
	pRoot = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// CObjects' ways in (those that need objects in a database among them).
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsThreadsEveryObjectsWayIn(void)
{
	Ptr<CString>			pStored;
	Ptr<CString>			pOther;
	Ptr<CString>			pNamed;
	Ptr<CRoot>				pRoot;
	Ptr<CFreeObjects>		pFreeObjects;
	CPointer				pFound;
	CBaseObject*			pcObject;
	CArrayOIndex			aoi;
	CArrayBaseObjectPtr		apcNone;
	SIndexesIterator		sIter;
	CChars					sz;
	OIndex					oi;
	OIndex					oiStored;
	OIndex					oiOther;
	size					uiCount;
	lsize					uiWaiting;
	int64					iCount;
	bool					bResult;

	AssertWayInReturning(pRoot, gcObjects.Root());
	AssertWayInReturning(pStored, gcObjects.Malloc<CString>(LT_Persistent, "Stored"));
	pStored->Init("kept");
	pOther = OPNMalloc<CString>("Other", "too");
	pRoot->Add(pStored);
	pRoot->Add(pOther);
	oiStored = pStored.GetIndex();
	oiOther = pOther.GetIndex();

	//A flush is a way in to gather the dirty objects, then one to hold, one to save and one to let go of each, and
	//one to flush the database: more than one, however many there are.
	uiCount = ObjectsNumWaysIn();
	bResult = gcObjects.Flush();
	AssertTrue(bResult);
	AssertTrue(ObjectsNumWaysIn() >= uiCount + 2);
	AssertSize(0, ObjectsNumThreadErrors());
	AssertWayIn(bResult = gcObjects.ValidateNoDirty());
	AssertTrue(bResult);
	AssertWayIn(bResult = pStored->Flush());
	AssertTrue(bResult);
	AssertWayIn(bResult = gcObjects.ForceSave(&pStored));
	AssertTrue(bResult);
	aoi.Init();
	AssertWayIn(bResult = gcObjects.LoadForward(&pStored, &aoi, 10));
	AssertTrue(bResult);
	aoi.Kill();

	//Found by index and by name, and counted.
	AssertWayInReturning(pFound, gcObjects.Get(oiStored));
	AssertTrue(pFound == pStored);
	AssertWayInReturning(pFound, gcObjects.Get("Stored"));
	AssertTrue(pFound == pStored);
	AssertWayInReturning(pFound, gcObjects.GetPossiblyHollow(oiOther));
	AssertTrue(pFound == pOther);
	AssertWayInReturning(pFound, gcObjects.GetPossiblyHollow("Other"));
	AssertTrue(pFound == pOther);
	AssertWayInReturning(pFound, gcObjects.TestGetFromMemory(oiStored));
	AssertWayInReturning(pFound, gcObjects.TestGetFromMemory("Stored"));
	pFound = NULL;
	AssertWayIn(bResult = gcObjects.Contains(oiStored));
	AssertTrue(bResult);
	AssertWayIn(bResult = gcObjects.Contains("Stored"));
	AssertTrue(bResult);
	AssertWayIn(uiCount = gcObjects.NumMemoryIndexes());
	AssertSize(4, uiCount);
	AssertWayIn(uiCount = gcObjects.NumMemoryNames());
	AssertSize(3, uiCount);
	AssertWayIn(iCount = gcObjects.NumDatabaseIndexes());
	AssertLong(4, iCount);
	AssertWayIn(iCount = gcObjects.NumDatabaseNames());
	AssertLong(3, iCount);
	AssertWayIn(oi = gcObjects.StartMemoryIteration(&sIter));
	AssertTrue(oi != INVALID_O_INDEX);
	AssertWayIn(oi = gcObjects.IterateMemory(&sIter));
	AssertWayIn(uiWaiting = gcObjects.NumWaitingToBeFreed());
	AssertLSize(0, uiWaiting);
	AssertWayIn(gcObjects.Collect());
	AssertWayIn(uiCount = gcObjects.NumForwarders());
	AssertSize(0, uiCount);
	AssertWayIn(gcObjects.FreeForwarders());

	//Written out and checked.
	sz.Init();
	AssertWayIn(gcObjects.PrintMemoryNames(&sz));
	AssertWayIn(gcObjects.PrintMemoryUseIteration(&sz));
	AssertWayIn(gcObjects.PrintMemoryPages(&sz));
	AssertWayIn(gcObjects.PrintStackPointers(&sz));
	AssertWayIn(gcObjects.PrintGraph(&sz));
	AssertTrue(sz.Length() > 0);
	sz.Kill();
	gcObjects.EnableValidation();
	AssertWayIn(gcObjects.ValidateObjectsConsistency());
	gcObjects.DisableValidation();

	//Objects kept without a holder.
	AssertWayInReturning(pFreeObjects, gcObjects.FreeObjects());
	pFreeObjects = NULL;
	AssertWayIn(pcObject = gcObjects.AddFreeObject(pOther));
	AssertWayIn(uiCount = gcObjects.NumFreeObjects());
	AssertSize(1, uiCount);
	AssertWayIn(bResult = gcObjects.RemoveFreeObject(pcObject));
	AssertTrue(bResult);

	//A batch of none removed, an object made by class name, and one made in place of another by name.
	apcNone.Init();
	AssertWayIn(bResult = gcObjects.Remove(&apcNone, &apcNone));
	AssertTrue(bResult);
	apcNone.Kill();
	AssertWayIn(pcObject = gcObjects.AllocateUninitialisedByClassNameAndAddIntoMemory("CString", ""));
	pFound = pcObject;
	((CString*)pcObject)->Init("made by name");
	pFound = NULL;
	AssertWayIn(pcObject = gcObjects.AllocateReplacingNamed("CString", "Other"));
	pFound = pcObject;
	((CString*)pcObject)->Init("in its place");
	pOther = pFound;
	pFound = NULL;

	//Put out of memory and loaded again (once the root's objects are counted they are in memory, hollow until they are
	//used), and deleted from the database.
	pStored = NULL;
	pOther = NULL;
	pRoot = NULL;
	AssertWayIn(bResult = gcObjects.UnloadAll());
	AssertTrue(bResult);
	pRoot = gcObjects.Root();
	AssertSize(3, pRoot->NumObjects());  //The two and the free objects.
	pFound = gcObjects.GetPossiblyHollow(oiStored);
	AssertTrue(pFound.IsHollow());
	AssertWayIn(pcObject = gcObjects.Dehollow(oiStored));
	AssertNotNull(pcObject);
	AssertFalse(pFound.IsHollow());
	pFound = NULL;
	pRoot = NULL;
	gcObjects.UnloadAll();
	pRoot = gcObjects.Root();
	AssertSize(3, pRoot->NumObjects());  //The two and the free objects.
	pFound = gcObjects.GetPossiblyHollow(oiStored);
	AssertTrue(pFound.IsHollow());
	AssertWayIn(pcObject = gcObjects.Dehollow("Stored"));
	AssertNotNull(pcObject);
	AssertFalse(pFound.IsHollow());
	pFound = NULL;
	pRoot = NULL;
	gcObjects.UnloadAll();
	pRoot = gcObjects.Root();
	AssertSize(3, pRoot->NumObjects());  //The two and the free objects.
	pFound = gcObjects.GetPossiblyHollow(oiStored);
	AssertTrue(pFound.IsHollow());
	AssertWayIn(pcObject = gcObjects.Dehollow((CHollowObject*)pFound.Object()));
	AssertNotNull(pcObject);
	AssertFalse(pFound.IsHollow());
	pStored = pFound;
	pFound = NULL;
	AssertString("kept", pStored->Text());

	//Written to a file of its own, let go of, and read back (NamedObjectFile.h).
	pNamed = OPNMalloc<CString>("Named", "filed");
	AssertWayIn(bResult = WriteNamedObjectFile(&pNamed, TEST_OBJECTS_THREADS_DIRECTORY _FS_ "Named"));
	AssertTrue(bResult);
	pNamed = NULL;
	AssertWayInReturning(pNamed, (CString*)ReadNamedObjectFile(TEST_OBJECTS_THREADS_DIRECTORY _FS_ "Named", "Named"));
	AssertTrue(pNamed.IsNotNull());
	AssertString("filed", pNamed->Text());
	pNamed = NULL;

	AssertWayIn(gcObjects.Discard());
	pOther = gcObjects.Get<CString>("Other");
	AssertWayIn(bResult = pOther->Destroy());
	AssertTrue(bResult);
	AssertTrue(pOther.IsNull());
	aoi.Init();
	aoi.Add(oiStored);
	AssertWayIn(bResult = gcObjects.Destroy(&aoi));
	AssertTrue(bResult);
	AssertTrue(pStored.IsNull());
	aoi.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every way into the object system takes its lock: each method that writes or reads what the object system keeps is
// called here with the locking on, and is seen to take the lock, and none of the machinery behind them is reached without
// it.  (One thread is enough to tell: a way in without its guard reaches the machinery with the lock not held.)  A method
// that is only another's with its arguments changed is not here.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsEveryWayIn(void)
{
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	CFileUtil		cFileUtil;

	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	pcSequence = CSequenceFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	AssertTrue(ObjectsLocking(true));
	AssertSize(0, ObjectsNumThreadErrors());
	AssertWayIn(gcObjects.ValidateEmpty());

	TestObjectsThreadsEveryPointerWayIn();
	TestObjectsThreadsEveryCollectionWayIn();
	TestObjectsThreadsEveryObjectsWayIn();

	AssertSize(0, ObjectsNumThreadErrors());
	AssertTrue(ObjectsLocking(false));
	gcObjects.EnableValidation();
	ObjectsFlush();
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
}


static int32	giTestObjectsThreadsHolding = 0;	//The holding thread has its Ptr.


//Takes a Ptr to the stored object that the home thread holds too, and keeps it until it is released.
static void TestObjectsThreadsHoldStored(void* pvStored)
{
	if (ObjectsThreadInit())
	{
		{
			Ptr<CString>	pHeld = (CString*)pvStored;

			AtomicStore(&giTestObjectsThreadsHolding, 1);
			while (AtomicLoad(&giTestObjectsThreadsRelease) == 0)
			{
				ThreadYield();
			}
		}
		ObjectsThreadKill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Threads share stored objects, as any (two threads hold this one), but objects aren't evicted while another thread
// holds a pointer: eviction puts hollows in place of everything in memory, and is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsStoredObjects(void)
{
	CNativeThread	cThread;
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	Ptr<CString>	pStored;
	CFileUtil		cFileUtil;
	CMemoryFile		cLog;
	SLogConfig		sLogConfig;
	char			szLog[2048];

	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	pcSequence = CSequenceFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);

	pStored = OPNMalloc<CString>("Stored", "kept");
	ORoot()->Add(pStored);
	AssertTrue(ObjectsFlush());
	AssertTrue(ObjectsLocking(true));

	AtomicStore(&giTestObjectsThreadsHolding, 0);
	AtomicStore(&giTestObjectsThreadsRelease, 0);
	StartCapturingLog(&cLog, &sLogConfig);
	cThread.Init();
	cThread.Start(TestObjectsThreadsHoldStored, &pStored, TEST_OBJECTS_THREAD_STACK);
	while (AtomicLoad(&giTestObjectsThreadsHolding) == 0)
	{
		ThreadYield();
	}
	AssertFalse(gcObjects.UnloadAll());
	AtomicStore(&giTestObjectsThreadsRelease, 1);
	cThread.Join();
	cThread.Kill();
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertTrue(strstr(szLog, "Cannot put hollows in place of objects while other threads hold [1] stack pointers") != NULL);

	//With the other thread gone its objects can be evicted, and are there to be loaded again.
	AssertString("kept", pStored->Text());
	pStored = NULL;
	AssertTrue(gcObjects.UnloadAll());
	AssertLong(0, gcObjects.NumMemoryIndexes());
	pStored = gcObjects.Get<CString>("Stored");
	AssertTrue(pStored.IsNotNull());
	AssertString("kept", pStored->Text());
	pStored = NULL;

	AssertTrue(ObjectsLocking(false));
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
}


//What the home thread and one other do in turn: the home thread asks for a step and waits for it to be done.
struct STestObjectsSteps
{
	CNativeThread		cThread;
	int32				iAsked;
	int32				iDone;
	CTestThreadNode*	apcNodes[4];
	CPointer*			ppOnHeap;
	bool				bRegistered;
	bool				bUnregistered;
	bool				bNullOnceKilled;
	bool				bHollow;
	bool				bLoaded;
};


static void TestObjectsStepWait(STestObjectsSteps* psSteps, int32 iStep)
{
	while (AtomicLoad(&psSteps->iAsked) < iStep)
	{
		ThreadYield();
	}
}


static void TestObjectsStep(STestObjectsSteps* psSteps, int32 iStep)
{
	AtomicStore(&psSteps->iAsked, iStep);
	while (AtomicLoad(&psSteps->iDone) < iStep)
	{
		ThreadYield();
	}
}


//The stack froms an object is said to have, asked as the object system asks.
static size TestObjectsNumStackFroms(CTestThreadNode* pcNode)
{
	size	uiNumStackFroms;

	ObjectsLock();
	uiNumStackFroms = pcNode->NumStackFroms();
	ObjectsUnlock();
	return uiNumStackFroms;
}


static void TestObjectsThreadsKeeper(void* pvSteps)
{
	STestObjectsSteps*	psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsThreadInit();
	{
		Ptr<CTestThreadNode>	pHeld;

		TestObjectsStepWait(psSteps, 1);
		pHeld = psSteps->apcNodes[0];
		AtomicStore(&psSteps->iDone, 1);

		TestObjectsStepWait(psSteps, 2);
		pHeld = NULL;
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
		pHeld = psSteps->apcNodes[1];
		AtomicStore(&psSteps->iDone, 3);

		TestObjectsStepWait(psSteps, 4);
		psSteps->bNullOnceKilled = pHeld.IsNull();
		psSteps->ppOnHeap = new CPointer(psSteps->apcNodes[2]);
		AtomicStore(&psSteps->iDone, 4);

		//From the third to the fourth as a writer, which keeps a from of each until the old one goes.
		TestObjectsStepWait(psSteps, 5);
		pHeld = psSteps->apcNodes[2];
		ObjectsLock();
		pHeld = psSteps->apcNodes[3];
		ObjectsUnlock();
		AtomicStore(&psSteps->iDone, 5);

		TestObjectsStepWait(psSteps, 6);
	}
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 6);
}


//////////////////////////////////////////////////////////////////////////
//
// A registered thread keeps its own stack froms of objects attached to the root (level 2), and the object system
// asks it for them.  An object taken off the root while such a thread holds it stays, with a stack from to its
// name, until the thread lets go; one killed while it is held leaves the thread's pointer NULL; a pointer one thread
// took and another lets go of is found; a pointer moved from one to another with the lock held keeps the right one;
// and they are written out with the rest.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsKeptStackFroms(void)
{
	STestObjectsSteps		sSteps;
	Ptr<CTestThreadNode>	pNode;
	CChars					sz;
	size					i;

	TestObjectsThreadsBegin();
	for (i = 0; i < 4; i++)
	{
		pNode = OPMalloc<CTestThreadNode>();
		ORoot()->Add(pNode);
		sSteps.apcNodes[i] = &pNode;
	}
	pNode = NULL;
	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.ppOnHeap = NULL;
	sSteps.bNullOnceKilled = false;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsKeeper, &sSteps, TEST_OBJECTS_THREAD_STACK);

	//The thread takes a pointer to the first, which is the first's only stack from, and is kept by the thread.
	TestObjectsStep(&sSteps, 1);
	AssertSize(1, TestObjectsNumStackFroms(sSteps.apcNodes[0]));
	AssertSize(0, gcStackPointers.NumElements());
	sz.Init();
	gcObjects.PrintStackPointers(&sz, false);
	AssertTrue(sz.Contains("] kept by thread "));
	sz.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	gcObjects.DisableValidation();

	//Off the root it is held by that alone,
	pNode = sSteps.apcNodes[0];
	ORoot()->Remove(pNode);
	pNode = NULL;
	ObjectsCollect();
	AssertInt(0, giTestThreadNodesFreed);
	AssertTrue(sSteps.apcNodes[0]->IsLive());
	AssertSize(1, TestObjectsNumStackFroms(sSteps.apcNodes[0]));

	//until the thread lets go: the thread finds it dead and this one frees it.
	TestObjectsStep(&sSteps, 2);
	ObjectsCollect();
	AssertInt(1, giTestThreadNodesFreed);

	//The second is killed while the thread holds it: the thread's pointer is NULL.
	TestObjectsStep(&sSteps, 3);
	AssertSize(1, TestObjectsNumStackFroms(sSteps.apcNodes[1]));
	sSteps.apcNodes[1]->Kill();
	AssertInt(2, giTestThreadNodesFreed);
	TestObjectsStep(&sSteps, 4);
	AssertTrue(sSteps.bNullOnceKilled);

	//The thread has made a pointer to the third that this thread lets go of.
	AssertSize(1, TestObjectsNumStackFroms(sSteps.apcNodes[2]));
	delete sSteps.ppOnHeap;
	AssertSize(0, TestObjectsNumStackFroms(sSteps.apcNodes[2]));
	AssertTrue(sSteps.apcNodes[2]->IsLive());

	//It points a pointer from the third to the fourth with the lock held: the third's from is the one that goes.  And it
	//lets go of the fourth as its own function ends.
	TestObjectsStep(&sSteps, 5);
	AssertSize(0, TestObjectsNumStackFroms(sSteps.apcNodes[2]));
	AssertSize(1, TestObjectsNumStackFroms(sSteps.apcNodes[3]));
	TestObjectsStep(&sSteps, 6);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bRegistered);
	AssertTrue(sSteps.bUnregistered);
	AssertSize(0, TestObjectsNumStackFroms(sSteps.apcNodes[3]));

	ORoot()->RemoveAll();
	AssertInt(4, giTestThreadNodesFreed);
	TestObjectsThreadsEnd(2);
}


static void TestObjectsThreadsLoader(void* pvSteps)
{
	STestObjectsSteps*	psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsThreadInit();
	{
		Ptr<CRoot>		pRoot;
		Ptr<CString>	pStored;

		pRoot = ORoot();
		pStored = pRoot->Get("Stored");
		psSteps->bHollow = pStored.IsHollow();
		psSteps->bLoaded = (strcmp(pStored->Text(), "kept") == 0) && !pStored.IsHollow();
	}
	psSteps->bUnregistered = ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A hollow that is loaded through a pointer a registered thread keeps the from of: the pointer points at what was
// loaded, and is a from of it.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsKeptStackFromOfHollow(void)
{
	STestObjectsSteps	sSteps;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	Ptr<CString>		pStored;
	CFileUtil			cFileUtil;

	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	pcSequence = CSequenceFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);

	pStored = OPNMalloc<CString>("Stored", "kept");
	ORoot()->Add(pStored);
	pStored = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());
	AssertLong(0, gcObjects.NumMemoryIndexes());
	AssertTrue(ObjectsLocking(true));

	sSteps.bHollow = false;
	sSteps.bLoaded = false;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsLoader, &sSteps, TEST_OBJECTS_THREAD_STACK);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bRegistered);
	AssertTrue(sSteps.bUnregistered);
	AssertTrue(sSteps.bHollow);
	AssertTrue(sSteps.bLoaded);
	AssertSize(0, ObjectsNumThreadErrors());

	pStored = gcObjects.Get<CString>("Stored");
	AssertString("kept", pStored->Text());
	AssertSize(1, pStored.NumStackFroms());
	pStored = NULL;

	AssertTrue(ObjectsLocking(false));
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
}


//Registers, comes into the object system once when asked (step 2), and unregisters (step 3).
static void TestObjectsThreadsComesIn(void* pvSteps)
{
	STestObjectsSteps*	psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsThreadInit();
	AtomicStore(&psSteps->iDone, 1);

	TestObjectsStepWait(psSteps, 2);
	psSteps->bLoaded = gcObjects.NumMemoryIndexes() > 0;
	AtomicStore(&psSteps->iDone, 2);

	TestObjectsStepWait(psSteps, 3);
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 3);
}


static void TestObjectsThreadsComesInStart(STestObjectsSteps* psSteps)
{
	psSteps->iAsked = 0;
	psSteps->iDone = 0;
	psSteps->bRegistered = false;
	psSteps->bUnregistered = false;
	psSteps->bLoaded = false;
	psSteps->cThread.Init();
	psSteps->cThread.Start(TestObjectsThreadsComesIn, psSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(psSteps, 1);
	AssertTrue(psSteps->bRegistered);
}


static void TestObjectsThreadsComesInEnd(STestObjectsSteps* psSteps)
{
	TestObjectsStep(psSteps, 3);
	psSteps->cThread.Join();
	psSteps->cThread.Kill();
	AssertTrue(psSteps->bUnregistered);
}


//////////////////////////////////////////////////////////////////////////
//
// A hollow loaded while another thread is registered forwards: a thread
// that read a pointer to it before it was loaded (a plain pointer kept,
// here) asks it for its object and is given what it was loaded as, with
// nothing loaded again, and a pointer pointed at that plain pointer points
// at what it was loaded as too.  It is freed once every other thread has
// come into the object system since the home thread marked them
// (ObjectsCollect, which marks the first time and frees the next), and not
// before; a thread that has unregistered doesn't hold it up.  With no
// other thread registered a loaded hollow is freed at once, and switching
// the locking off frees what forwarders are left.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsForwardingHollow(void)
{
	STestObjectsSteps	sSteps;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	CFileUtil			cFileUtil;
	Ptr<CRoot>			pRoot;
	Ptr<CString>		pStored;
	Ptr<CString>		pHeld;
	CEmbeddedObject*	pcHollow;
	size				uiIndexes;

	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	pcSequence = CSequenceFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);

	pRoot = ORoot();
	pStored = OPNMalloc<CString>("One", "first");
	pRoot->Add(pStored);
	pStored = OPNMalloc<CString>("Two", "second");
	pRoot->Add(pStored);
	pStored = OPNMalloc<CString>("Three", "third");
	pRoot->Add(pStored);
	pStored = OPNMalloc<CString>("Four", "fourth");
	pRoot->Add(pStored);
	pStored = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());
	AssertTrue(ObjectsLocking(true));

	TestObjectsThreadsComesInStart(&sSteps);
	//Getting One loads the root's set, which was a hollow too: it forwards as well.
	pRoot = ORoot();
	pStored = pRoot->Get("One");
	AssertTrue(pStored.IsHollow());
	AssertSize(1, gcObjects.NumForwarders());
	pcHollow = pStored.Object();
	uiIndexes = gcObjects.NumMemoryIndexes();
	AssertString("first", pStored->Text());
	AssertFalse(pStored.IsHollow());
	AssertSize(uiIndexes, gcObjects.NumMemoryIndexes());
	AssertSize(2, gcObjects.NumForwarders());
	AssertSize(2, guiObjectsForwarders);  //What pointing a pointer looks at first.
	AssertPointer(pStored.Object(), pcHollow->Dehollow());
	AssertSize(uiIndexes, gcObjects.NumMemoryIndexes());

	//A pointer pointed at the plain pointer kept to the hollow is pointed at what it was loaded as.
	pHeld = pcHollow;
	AssertFalse(pHeld.IsHollow());
	AssertPointer(pStored.Object(), pHeld.Object());
	pHeld = NULL;

	//Marked, then kept while the other thread hasn't come in, then freed once it has.
	ObjectsCollect();
	AssertSize(2, gcObjects.NumForwarders());
	ObjectsCollect();
	AssertSize(2, gcObjects.NumForwarders());
	TestObjectsStep(&sSteps, 2);
	AssertTrue(sSteps.bLoaded);
	ObjectsCollect();
	AssertSize(0, gcObjects.NumForwarders());
	TestObjectsThreadsComesInEnd(&sSteps);

	pStored = pRoot->Get("Two");
	AssertTrue(pStored.IsHollow());
	AssertString("second", pStored->Text());
	AssertSize(0, gcObjects.NumForwarders());

	//A thread that has gone no longer holds them up.
	TestObjectsThreadsComesInStart(&sSteps);
	pStored = pRoot->Get("Three");
	AssertString("third", pStored->Text());
	AssertSize(1, gcObjects.NumForwarders());
	ObjectsCollect();
	ObjectsCollect();
	AssertSize(1, gcObjects.NumForwarders());
	TestObjectsThreadsComesInEnd(&sSteps);
	AssertSize(1, gcObjects.NumForwarders());
	ObjectsCollect();
	AssertSize(0, gcObjects.NumForwarders());

	TestObjectsThreadsComesInStart(&sSteps);
	pStored = pRoot->Get("Four");
	AssertString("fourth", pStored->Text());
	AssertSize(1, gcObjects.NumForwarders());
	TestObjectsThreadsComesInEnd(&sSteps);
	AssertSize(0, ObjectsNumThreadErrors());
	AssertTrue(ObjectsLocking(false));
	AssertSize(0, gcObjects.NumForwarders());
	AssertSize(0, guiObjectsForwarders);

	pStored = NULL;
	pRoot = NULL;
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
}


#define TEST_OBJECTS_THREADS_TREE_DEPTH		6
#define TEST_OBJECTS_THREADS_TREE_NODES		((2 << TEST_OBJECTS_THREADS_TREE_DEPTH) - 1)
#define TEST_OBJECTS_THREADS_STORED_ROUNDS	3
#define TEST_OBJECTS_THREADS_MEMBERS		64
#define TEST_OBJECTS_THREADS_PASSES			20


static CCodabase*	gpcTestObjectsDatabase = NULL;
static CSequence*	gpcTestObjectsSequence = NULL;
static size			guiTestObjectsNodes = 0;	//How many nodes a stored test's threads are to reach.


//////////////////////////////////////////////////////////////////////////
//
// The object system over a database of its own, with the locking off:
// what the threads load is made, saved and evicted first.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsThreadsBeginStored(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	gpcTestObjectsSequence = CSequenceFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	gpcTestObjectsDatabase = CCodabaseFactory::Create(TEST_OBJECTS_THREADS_DIRECTORY, DS_No);
	AssertTrue(gpcTestObjectsDatabase->Open());
	ObjectsInit(gpcTestObjectsDatabase, gpcTestObjectsSequence);
	gcObjects.AddConstructor<CTestThreadNode>();
	gcObjects.DisableValidation();
	giTestThreadNodesFreed = 0;
	giTestThreadNodesFreedOffHome = 0;
	giTestThreadNeedersFreedLate = 0;
}


//The threads are done and the locking is off.
static void TestObjectsThreadsEndStored(void)
{
	CFileUtil	cFileUtil;

	AssertInt(0, giTestThreadNodesFreedOffHome);
	AssertSize(0, ObjectsNumThreadErrors());
	AssertSize(0, gcObjects.NumForwarders());
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(gpcTestObjectsDatabase->Close());
	SafeKill(gpcTestObjectsDatabase);
	SafeKill(gpcTestObjectsSequence);
	cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
}


//A round of a stored test: everything in memory evicted, then the threads let loose on the database with the
//locking on.  The home thread does fWaiting while it waits, and frees the forwarders once they have gone.
static int TestObjectsThreadsStoredRound(NativeThreadFunction fRun, NativeThreadFunction fLast, TestObjectsHomeWork fWaiting)
{
	int		iErrors;

	AssertTrue(gcObjects.UnloadAll());
	AssertTrue(ObjectsLocking(true));
	gfTestObjectsThreadsWaiting = fWaiting;
	iErrors = TestObjectsRunThreads(fRun, fLast, NULL, NULL, NULL);
	gfTestObjectsThreadsWaiting = NULL;
	ObjectsCollect();
	AssertSize(0, gcObjects.NumForwarders());
	AssertTrue(ObjectsLocking(false));
	return iErrors;
}


//A tree below pNode, uiDepth deep: its mpNext and mpOther are its children.  Returns how many nodes it has.
static size TestObjectsThreadsMakeTree(Ptr<CTestThreadNode>& pNode, size uiDepth)
{
	Ptr<CTestThreadNode>	pChild;
	size					uiNodes;

	uiNodes = 1;
	if (uiDepth > 0)
	{
		pChild = OPMalloc<CTestThreadNode>();
		pNode->mpNext = pChild;
		uiNodes += TestObjectsThreadsMakeTree(pChild, uiDepth - 1);
		pChild = OPMalloc<CTestThreadNode>();
		pNode->mpOther = pChild;
		uiNodes += TestObjectsThreadsMakeTree(pChild, uiDepth - 1);
	}
	return uiNodes;
}


//The nodes of the tree below pNode, each reached through its pointers and so loaded if it is a hollow.  A node that
//isn't live is an error.
static size TestObjectsThreadsWalkTree(Ptr<CTestThreadNode>& pNode, int* piErrors)
{
	Ptr<CTestThreadNode>	pChild;
	size					uiNodes;

	if (pNode.IsNull())
	{
		return 0;
	}
	if (!pNode->IsLive())
	{
		(*piErrors)++;
	}
	uiNodes = 1;
	pChild = pNode->mpNext;
	uiNodes += TestObjectsThreadsWalkTree(pChild, piErrors);
	pChild = pNode->mpOther;
	uiNodes += TestObjectsThreadsWalkTree(pChild, piErrors);
	return uiNodes;
}


static void TestObjectsThreadsLoadTree(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pTop;

	psThread = (STestObjectsThread*)pvThread;
	pTop = ORoot()->Get("Top");
	if (TestObjectsThreadsWalkTree(pTop, &psThread->iErrors) != guiTestObjectsNodes)
	{
		psThread->iErrors++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every thread walks one stored tree at once, loading it as it goes, so
// most of its hollows are asked for by several threads together.  Each
// object is loaded once (memory holds what it held before it was
// evicted), every thread reaches every node, the distances are right and
// no forwarder is left.  Three rounds, the tree evicted between them.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsLoadStoredTree(void)
{
	size	uiObjects;
	size	i;

	TestObjectsThreadsBeginStored();
	{
		Ptr<CTestThreadNode>	pTop;

		pTop = OPNMalloc<CTestThreadNode>("Top");
		ORoot()->Add(pTop);
		guiTestObjectsNodes = TestObjectsThreadsMakeTree(pTop, TEST_OBJECTS_THREADS_TREE_DEPTH);
	}
	AssertTrue(ObjectsFlush());
	uiObjects = gcObjects.NumMemoryIndexes();

	for (i = 0; i < TEST_OBJECTS_THREADS_STORED_ROUNDS; i++)
	{
		AssertInt(0, TestObjectsThreadsStoredRound(TestObjectsThreadsLoadTree, NULL, ObjectsCollect));
		AssertSize(uiObjects, gcObjects.NumMemoryIndexes());
		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();
		gcObjects.DisableValidation();
	}
	TestObjectsThreadsEndStored();
}


//Registered, so that a load forwards its hollow, and nothing else.
static void TestObjectsThreadsOnlyRegisters(void* pvSteps)
{
	STestObjectsSteps*	psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	ObjectsThreadInit();
	AtomicStore(&psSteps->iDone, 1);
	TestObjectsStepWait(psSteps, 2);
	ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 2);
}


//Holds pointers to stored objects not loaded yet, one of its own and one a field of an object's, and uses each once
//the home thread is half way through loading what it points to.
static void TestObjectsThreadsSeesLoad(void* pvSteps)
{
	STestObjectsSteps*			psSteps;
	Ptr<CTestThreadHalfLoaded>	pFirst;
	CTestThreadHalfLoaded*		pcFirst;
	int32						iState;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsThreadInit();
	pFirst = ORoot()->Get("First");
	psSteps->bHollow = pFirst.IsHollow();
	AtomicStore(&psSteps->iDone, 1);

	while (AtomicLoad(&giTestObjectsHalfLoaded) == 0)
	{
		ThreadYield();
	}
	if (gbTestObjectsHalfFails)
	{
		psSteps->bLoaded = (&pFirst) != NULL;
		AtomicStore(&giTestObjectsHalfSeen, 1);
		AtomicStore(&psSteps->iDone, 2);
	}
	else
	{
		iState = pFirst->miState;
		AtomicStore(&giTestObjectsHalfSeen, 1);
		psSteps->bLoaded = (iState == TEST_OBJECTS_THREADS_LIVE);
		pcFirst = &pFirst;
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
		AtomicStore(&psSteps->iDone, 3);
		while (AtomicLoad(&giTestObjectsHalfLoaded) == 0)
		{
			ThreadYield();
		}
		iState = pcFirst->mpNext->miState;
		AtomicStore(&giTestObjectsHalfSeen, 1);
		psSteps->bLoaded = psSteps->bLoaded && (iState == TEST_OBJECTS_THREADS_LIVE);
	}

	TestObjectsStepWait(psSteps, 4);
	pFirst = NULL;
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A thread that uses a pointer to a stored object while another thread
// loads it sees it whole, or waits: its own pointer, or a field of an
// object it holds.  The load stops half way until the thread has looked,
// which it can't until the load ends.
//
// A load that fails leaves the thread's pointer to a hollow, which loads
// once it can be read.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsSeeObjectsWhole(void)
{
	STestObjectsSteps			sSteps;
	Ptr<CTestThreadHalfLoaded>	pFirst;
	Ptr<CTestThreadHalfLoaded>	pNext;
	SLogConfig					sLogConfig;
	size						i;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadHalfLoaded>();
	pFirst = OPNMalloc<CTestThreadHalfLoaded>("First");
	ORoot()->Add(pFirst);
	pNext = OPNMalloc<CTestThreadHalfLoaded>("Next");
	pFirst->mpNext = pNext;
	pFirst = NULL;
	pNext = NULL;
	AssertTrue(ObjectsFlush());

	for (i = 0; i < 2; i++)
	{
		gbTestObjectsHalfFails = (i == 1);
		AtomicStore(&giTestObjectsHalfLoaded, 0);
		AtomicStore(&giTestObjectsHalfSeen, 0);
		AssertTrue(gcObjects.UnloadAll());
		AssertTrue(ObjectsLocking(true));
		sSteps.iAsked = 0;
		sSteps.iDone = 0;
		sSteps.bHollow = false;
		sSteps.bLoaded = false;
		sSteps.cThread.Init();
		sSteps.cThread.Start(TestObjectsThreadsSeesLoad, &sSteps, TEST_OBJECTS_THREAD_STACK);
		TestObjectsStep(&sSteps, 1);
		AssertTrue(sSteps.bRegistered);
		AssertTrue(sSteps.bHollow);

		pFirst = ORoot()->Get("First");
		AssertTrue(pFirst.IsHollow());
		if (gbTestObjectsHalfFails)
		{
			sLogConfig = gcLogger.SetSilent();
			AssertNull(&pFirst);
			TestObjectsStep(&sSteps, 2);
			gcLogger.SetConfig(&sLogConfig);
			AssertFalse(sSteps.bLoaded);
			AssertTrue(pFirst.IsHollow());
			gbTestObjectsHalfFails = false;
			AssertInt(TEST_OBJECTS_THREADS_LIVE, pFirst->miState);
			AssertFalse(pFirst.IsHollow());
			AssertInt(TEST_OBJECTS_THREADS_LIVE, pFirst->mpNext->miState);
		}
		else
		{
			AssertInt(TEST_OBJECTS_THREADS_LIVE, pFirst->miState);
			TestObjectsStep(&sSteps, 2);
			AssertTrue(sSteps.bLoaded);

			AtomicStore(&giTestObjectsHalfLoaded, 0);
			AtomicStore(&giTestObjectsHalfSeen, 0);
			TestObjectsStep(&sSteps, 3);
			AssertInt(TEST_OBJECTS_THREADS_LIVE, pFirst->mpNext->miState);
		}

		TestObjectsStep(&sSteps, 4);
		sSteps.cThread.Join();
		sSteps.cThread.Kill();
		AssertTrue(sSteps.bLoaded == (i == 0));
		AssertTrue(sSteps.bUnregistered);
		pFirst = NULL;
		ObjectsCollect();
		AssertSize(0, gcObjects.NumForwarders());
		gcObjects.EnableValidation();
		gcObjects.ValidateObjectsConsistency();
		gcObjects.DisableValidation();
		AssertTrue(ObjectsLocking(false));
	}
	TestObjectsThreadsEndStored();
}


//////////////////////////////////////////////////////////////////////////
//
// An object's Load may use other objects, with other threads registered: it
// loads one, which is whole at once, and frees it by letting go; and lets
// go of the object being loaded, from a Ptr, a field and a set that pointed
// to its hollow.  None of them is a from of it afterwards.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsLoadUsesOthers(void)
{
	STestObjectsSteps			sSteps;
	Ptr<CTestThreadHalfLoaded>	pFirst;
	Ptr<CTestThreadHalfLoaded>	pHolder;
	Ptr<CTestThreadHalfLoaded>	pOnStack;
	Ptr<CSetObject>				pSet;
	Ptr<CTestThreadNode>		pOther;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadHalfLoaded>();
	pFirst = OPNMalloc<CTestThreadHalfLoaded>("First");
	ORoot()->Add(pFirst);
	pOther = OPNMalloc<CTestThreadNode>("Other");
	ORoot()->Add(pOther);
	pOther = NULL;
	pFirst = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());

	AssertTrue(ObjectsLocking(true));
	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsOnlyRegisters, &sSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(&sSteps, 1);

	pFirst = ORoot()->Get("First");
	pOnStack = pFirst;
	pHolder = OPNMalloc<CTestThreadHalfLoaded>("Holder");
	ORoot()->Add(pHolder);
	pHolder->mpNext = pFirst;
	pSet = OPNMalloc<CSetObject>("Holders");
	ORoot()->Add(pSet);
	pSet->Add(pFirst);
	AssertTrue(pFirst.IsHollow());
	AssertSize(3, pFirst.NumHeapFroms());
	AssertSize(2, pFirst.NumStackFroms());

	giTestObjectsHalfOther = 0;
	gppTestObjectsHalfOnStack = pOnStack.This();
	gbTestObjectsHalfUsesOthers = true;
	AtomicStore(&giTestObjectsHalfSeen, 1);
	AssertInt(TEST_OBJECTS_THREADS_LIVE, pFirst->miState);
	AssertInt(TEST_OBJECTS_THREADS_LIVE, giTestObjectsHalfOther);
	AssertFalse(pFirst.IsHollow());
	AssertTrue(pOnStack.IsNull());
	AssertTrue(pHolder->mpNext.IsNull());
	AssertSize(0, pSet->NumElements());
	AssertSize(1, pFirst.NumHeapFroms());
	AssertSize(1, pFirst.NumStackFroms());

	TestObjectsStep(&sSteps, 2);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	pFirst = NULL;
	pHolder = NULL;
	pSet = NULL;
	ObjectsCollect();
	AssertSize(0, gcObjects.NumForwarders());
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	gcObjects.DisableValidation();
	AssertTrue(ObjectsLocking(false));
	TestObjectsThreadsEndStored();
}


//Reads the set of stored nodes, the map from them and the index of them, over and over: each pass sees every
//member, and finds each one's value, while other threads load them.
static void TestObjectsThreadsReadStored(void* pvThread)
{
	STestObjectsThread*			psThread;
	Ptr<CRoot>					pRoot;
	Ptr<CSetObject>				pSet;
	Ptr<CMapObject>				pMap;
	Ptr<CIndexObject>			pIndex;
	SSetIterator				sIter;
	SIndexTreeMemoryIterator	sIndexIter;
	uint8						auiKey[MAX_KEY_SIZE];
	size						uiKeySize;
	CPointer					pMember;
	size						uiMembers;
	size						i;

	psThread = (STestObjectsThread*)pvThread;
	pRoot = ORoot();
	pSet = pRoot->Get("Set");
	pMap = pRoot->Get("Map");
	pIndex = pRoot->Get("Index");
	for (i = 0; i < TEST_OBJECTS_THREADS_PASSES; i++)
	{
		uiMembers = 0;
		pMember = pIndex->StartIteration(&sIndexIter, auiKey, &uiKeySize, MAX_KEY_SIZE);
		while (pMember.IsNotNull())
		{
			uiMembers++;
			if (pIndex->Get(auiKey, uiKeySize).GetIndex() != pMember.GetIndex())
			{
				psThread->iErrors++;
			}
			pMember = pIndex->Iterate(&sIndexIter, auiKey, &uiKeySize, MAX_KEY_SIZE);
		}
		if (uiMembers != TEST_OBJECTS_THREADS_MEMBERS)
		{
			psThread->iErrors++;
		}

		uiMembers = 0;
		pMember = pSet->StartIteration(&sIter);
		while (pMember.IsNotNull())
		{
			uiMembers++;
			if (pMap->Get(pMember).IsNull())
			{
				psThread->iErrors++;
			}
			pMember = pSet->Iterate(&sIter);
		}
		if (uiMembers != TEST_OBJECTS_THREADS_MEMBERS)
		{
			psThread->iErrors++;
		}
	}
}


//Loads each member of the set, the value the map has for it, and each member of the index.
static void TestObjectsThreadsLoadStored(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CRoot>				pRoot;
	Ptr<CSetObject>			pSet;
	Ptr<CMapObject>			pMap;
	Ptr<CIndexObject>		pIndex;
	SSetIterator			sIter;
	Ptr<CTestThreadNode>	pMember;
	Ptr<CTestThreadNode>	pValue;
	uint32					ui;

	psThread = (STestObjectsThread*)pvThread;
	pRoot = ORoot();
	pSet = pRoot->Get("Set");
	pMap = pRoot->Get("Map");
	pIndex = pRoot->Get("Index");
	for (ui = 0; ui < TEST_OBJECTS_THREADS_MEMBERS; ui++)
	{
		pMember = pIndex->Get((uint8*)&ui, sizeof(uint32));
		if (pMember.IsNull() || !pMember->IsLive())
		{
			psThread->iErrors++;
		}
	}
	pMember = pSet->StartIteration(&sIter);
	while (pMember.IsNotNull())
	{
		pValue = pMap->Get(pMember);
		if (!pMember->IsLive() || pValue.IsNull() || !pValue->IsLive())
		{
			psThread->iErrors++;
		}
		pMember = pSet->Iterate(&sIter);
	}
}


//Every other thread reads the set and the map; the rest load what they hold.
static void TestObjectsThreadsReadOrLoadStored(void* pvThread)
{
	STestObjectsThread*		psThread;

	psThread = (STestObjectsThread*)pvThread;
	if ((psThread->uiSeed / 7919) % 2 == 0)
	{
		TestObjectsThreadsReadStored(pvThread);
	}
	else
	{
		TestObjectsThreadsLoadStored(pvThread);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A set of stored nodes, a map keyed by them and an index of them, read
// on some threads (each member, and its value or key) while others load
// the members and the values.  A read always sees every member, in order
// without the set being sorted again, and never a forwarding hollow in
// place of one.  The index's values are read and written whole
// (IndexTreeCopyData).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsStoredCollections(void)
{
	size	uiObjects;
	size	i;

	TestObjectsThreadsBeginStored();
	{
		Ptr<CSetObject>			pSet;
		Ptr<CMapObject>			pMap;
		Ptr<CIndexObject>		pIndex;
		Ptr<CTestThreadNode>	pKey;
		Ptr<CTestThreadNode>	pValue;
		uint32					ui;

		pSet = OPNMalloc<CSetObject>("Set");
		pMap = OPNMalloc<CMapObject>("Map");
		pIndex = OPNMalloc<CIndexObject>("Index");
		ORoot()->Add(pSet);
		ORoot()->Add(pMap);
		ORoot()->Add(pIndex);
		for (i = 0; i < TEST_OBJECTS_THREADS_MEMBERS; i++)
		{
			pKey = OPMalloc<CTestThreadNode>();
			pValue = OPMalloc<CTestThreadNode>();
			pSet->Add(pKey);
			pMap->Put(pKey, pValue);
			ui = (uint32)i;
			pIndex->Put((uint8*)&ui, sizeof(uint32), OPMalloc<CTestThreadNode>());
		}
	}
	AssertTrue(ObjectsFlush());
	uiObjects = gcObjects.NumMemoryIndexes();

	for (i = 0; i < TEST_OBJECTS_THREADS_STORED_ROUNDS; i++)
	{
		AssertInt(0, TestObjectsThreadsStoredRound(TestObjectsThreadsReadOrLoadStored, NULL, ObjectsCollect));
		AssertSize(uiObjects, gcObjects.NumMemoryIndexes());
		AssertTrue(gcObjects.Get<CSetObject>("Set")->IsSorted());
	}
	TestObjectsThreadsEndStored();
}


//The tree, walked over and over while the home thread flushes it.
static void TestObjectsThreadsWalkStoredTree(void* pvThread)
{
	size	i;

	for (i = 0; i < TEST_OBJECTS_THREADS_PASSES; i++)
	{
		TestObjectsThreadsLoadTree(pvThread);
	}
}


//The home thread's while the others read: the tree's top changed and everything saved.
static void TestObjectsThreadsFlushTop(void)
{
	gcObjects.Get<CTestThreadNode>("Top")->SetDirty(true);
	ObjectsFlush();
	ObjectsCollect();
}


//////////////////////////////////////////////////////////////////////////
//
// The home thread flushes, over and over, while the other threads read
// what it saves (and load it as they go).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFlushWhileRead(void)
{
	TestObjectsThreadsBeginStored();
	{
		Ptr<CTestThreadNode>	pTop;

		pTop = OPNMalloc<CTestThreadNode>("Top");
		ORoot()->Add(pTop);
		guiTestObjectsNodes = TestObjectsThreadsMakeTree(pTop, TEST_OBJECTS_THREADS_TREE_DEPTH - 2);
	}
	AssertTrue(ObjectsFlush());
	AssertInt(0, TestObjectsThreadsStoredRound(TestObjectsThreadsWalkStoredTree, NULL, TestObjectsThreadsFlushTop));
	TestObjectsThreadsEndStored();
}


static void TestObjectsThreadsHolder(void* pvSteps)
{
	STestObjectsSteps*		psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsThreadInit();
	{
		Ptr<CTestThreadNode>	pHeld;

		pHeld = ORoot()->Get("Held");
		psSteps->bLoaded = pHeld->IsLive();
		AtomicStore(&psSteps->iDone, 1);

		TestObjectsStepWait(psSteps, 2);
		pHeld = NULL;
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
	}
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A stored object another thread holds isn't killed (its Kill would put
// a hollow in its place under that thread): it is refused, and said.
// Once the thread has let go it is killed, and what held it holds a
// hollow for it.  Another stored object, held by no other thread, is
// killed while the thread holds the first.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsKillStoredHeld(void)
{
	STestObjectsSteps		sSteps;
	Ptr<CTestThreadNode>	pHeld;
	Ptr<CTestThreadNode>	pOther;
	Ptr<CArrayObject>		pHolders;
	CMemoryFile				cLog;
	SLogConfig				sLogConfig;
	char					szLog[1024];

	TestObjectsThreadsBeginStored();
	pHeld = OPNMalloc<CTestThreadNode>("Held");
	pOther = OPNMalloc<CTestThreadNode>("Other");
	ORoot()->Add(pHeld);
	pHolders = OPNMalloc<CArrayObject>("Holders");
	ORoot()->Add(pHolders);
	pHolders->Add(pHeld);
	pHolders->Add(pOther);
	pHeld = NULL;
	pOther = NULL;
	pHolders = NULL;
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());
	AssertTrue(ObjectsLocking(true));

	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.bLoaded = false;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsHolder, &sSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(&sSteps, 1);
	AssertTrue(sSteps.bRegistered);
	AssertTrue(sSteps.bLoaded);

	pHolders = ORoot()->Get("Holders");
	pHeld = pHolders->Get(0);
	pOther = pHolders->Get(1);
	StartCapturingLog(&cLog, &sLogConfig);
	pHeld->Kill();
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertNotNull(strstr(szLog, "other threads hold"));
	AssertFalse(pHeld.IsHollow());
	AssertTrue(pHeld->IsLive());

	//Nor is it evicted or destroyed.
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(pHeld->Evict());
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertNotNull(strstr(szLog, "other threads hold"));
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(pHeld->Destroy());
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertNotNull(strstr(szLog, "other threads hold"));
	AssertFalse(pHeld.IsHollow());
	AssertTrue(pHeld->IsLive());
	AssertTrue(pHeld->IsStored());

	//Killed, what held it (this thread's pointer, the array) holds a hollow for it.
	pOther->Kill();
	AssertTrue(pOther.IsHollow());

	TestObjectsStep(&sSteps, 2);
	pHeld->Kill();
	AssertTrue(pHeld.IsHollow());

	TestObjectsStep(&sSteps, 3);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bUnregistered);
	pHeld = NULL;
	pOther = NULL;
	pHolders = NULL;
	ObjectsCollect();
	AssertTrue(ObjectsLocking(false));
	TestObjectsThreadsEndStored();
}


static void TestObjectsThreadsAddUnknowns(void* pvThread)
{
	STestObjectsThread*		psThread;
	CTestUnknown*			apcUnknowns[8];
	size					i;
	size					j;

	psThread = (STestObjectsThread*)pvThread;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		for (j = 0; j < 8; j++)
		{
			apcUnknowns[j] = gcUnknowns.Add<CTestUnknown>();
			apcUnknowns[j]->Init((int)(i + j));
		}
		for (j = 0; j < 8; j++)
		{
			if (apcUnknowns[j]->miCount != (int32)(i + j))
			{
				psThread->iErrors++;
			}
			apcUnknowns[j]->Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unknowns that aren't objects are added and removed by several threads at once.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsUnknowns(void)
{
	size	uiUnknowns;

	TestObjectsThreadsBegin();
	uiUnknowns = gcUnknowns.NumElements();

	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsAddUnknowns, NULL, NULL, NULL, NULL));

	AssertSize(uiUnknowns, gcUnknowns.NumElements());
	TestObjectsThreadsEnd(0);
}


static bool	gbTestObjectsWorkerValidates = false;	//What each worker's own object system should have been given.


static void TestObjectsThreadsWorkerValidation(void* pvThread)
{
	STestObjectsThread*		psThread;

	psThread = (STestObjectsThread*)pvThread;
	if ((ObjectsCurrent() == &gcObjects) || (ObjectsCurrent()->IsValidationEnabled() != gbTestObjectsWorkerValidates))
	{
		psThread->iErrors++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A worker's own object system validates if the main one does when the
// worker starts.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerValidatesAsMain(void)
{
	TestObjectsThreadsBegin();
	ORoot();
	gbTestObjectsThreadsWorkers = true;

	AssertFalse(gcObjects.IsValidationEnabled());
	gbTestObjectsWorkerValidates = false;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerValidation, NULL, NULL, NULL, NULL));

	gcObjects.EnableValidation();
	AssertTrue(gcObjects.IsValidationEnabled());
	gbTestObjectsWorkerValidates = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerValidation, NULL, NULL, NULL, NULL));
	gcObjects.DisableValidation();

	gbTestObjectsThreadsWorkers = false;
	TestObjectsThreadsEnd(gcObjects.NumMemoryIndexes());
}


static CArrayOIndex	gaoiTestObjectsWorkerIndexes;	//Every worker's objects' indexes, under the test's mutex.


//Builds graphs as TestObjectsThreadsBuildGraphs does, in the worker's own object system: the only ways into the main
//one are for blocks of indexes, and the weak pointer's (pointed, got and let go of: a weak pointer doesn't know the
//object it is in, so it takes the main lock).
static void TestObjectsThreadsWorkerGraphs(void* pvThread)
{
	STestObjectsThread*		psThread;
	size					uiWaysIn;
	size					uiObjects;

	psThread = (STestObjectsThread*)pvThread;
	if (ObjectsCurrent() == &gcObjects)
	{
		psThread->iErrors++;
	}
	uiObjects = ObjectsCurrent()->NumMemoryIndexes();
	uiWaysIn = ObjectsNumWaysIn();
	TestObjectsThreadsBuildGraphs(pvThread);
	uiWaysIn = ObjectsNumWaysIn() - uiWaysIn;
	if (uiWaysIn > (TEST_OBJECTS_THREADS_STEPS * 3) + ((TEST_OBJECTS_THREADS_STEPS * 3) / OBJECTS_WORKER_INDEXES) + 1)
	{
		psThread->iErrors++;
	}
	if (ObjectsCurrent()->NumMemoryIndexes() != uiObjects)
	{
		psThread->iErrors++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Workers, each with an object system of its own, build graphs at once and
// let them go: no lock is taken but one for each block of indexes (and
// the weak pointer's), every object is freed once and on its worker, and
// the main object system doesn't change.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerOwnGraphs(void)
{
	size	uiObjects;

	TestObjectsThreadsBegin();
	ORoot();
	uiObjects = gcObjects.NumMemoryIndexes();

	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerGraphs, NULL, NULL, NULL, NULL));
	gbTestObjectsThreadsWorkers = false;

	AssertInt((int32)TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_STEPS * 3, giTestThreadNodesFreed);
	TestObjectsThreadsEnd(uiObjects);
}


//A tree in the worker's own root, its indexes noted; left for ObjectsThreadKill.
static void TestObjectsThreadsWorkerLeaves(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CRoot>				pRoot;
	Ptr<CTestThreadNode>	pTop;
	SIndexesIterator		sIter;
	OIndex					oi;

	psThread = (STestObjectsThread*)pvThread;
	pRoot = ORoot();
	if (pRoot->GetObjectsThisIn() != ObjectsCurrent())
	{
		psThread->iErrors++;
	}
	pTop = OPMalloc<CTestThreadNode>();
	pRoot->Add(pTop);
	TestObjectsThreadsMakeTree(pTop, TEST_OBJECTS_THREADS_TREE_DEPTH);

	psThread->pcMutex->Lock();
	oi = ObjectsCurrent()->StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		gaoiTestObjectsWorkerIndexes.Add(oi);
		oi = ObjectsCurrent()->IterateMemory(&sIter);
	}
	psThread->pcMutex->Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A worker's objects have their own root, and indexes no other object in
// the process has.  What it leaves in its object system is freed, on the
// worker, when it unregisters.  Validation is on: a worker's object system
// validates as the main one does, and its own objects alone.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerLeftObjects(void)
{
	CMutex	cMutex;
	size	uiObjects;
	size	i;

	TestObjectsThreadsBegin();
	ORoot();
	uiObjects = gcObjects.NumMemoryIndexes();
	gaoiTestObjectsWorkerIndexes.Init();
	cMutex.Init();

	gcObjects.EnableValidation();
	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerLeaves, NULL, &cMutex, NULL, NULL));
	gbTestObjectsThreadsWorkers = false;
	gcObjects.DisableValidation();
	AssertInt(TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES, giTestThreadNodesFreed);

	gaoiTestObjectsWorkerIndexes.QuickSort();
	AssertTrue(gaoiTestObjectsWorkerIndexes.NumElements() > TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES);
	for (i = 1; i < gaoiTestObjectsWorkerIndexes.NumElements(); i++)
	{
		if (gaoiTestObjectsWorkerIndexes.GetValue(i - 1) == gaoiTestObjectsWorkerIndexes.GetValue(i))
		{
			AssertLong(-1, gaoiTestObjectsWorkerIndexes.GetValue(i));
			break;
		}
		AssertFalse(gcObjects.Contains(gaoiTestObjectsWorkerIndexes.GetValue(i)));
	}
	gaoiTestObjectsWorkerIndexes.Kill();
	cMutex.Kill();
	TestObjectsThreadsEnd(uiObjects);
}


//A worker's stack pointers between its own objects and the main object system's shared node, over and over.
static void TestObjectsThreadsWorkerHolds(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pHeld;
	Ptr<CTestThreadNode>	pOwn;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	pOwn = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pOwn);
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		pHeld = psThread->pcShared;
		if (!pHeld->IsLive())
		{
			psThread->iErrors++;
		}
		pHeld = pOwn;
		pHeld = psThread->pcShared;
		pHeld = OPMalloc<CTestThreadNode>();
		pHeld = NULL;
	}
}


static CTestThreadNode*	gpcTestObjectsThreadsCounted = NULL;


//The home thread's while the workers move their pointers: the counted node's stack froms, which reads every thread's
//table with the lock.
static void TestObjectsThreadsCountStackFroms(void)
{
	ObjectsLock();
	gpcTestObjectsThreadsCounted->NumStackFroms();
	ObjectsUnlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A worker's stack pointers point at main objects as any registered
// thread's do, and move between its own objects and main ones, while the
// home thread reads the threads' tables.  The main object is held exactly
// while they point at it.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerHoldsMain(void)
{
	Ptr<CTestThreadNode>	pShared;
	size					uiObjects;

	TestObjectsThreadsBegin();
	pShared = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pShared);
	uiObjects = gcObjects.NumMemoryIndexes();

	gpcTestObjectsThreadsCounted = &pShared;
	gfTestObjectsThreadsWaiting = TestObjectsThreadsCountStackFroms;
	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerHolds, NULL, NULL, &pShared, NULL));
	gbTestObjectsThreadsWorkers = false;
	gfTestObjectsThreadsWaiting = NULL;
	gpcTestObjectsThreadsCounted = NULL;

	AssertSize(1, pShared.NumStackFroms());
	AssertTrue(pShared->IsLive());
	AssertInt(TEST_OBJECTS_THREADS * (TEST_OBJECTS_THREADS_STEPS + 1), giTestThreadNodesFreed);
	pShared = NULL;
	TestObjectsThreadsEnd(uiObjects);
}


#define TEST_OBJECTS_THREADS_MAIN_NODES	16


//A worker's objects point at the main nodes in pcArray, by their fields and in a collection of the worker's own, and
//are pointed between them and the worker's own objects, over and over.
static void TestObjectsThreadsWorkerPointsAtMain(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CArrayObject>		pMain;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	pMain = psThread->pcArray;
	for (i = 0; i < TEST_OBJECTS_THREADS_STEPS; i++)
	{
		Ptr<CTestThreadNode>	pOwn = OPMalloc<CTestThreadNode>();
		Ptr<CTestThreadNode>	pOther = OPMalloc<CTestThreadNode>();
		Ptr<CArrayObject>		pList = OPMalloc<CArrayObject>();
		Ptr<CTestThreadNode>	pMainNode = pMain->Get((i + psThread->uiSeed) % TEST_OBJECTS_THREADS_MAIN_NODES);

		pOwn->mpNext = pMainNode;
		pOwn->mpOther = pOther;
		pOther->mpNext = pOwn;
		pList->Add(pMainNode);
		pList->Add(pOther);
		if (!pOwn->mpNext->IsLive() || !pList->Get<CTestThreadNode>(0)->IsLive())
		{
			psThread->iErrors++;
		}

		//From a main object to one of its own and back, and from one main object to another.
		pOwn->mpNext = pOther;
		pOwn->mpNext = pMainNode;
		pOther->mpOther = pMain->Get((i + 1) % TEST_OBJECTS_THREADS_MAIN_NODES);
		pOther->mpOther = pMain->Get((i + 2) % TEST_OBJECTS_THREADS_MAIN_NODES);
		pList->Remove((size)0);
		pList->Add(pMainNode);
		pOther->mpNext = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Workers' objects point at main objects (decision 11), by their fields and
// in their collections, and are pointed between those and the workers' own
// objects: the main objects are held while they are pointed at, as by the
// workers' stack pointers, and are left as they were, held by main alone.
// Every worker object is freed on its worker.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerObjectsPointAtMain(void)
{
	Ptr<CArrayObject>		pMain;
	Ptr<CTestThreadNode>	pNode;
	size					uiObjects;
	size					i;

	TestObjectsThreadsBegin();
	pMain = OPMalloc<CArrayObject>();
	ORoot()->Add(pMain);
	for (i = 0; i < TEST_OBJECTS_THREADS_MAIN_NODES; i++)
	{
		pNode = OPMalloc<CTestThreadNode>();
		pMain->Add(pNode);
	}
	pNode = NULL;
	uiObjects = gcObjects.NumMemoryIndexes();

	gbTestObjectsThreadsWorkers = true;
	gfTestObjectsThreadsWaiting = ObjectsCollect;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerPointsAtMain, NULL, NULL, NULL, &pMain));
	gfTestObjectsThreadsWaiting = NULL;
	gbTestObjectsThreadsWorkers = false;
	ObjectsCollect();

	AssertInt((int32)TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_STEPS * 2, giTestThreadNodesFreed);
	for (i = 0; i < TEST_OBJECTS_THREADS_MAIN_NODES; i++)
	{
		pNode = pMain->Get(i);
		AssertTrue(pNode->IsLive());
		AssertSize(1, pNode.NumStackFroms());
		AssertSize(1, pNode.NumHeapFroms());
	}
	pNode = NULL;
	pMain = NULL;
	TestObjectsThreadsEnd(uiObjects);
}


static void TestObjectsThreadsWorkerHolder(void* pvSteps)
{
	STestObjectsSteps*		psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsWorkerInit();
	{
		Ptr<CTestThreadNode>	pOwn;

		Ptr<CArrayObject>		pList;
		Ptr<CTestThreadNode>	pListed;

		pOwn = OPMalloc<CTestThreadNode>();
		ORoot()->Add(pOwn);
		pOwn->mpNext = psSteps->apcNodes[0];
		pList = OPMalloc<CArrayObject>();
		ORoot()->Add(pList);
		pListed = psSteps->apcNodes[1];
		pList->Add(pListed);
		pListed = NULL;
		AtomicStore(&psSteps->iDone, 1);

		TestObjectsStepWait(psSteps, 2);
		psSteps->bLoaded = pOwn->mpNext->IsLive() && pList->Get<CTestThreadNode>(0)->IsLive();
		ORoot()->Remove(pOwn);
		pOwn = NULL;
		pList->Remove((size)0);
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
	}
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A main object that only a worker's object points at stays while it
// does, though main lets go of it, and is freed by main, on the home
// thread, once the worker's object has gone; and so is one only a
// worker's collection holds, once it is taken out.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerObjectHoldsMain(void)
{
	STestObjectsSteps		sSteps;
	Ptr<CTestThreadNode>	pShared;
	Ptr<CTestThreadNode>	pListed;
	size					uiObjects;

	TestObjectsThreadsBegin();
	ORoot();
	uiObjects = gcObjects.NumMemoryIndexes();
	pShared = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pShared);
	pListed = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pListed);
	sSteps.apcNodes[0] = &pShared;
	sSteps.apcNodes[1] = &pListed;
	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.bLoaded = false;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsWorkerHolder, &sSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(&sSteps, 1);
	AssertTrue(sSteps.bRegistered);

	//Off main's root and let go of here: the worker's object and collection hold them.
	ORoot()->Remove(pShared);
	ORoot()->Remove(pListed);
	pShared = NULL;
	pListed = NULL;
	ObjectsCollect();
	AssertInt(0, giTestThreadNodesFreed);
	AssertTrue(sSteps.apcNodes[0]->IsLive());
	AssertTrue(sSteps.apcNodes[1]->IsLive());

	//The worker's object goes, and with it the main object, freed here; the other is taken out of the collection.
	TestObjectsStep(&sSteps, 2);
	AssertTrue(sSteps.bLoaded);
	AssertInt(1, giTestThreadNodesFreed);
	ObjectsCollect();
	AssertInt(3, giTestThreadNodesFreed);

	TestObjectsStep(&sSteps, 3);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bUnregistered);
	TestObjectsThreadsEnd(uiObjects);
}


static void TestObjectsThreadsWorkerLends(void* pvSteps)
{
	STestObjectsSteps*		psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsWorkerInit();
	{
		Ptr<CTestThreadNode>	pOwn;
		Ptr<CTestThreadNode>	pMain;

		pOwn = OPMalloc<CTestThreadNode>();
		ORoot()->Add(pOwn);
		psSteps->apcNodes[1] = &pOwn;
		AtomicStore(&psSteps->iDone, 1);

		//A main object pointed at the worker's own object.
		TestObjectsStepWait(psSteps, 2);
		pMain = psSteps->apcNodes[0];
		pMain->mpNext = pOwn;
		pMain->mpNext = NULL;
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
	}
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A worker's objects are its own until it adopts them: another thread
// holding one, or a main object pointing at one, is said (a Debug build
// checks).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerObjectsAreItsOwn(void)
{
	STestObjectsSteps		sSteps;
	Ptr<CTestThreadNode>	pMain;
	CMemoryFile				cLog;
	SLogConfig				sLogConfig;
	char					szLog[2048];
	size					uiObjects;

	TestObjectsThreadsBegin();
	pMain = OPMalloc<CTestThreadNode>();
	ORoot()->Add(pMain);
	uiObjects = gcObjects.NumMemoryIndexes();
	sSteps.apcNodes[0] = &pMain;
	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsWorkerLends, &sSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(&sSteps, 1);
	AssertTrue(sSteps.bRegistered);

	//This thread holds the worker's object, while the worker waits.
	StartCapturingLog(&cLog, &sLogConfig);
	{
		Ptr<CTestThreadNode>	pBorrowed;

		pBorrowed = sSteps.apcNodes[1];
		pBorrowed = NULL;
	}
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
#ifdef _DEBUG
	AssertNotNull(strstr(szLog, "A thread that isn't its worker holds"));
#endif // _DEBUG

	StartCapturingLog(&cLog, &sLogConfig);
	TestObjectsStep(&sSteps, 2);
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
#ifdef _DEBUG
	AssertNotNull(strstr(szLog, "of another object system points at"));
#endif // _DEBUG

	TestObjectsStep(&sSteps, 3);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bUnregistered);
	pMain = NULL;
	TestObjectsThreadsEnd(uiObjects);
}


//The leaves of the tree below pNode point at pcShared (by mpOther).
static void TestObjectsThreadsPointLeaves(Ptr<CTestThreadNode>& pNode, CTestThreadNode* pcShared)
{
	Ptr<CTestThreadNode>	pChild;

	if (pNode->mpNext.IsNull())
	{
		pNode->mpOther = pcShared;
		return;
	}
	pChild = pNode->mpNext;
	TestObjectsThreadsPointLeaves(pChild, pcShared);
	pChild = pNode->mpOther;
	TestObjectsThreadsPointLeaves(pChild, pcShared);
}


//A worker builds a named tree in its own root, its leaves pointing at the main node, adopts it and puts it in the
//main root.  The pointer it kept into the tree is to a main object then, and its object system and unknowns have the
//tree no more.
static void TestObjectsThreadsWorkerAdopts(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pTop;
	Ptr<CTestThreadNode>	pMiddle;
	char					szName[32];
	size					uiObjects;
	size					uiUnknowns;
	CUnknowns*				pcUnknowns;

	psThread = (STestObjectsThread*)pvThread;
	snprintf(szName, sizeof(szName), "Tree%u", (unsigned)psThread->uiSeed);
	pTop = OPNMalloc<CTestThreadNode>(szName);
	ORoot()->Add(pTop);
	TestObjectsThreadsMakeTree(pTop, TEST_OBJECTS_THREADS_TREE_DEPTH);
	TestObjectsThreadsPointLeaves(pTop, psThread->pcShared);
	pMiddle = pTop->mpNext->mpOther;
	uiObjects = ObjectsCurrent()->NumMemoryIndexes();
	pcUnknowns = ObjectsCurrent()->GetUnknowns();
	uiUnknowns = pcUnknowns->NumElements();

	if (!ObjectsAdopt(pTop) || (pTop->GetObjectsThisIn() != &gcObjects) || (pMiddle->GetObjectsThisIn() != &gcObjects))
	{
		psThread->iErrors++;
	}
	if (ObjectsCurrent()->NumMemoryIndexes() != uiObjects - TEST_OBJECTS_THREADS_TREE_NODES)
	{
		psThread->iErrors++;
	}
	if ((pcUnknowns == &gcUnknowns) || (pcUnknowns->NumElements() != uiUnknowns - TEST_OBJECTS_THREADS_TREE_NODES) || (pMiddle->GetUnknownsThisIn() != &gcUnknowns))
	{
		psThread->iErrors++;
	}
	gcObjects.Root()->Add(pTop);
	ORoot()->Remove(pTop);
	if (!pMiddle->IsLive() || !pMiddle->mpNext->IsLive())
	{
		psThread->iErrors++;
	}
}


//The nodes of the tree named szName, reached through the main root.
static size TestObjectsThreadsCountTree(const char* szName)
{
	Ptr<CTestThreadNode>	pTop;
	int						iErrors;

	iErrors = 0;
	pTop = ORoot()->Get(szName);
	return TestObjectsThreadsWalkTree(pTop, &iErrors) + iErrors;
}


//////////////////////////////////////////////////////////////////////////
//
// Workers build trees at once, each in its own object system, their leaves
// pointing at a main node, and adopt them into the main object system: the
// main root holds every tree, each found by its name, with every node, and
// the main node held by every leaf.  Nothing is freed until main lets go,
// and then on the home thread.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkersAdopt(void)
{
	Ptr<CTestThreadNode>	pShared;
	CChars					szName;
	size					uiObjects;
	size					uiUnknowns;
	size					i;

	TestObjectsThreadsBegin();
	pShared = OPNMalloc<CTestThreadNode>("Shared");
	ORoot()->Add(pShared);
	uiObjects = gcObjects.NumMemoryIndexes();
	uiUnknowns = gcUnknowns.NumElements();

	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerAdopts, NULL, NULL, &pShared, NULL));
	gbTestObjectsThreadsWorkers = false;

	AssertInt(0, giTestThreadNodesFreed);
	AssertLong((int64)(uiObjects + TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES), gcObjects.NumMemoryIndexes());
	AssertSize(uiUnknowns + TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES, gcUnknowns.NumElements());
	AssertSize((size)((TEST_OBJECTS_THREADS << TEST_OBJECTS_THREADS_TREE_DEPTH) + 1), pShared.NumHeapFroms());  //Every leaf, and the root.
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		szName.Init();
		szName.Append("Tree");
		szName.Append((uint32)(1000 + i * 7919));
		AssertSize(TEST_OBJECTS_THREADS_TREE_NODES + (1 << TEST_OBJECTS_THREADS_TREE_DEPTH), TestObjectsThreadsCountTree(szName.Text()));  //Each leaf reaches the shared node too.
		szName.Kill();
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	gcObjects.DisableValidation();

	ORoot()->RemoveAll();
	AssertInt(TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES, giTestThreadNodesFreed);
	pShared = NULL;
	AssertInt(TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_TREE_NODES + 1, giTestThreadNodesFreed);
	AssertSize(uiUnknowns - 1, gcUnknowns.NumElements());
	TestObjectsThreadsEnd(uiObjects - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Workers' trees adopted into a main object system with a database are
// saved by its flush like any of its objects, and load again: evicted,
// each tree is found by its name with every node.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkersAdoptStored(void)
{
	Ptr<CTestThreadNode>	pShared;
	CChars					szName;
	size					uiObjects;
	size					i;

	TestObjectsThreadsBeginStored();
	pShared = OPNMalloc<CTestThreadNode>("Shared");
	ORoot()->Add(pShared);
	AssertTrue(ObjectsLocking(true));

	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerAdopts, NULL, NULL, &pShared, NULL));
	gbTestObjectsThreadsWorkers = false;
	pShared = NULL;
	ObjectsCollect();
	AssertTrue(ObjectsLocking(false));

	uiObjects = gcObjects.NumMemoryIndexes();
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		szName.Init();
		szName.Append("Tree");
		szName.Append((uint32)(1000 + i * 7919));
		AssertSize(TEST_OBJECTS_THREADS_TREE_NODES + (1 << TEST_OBJECTS_THREADS_TREE_DEPTH), TestObjectsThreadsCountTree(szName.Text()));
		szName.Kill();
	}
	AssertLong((int64)uiObjects, gcObjects.NumMemoryIndexes());
	TestObjectsThreadsEndStored();
}


//A worker's list of main objects and of a node of its own that points at another, adopted while the worker holds it.
static void TestObjectsThreadsWorkerAdoptsHolder(void* pvSteps)
{
	STestObjectsSteps*		psSteps;

	psSteps = (STestObjectsSteps*)pvSteps;
	psSteps->bRegistered = ObjectsWorkerInit();
	{
		Ptr<CArrayObject>		pList;
		Ptr<CTestThreadNode>	pNode;

		pList = OPMalloc<CArrayObject>();
		pNode = OPMalloc<CTestThreadNode>();
		pNode->mpNext = psSteps->apcNodes[0];
		pList->Add(pNode);
		pNode = psSteps->apcNodes[2];
		pList->Add(pNode);
		pNode = psSteps->apcNodes[3];
		pList->Add(pNode);
		pNode = NULL;
		AtomicStore(&psSteps->iDone, 1);

		TestObjectsStepWait(psSteps, 2);
		psSteps->bLoaded = ObjectsAdopt(pList);
		AtomicStore(&psSteps->iDone, 2);

		TestObjectsStepWait(psSteps, 3);
	}
	psSteps->bUnregistered = ObjectsThreadKill();
	AtomicStore(&psSteps->iDone, 3);
}


//Nothing is wrong with the main object system, as its validation says it.
static void TestObjectsThreadsAssertConsistent(void)
{
	CMemoryFile		cLog;
	SLogConfig		sLogConfig;
	char			szLog[2048];

	StartCapturingLog(&cLog, &sLogConfig);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	gcObjects.DisableValidation();
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertString("", szLog);
}


//////////////////////////////////////////////////////////////////////////
//
// Main objects that only a worker's object and collection hold are known
// held from the stack through them, and valid while they are.  Adopting
// those makes them the heap froms of objects newer than what they hold:
// neither the main objects, nor what was known held through them, are known
// held then, but for one main holds itself.  All are still held, and are
// freed once the worker lets go.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAdoptedKnownHeld(void)
{
	STestObjectsSteps		sSteps;
	Ptr<CTestThreadNode>	pPointedAt;
	Ptr<CTestThreadNode>	pListed;
	Ptr<CTestThreadNode>	pKept;
	size					uiObjects;
	size					i;

	TestObjectsThreadsBegin();
	ORoot();
	uiObjects = gcObjects.NumMemoryIndexes();
	pPointedAt = OPMalloc<CTestThreadNode>();
	pPointedAt->mpNext = OPMalloc<CTestThreadNode>();
	pListed = OPMalloc<CTestThreadNode>();
	pKept = OPMalloc<CTestThreadNode>();
	sSteps.apcNodes[0] = &pPointedAt;
	sSteps.apcNodes[1] = &pPointedAt->mpNext;
	sSteps.apcNodes[2] = &pListed;
	sSteps.apcNodes[3] = &pKept;
	sSteps.iAsked = 0;
	sSteps.iDone = 0;
	sSteps.bLoaded = false;
	sSteps.cThread.Init();
	sSteps.cThread.Start(TestObjectsThreadsWorkerAdoptsHolder, &sSteps, TEST_OBJECTS_THREAD_STACK);
	TestObjectsStep(&sSteps, 1);
	AssertTrue(sSteps.bRegistered);

	pPointedAt = NULL;
	pListed = NULL;
	for (i = 0; i < 4; i++)
	{
		AssertTrue(sSteps.apcNodes[i]->IsKnownHeldFromStack());
	}
	TestObjectsThreadsAssertConsistent();

	TestObjectsStep(&sSteps, 2);
	AssertTrue(sSteps.bLoaded);
	for (i = 0; i < 3; i++)
	{
		AssertFalse(sSteps.apcNodes[i]->IsKnownHeldFromStack());
		AssertTrue(sSteps.apcNodes[i]->IsLive());
	}
	AssertTrue(pKept->IsKnownHeldFromStack());
	TestObjectsThreadsAssertConsistent();
	AssertInt(0, giTestThreadNodesFreed);

	TestObjectsStep(&sSteps, 3);
	sSteps.cThread.Join();
	sSteps.cThread.Kill();
	AssertTrue(sSteps.bUnregistered);
	ObjectsCollect();
	AssertInt(4, giTestThreadNodesFreed);
	AssertTrue(pKept->IsLive());
	pKept = NULL;
	AssertInt(5, giTestThreadNodesFreed);
	TestObjectsThreadsEnd(uiObjects);
}


//A graph with a name the main object system has already is refused whole: it stays the worker's, and is freed with it.
static void TestObjectsThreadsWorkerAdoptsClash(void* pvThread)
{
	STestObjectsThread*		psThread;
	Ptr<CTestThreadNode>	pTop;

	psThread = (STestObjectsThread*)pvThread;
	pTop = OPMalloc<CTestThreadNode>();
	pTop->mpNext = OPNMalloc<CTestThreadNode>("Shared");
	ORoot()->Add(pTop);
	if (ObjectsAdopt(pTop) || (pTop->GetObjectsThisIn() != ObjectsCurrent()) || (pTop->mpNext->GetObjectsThisIn() != ObjectsCurrent()))
	{
		psThread->iErrors++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A worker's graph with a name the main object system has is refused, and
// said, and nothing of it moves (decision 14).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsWorkerAdoptClash(void)
{
	Ptr<CTestThreadNode>	pShared;
	CMemoryFile				cLog;
	SLogConfig				sLogConfig;
	char					szLog[1024];
	size					uiObjects;

	TestObjectsThreadsBegin();
	pShared = OPNMalloc<CTestThreadNode>("Shared");
	ORoot()->Add(pShared);
	pShared = NULL;
	uiObjects = gcObjects.NumMemoryIndexes();

	StartCapturingLog(&cLog, &sLogConfig);
	gbTestObjectsThreadsWorkers = true;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsWorkerAdoptsClash, NULL, NULL, NULL, NULL));
	gbTestObjectsThreadsWorkers = false;
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
	AssertNotNull(strstr(szLog, "Cannot adopt a graph with an object named [Shared]"));

	AssertInt(TEST_OBJECTS_THREADS * 2, giTestThreadNodesFreed);
	TestObjectsThreadsEnd(uiObjects);
}


static CTestThreadCounter*	gapcTestObjectsCounters[TEST_OBJECTS_THREADS / 2][TEST_OBJECTS_THREADS_COUNTERS];
static CTestThreadCounter*	gpcTestObjectsSharedCounter = NULL;


//Each counter of the thread's pair one more, the even thread's miCount and the odd one's miOther: two threads marking
//one object dirty at once, each field its thread's own.  And the shared counter one more for each, under the test's
//mutex.
static void TestObjectsThreadsAssignCounters(void* pvThread)
{
	STestObjectsThread*		psThread;
	CTestThreadCounter*		pcCounter;
	size					uiThread;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	uiThread = (psThread->uiSeed - 1000) / 7919;
	for (i = 0; i < TEST_OBJECTS_THREADS_COUNTERS; i++)
	{
		pcCounter = gapcTestObjectsCounters[uiThread / 2][i];
		if (uiThread % 2 == 0)
		{
			pcCounter->miCount = pcCounter->miCount + 1;
		}
		else
		{
			pcCounter->miOther = pcCounter->miOther + 1;
		}

		psThread->pcMutex->Lock();
		gpcTestObjectsSharedCounter->miCount = gpcTestObjectsSharedCounter->miCount + 1;
		psThread->pcMutex->Unlock();
	}
}


//The home thread's while the others assign: every counter's flags written by a writer, over and over.
static void TestObjectsThreadsWriteCounterFlags(void)
{
	size	i;
	size	j;

	for (i = 0; i < TEST_OBJECTS_THREADS / 2; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
		{
			gapcTestObjectsCounters[i][j]->SetStored(true);
			gapcTestObjectsCounters[i][j]->SetStored(false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Threads in pairs assign primitives of objects of their pair's, each
// thread a field of its own, and one object's under the test's mutex,
// while the home thread's writers write the same objects' flags: each
// assignment marks its object dirty as a reader, by an atomic OR, and
// no mark is lost.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAssignWhileWritten(void)
{
	CMutex	cMutex;
	size	uiObjects;
	size	uiRound;
	size	uiNotDirty;
	size	uiWrong;
	size	i;
	size	j;

	TestObjectsThreadsBegin();
	{
		Ptr<CTestThreadCounter>	pCounter;

		for (i = 0; i < TEST_OBJECTS_THREADS / 2; i++)
		{
			for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
			{
				pCounter = OPMalloc<CTestThreadCounter>();
				ORoot()->Add(pCounter);
				gapcTestObjectsCounters[i][j] = &pCounter;
			}
		}
		pCounter = OPMalloc<CTestThreadCounter>();
		ORoot()->Add(pCounter);
		gpcTestObjectsSharedCounter = &pCounter;
	}
	uiObjects = gcObjects.NumMemoryIndexes();
	cMutex.Init();

	gfTestObjectsThreadsWaiting = TestObjectsThreadsWriteCounterFlags;
	for (uiRound = 1; uiRound <= TEST_OBJECTS_THREADS_ASSIGNS; uiRound++)
	{
		for (i = 0; i < TEST_OBJECTS_THREADS / 2; i++)
		{
			for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
			{
				gapcTestObjectsCounters[i][j]->SetDirty(false);
			}
		}
		gpcTestObjectsSharedCounter->SetDirty(false);

		AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsAssignCounters, NULL, &cMutex, NULL, NULL));

		uiNotDirty = 0;
		uiWrong = 0;
		for (i = 0; i < TEST_OBJECTS_THREADS / 2; i++)
		{
			for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
			{
				uiNotDirty += gapcTestObjectsCounters[i][j]->IsDirty() ? 0 : 1;
				uiWrong += (gapcTestObjectsCounters[i][j]->miCount == (int32)uiRound) ? 0 : 1;
				uiWrong += (gapcTestObjectsCounters[i][j]->miOther == (int32)uiRound) ? 0 : 1;
			}
		}
		AssertSize(0, uiNotDirty);
		AssertSize(0, uiWrong);
		AssertTrue(gpcTestObjectsSharedCounter->IsDirty());
		AssertInt((int32)(uiRound * TEST_OBJECTS_THREADS * TEST_OBJECTS_THREADS_COUNTERS), gpcTestObjectsSharedCounter->miCount);
	}
	gfTestObjectsThreadsWaiting = NULL;

	cMutex.Kill();
	TestObjectsThreadsEnd(uiObjects);
}


#define TEST_OBJECTS_THREADS_LOCKED_ROUNDS	100


static CTestThreadLocked*	gapcTestObjectsLocked[TEST_OBJECTS_THREADS][TEST_OBJECTS_THREADS_COUNTERS];


//Each of the thread's own objects one more, round after round, each assignment under the object's fields lock.
static void TestObjectsThreadsAssignLocked(void* pvThread)
{
	STestObjectsThread*		psThread;
	CTestThreadLocked*		pcLocked;
	size					uiThread;
	size					uiRound;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	uiThread = (psThread->uiSeed - 1000) / 7919;
	for (uiRound = 0; uiRound < TEST_OBJECTS_THREADS_LOCKED_ROUNDS; uiRound++)
	{
		for (i = 0; i < TEST_OBJECTS_THREADS_COUNTERS; i++)
		{
			pcLocked = gapcTestObjectsLocked[uiThread][i];
			pcLocked->mcFieldsLock.Lock();
			pcLocked->miValue = pcLocked->miValue + 1;
			pcLocked->mcFieldsLock.Unlock();
		}
		ThreadYield();
	}
}


//The home thread's while the others assign: everything flushed, over and over.
static void TestObjectsThreadsFlushAll(void)
{
	ObjectsFlush();
}


static void TestObjectsThreadsLockedName(char* szName, size uiThread, size uiObject)
{
	CChars	sz;

	sz.Init("Locked ");
	sz.Append((uint32)uiThread);
	sz.Append(" ");
	sz.Append((uint32)uiObject);
	StrCpySafe(szName, sz.Text(), 64);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Threads assign stored objects' primitives under each object's fields
// lock while the home thread flushes them over and over, each save holding
// the same lock while it reads them.  Marking an object dirty never waits
// for the object system's lock, so a thread in the fields lock is never
// kept by a flush waiting for it: when marking took that lock, this
// stopped for good.  And no assignment is lost: a save clears the dirty
// flag before it reads the fields, so the last value of every field is
// the one in the database, loaded again.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAssignUnderFieldsLock(void)
{
	char		szName[64];
	size		uiWrong;
	size		uiDirty;
	size		i;
	size		j;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pLocked;

		for (i = 0; i < TEST_OBJECTS_THREADS; i++)
		{
			for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
			{
				TestObjectsThreadsLockedName(szName, i, j);
				pLocked = OPNMalloc<CTestThreadLocked>(szName);
				ORoot()->Add(pLocked);
				gapcTestObjectsLocked[i][j] = &pLocked;
			}
		}
	}
	AssertTrue(ObjectsFlush());
	AtomicStore(&giTestObjectsLockedSaves, 0);

	AssertTrue(ObjectsLocking(true));
	gfTestObjectsThreadsWaiting = TestObjectsThreadsFlushAll;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsAssignLocked, NULL, NULL, NULL, NULL));
	gfTestObjectsThreadsWaiting = NULL;
	AssertTrue(AtomicLoad(&giTestObjectsLockedSaves) > 0);
	AssertTrue(ObjectsFlush());
	AssertTrue(ObjectsLocking(false));

	uiWrong = 0;
	uiDirty = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
		{
			uiWrong += (gapcTestObjectsLocked[i][j]->miValue == TEST_OBJECTS_THREADS_LOCKED_ROUNDS) ? 0 : 1;
			uiDirty += gapcTestObjectsLocked[i][j]->IsDirty() ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);
	AssertSize(0, uiDirty);

	//What was saved is the last of every field.
	AssertTrue(gcObjects.UnloadAll());
	uiWrong = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
		{
			Ptr<CTestThreadLocked>	pLocked;

			TestObjectsThreadsLockedName(szName, i, j);
			pLocked = gcObjects.Get<CTestThreadLocked>(szName);
			uiWrong += (pLocked.IsNotNull() && (pLocked->miValue == TEST_OBJECTS_THREADS_LOCKED_ROUNDS)) ? 0 : 1;
		}
	}
	AssertSize(0, uiWrong);

	TestObjectsThreadsEndStored();
}


//////////////////////////////////////////////////////////////////////////
//
// An assignment that lands after a save has read an object's fields, and
// before the save has finished, isn't lost: the save cleared the dirty
// flag before it read them, so the assignment marks the object again and
// the next flush saves it.  The object's Save makes the assignment, at
// that point, every time.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAssignWhileSaved(void)
{
	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadBumped>();
	{
		Ptr<CTestThreadBumped>	pBumped;

		pBumped = OPNMalloc<CTestThreadBumped>("Bumped");
		ORoot()->Add(pBumped);
		pBumped->miValue = 4;
		AssertTrue(ObjectsFlush());
		AssertFalse(pBumped->IsDirty());

		pBumped->mbBump = true;
		pBumped->miValue = 5;
		AssertTrue(pBumped->Flush());
		AssertInt(6, pBumped->miValue);
		AssertTrue(pBumped->IsDirty());
		AssertTrue(ObjectsFlush());
		AssertFalse(pBumped->IsDirty());

		pBumped->mbBump = true;
		pBumped->miValue = 10;
		AssertTrue(ObjectsFlush());
		AssertTrue(pBumped->IsDirty());
		AssertTrue(ObjectsFlush());
	}
	AssertTrue(gcObjects.UnloadAll());
	{
		Ptr<CTestThreadBumped>	pBumped;

		pBumped = gcObjects.Get<CTestThreadBumped>("Bumped");
		AssertTrue(pBumped.IsNotNull());
		AssertInt(11, pBumped->miValue);
	}
	TestObjectsThreadsEndStored();
}


static int32	giTestObjectsFlagsWriting = 0;	//The writer thread is to go on writing the flags.


//Writes one object's stored flag over and over, a writer each time, while the home thread marks it dirty.
static void TestObjectsThreadsWriteStored(void* pvThread)
{
	STestObjectsThread*		psThread;
	bool					bStored;

	psThread = (STestObjectsThread*)pvThread;
	psThread->bRegistered = ObjectsThreadInit();
	AtomicStore(psThread->piStarted, 1);
	bStored = false;
	while (AtomicLoad(&giTestObjectsFlagsWriting) != 0)
	{
		bStored = !bStored;
		psThread->pcShared->SetStored(bStored);
	}
	psThread->pcShared->SetStored(false);
	psThread->bUnregistered = ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A dirty mark, made without the lock, is never undone by a writer
// changing another of the object's flags at the same time: each change to
// the flags is one read-modify-write.  The home thread cleans the object,
// marks it, and then looks with the lock held, so after any writer's
// change that was under way.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsDirtyAgainstWriter(void)
{
	STestObjectsThread		sThread;
	CTestThreadNode*		pcNode;
	int32					iStarted;
	size					uiObjects;
	int32					iLost;
	int32					i;  //Not a size: its 200,000 rounds are past a 16-bit size's (BASELIB_SIZE16), which never got there.

	TestObjectsThreadsBegin();
	{
		Ptr<CTestThreadNode>	pNode;

		pNode = OPMalloc<CTestThreadNode>();
		ORoot()->Add(pNode);
		pcNode = &pNode;
	}
	uiObjects = gcObjects.NumMemoryIndexes();

	iStarted = 0;
	sThread.piStarted = &iStarted;
	sThread.pcShared = pcNode;
	sThread.bRegistered = false;
	sThread.bUnregistered = false;
	AtomicStore(&giTestObjectsFlagsWriting, 1);
	sThread.cThread.Init();
	sThread.cThread.Start(TestObjectsThreadsWriteStored, &sThread, TEST_OBJECTS_THREAD_STACK);
	while (AtomicLoad(&iStarted) == 0)
	{
		ThreadYield();
	}

	iLost = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS_DIRTY_ROUNDS; i++)
	{
		pcNode->SetDirty(false);
		pcNode->SetDirty(true);
		ObjectsLock();
		iLost += pcNode->IsDirty() ? 0 : 1;
		ObjectsUnlock();
	}
	AtomicStore(&giTestObjectsFlagsWriting, 0);
	sThread.cThread.Join();
	sThread.cThread.Kill();

	AssertTrue(sThread.bRegistered);
	AssertTrue(sThread.bUnregistered);
	AssertInt(0, iLost);
	TestObjectsThreadsEnd(uiObjects);
}


//A thread that isn't registered assigns a primitive: no way in, so nothing to tell it.
static void TestObjectsThreadsUnregisteredAssigns(void* pvCounter)
{
	CTestThreadCounter*		pcCounter;

	pcCounter = (CTestThreadCounter*)pvCounter;
	pcCounter->miCount = 5;
}


//////////////////////////////////////////////////////////////////////////
//
// Assigning a primitive isn't a way into the object system, so a thread that
// isn't registered may do it with the locking on, and isn't told: the object
// is marked dirty all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsAssignUnregistered(void)
{
	CNativeThread			cThread;
	CTestThreadCounter*		pcCounter;
	size					uiObjects;
	size					uiErrors;

	TestObjectsThreadsBegin();
	{
		Ptr<CTestThreadCounter>	pCounter;

		pCounter = OPMalloc<CTestThreadCounter>();
		ORoot()->Add(pCounter);
		pcCounter = &pCounter;
	}
	uiObjects = gcObjects.NumMemoryIndexes();
	pcCounter->SetDirty(false);
	uiErrors = ObjectsNumThreadErrors();

	cThread.Init();
	cThread.Start(TestObjectsThreadsUnregisteredAssigns, pcCounter, TEST_OBJECTS_THREAD_STACK);
	cThread.Join();
	cThread.Kill();

	AssertSize(uiErrors, ObjectsNumThreadErrors());
	AssertTrue(pcCounter->IsDirty());
	AssertInt(5, pcCounter->miCount);
	TestObjectsThreadsEnd(uiObjects);
}


//Each of the thread's own objects, under its fields lock, round after round: one more, pointed at another of the
//thread's objects, and that pointer copied and dropped.  Pointing and copying come into the object system.
static void TestObjectsThreadsPointLocked(void* pvThread)
{
	STestObjectsThread*		psThread;
	CTestThreadLocked*		pcLocked;
	size					uiThread;
	size					uiRound;
	size					i;

	psThread = (STestObjectsThread*)pvThread;
	uiThread = (psThread->uiSeed - 1000) / 7919;
	for (uiRound = 0; uiRound < TEST_OBJECTS_THREADS_LOCKED_ROUNDS; uiRound++)
	{
		for (i = 0; i < TEST_OBJECTS_THREADS_COUNTERS; i++)
		{
			pcLocked = gapcTestObjectsLocked[uiThread][i];
			pcLocked->mcFieldsLock.Lock();
			pcLocked->miValue = pcLocked->miValue + 1;
			pcLocked->mpOther = gapcTestObjectsLocked[uiThread][(i + uiRound + 1) % TEST_OBJECTS_THREADS_COUNTERS];
			{
				Ptr<CTestThreadLocked>	pOther;

				pOther = pcLocked->mpOther;
				if (pOther.IsNull())
				{
					psThread->iErrors++;
				}
			}
			pcLocked->mcFieldsLock.Unlock();
		}
		ThreadYield();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Threads hold their objects' fields locks and, under them, assign their
// primitives, point their pointers and copy them, while the home thread
// flushes over and over.  A flush takes each object's fields lock before
// the object system's lock, the order the threads take them in, so the
// two never wait for each other: before they took them in one order this
// stopped for good.  Every object loaded again has the last value and
// pointer it was given.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsPointUnderFieldsLock(void)
{
	OIndex		aoiExpected[TEST_OBJECTS_THREADS][TEST_OBJECTS_THREADS_COUNTERS];
	char		szName[64];
	size		uiWrong;
	size		uiDirty;
	size		i;
	size		j;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pLocked;

		for (i = 0; i < TEST_OBJECTS_THREADS; i++)
		{
			for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
			{
				TestObjectsThreadsLockedName(szName, i, j);
				pLocked = OPNMalloc<CTestThreadLocked>(szName);
				ORoot()->Add(pLocked);
				gapcTestObjectsLocked[i][j] = &pLocked;
			}
		}
	}
	AssertTrue(ObjectsFlush());
	AtomicStore(&giTestObjectsLockedSaves, 0);

	AssertTrue(ObjectsLocking(true));
	gfTestObjectsThreadsWaiting = TestObjectsThreadsFlushAll;
	AssertInt(0, TestObjectsRunThreads(TestObjectsThreadsPointLocked, NULL, NULL, NULL, NULL));
	gfTestObjectsThreadsWaiting = NULL;
	AssertTrue(AtomicLoad(&giTestObjectsLockedSaves) > 0);
	AssertTrue(ObjectsFlush());
	AssertTrue(ObjectsLocking(false));

	uiWrong = 0;
	uiDirty = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
		{
			aoiExpected[i][j] = gapcTestObjectsLocked[i][(j + TEST_OBJECTS_THREADS_LOCKED_ROUNDS) % TEST_OBJECTS_THREADS_COUNTERS]->GetIndex();
			uiWrong += (gapcTestObjectsLocked[i][j]->miValue == TEST_OBJECTS_THREADS_LOCKED_ROUNDS) ? 0 : 1;
			uiWrong += (gapcTestObjectsLocked[i][j]->mpOther.GetIndex() == aoiExpected[i][j]) ? 0 : 1;
			uiDirty += gapcTestObjectsLocked[i][j]->IsDirty() ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);
	AssertSize(0, uiDirty);

	AssertTrue(gcObjects.UnloadAll());
	uiWrong = 0;
	for (i = 0; i < TEST_OBJECTS_THREADS; i++)
	{
		for (j = 0; j < TEST_OBJECTS_THREADS_COUNTERS; j++)
		{
			Ptr<CTestThreadLocked>	pLocked;

			TestObjectsThreadsLockedName(szName, i, j);
			pLocked = gcObjects.Get<CTestThreadLocked>(szName);
			uiWrong += (pLocked.IsNotNull() && (pLocked->miValue == TEST_OBJECTS_THREADS_LOCKED_ROUNDS) && (pLocked->mpOther.GetIndex() == aoiExpected[i][j])) ? 0 : 1;
		}
	}
	AssertSize(0, uiWrong);

	TestObjectsThreadsEndStored();
}


//One thread of a test below: takes an object's fields lock and, under it, does what its test has it do.
struct STestObjectsLockHolder
{
	CNativeThread			cThread;
	CTestThreadLocked*		pcLocked;		//Whose fields lock it takes.
	int32					iStep;			//Where the thread and the test have got to.
	bool					bRegistered;
	bool					bUnregistered;
	bool					bTimedOut;		//It waited for the test longer than it should ever need to.
};


static void TestObjectsLockHolderStart(STestObjectsLockHolder* psHolder, CTestThreadLocked* pcLocked, NativeThreadFunction fRun)
{
	psHolder->pcLocked = pcLocked;
	psHolder->iStep = 0;
	psHolder->bRegistered = false;
	psHolder->bUnregistered = false;
	psHolder->bTimedOut = false;
	psHolder->cThread.Init();
	psHolder->cThread.Start(fRun, psHolder, TEST_OBJECTS_THREAD_STACK);
}


static void TestObjectsLockHolderWaitFor(STestObjectsLockHolder* psHolder, int32 iStep)
{
	while (AtomicLoad(&psHolder->iStep) < iStep)
	{
		ThreadYield();
	}
}


static void TestObjectsLockHolderEnd(STestObjectsLockHolder* psHolder)
{
	psHolder->cThread.Join();
	psHolder->cThread.Kill();
}


//Takes the object's lock with the only Ptr to it but the root's; when the flush has gathered it and is at its lock,
//takes it out of the root and lets go of it, so that the flush's is the last thing holding it.
static void TestObjectsThreadsDropGathered(void* pvHolder)
{
	STestObjectsLockHolder*		psHolder;
	CTestThreadLocked*			pcLocked;

	psHolder = (STestObjectsLockHolder*)pvHolder;
	psHolder->bRegistered = ObjectsThreadInit();
	pcLocked = psHolder->pcLocked;
	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = pcLocked;
		pcLocked->mcFieldsLock.Lock();
		pLocked->miValue = 8;
		AtomicStore(&psHolder->iStep, 1);
		while (AtomicLoad(&giTestObjectsLockedAsked) == 0)
		{
			ThreadYield();
		}
		ThreadSleep(20);
		ORoot()->Remove(pLocked);
		pLocked = NULL;
	}
	pcLocked->mcFieldsLock.Unlock();
	psHolder->bUnregistered = ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A flush holds each object it gathered: an object whose last other
// holder lets go of it while the flush waits for its fields lock is
// saved, with what was assigned, and then freed, once, on the home
// thread.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFlushHoldsGathered(void)
{
	STestObjectsLockHolder		sHolder;
	CTestThreadLocked*			pcLocked;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = OPNMalloc<CTestThreadLocked>("Gathered");
		pLocked->miValue = 7;
		ORoot()->Add(pLocked);
		pcLocked = &pLocked;
	}
	AssertTrue(ObjectsFlush());
	AtomicStore(&giTestObjectsLockedSaves, 0);
	AtomicStore(&giTestObjectsLockedFrees, 0);
	AtomicStore(&giTestObjectsLockedAsked, 0);

	AssertTrue(ObjectsLocking(true));
	TestObjectsLockHolderStart(&sHolder, pcLocked, TestObjectsThreadsDropGathered);
	TestObjectsLockHolderWaitFor(&sHolder, 1);
	AssertTrue(ObjectsFlush());
	TestObjectsLockHolderEnd(&sHolder);
	AssertTrue(sHolder.bRegistered);
	AssertTrue(sHolder.bUnregistered);
	ObjectsCollect();
	AssertInt(1, AtomicLoad(&giTestObjectsLockedSaves));
	AssertInt(1, AtomicLoad(&giTestObjectsLockedFrees));
	AssertInt(0, giTestThreadNodesFreedOffHome);
	AssertTrue(ObjectsLocking(false));

	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = gcObjects.Get<CTestThreadLocked>("Gathered");
		AssertTrue(pLocked.IsNotNull());
		AssertInt(8, pLocked->miValue);
		ORoot()->Add(pLocked);
	}
	TestObjectsThreadsEndStored();
}


//Holds an object's fields lock until the test says, or for three seconds.
static void TestObjectsThreadsHoldLock(void* pvHolder)
{
	STestObjectsLockHolder*		psHolder;
	int							i;

	psHolder = (STestObjectsLockHolder*)pvHolder;
	psHolder->bRegistered = ObjectsThreadInit();
	psHolder->pcLocked->mcFieldsLock.Lock();
	AtomicStore(&psHolder->iStep, 1);
	for (i = 0; AtomicLoad(&psHolder->iStep) < 2; i++)
	{
		if (i == 3000)
		{
			psHolder->bTimedOut = true;
			break;
		}
		ThreadSleep(1);
	}
	psHolder->pcLocked->mcFieldsLock.Unlock();
	psHolder->bUnregistered = ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A dirty stored object freed is saved as it is freed, inside the object
// system's lock, taking its own fields lock after it: no other thread
// holds that, as none holds the object, so the save doesn't wait for the
// thread that holds another object's (a lock per object).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFreeSavesUnderOwnLock(void)
{
	STestObjectsLockHolder		sHolder;
	CTestThreadLocked*			pcBusy;
	size						uiErrors;

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = OPNMalloc<CTestThreadLocked>("Busy");
		ORoot()->Add(pLocked);
		pcBusy = &pLocked;
		pLocked = OPNMalloc<CTestThreadLocked>("Freed");
		ORoot()->Add(pLocked);
	}
	AssertTrue(ObjectsFlush());
	AtomicStore(&giTestObjectsLockedSaves, 0);
	AtomicStore(&giTestObjectsLockedFrees, 0);

	AssertTrue(ObjectsLocking(true));
	uiErrors = ObjectsNumThreadErrors();
	TestObjectsLockHolderStart(&sHolder, pcBusy, TestObjectsThreadsHoldLock);
	TestObjectsLockHolderWaitFor(&sHolder, 1);
	{
		Ptr<CTestThreadLocked>	pFreed;

		pFreed = gcObjects.Get<CTestThreadLocked>("Freed");
		pFreed->miValue = 9;
		ORoot()->Remove(pFreed);
	}
	AssertInt(1, AtomicLoad(&giTestObjectsLockedSaves));
	AssertInt(1, AtomicLoad(&giTestObjectsLockedFrees));
	AssertSize(uiErrors, ObjectsNumThreadErrors());
	AtomicStore(&sHolder.iStep, 2);
	TestObjectsLockHolderEnd(&sHolder);
	AssertTrue(sHolder.bRegistered);
	AssertTrue(sHolder.bUnregistered);
	AssertFalse(sHolder.bTimedOut);
	AssertTrue(ObjectsLocking(false));

	{
		Ptr<CTestThreadLocked>	pFreed;

		pFreed = gcObjects.Get<CTestThreadLocked>("Freed");
		AssertTrue(pFreed.IsNotNull());
		AssertInt(9, pFreed->miValue);
		ORoot()->Add(pFreed);
	}
	TestObjectsThreadsEndStored();
}


//////////////////////////////////////////////////////////////////////////
//
// The objects a destroy changes (they pointed at the destroyed) are left
// dirty, for the next flush to save, not saved inside the destroy, which
// would wait for their fields locks with the object system's lock held.
// Saved, they load without the pointer.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsDestroyLeavesChanged(void)
{
	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pHolder;
		Ptr<CTestThreadLocked>	pDoomed;

		pHolder = OPNMalloc<CTestThreadLocked>("Holder");
		pDoomed = OPNMalloc<CTestThreadLocked>("Doomed");
		pHolder->mpOther = pDoomed;
		ORoot()->Add(pHolder);
	}
	AssertTrue(ObjectsFlush());
	AssertTrue(gcObjects.UnloadAll());

	{
		Ptr<CTestThreadLocked>	pHolder;
		Ptr<CTestThreadLocked>	pDoomed;

		pHolder = gcObjects.Get<CTestThreadLocked>("Holder");
		pDoomed = pHolder->mpOther;
		AssertTrue(pDoomed.IsNotNull());
		AssertFalse(pHolder->IsDirty());
		AtomicStore(&giTestObjectsLockedSaves, 0);
		AssertTrue(pDoomed->Destroy());
		AssertTrue(pHolder->mpOther.IsNull());
		AssertTrue(pHolder->IsDirty());
		AssertInt(0, AtomicLoad(&giTestObjectsLockedSaves));
		AssertTrue(ObjectsFlush());
		AssertFalse(pHolder->IsDirty());
		AssertInt(1, AtomicLoad(&giTestObjectsLockedSaves));
	}
	AssertTrue(gcObjects.UnloadAll());

	{
		Ptr<CTestThreadLocked>	pHolder;
		Ptr<CTestThreadLocked>	pDoomed;

		pHolder = gcObjects.Get<CTestThreadLocked>("Holder");
		AssertTrue(pHolder.IsNotNull());
		AssertTrue(pHolder->mpOther.IsNull());
		pDoomed = gcObjects.Get<CTestThreadLocked>("Doomed");
		AssertTrue(pDoomed.IsNull());
	}
	TestObjectsThreadsEndStored();
}


//Holds an object's fields lock for a fifth of a second, from when the test says.
static void TestObjectsThreadsHoldLockBriefly(void* pvHolder)
{
	STestObjectsLockHolder*		psHolder;

	psHolder = (STestObjectsLockHolder*)pvHolder;
	psHolder->pcLocked->mcFieldsLock.Lock();
	AtomicStore(&psHolder->iStep, 1);
	ThreadSleep(200);
	psHolder->pcLocked->mcFieldsLock.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A thread holding an object's fields lock may come into the object
// system: a flush takes the lock first.  What a Debug build says
// something of is a save inside the object system's lock that finds the
// fields lock held by another thread: that thread, coming in, would wait
// for the save as the save waits for it.  The save waits all the same.
// Last of the tests: the error it makes is counted for good
// (ObjectsNumThreadErrors).
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreadsFieldsLockSaveWaits(void)
{
	STestObjectsLockHolder	sHolder;
	CTestThreadLocked*		pcLocked;
	size					uiErrors;
	CMemoryFile				cLog;
	SLogConfig				sLogConfig;
	char					szLog[4096];

	TestObjectsThreadsBeginStored();
	gcObjects.AddConstructor<CTestThreadLocked>();
	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = OPNMalloc<CTestThreadLocked>("Locked");
		ORoot()->Add(pLocked);
		pcLocked = &pLocked;
	}
	AssertTrue(ObjectsFlush());
	AssertTrue(ObjectsLocking(true));
	uiErrors = ObjectsNumThreadErrors();

	StartCapturingLog(&cLog, &sLogConfig);
	pcLocked->mcFieldsLock.Lock();
	pcLocked->miValue = 3;
	{
		Ptr<CTestThreadLocked>	pCopy;
		Ptr<CTestThreadNode>	pNode;

		pCopy = pcLocked;
		pNode = OPMalloc<CTestThreadNode>();
		pCopy->mpOther = pcLocked;
		pCopy->mpOther = NULL;
		AssertTrue(pCopy->Flush());
	}
	pcLocked->mcFieldsLock.Unlock();
	AssertSize(uiErrors, ObjectsNumThreadErrors());

	pcLocked->miValue = 4;
	TestObjectsLockHolderStart(&sHolder, pcLocked, TestObjectsThreadsHoldLockBriefly);
	TestObjectsLockHolderWaitFor(&sHolder, 1);
	ObjectsLock();
	AssertTrue(pcLocked->Flush());
	ObjectsUnlock();
	TestObjectsLockHolderEnd(&sHolder);
	StopCapturingLog(&cLog, &sLogConfig, szLog, sizeof(szLog));
#ifdef OBJECTS_THREAD_CHECKS
	AssertSize(uiErrors + 1, ObjectsNumThreadErrors());
	AssertNotNull(strstr(szLog, "A save inside the object system's lock is waiting for an object's CObjectsFieldsLock another thread holds"));
#else
	AssertSize(uiErrors, ObjectsNumThreadErrors());
	AssertNull(strstr(szLog, "CObjectsFieldsLock"));
#endif // OBJECTS_THREAD_CHECKS
	AssertFalse(pcLocked->IsDirty());
	AssertTrue(ObjectsLocking(false));

	//TestObjectsThreadsEndStored asserts no thread errors at all; this test made one on purpose.
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(gcObjects.UnloadAll());
	{
		Ptr<CTestThreadLocked>	pLocked;

		pLocked = gcObjects.Get<CTestThreadLocked>("Locked");
		AssertInt(4, pLocked->miValue);
	}
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(gpcTestObjectsDatabase->Close());
	SafeKill(gpcTestObjectsDatabase);
	SafeKill(gpcTestObjectsSequence);
	{
		CFileUtil	cFileUtil;

		cFileUtil.RemoveDir(TEST_OBJECTS_THREADS_DIRECTORY);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsThreads(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();
	DataOrderersInit();

	TestObjectsThreadsRegistration();
	TestObjectsThreadsRootTransient();
	TestObjectsThreadsSharedObject();
	TestObjectsThreadsReadersAndWriter();
	TestObjectsThreadsOwnGraphs();
	TestObjectsThreadsManyWaiting();
	TestObjectsThreadsFreedOnHomeThread();
	TestObjectsThreadsFreedWhileHeld();
	TestObjectsThreadsWeak();
	TestObjectsThreadsCollection();
	TestObjectsThreadsUnknowns();
	TestObjectsThreadsAssignWhileWritten();
	TestObjectsThreadsAssignUnderFieldsLock();
	TestObjectsThreadsPointUnderFieldsLock();
	TestObjectsThreadsFlushHoldsGathered();
	TestObjectsThreadsFreeSavesUnderOwnLock();
	TestObjectsThreadsDestroyLeavesChanged();
	TestObjectsThreadsAssignWhileSaved();
	TestObjectsThreadsDirtyAgainstWriter();
	TestObjectsThreadsAssignUnregistered();
	TestObjectsThreadsStoredObjects();
	TestObjectsThreadsKeptStackFroms();
	TestObjectsThreadsKeptStackFromOfHollow();
	TestObjectsThreadsForwardingHollow();
	TestObjectsThreadsLoadStoredTree();
	TestObjectsThreadsSeeObjectsWhole();
	TestObjectsThreadsLoadUsesOthers();
	TestObjectsThreadsStoredCollections();
	TestObjectsThreadsFlushWhileRead();
	TestObjectsThreadsKillStoredHeld();
	TestObjectsThreadsWorkerValidatesAsMain();
	TestObjectsThreadsWorkerOwnGraphs();
	TestObjectsThreadsWorkerLeftObjects();
	TestObjectsThreadsWorkerHoldsMain();
	TestObjectsThreadsWorkerObjectsPointAtMain();
	TestObjectsThreadsWorkerObjectHoldsMain();
	TestObjectsThreadsWorkerObjectsAreItsOwn();
	TestObjectsThreadsWorkersAdopt();
	TestObjectsThreadsWorkersAdoptStored();
	TestObjectsThreadsAdoptedKnownHeld();
	TestObjectsThreadsWorkerAdoptClash();
	TestObjectsThreadsAssertNoFree();
	TestObjectsThreadsEveryWayIn();
	TestObjectsThreadsFieldsLockSaveWaits();

	DataOrderersKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}


#endif // !__LIBC65__ || __HCP65_THREADS__

