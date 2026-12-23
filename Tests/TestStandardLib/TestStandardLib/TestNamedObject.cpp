#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/MemoryFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Pointer.h"
#include "StandardLib/Root.h"
#include "StandardLib/ArrayObject.h"
#include "TestLib/Assert.h"
#include "TestBaseObject.h"
#include "TestObjectFreeOrdering.h"
#include "NamedObjectTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObjectAddConstructors(void)
{
	gcObjects.AddConstructor<CTestNamedObject>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObjectSize(void)
{
	AssertLayoutSize(OBJECT_SIZE, sizeof(CObject));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObjectName(void)
{
	CFileUtil				cFileUtil;
	Ptr<CTestNamedObject>	pNamed1;
	Ptr<CTestNamedObject>	pNamed2;
	Ptr<CTestNamedObject>	pNamed3;
	Ptr<CTestNamedObject>	pResult1;
	Ptr<CTestNamedObject>	pResult2;
	CPointer				pResult3;
	Ptr<CRoot>				pRoot;
	Ptr<CSetObject>			pSet;
	CSetObject*				pcSet;
	OIndex					oiSet;
	OIndex					oiNamed3;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	char					szDirectory[] = "Output" _FS_ "NamedObject";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);


	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	TestNamedObjectAddConstructors(); //This is only important if an object is being loaded.

	pNamed1 = OPNMalloc<CTestNamedObject>("Frank", 1);

	pNamed2 = OPNMalloc<CTestNamedObject>("Zappa", 2);
	pNamed2->mpNamedTest1 = pNamed1;

	pNamed3 = OPMalloc<CTestNamedObject>(3);
	pNamed3->mpNamedTest1 = pNamed1;
	pNamed3->mpNamedTest2 = pNamed2;
	oiNamed3 = pNamed3->GetIndex();
	AssertLong(3, oiNamed3);

	pRoot = ORoot();
	pRoot->Add(pNamed3);
	
	AssertLong(3, gcObjects.NumMemoryNames());
	AssertLong(5, gcObjects.NumMemoryIndexes());

	pResult1 = gcObjects.Get("Frank");
	AssertNotNull(pResult1.Object());
	AssertLong(1, pResult1.GetIndex());

	pResult2 = gcObjects.Get("Zappa");
	AssertNotNull(pResult2.Object());

	pResult3 = gcObjects.Get("");
	AssertNull(pResult3.Object());

	pcSet = pRoot->TestGetSet();
	oiSet = pcSet->GetIndex();

	AssertTrue(pRoot.IsDirty());
	AssertTrue(pcSet->IsDirty());

	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcSequence);
	SafeKill(pcDatabase);
	ObjectsKill(false);

	AssertNull(pNamed1.Object());
	AssertNull(pNamed2.Object());
	AssertNull(pNamed3.Object());
	AssertNull(pRoot.Object());
	AssertNull(pSet.Object());


	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_Yes, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);

	//The store's counts include its schema's record.
	AssertLong(4, pcDatabase->NumNames());
	AssertLong(6, pcDatabase->NumIndices());
	AssertLong(0, gcObjects.NumMemoryNames());
	AssertLong(0, gcObjects.NumMemoryIndexes());

	pSet = gcObjects.Get(oiSet);
	AssertLong(3, gcObjects.NumMemoryIndexes());
	AssertString("CSetObject", pSet.ClassName());

	AssertTrue(pSet.IsNotNull());
	AssertFalse(pSet.IsHollow());
	//Loaded without the root: nothing in memory attaches it.
	AssertInt(-1, pSet.GetDistToRoot());

	AssertSize(1, pSet->NumElements());
	pResult3 = pSet->UnsafeGet(0);
	AssertTrue(pResult3.IsNotNull());
	AssertLong(oiNamed3, pResult3.GetIndex());
	AssertTrue(pResult3.IsHollow());
	AssertInt(UNATTACHED_DIST_TO_ROOT, pResult3.GetDistToRoot());

	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedOjectKill(void)
{
	Ptr<CTestNamedObject>	pNamedObject;

	ObjectsInit();

	pNamedObject = OPNMalloc<CTestNamedObject>("This is my Name", 7);


	//Trying to test that FreeIdentifiers is called and that mon is freed.
	pNamedObject->Kill();

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedOjectReuse(EIndexWriteThrough eWriteThrough)
{
	CFileUtil				cFileUtil;
	Ptr<CTestNamedObject>	pNamed1;
	Ptr<CTestNamedObject>	pNamed2;
	Ptr<CTestNamedObject>	pNamed3;
	Ptr<CRoot>				pRoot;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	char					szDirectory[] = "Output" _FS_ "NamedObjectReuse";
	SLogConfig				sLogConfig;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);


	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, eWriteThrough, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);

	pNamed1 = OPNMalloc<CTestNamedObject>("Sister Two", 1);
	AssertLong(1, pNamed1.GetIndex());

	pNamed2 = OPNMalloc<CTestNamedObject>("Office Block", 2);
	pNamed2->mpNamedTest1 = pNamed1;

	pRoot = ORoot();
	pRoot->Add(pNamed1);

	AssertLong(3, gcObjects.NumMemoryNames());
	AssertLong(4, gcObjects.NumMemoryIndexes());

	AssertLong(3LL, pRoot.GetIndex());
	AssertLong(1LL, pNamed1.GetIndex());
	AssertLong(2LL, pNamed2.GetIndex());


	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcSequence);
	SafeKill(pcDatabase);
	ObjectsKill(false);

	AssertNull(pNamed1.Object());
	AssertNull(pNamed2.Object());
	AssertNull(pRoot.Object());


	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, eWriteThrough, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);

	pNamed1 = gcObjects.Get("Sister Two");
	AssertLong(1, pNamed1.GetIndex());

	sLogConfig = gcLogger.SetSilent();
	pNamed3 = OPNMalloc<CTestNamedObject>("Sister Two", 3);
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(pNamed3.IsNull());
	AssertLong(1, pNamed1.GetIndex());

	ObjectsFlush();
	pcDatabase->Close();
	SafeKill(pcSequence);
	SafeKill(pcDatabase);
	ObjectsKill(false);


	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// OPNMallocNoI names the object it allocates and leaves it to be Init'd.
// Names are const: a literal is passed as is.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObjectAllocateNotInitialised(void)
{
	ObjectsInit();
	{
		Ptr<CTestNamedObject>	pLate;
		CPointer				pFound;

		pLate = OPNMallocNoI<CTestNamedObject>("Late");
		AssertTrue(pLate.IsNotNull());
		AssertString("Late", pLate.GetName());
		AssertFalse(pLate->IsInitialised());

		pLate->Init(7);
		AssertTrue(pLate->IsInitialised());
		AssertInt((int32)7, pLate->miNum);

		pFound = gcObjects.Get("Late");
		AssertPointer(pLate.Object(), pFound.Object());
		ORoot()->Add(pLate);
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name with a backslash, or one that is too long, is refused, whoever
// allocates the object: it is found by the name it was given or isn't
// made.  The longest name there can be is kept whole.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObjectRefusedNames(void)
{
	ObjectsInit();
	{
		Ptr<CTestNamedObject>	pNamed;
		CPointer				pFound;
		CChars					szName;
		CChars					szTooLong;
		SLogConfig				sLogConfig;
		CMemoryFile				cLog;
		char					szLog[1024];

		TestNamedObjectAddConstructors();

		StartCapturingLog(&cLog, &sLogConfig);
		pNamed = OPNMalloc<CTestNamedObject>("Textures\\Wall", 1);
		StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
		AssertTrue(pNamed.IsNull());
		AssertTrue(strstr(szLog, "Cannot allocate object [Textures\\Wall]: a name can't have a backslash.  Use '/'.") != NULL);
		AssertFalse(gcObjects.Contains("Textures\\Wall"));
		AssertFalse(gcObjects.Contains("Textures/Wall"));

		StartCapturingLog(&cLog, &sLogConfig);
		AssertNull(gcObjects.AllocateReplacingNamed("CTestNamedObject", "Textures\\Wall"));
		StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
		AssertTrue(strstr(szLog, "a name can't have a backslash") != NULL);
		AssertFalse(gcObjects.Contains("Textures/Wall"));

		szName.Init('x', MAX_NAMED_OBJECT_NAME_LENGTH);
		StartCapturingLog(&cLog, &sLogConfig);
		pNamed = OPNMalloc<CTestNamedObject>(szName.Text(), 2);
		StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
		AssertTrue(pNamed.IsNull());
		szTooLong.Init("Cannot allocate an object with a name of [");
		szTooLong.Append((int)MAX_NAMED_OBJECT_NAME_LENGTH);
		szTooLong.Append("] characters: the most is [");
		szTooLong.Append((int)MAX_NAMED_OBJECT_NAME_LENGTH - 1);
		szTooLong.Append("].");
		AssertTrue(strstr(szLog, szTooLong.Text()) != NULL);
		szTooLong.Kill();
		szName.SetLength(MAX_NAMED_OBJECT_NAME_LENGTH - 1);
		AssertFalse(gcObjects.Contains(szName.Text()));

		pNamed = OPNMalloc<CTestNamedObject>(szName.Text(), 3);
		AssertTrue(pNamed.IsNotNull());
		AssertString(szName.Text(), pNamed.GetName());
		pFound = gcObjects.Get(szName.Text());
		AssertPointer(pNamed.Object(), pFound.Object());
		szName.Kill();

		pNamed = OPNMalloc<CTestNamedObject>("Textures/Wall", 4);
		AssertTrue(pNamed.IsNotNull());
		pFound = gcObjects.Get("Textures/Wall");
		AssertPointer(pNamed.Object(), pFound.Object());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedObject(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestNamedObjectSize();
	TestNamedObjectName();
	TestNamedObjectAllocateNotInitialised();
	TestNamedObjectRefusedNames();
	TestNamedOjectKill();
	TestNamedOjectReuse(IWT_No);
	TestNamedOjectReuse(IWT_Yes);

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

