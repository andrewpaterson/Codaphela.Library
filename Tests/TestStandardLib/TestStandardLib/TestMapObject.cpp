#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/IndexObject.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/SetObject.h"
#include "TestLib/Assert.h"
#include "TestMapObject.h"
#include "NamedObjectTestClasses.h"
#include "TestEmbedded.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectAddConstructors(void)
{
	gcObjects.AddConstructor<CTestSaveableObject1>();
	gcObjects.AddConstructor<CTestObject>();
	gcObjects.AddConstructor<CPointerContainer>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPut(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shnerp", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("booger", &sNotifier6);
		pMap->Put(pKey1, OPMalloc<CTestObject>(&sNotifier1));
		pMap->Put(pKey2, OPMalloc<CTestObject>(&sNotifier2));
		pMap->Put(pKey3, OPMalloc<CTestObject>(&sNotifier3));

		AssertSize(3, pMap->NumElements());
		AssertSize(9, gcObjects.NumMemoryIndexes());

		pMap = NULL;
		AssertSize(9, gcObjects.NumMemoryIndexes());

		pMap = pRoot->GetFirst<CMapObject>();
		pValue1 = pMap->Get(pKey3);
		AssertPointer(&sNotifier3, pValue1->mpsFreedNotifier);
		pValue2 = pMap->Get(pKey2);
		AssertPointer(&sNotifier2, pValue2->mpsFreedNotifier);
		pValue3 = pMap->Get(pKey1);
		AssertPointer(&sNotifier1, pValue3->mpsFreedNotifier);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectDetachInHeap(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pMap->Put(OPNMalloc<CTestObject>("shnork", &sNotifier4), OPMalloc<CTestObject>(&sNotifier1));
		pMap->Put(OPNMalloc<CTestObject>("shnerp", &sNotifier5), OPMalloc<CTestObject>(&sNotifier2));
		pMap->Put(OPNMalloc<CTestObject>("booger", &sNotifier6), OPMalloc<CTestObject>(&sNotifier3));
		AssertFalse(sNotifier1.bFreed);
		AssertFalse(sNotifier2.bFreed);
		AssertFalse(sNotifier3.bFreed);
		AssertFalse(sNotifier4.bFreed);
		AssertFalse(sNotifier5.bFreed);
		AssertFalse(sNotifier6.bFreed);

		AssertSize(3, pMap->NumElements());
		AssertSize(9, gcObjects.NumMemoryIndexes());

		pRoot->RemoveAll();
		pMap = NULL;
		AssertSize(2, gcObjects.NumMemoryIndexes());
		AssertTrue(sNotifier1.bFreed);
		AssertTrue(sNotifier2.bFreed);
		AssertTrue(sNotifier3.bFreed);
		AssertTrue(sNotifier4.bFreed);
		AssertTrue(sNotifier5.bFreed);
		AssertTrue(sNotifier6.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectKillOnStack(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;

	ObjectsInit();
	{
		CMapObject					cMap;

		cMap.Init();
		cMap.Put(OPNMalloc<CTestObject>("shnork", &sNotifier4), OPMalloc<CTestObject>(&sNotifier1));
		cMap.Put(OPNMalloc<CTestObject>("shnerp", &sNotifier5), OPMalloc<CTestObject>(&sNotifier2));
		cMap.Put(OPNMalloc<CTestObject>("booger", &sNotifier6), OPMalloc<CTestObject>(&sNotifier3));
		AssertFalse(sNotifier1.bFreed);
		AssertFalse(sNotifier2.bFreed);
		AssertFalse(sNotifier3.bFreed);
		AssertFalse(sNotifier4.bFreed);
		AssertFalse(sNotifier5.bFreed);
		AssertFalse(sNotifier6.bFreed);

		AssertSize(3, cMap.NumElements());
		AssertSize(6, gcObjects.NumMemoryIndexes());

		cMap.Kill();

		AssertSize(0, gcObjects.NumMemoryIndexes());
		AssertTrue(sNotifier1.bFreed);
		AssertTrue(sNotifier2.bFreed);
		AssertTrue(sNotifier3.bFreed);
		AssertTrue(sNotifier4.bFreed);
		AssertTrue(sNotifier5.bFreed);
		AssertTrue(sNotifier6.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


CMapEntry TestMapObjectReturnMapEntry(STestObjectFreedNotifier* psNotifier3, STestObjectFreedNotifier* psNotifier4)
{
	CMapEntry			cEntry2;
	Ptr<CTestObject>	pValue3;
	Ptr<CTestObject>	pKey1;

	pValue3 = OPMalloc<CTestObject>(psNotifier3);
	pKey1 = OPNMalloc<CTestObject>("shnork", psNotifier4);

	cEntry2.Init(pKey1, pValue3);
	AssertTrue(cEntry2.ValidatePointersEmbedded());
	return cEntry2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectMapEntry(void)
{
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;

	ObjectsInit();
	{
		CMapEntry					cEntry1;

		cEntry1 = TestMapObjectReturnMapEntry(&sNotifier3, &sNotifier4);
		AssertTrue(cEntry1.ValidatePointersEmbedded());
		AssertFalse(sNotifier3.bFreed);
		AssertFalse(sNotifier4.bFreed);
	}
	AssertTrue(sNotifier3.bFreed);
	AssertTrue(sNotifier4.bFreed);

	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectIterate(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;
	STestObjectFreedNotifier	sNotifier7;
	STestObjectFreedNotifier	sNotifier8;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pKey4;
		Ptr<CTestObject>			pKey5;
		SMapIterator				sIter;
		CMapEntry					cEntry;
		const char*					aszNames[5] = { "shnork", "shniqu", "shnerp", "booger", "bozzul" };
		void*						apvValues[5];
		bool						abFound[5] = { false, false, false, false, false };
		size						i;
		size						iExpected;
		const char*					szName;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pValue3 = OPMalloc<CTestObject>(&sNotifier1);
		pValue2 = OPMalloc<CTestObject>(&sNotifier2);
		pValue1 = OPMalloc<CTestObject>(&sNotifier3);
		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shniqu", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("shnerp", &sNotifier6);
		pKey4 = OPNMalloc<CTestObject>("booger", &sNotifier7);
		pKey5 = OPNMalloc<CTestObject>("bozzul", &sNotifier8);
		pMap->Put(pKey1, pValue3);
		pMap->Put(pKey2, Null<CObject>());
		pMap->Put(pKey3, pValue2);
		pMap->Put(pKey4, pValue1);
		pMap->Put(pKey5, Null<CObject>());

		AssertSize(5, pMap->NumElements());
		AssertSize(11, gcObjects.NumMemoryIndexes());

		//A key whose value is NULL is in the map; a value is not a key.
		AssertTrue(pMap->Contains(pKey1));
		AssertTrue(pMap->Contains(pKey2));
		AssertTrue(pMap->Contains(pKey5));
		AssertFalse(pMap->Contains(pValue1));

		//The map is sorted by its keys' addresses, which are the allocator's business: the entries can come in any
		//order.
		cEntry.Init();
		apvValues[0] = &pValue3;
		apvValues[1] = NULL;
		apvValues[2] = &pValue2;
		apvValues[3] = &pValue1;
		apvValues[4] = NULL;
		cEntry = pMap->StartIteration(&sIter);
		for (i = 0; i < 5; i++)
		{
			AssertTrue(cEntry.Exists());
			szName = cEntry.Key().GetName();
			for (iExpected = 0; iExpected < 5; iExpected++)
			{
				if (strcmp(aszNames[iExpected], szName) == 0)
				{
					break;
				}
			}
			AssertTrue(iExpected < 5);
			AssertFalse(abFound[iExpected]);
			abFound[iExpected] = true;
			AssertPointer(apvValues[iExpected], &cEntry.Value());
			if (i < 4)
			{
				cEntry = pMap->Iterate(&sIter);
			}
		}

		cEntry = pMap->Iterate(&sIter);
		AssertFalse(cEntry.Exists());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectRemove(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shnerp", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("booger", &sNotifier6);
		pMap->Put(pKey1, OPMalloc<CTestObject>(&sNotifier3));
		pMap->Put(pKey2, OPMalloc<CTestObject>(&sNotifier2));
		pMap->Put(pKey3, OPMalloc<CTestObject>(&sNotifier1));

		AssertSize(3, pMap->NumElements());
		AssertSize(9, gcObjects.NumMemoryIndexes());

		pMap->Remove(pKey2);
		AssertSize(2, pMap->NumElements());
		AssertSize(8, gcObjects.NumMemoryIndexes());
		AssertFalse(sNotifier1.bFreed);
		AssertTrue(sNotifier2.bFreed);
		AssertFalse(sNotifier3.bFreed);
		AssertFalse(sNotifier4.bFreed);
		AssertFalse(sNotifier5.bFreed);
		AssertFalse(sNotifier6.bFreed);
		gcObjects.ValidateObjectsConsistency();
		pKey2 = NULL;
		AssertTrue(sNotifier5.bFreed);

		pValue1 = pMap->Get(pKey3);
		pMap->Remove(pKey3);
		AssertSize(1, pMap->NumElements());
		AssertSize(7, gcObjects.NumMemoryIndexes());
		AssertFalse(sNotifier1.bFreed);
		AssertTrue(sNotifier2.bFreed);
		AssertFalse(sNotifier3.bFreed);
		AssertFalse(sNotifier4.bFreed);
		AssertTrue(sNotifier5.bFreed);
		AssertFalse(sNotifier6.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectDetachOnStack(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;

	ObjectsInit();
	{
		bool						bExists;
		SMapIterator				sIter;
		CTestObject*				pcKey;
		CTestObject*				pcValue;

		{
			CMapObject			cMap;

			cMap.Init();
			cMap.Put(OPNMalloc<CTestObject>("shnork", &sNotifier4), OPMalloc<CTestObject>(&sNotifier1));
			cMap.Put(OPNMalloc<CTestObject>("shnerp", &sNotifier5), OPMalloc<CTestObject>(&sNotifier2));
			cMap.Put(OPNMalloc<CTestObject>("booger", &sNotifier6), OPMalloc<CTestObject>(&sNotifier3));
			AssertFalse(sNotifier1.bFreed);
			AssertFalse(sNotifier2.bFreed);
			AssertFalse(sNotifier3.bFreed);
			AssertFalse(sNotifier4.bFreed);
			AssertFalse(sNotifier5.bFreed);
			AssertFalse(sNotifier6.bFreed);
			AssertSize(3, cMap.NumElements());
			AssertSize(6, gcObjects.NumMemoryIndexes());

			bExists = cMap.GetUnknownMap()->StartIteration(&sIter, (CUnknown**)&pcKey, (CUnknown**)&pcValue);
			while (bExists)
			{
				AssertIntHex(0x7070707, pcKey->mi);
				AssertIntHex(0x7070707, pcValue->mi);
				bExists = cMap.GetUnknownMap()->Iterate(&sIter, (CUnknown**)&pcKey, (CUnknown**)&pcValue);
			}
		}

		AssertSize(0, gcObjects.NumMemoryIndexes());
		AssertTrue(sNotifier1.bFreed);
		AssertTrue(sNotifier2.bFreed);
		AssertTrue(sNotifier3.bFreed);
		AssertTrue(sNotifier4.bFreed);
		AssertTrue(sNotifier5.bFreed);
		AssertTrue(sNotifier6.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectGetPointerTos(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;
	STestObjectFreedNotifier	sNotifier7;
	STestObjectFreedNotifier	sNotifier8;

	ObjectsInit();
	{
		Ptr<CRoot>							pRoot;
		Ptr<CMapObject>						pMap;
		Ptr<CTestObject>					pValue1;
		Ptr<CTestObject>					pValue2;
		Ptr<CTestObject>					pValue3;
		Ptr<CTestObject>					pKey1;
		Ptr<CTestObject>					pKey2;
		Ptr<CTestObject>					pKey3;
		Ptr<CTestObject>					pKey4;
		Ptr<CTestObject>					pKey5;
		CArrayEmbeddedObjectPtr		apcTos;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pValue3 = OPMalloc<CTestObject>(&sNotifier1);
		pValue2 = OPMalloc<CTestObject>(&sNotifier2);
		pValue1 = OPMalloc<CTestObject>(&sNotifier3);
		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shniqu", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("shnerp", &sNotifier6);
		pKey4 = OPNMalloc<CTestObject>("booger", &sNotifier7);
		pKey5 = OPNMalloc<CTestObject>("bozzul", &sNotifier8);

		pMap->Put(pKey1, pValue3);
		pMap->Put(pKey2, Null<CObject>());
		pMap->Put(pKey3, pValue2);
		pMap->Put(pKey4, pValue1);
		pMap->Put(pKey5, Null<CObject>());

		AssertSize(5, pMap->NumElements());
		AssertSize(11, gcObjects.NumMemoryIndexes());

		apcTos.Init();
		pMap->GetPointerTos(&apcTos);
		AssertSize(8, apcTos.NumElements());
		AssertTrue(apcTos.ContainsVoidPtr(&pValue1));
		AssertTrue(apcTos.ContainsVoidPtr(&pValue2));
		AssertTrue(apcTos.ContainsVoidPtr(&pValue3));
		AssertTrue(apcTos.ContainsVoidPtr(&pKey1));
		AssertTrue(apcTos.ContainsVoidPtr(&pKey2));
		AssertTrue(apcTos.ContainsVoidPtr(&pKey3));
		AssertTrue(apcTos.ContainsVoidPtr(&pKey4));
		AssertTrue(apcTos.ContainsVoidPtr(&pKey5));
		apcTos.Kill();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPointerFromsHeap(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;
	STestObjectFreedNotifier	sNotifier7;
	STestObjectFreedNotifier	sNotifier8;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pKey4;
		Ptr<CTestObject>			pKey5;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pValue3 = OPMalloc<CTestObject>(&sNotifier1);
		pValue2 = OPMalloc<CTestObject>(&sNotifier2);
		pValue1 = OPMalloc<CTestObject>(&sNotifier3);
		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shnerp", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("booger", &sNotifier6);
		pMap->Put(pKey1, pValue1);
		pMap->Put(pKey2, pValue2);
		pMap->Put(pKey3, pValue3);
		AssertSize(1, pValue1->NumHeapFroms());
		AssertSize(1, pValue2->NumHeapFroms());
		AssertSize(1, pValue3->NumHeapFroms());
		AssertSize(1, pKey1->NumHeapFroms());
		AssertSize(1, pKey2->NumHeapFroms());
		AssertSize(1, pKey3->NumHeapFroms());
		AssertSize(3, pMap->NumElements());

		pMap->Remove(pKey3);
		AssertSize(1, pValue1->NumHeapFroms());
		AssertSize(1, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(1, pKey1->NumHeapFroms());
		AssertSize(1, pKey2->NumHeapFroms());
		AssertSize(0, pKey3->NumHeapFroms());
		AssertSize(2, pMap->NumElements());

		pMap->RemoveAll();
		AssertSize(0, pValue1->NumHeapFroms());
		AssertSize(0, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(0, pKey1->NumHeapFroms());
		AssertSize(0, pKey2->NumHeapFroms());
		AssertSize(0, pKey3->NumHeapFroms());
		AssertSize(0, pMap->NumElements());

		pKey4 = OPNMalloc<CTestObject>("abcde", &sNotifier7);
		pMap->Put(pKey4, pValue1);
		AssertSize(1, pValue1->NumHeapFroms());
		AssertSize(0, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(1, pKey4->NumHeapFroms());
		AssertSize(1, pMap->NumElements());

		pKey5 = OPNMalloc<CTestObject>("abcdf", &sNotifier8);
		pMap->Put(pKey5, pValue1);
		AssertSize(2, pValue1->NumHeapFroms());
		AssertSize(0, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(1, pKey4->NumHeapFroms());
		AssertSize(1, pKey5->NumHeapFroms());
		AssertSize(2, pMap->NumElements());

		pMap->Remove(pKey4);
		AssertSize(1, pValue1->NumHeapFroms());
		AssertSize(0, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(0, pKey4->NumHeapFroms());
		AssertSize(1, pKey5->NumHeapFroms());
		AssertSize(1, pMap->NumElements());

		pMap->Remove(pKey5);
		AssertSize(0, pValue1->NumHeapFroms());
		AssertSize(0, pValue2->NumHeapFroms());
		AssertSize(0, pValue3->NumHeapFroms());
		AssertSize(0, pKey4->NumHeapFroms());
		AssertSize(0, pKey5->NumHeapFroms());
		AssertSize(0, pMap->NumElements());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPointerFromsStack(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;
	STestObjectFreedNotifier	sNotifier7;
	STestObjectFreedNotifier	sNotifier8;

	ObjectsInit();
	{
		CMapObject					cMap;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pKey4;
		Ptr<CTestObject>			pKey5;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;
		CArrayStackPointerE32			apcFroms;
		SStackPointer*				psStack;

		cMap.Init();
		pValue3 = OPMalloc<CTestObject>(&sNotifier1);
		pValue2 = OPMalloc<CTestObject>(&sNotifier2);
		pValue1 = OPMalloc<CTestObject>(&sNotifier3);
		pKey1 = OPNMalloc<CTestObject>("shnork", &sNotifier4);
		pKey2 = OPNMalloc<CTestObject>("shnerp", &sNotifier5);
		pKey3 = OPNMalloc<CTestObject>("booger", &sNotifier6);
		cMap.Put(pKey1, pValue1);
		cMap.Put(pKey2, pValue2);
		cMap.Put(pKey3, pValue3);
		AssertSize(2, pValue1->NumStackFroms());
		AssertSize(2, pValue2->NumStackFroms());
		AssertSize(2, pValue3->NumStackFroms());
		AssertSize(2, pKey1->NumStackFroms());
		AssertSize(2, pKey2->NumStackFroms());
		AssertSize(2, pKey3->NumStackFroms());
		AssertSize(3, cMap.NumElements());
		apcFroms.Init();
		pValue1->GetStackFroms(&apcFroms);
		psStack = apcFroms.Get(0);  //Newest first.
		AssertTrue(psStack->eType == SPT_Collection);
		AssertPointer(&cMap, psStack->u.pcCollection);
		psStack = apcFroms.Get(1);
		AssertTrue(psStack->eType == SPT_Pointer);
		AssertPointer(pValue1.This(), psStack->u.pcPointer);
		apcFroms.Kill();

		cMap.Remove(pKey3);
		AssertSize(2, pValue1->NumStackFroms());
		AssertSize(2, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(2, pKey1->NumStackFroms());
		AssertSize(2, pKey2->NumStackFroms());
		AssertSize(1, pKey3->NumStackFroms());
		AssertSize(2, cMap.NumElements());

		cMap.RemoveAll();
		AssertSize(1, pValue1->NumStackFroms());
		AssertSize(1, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(1, pKey1->NumStackFroms());
		AssertSize(1, pKey2->NumStackFroms());
		AssertSize(1, pKey3->NumStackFroms());
		AssertSize(0, cMap.NumElements());

		pKey4 = OPNMalloc<CTestObject>("abcde", &sNotifier7);
		cMap.Put(pKey4, pValue1);
		AssertSize(2, pValue1->NumStackFroms());
		AssertSize(1, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(2, pKey4->NumStackFroms());
		AssertSize(1, cMap.NumElements());

		pKey5 = OPNMalloc<CTestObject>("abcdf", &sNotifier8);
		cMap.Put(pKey5, pValue1);
		AssertSize(3, pValue1->NumStackFroms());
		AssertSize(1, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(2, pKey4->NumStackFroms());
		AssertSize(2, pKey5->NumStackFroms());
		AssertSize(2, cMap.NumElements());

		cMap.Remove(pKey4);
		AssertSize(2, pValue1->NumStackFroms());
		AssertSize(1, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(1, pKey4->NumStackFroms());
		AssertSize(2, pKey5->NumStackFroms());
		AssertSize(1, cMap.NumElements());

		cMap.Remove(pKey5);
		AssertSize(1, pValue1->NumStackFroms());
		AssertSize(1, pValue2->NumStackFroms());
		AssertSize(1, pValue3->NumStackFroms());
		AssertSize(1, pKey4->NumStackFroms());
		AssertSize(1, pKey5->NumStackFroms());
		AssertSize(0, cMap.NumElements());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPutOverwrite(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		bool						bResult;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pKey1 = OPNMalloc<CTestObject>("1", &sNotifier3);
		pValue2 = OPMalloc<CTestObject>(&sNotifier2);
		pValue1 = OPMalloc<CTestObject>(&sNotifier1);
		bResult = pMap->Put(pKey1, pValue2);
		gcObjects.ValidateObjectsConsistency();
		AssertTrue(bResult);
		AssertSize(1, pMap->NumElements());
		AssertSize(6, gcObjects.NumMemoryIndexes());
		pValue2 = NULL;
		AssertFalse(sNotifier2.bFreed);

		bResult = pMap->Put(pKey1, pValue1);
		gcObjects.ValidateObjectsConsistency();
		AssertTrue(bResult);
		AssertSize(1, pMap->NumElements());
		AssertSize(5, gcObjects.NumMemoryIndexes());
		AssertTrue(sNotifier2.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Putting a key that is already in the map must not give the key another
// from: the map holds it once, and removing it must free it.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPutSameKeyAgain(void)
{
	STestObjectFreedNotifier	sKeyNotifier;
	STestObjectFreedNotifier	sValue1Notifier;
	STestObjectFreedNotifier	sValue2Notifier;

	ObjectsInit();
	{
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;

		pMap = OPMalloc<CMapObject>();
		ORoot()->Add(pMap);

		pKey = OPMalloc<CTestObject>(&sKeyNotifier);
		pValue1 = OPMalloc<CTestObject>(&sValue1Notifier);
		pValue2 = OPMalloc<CTestObject>(&sValue2Notifier);

		AssertTrue(pMap->Put(pKey, pValue1));
		AssertTrue(pMap->Put(pKey, pValue2));
		AssertTrue(pMap->Put(pKey, pValue2));
		gcObjects.ValidateObjectsConsistency();
		AssertSize(1, pMap->NumElements());
		AssertSize(1, pKey->NumHeapFroms());
		AssertSize(1, pValue2->NumHeapFroms());
		AssertSize(0, pValue1->NumHeapFroms());
		AssertInt(3, pKey->GetDistToRoot());
		AssertInt(3, pValue2->GetDistToRoot());

		pValue1 = NULL;
		AssertTrue(sValue1Notifier.bFreed);
		pValue2 = NULL;
		AssertFalse(sValue2Notifier.bFreed);

		AssertTrue(pMap->Remove(pKey));
		AssertSize(0, pKey->NumHeapFroms());
		AssertTrue(sValue2Notifier.bFreed);
		AssertFalse(sKeyNotifier.bFreed);
		pKey = NULL;
		AssertTrue(sKeyNotifier.bFreed);
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Putting a value again through a pointer held by the value itself:
// nothing else holds it, so taking its from away before putting it back
// would free it.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPutSameValueFromItsOwnPointer(void)
{
	STestObjectFreedNotifier	sKeyNotifier;
	STestObjectFreedNotifier	sValueNotifier;

	ObjectsInit();
	{
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey;
		Ptr<CTestObject>			pValue;
		CTestObject*				pcValue;

		pMap = OPMalloc<CMapObject>();
		ORoot()->Add(pMap);
		pKey = OPMalloc<CTestObject>(&sKeyNotifier);
		pValue = OPMalloc<CTestObject>(&sValueNotifier);
		pValue->mpTest = pValue;
		AssertTrue(pMap->Put(pKey, pValue));
		pcValue = &pValue;
		pValue = NULL;

		AssertTrue(pMap->Put(pKey, pcValue->mpTest));
		AssertFalse(sValueNotifier.bFreed);
		AssertPointer(pcValue, pMap->Get(pKey).Object());
		AssertSize(2, pcValue->NumHeapFroms());
		AssertSize(1, pKey->NumHeapFroms());
		AssertInt(3, pcValue->GetDistToRoot());
		gcObjects.ValidateObjectsConsistency();

		AssertTrue(pMap->Remove(pKey));
		AssertTrue(sValueNotifier.bFreed);
		pKey = NULL;
		AssertTrue(sKeyNotifier.bFreed);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectExternalSerialisation()
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = "Output" _FS_ "MapObjectExternalSerialisation";

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	DataOrderersInit();
	ObjectsInit();
	TestMapObjectAddConstructors();
	{
		Ptr<CPointerContainer>			pContainer1;
		Ptr<CPointerContainer>			pContainer2;
		Ptr<CPointerContainer>			pContainer3;
		Ptr<CTestObject>				pObject;
		Ptr<CMapObject>					pMapObject;
		CExternalObjectSerialiser		cSerialiser;
		CChunkFileObjectWriter			cWriter;
		CExternalObjectDeserialiser		cDeserialiser;
		CChunkFileSystemObjectReader 	cReader;

		pObject = OPMalloc<CTestObject>();
		pContainer2 = OPMalloc<CPointerContainer>(pObject);
		pContainer1 = OPMalloc<CPointerContainer>(pContainer2);
		pContainer3 = OPMalloc<CPointerContainer>(Null());
		pMapObject = OPNMalloc<CMapObject>("Orbis");
		pMapObject->Put(OPMalloc<CString>("Hun"), pContainer1);
		pMapObject->Put(OPMalloc<CString>("Koya"), pContainer2);
		pMapObject->Put(OPMalloc<CString>("Tokka"), pContainer3);

		AssertLong(8, gcObjects.NumMemoryIndexes());
		AssertSize(3, pMapObject->NumElements());

		cWriter.Init(szDirectory, "", "File");
		cSerialiser.Init(&cWriter);
		cSerialiser.Write(&pMapObject);
		cSerialiser.Kill();
		cWriter.Kill();
	}
	ObjectsKill(false);
	ObjectsInit();
	{
		Ptr<CString>					pKey;
		Ptr<CString>					pKey1;
		Ptr<CString>					pKey2;
		Ptr<CString>					pKey3;
		size							i;
		Ptr<CPointerContainer>			pValue1;
		Ptr<CPointerContainer>			pValue2;
		Ptr<CPointerContainer>			pValue3;
		Ptr<CMapObject>					pMapObject;
		CChunkFileObjectWriter			cWriter;
		CExternalObjectDeserialiser		cDeserialiser;
		CChunkFileSystemObjectReader 	cReader;
		SMapIterator					sIter;
		CMapEntry						cEntry;

		cReader.Init(szDirectory, "File");
		cDeserialiser.Init(&cReader, false, &gcObjects);
		pMapObject = cDeserialiser.Read("Orbis");
		AssertNotNull(&pMapObject);
		AssertLong(8, gcObjects.NumMemoryIndexes());
		AssertSize(3, pMapObject->NumElements());
		cDeserialiser.Kill();
		cReader.Kill();

		//A map is in the order of its keys' addresses, which is the allocator's business: each key is found by what
		//it says.
		cEntry = pMapObject->StartIteration(&sIter);
		for (i = 0; i < 3; i++)
		{
			pKey = cEntry.Key();
			AssertTrue(pKey.IsNotNull());
			AssertString("CString", pKey->ClassName());
			if (strcmp(pKey->Text(), "Hun") == 0)
			{
				pKey1 = pKey;
			}
			else if (strcmp(pKey->Text(), "Koya") == 0)
			{
				pKey2 = pKey;
			}
			else if (strcmp(pKey->Text(), "Tokka") == 0)
			{
				pKey3 = pKey;
			}
			cEntry = pMapObject->Iterate(&sIter);
		}
		pKey = NULL;
		AssertTrue(pKey1.IsNotNull());
		AssertTrue(pKey2.IsNotNull());
		AssertTrue(pKey3.IsNotNull());
		pValue1 = pMapObject->Get(pKey1);
		pValue2 = pMapObject->Get(pKey2);
		pValue3 = pMapObject->Get(pKey3);
		AssertTrue(pValue1.IsNotNull());
		AssertTrue(pValue2.IsNotNull());
		AssertTrue(pValue3.IsNotNull());
		AssertString("CPointerContainer", pValue1->ClassName());
		AssertString("CPointerContainer", pValue2->ClassName());
		AssertString("CPointerContainer", pValue3->ClassName());

		Ptr<CPointerContainer>	pContainer1;
		Ptr<CPointerContainer>	pContainer2;
		Ptr<CPointerContainer>	pContainer3;
		Ptr<CTestObject>		pObject;

		pContainer1 = pValue1;
		pContainer2 = pValue2;
		pContainer3 = pValue3;
		AssertTrue(pContainer1->mp.IsNotNull());
		AssertTrue(pContainer2->mp.IsNotNull());
		AssertTrue(pContainer3->mp.IsNull());
		AssertString("CPointerContainer", pContainer1->mp->ClassName());
		AssertString("CTestObject", pContainer2->mp->ClassName());
		AssertPointer(&pContainer1->mp, &pContainer2);

		pMapObject = NULL;
	}
	ObjectsFlush();
	ObjectsKill(false);
	DataOrderersKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectConstructorExists(void)
{
	CConstructors*	pcConstructors;
	CMapObject*		pcMapObject;

	ObjectsInit();

	pcConstructors = gcObjects.GetConstructors();
	pcMapObject = pcConstructors->Get<CMapObject>();
	AssertNotNull(pcMapObject);
	AssertString("CMapObject", pcMapObject->ClassName());

	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectClassExists(void)
{
	CClasses*				pcClasses;
	CClass*					pcClass;
	CMapUnknownUnknown*		pcMapUnknownUnknown;

	ObjectsInit();
	{
		CMapObject		cMapObject;
		CMapPtrPtr*		pcMapPtrPtr;

		pcClasses = gcObjects.GetClasses();
		pcClass = pcClasses->Get(cMapObject.ClassName());
		AssertNotNull(pcClass);
		AssertString("CMapObject", pcClass->GetName());
		pcMapUnknownUnknown = cMapObject.GetUnknownMap();
		AssertNotNull(pcMapUnknownUnknown);
		pcMapPtrPtr = pcMapUnknownUnknown->GetPointerMap();
		AssertNotNull(pcMapPtrPtr);
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectMorphInto(void)
{
	STestObjectFreedNotifier	sNotifier1;
	STestObjectFreedNotifier	sNotifier2;
	STestObjectFreedNotifier	sNotifier3;
	STestObjectFreedNotifier	sNotifier4;
	STestObjectFreedNotifier	sNotifier5;
	STestObjectFreedNotifier	sNotifier6;
	STestObjectFreedNotifier	sNotifier7;
	STestObjectFreedNotifier	sNotifier8;
	STestObjectFreedNotifier	sNotifier9;

	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap1;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;
		Ptr<CTestObject>			pKey3;
		Ptr<CTestObject>			pKey4;
		Ptr<CTestObject>			pKey5;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestTriPointerObject>	pValue2;
		Ptr<CTestObject>			pValue3;
		Ptr<CTestTriPointerObject>	pValue4;
		bool						bResult;
		size						uiRemapped;

		pRoot = ORoot();
		pMap1 = OPMalloc<CMapObject>();
		pRoot->Add(pMap1);

		pValue1 = OPMalloc<CTestObject>(&sNotifier1);
		pValue2 = OPMalloc<CTestTriPointerObject>(&sNotifier2);
		pValue3 = OPMalloc<CTestObject>(&sNotifier3);
		pValue4 = OPMalloc<CTestTriPointerObject>(&sNotifier4);
		pKey1 = OPNMalloc<CTestObject>("1", &sNotifier5);
		pKey2 = OPNMalloc<CTestObject>("2", &sNotifier6);
		bResult = pMap1->Put(pKey1, pValue1);
		AssertTrue(bResult);
		AssertTrue(pMap1->Put(pKey2, pValue2));
		
		CMapObject		cMap2;

		pKey3 = OPNMalloc<CTestObject>("3", &sNotifier7);
		pKey4 = OPNMalloc<CTestObject>("4", &sNotifier8);
		pKey5 = OPNMalloc<CTestObject>("5", &sNotifier9);

		cMap2.Init();
		cMap2.Put(pKey3, pValue2);
		cMap2.Put(pKey4, pValue3);
		cMap2.Put(pKey5, pValue2);

		pValue4->mpObject1 = pValue2;
		pValue4->mpObject2 = pValue2;

		pValue2->mpObject1 = pValue1;

		Ptr<CTestObjectWithFields>	pValue5;
		CPointer					pPtr;

		pValue5 = OPMalloc<CTestObjectWithFields>();

		AssertFalse(sNotifier2.bFreed);
		uiRemapped = pValue2.MorphInto(&pValue5);
		//2 (cMap2) +
		//1 (pMap1) +
		//1 (pValue2)  +
		//2 (pValue4->mpObject1, pValue4->mpObject2) =
		//6
		AssertSize(6, uiRemapped);
		AssertPointer(&pValue5, &pValue2);
		AssertString("CTestObjectWithFields", pValue5->ClassName());
		AssertTrue(sNotifier2.bFreed);
		AssertPointer(&pValue5, &pValue4->mpObject1);
		AssertPointer(&pValue5, &pValue4->mpObject2);
		pPtr = pMap1->Get(pKey2);
		AssertPointer(&pValue5, &pPtr);
		pPtr = cMap2.Get(pKey3);
		AssertPointer(&pValue5, &pPtr);
		pPtr = cMap2.Get(pKey4);
		AssertPointer(&pValue3, &pPtr);
		pPtr = cMap2.Get(pKey5);
		AssertPointer(&pValue5, &pPtr);
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectInternalSerialisation(size uiNumMapItems)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcDatabase;
	CSequence*	pcSequence;
	char		szDirectory[] = "Output" _FS_ "MapObjectInternalSerialisation";
	bool		bResult;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	{
		Ptr<CRoot>					pRoot;
		Ptr<CMapObject>				pMap;
		Ptr<CTestObject>			pKey;
		Ptr<CTestObject>			pValue1;
		Ptr<CTestObject>			pValue2;
		Ptr<CTestObject>			pValue3;
		Ptr<CTestTriPointerObject>	pValue5;
		bool						bResult;
		uint						uiCount;
		size						ui;
		SMapIterator				sIter;
		CMapEntry					cEntry;

		pRoot = ORoot();
		pMap = OPNMalloc<CMapObject>("Map");
		pRoot->Add(pMap);

		gcObjects.DisableValidation();

		bResult = true;
		for (ui = 0; ui < uiNumMapItems; ui++)
		{
			if (ui % 2 == 0)
			{
				pValue3 = pValue2;
				pValue2 = pValue1;
				pValue1 = OPMalloc<CTestObject>();
			}
			else
			{
				pValue5 = OPMalloc<CTestTriPointerObject>();
				pValue5->mpObject1 = pValue1;
				pValue5->mpObject2 = pValue2;
				pValue5->mpObject2 = pValue3;

			}
			pKey = OPNMalloc<CTestObject>(SizeToString(ui));
			bResult = pMap->Put(pKey, pValue1);
			if (!bResult)
			{
				AssertTrue(bResult);
				break;
			}
		}
		AssertTrue(bResult);

		uiCount = 0;
		cEntry.Init();
		cEntry = pMap->StartIteration(&sIter);
		while (cEntry.Exists())
		{
			uiCount++;
			cEntry = pMap->Iterate(&sIter);
		}

		AssertSize(uiNumMapItems, uiCount);
	}

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();

	bResult = ObjectsFlush();
	AssertTrue(bResult);
	bResult = gcObjects.UnloadAll();
	AssertTrue(bResult);

	//The store's counts include its schema's record.
	AssertLong(uiNumMapItems + uiNumMapItems / 2 + 4, pcDatabase->NumIndices());
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	{
		CArrayInt	aiKeyNames;
		CRandom		cRandom;
		uint		uiCount;
		size		ui;
		bool		bResult;

		cRandom.Init(89073456);
		aiKeyNames.Init();
		for (uiCount = 0; uiCount < uiNumMapItems; uiCount++)
		{
			aiKeyNames.Add(uiCount);
		}
		aiKeyNames.Shuffle(&cRandom);
		cRandom.Kill();
		AssertSize(uiNumMapItems, aiKeyNames.NumElements());
		
		TestMapObjectAddConstructors();
		AssertLong(uiNumMapItems + uiNumMapItems / 2 + 4, pcDatabase->NumIndices());

		AssertTrue(gcObjects.Contains("Map"));

		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey;
		CPointer			pValue;
		uint				uiName;
		SMapIterator		sIter;
		CMapEntry			cEntry;

		pMap = gcObjects.Get("Map");
		AssertTrue(pMap.IsNotNull());
		AssertSize(uiNumMapItems, pMap->NumElements());

		//Read back in the order it was saved in (its keys keep their indexes), so nothing sorts it: not the count,
		//nor the validator (big enough maps keep their members' locations, which it checks with IsMemberAt).
		AssertTrue(pMap->IsSorted());
		pMap->NonNullElements();
		pMap->ValidateConsistency();
		AssertTrue(pMap->IsSorted());

		bResult = true;
		for (ui = 0; ui < uiNumMapItems; ui++)
		{
			uiName = aiKeyNames.GetValue(ui);
			pKey = gcObjects.Get(SizeToString(uiName));
			bResult = pKey.IsNotNull();
			if (!bResult)
			{
				AssertTrue(bResult);
				break;
			}
			pValue = pMap->Get(pKey);
			bResult = pValue.IsNotNull();
			if (!bResult)
			{
				AssertTrue(bResult);
				break;
			}
		}
		AssertTrue(bResult);
		aiKeyNames.Kill();

		uiCount = 0;
		cEntry.Init();
		cEntry = pMap->StartIteration(&sIter);
		while (cEntry.Exists())
		{
			uiCount++;
			cEntry = pMap->Iterate(&sIter);
		}

		AssertSize(uiNumMapItems, uiCount);
	}
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectEmbeddedOnHeapKill(void)
{
	STestObjectFreedNotifier	sFreedNotifier1;
	STestObjectFreedNotifier	sFreedNotifier2;
	STestObjectFreedNotifier	sFreedNotifier3;
	STestObjectFreedNotifier	sFreedNotifier4;

	ObjectsInit();
	{
		Ptr<CTestEmbeddedMap>		pEmbedded;
		Ptr<CTestObject>			pTest;
		CTestObject*				pcTest;
		Ptr<CTestObject>			pKey1;
		Ptr<CTestObject>			pKey2;

		pEmbedded = OPMalloc<CTestEmbeddedMap>(&sFreedNotifier1);
		pTest = OPMalloc<CTestObject>(&sFreedNotifier2);
		pKey1 = OPMalloc<CTestObject>(&sFreedNotifier3);
		pKey2 = OPMalloc<CTestObject>(&sFreedNotifier4);
		pEmbedded->mcMap.Put(pKey1, pTest);
		pEmbedded->mcMap.Put(pKey2, pTest);

		AssertSize(2, pTest.NumHeapFroms());
		AssertSize(1, pTest.NumStackFroms());

		pcTest = &pTest;
		pTest = NULL;
		AssertFalse(sFreedNotifier1.bFreed);
		AssertFalse(sFreedNotifier2.bFreed);
		AssertSize(2, pcTest->NumHeapFroms());
		AssertSize(0, pcTest->NumStackFroms());

		pEmbedded = NULL;

		AssertTrue(sFreedNotifier1.bFreed);
		AssertTrue(sFreedNotifier2.bFreed);
	}
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectEmbeddedOnStackKill(void)
{
	STestObjectFreedNotifier	sFreedNotifier1;
	STestObjectFreedNotifier	sFreedNotifier2;
	STestObjectFreedNotifier	sFreedNotifier3;
	STestObjectFreedNotifier	sFreedNotifier4;

	ObjectsInit();
	{
		CTestEmbeddedMap		cEmbedded;
		Ptr<CTestObject>		pTest;
		CTestObject*			pcTest;
		Ptr<CTestObject>		pKey1;
		Ptr<CTestObject>		pKey2;

		cEmbedded.Init(&sFreedNotifier1);
		pTest = OPMalloc<CTestObject>(&sFreedNotifier2);
		pKey1 = OPMalloc<CTestObject>(&sFreedNotifier3);
		pKey2 = OPMalloc<CTestObject>(&sFreedNotifier4);
		cEmbedded.mcMap.Put(pKey1, pTest);
		cEmbedded.mcMap.Put(pKey2, pTest);

		AssertSize(3, pTest.NumStackFroms());
		AssertSize(0, pTest.NumHeapFroms());
		pcTest = &pTest;

		pTest = NULL;
		AssertSize(0, pTest.NumStackFroms());
		AssertSize(0, pcTest->NumHeapFroms());
		AssertSize(2, pcTest->NumStackFroms());

		AssertFalse(sFreedNotifier1.bFreed);
		AssertFalse(sFreedNotifier2.bFreed);
	}
	AssertTrue(sFreedNotifier1.bFreed);
	AssertTrue(sFreedNotifier2.bFreed);

	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectEmbeddedInObjectsKill(void)
{
	STestObjectFreedNotifier	sFreedNotifier1;
	STestObjectFreedNotifier	sFreedNotifier2;
	STestObjectFreedNotifier	sFreedNotifier3;
	STestObjectFreedNotifier	sFreedNotifier4;

	ObjectsInit();

	Ptr<CTestEmbeddedMap>		pEmbedded;
	Ptr<CTestObject>			pTest;
	CTestObject*				pcTest;
	Ptr<CTestObject>			pKey1;
	Ptr<CTestObject>			pKey2;
	Ptr<CRoot>					pRoot;

	pRoot = ORoot();
	pEmbedded = OPMalloc<CTestEmbeddedMap>(&sFreedNotifier1);
	pRoot->Add(pEmbedded);
	pTest = OPMalloc<CTestObject>(&sFreedNotifier2);
	pKey1 = OPMalloc<CTestObject>(&sFreedNotifier3);
	pKey2 = OPMalloc<CTestObject>(&sFreedNotifier4);
	pEmbedded->mcMap.Put(pKey1, pTest);
	pEmbedded->mcMap.Put(pKey2, pTest);

	AssertSize(2, pTest.NumHeapFroms());
	AssertSize(1, pTest.NumStackFroms());
	pcTest = &pTest;

	pTest = NULL;
	pEmbedded = NULL;
	AssertSize(2, pcTest->NumHeapFroms());
	AssertSize(0, pcTest->NumStackFroms());

	AssertFalse(sFreedNotifier1.bFreed);
	AssertFalse(sFreedNotifier2.bFreed);

	ObjectsFlush();
	ObjectsKill(false);

	AssertTrue(sFreedNotifier1.bFreed);
	AssertTrue(sFreedNotifier2.bFreed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectOnStackKillContained(void)
{
	STestObjectFreedNotifier	sNotifierKey1;
	STestObjectFreedNotifier	sNotifierValue1;
	STestObjectFreedNotifier	sNotifierKey2;
	STestObjectFreedNotifier	sNotifierValue2;

	ObjectsInit();
	{
		CMapObject			cMap;
		Ptr<CTestObject>	pKey1;
		Ptr<CTestObject>	pValue1;
		Ptr<CTestObject>	pKey2;
		Ptr<CTestObject>	pValue2;

		cMap.Init();
		pKey1 = OPMalloc<CTestObject>(&sNotifierKey1);
		pValue1 = OPMalloc<CTestObject>(&sNotifierValue1);
		pKey2 = OPMalloc<CTestObject>(&sNotifierKey2);
		pValue2 = OPMalloc<CTestObject>(&sNotifierValue2);
		cMap.Put(pKey1, pValue1);
		cMap.Put(pKey2, pValue2);
		AssertSize(2, cMap.NumElements());
		AssertSize(8, gcStackPointers.NumElements());

		//Kill a key.  The whole entry goes.
		pKey1->Kill();
		AssertTrue(sNotifierKey1.bFreed);
		AssertFalse(sNotifierValue1.bFreed);
		AssertSize(1, cMap.NumElements());
		AssertSize(1, pValue1->NumStackFroms());
		AssertSize(5, gcStackPointers.NumElements());

		//Kill a value.  The entry keeps its key.
		pValue2->Kill();
		AssertTrue(sNotifierValue2.bFreed);
		AssertFalse(sNotifierKey2.bFreed);
		AssertSize(1, cMap.NumElements());
		AssertTrue(cMap.Get(pKey2).IsNull());
		AssertSize(2, pKey2->NumStackFroms());

		cMap.Kill();
		AssertSize(1, pKey2->NumStackFroms());
		AssertFalse(sNotifierKey2.bFreed);
	}
	AssertTrue(sNotifierKey2.bFreed);
	AssertTrue(sNotifierValue1.bFreed);
	AssertSize(0, gcStackPointers.NumElements());
	AssertLong(0, gcObjects.NumMemoryIndexes());
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectKillAllWithNull(void)
{
	STestObjectFreedNotifier	sNotifierKey1;
	STestObjectFreedNotifier	sNotifierValue1;
	STestObjectFreedNotifier	sNotifierKey2;

	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey;
		Ptr<CTestObject>	pValue;
		Ptr<CTestObject>	pNull;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pKey = OPMalloc<CTestObject>(&sNotifierKey1);
		pValue = OPMalloc<CTestObject>(&sNotifierValue1);
		pMap->Put(pKey, pValue);
		pKey = OPMalloc<CTestObject>(&sNotifierKey2);
		pMap->Put(pKey, pNull);
		pKey = NULL;
		pValue = NULL;
		AssertSize(2, pMap->NumElements());

		pMap->KillAll();
		AssertTrue(sNotifierKey1.bFreed);
		AssertTrue(sNotifierValue1.bFreed);
		AssertTrue(sNotifierKey2.bFreed);
		AssertSize(0, pMap->NumElements());
		gcObjects.ValidateObjectsConsistency();

		pMap = NULL;
		AssertTrue(pRoot->RemoveAll());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectKillContainedHeap(void)
{
	STestObjectFreedNotifier	sNotifierKey1;
	STestObjectFreedNotifier	sNotifierValue1;
	STestObjectFreedNotifier	sNotifierKey2;
	STestObjectFreedNotifier	sNotifierValue2;
	STestObjectFreedNotifier	sNotifierKey3;
	STestObjectFreedNotifier	sNotifierValue3;
	STestObjectFreedNotifier	sNotifierBoth;

	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey1;
		Ptr<CTestObject>	pValue1;
		Ptr<CTestObject>	pKey2;
		Ptr<CTestObject>	pValue2;
		Ptr<CTestObject>	pKey3;
		Ptr<CTestObject>	pValue3;
		Ptr<CTestObject>	pBoth;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);

		pKey1 = OPMalloc<CTestObject>(&sNotifierKey1);
		pValue1 = OPMalloc<CTestObject>(&sNotifierValue1);
		pKey2 = OPMalloc<CTestObject>(&sNotifierKey2);
		pValue2 = OPMalloc<CTestObject>(&sNotifierValue2);
		pKey3 = OPMalloc<CTestObject>(&sNotifierKey3);
		pValue3 = OPMalloc<CTestObject>(&sNotifierValue3);
		pBoth = OPMalloc<CTestObject>(&sNotifierBoth);

		pMap->Put(pKey1, pValue1);
		pMap->Put(pKey2, pValue2);
		pMap->Put(pBoth, pValue3);
		pMap->Put(pKey3, pBoth);
		AssertSize(4, pMap->NumElements());
		AssertSize(2, pBoth->NumHeapFroms());
		gcObjects.ValidateObjectsConsistency();

		//Kill a key.  The whole entry goes and the value is no longer pointed to by the map.
		pKey1->Kill();
		AssertTrue(sNotifierKey1.bFreed);
		AssertFalse(sNotifierValue1.bFreed);
		AssertSize(3, pMap->NumElements());
		AssertSize(0, pValue1->NumHeapFroms());
		gcObjects.ValidateObjectsConsistency();

		//Kill a value.  The map must not be left pointing to it.
		pValue2->Kill();
		AssertTrue(sNotifierValue2.bFreed);
		AssertFalse(sNotifierKey2.bFreed);
		AssertTrue(pMap->Get(pKey2).IsNull());
		gcObjects.ValidateObjectsConsistency();

		//Kill an Object that is both a key and a value.
		pBoth->Kill();
		AssertTrue(sNotifierBoth.bFreed);
		AssertFalse(sNotifierKey3.bFreed);
		AssertFalse(sNotifierValue3.bFreed);
		AssertTrue(pMap->Get(pKey3).IsNull());
		AssertSize(0, pValue3->NumHeapFroms());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A map with many entries keeps where each value is (the keys it is
// under), once it has to find one: killing a value under three keys, a key,
// an object that is its own key's value, replacing and removing values must
// keep it right, which validating checks.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectMemberLocations(void)
{
	char				szErrors[1024];
	size				i;
	CBaseObject*		pcShared;
	CBaseObject*		pcKey;
	CBaseObject*		pcSelf;
	size				uiRootOnly;

	ObjectsInit();
	{
		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey;
		Ptr<CTestObject>	pShared;
		Ptr<CTestObject>	pSelf;
		CPointer			pRemoved;

		ORoot();
		uiRootOnly = gcObjects.NumMemoryIndexes();
		pMap = OPMalloc<CMapObject>();
		ORoot()->Add(pMap);
		pShared = OPMalloc<CTestObject>();
		for (i = 0; i < 100; i++)
		{
			pKey = OPMalloc<CTestObject>();
			if (i < 3)
			{
				pMap->Put(pKey, pShared);
			}
			else
			{
				pMap->Put(pKey, OPMalloc<CTestObject>());
			}
		}
		pSelf = OPMalloc<CTestObject>();
		pMap->Put(pSelf, pSelf);
		pcShared = pShared.BaseObject();
		pcKey = pKey.BaseObject();
		pcSelf = pSelf.BaseObject();
		pShared = NULL;
		pSelf = NULL;
		AssertSize(101, pMap->NumElements());

		//Killing the value under three keys leaves the keys without a value.
		pcShared->Kill();
		AssertSize(101, pMap->NumElements());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);

		//Killing a key removes its entry.
		pKey = NULL;
		pcKey->Kill();
		AssertSize(100, pMap->NumElements());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);

		pcSelf->Kill();
		AssertSize(99, pMap->NumElements());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);

		pKey = OPMalloc<CTestObject>();
		pMap->Put(pKey, OPMalloc<CTestObject>());
		pMap->Put(pKey, OPMalloc<CTestObject>());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);
		AssertTrue(pMap->Remove(pKey));
		AssertSize(99, pMap->NumElements());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);

		pMap->RemoveAll();
		AssertSize(0, pMap->NumElements());
		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);
		pKey = NULL;
		AssertSize(uiRootOnly + 1, gcObjects.NumMemoryIndexes());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Named objects replaced in memory by new ones with the same names are
// remapped in a map with many entries: as a key (its entry is put again
// under the new key), as a value and as their own key's value.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectMemberLocationsReplacedNamed(void)
{
	char				szErrors[1024];
	size				i;
	CBaseObject*		pcValue;

	ObjectsInit();
	gcObjects.AddConstructor<CTestNamedObject>();
	{
		Ptr<CMapObject>			pMap;
		Ptr<CTestObject>		pKey;
		Ptr<CTestObject>		pValue;
		Ptr<CTestNamedObject>	pNamedKey;
		Ptr<CTestNamedObject>	pSelf;
		Ptr<CTestNamedObject>	pReplaced;

		pMap = OPMalloc<CMapObject>();
		ORoot()->Add(pMap);
		for (i = 0; i < 100; i++)
		{
			pMap->Put(OPMalloc<CTestObject>(), OPMalloc<CTestObject>());
		}
		pValue = OPMalloc<CTestObject>();
		pNamedKey = OPNMalloc<CTestNamedObject>("Key", 1);
		pSelf = OPNMalloc<CTestNamedObject>("Self", 1);
		pKey = OPMalloc<CTestObject>();
		pMap->Put(pNamedKey, pValue);
		pMap->Put(pKey, pNamedKey);
		pMap->Put(pSelf, pSelf);
		pcValue = pValue.BaseObject();
		pNamedKey = NULL;
		pSelf = NULL;

		//Killing a value makes the map keep where its values are.
		pValue = OPMalloc<CTestObject>();
		pMap->Put(pKey, pValue);
		pValue->Kill();
		pMap->Put(pKey, gcObjects.Get("Key"));

		pReplaced = gcObjects.AllocateReplacingNamed("CTestNamedObject", "Key");
		pReplaced->Init(2);
		AssertPointer(pcValue, pMap->Get(pReplaced).Object());
		AssertPointer(pReplaced.Object(), pMap->Get(pKey).Object());

		pReplaced = gcObjects.AllocateReplacingNamed("CTestNamedObject", "Self");
		pReplaced->Init(2);
		AssertPointer(pReplaced.Object(), pMap->Get(pReplaced).Object());
		AssertSize(103, pMap->NumElements());

		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// One call remaps every place an object is in a map.  (Replacing an object
// calls it once for each of the object's froms, and a self entry is two of
// them, so the second call would hide a first that only got half of it.)
//
//////////////////////////////////////////////////////////////////////////
class CTestRemapMapObject : public CMapObject
{
CONSTRUCTABLE(CTestRemapMapObject)
DESTRUCTABLE(CTestRemapMapObject)
public:
	using CMapObject::RemapPointerTos;
};


void TestMapObjectRemapSelfEntry(size uiNumEntries)
{
	char				szErrors[1024];
	size				i;
	CEmbeddedObject*	pcSelf;
	CEmbeddedObject*	pcOther;

	ObjectsInit();
	gcObjects.AddConstructor<CTestRemapMapObject>();
	{
		Ptr<CTestRemapMapObject>	pMap;
		Ptr<CTestObject>			pSelf;
		Ptr<CTestObject>			pOther;

		pMap = OPMalloc<CTestRemapMapObject>();
		ORoot()->Add(pMap);
		for (i = 0; i < uiNumEntries; i++)
		{
			pMap->Put(OPMalloc<CTestObject>(), OPMalloc<CTestObject>());
		}
		pSelf = OPMalloc<CTestObject>();
		pOther = OPMalloc<CTestObject>();
		pMap->Put(pSelf, pSelf);
		pcSelf = pSelf.Object();
		pcOther = pOther.Object();

		AssertSize(2, pMap->RemapPointerTos(pcSelf, pcOther));
		AssertPointer(pcOther, pMap->Get(pOther).Object());
		AssertFalse(pMap->Contains(pSelf));

		AssertSize(2, pMap->RemapPointerTos(pcOther, pcSelf));
		AssertPointer(pcSelf, pMap->Get(pSelf).Object());
		AssertFalse(pMap->Contains(pOther));
		AssertSize(uiNumEntries + 1, pMap->NumElements());

		ValidateObjectsCapturingErrors(szErrors, sizeof(szErrors));
		AssertString("", szErrors);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Putting a value takes the old value's place, or a NULL's, or puts a NULL
// there.  The key stays, what was replaced is freed, and the objects are
// consistent after each.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectPutReplaces(void)
{
	STestObjectFreedNotifier	sNotifierOne;

	ObjectsInit();
	{
		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey;
		Ptr<CTestObject>	pNull;
		Ptr<CTestObject>	pFound;

		pMap = OPMalloc<CMapObject>();
		ORoot()->Add(pMap);
		pKey = OPMalloc<CTestObject>();
		AssertTrue(pMap->Put(pKey, OPMalloc<CTestObject>(&sNotifierOne)));
		gcObjects.ValidateObjectsConsistency();

		AssertTrue(pMap->Put(pKey, pNull));
		AssertTrue(sNotifierOne.bFreed);
		AssertTrue(pMap->Contains(pKey));
		pFound = pMap->Get(pKey);
		AssertTrue(pFound.IsNull());
		gcObjects.ValidateObjectsConsistency();

		AssertTrue(pMap->Put(pKey, OPMalloc<CTestObject>()));
		pFound = pMap->Get(pKey);
		AssertTrue(pFound.IsNotNull());
		AssertSize(1, pMap->NumElements());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A key is looked at, not changed, so a const one will do.  A key that
// isn't in the map has no value and can't be removed.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectConstKeys(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CMapObject>		pMap;
		Ptr<CTestObject>	pKey;
		Ptr<CTestObject>	pValue;
		Ptr<CTestObject>	pMissing;
		Ptr<CTestObject>	pFound;

		pRoot = ORoot();
		pMap = OPMalloc<CMapObject>();
		pRoot->Add(pMap);
		pKey = OPMalloc<CTestObject>();
		pValue = OPMalloc<CTestObject>();
		pMissing = OPMalloc<CTestObject>();
		AssertTrue(pMap->Put(pKey, pValue));

		const Ptr<CTestObject>&	pConstKey = pKey;
		const Ptr<CTestObject>&	pConstMissing = pMissing;

		AssertTrue(pMap->Contains(pConstKey));
		pFound = pMap->Get(pConstKey);
		AssertPointer(pValue.Object(), pFound.Object());

		AssertFalse(pMap->Contains(pConstMissing));
		pFound = pMap->Get(pConstMissing);
		AssertNull(pFound.Object());
		AssertFalse(pMap->Remove(pConstMissing));
		AssertSize(1, pMap->NumElements());

		AssertTrue(pMap->Remove(pConstKey));
		AssertFalse(pMap->Contains(pKey));
		AssertSize(0, pMap->NumElements());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A map read from the database holds hollows for its keys, which are loaded
// later, one at a time, into memory of their own (they were read first as
// an array's members).  The map stays in key order through every load and
// finds each key, without being sorted again.
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectLoadKeepsOrder(size uiNumKeys)
{
	CFileUtil		cFileUtil;
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	char			szDirectory[] = "Output" _FS_ "MapObjectOrder";
	size			i;
	bool			bResult;

	cFileUtil.RemoveDir(szDirectory);

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	TestMapObjectAddConstructors();
	{
		Ptr<CMapObject>		pMap;
		Ptr<CArrayObject>	pKeys;
		Ptr<CTestObject>	pKey;
		Ptr<CTestObject>	pValue;

		pMap = OPNMalloc<CMapObject>("Map");
		pKeys = OPNMalloc<CArrayObject>("Keys");
		ORoot()->Add(pMap);
		ORoot()->Add(pKeys);
		for (i = 0; i < uiNumKeys; i++)
		{
			pKey = OPMalloc<CTestObject>();
			pKeys->Add(pKey);
		}
		for (i = uiNumKeys; i > 0; i--)
		{
			pKey = pKeys->Get(i - 1);
			pValue = OPMalloc<CTestObject>();
			pMap->Put(pKey, pValue);
		}
		AssertSize(uiNumKeys, pMap->NumElements());
	}
	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	TestMapObjectAddConstructors();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CMapObject>		pMap;
		Ptr<CArrayObject>	pKeys;
		CPointer			pKey;

		pRoot = ORoot();
		pKeys = pRoot->Get("Keys");
		AssertSize(uiNumKeys, pKeys->NumElements());
		pMap = pRoot->Get("Map");
		AssertSize(uiNumKeys, pMap->NumElements());
		AssertTrue(pMap->IsSorted());

		bResult = true;
		for (i = 0; (i < uiNumKeys) && bResult; i++)
		{
			pKey = pKeys->Get(i);
			bResult = !pKey.IsHollow() && pMap->IsSorted() && pMap->Get(pKey).IsNotNull();
		}
		AssertTrue(bResult);
		AssertTrue(pMap->IsSorted());
	}
	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Points what is read at an object in memory, as a store's reader does, or (mbPoint false) leaves it for later, as a
// file's reader does.
//
//////////////////////////////////////////////////////////////////////////
class CTestLoadDependents : public CDependentReadObjects
{
public:
	bool	mbPoint;

	bool AddDependent(CObjectIdentifier* pcHeader, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcContaining, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex, bool* pbMissing) override
	{
		CPointer	pObject;

		if (!mbPoint)
		{
			return true;
		}
		pObject = gcObjects.TestGetFromMemory(pcHeader->moi);
		return PointTo((CBaseObject*)pObject.Object(), uiEmbeddedIndex, ppcPtrToBeUpdated, pcContaining);
	}

	bool AddReverseDependent(CObjectIdentifier* pcHeader, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcContaining, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex) override
	{
		return true;
	}

	CBaseObject* AllocateForDeserialisation(CObjectHeader* pcHeader) override
	{
		return NULL;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Saves pCollection and loads it into another cut short at each length, then whole.  A collection whose Load
// failed is let go like any other, and what it had read of pMember is let go with it.  bRefuses says whether each file
// cut short is refused.
//
//////////////////////////////////////////////////////////////////////////
template<class C>
void TestCollectionLoadCutShort(Ptr<C> pCollection, Ptr<CTestObject> pMember, bool bPoint, bool bRefuses)
{
	CTestLoadDependents		cDependents;
	CObjectWriter			cWriter;
	CObjectReader			cReader;
	CMemoryFile				cMemory;
	CMemoryFile				cCut;
	Ptr<C>					pLoaded;
	SLogConfig				sLogConfig;
	size					uiSize;
	size					uiLength;
	size					uiNumFroms;
	bool					bLoaded;
	bool					bResult;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	AssertTrue(pCollection->Save(&cWriter));
	cMemory.Close();
	cWriter.Kill();

	cDependents.mbPoint = bPoint;
	uiNumFroms = pMember->NumHeapFroms();
	uiSize = (size)cMemory.GetBufferSize();
	bResult = true;
	sLogConfig = gcLogger.SetSilent();
	for (uiLength = 0; uiLength <= uiSize; uiLength++)
	{
		cCut.Init(cMemory.GetBufferPointer(), uiLength);
		cCut.Open(EFM_Read);
		cReader.Init(&cCut, &cDependents);
		pLoaded = OPMallocNoI<C>();
		bLoaded = pLoaded->Load(&cReader);
		bResult = bResult && ((bLoaded == (uiLength == uiSize)) || (bLoaded && !bRefuses));
		cCut.Close();
		cReader.Kill();
		cCut.Kill();
		pLoaded = NULL;
		bResult = bResult && (pMember->NumHeapFroms() == uiNumFroms);
	}
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(bResult);
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObjectLoadCutShort(void)
{
	ObjectsInit();
	{
		Ptr<CMapObject>		pMap;
		Ptr<CArrayObject>	pArray;
		Ptr<CSetObject>		pSet;
		Ptr<CIndexObject>	pIndex;
		Ptr<CTestObject>	pMember;
		Ptr<CTestObject>	pOther;
		char				szKey[] = "Key 0";
		int					i;
		bool				bPoint;

		pMap = OPMalloc<CMapObject>();
		pArray = OPMalloc<CArrayObject>();
		pSet = OPMalloc<CSetObject>();
		pIndex = OPMalloc<CIndexObject>();
		pMember = OPMalloc<CTestObject>();
		for (i = 0; i < 6; i++)
		{
			pOther = OPMalloc<CTestObject>();
			pMap->Put(pOther, pMember);
			pArray->Add(pMember);
			pArray->Add(pOther);
			pSet->Add(pOther);
			szKey[4] = (char)('0' + i);
			pIndex->Put(szKey, pMember);
		}
		pSet->Add(pMember);

		for (i = 0; i < 2; i++)
		{
			bPoint = (i == 1);
			TestCollectionLoadCutShort<CMapObject>(pMap, pMember, bPoint, true);
			TestCollectionLoadCutShort<CArrayObject>(pArray, pMember, bPoint, true);
			TestCollectionLoadCutShort<CSetObject>(pSet, pMember, bPoint, true);
			//CIndexTreeMemory::Read takes an index cut short in its settings as an empty one.
			TestCollectionLoadCutShort<CIndexObject>(pIndex, pMember, bPoint, false);
		}
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapObject(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestMapObjectConstructorExists();
	TestMapObjectClassExists();
	TestMapObjectPut();
	TestMapObjectDetachInHeap();
	TestMapObjectKillOnStack();
	TestMapObjectMapEntry();
	TestMapObjectIterate();
	TestMapObjectRemove();
	TestMapObjectConstKeys();
	TestMapObjectPutReplaces();
	TestMapObjectDetachOnStack();
	TestMapObjectGetPointerTos();
	TestMapObjectPointerFromsHeap();
	TestMapObjectKillContainedHeap();
	TestMapObjectOnStackKillContained();
	TestMapObjectKillAllWithNull();
	TestMapObjectPointerFromsStack();
	TestMapObjectPutOverwrite();
	TestMapObjectPutSameKeyAgain();
	TestMapObjectPutSameValueFromItsOwnPointer();
	TestMapObjectExternalSerialisation();
	TestMapObjectMorphInto();
	TestMapObjectInternalSerialisation(4);
	TestMapObjectInternalSerialisation(3000);
	TestMapObjectEmbeddedOnHeapKill();
	TestMapObjectEmbeddedOnStackKill();
	TestMapObjectMemberLocations();
	TestMapObjectMemberLocationsReplacedNamed();
	TestMapObjectRemapSelfEntry(10);
	TestMapObjectRemapSelfEntry(100);
	TestMapObjectEmbeddedInObjectsKill();
	TestMapObjectLoadKeepsOrder(10);
	TestMapObjectLoadKeepsOrder(200);
	TestMapObjectLoadCutShort();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

