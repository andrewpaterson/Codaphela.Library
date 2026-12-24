#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "StandardLib/Unknowns.h"
#include "TestLib/Assert.h"
#include "UnknownTestClasses.h"
#include "TestObjectFreeOrdering.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownListAddKill(void)
{
	MemoryInit();

	CUnknowns				cUnknowns;
	CTestUnknown*			pcTest;
	CFreeList*				pcFreeList;
	CGeneralMemory*			pcMemory;
	CLifeInit<CMallocator>	cLifeMalloc = LifeAlloc<CMemoryAllocator, CMallocator>();
	CMemoryAllocator*		pcMalloc;

	pcMalloc = (CMemoryAllocator*)cLifeMalloc.GetLife();
	cUnknowns.Init(cLifeMalloc, "Test1", &gcConstructors);
	pcMemory = pcMalloc->GetMemory();
	AssertNotNull(pcMemory);
	AssertSize(0, pcMemory->NumElements());
	AssertTrue(pcMemory->ByteSize() <= 64);

	pcTest = cUnknowns.Add<CTestUnknown>();
	AssertPointer(&cUnknowns, pcTest->GetUnknownsThisIn());
	pcFreeList = pcMemory->GetFreeList(sizeof(CTestUnknown));
	AssertSize(1, pcFreeList->NumElements());
	AssertSize(1, pcMemory->NumElements());
#ifdef BUILD_64
	AssertLSize(65640, pcMemory->ByteSize());
#elif defined(__W65C816__)
	AssertLSize(65584, pcMemory->ByteSize());
#elif defined(SIZE_16)
	AssertLSize(65588, pcMemory->ByteSize());
#else
	AssertLSize(65592, pcMemory->ByteSize());
#endif // BUILD_64

	pcTest->Init();
	pcTest->Kill();
	pcFreeList = pcMemory->GetFreeList(sizeof(CTestUnknown));
	AssertNotNull(pcFreeList);
	AssertSize(0, pcFreeList->NumElements());
	pcMemory->Compact();
	pcFreeList = pcMemory->GetFreeList(sizeof(CTestUnknown));
	AssertNull(pcFreeList);
	AssertSize(0, pcMemory->NumElements());
	AssertTrue(pcMemory->ByteSize() <= 64);

	cUnknowns.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownListIterables(void)
{
	MemoryInit();

	CUnknowns									cUnknowns;
	CTestIterableUnknown*						pcTest7;
	CTestIterableUnknown*						pcTest5;
	CTestIterableUnknown*						pcTest3;
	CTestIterableUnknown*						pcTest4;
	CTestIterableUnknown*						pcTest1;
	CTestIterableUnknown*						pcTest;
	SIteratorTemplate<CTestIterableUnknown>		sIter; 

	cUnknowns.Init("Test2", &gcConstructors);

	pcTest7 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest7->Init(7);
	pcTest5 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest5->Init(5);
	pcTest3 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest3->Init(3);
	pcTest4 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest4->Init(4);
	pcTest1 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest1->Init(1);

	pcTest = cUnknowns.StartIteration(&sIter);
	AssertInt(7, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(5, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(3, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(4, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(1, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertNull(pcTest);

	pcTest7->Kill();
	pcTest1->Kill();

	pcTest = cUnknowns.StartIteration(&sIter);
	AssertInt(5, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(3, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(4, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertNull(pcTest);

	pcTest3->Kill();

	pcTest = cUnknowns.StartIteration(&sIter);
	AssertInt(5, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(4, pcTest->miID);
	pcTest = cUnknowns.Iterate(&sIter);
	AssertNull(pcTest);

	pcTest5->Kill();
	pcTest4->Kill();

	pcTest = cUnknowns.StartIteration(&sIter);
	AssertNull(pcTest);

	cUnknowns.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownListRemoveDuringIteration(void)
{
	MemoryInit();

	CUnknowns									cUnknowns;
	CTestIterableUnknown*						pcTest7;
	CTestIterableUnknown*						pcTest5;
	CTestIterableUnknown*						pcTest3;
	CTestIterableUnknown*						pcTest4;
	CTestIterableUnknown*						pcTest1;
	CTestIterableUnknown*						pcTest;
	SIteratorTemplate<CTestIterableUnknown>		sIter; 

	cUnknowns.Init("Test3", &gcConstructors);

	pcTest7 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest7->Init(7);
	pcTest5 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest5->Init(5);
	pcTest3 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest3->Init(3);
	pcTest4 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest4->Init(4);
	pcTest1 = cUnknowns.Add<CTestIterableUnknown>();
	pcTest1->Init(1);

	pcTest = cUnknowns.StartIteration(&sIter);
	AssertInt(7, pcTest->miID);
	cUnknowns.RemoveDuringIteration(&sIter);

	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(5, pcTest->miID);
	cUnknowns.RemoveDuringIteration(&sIter);

	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(3, pcTest->miID);
	cUnknowns.RemoveDuringIteration(&sIter);
	AssertSize(2, cUnknowns.GetIterableListsHeadNumElements());
	AssertSize(2, cUnknowns.NumElements());

	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(4, pcTest->miID);
	cUnknowns.RemoveDuringIteration(&sIter);
	AssertSize(1, cUnknowns.GetIterableListsHeadNumElements());
	AssertSize(1, cUnknowns.NumElements());

	pcTest = cUnknowns.Iterate(&sIter);
	AssertInt(1, pcTest->miID);
	cUnknowns.RemoveDuringIteration(&sIter);
	AssertSize(0, cUnknowns.GetIterableListsHeadNumElements());

	cUnknowns.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsFreeMacro(void)
{
	MemoryInit();
	UnknownsInit();

	CTestUnknown*	pcTest;
	bool			bFree;

	pcTest = UMalloc(CTestUnknown);
	AssertSize(1, gcUnknowns.NumElements());

	//UFree is one statement: under an if that's false it neither frees nor clears.
	bFree = false;
	if (bFree)
		UFree(pcTest);
	AssertNotNull(pcTest);
	AssertSize(1, gcUnknowns.NumElements());

	UFree(pcTest);
	AssertNull(pcTest);
	AssertSize(0, gcUnknowns.NumElements());

	UnknownsKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsInitKillTwice(void)
{
	MemoryInit();
	UnknownsInit();

	CTestUnknown*	pcTest;
	CMemoryFile		cLog;
	SLogConfig		sLogConfig;
	char			szLogged[256];

	pcTest = UMalloc(CTestUnknown);

	//A second Init is an error, and must not Init (and lose) the unknowns again.
	StartCapturingLog(&cLog, &sLogConfig);
	UnknownsInit();
	StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
	AssertNotNull(strstr(szLogged, "Unknowns has already been initialised."));
	AssertSize(1, gcUnknowns.NumElements());

	UFree(pcTest);
	UnknownsKill();

	StartCapturingLog(&cLog, &sLogConfig);
	UnknownsKill();
	StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
	AssertNotNull(strstr(szLogged, "Unknowns has already been Killed."));

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsRemoveFromOther(void)
{
	MemoryInit();

	CUnknowns		cA;
	CUnknowns		cB;
	CTestUnknown*	pcTest;
	CMemoryFile		cLog;
	SLogConfig		sLogConfig;
	char			szLogged[512];

	cA.Init("A", &gcConstructors);
	cB.Init("B", &gcConstructors);
	pcTest = cA.Add<CTestUnknown>();
	pcTest->Init();

	//An unknown in another Unknowns isn't removed, and that's an error.
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(cB.Remove(pcTest));
	StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
	AssertNotNull(strstr(szLogged, "Cannot remove [CTestUnknown] from Unknowns [B]: it is in Unknowns [A]."));
	AssertSize(1, cA.NumElements());

	AssertFalse(cA.Remove(NULL));
	AssertTrue(cA.Remove(pcTest));
	AssertSize(0, cA.NumElements());

	cB.Kill();
	cA.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsWithoutConstructors(void)
{
	MemoryInit();

	CUnknowns		cUnknowns;
	CTestUnknown*	pcTest;
	CMemoryFile		cLog;
	SLogConfig		sLogConfig;
	char			szLogged[512];

	//No constructors: Add<M> still works, adding by class name is an error.
	cUnknowns.Init("Plain", NULL);
	AssertSize(0, cUnknowns.GetIterableListsHeadNumElements());

	pcTest = cUnknowns.Add<CTestUnknown>();
	AssertNotNull(pcTest);
	pcTest->Init();

	StartCapturingLog(&cLog, &sLogConfig);
	AssertNull(cUnknowns.Add("CTestUnknown"));
	StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
	AssertNotNull(strstr(szLogged, "Unknowns [Plain] has no constructors to make class [CTestUnknown]."));

	pcTest->Kill();
	AssertSize(0, cUnknowns.NumElements());
	cUnknowns.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsIterablesMissing(void)
{
	MemoryInit();

	CUnknowns								cUnknowns;
	CIterables								cIterables;
	CTestIterableUnknown*					pcIterable;
	CTestIterableUnknown*					pcOther;
	SIteratorTemplate<CTestUnknown>			sIter;

	cUnknowns.Init("Iterables", &gcConstructors);
	pcIterable = cUnknowns.Add<CTestIterableUnknown>();
	pcIterable->Init(1);
	pcOther = cUnknowns.Add<CTestIterableUnknown>();
	pcOther->Init(2);
	AssertSize(2, cUnknowns.GetIterableListsHeadNumElements());

	//A class with no list (it isn't iterable) iterates nothing, and removing from that iteration does nothing.
	sIter.pcList = (CIterableList*)1;
	AssertNull(cUnknowns.StartIteration(&sIter));
	AssertNull(sIter.pcList);
	cUnknowns.RemoveDuringIteration(&sIter);
	AssertSize(2, cUnknowns.NumElements());

	//Remove says whether the list had the unknown.
	cIterables.Init();
	cIterables.Add(pcIterable);
	AssertFalse(cIterables.Remove(pcOther));
	AssertTrue(cIterables.Remove(pcIterable));
	AssertFalse(cIterables.Remove(pcIterable));
	cIterables.Kill();

	pcOther->Kill();
	pcIterable->Kill();
	cUnknowns.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Add<M> makes an M in the Unknowns, constructed, with its additional size
// after it, and all of it zero.  (A class that isn't a CUnknown doesn't
// compile.)
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsAddAdditionalSize(void)
{
	MemoryInit();
	UnknownsInit();

	CTestUnknown*	pcTest;
	uint8*			puiAdditional;
	size			i;
	bool			bZero;

	pcTest = gcUnknowns.Add<CTestUnknown>(32);
	AssertNotNull(pcTest);
	AssertString("CTestUnknown", pcTest->ClassName());
	AssertPointer(&gcUnknowns, pcTest->GetUnknownsThisIn());
	AssertInt((int32)0, pcTest->miCount);
	AssertSize(1, gcUnknowns.NumElements());

	puiAdditional = (uint8*)RemapSinglePointer(pcTest, sizeof(CTestUnknown));
	bZero = true;
	for (i = 0; i < 32; i++)
	{
		bZero &= puiAdditional[i] == 0;
	}
	AssertTrue(bZero);

	pcTest->Kill();
	AssertSize(0, gcUnknowns.NumElements());

	UnknownsKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's name in a file must end: it was looked up whatever followed it
// in memory.
//
//////////////////////////////////////////////////////////////////////////
void TestUnknownsAddFromBadHeader(void)
{
	static const uint32		auiLengths[] = { 0, 1, 12, 13, 14, 255, 256, 2000, 0x7fffffff, 0xfffffff0 };

	MemoryInit();
	UnknownsInit();

	CFileBasic	cFile;
	SLogConfig	sLogConfig;
	char		szName[2000];
	CUnknown*	pcUnknown;
	size		i;

	gcUnknowns.AddConstructor<CTestUnknown>();
	for (i = 0; i < sizeof(auiLengths) / sizeof(uint32); i++)
	{
		memset(szName, 'x', sizeof(szName));
		memcpy(szName, "CTestUnknown", 13);
		if (auiLengths[i] == 14)
		{
			szName[12] = 'x';
		}
		cFile.Init(MemoryFile());
		cFile.Open(EFM_Write_Create);
		AssertTrue(cFile.WriteData(&auiLengths[i], sizeof(uint32)));
		AssertTrue(cFile.WriteData(szName, sizeof(szName)));
		cFile.Close();

		cFile.Open(EFM_Read);
		sLogConfig = gcLogger.SetSilent();
		pcUnknown = gcUnknowns.AddFromHeader(&cFile);
		gcLogger.SetConfig(&sLogConfig);
		if (auiLengths[i] == 13)
		{
			AssertNotNull(pcUnknown);
			pcUnknown->Kill();
		}
		else
		{
			AssertNull(pcUnknown);
		}
		cFile.Close();
		cFile.Kill();
	}
	AssertSize(0, gcUnknowns.NumElements());

	UnknownsKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnknowns(void)
{
	BeginTests();

	TestUnknownListAddKill();
	TestUnknownListIterables();
	TestUnknownListRemoveDuringIteration();
	TestUnknownsFreeMacro();
	TestUnknownsInitKillTwice();
	TestUnknownsRemoveFromOther();
	TestUnknownsWithoutConstructors();
	TestUnknownsIterablesMissing();
	TestUnknownsAddAdditionalSize();
	TestUnknownsAddFromBadHeader();

	TestStatistics();
}

