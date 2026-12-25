//The object system's speed isn't measured on the 65C64 or the W65C816, whose compiler is given every test's source.
#ifndef __LIBC65__
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/Timer.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/DataIO.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/GarbageCollector.h"
#include "StandardLib/Integer.h"
#include "StandardLib/Object.h"
#include "StandardLib/Objects.h"
#include "StandardLib/SetObject.h"
#include "StandardLib/String.h"
#include "TestLib/Assert.h"


//How long the object system's everyday operations take.  The test asserts only that each ran and left nothing behind.
//
//To time them: a Release build with OBJECTS_SPEED set to how many times longer to run (100, say).  The nanoseconds
//each operation took are logged.  Take the least of several runs; the machine's other work only ever adds.
//
//To count instructions: a difference of a nanosecond or two between two builds can't be told by the clock (where
//things land in memory moves a 14 ns loop by 2 ns with the same instructions), so small changes to the short
//operations are judged by counting.  Each operation is a function of its own, not inlined, so that callgrind can be
//told to count only inside it:
//
//  valgrind --tool=callgrind --callgrind-out-file=/dev/null --toggle-collect='TestObjectsSpeedStackPointer(*' TestStandardLib
//
//with OBJECTS_SPEED set, and again with it set to twice as much: the difference in the instructions collected,
//divided by the difference in how many times the operation ran (TEST_OBJECTS_SPEED_COUNT each time OBJECTS_SPEED goes
//up by one), is the instructions one operation takes.
//
//The tree loaded from a database and the sets are counted the same way.  Each set function is called once for each
//size of set, so to count one size OBJECTS_SPEED_SET_MEMBERS says which (the only size the sets are then made at).
//Two runs at once mustn't share a directory: the tree is saved in Output.
//
//A checkpoint, everything changed flushed and committed as a game that saves itself every few seconds would, is
//measured over a world of 1,000 objects times OBJECTS_SPEED, one in a hundred of them changed.  Its fsyncs are
//measured only with OBJECTS_SPEED set.  So is deleting garbage with fsyncs, from a store of as many objects that is
//half garbage, with a tenth of the collector's own batch to a commit, all of it and ten times it.
//
//With threads: OBJECTS_SPEED_THREADS set to a number (with OBJECTS_SPEED) switches the object system's locking on
//and registers that many other threads while the operations are timed.  They do nothing but be registered, unless
//OBJECTS_SPEED_THREADS_WORK says what each does over and over until the operations are done: "copy" (a stack Ptr to
//the one node, copied and dropped), "own" (the same, each thread to a node of its own), "malloc" (OPMalloc and
//free), "workermalloc" (the same, each thread a worker with an object system of its own: ObjectsWorkerInit),
//"assign" (an Int32 field of an object of its own set to a new value, so marking it dirty) or "assignshared" (the
//same field of one object all the threads share, under a CMutex of the test's own, as threads.md's contract says).
//What a thread's operation took, on average over the threads, is logged with the rest.  With
//OBJECTS_SPEED_ONLY_COPIES set as well this thread does nothing but copy and drop a stack Ptr meanwhile, so nothing
//writes: what threads that only read cost each other.  With OBJECTS_SPEED_ONLY_THREADS set instead it sleeps for a
//second meanwhile, so the threads' operations are timed against each other alone.


#define TEST_OBJECTS_SPEED_COUNT		2000
#define TEST_OBJECTS_SPEED_TREE_DEPTH	5


class CTestSpeedNode : public CObject
{
CONSTRUCTABLE(CTestSpeedNode)
DESTRUCTABLE(CTestSpeedNode)
public:
	CPointer	mpObject1;
	CPointer	mpObject2;
	CPointer	mpObject3;
	int32		miValue;

	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	NO_INLINE void	Touch(void);
};


class CTestSpeedAssign : public CObject
{
CONSTRUCTABLE(CTestSpeedAssign)
DESTRUCTABLE(CTestSpeedAssign)
public:
	Int32	mi;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


void CTestSpeedAssign::Init(void)
{
	PreInit();
	mi = 0;
	PostInit();
}


void CTestSpeedAssign::Class(void)
{
	M_Int32(mi);
}


void CTestSpeedAssign::Free(void)
{
}


void CTestSpeedNode::Init(void)
{
	PreInit();
	miValue = 0;
	PostInit();
}


void CTestSpeedNode::Class(void)
{
	M_Pointer(mpObject1);
	M_Pointer(mpObject2);
	M_Pointer(mpObject3);
	U_Int32(miValue);
}


void CTestSpeedNode::Free(void)
{
}


void CTestSpeedNode::Touch(void)
{
	miValue++;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times longer than the quick run that is the test: 1 unless OBJECTS_SPEED says.
//
//////////////////////////////////////////////////////////////////////////
static size TestObjectsSpeedScale(void)
{
	char*	szScale;
	int		iScale;

	szScale = getenv("OBJECTS_SPEED");
	iScale = szScale ? atoi(szScale) : 1;
	return (iScale < 1) ? 1 : (size)iScale;
}


//////////////////////////////////////////////////////////////////////////
//
// An operation run on uiCount things took iMicroseconds.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsSpeedLogTime(const char* szWhat, int64 iMicroseconds, size uiCount)
{
	float	fNanoseconds;

	fNanoseconds = (float)iMicroseconds * 1000.0f / (float)uiCount;
	if (getenv("OBJECTS_SPEED"))
	{
		//In tenths, as whole numbers: printing a float needs the number control.
		gcLogger.Info2(szWhat, ": ", IntToString((int)fNanoseconds), ".", IntToString((int)(fNanoseconds * 10.0f) % 10), " ns", NULL);
	}
	AssertTrue(fNanoseconds >= 0.0f);
}


//fOperation run on uiCount things took from iStart until now.
static void TestObjectsSpeedLog(const char* szWhat, int64 iStart, size uiCount)
{
	TestObjectsSpeedLogTime(szWhat, GetDebugMicroseconds() - iStart, uiCount);
}


//////////////////////////////////////////////////////////////////////////
//
// The operations.  Each is given objects that are attached to the root, as objects in use are.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void TestObjectsSpeedStackPointer(Ptr<CTestSpeedNode>& pNode, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		Ptr<CTestSpeedNode> pCopy = pNode;
	}
}


NO_INLINE void TestObjectsSpeedTouch(Ptr<CTestSpeedNode> pNode)
{
	pNode->Touch();
}


NO_INLINE void TestObjectsSpeedPointerByValue(Ptr<CTestSpeedNode>& pNode, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		TestObjectsSpeedTouch(pNode);
	}
}


NO_INLINE void TestObjectsSpeedDereference(Ptr<CTestSpeedNode>& pNode, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		pNode->Touch();
	}
}


NO_INLINE void TestObjectsSpeedField(Ptr<CTestSpeedNode>& pNode, Ptr<CTestSpeedNode>& pFirst, Ptr<CTestSpeedNode>& pSecond, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i += 2)
	{
		pNode->mpObject1 = pFirst;
		pNode->mpObject1 = pSecond;
	}
	pNode->mpObject1 = NULL;
}


//Each assignment a value the field didn't have, so each one marks the object dirty (CBaseObject::SetDirty).
NO_INLINE void TestObjectsSpeedAssign(CTestSpeedAssign* pcAssign, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		pcAssign->mi = (int32)i + 1;
	}
}


NO_INLINE void TestObjectsSpeedAssignShared(CTestSpeedAssign* pcAssign, CMutex* pcMutex, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		pcMutex->Lock();
		pcAssign->mi = pcAssign->mi + 1;
		pcMutex->Unlock();
	}
}


NO_INLINE void TestObjectsSpeedMalloc(size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		Ptr<CTestSpeedNode> pNew = OPMalloc<CTestSpeedNode>();
	}
}


NO_INLINE void TestObjectsSpeedMallocIntoField(Ptr<CTestSpeedNode>& pNode, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		Ptr<CTestSpeedNode> pNew = OPMalloc<CTestSpeedNode>();
		pNode->mpObject1 = pNew;
		pNew = NULL;
		pNode->mpObject1 = NULL;
	}
}


NO_INLINE void TestObjectsSpeedMallocIntoArray(Ptr<CArrayObject>& pArray, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		Ptr<CTestSpeedNode> pNew = OPMalloc<CTestSpeedNode>();
		pArray->Add(pNew);
		pNew = NULL;
		pArray->Remove((size)0);
	}
}


NO_INLINE void TestObjectsSpeedArrayGet(Ptr<CArrayObject>& pArray, size uiCount)
{
	size	i;

	for (i = 0; i < uiCount; i++)
	{
		pArray->Get<CTestSpeedNode>(0)->Touch();
	}
}


//A window's worth of components: every node points to the window and to its parent, and holds its children in an
//array.  Returns how many nodes it made.
NO_INLINE size TestObjectsSpeedBuildTree(Ptr<CTestSpeedNode> pWindow, Ptr<CTestSpeedNode> pParent, size uiDepth, CArrayBaseObjectPtr* papcNodes)
{
	Ptr<CArrayObject>		pChildren;
	Ptr<CTestSpeedNode>		pChild;
	size					uiNodes;
	size					i;

	papcNodes->Add(&pParent);
	pParent->mpObject2 = pWindow;
	if (uiDepth == 0)
	{
		return 1;
	}

	uiNodes = 1;
	pChildren = OPMalloc<CArrayObject>();
	pParent->mpObject3 = pChildren;
	for (i = 0; i < 3; i++)
	{
		pChild = OPMalloc<CTestSpeedNode>();
		pChild->mpObject1 = pParent;
		pChildren->Add(pChild);
		uiNodes += TestObjectsSpeedBuildTree(pWindow, pChild, uiDepth - 1, papcNodes);
	}
	return uiNodes;
}


//The window's focus moved to each node in turn.
NO_INLINE void TestObjectsSpeedFocus(Ptr<CTestSpeedNode>& pFocus, CArrayBaseObjectPtr* papcNodes)
{
	size	i;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		pFocus->mpObject1 = papcNodes->GetPtr(i);
	}
	pFocus->mpObject1 = NULL;
}


NO_INLINE void TestObjectsSpeedFreeTree(Ptr<CTestSpeedNode>& pWindow)
{
	ORoot()->Remove(pWindow);
	pWindow = NULL;
}


//pNode and what is below it, as TestObjectsSpeedLoad.
static void TestObjectsSpeedLoadNode(Ptr<CTestSpeedNode>& pNode, size* puiObjects)
{
	Ptr<CArrayObject>		pChildren;
	Ptr<CTestSpeedNode>		pChild;
	size					uiNumChildren;
	size					i;

	(*puiObjects)++;
	pChildren = pNode->mpObject3;
	if (pChildren.IsNull())
	{
		return;
	}

	(*puiObjects)++;
	uiNumChildren = pChildren->NumElements();
	for (i = 0; i < uiNumChildren; i++)
	{
		pChild = pChildren->Get<CTestSpeedNode>(i);
		TestObjectsSpeedLoadNode(pChild, puiObjects);
	}
}


//A tree read back from the database by walking it through its pointers: each node's array of children is a hollow
//until it is used, and so is each child.  Returns how many objects it loaded.
NO_INLINE size TestObjectsSpeedLoad(Ptr<CTestSpeedNode>& pTop)
{
	size	uiObjects;

	uiObjects = 0;
	TestObjectsSpeedLoadNode(pTop, &uiObjects);
	return uiObjects;
}


//Each member is added in the order of the ring the members' mpObject1s make, starting after pcFirst.
NO_INLINE void TestObjectsSpeedSetFill(Ptr<CSetObject>& pSet, CTestSpeedNode* pcFirst, size uiMembers)
{
	CTestSpeedNode*		pcNode;
	size				i;

	pcNode = pcFirst;
	for (i = 0; i < uiMembers; i++)
	{
		pSet->Add(pcNode->mpObject1);
		pcNode = (CTestSpeedNode*)pcNode->mpObject1.Object();
	}
}


//Returns how many of the uiCount looked for were found.
NO_INLINE size TestObjectsSpeedSetContains(Ptr<CSetObject>& pSet, CTestSpeedNode* pcFirst, size uiCount)
{
	CTestSpeedNode*		pcNode;
	size				uiFound;
	size				i;

	pcNode = pcFirst;
	uiFound = 0;
	for (i = 0; i < uiCount; i++)
	{
		uiFound += pSet->Contains(pcNode->mpObject1) ? 1 : 0;
		pcNode = (CTestSpeedNode*)pcNode->mpObject1.Object();
	}
	return uiFound;
}


NO_INLINE void TestObjectsSpeedSetRemoveAdd(Ptr<CSetObject>& pSet, CTestSpeedNode* pcFirst, size uiCount)
{
	CTestSpeedNode*		pcNode;
	size				i;

	pcNode = pcFirst;
	for (i = 0; i < uiCount; i++)
	{
		pSet->Remove(pcNode->mpObject1);
		pSet->Add(pcNode->mpObject1);
		pcNode = (CTestSpeedNode*)pcNode->mpObject1.Object();
	}
}


#define TEST_OBJECTS_SPEED_MAX_THREADS	64
#define TEST_OBJECTS_SPEED_THREAD_BATCH	200


struct STestSpeedThread
{
	CNativeThread		cThread;
	CTestSpeedNode*		pcNode;		//What it copies pointers to.
	CTestSpeedAssign*	pcAssign;	//What it assigns a field of.
	const char*			szWork;		//NULL for nothing.
	int64				iMicroseconds;
	size				uiOperations;
};


static STestSpeedThread	gasTestSpeedThreads[TEST_OBJECTS_SPEED_MAX_THREADS];
static size				guiTestSpeedThreads = 0;
static int32			giTestSpeedThreadsReady = 0;
static int32			giTestSpeedThreadsStop = 0;
static CMutex			gcTestSpeedAssignMutex;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsSpeedThread(void* pvThread)
{
	STestSpeedThread*	psThread;
	int64				iStart;

	psThread = (STestSpeedThread*)pvThread;
	psThread->uiOperations = 0;
	psThread->iMicroseconds = 0;
	if ((psThread->szWork != NULL) && (strcmp(psThread->szWork, "workermalloc") == 0))
	{
		ObjectsWorkerInit();
	}
	else
	{
		ObjectsThreadInit();
	}
	{
		Ptr<CTestSpeedNode>		pNode;

		//Only a thread that copies pointers holds the node: held, the tree it is the top of wouldn't be freed.
		if ((psThread->szWork != NULL) && (strstr(psThread->szWork, "malloc") == NULL) && (strstr(psThread->szWork, "assign") == NULL))
		{
			pNode = psThread->pcNode;
		}
		AtomicAdd(&giTestSpeedThreadsReady, 1);
		iStart = GetDebugMicroseconds();
		while (AtomicLoad(&giTestSpeedThreadsStop) == 0)
		{
			if (psThread->szWork == NULL)
			{
				ThreadSleep(1);
			}
			else if (strcmp(psThread->szWork, "assign") == 0)
			{
				TestObjectsSpeedAssign(psThread->pcAssign, TEST_OBJECTS_SPEED_THREAD_BATCH);
				psThread->uiOperations += TEST_OBJECTS_SPEED_THREAD_BATCH;
			}
			else if (strcmp(psThread->szWork, "assignshared") == 0)
			{
				TestObjectsSpeedAssignShared(psThread->pcAssign, &gcTestSpeedAssignMutex, TEST_OBJECTS_SPEED_THREAD_BATCH);
				psThread->uiOperations += TEST_OBJECTS_SPEED_THREAD_BATCH;
			}
			else if (strstr(psThread->szWork, "malloc") != NULL)
			{
				TestObjectsSpeedMalloc(TEST_OBJECTS_SPEED_THREAD_BATCH);
				psThread->uiOperations += TEST_OBJECTS_SPEED_THREAD_BATCH;
			}
			else
			{
				TestObjectsSpeedStackPointer(pNode, TEST_OBJECTS_SPEED_THREAD_BATCH);
				psThread->uiOperations += TEST_OBJECTS_SPEED_THREAD_BATCH;
			}
		}
		psThread->iMicroseconds = GetDebugMicroseconds() - iStart;
	}
	ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Registers OBJECTS_SPEED_THREADS threads and sets them to OBJECTS_SPEED_THREADS_WORK, with the locking on.  Each
// is given a node of its own, in the root, for "own"; pcShared otherwise.  For "assign" each is given an object of its
// own to assign, in the root, and for "assignshared" they share one.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsSpeedThreadsStart(CTestSpeedNode* pcShared)
{
	Ptr<CTestSpeedNode>		pOwn;
	Ptr<CTestSpeedAssign>	pAssign;
	char*					szThreads;
	const char*				szWork;
	size					i;

	szThreads = getenv("OBJECTS_SPEED_THREADS");
	guiTestSpeedThreads = ((szThreads != NULL) && (getenv("OBJECTS_SPEED") != NULL)) ? (size)atoi(szThreads) : 0;
	if (guiTestSpeedThreads > TEST_OBJECTS_SPEED_MAX_THREADS)
	{
		guiTestSpeedThreads = TEST_OBJECTS_SPEED_MAX_THREADS;
	}
	if (guiTestSpeedThreads == 0)
	{
		return;
	}

	szWork = getenv("OBJECTS_SPEED_THREADS_WORK");
	if ((szWork != NULL) && (strcmp(szWork, "assignshared") == 0))
	{
		gcTestSpeedAssignMutex.Init();
		pAssign = OPMalloc<CTestSpeedAssign>();
		ORoot()->Add(pAssign);
	}
	AtomicStore(&giTestSpeedThreadsReady, 0);
	AtomicStore(&giTestSpeedThreadsStop, 0);
	for (i = 0; i < guiTestSpeedThreads; i++)
	{
		gasTestSpeedThreads[i].pcNode = pcShared;
		if ((szWork != NULL) && (strcmp(szWork, "own") == 0))
		{
			pOwn = OPMalloc<CTestSpeedNode>();
			ORoot()->Add(pOwn);
			gasTestSpeedThreads[i].pcNode = &pOwn;
		}
		if ((szWork != NULL) && (strcmp(szWork, "assign") == 0))
		{
			pAssign = OPMalloc<CTestSpeedAssign>();
			ORoot()->Add(pAssign);
		}
		gasTestSpeedThreads[i].pcAssign = &pAssign;
		gasTestSpeedThreads[i].szWork = szWork;
	}
	pOwn = NULL;
	pAssign = NULL;

	AssertTrue(ObjectsLocking(true));
	for (i = 0; i < guiTestSpeedThreads; i++)
	{
		gasTestSpeedThreads[i].cThread.Init();
		gasTestSpeedThreads[i].cThread.Start(TestObjectsSpeedThread, &gasTestSpeedThreads[i]);
	}
	while (AtomicLoad(&giTestSpeedThreadsReady) < (int32)guiTestSpeedThreads)
	{
		ThreadYield();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsSpeedThreadsStop(void)
{
	float	fNanoseconds;
	size	uiWorked;
	size	i;

	if (guiTestSpeedThreads == 0)
	{
		return;
	}

	AtomicStore(&giTestSpeedThreadsStop, 1);
	fNanoseconds = 0.0f;
	uiWorked = 0;
	for (i = 0; i < guiTestSpeedThreads; i++)
	{
		gasTestSpeedThreads[i].cThread.Join();
		gasTestSpeedThreads[i].cThread.Kill();
		if (gasTestSpeedThreads[i].uiOperations > 0)
		{
			fNanoseconds += (float)gasTestSpeedThreads[i].iMicroseconds * 1000.0f / (float)gasTestSpeedThreads[i].uiOperations;
			uiWorked++;
		}
	}
	if (uiWorked > 0)
	{
		fNanoseconds /= (float)uiWorked;
		gcLogger.Info2("Each of ", SizeToString(uiWorked), " other threads, an operation (", gasTestSpeedThreads[0].szWork, "): ", IntToString((int)fNanoseconds), ".", IntToString((int)(fNanoseconds * 10.0f) % 10), " ns", NULL);
	}
	else
	{
		gcLogger.Info2(SizeToString(guiTestSpeedThreads), " other threads were registered.", NULL);
	}
	if ((gasTestSpeedThreads[0].szWork != NULL) && (strcmp(gasTestSpeedThreads[0].szWork, "assignshared") == 0))
	{
		gcTestSpeedAssignMutex.Kill();
	}
	ObjectsCollect();
	AssertTrue(ObjectsLocking(false));
	guiTestSpeedThreads = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedOperations(void)
{
	Ptr<CTestSpeedNode>		pNode;
	Ptr<CTestSpeedNode>		pFirst;
	Ptr<CTestSpeedNode>		pSecond;
	Ptr<CArrayObject>		pArray;
	Ptr<CTestSpeedAssign>	pAssign;
	size					uiCount;
	int64					iStart;

	ObjectsInit();
	gcObjects.DisableValidation();

	uiCount = TEST_OBJECTS_SPEED_COUNT * TestObjectsSpeedScale();
	pNode = OPMalloc<CTestSpeedNode>();
	pFirst = OPMalloc<CTestSpeedNode>();
	pSecond = OPMalloc<CTestSpeedNode>();
	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pNode);
	ORoot()->Add(pFirst);
	ORoot()->Add(pSecond);
	ORoot()->Add(pArray);
	TestObjectsSpeedThreadsStart(&pNode);

	if ((getenv("OBJECTS_SPEED_ONLY_COPIES") != NULL) || (getenv("OBJECTS_SPEED_ONLY_THREADS") != NULL))
	{
		if (getenv("OBJECTS_SPEED_ONLY_COPIES") != NULL)
		{
			iStart = GetDebugMicroseconds();
			TestObjectsSpeedStackPointer(pNode, uiCount * 50);
			TestObjectsSpeedLog("Stack Ptr copied and dropped, and nothing else", iStart, uiCount * 50);
		}
		else
		{
			ThreadSleep(1000);
		}
		TestObjectsSpeedThreadsStop();
		pNode = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pArray = NULL;
		ORoot()->RemoveAll();
		ObjectsFlush();
		ObjectsKill();
		return;
	}

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedStackPointer(pNode, uiCount);
	TestObjectsSpeedLog("Stack Ptr copied and dropped", iStart, uiCount);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedPointerByValue(pNode, uiCount);
	TestObjectsSpeedLog("Ptr passed by value and a method called", iStart, uiCount);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedDereference(pNode, uiCount * 4);
	TestObjectsSpeedLog("Method called through a Ptr", iStart, uiCount * 4);
	AssertInt((int)(uiCount * 5), pNode->miValue);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedField(pNode, pFirst, pSecond, uiCount);
	TestObjectsSpeedLog("Field pointed at another object", iStart, uiCount);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedMalloc(uiCount);
	TestObjectsSpeedLog("OPMalloc and free", iStart, uiCount);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedMallocIntoField(pNode, uiCount);
	TestObjectsSpeedLog("OPMalloc, held by a field, free", iStart, uiCount);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedMallocIntoArray(pArray, uiCount);
	TestObjectsSpeedLog("OPMalloc, added to an array, removed", iStart, uiCount);

	pArray->Add(pFirst);
	iStart = GetDebugMicroseconds();
	TestObjectsSpeedArrayGet(pArray, uiCount);
	TestObjectsSpeedLog("Array's Get and a method called", iStart, uiCount);
	pArray->RemoveAll();

	pAssign = OPMalloc<CTestSpeedAssign>();
	iStart = GetDebugMicroseconds();
	TestObjectsSpeedAssign(&pAssign, uiCount * 4);
	TestObjectsSpeedLog("Int32 field assigned a new value", iStart, uiCount * 4);
	AssertInt((int)(uiCount * 4), pAssign->mi);
	pAssign = NULL;
	TestObjectsSpeedThreadsStop();

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	if (getenv("OBJECTS_SPEED_THREADS") == NULL)
	{
		AssertLong(6, gcObjects.NumMemoryIndexes());
	}
	pNode = NULL;
	pFirst = NULL;
	pSecond = NULL;
	pArray = NULL;
	ORoot()->RemoveAll();
	AssertLong(2, gcObjects.NumMemoryIndexes());

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedTree(void)
{
	Ptr<CTestSpeedNode>		pWindow;
	Ptr<CTestSpeedNode>		pTop;
	Ptr<CTestSpeedNode>		pFocus;
	CArrayBaseObjectPtr		apcNodes;
	size					uiDepth;
	size					uiNodes;
	int64					iStart;

	ObjectsInit();
	gcObjects.DisableValidation();
	apcNodes.Init();

	//Two levels deeper (nine times the nodes) when it is being timed.
	uiDepth = TEST_OBJECTS_SPEED_TREE_DEPTH + (getenv("OBJECTS_SPEED") ? 2 : 0);
	pWindow = OPMalloc<CTestSpeedNode>();
	ORoot()->Add(pWindow);
	pTop = OPMalloc<CTestSpeedNode>();
	TestObjectsSpeedThreadsStart(&pWindow);

	iStart = GetDebugMicroseconds();
	pTop->mpObject1 = pWindow;
	pWindow->mpObject1 = pTop;
	uiNodes = TestObjectsSpeedBuildTree(pWindow, pTop, uiDepth, &apcNodes);
	TestObjectsSpeedLog("Tree of objects built, a node", iStart, uiNodes);
	AssertSize(uiNodes, apcNodes.NumElements());

	pFocus = OPMalloc<CTestSpeedNode>();
	pWindow->mpObject3 = pFocus;
	iStart = GetDebugMicroseconds();
	TestObjectsSpeedFocus(pFocus, &apcNodes);
	TestObjectsSpeedLog("Focus moved across the tree, a move", iStart, uiNodes);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	gcObjects.DisableValidation();

	pTop = NULL;
	pFocus = NULL;
	iStart = GetDebugMicroseconds();
	TestObjectsSpeedFreeTree(pWindow);
	TestObjectsSpeedLog("Tree of objects freed, a node", iStart, uiNodes);
	TestObjectsSpeedThreadsStop();
	ORoot()->RemoveAll();
	AssertLong(2, gcObjects.NumMemoryIndexes());

	apcNodes.Kill();
	gcObjects.EnableValidation();
	ObjectsFlush();
	ObjectsKill();
}


//What a worker's build and Adopt took.
struct STestSpeedAdopt
{
	size	uiNodes;
	size	uiObjects;
	int64	iBuild;
	int64	iAdopt;
	bool	bAdopted;
};


//A worker builds TestObjectsSpeedTree's tree in its own object system and gives it to the main one.
static void TestObjectsSpeedAdoptThread(void* pvAdopt)
{
	STestSpeedAdopt*		psAdopt;
	CArrayBaseObjectPtr		apcNodes;
	int64					iStart;

	psAdopt = (STestSpeedAdopt*)pvAdopt;
	ObjectsWorkerInit();
	{
		Ptr<CTestSpeedNode>		pWindow;
		Ptr<CTestSpeedNode>		pTop;

		apcNodes.Init();
		pWindow = OPMalloc<CTestSpeedNode>();
		pTop = OPMalloc<CTestSpeedNode>();
		iStart = GetDebugMicroseconds();
		pTop->mpObject1 = pWindow;
		pWindow->mpObject1 = pTop;
		psAdopt->uiNodes = TestObjectsSpeedBuildTree(pWindow, pTop, TEST_OBJECTS_SPEED_TREE_DEPTH + (getenv("OBJECTS_SPEED") ? 2 : 0), &apcNodes);
		psAdopt->iBuild = GetDebugMicroseconds() - iStart;
		psAdopt->uiObjects = ObjectsCurrent()->NumMemoryIndexes();

		iStart = GetDebugMicroseconds();
		psAdopt->bAdopted = ObjectsAdopt(pWindow);
		psAdopt->iAdopt = GetDebugMicroseconds() - iStart;
		gcObjects.Root()->Add(pWindow);
		apcNodes.Kill();
	}
	ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// TestObjectsSpeedTree's tree built on a worker, in an object system of
// its own (no lock), and adopted by the main object system: a node, and
// Adopt's cost for each object.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedAdopt(void)
{
	STestSpeedAdopt		sAdopt;
	CNativeThread		cThread;

	ObjectsInit();
	gcObjects.DisableValidation();
	ORoot();
	AssertTrue(ObjectsLocking(true));
	sAdopt.bAdopted = false;
	cThread.Init();
	cThread.Start(TestObjectsSpeedAdoptThread, &sAdopt);
	cThread.Join();
	cThread.Kill();
	AssertTrue(ObjectsLocking(false));

	AssertTrue(sAdopt.bAdopted);
	TestObjectsSpeedLogTime("Tree of objects built on a worker, a node", sAdopt.iBuild, sAdopt.uiNodes);
	TestObjectsSpeedLogTime("Tree adopted, an object", sAdopt.iAdopt, sAdopt.uiObjects);
	AssertLong((int64)(2 + sAdopt.uiObjects), gcObjects.NumMemoryIndexes());

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	ORoot()->RemoveAll();
	AssertLong(2, gcObjects.NumMemoryIndexes());
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree TestObjectsSpeedTree builds, saved, and read back with the
// objects and the database opened again from nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedLoadTree(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CTestSpeedNode>		pWindow;
	Ptr<CTestSpeedNode>		pTop;
	CArrayBaseObjectPtr		apcNodes;
	size					uiDepth;
	size					uiNodes;
	size					uiObjects;
	int64					iStart;
	char					szDirectory[] = "Output" _FS_ "ObjectsSpeed" _FS_ "Load";

	cFileUtil.RemoveDir(szDirectory);
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	apcNodes.Init();

	uiDepth = TEST_OBJECTS_SPEED_TREE_DEPTH + (getenv("OBJECTS_SPEED") ? 2 : 0);
	pWindow = OPNMalloc<CTestSpeedNode>("Window");
	ORoot()->Add(pWindow);
	pTop = OPMalloc<CTestSpeedNode>();
	pTop->mpObject1 = pWindow;
	pWindow->mpObject1 = pTop;
	uiNodes = TestObjectsSpeedBuildTree(pWindow, pTop, uiDepth, &apcNodes);
	apcNodes.Kill();
	pTop = NULL;
	pWindow = NULL;

	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	gcObjects.AddConstructor<CTestSpeedNode>();

	pWindow = ORoot()->Get<CTestSpeedNode>("Window");
	pTop = pWindow->mpObject1;
	iStart = GetDebugMicroseconds();
	uiObjects = TestObjectsSpeedLoad(pTop);
	TestObjectsSpeedLog("Tree loaded through its pointers, an object", iStart, uiObjects);

	//Every node, and an array for each node that has children: a third of the rest.
	AssertSize(uiNodes + (uiNodes - 1) / 3, uiObjects);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertLong(3 + uiObjects, gcObjects.NumMemoryIndexes());

	pTop = NULL;
	pWindow = NULL;
	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Stored objects made dirty and flushed, five times: with the locking off,
// and on with no other thread registered.  A flush gathers the dirty
// objects and then saves each on its own, taking its fields lock before
// the object system's lock.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedFlush(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CArrayObject>		pArray;
	CArrayBaseObjectPtr		apcNodes;
	size					uiObjects;
	size					uiRound;
	size					i;
	int64					iMicroseconds;
	int64					iStart;
	int						iLocking;
	char					szDirectory[] = "Output" _FS_ "ObjectsSpeed" _FS_ "Flush";

	cFileUtil.RemoveDir(szDirectory);
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	apcNodes.Init();

	uiObjects = 2000 * TestObjectsSpeedScale();
	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pArray);
	for (i = 0; i < uiObjects; i++)
	{
		Ptr<CTestSpeedNode>		pNode;

		pNode = OPMalloc<CTestSpeedNode>();
		pArray->Add(pNode);
		apcNodes.Add(&pNode);
	}
	AssertTrue(ObjectsFlush());

	for (iLocking = 0; iLocking < 2; iLocking++)
	{
		if (iLocking)
		{
			AssertTrue(ObjectsLocking(true));
		}
		iMicroseconds = 0;
		for (uiRound = 0; uiRound < 5; uiRound++)
		{
			for (i = 0; i < uiObjects; i++)
			{
				apcNodes.GetPtr(i)->SetDirty(true);
			}
			iStart = GetDebugMicroseconds();
			AssertTrue(ObjectsFlush());
			iMicroseconds += GetDebugMicroseconds() - iStart;
		}
		TestObjectsSpeedLogTime(iLocking ? "Flush of a dirty stored object, the locking on" : "Flush of a dirty stored object", iMicroseconds, uiObjects * 5);
		if (iLocking)
		{
			AssertTrue(ObjectsLocking(false));
		}
	}

	apcNodes.Kill();
	pArray = NULL;
	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The least and the average of what each of uiRounds rounds took.
//
//////////////////////////////////////////////////////////////////////////
struct STestSpeedRounds
{
	int64	iLeast;
	int64	iTotal;
	size	uiRounds;

	void Init(void)
	{
		iLeast = 0;
		iTotal = 0;
		uiRounds = 0;
	}

	void Add(int64 iStart)
	{
		int64	iMicroseconds;

		iMicroseconds = GetDebugMicroseconds() - iStart;
		if ((uiRounds == 0) || (iMicroseconds < iLeast))
		{
			iLeast = iMicroseconds;
		}
		iTotal += iMicroseconds;
		uiRounds++;
	}

	void Log(const char* szSync, const char* szWhat)
	{
		if (getenv("OBJECTS_SPEED"))
		{
			gcLogger.Info2("Checkpoint, ", szSync, ", ", szWhat, ": least ", LongToString(iLeast), " us, average ", LongToString(iTotal / (int64)uiRounds), " us", NULL);
		}
		AssertTrue(iLeast >= 0);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The bytes in the files of szDirectory and what's under it.
//
//////////////////////////////////////////////////////////////////////////
static filePos TestObjectsSpeedDirectorySize(const char* szDirectory)
{
	CFileUtil		cFileUtil;
	CArrayChars		aszFiles;
	filePos			iSize;
	size			i;

	aszFiles.Init();
	cFileUtil.FindAllFiles(szDirectory, &aszFiles, true);
	iSize = 0;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		iSize += cFileUtil.Size(aszFiles.GetText(i));
	}
	aszFiles.Kill();
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The parts of a checkpoint, each a function of its own that callgrind can
// be told to count inside.  A flush with nothing changed is the walk over
// every object in memory; one with changes is the walk and the copying of
// the changed objects into the session (CObjects::ForceSave).  The
// database's commit is the session applied to the store
// (CCodabase::ApplyLocked) and the files written, and synced too with
// DS_Yes.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool TestObjectsSpeedCheckpointFlush(void)
{
	return ObjectsFlush();
}


NO_INLINE bool TestObjectsSpeedCheckpointCommit(CCodabase* pcDatabase)
{
	return pcDatabase->CommitSoFar();
}


//////////////////////////////////////////////////////////////////////////
//
// A world saved every few seconds: its changes flushed and committed, over
// and over.  First objects that keep the size of their records, then ones
// whose records grow each time, then one object added to the array that
// holds the world, for what each adds to the files.  Last, what the
// sequence takes to reserve its next block of indices, a commit of its
// own.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedCheckpoint(EDurableSync eSync)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CArrayObject>		pArray;
	CArrayBaseObjectPtr		apcNodes;
	CArrayBaseObjectPtr		apcStrings;
	STestSpeedRounds		sWalk;
	STestSpeedRounds		sFlush;
	STestSpeedRounds		sCommit;
	STestSpeedRounds		sLoad;
	STestSpeedRounds		sEmpty;
	STestSpeedRounds		sGrowing;
	STestSpeedRounds		sAdded;
	STestSpeedRounds		sReserve;
	CChars					szText;
	filePos					iWorld;
	filePos					iBefore;
	filePos					iSame;
	filePos					iGrown;
	filePos					iAdded;
	OIndex					oi;
	size					uiObjects;
	size					uiChanged;
	size					uiRounds;
	size					uiRound;
	size					i;
	int64					iStart;
	int64					iLongest;
	lsize					uiSize;
	const char*				szSync;
	char					szDirectory[] = "Output" _FS_ "ObjectsSpeed" _FS_ "Checkpoint";

	szSync = (eSync == DS_Yes) ? "DS_Yes" : "DS_No";
	uiObjects = 1000 * TestObjectsSpeedScale();
	uiChanged = uiObjects / 100;
	uiRounds = getenv("OBJECTS_SPEED") ? 20 : 2;
	sWalk.Init();
	sFlush.Init();
	sCommit.Init();
	sLoad.Init();
	sEmpty.Init();
	sGrowing.Init();
	sAdded.Init();
	sReserve.Init();

	cFileUtil.RemoveDir(szDirectory);
	pcSequence = CSequenceFactory::Create(szDirectory, eSync);
	pcDatabase = CCodabaseFactory::Create(szDirectory, eSync);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	apcNodes.Init();
	apcStrings.Init();

	//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
	pArray = OPMalloc<CArrayObject>();
	ORoot()->Add(pArray);
	for (i = 0; i < uiObjects; i++)
	{
		Ptr<CTestSpeedNode>		pNode;

		pNode = OPMalloc<CTestSpeedNode>();
		pArray->Add(pNode);
		apcNodes.Add(&pNode);
	}
	for (i = 0; i < uiChanged; i++)
	{
		Ptr<CString>			pString;

		pString = OPString("");
		pArray->Add(pString);
		apcStrings.Add(&pString);
	}
	AssertTrue(gcObjects.CommitSoFar());
	iWorld = TestObjectsSpeedDirectorySize(szDirectory);

	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		iStart = GetDebugMicroseconds();
		AssertTrue(TestObjectsSpeedCheckpointFlush());
		sWalk.Add(iStart);
		iStart = GetDebugMicroseconds();
		AssertTrue(pcDatabase->CommitSoFar());
		sEmpty.Add(iStart);

		for (i = 0; i < uiChanged; i++)
		{
			((CTestSpeedNode*)apcNodes.GetPtr(i * 100 + uiRound))->Touch();
			apcNodes.GetPtr(i * 100 + uiRound)->SetDirty(true);
		}
		iStart = GetDebugMicroseconds();
		AssertTrue(TestObjectsSpeedCheckpointFlush());
		sFlush.Add(iStart);
		iStart = GetDebugMicroseconds();
		AssertTrue(TestObjectsSpeedCheckpointCommit(pcDatabase));
		sCommit.Add(iStart);
	}
	iBefore = TestObjectsSpeedDirectorySize(szDirectory);
	iSame = iBefore - iWorld;

	//Each round adds its longest read.
	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		for (i = 0; i < uiChanged; i++)
		{
			((CTestSpeedNode*)apcNodes.GetPtr(i * 100 + uiRound))->Touch();
			apcNodes.GetPtr(i * 100 + uiRound)->SetDirty(true);
		}
		AssertTrue(TestObjectsSpeedCheckpointFlush());
		AssertTrue(pcDatabase->StartCommit());
		iLongest = 0;
		i = 50;
		do
		{
			oi = apcNodes.GetPtr(i)->GetIndex();
			i = (i + 100) % uiObjects;
			iStart = GetDebugMicroseconds();
			AssertTrue(pcDatabase->Get(oi, &uiSize, NULL, 0));
			iStart = GetDebugMicroseconds() - iStart;
			iLongest = (iStart > iLongest) ? iStart : iLongest;
		}
		while (pcDatabase->CommitProgress() == CP_UnderWay);
		sLoad.Add(GetDebugMicroseconds() - iLongest);
	}
	iBefore = TestObjectsSpeedDirectorySize(szDirectory);

	szText.Init();
	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		szText.Append('x');
		for (i = 0; i < uiChanged; i++)
		{
			((CString*)apcStrings.GetPtr(i))->Set(szText.Text());
		}
		iStart = GetDebugMicroseconds();
		AssertTrue(gcObjects.CommitSoFar());
		sGrowing.Add(iStart);
	}
	szText.Kill();
	iGrown = TestObjectsSpeedDirectorySize(szDirectory) - iBefore;

	iBefore += iGrown;
	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		Ptr<CTestSpeedNode>		pNode;

		pNode = OPMalloc<CTestSpeedNode>();
		pArray->Add(pNode);
		iStart = GetDebugMicroseconds();
		AssertTrue(gcObjects.CommitSoFar());
		sAdded.Add(iStart);
	}
	iAdded = TestObjectsSpeedDirectorySize(szDirectory) - iBefore;

	//A block runs out once in every SEQUENCE_BLOCK_SIZE indices.
	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		iStart = GetDebugMicroseconds();
		for (i = 0; i < SEQUENCE_BLOCK_SIZE; i++)
		{
			oi = pcSequence->GetNext();
			AssertTrue(oi != INVALID_O_INDEX);
		}
		sReserve.Add(iStart);
	}

	sWalk.Log(szSync, "a flush with nothing changed");
	sFlush.Log(szSync, "a flush with one object in a hundred changed");
	sEmpty.Log(szSync, "a commit of nothing");
	sCommit.Log(szSync, "the commit of the changes");
	sLoad.Log(szSync, "the longest read of a record while that commit is made on its thread");
	sGrowing.Log(szSync, "the flush and commit of changes that make each record longer");
	sAdded.Log(szSync, "the flush and commit of one object added to the world's array");
	sReserve.Log(szSync, "a block of indices from the sequence");
	if (getenv("OBJECTS_SPEED"))
	{
		gcLogger.Info2("Checkpoint, ", szSync, ", the world's files: ", LongToString(iWorld), " bytes; ", SizeToString(uiChanged), " changed records of the same size add ", LongToString(iSame / (filePos)uiRounds), " bytes a checkpoint, longer ones ", LongToString(iGrown / (filePos)uiRounds), ", one object added to the array ", LongToString(iAdded / (filePos)uiRounds), NULL);
	}

	apcStrings.Kill();
	apcNodes.Kill();
	pArray = NULL;
	ObjectsFlush();
	pcDatabase->Close();
	//noinspection DuplicatedCode: a test sets its own store up and takes it down, so it reads whole.
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A set of uiMembers nodes: filled, looked in uiCount times, and a member
// removed and added back uiCount times (fewer for a big set, where each
// moves the members after it).  Every node is held in an array as well,
// so nothing the set does frees one.  They are added, looked for and
// removed in a shuffled order (the same every run): each node's mpObject1
// points to the next, round in a ring.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectsSpeedSet(size uiMembers, size uiCount)
{
	Ptr<CArrayObject>		pHolder;
	Ptr<CSetObject>			pSet;
	Ptr<CTestSpeedNode>		pNode;
	CArrayBaseObjectPtr		apcNodes;
	CTestSpeedNode*			pcFirst;
	CBaseObject*			pcSwap;
	uint32					uiRandom;
	size					uiPairs;
	size					i;
	size					j;
	int64					iStart;
	CChars					szFill;
	CChars					szContains;
	CChars					szPair;

	szFill.Init("Set of ")->Append(SizeToString(uiMembers))->Append(" members filled, an Add");
	szContains.Init("Set of ")->Append(SizeToString(uiMembers))->Append(" members, Contains");
	szPair.Init("Set of ")->Append(SizeToString(uiMembers))->Append(" members, a member removed and added back");

	pHolder = OPMalloc<CArrayObject>();
	ORoot()->Add(pHolder);
	apcNodes.Init();
	for (i = 0; i < uiMembers; i++)
	{
		pNode = OPMalloc<CTestSpeedNode>();
		pHolder->Add(pNode);
		apcNodes.Add(&pNode);
	}
	pNode = NULL;

	uiRandom = 1;
	for (i = uiMembers - 1; i > 0; i--)
	{
		uiRandom = uiRandom * 1103515245 + 12345;
		j = (size)((uiRandom >> 8) % (uint32)(i + 1));
		pcSwap = apcNodes.GetPtr(i);
		apcNodes.SetPtr(i, apcNodes.GetPtr(j));
		apcNodes.SetPtr(j, pcSwap);
	}
	for (i = 0; i < uiMembers; i++)
	{
		((CTestSpeedNode*)apcNodes.GetPtr(i))->mpObject1 = apcNodes.GetPtr((i + 1) % uiMembers);
	}
	pcFirst = (CTestSpeedNode*)apcNodes.GetPtr(0);
	apcNodes.Kill();

	pSet = OPMalloc<CSetObject>();
	ORoot()->Add(pSet);

	iStart = GetDebugMicroseconds();
	TestObjectsSpeedSetFill(pSet, pcFirst, uiMembers);
	TestObjectsSpeedLog(szFill.Text(), iStart, uiMembers);
	AssertSize(uiMembers, pSet->NumElements());

	iStart = GetDebugMicroseconds();
	AssertSize(uiCount, TestObjectsSpeedSetContains(pSet, pcFirst, uiCount));
	TestObjectsSpeedLog(szContains.Text(), iStart, uiCount);

	uiPairs = (uiMembers > 1000) ? uiCount / 100 : uiCount;
	iStart = GetDebugMicroseconds();
	TestObjectsSpeedSetRemoveAdd(pSet, pcFirst, uiPairs);
	TestObjectsSpeedLog(szPair.Text(), iStart, uiPairs);
	AssertSize(uiMembers, pSet->NumElements());

	ORoot()->Remove(pSet);
	pSet = NULL;
	ORoot()->Remove(pHolder);
	pHolder = NULL;
	AssertLong(2, gcObjects.NumMemoryIndexes());

	szPair.Kill();
	szContains.Kill();
	szFill.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Sets of 10 and 1000 members, and 100000 when timed; or only as many as
// OBJECTS_SPEED_SET_MEMBERS says.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedSets(void)
{
	size	uiCount;
	char*	szMembers;

	ObjectsInit();
	gcObjects.DisableValidation();

	uiCount = TEST_OBJECTS_SPEED_COUNT * TestObjectsSpeedScale();
	szMembers = getenv("OBJECTS_SPEED_SET_MEMBERS");
	if ((szMembers != NULL) && (atoi(szMembers) > 1))
	{
		TestObjectsSpeedSet((size)atoi(szMembers), uiCount);
	}
	else
	{
		TestObjectsSpeedSet(10, uiCount);
		TestObjectsSpeedSet(1000, uiCount);
		if (getenv("OBJECTS_SPEED"))
		{
			TestObjectsSpeedSet(100000, uiCount);
		}
	}

	gcObjects.EnableValidation();
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A store collected that is half garbage: arrays of 100 nodes each, every
// other one let go of by the root.  What each object takes to mark, and each
// that is garbage to delete, uiBatchSize to a commit.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeedGarbage(EDurableSync eSync, lsize uiBatchSize)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CGarbageCollector		cCollector;
	CArrayBaseObjectPtr		apcArrays;
	Ptr<CArrayObject>		pArray;
	Ptr<CTestSpeedNode>		pNode;
	CChars					szWhat;
	size					uiObjects;
	size					i;
	int64					iStart;
	int64					iMark;
	int64					iCollect;
	char					szDirectory[] = "Output" _FS_ "ObjectsSpeed" _FS_ "Garbage";

	uiObjects = 1000 * TestObjectsSpeedScale();
	cFileUtil.RemoveDir(szDirectory);
	pcSequence = CSequenceFactory::Create(szDirectory, eSync);
	pcDatabase = CCodabaseFactory::Create(szDirectory, eSync);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();

	apcArrays.Init();
	for (i = 0; i < uiObjects; i++)
	{
		if ((i % 100) == 0)
		{
			pArray = OPMalloc<CArrayObject>();
			ORoot()->Add(pArray);
			apcArrays.Add(&pArray);
		}
		pNode = OPMalloc<CTestSpeedNode>();
		pArray->Add(pNode);
		if ((i % 10000) == 9999)
		{
			AssertTrue(gcObjects.CommitSoFar());
		}
	}
	pNode = NULL;
	AssertTrue(gcObjects.CommitSoFar());
	for (i = 0; i < apcArrays.NumElements(); i += 2)
	{
		pArray = (CArrayObject*)apcArrays.GetPtr(i);
		ORoot()->Remove(pArray);
	}
	pArray = NULL;
	apcArrays.Kill();
	AssertTrue(gcObjects.UnloadAll());
	AssertTrue(gcObjects.CommitSoFar());
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());

	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.DisableValidation();
	gcObjects.AddConstructor<CArrayObject>();
	gcObjects.AddConstructor<CSetObject>();
	gcObjects.AddConstructor<CTestSpeedNode>();
	cCollector.Init(&gcObjects);
	cCollector.SetBatchSize(uiBatchSize);
	iStart = GetDebugMicroseconds();
	AssertTrue(cCollector.Mark());
	iMark = GetDebugMicroseconds() - iStart;
	if (getenv("OBJECTS_SPEED"))
	{
		gcLogger.Info2("Garbage, marks of ", LongToString(cCollector.NumLive() + cCollector.NumGarbage()), " objects: ", LongToString((int64)cCollector.NumMarkBytes()), " bytes", NULL);
	}

	//Collect marks again, so what the deleting takes is what is left of it.
	iStart = GetDebugMicroseconds();
	AssertTrue(cCollector.Collect(szDirectory));
	iCollect = GetDebugMicroseconds() - iStart;
	AssertLong((int64)(uiObjects / 2 + uiObjects / 200), cCollector.NumRemoved());
	szWhat.Init((eSync == DS_Yes) ? "Garbage, DS_Yes" : "Garbage, DS_No");
	szWhat.Append(", marked, each live object");
	TestObjectsSpeedLogTime(szWhat.Text(), iMark, (size)cCollector.NumLive());
	szWhat.Set((eSync == DS_Yes) ? "Garbage, DS_Yes" : "Garbage, DS_No");
	szWhat.Append(", deleted ");
	szWhat.Append((int64)uiBatchSize);
	szWhat.Append(" to a commit, each");
	TestObjectsSpeedLogTime(szWhat.Text(), (iCollect > iMark) ? iCollect - iMark : 0, (size)cCollector.NumRemoved());
	szWhat.Kill();
	cCollector.Kill();

	gcObjects.EnableValidation();
	ObjectsKill(false);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectsSpeed(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestObjectsSpeedOperations();
	TestObjectsSpeedTree();
	TestObjectsSpeedAdopt();
	TestObjectsSpeedLoadTree();
	TestObjectsSpeedFlush();
	TestObjectsSpeedCheckpoint(DS_No);
	if (getenv("OBJECTS_SPEED"))
	{
		TestObjectsSpeedCheckpoint(DS_Yes);
	}
	TestObjectsSpeedGarbage(DS_No, GARBAGE_BATCH_SIZE);
	if (getenv("OBJECTS_SPEED"))
	{
		TestObjectsSpeedGarbage(DS_Yes, GARBAGE_BATCH_SIZE / 10);
		TestObjectsSpeedGarbage(DS_Yes, GARBAGE_BATCH_SIZE);
		TestObjectsSpeedGarbage(DS_Yes, GARBAGE_BATCH_SIZE * 10);
	}
	TestObjectsSpeedSets();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}


#endif // !__LIBC65__

