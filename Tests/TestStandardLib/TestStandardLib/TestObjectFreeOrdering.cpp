#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/Objects.h"
#include "StandardLib/String.h"
#include "StandardLib/Root.h"
#include "StandardLib/PointerContainer.h"
#include "TestLib/Assert.h"
#include "ObjectTestClasses.h"
#include "CollectionObjectTestClasses.h"
#include "TestObjectFreeOrdering.h"


//////////////////////////////////////////////////////////////////////////
//
// What is logged between StartCapturingLog and StopCapturingLog (up to
// uiSize - 1 characters) is put in szLogged instead of being output.
//
//////////////////////////////////////////////////////////////////////////
void StartCapturingLog(CMemoryFile* pcMemory, SLogConfig* psLogConfig)
{
	*psLogConfig = gcLogger.SetSilent();
	pcMemory->Init();
	gcLogger.AddOutput(pcMemory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void StopCapturingLog(CMemoryFile* pcMemory, SLogConfig* psLogConfig, char* szLogged, size uiSize)
{
	CFileBasic	cBasicMemory;

	gcLogger.RemoveOutput(pcMemory);
	gcLogger.SetConfig(psLogConfig);

	memset(szLogged, 0, uiSize);
	pcMemory->Open(EFM_Read);
	cBasicMemory.Init(pcMemory);
	if (cBasicMemory.Size() > 0)
	{
		cBasicMemory.ReadStringChars(szLogged, (size)((cBasicMemory.Size() < (filePos)uiSize - 1) ? cBasicMemory.Size() : (filePos)uiSize - 1));
	}
	pcMemory->Close();
	cBasicMemory.Kill();
	pcMemory->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingOutOfOrderOnStack(void)
{
	STestObjectFreedNotifier	sFreeNotifierO1;
	STestObjectFreedNotifier	sFreeNotifierN1;
	STestObjectFreedNotifier	sFreeNotifierN2;
	STestObjectFreedNotifier	sFreeNotifierO2;

	ObjectsInit();
	{
		Ptr<CTestObject>			pObject1;
		Ptr<CTestNesHolderObject>	pNesHolder1;
		Ptr<CTestNesHolderObject>	pNesHolder2;
		Ptr<CTestObject>			pObject2;
		CArrayEmbeddedObjectPtrE8	apNesObjects;
		CEmbeddedObject*			pcExpectedNesPointerToObject;
		

		AssertSize(0, gcObjects.NumMemoryIndexes());

		pObject1 = OPMalloc<CTestObject>(&sFreeNotifierO1);
		pNesHolder1 = OPMalloc<CTestNesHolderObject>(&sFreeNotifierN1, pObject1);
		pNesHolder2 = OPMalloc<CTestNesHolderObject>(&sFreeNotifierN2, (CPointer)NULL);
		pObject2 = OPMalloc<CTestObject>(&sFreeNotifierO2);
		pNesHolder2->SetObject(pObject2);

		AssertSize(1, pObject1->NumHeapFroms());
		AssertSize(0, pNesHolder1->NumHeapFroms());
		AssertSize(0, pNesHolder2->NumHeapFroms());
		AssertSize(1, pObject2->NumHeapFroms());

		apNesObjects.Init();
		pObject1->GetNesPointerToThis(&apNesObjects);
		AssertSize(1, apNesObjects.NumElements());
		pcExpectedNesPointerToObject = apNesObjects.GetPtr(0);
		AssertPointer(pNesHolder1.Object(), pcExpectedNesPointerToObject);
		apNesObjects.Kill();

		apNesObjects.Init();
		pObject2->GetNesPointerToThis(&apNesObjects);
		AssertSize(1, apNesObjects.NumElements());
		pcExpectedNesPointerToObject = apNesObjects.GetPtr(0);
		AssertPointer(pNesHolder2.Object(), pcExpectedNesPointerToObject);
		apNesObjects.Kill();
	}
	AssertSize(0, gcObjects.NumMemoryIndexes());
	ObjectsKill();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingAllocate(bool bHolderFirst, Ptr<CTestObject>& pObject, STestObjectFreedNotifier* psFreeNotifierObject, STestObjectFreedNotifier* psFreeNotifierHolder)
{
	Ptr<CTestNesHolderObject>	pHolder;

	if (bHolderFirst)
	{
		pHolder = OPMalloc<CTestNesHolderObject>(psFreeNotifierHolder, (CPointer)NULL);
		pObject = OPMalloc<CTestObject>(psFreeNotifierObject);
		pHolder->SetObject(pObject);
	}
	else
	{
		pObject = OPMalloc<CTestObject>(psFreeNotifierObject);
		pHolder = OPMalloc<CTestNesHolderObject>(psFreeNotifierHolder, pObject);
	}

	//The holder is only reachable through the Object it depends on.
	pObject->mpObject = pHolder;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingScopeExit(bool bHolderFirst)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	STestObjectFreedNotifier	sFreeNotifierHolder;

	ObjectsInit();
	{
		Ptr<CTestObject>	pObject;

		TestObjectFreeOrderingAllocate(bHolderFirst, pObject, &sFreeNotifierObject, &sFreeNotifierHolder);
		AssertSize(2, gcObjects.NumMemoryIndexes());
		AssertFalse(sFreeNotifierObject.bFreed);
		AssertFalse(sFreeNotifierHolder.bFreed);
	}
	AssertTrue(sFreeNotifierObject.bFreed);
	AssertTrue(sFreeNotifierHolder.bFreed);
	AssertFalse(sFreeNotifierHolder.bDependsOnFreedFirst);
	//The holder is freed and deallocated in the first batch so the Object's pointer to it is cleared before the Object is freed.
	AssertTrue(sFreeNotifierObject.bObjectNullWhenFreed);
	AssertSize(0, gcObjects.NumMemoryIndexes());
	gcObjects.ValidateObjectsConsistency();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingExplicitKill(bool bHolderFirst)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	STestObjectFreedNotifier	sFreeNotifierHolder;

	ObjectsInit();
	{
		Ptr<CTestObject>	pObject;

		TestObjectFreeOrderingAllocate(bHolderFirst, pObject, &sFreeNotifierObject, &sFreeNotifierHolder);
		AssertSize(2, gcObjects.NumMemoryIndexes());

		pObject->Kill();
		AssertTrue(sFreeNotifierObject.bFreed);
		AssertTrue(sFreeNotifierHolder.bFreed);
		AssertFalse(sFreeNotifierHolder.bDependsOnFreedFirst);
		//The holder is freed and deallocated in the first batch so the Object's pointer to it is cleared before the Object is freed.
		AssertTrue(sFreeNotifierObject.bObjectNullWhenFreed);
		AssertSize(0, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingStackKill(void)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	STestObjectFreedNotifier	sFreeNotifierHolder;

	ObjectsInit();
	{
		CTestObject					cObject;
		Ptr<CTestNesHolderObject>	pHolder;

		cObject.Init(&sFreeNotifierObject);
		pHolder = OPMalloc<CTestNesHolderObject>(&sFreeNotifierHolder, &cObject);

		//The holder is only reachable through the Object on the stack that it depends on.
		cObject.mpObject = pHolder;
		pHolder = NULL;
		AssertSize(1, gcObjects.NumMemoryIndexes());
		AssertFalse(sFreeNotifierHolder.bFreed);

		cObject.Kill();
		AssertTrue(sFreeNotifierObject.bFreed);
		AssertTrue(sFreeNotifierHolder.bFreed);
		AssertFalse(sFreeNotifierHolder.bDependsOnFreedFirst);
		AssertSize(0, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingExplicitKillTwoPointers(void)
{
	STestObjectFreedNotifier	sNotifierKilled;
	STestObjectFreedNotifier	sNotifierHolder;

	ObjectsInit();
	{
		Ptr<CTestObject>	pKilled;
		Ptr<CTestObject>	pHolder;

		pKilled = OPMalloc<CTestObject>(&sNotifierKilled);
		pHolder = OPMalloc<CTestObject>(&sNotifierHolder);

		//The holder has two pointers to the killed Object and is only reachable through it.
		pHolder->mpObject = pKilled;
		pHolder->mpTest = pKilled;
		pKilled->mpObject = pHolder;
		pHolder = NULL;
		AssertSize(2, pKilled->NumHeapFroms());

		pKilled->Kill();
		AssertTrue(sNotifierKilled.bFreed);
		AssertTrue(sNotifierHolder.bFreed);
		AssertFalse(sNotifierHolder.bObjectNullWhenFreed);
		AssertFalse(sNotifierHolder.bTestNullWhenFreed);
		AssertSize(0, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingExplicitKillEmbeddedPointer(void)
{
	STestObjectFreedNotifier	sNotifierKilled;
	STestObjectFreedNotifier	sNotifierEmbedded;

	ObjectsInit();
	{
		Ptr<CTestObject>				pKilled;
		Ptr<CTestEmbeddedTestObject>	pContainer;

		pKilled = OPMalloc<CTestObject>(&sNotifierKilled);
		pContainer = OPMalloc<CTestEmbeddedTestObject>(&sNotifierEmbedded);

		//An Object embedded in the container points to the killed Object and the container is only reachable through it.
		pContainer->mcEmbedded.mpObject = pKilled;
		pKilled->mpObject = pContainer;
		pContainer = NULL;

		pKilled->Kill();
		AssertTrue(sNotifierKilled.bFreed);
		AssertTrue(sNotifierEmbedded.bFreed);
		AssertFalse(sNotifierEmbedded.bObjectNullWhenFreed);
		AssertSize(0, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingExplicitKillSurvivor(void)
{
	STestObjectFreedNotifier	sNotifierKilled;
	STestObjectFreedNotifier	sNotifierSurvivor;

	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CTestObject>	pKilled;
		Ptr<CTestObject>	pSurvivor;

		pRoot = ORoot();
		pKilled = OPMalloc<CTestObject>(&sNotifierKilled);
		pSurvivor = OPMalloc<CTestObject>(&sNotifierSurvivor);
		pRoot->Add(pSurvivor);

		//The survivor is reachable from the Root so its pointer to the killed Object must be cleared, not put back.
		pSurvivor->mpTest = pKilled;
		AssertSize(1, pKilled->NumHeapFroms());

		pKilled->Kill();
		AssertTrue(sNotifierKilled.bFreed);
		AssertFalse(sNotifierSurvivor.bFreed);
		AssertTrue(pSurvivor->mpTest.IsNull());
		AssertSize(1, pSurvivor->NumHeapFroms());
		AssertSize(3, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();

		pSurvivor = NULL;
		AssertTrue(pRoot->RemoveAll());
		AssertTrue(sNotifierSurvivor.bFreed);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNestedRemoval(void)
{
	STestObjectFreedNotifier	sNotifierObject;
	STestObjectFreedNotifier	sNotifierHolder;
	STestObjectFreedNotifier	sNotifierReleased;

	ObjectsInit();
	{
		Ptr<CTestObject>					pObject;
		Ptr<CTestNesHolderReleaseObject>	pHolder;
		Ptr<CTestObject>					pReleased;

		//The holder depends on the Object so the Object is freed in the second batch.
		//When the holder is freed in the first batch it releases an Object that points to the Object.
		//Freeing the released Object finds the Object again and must not free it a second time.
		pObject = OPMalloc<CTestObject>(&sNotifierObject);
		pHolder = OPMalloc<CTestNesHolderReleaseObject>(&sNotifierHolder, pObject);
		pReleased = OPMalloc<CTestObject>(&sNotifierReleased);
		pHolder->mpReleasedOnFree = pReleased;
		pReleased->mpTest = pObject;
		pObject->mpObject = pHolder;
		pHolder = NULL;
		pReleased = NULL;
		AssertSize(3, gcObjects.NumMemoryIndexes());
	}
	AssertTrue(sNotifierObject.bFreed);
	AssertTrue(sNotifierHolder.bFreed);
	AssertTrue(sNotifierReleased.bFreed);
	AssertFalse(sNotifierHolder.bDependsOnFreedFirst);
	AssertSize(0, gcObjects.NumMemoryIndexes());
	gcObjects.ValidateObjectsConsistency();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The object system keeps a distance calculator for each removal under
// way (FromRemoved's scratch arrays, HCP65's HCP65CleanupPlan1.txt step
// 2a): a holder freed from the stack lets go, in its Free, of an object
// the root still holds, which works that removal out on a second one
// while the first's is still being used.  More removals, nested or not,
// make no more.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNestedCalculators(void)
{
	STestObjectFreedNotifier	sNotifierHolder;
	size						i;
	size						uiRoot;

	ObjectsInit();
	{
		Ptr<CRoot>							pRoot;
		Ptr<CTestNesHolderReleaseObject>	pHolder;
		Ptr<CPointerContainer>				pKept;
		Ptr<CPointerContainer>				pDropped;

		pRoot = ORoot();
		uiRoot = gcObjects.NumMemoryIndexes();
		//One if setting the root up ran a removal, as the W65C816's build does: its count, not its depth.
		AssertTrue(gcObjects.NumDistCalculators() <= 1);

		pKept = OPMalloc<CPointerContainer>();
		pRoot->Add(pKept);
		for (i = 0; i < 3; i++)
		{
			pHolder = OPMalloc<CTestNesHolderReleaseObject>(&sNotifierHolder, Ptr<CTestObject>());
			pHolder->mpReleasedOnFree = pKept;
			pHolder = NULL;
			AssertTrue(sNotifierHolder.bFreed);
			AssertSize(2, gcObjects.NumDistCalculators());
		}
		AssertTrue(pKept.IsNotNull());

		for (i = 0; i < 10; i++)
		{
			pDropped = OPMalloc<CPointerContainer>();
			pKept->mp = pDropped;
			pDropped = NULL;
			pKept->mp = NULL;
		}
		AssertSize(2, gcObjects.NumDistCalculators());
		AssertSize(uiRoot + 1, gcObjects.NumMemoryIndexes());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A graph bigger than a calculator keeps arrays for (its arrays give the
// memory back when the calculation ends) freed, then small ones: each
// calculation starts from empty arrays, whatever the last one left.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingLargeThenSmall(void)
{
	size						i;
	size						uiObjects;
	size						uiRoot;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		pFirst;
		Ptr<CPointerContainer>		pLast;
		Ptr<CPointerContainer>		pNext;

		pRoot = ORoot();
		uiRoot = gcObjects.NumMemoryIndexes();
		uiObjects = 3000;
		pFirst = OPMalloc<CPointerContainer>();
		pRoot->Add(pFirst);
		pLast = pFirst;
		for (i = 1; i < uiObjects; i++)
		{
			pNext = OPMalloc<CPointerContainer>();
			pLast->mp = pNext;
			pLast = pNext;
		}
		pLast = NULL;
		pNext = NULL;
		AssertSize(uiRoot + uiObjects, gcObjects.NumMemoryIndexes());

		pFirst->mp = NULL;
		AssertSize(uiRoot + 1, gcObjects.NumMemoryIndexes());

		for (i = 0; i < 5; i++)
		{
			pNext = OPMalloc<CPointerContainer>();
			pFirst->mp = pNext;
			pNext = NULL;
			AssertSize(uiRoot + 2, gcObjects.NumMemoryIndexes());
			pFirst->mp = NULL;
			AssertSize(uiRoot + 1, gcObjects.NumMemoryIndexes());
		}
		AssertSize(1, gcObjects.NumDistCalculators());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingCollection(bool bExplicitKill)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	size						uiNumChildrenWhenFreed;

	uiNumChildrenWhenFreed = 99;
	ObjectsInit();
	{
		Ptr<CTestObject>		pObject;
		Ptr<CTestArrayObject>	pHolder;

		pObject = OPMalloc<CTestObject>(&sFreeNotifierObject);
		pHolder = OPMalloc<CTestArrayObject>(0);
		pHolder->mpuiNumChildrenWhenFreed = &uiNumChildrenWhenFreed;
		pHolder->maChildren.Add(pObject);

		//The holder is only reachable through the Object in its array.
		pObject->mpObject = pHolder;
		pHolder = NULL;
		AssertSize(2, gcObjects.NumMemoryIndexes());

		if (bExplicitKill)
		{
			pObject->Kill();
		}
		else
		{
			pObject = NULL;
		}
		AssertTrue(sFreeNotifierObject.bFreed);
		AssertSize(0, gcObjects.NumMemoryIndexes());
	}

	if (bExplicitKill)
	{
		//KillInternal only puts back pointer fields from Objects killed with the killed Object, not collection entries.
		//So the holder's array has already lost the killed Object when the holder is freed.
		AssertSize(0, uiNumChildrenWhenFreed);
	}
	else
	{
		AssertSize(1, uiNumChildrenWhenFreed);
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingObjectsKill(bool bHolderFirst)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	STestObjectFreedNotifier	sFreeNotifierHolder;

	ObjectsInit();
	{
		Ptr<CTestObject>	pObject;

		//Rooted so both are still alive when Objects is killed.
		TestObjectFreeOrderingAllocate(bHolderFirst, pObject, &sFreeNotifierObject, &sFreeNotifierHolder);
		ORoot()->Add(pObject);
	}
	AssertFalse(sFreeNotifierObject.bFreed);
	AssertFalse(sFreeNotifierHolder.bFreed);

	ObjectsFlush();
	ObjectsKill();

	//The holder has a Nes pointer to the Object so it must be freed first, whatever the order they were allocated in.
	AssertTrue(sFreeNotifierObject.bFreed);
	AssertTrue(sFreeNotifierHolder.bFreed);
	AssertFalse(sFreeNotifierHolder.bDependsOnFreedFirst);
	//Nothing is deallocated until every Object has been freed so the Object still points to the holder.
	AssertFalse(sFreeNotifierObject.bObjectNullWhenFreed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingUnloadAll(bool bHolderFirst)
{
	STestObjectFreedNotifier	sFreeNotifierObject;
	STestObjectFreedNotifier	sFreeNotifierHolder;

	ObjectsInit();
	{
		Ptr<CTestObject>	pObject;

		TestObjectFreeOrderingAllocate(bHolderFirst, pObject, &sFreeNotifierObject, &sFreeNotifierHolder);
		ORoot()->Add(pObject);
	}
	AssertFalse(sFreeNotifierObject.bFreed);
	AssertFalse(sFreeNotifierHolder.bFreed);

	gcObjects.UnloadAll();

	AssertTrue(sFreeNotifierObject.bFreed);
	AssertTrue(sFreeNotifierHolder.bFreed);
	AssertFalse(sFreeNotifierHolder.bDependsOnFreedFirst);
	AssertFalse(sFreeNotifierObject.bObjectNullWhenFreed);
	AssertSize(0, gcObjects.NumMemoryIndexes());

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingObjectsKillNestedRemoval(void)
{
	STestObjectFreedNotifier	sNotifierObject;
	STestObjectFreedNotifier	sNotifierHolder;
	STestObjectFreedNotifier	sNotifierReleased;

	ObjectsInit();
	{
		Ptr<CTestObject>					pObject;
		Ptr<CTestNesHolderReleaseObject>	pHolder;
		Ptr<CTestObject>					pReleased;

		//As TestObjectFreeOrderingNestedRemoval but everything is still rooted when Objects is killed.
		//Releasing an Object while Objects is being killed must not remove it a second time.
		pObject = OPMalloc<CTestObject>(&sNotifierObject);
		pHolder = OPMalloc<CTestNesHolderReleaseObject>(&sNotifierHolder, pObject);
		pReleased = OPMalloc<CTestObject>(&sNotifierReleased);
		pHolder->mpReleasedOnFree = pReleased;
		pReleased->mpTest = pObject;
		pObject->mpObject = pHolder;
		ORoot()->Add(pObject);
	}
	AssertSize(5, gcObjects.NumMemoryIndexes());

	ObjectsFlush();
	ObjectsKill();

	AssertTrue(sNotifierObject.bFreed);
	AssertTrue(sNotifierHolder.bFreed);
	AssertTrue(sNotifierReleased.bFreed);
	AssertFalse(sNotifierHolder.bDependsOnFreedFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// Objects freed together are freed in the order the walk finds them, not
// by address: allocated last to first, a chain cut from the root is still
// freed from its start.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingDiscoveryOrder(void)
{
	STestObjectFreedNotifier	sNotifierA;
	STestObjectFreedNotifier	sNotifierB;
	STestObjectFreedNotifier	sNotifierC;
	uint32						uiBefore;

	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CTestObject>	pA;
		Ptr<CTestObject>	pB;
		Ptr<CTestObject>	pC;

		pRoot = ORoot();
		pC = OPMalloc<CTestObject>(&sNotifierC);
		pB = OPMalloc<CTestObject>(&sNotifierB);
		pA = OPMalloc<CTestObject>(&sNotifierA);
		pA->mpTest = pB;
		pB->mpTest = pC;
		pRoot->Add(pA);
		pB = NULL;
		pC = NULL;

		uiBefore = guiTestObjectsFreed;
		pRoot->Remove(pA);
		pA = NULL;
		AssertInt(uiBefore + 1, sNotifierA.uiFreedOrder);
		AssertInt(uiBefore + 2, sNotifierB.uiFreedOrder);
		AssertInt(uiBefore + 3, sNotifierC.uiFreedOrder);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chain of Nes pointers (Holder needs B, which needs C) is freed holder
// first, even when C is found before B.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNesChain(void)
{
	STestObjectFreedNotifier	sNotifierHolder;
	STestObjectFreedNotifier	sNotifierB;
	STestObjectFreedNotifier	sNotifierC;
	CMemoryFile					cLog;
	SLogConfig					sLogConfig;
	char						szLogged[1024];

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CArrayObject>			pArray;
		Ptr<CTestNesChainObject>	pHolder;
		Ptr<CTestNesChainObject>	pB;
		Ptr<CTestNesChainObject>	pC;

		//  Root -> Array -> C
		//             \---> Holder =Nes=> B =Nes=> C
		pRoot = ORoot();
		pArray = OPMalloc<CArrayObject>();
		pHolder = OPMalloc<CTestNesChainObject>(&sNotifierHolder);
		pB = OPMalloc<CTestNesChainObject>(&sNotifierB);
		pC = OPMalloc<CTestNesChainObject>(&sNotifierC);
		pHolder->mpNeeds = pB;
		pB->mpNeeds = pC;
		pArray->Add(pC);
		pArray->Add(pHolder);
		pRoot->Add(pArray);
		pHolder = NULL;
		pB = NULL;
		pC = NULL;

		StartCapturingLog(&cLog, &sLogConfig);
		pRoot->Remove(pArray);
		pArray = NULL;
		StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
		AssertString("", szLogged);
		AssertTrue(sNotifierHolder.bFreed);
		AssertTrue(sNotifierB.bFreed);
		AssertTrue(sNotifierC.bFreed);
		AssertTrue(sNotifierHolder.uiFreedOrder < sNotifierB.uiFreedOrder);
		AssertTrue(sNotifierB.uiFreedOrder < sNotifierC.uiFreedOrder);
		AssertFalse(sNotifierHolder.bDependsOnFreedFirst);
		AssertFalse(sNotifierB.bDependsOnFreedFirst);
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A long chain of Nes pointers found from its end is freed from its start,
// and two holders needing the same object are both freed before it, with
// nothing logged.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNesLongChain(void)
{
	STestObjectFreedNotifier	asNotifiers[40];
	STestObjectFreedNotifier	sNotifierH1;
	STestObjectFreedNotifier	sNotifierH2;
	STestObjectFreedNotifier	sNotifierB;
	STestObjectFreedNotifier	sNotifierC;
	CMemoryFile					cLog;
	SLogConfig					sLogConfig;
	char						szLogged[1024];
	size						i;
	bool						bInOrder;
	bool						bAllFreed;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CArrayObject>			pArray;
		Ptr<CTestNesChainObject>	apChain[40];
		Ptr<CTestNesChainObject>	pH1;
		Ptr<CTestNesChainObject>	pH2;
		Ptr<CTestNesChainObject>	pB;
		Ptr<CTestNesChainObject>	pC;

		//  Root -> Array -> 39, 38 ... 0 and 0 =Nes=> 1 =Nes=> ... =Nes=> 39
		pRoot = ORoot();
		pArray = OPMalloc<CArrayObject>();
		for (i = 0; i < 40; i++)
		{
			apChain[i] = OPMalloc<CTestNesChainObject>(&asNotifiers[i]);
		}
		for (i = 0; i < 39; i++)
		{
			apChain[i]->mpNeeds = apChain[i + 1];
		}
		for (i = 40; i > 0; i--)
		{
			pArray->Add(apChain[i - 1]);
			apChain[i - 1] = NULL;
		}

		//  Array -> C, B, H1, H2 and H1 =Nes=> B, H2 =Nes=> B, B =Nes=> C
		pH1 = OPMalloc<CTestNesChainObject>(&sNotifierH1);
		pH2 = OPMalloc<CTestNesChainObject>(&sNotifierH2);
		pB = OPMalloc<CTestNesChainObject>(&sNotifierB);
		pC = OPMalloc<CTestNesChainObject>(&sNotifierC);
		pH1->mpNeeds = pB;
		pH2->mpNeeds = pB;
		pB->mpNeeds = pC;
		pArray->Add(pC);
		pArray->Add(pB);
		pArray->Add(pH1);
		pArray->Add(pH2);
		pH1 = NULL;
		pH2 = NULL;
		pB = NULL;
		pC = NULL;
		pRoot->Add(pArray);

		StartCapturingLog(&cLog, &sLogConfig);
		pRoot->Remove(pArray);
		pArray = NULL;
		StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
		AssertString("", szLogged);

		bAllFreed = true;
		bInOrder = true;
		for (i = 0; i < 40; i++)
		{
			bAllFreed &= asNotifiers[i].bFreed;
			bAllFreed &= !asNotifiers[i].bDependsOnFreedFirst;
			if ((i > 0) && (asNotifiers[i - 1].uiFreedOrder >= asNotifiers[i].uiFreedOrder))
			{
				bInOrder = false;
			}
		}
		AssertTrue(bAllFreed);
		AssertTrue(bInOrder);

		AssertTrue(sNotifierC.bFreed);
		AssertTrue(sNotifierH1.uiFreedOrder < sNotifierB.uiFreedOrder);
		AssertTrue(sNotifierH2.uiFreedOrder < sNotifierB.uiFreedOrder);
		AssertTrue(sNotifierB.uiFreedOrder < sNotifierC.uiFreedOrder);
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Objects that need each other (a Nes cycle) can't be ordered: it is an
// error, and they are freed anyway.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNesCycle(void)
{
	STestObjectFreedNotifier	sNotifierA;
	STestObjectFreedNotifier	sNotifierB;
	STestObjectFreedNotifier	sNotifierC;
	CMemoryFile					cLog;
	SLogConfig					sLogConfig;
	char						szLogged[1024];

	ObjectsInit();
	{
		Ptr<CTestNesChainObject>	pA;
		Ptr<CTestNesChainObject>	pB;
		Ptr<CTestNesChainObject>	pC;

		//  A =Nes=> B =Nes=> C =Nes=> B
		pA = OPMalloc<CTestNesChainObject>(&sNotifierA);
		pB = OPMalloc<CTestNesChainObject>(&sNotifierB);
		pC = OPMalloc<CTestNesChainObject>(&sNotifierC);
		pA->mpNeeds = pB;
		pB->mpNeeds = pC;
		pC->mpNeeds = pB;
		pB = NULL;
		pC = NULL;

		StartCapturingLog(&cLog, &sLogConfig);
		pA = NULL;
		StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
		AssertTrue(strstr(szLogged, "hold Nes pointers to each other in a cycle") != NULL);
		AssertTrue(sNotifierA.bFreed);
		AssertTrue(sNotifierB.bFreed);
		AssertTrue(sNotifierC.bFreed);
		AssertFalse(sNotifierA.bDependsOnFreedFirst);
		AssertSize(0, gcObjects.NumMemoryIndexes());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object with a Nes pointer to itself isn't a cycle: it is freed after
// what needs it (here a chain, so the Nes pointed to objects are ordered),
// and nothing is logged.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNesToItself(void)
{
	STestObjectFreedNotifier	sNotifierA;
	STestObjectFreedNotifier	sNotifierB;
	STestObjectFreedNotifier	sNotifierC;
	CMemoryFile					cLog;
	SLogConfig					sLogConfig;
	char						szLogged[1024];

	ObjectsInit();
	{
		Ptr<CTestNesChainObject>	pA;
		Ptr<CTestNesChainObject>	pB;
		Ptr<CTestNesChainObject>	pC;

		//  A =Nes=> B =Nes=> C =Nes=> C
		pA = OPMalloc<CTestNesChainObject>(&sNotifierA);
		pB = OPMalloc<CTestNesChainObject>(&sNotifierB);
		pC = OPMalloc<CTestNesChainObject>(&sNotifierC);
		pA->mpNeeds = pB;
		pB->mpNeeds = pC;
		pC->mpNeeds = pC;
		pB = NULL;
		pC = NULL;

		StartCapturingLog(&cLog, &sLogConfig);
		pA = NULL;
		StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
		AssertString("", szLogged);
		AssertTrue(sNotifierA.uiFreedOrder < sNotifierB.uiFreedOrder);
		AssertTrue(sNotifierB.uiFreedOrder < sNotifierC.uiFreedOrder);
		AssertSize(0, gcObjects.NumMemoryIndexes());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object allocated and dropped in a Free is freed too.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingAllocateInFree(void)
{
	STestObjectFreedNotifier	sAllocated;
	void*						pvAllocated;

	ObjectsInit();
	{
		Ptr<CArrayObject>		pFrom;
		Ptr<CTestFreeRemover>	pAllocator;
		CPointer				pFirst;

		pFrom = OPMalloc<CArrayObject>();
		ORoot()->Add(pFrom);
		pAllocator = OPMalloc<CTestFreeRemover>(Null<CArrayObject>(), &sAllocated);
		pFrom->Add(pAllocator);
		pAllocator = NULL;
		pvAllocated = NULL;
		gppvTestFreeRemoverAllocated = &pvAllocated;
		pFirst = pFrom->Get(0);
		pFrom->Remove(pFirst);
		pFirst = NULL;
		gppvTestFreeRemoverAllocated = NULL;
		AssertNotNull(pvAllocated);
		AssertSize(3, gcObjects.NumMemoryIndexes());
		AssertTrue(sAllocated.bFreed);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Free that starts another removal: freeing pRemover takes pAllocator out
// of an array, so it is freed in a later batch, after the first batch
// (pHolder, pFreed and pRemover) has been deallocated.  pAllocator's Free
// allocates an object and drops it.  The object can land where one of the
// first batch was (pHolder, in a 64 bit build); it is freed all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrderingNestedRemovalReusedAddress(void)
{
	STestObjectFreedNotifier	sFreed;
	STestObjectFreedNotifier	sAllocated;
	void*						pvAllocated;

	ObjectsInit();
	{
		Ptr<CArrayObject>		pHolder;
		Ptr<CArrayObject>		pFrom;
		Ptr<CTestObject>		pFreed;
		Ptr<CTestFreeRemover>	pRemover;
		Ptr<CTestFreeRemover>	pAllocator;
		size					uiIndexes;

		pFrom = OPMalloc<CArrayObject>();
		ORoot()->Add(pFrom);
		pAllocator = OPMalloc<CTestFreeRemover>(Null<CArrayObject>(), &sAllocated);
		pFrom->Add(pAllocator);

		pHolder = OPMalloc<CArrayObject>();
		ORoot()->Add(pHolder);
		pFreed = OPMalloc<CTestObject>(&sFreed);
		pHolder->Add(pFreed);
		pRemover = OPMalloc<CTestFreeRemover>(pFrom, (STestObjectFreedNotifier*)NULL);
		pHolder->Add(pRemover);

		pvAllocated = NULL;
		gppvTestFreeRemoverAllocated = &pvAllocated;
		pFreed = NULL;
		pRemover = NULL;
		pAllocator = NULL;
		uiIndexes = gcObjects.NumMemoryIndexes();

		AssertTrue(ORoot()->Remove(pHolder));
		pHolder = NULL;
		gppvTestFreeRemoverAllocated = NULL;

		AssertTrue(sFreed.bFreed);
		AssertNotNull(pvAllocated);
		AssertSize(uiIndexes - 4, gcObjects.NumMemoryIndexes());
		AssertTrue(sAllocated.bFreed);
		AssertTrue(pFrom->IsEmpty());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectFreeOrdering(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestObjectFreeOrderingOutOfOrderOnStack();
	TestObjectFreeOrderingScopeExit(false);
	TestObjectFreeOrderingScopeExit(true);
	TestObjectFreeOrderingExplicitKill(false);
	TestObjectFreeOrderingExplicitKill(true);
	TestObjectFreeOrderingCollection(false);
	TestObjectFreeOrderingCollection(true);
	TestObjectFreeOrderingStackKill();
	TestObjectFreeOrderingExplicitKillTwoPointers();
	TestObjectFreeOrderingExplicitKillEmbeddedPointer();
	TestObjectFreeOrderingExplicitKillSurvivor();
	TestObjectFreeOrderingNestedRemoval();
	TestObjectFreeOrderingNestedCalculators();
	TestObjectFreeOrderingLargeThenSmall();
	TestObjectFreeOrderingAllocateInFree();
	TestObjectFreeOrderingNestedRemovalReusedAddress();
	TestObjectFreeOrderingObjectsKill(false);
	TestObjectFreeOrderingObjectsKill(true);
	TestObjectFreeOrderingUnloadAll(false);
	TestObjectFreeOrderingUnloadAll(true);
	TestObjectFreeOrderingObjectsKillNestedRemoval();
	TestObjectFreeOrderingDiscoveryOrder();
	TestObjectFreeOrderingNesChain();
	TestObjectFreeOrderingNesLongChain();
	TestObjectFreeOrderingNesCycle();
	TestObjectFreeOrderingNesToItself();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

