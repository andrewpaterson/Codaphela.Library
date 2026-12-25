#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Sequence.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/LayeredConnection.h"
#include "StandardLib/Root.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Evolver.h"
#include "StandardLib/EvolverFile.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/NamedObjectFile.h"
#include "TestLib/AssertFile.h"
#include "TestLib/Assert.h"
#include "TestLib/CodabaseCrash.h"
#include "EvolverTestClasses.h"


#define TEST_EVOLVER_SCHEMA		"Evolve"

//The groups of objects a version 1 store is written with.
#define EVOLVER_NODES		0x01
#define EVOLVER_HOLDER		0x02
#define EVOLVER_DERIVED		0x04
#define EVOLVER_KEEPER		0x08
#define EVOLVER_BLOCK		0x10
#define EVOLVER_READER		0x20
#define EVOLVER_MERGE		0x40
#define EVOLVER_CACHE		0x80
#define EVOLVER_ALL			0xff


int		giEvolverBefore;
int		giEvolverAfter;
int		giEvolverSplits;
CChars	gszEvolverInstanceRuns;


//////////////////////////////////////////////////////////////////////////
//
// Version iVersion's classes (1 or 2), each under its name.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverAddConstructors(int iVersion)
{
	gcObjects.AddConstructor<CEvolveAnyHolder>();
	if (iVersion == 1)
	{
		gcObjects.AddConstructor<CEvolveNodeOne>();
		gcObjects.AddConstructor<CEvolvePartOne>();
		gcObjects.AddConstructor<CEvolveHolderOne>();
		gcObjects.AddConstructor<CArray<CEvolveNodeOne> >();
		gcObjects.AddConstructor<CEvolveDerivedOne>();
		gcObjects.AddConstructor<CEvolveOldName>();
		gcObjects.AddConstructor<CEvolveKeeperOne>();
		gcObjects.AddConstructor<CEvolveBlockOne>();
		gcObjects.AddConstructor<CEvolveReaderOne>();
		gcObjects.AddConstructor<CEvolveMergeBOne>();
		gcObjects.AddConstructor<CEvolveMergeAOne>();
		gcObjects.AddConstructor<CEvolveCacheOne>();
		gcObjects.AddConstructor<CEvolveCacheUserOne>();
		gcObjects.AddConstructor<CEvolveCopiedOne>();
		gcObjects.AddConstructor<CEvolveSplitOne>();
		gcObjects.AddConstructor<CEvolveSubOne>();
		gcObjects.AddConstructor<CEvolveShadowOne>();
		gcObjects.AddConstructor<CEvolveSaverUserOne>();
		gcObjects.AddConstructor<CEvolveMoverOne>();
	}
	else
	{
		gcObjects.AddConstructor<CEvolveNodeTwo>();
		gcObjects.AddConstructor<CEvolvePartTwo>();
		gcObjects.AddConstructor<CEvolveHolderTwo>();
		gcObjects.AddConstructor<CArray<CEvolveNodeTwo> >();
		gcObjects.AddConstructor<CEvolveDerivedTwo>();
		gcObjects.AddConstructor<CEvolveNewName>();
		gcObjects.AddConstructor<CEvolveKeeperTwo>();
		gcObjects.AddConstructor<CEvolveBlockTwo>();
		gcObjects.AddConstructor<CEvolveReaderTwo>();
		gcObjects.AddConstructor<CEvolveMergeBTwo>();
		gcObjects.AddConstructor<CEvolveMergeATwo>();
		gcObjects.AddConstructor<CEvolveCacheTwo>();
		gcObjects.AddConstructor<CEvolveCacheUserTwo>();
		gcObjects.AddConstructor<CEvolveCopiedTwo>();
		gcObjects.AddConstructor<CEvolveSplitTwo>();
		gcObjects.AddConstructor<CEvolveSubTwo>();
		gcObjects.AddConstructor<CEvolveShadowTwo>();
		gcObjects.AddConstructor<CEvolveSaverUserTwo>();
		gcObjects.AddConstructor<CEvolveMoverTwo>();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A session of the store in szDirectory as the schema's program of major
// version uiMajor with version iVersion's classes (1 or 2).
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverBegin(const char* szDirectory, CCodabase** ppcDatabase, CSequence** ppcSequence, uint32 uiMajor, int iVersion)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	*ppcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	*ppcDatabase = CCodabaseFactory::Create(szDirectory, DS_No);
	(*ppcDatabase)->Open();
	ObjectsInit(*ppcDatabase, *ppcSequence);
	gcObjects.SetSchemaIdentity(TEST_EVOLVER_SCHEMA, uiMajor, 0);
	TestEvolverAddConstructors(iVersion);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverEnd(CCodabase* pcDatabase, CSequence* pcSequence)
{
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
	DataIOKill();
	TypesKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A new store in szDirectory, written by version 1 at major version 1,
// holding the groups of objects iGroups says.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverWriteOne(const char* szDirectory, int iGroups)
{
	CFileUtil					cFileUtil;
	CCodabase*					pcDatabase;
	CSequence*					pcSequence;
	Ptr<CEvolveNodeOne>			pNode1;
	Ptr<CEvolveNodeOne>			pNode2;
	Ptr<CEvolveHolderOne>		pHolder;
	Ptr<CEvolveDerivedOne>		pDerived;
	Ptr<CEvolveKeeperOne>		pKeeper;
	Ptr<CEvolveBlockOne>		pBlock;
	Ptr<CEvolveReaderOne>		pReader;
	Ptr<CEvolveMergeAOne>		pMergeA;
	Ptr<CEvolveMergeBOne>		pMergeB;
	Ptr<CEvolveAnyHolder>		pAny;
	Ptr<CEvolveCacheUserOne>	pUser;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 1, 1);

	if (iGroups & (EVOLVER_NODES | EVOLVER_HOLDER | EVOLVER_READER))
	{
		pNode1 = OPNMalloc<CEvolveNodeOne>("Node1");
		pNode1->miValue = 1;
		pNode1->miCountOld = -32767;
		pNode1->muiLengthOld = 65534;
		pNode1->mszLabel.Set("one");
		pNode2 = OPNMalloc<CEvolveNodeOne>("Node2");
		pNode2->miValue = 2;
		pNode2->mszLabel.Set("two");
		pNode1->mpNext = pNode2;
		ORoot()->Add(pNode1);
	}
	if (iGroups & EVOLVER_HOLDER)
	{
		pHolder = OPNMalloc<CEvolveHolderOne>("Holder");
		pHolder->mcPart.miX = 3;
		pHolder->mcPart.miY = 4;
		pHolder->miH = 5;
		pHolder->macNodes.Add(pNode2);
		ORoot()->Add(pHolder);
	}
	if (iGroups & EVOLVER_DERIVED)
	{
		pDerived = OPNMalloc<CEvolveDerivedOne>("Derived");
		pDerived->miBase = 10;
		pDerived->miOwn = 11;
		ORoot()->Add(pDerived);
	}
	if (iGroups & EVOLVER_KEEPER)
	{
		pKeeper = OPNMalloc<CEvolveKeeperOne>("Keeper");
		pKeeper->mpRenamed = OPMalloc<CEvolveOldName>();
		pKeeper->mpRenamed->mi = 21;
		ORoot()->Add(pKeeper);
	}
	if (iGroups & EVOLVER_BLOCK)
	{
		pBlock = OPNMalloc<CEvolveBlockOne>("Block");
		pBlock->miSaved = 31;
		ORoot()->Add(pBlock);
	}
	if (iGroups & EVOLVER_READER)
	{
		pReader = OPNMalloc<CEvolveReaderOne>("Reader");
		pReader->mpNode = pNode1;
		ORoot()->Add(pReader);
	}
	if (iGroups & EVOLVER_MERGE)
	{
		pMergeB = OPMalloc<CEvolveMergeBOne>();
		pMergeB->miB = 41;
		pMergeA = OPNMalloc<CEvolveMergeAOne>("MergeA");
		pMergeA->miA = 42;
		pMergeA->mpB = pMergeB;
		pAny = OPNMalloc<CEvolveAnyHolder>("AnyHolder");
		pAny->mpAny = pMergeB;
		ORoot()->Add(pMergeA);
		ORoot()->Add(pAny);
	}
	if (iGroups & EVOLVER_CACHE)
	{
		pUser = OPNMalloc<CEvolveCacheUserOne>("CacheUser");
		pUser->mpCache = OPMalloc<CEvolveCacheOne>();
		pUser->mpCache->mi = 51;
		ORoot()->Add(pUser);
	}

	pNode1 = NULL;
	pNode2 = NULL;
	pHolder = NULL;
	pDerived = NULL;
	pKeeper = NULL;
	pBlock = NULL;
	pReader = NULL;
	pMergeA = NULL;
	pMergeB = NULL;
	pAny = NULL;
	pUser = NULL;
	ObjectsFlush();
	TestEvolverEnd(pcDatabase, pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// The rules of the version 2 evolver.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverNode(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveNodeTwo*	pcNode;
	int32			iValue;
	uint64			uiOnDisk;

	pcNode = (CEvolveNodeTwo*)pcObject;
	ReturnOnFalse(pcOld->GetInt32("miValue", &iValue));
	ReturnOnFalse(pcOld->GetSInt("miCountOld", &pcNode->miCountNew));
	ReturnOnFalse(pcOld->GetSize("muiLengthOld", &pcNode->muiLengthNew));
	ReturnOnFalse(pcOld->GetSize("muiNoneOld", &pcNode->muiNoneNew));
	ReturnOnFalse(pcOld->GetData("muiLengthOld", &uiOnDisk, sizeof(uiOnDisk)));
	AssertTrue(uiOnDisk == (uint64)pcNode->muiLengthNew);
	pcNode->mlValue = (int64)iValue * 1000;
	pcNode->miGained = 7;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverHolder(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveHolderTwo*	pcHolder;

	pcHolder = (CEvolveHolderTwo*)pcObject;
	pcHolder->mcPart.miZ = pcHolder->mcPart.miX + pcHolder->mcPart.miY;
	return CEvolver::EvolveLoadBlock(pcOld, pcObject, pcEvolver);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverBase(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveBaseTwo*	pcBase;

	pcBase = (CEvolveBaseTwo*)pcObject;
	pcBase->miBaseGained = pcBase->miBase * 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverReader(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveReaderTwo*	pcReader;
	CEvolveNodeTwo*		pcNode;

	//The node is loaded here: if its rule hasn't run the evolver refuses the read and stops.
	pcReader = (CEvolveReaderTwo*)pcObject;
	pcNode = &pcReader->mpNode;
	if (pcNode == NULL)
	{
		return false;
	}
	pcReader->mlCopied = pcNode->mlValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverMergeA(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveMergeATwo*		pcMergeA;
	Ptr<CEvolveMergeBTwo>	pMergeB;

	pcMergeA = (CEvolveMergeATwo*)pcObject;
	pMergeB = pcOld->GetPointer("mpB");
	pcMergeA->miFromB = pMergeB->miB;
	pcEvolver->Merged(pMergeB.GetIndex(), pcMergeA->GetIndex());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverRetireMergeB(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	OIndex		oiInto;
	CPointer	pInto;

	oiInto = pcEvolver->GetMergedInto(pcObject->GetIndex());
	if (oiInto == INVALID_O_INDEX)
	{
		return false;
	}
	pInto = pcEvolver->GetObjects()->Get(oiInto);
	return pcEvolver->Retire(pcObject, pInto.BaseObject());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverBefore(CEvolver* pcEvolver)
{
	giEvolverBefore++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// After every instance's rules: the merged object is gone.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverAfter(CEvolver* pcEvolver)
{
	Ptr<CEvolveAnyHolder>	pAny;

	giEvolverAfter++;
	pAny = pcEvolver->GetObjects()->Get("AnyHolder");
	return pAny.IsNotNull() && pAny->mpAny.IsNotNull() && (StringCompare(pAny->mpAny->ClassName(), "CEvolveMergeA") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The version 2 evolver's table, rows in their order: the reader's
// before the node's if bWrongOrder.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverRows(CEvolver* pcEvolver, bool bWrongOrder)
{
	pcEvolver->AddRename("CEvolveOldName", "CEvolveNewName");
	pcEvolver->AddDatabaseChangeBefore(TestEvolverBefore);
	pcEvolver->AddDropTransient("CEvolveCache");
	if (bWrongOrder)
	{
		pcEvolver->AddFieldChange("CEvolveReader", TestEvolverReader);
	}
	pcEvolver->AddFieldChange("CEvolveNode", TestEvolverNode);
	pcEvolver->AddFieldChange("CEvolveHolder", TestEvolverHolder);
	pcEvolver->AddFieldChange("CEvolveBase", TestEvolverBase);
	pcEvolver->AddFieldChange("CEvolveBlock", CEvolver::EvolveLoadBlock);
	if (!bWrongOrder)
	{
		pcEvolver->AddFieldChange("CEvolveReader", TestEvolverReader);
	}
	pcEvolver->AddFieldChange("CEvolveMergeA", TestEvolverMergeA);
	pcEvolver->AddInstanceChange("CEvolveMergeB", TestEvolverRetireMergeB);
	pcEvolver->AddDatabaseChangeAfter(TestEvolverAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// A store of every group evolved from major version 1 to 2, then opened
// as version 2's program opens it.  If bKept the store is a copy of one a
// 64 bit build wrote, which every build evolves.  It was written when a
// collection saved whether it was a subroot and a record listed its
// object's holders after its fields.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverEvolve(bool bKept)
{
	CFileUtil					cFileUtil;
	CCodabase*					pcDatabase;
	CSequence*					pcSequence;
	CEvolver					cEvolver;
	CObjectSchema*				pcSchema;
	Ptr<CEvolveNodeTwo>			pNode1;
	Ptr<CEvolveHolderTwo>		pHolder;
	Ptr<CEvolveDerivedTwo>		pDerived;
	Ptr<CEvolveKeeperTwo>		pKeeper;
	Ptr<CEvolveBlockTwo>		pBlock;
	Ptr<CEvolveReaderTwo>		pReader;
	Ptr<CEvolveMergeATwo>		pMergeA;
	Ptr<CEvolveAnyHolder>		pAny;
	Ptr<CEvolveCacheUserTwo>	pUser;
	OIndex						oiKeeper;
	uint32						uiRenamedType;
	char						acKeeper[256];
	char						acKeeperAfter[256];
	lsize						uiKeeperSize;
	lsize						uiKeeperSizeAfter;
	char						szDirectory[] = "Output" _FS_ "Evolver" _FS_ "Evolve";

	if (bKept)
	{
		cFileUtil.RemoveDir(szDirectory);
		AssertTrue(cFileUtil.TouchDir(szDirectory));
		AssertTrue(cFileUtil.CopyDir("Input" _FS_ "EvolverStore", szDirectory));
	}
	else
	{
		TestEvolverWriteOne(szDirectory, EVOLVER_ALL);
	}

	giEvolverBefore = 0;
	giEvolverAfter = 0;
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);

	//The keeper of the renamed class, which needs no row, and the renamed class's number.
	oiKeeper = pcDatabase->GetIndex("Keeper");
	AssertTrue(pcDatabase->Get(oiKeeper, &uiKeeperSize, acKeeper, sizeof(acKeeper)));
	uiRenamedType = gcObjects.GetSchema()->GetClassType("CEvolveOldName");

	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	if (bKept)
	{
		cEvolver.AddFieldChange("CArrayCommonObject", CEvolver::EvolveLoadBlock);
	}
	AssertTrue(cEvolver.Evolve());
	AssertFalse(cEvolver.IsStopped());
	AssertSize(2, cEvolver.NumInstances("CEvolveNode"));
	AssertSize(1, cEvolver.NumInstances("CEvolveDerived"));
	AssertSize(0, cEvolver.NumInstances("CEvolveKeeper"));
	AssertSize(1, cEvolver.NumInstances("CEvolveMergeB"));
	AssertInt(1, giEvolverBefore);
	AssertInt(1, giEvolverAfter);
	cEvolver.Kill();

	//The renamed class keeps its number, and its keeper's record isn't written again.
	AssertInt(uiRenamedType, gcObjects.GetSchema()->GetClassType("CEvolveNewName"));
	AssertTrue(pcDatabase->Get(oiKeeper, &uiKeeperSizeAfter, acKeeperAfter, sizeof(acKeeperAfter)));
	AssertLong(uiKeeperSize, uiKeeperSizeAfter);
	AssertMemory(acKeeper, acKeeperAfter, (size)uiKeeperSize);
	TestEvolverEnd(pcDatabase, pcSequence);

	//Version 2's program opens it.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	pNode1 = gcObjects.Get("Node1");
	AssertTrue(pNode1.IsNotNull());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
	AssertLong(1000, pNode1->mlValue);
	AssertInt(7, pNode1->miGained);
	AssertString("one", pNode1->mszLabel.Text());
	AssertInt(-1234, pNode1->miCount);
	AssertInt(-32767, pNode1->miCountNew);
	AssertSize(MAX_SIZE, pNode1->muiLength);
	AssertSize(65534, pNode1->muiLengthNew);
	AssertSize(MAX_SIZE, pNode1->muiNoneNew);
	AssertLong(2000, pNode1->mpNext->mlValue);
	AssertString("two", pNode1->mpNext->mszLabel.Text());

	pHolder = gcObjects.Get("Holder");
	AssertInt(3, pHolder->mcPart.miX);
	AssertInt(4, pHolder->mcPart.miY);
	AssertInt(7, pHolder->mcPart.miZ);
	AssertInt(5, pHolder->miH);
	AssertSize(1, pHolder->macNodes.NumElements());
	AssertLong(2000, pHolder->macNodes.Get(0)->mlValue);

	pDerived = gcObjects.Get("Derived");
	AssertInt(10, pDerived->miBase);
	AssertInt(20, pDerived->miBaseGained);
	AssertInt(11, pDerived->miOwn);

	pKeeper = gcObjects.Get("Keeper");
	AssertInt(21, pKeeper->mpRenamed->mi);
	AssertString("CEvolveNewName", pKeeper->mpRenamed->ClassName());

	pBlock = gcObjects.Get("Block");
	AssertInt(31, pBlock->miSaved);

	pReader = gcObjects.Get("Reader");
	AssertLong(1000, pReader->mlCopied);
	AssertLong(1000, pReader->mpNode->mlValue);

	pMergeA = gcObjects.Get("MergeA");
	AssertInt(42, pMergeA->miA);
	AssertInt(41, pMergeA->miFromB);
	pAny = gcObjects.Get("AnyHolder");
	AssertTrue(pAny->mpAny.IsNotNull());
	AssertLong(pMergeA.GetIndex(), pAny->mpAny.GetIndex());

	pUser = gcObjects.Get("CacheUser");
	AssertTrue(pUser.IsNotNull());
	AssertTrue(pUser->mpCache.IsNull());

	pcSchema = gcObjects.GetSchema();
	AssertInt(2, pcSchema->GetMajorVersion());
	AssertFalse(pcSchema->IsEvolving());
	AssertTrue(pcSchema->GetClass("CEvolveOldName") == NULL);
	AssertTrue(pcSchema->GetClass("CEvolveNewName") != NULL);
	AssertTrue(pcSchema->GetClass("CEvolveMergeB") == NULL);
	AssertTrue(pcSchema->GetClass("CEvolveCache") == NULL);
	AssertTrue(pcSchema->GetClass("CEvolveNode")->macUnmanaged.NumElements() == 8);

	pNode1 = NULL;
	pHolder = NULL;
	pDerived = NULL;
	pKeeper = NULL;
	pBlock = NULL;
	pReader = NULL;
	pMergeA = NULL;
	pAny = NULL;
	pUser = NULL;
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// What can't be evolved is listed, all of it, and nothing is written:
// version 1's program still opens the store.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverChecks(void)
{
	CFileUtil			cFileUtil;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	CEvolver			cEvolver;
	CChars				szFailures;
	Ptr<CEvolveNodeOne>	pNode1;
	SLogConfig			sLogConfig;
	char				szDirectory[] = "Output" _FS_ "Evolver" _FS_ "Checks";

	TestEvolverWriteOne(szDirectory, EVOLVER_ALL);

	//No rows, and an evolver of major version 3.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 3, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 3, 0);
	szFailures.Init();
	AssertFalse(cEvolver.Check(&szFailures));
	AssertTrue(szFailures.Contains("its classes are at major version [1]: the evolver of major version [2] is run first"));
	AssertTrue(szFailures.Contains("it holds class [CEvolveOldName], which this program hasn't"));
	AssertTrue(szFailures.Contains("class [CEvolveNode] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveHolder] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveDerived] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveMergeB] is deprecated and has no row"));
	AssertTrue(szFailures.Contains("class [CEvolveCache] is transient now"));
	AssertTrue(szFailures.Contains("class [CEvolveKeeper] changed and has no rule"));  //Its pointer names the class without the rename.
	AssertFalse(szFailures.Contains("CEvolveAnyHolder"));
	szFailures.Kill();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//Of another schema; the base's rule doesn't serve a derived class whose own fields changed.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, "Other", 2, 0);
	szFailures.Init();
	AssertFalse(cEvolver.Check(&szFailures));
	AssertTrue(szFailures.Contains("it is of schema [Evolve], and this evolver's is [Other]"));
	szFailures.Kill();
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 1, 1);
	pNode1 = gcObjects.Get("Node1");
	AssertTrue(pNode1.IsNotNull());
	AssertInt(1, pNode1->miValue);
	AssertInt(1, gcObjects.GetSchema()->GetMajorVersion());
	AssertFalse(gcObjects.GetSchema()->IsEvolving());
	pNode1 = NULL;
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A rule that reads an object of a changed class whose rule comes later
// stops the run, and the store, marked as being evolved, is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverWrongOrder(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CEvolver				cEvolver;
	Ptr<CEvolveReaderTwo>	pReader;
	SLogConfig				sLogConfig;
	char					szDirectory[] = "Output" _FS_ "Evolver" _FS_ "WrongOrder";

	TestEvolverWriteOne(szDirectory, EVOLVER_ALL);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, true);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cEvolver.IsStopped());
	cEvolver.Kill();
	ObjectsDiscard();  //The part of a batch that was written before it failed.
	TestEvolverEnd(pcDatabase, pcSequence);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	sLogConfig = gcLogger.SetSilent();
	pReader = gcObjects.Get("Reader");
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pReader.IsNull());
	AssertInt(SC_Refused, gcObjects.GetSchemaCheck());
	AssertTrue(gcObjects.GetSchema()->IsEvolving());
	AssertInt(1, gcObjects.GetSchema()->GetEvolvingFrom());
	AssertInt(2, gcObjects.GetSchema()->GetEvolvingTo());
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A rule that leaves a block unread stops the run.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverBlockLeft(void)
{
	CFileUtil		cFileUtil;
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	CEvolver		cEvolver;
	SLogConfig		sLogConfig;
	char			szDirectory[] = "Output" _FS_ "Evolver" _FS_ "BlockLeft";

	TestEvolverWriteOne(szDirectory, EVOLVER_BLOCK);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	cEvolver.AddFieldChange("CEvolveBlock", CEvolver::EvolveEmpty);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cEvolver.IsStopped());
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A session of no store with version iVersion's classes, for files.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverBeginFileSession(uint32 uiMajor, int iVersion)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	ObjectsInit();
	gcObjects.SetSchemaIdentity(TEST_EVOLVER_SCHEMA, uiMajor, 0);
	TestEvolverAddConstructors(iVersion);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverEndFileSession(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file written by version 1: an array, "Top", holding a node, a
// holder of a part and an array of nodes, a keeper of a renamed class, a
// user of a class made transient, a merging object, a holder of the
// object it merges, the merged object itself, and a reader of the node.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverWriteOneFile(const char* szDirectory, const char* szFilename)
{
	CFileUtil					cFileUtil;
	Ptr<CArrayObject>			pTop;
	Ptr<CEvolveNodeOne>			pNode1;
	Ptr<CEvolveNodeOne>			pNode2;
	Ptr<CEvolveHolderOne>		pHolder;
	Ptr<CEvolveKeeperOne>		pKeeper;
	Ptr<CEvolveCacheUserOne>	pUser;
	Ptr<CEvolveMergeAOne>		pMergeA;
	Ptr<CEvolveMergeBOne>		pMergeB;
	Ptr<CEvolveAnyHolder>		pAny;
	Ptr<CEvolveReaderOne>		pReader;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	TestEvolverBeginFileSession(1, 1);

	pTop = OPNMalloc<CArrayObject>("Top");
	ORoot()->Add(pTop);
	pNode1 = OPNMalloc<CEvolveNodeOne>("Node1");
	pNode1->miValue = 1;
	pNode1->mszLabel.Set("one");
	pNode2 = OPMalloc<CEvolveNodeOne>();
	pNode2->miValue = 2;
	pNode2->mszLabel.Set("two");
	pNode1->mpNext = pNode2;
	pHolder = OPNMalloc<CEvolveHolderOne>("Holder");
	pHolder->mcPart.miX = 3;
	pHolder->mcPart.miY = 4;
	pHolder->miH = 5;
	pHolder->macNodes.Add(pNode2);
	pKeeper = OPNMalloc<CEvolveKeeperOne>("Keeper");
	pKeeper->mpRenamed = OPMalloc<CEvolveOldName>();
	pKeeper->mpRenamed->mi = 21;
	pUser = OPNMalloc<CEvolveCacheUserOne>("CacheUser");
	pUser->mpCache = OPMalloc<CEvolveCacheOne>();
	pUser->mpCache->mi = 51;
	pMergeB = OPMalloc<CEvolveMergeBOne>();
	pMergeB->miB = 41;
	pMergeA = OPNMalloc<CEvolveMergeAOne>("MergeA");
	pMergeA->miA = 42;
	pMergeA->mpB = pMergeB;
	pAny = OPNMalloc<CEvolveAnyHolder>("AnyHolder");
	pAny->mpAny = pMergeB;
	pTop->Add(pNode1);
	pTop->Add(pHolder);
	pTop->Add(pKeeper);
	pTop->Add(pUser);
	pTop->Add(pMergeA);
	pTop->Add(pAny);
	pTop->Add(pMergeB);
	pReader = OPNMalloc<CEvolveReaderOne>("Reader");
	pReader->mpNode = pNode1;
	pTop->Add(pReader);
	AssertTrue(WriteNamedObjectFile(&pTop, szFilename));

	pReader = NULL;
	pNode1 = NULL;
	pNode2 = NULL;
	pHolder = NULL;
	pKeeper = NULL;
	pUser = NULL;
	pMergeA = NULL;
	pMergeB = NULL;
	pAny = NULL;
	pTop = NULL;
	TestEvolverEndFileSession();
}


//////////////////////////////////////////////////////////////////////////
//
// The file evolved by the version 2 evolver: true if it was.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverEvolveFile(const char* szFilename, bool bWrongOrder)
{
	CEvolverFile	cFile;
	CEvolver		cEvolver;
	bool			bEvolved;
	SLogConfig		sLogConfig;

	MemoryInit();
	TypesInit();
	DataIOInit();
	AssertTrue(cFile.Init(szFilename));
	ObjectsInit(&cFile, &cFile);
	gcObjects.SetSchemaIdentity(TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverAddConstructors(2);

	giEvolverBefore = 0;
	giEvolverAfter = 0;
	cEvolver.Init(&gcObjects, &cFile, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, bWrongOrder);
	if (bWrongOrder)
	{
		sLogConfig = gcLogger.SetSilent();
	}
	bEvolved = cEvolver.Evolve();
	if (bWrongOrder)
	{
		gcLogger.SetConfig(&sLogConfig);
		AssertTrue(cEvolver.IsStopped());
	}
	else
	{
		AssertSize(2, cEvolver.NumInstances("CEvolveNode"));
		AssertSize(1, cEvolver.NumInstances("CEvolveMergeB"));
		AssertInt(1, giEvolverBefore);
		AssertInt(1, giEvolverAfter);
	}
	cEvolver.Kill();
	ObjectsKill(false);
	cFile.Kill();
	DataIOKill();
	TypesKill();
	MemoryKill();
	return bEvolved;
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file evolved, then read by version 2's program; and a run that
// stops leaving the file as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverFile(void)
{
	CFileUtil					cFileUtil;
	Ptr<CArrayObject>			pTop;
	Ptr<CEvolveNodeTwo>			pNode1;
	Ptr<CEvolveHolderTwo>		pHolder;
	Ptr<CEvolveKeeperTwo>		pKeeper;
	Ptr<CEvolveCacheUserTwo>	pUser;
	Ptr<CEvolveMergeATwo>		pMergeA;
	Ptr<CEvolveAnyHolder>		pAny;
	Ptr<CEvolveReaderTwo>		pReader;
	bool						bRefused;
	char						szDirectory[] = "Output" _FS_ "Evolver" _FS_ "File";
	char						szFilename[] = "Output" _FS_ "Evolver" _FS_ "File" _FS_ "Evolve.DRG";
	char						szBefore[] = "Output" _FS_ "Evolver" _FS_ "File" _FS_ "Before.DRG";
	char						szEvolved[] = "Output" _FS_ "Evolver" _FS_ "File" _FS_ "Evolve.Evolved.DRG";

	//A run that stops: the file is as it was, and nothing is left beside it.
	TestEvolverWriteOneFile(szDirectory, szFilename);
	AssertTrue(cFileUtil.Copy(szFilename, szBefore));
	AssertFalse(TestEvolverEvolveFile(szFilename, true));
	AssertFile(szBefore, szFilename);
	AssertFalse(cFileUtil.Exists(szEvolved));

	AssertTrue(TestEvolverEvolveFile(szFilename, false));
	AssertFalse(cFileUtil.Exists(szEvolved));

	TestEvolverBeginFileSession(2, 2);
	bRefused = true;
	pTop = ReadNamedObjectFile(szFilename, "Top", &bRefused);
	AssertFalse(bRefused);
	AssertTrue(pTop.IsNotNull());
	AssertSize(8, pTop->NumElements());

	pNode1 = pTop->Get(0);
	AssertLong(1000, pNode1->mlValue);
	AssertInt(7, pNode1->miGained);
	AssertString("one", pNode1->mszLabel.Text());
	AssertLong(2000, pNode1->mpNext->mlValue);

	pHolder = pTop->Get(1);
	AssertInt(3, pHolder->mcPart.miX);
	AssertInt(4, pHolder->mcPart.miY);
	AssertInt(7, pHolder->mcPart.miZ);
	AssertInt(5, pHolder->miH);
	AssertSize(1, pHolder->macNodes.NumElements());
	AssertLong(2000, pHolder->macNodes.Get(0)->mlValue);

	pKeeper = pTop->Get(2);
	AssertInt(21, pKeeper->mpRenamed->mi);
	AssertString("CEvolveNewName", pKeeper->mpRenamed->ClassName());

	pUser = pTop->Get(3);
	AssertTrue(pUser->mpCache.IsNull());

	pMergeA = pTop->Get(4);
	AssertInt(42, pMergeA->miA);
	AssertInt(41, pMergeA->miFromB);
	pAny = pTop->Get(5);
	AssertTrue(pAny->mpAny.IsNotNull());
	AssertString("CEvolveMergeA", pAny->mpAny->ClassName());
	AssertString("CEvolveMergeA", pTop->Get(6)->ClassName());
	pReader = pTop->Get(7);
	AssertLong(1000, pReader->mlCopied);

	pNode1 = NULL;
	pHolder = NULL;
	pKeeper = NULL;
	pUser = NULL;
	pMergeA = NULL;
	pAny = NULL;
	pReader = NULL;
	pTop = NULL;
	TestEvolverEndFileSession();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A game's layer over a level, each of major version 1, opened as the
// schema's program of major version uiMajor with version iVersion's
// classes: the stack TestLayeredObjects makes.
//
//////////////////////////////////////////////////////////////////////////
struct STestEvolverStack
{
	CCodabase*			pcLevel;
	CSequence*			pcLevelSequence;
	CCodabase*			pcWritable;
	CSequence*			pcGameSequence;
	CLayeredConnection	cLayered;

	void Init(const char* szLevel, const char* szGame, uint32 uiMajor, int iVersion)
	{
		MemoryInit();
		TypesInit();
		DataIOInit();
		pcLevelSequence = CSequenceFactory::Create(szLevel, DS_No);
		pcLevel = CCodabaseFactory::Create(szLevel, DS_No);
		pcWritable = CCodabaseFactory::Create(szGame, DS_No);
		pcGameSequence = CSequenceFactory::Create(szGame, DS_No);
		AssertTrue(pcWritable->Open());
		cLayered.Init(pcWritable, pcGameSequence);
		AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
		ObjectsInit(&cLayered, cLayered.GetSequence());
		gcObjects.SetSchemaIdentity(TEST_EVOLVER_SCHEMA, uiMajor, 0);
		TestEvolverAddConstructors(iVersion);
	}

	//noinspection DuplicatedCode: the stack of a test of its own; TestLayeredObjects' ends without closing too.
	void Kill(void)
	{
		ObjectsKill(false);
		cLayered.Kill();
		AssertTrue(pcWritable->Close());
		SafeKill(pcWritable);
		SafeKill(pcGameSequence);
		SafeKill(pcLevel);
		SafeKill(pcLevelSequence);
		DataIOKill();
		TypesKill();
		MemoryKill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The level's evolver run on its own store.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverEvolveLevel(const char* szLevel)
{
	CCodabase*	pcDatabase;
	CSequence*	pcSequence;
	CEvolver	cEvolver;

	TestEvolverBegin(szLevel, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	AssertTrue(cEvolver.Evolve());
	AssertSize(2, cEvolver.NumInstances("CEvolveNode"));
	AssertSize(1, cEvolver.NumInstances("CEvolveHolder"));
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// A layered stack evolved a layer at a time, the bottom first.  Its top
// layer, run before the level under it, is refused with nothing written.
// The level evolved on its own, the top is evolved over it: only the
// top's records, among them the level's second node, copied up when the
// top changed it, and if bCopied its first and the object that is merged,
// which the level's own were evolved under.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverLayers(bool bCopied)
{
	CFileUtil				cFileUtil;
	STestEvolverStack		sStack;
	CEvolver				cEvolver;
	CChars					szFailures;
	SLogConfig				sLogConfig;
	Ptr<CEvolveNodeOne>		pNode1;
	Ptr<CEvolveNodeOne>		pNode2;
	Ptr<CEvolveNodeOne>		pNode3;
	Ptr<CEvolveReaderOne>	pReader;
	Ptr<CEvolveNodeTwo>		pNodeTwo;
	Ptr<CEvolveReaderTwo>	pReaderTwo;
	Ptr<CEvolveHolderTwo>	pHolder;
	Ptr<CEvolveAnyHolder>	pAny;
	Ptr<CEvolveMergeATwo>	pMergeA;
	OIndex					oiNode1;
	OIndex					oiMergeB;
	char					szLevel[] = "Output" _FS_ "Evolver" _FS_ "Layers" _FS_ "Level";
	char					szGame[] = "Output" _FS_ "Evolver" _FS_ "Layers" _FS_ "Game";
	char					szLayers[] = "Output" _FS_ "Evolver" _FS_ "Layers";

	cFileUtil.RemoveDir(szLayers);
	TestEvolverWriteOne(szLevel, EVOLVER_NODES | EVOLVER_HOLDER | EVOLVER_MERGE);
	cFileUtil.TouchDir(szGame);

	//The game, over the level: a node of its own after the level's second, a reader of the level's first, and a holder of
	//the level's object that is merged.
	sStack.Init(szLevel, szGame, 1, 1);
	pNode1 = gcObjects.Get("Node1");
	pNode2 = gcObjects.Get("Node2");
	oiNode1 = pNode1.GetIndex();
	pNode3 = OPNMalloc<CEvolveNodeOne>("Node3");
	pNode3->miValue = 3;
	pNode3->mszLabel.Set("three");
	pNode2->mpNext = pNode3;
	pReader = OPNMalloc<CEvolveReaderOne>("Reader");
	pReader->mpNode = pNode1;
	ORoot()->Add(pReader);
	pAny = gcObjects.Get("AnyHolder");
	oiMergeB = pAny->mpAny.GetIndex();
	pAny = OPNMalloc<CEvolveAnyHolder>("GameAny");
	pAny->mpAny = gcObjects.Get(oiMergeB);
	ORoot()->Add(pAny);
	if (bCopied)
	{
		pNode1->SetDirty(true);
		pAny->mpAny.BaseObject()->SetDirty(true);
	}
	pAny = NULL;
	pNode1 = NULL;
	pNode2 = NULL;
	pNode3 = NULL;
	pReader = NULL;
	AssertTrue(ObjectsFlush());
	AssertSize(0, sStack.cLayered.LayerOf(SCHEMA_O_INDEX));
	AssertSize(bCopied ? 0 : 1, sStack.cLayered.LayerOf(oiNode1));
	AssertSize(bCopied ? 0 : 1, sStack.cLayered.LayerOf(oiMergeB));
	sStack.Kill();

	//The top first is refused: the level under it is still at major version 1.
	sStack.Init(szLevel, szGame, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	szFailures.Init();
	AssertFalse(cEvolver.Check(&szFailures));
	AssertTrue(szFailures.Contains("layer [1] under its top is of schema [Evolve] at major version [1]"));
	szFailures.Kill();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(gcObjects.GetSchema()->IsEvolving());
	cEvolver.Kill();
	sStack.Kill();

	//Version 1's program still reads it.
	sStack.Init(szLevel, szGame, 1, 1);
	pReader = gcObjects.Get("Reader");
	AssertTrue(pReader.IsNotNull());
	AssertInt(1, pReader->mpNode->miValue);
	AssertInt(3, pReader->mpNode->mpNext->mpNext->miValue);
	pReader = NULL;
	sStack.Kill();

	//The level, then the game.
	TestEvolverEvolveLevel(szLevel);
	sStack.Init(szLevel, szGame, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	AssertTrue(cEvolver.Evolve());
	AssertFalse(cEvolver.IsStopped());
	AssertSize(bCopied ? 3 : 2, cEvolver.NumInstances("CEvolveNode"));
	AssertSize(1, cEvolver.NumInstances("CEvolveReader"));
	AssertSize(0, cEvolver.NumInstances("CEvolveHolder"));
	AssertSize(bCopied ? 1 : 0, cEvolver.NumInstances("CEvolveMergeB"));
	AssertTrue(cEvolver.GetMergedInto(oiMergeB) != INVALID_O_INDEX);
	cEvolver.Kill();
	sStack.Kill();

	//Version 2's program opens the stack.
	sStack.Init(szLevel, szGame, 2, 2);
	pReaderTwo = gcObjects.Get("Reader");
	AssertTrue(pReaderTwo.IsNotNull());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
	AssertLong(1000, pReaderTwo->mlCopied);
	pNodeTwo = pReaderTwo->mpNode;
	AssertLong(1000, pNodeTwo->mlValue);
	AssertInt(7, pNodeTwo->miGained);
	AssertLong(2000, pNodeTwo->mpNext->mlValue);
	AssertLong(3000, pNodeTwo->mpNext->mpNext->mlValue);
	AssertString("three", pNodeTwo->mpNext->mpNext->mszLabel.Text());
	pHolder = gcObjects.Get("Holder");
	AssertSize(1, sStack.cLayered.LayerOf(pHolder.GetIndex()));
	AssertInt(7, pHolder->mcPart.miZ);
	AssertLong(2000, pHolder->macNodes.Get(0)->mlValue);
	AssertInt(2, gcObjects.GetSchema()->GetMajorVersion());

	//The game's copy of the merged object was retired into the object the level's run merged it into.
	pAny = gcObjects.Get("GameAny");
	pMergeA = gcObjects.Get("MergeA");
	AssertLong(pMergeA.GetIndex(), pAny->mpAny.GetIndex());
	AssertInt(41, pMergeA->miFromB);
	AssertFalse(sStack.cLayered.Contains(oiMergeB));
	//The game keeps the level's merges with its own, for a layer made over it.
	AssertSize(0, sStack.cLayered.LayerOf(MERGES_O_INDEX));
	AssertTrue(sStack.pcLevel->Contains(MERGES_O_INDEX));
	pAny = NULL;
	pMergeA = NULL;
	pReaderTwo = NULL;
	pNodeTwo = NULL;
	pHolder = NULL;
	sStack.Kill();

	cFileUtil.RemoveDir(szLayers);
}


//////////////////////////////////////////////////////////////////////////
//
// The rules of TestEvolverMergeUnlisted: MergeA records that MergeB is
// merged into it, and MergeFirst into MergeB.  Gone is retired into Kept
// before the instances' rules and GoneLast after them, neither recorded as
// a merge.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverMergeChain(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	Ptr<CEvolveMergeBTwo>	pMergeB;
	Ptr<CEvolveMergeBTwo>	pMergeFirst;

	pMergeB = pcOld->GetPointer("mpB");
	pMergeFirst = pcEvolver->GetObjects()->Get("MergeFirst");
	pcEvolver->Merged(pMergeFirst.GetIndex(), pMergeB.GetIndex());
	return TestEvolverMergeA(pcOld, pcObject, pcEvolver);
}
static bool TestEvolverRetireNamed(CEvolver* pcEvolver, const char* szGone)
{
	Ptr<CEvolveAnyHolder>	pGone;
	Ptr<CEvolveAnyHolder>	pKept;

	pGone = pcEvolver->GetObjects()->Get(szGone);
	pKept = pcEvolver->GetObjects()->Get("Kept");
	return pcEvolver->Retire(pGone.BaseObject(), pKept.BaseObject());
}
static bool TestEvolverRetireGone(CEvolver* pcEvolver)
{
	return TestEvolverRetireNamed(pcEvolver, "Gone");
}
static bool TestEvolverRetireGoneLast(CEvolver* pcEvolver)
{
	return TestEvolverRetireNamed(pcEvolver, "GoneLast");
}


//////////////////////////////////////////////////////////////////////////
//
// Holders pointed at objects while those were hollows, which aren't
// loaded as those are merged, retired or dropped: each points at what
// its object was merged into, through a chain of merges too, or at NULL
// if it was dropped.  Pair points at two merged objects, and what the first
// was merged into, Kept, at the second: as Pair is repointed Kept is too.
// Without a rule after (bAfter) the pointers are repointed only once.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverMergeUnlisted(bool bAfter)
{
	CFileUtil					cFileUtil;
	CCodabase*					pcDatabase;
	CSequence*					pcSequence;
	CEvolver					cEvolver;
	Ptr<CEvolveMergeAOne>		pMergeA;
	Ptr<CEvolveMergeBOne>		pMergeFirst;
	Ptr<CEvolveMergeBOne>		pMergeB;
	Ptr<CEvolveAnyHolder>		pAny;
	Ptr<CEvolveAnyHolder>		pLate;
	Ptr<CArrayObject>			pPair;
	Ptr<CEvolveCacheUserOne>	pUser;
	Ptr<CEvolveCacheUserOne>	pLateUser;
	Ptr<CEvolveCacheUserTwo>	pLateUserTwo;
	Ptr<CEvolveMergeATwo>		pMergeATwo;
	size						i;
	char						szDirectory[] = "Output" _FS_ "Evolver" _FS_ "Unlisted";
	const char*					aszHeld[] = {"MergeB", "MergeFirst", "Gone", "GoneLast"};
	const char*					aszHolder[] = {"HolderB", "HolderFirst", "HolderGone", "HolderGoneLast"};
	const char*					aszLate[] = {"LateB", "LateFirst", "LateGone", "LateGoneLast"};
	const char*					aszInto[] = {"MergeA", "MergeA", "Kept", bAfter ? "Kept" : "GoneLast"};

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 1, 1);
	//MergeFirst is made first, so is retired first.
	pMergeFirst = OPNMalloc<CEvolveMergeBOne>("MergeFirst");
	pMergeFirst->miB = 40;
	pMergeB = OPNMalloc<CEvolveMergeBOne>("MergeB");
	pMergeB->miB = 41;
	pMergeA = OPNMalloc<CEvolveMergeAOne>("MergeA");
	pMergeA->miA = 42;
	pMergeA->mpB = pMergeB;
	ORoot()->Add(pMergeA);
	pPair = OPNMalloc<CArrayObject>("Pair");
	ORoot()->Add(pPair);
	pAny = OPNMalloc<CEvolveAnyHolder>("Gone");
	pPair->Add(pAny);
	pPair->Add(pMergeB);
	ORoot()->Add(pAny);
	pAny = OPNMalloc<CEvolveAnyHolder>("GoneLast");
	ORoot()->Add(pAny);
	pAny = OPNMalloc<CEvolveAnyHolder>("Kept");
	pAny->mpAny = pMergeB;
	ORoot()->Add(pAny);
	for (i = 0; i < 4; i++)
	{
		pAny = OPNMalloc<CEvolveAnyHolder>(aszHolder[i]);
		pAny->mpAny = gcObjects.Get(aszHeld[i]);
		ORoot()->Add(pAny);
		pLate = OPNMalloc<CEvolveAnyHolder>(aszLate[i]);
		ORoot()->Add(pLate);
	}
	pUser = OPNMalloc<CEvolveCacheUserOne>("CacheUser");
	pUser->mpCache = OPMalloc<CEvolveCacheOne>();
	pUser->mpCache->mi = 51;
	ORoot()->Add(pUser);
	pLateUser = OPNMalloc<CEvolveCacheUserOne>("LateUser");
	ORoot()->Add(pLateUser);
	pMergeFirst = NULL;
	pMergeB = NULL;
	pMergeA = NULL;
	pPair = NULL;
	pAny = NULL;
	pLate = NULL;
	pUser = NULL;
	pLateUser = NULL;
	ObjectsFlush();
	TestEvolverEnd(pcDatabase, pcSequence);

	//Each late holder is pointed at its object without it being loaded.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 1, 1);
	for (i = 0; i < 4; i++)
	{
		pAny = gcObjects.Get(aszHolder[i]);
		pLate = gcObjects.Get(aszLate[i]);
		pLate->mpAny = pAny->mpAny;
		AssertTrue(pLate->mpAny.IsHollow());
	}
	pUser = gcObjects.Get("CacheUser");
	pLateUser = gcObjects.Get("LateUser");
	pLateUser->mpCache = pUser->mpCache;
	AssertTrue(pLateUser->mpCache.IsHollow());
	pAny = NULL;
	pLate = NULL;
	pUser = NULL;
	pLateUser = NULL;
	ObjectsFlush();
	TestEvolverEnd(pcDatabase, pcSequence);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	cEvolver.AddDropTransient("CEvolveCache");
	cEvolver.AddFieldChange("CEvolveMergeA", TestEvolverMergeChain);
	cEvolver.AddInstanceChange("CEvolveMergeB", TestEvolverRetireMergeB);
	cEvolver.AddDatabaseChangeBefore(TestEvolverRetireGone);
	if (bAfter)
	{
		cEvolver.AddDatabaseChangeAfter(TestEvolverRetireGoneLast);
	}
	AssertTrue(cEvolver.Evolve());
	AssertFalse(cEvolver.IsStopped());
	cEvolver.Kill();
	AssertFalse(pcDatabase->Contains("MergeFirst"));
	AssertFalse(pcDatabase->Contains("MergeB"));
	AssertFalse(pcDatabase->Contains("Gone"));
	AssertBool(!bAfter, pcDatabase->Contains("GoneLast"));
	TestEvolverEnd(pcDatabase, pcSequence);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	pMergeATwo = gcObjects.Get("MergeA");
	AssertInt(41, pMergeATwo->miFromB);
	for (i = 0; i < 4; i++)
	{
		pAny = gcObjects.Get(aszHolder[i]);
		pLate = gcObjects.Get(aszLate[i]);
		AssertTrue(pAny->mpAny.IsNotNull());
		AssertTrue(pLate->mpAny.IsNotNull());
		AssertString(aszInto[i], pAny->mpAny.IsNotNull() ? pAny->mpAny->GetName() : "");
		AssertString(aszInto[i], pLate->mpAny.IsNotNull() ? pLate->mpAny->GetName() : "");
	}
	pPair = gcObjects.Get("Pair");
	AssertSize(2, pPair->NumElements());
	pAny = pPair->Get<CEvolveAnyHolder>(0);
	AssertString("Kept", pAny->GetName());
	AssertLong(pMergeATwo.GetIndex(), pPair->Get<CObject>(1).GetIndex());
	AssertTrue(pAny->mpAny.IsNotNull());
	AssertLong(pMergeATwo.GetIndex(), pAny->mpAny.GetIndex());
	pLateUserTwo = gcObjects.Get("LateUser");
	AssertTrue(pLateUserTwo.IsNotNull());
	AssertTrue(pLateUserTwo->mpCache.IsNull());
	pMergeATwo = NULL;
	pPair = NULL;
	pAny = NULL;
	pLate = NULL;
	pLateUserTwo = NULL;
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A node's rule that reads the next node, another instance of its own
// class, which the walk may not have reached.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverNodeReadsNext(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveNodeTwo*	pcNode;
	CEvolveNodeTwo*	pcNext;

	//The pointer points to the same class in both versions, so was copied across.
	ReturnOnFalse(TestEvolverNode(pcOld, pcObject, pcEvolver));
	pcNode = (CEvolveNodeTwo*)pcObject;
	if (pcNode->mpNext.IsNull())
	{
		return true;
	}
	pcNext = &pcNode->mpNext;
	return pcNext != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A rule reading an instance of its own class that the walk hasn't
// reached stops the run.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverOwnClassUnreached(void)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcDatabase;
	CSequence*	pcSequence;
	CEvolver	cEvolver;
	CChars		szFailures;
	SLogConfig	sLogConfig;
	char		szDirectory[] = "Output" _FS_ "Evolver" _FS_ "Unreached";

	TestEvolverWriteOne(szDirectory, EVOLVER_NODES);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	cEvolver.AddFieldChange("CEvolveNode", TestEvolverNodeReadsNext);
	szFailures.Init();
	AssertTrue(cEvolver.Check(&szFailures));
	AssertString("", szFailures.Text());
	szFailures.Kill();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cEvolver.IsStopped());
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A store of the further classes, written by version 1.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverWriteMore(const char* szDirectory)
{
	CFileUtil					cFileUtil;
	CCodabase*					pcDatabase;
	CSequence*					pcSequence;
	Ptr<CEvolveCopiedOne>		pCopied;
	Ptr<CEvolveSplitOne>		pSplit;
	Ptr<CEvolveSubOne>			pSub;
	Ptr<CEvolveShadowOne>		pShadow;
	Ptr<CEvolveSaverUserOne>	pSaverUser;
	Ptr<CEvolveMoverOne>		pMover;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 1, 1);

	pCopied = OPNMalloc<CEvolveCopiedOne>("Copied");
	pCopied->miA = 1;
	pCopied->miB = 2;
	pSplit = OPNMalloc<CEvolveSplitOne>("Split");
	pSplit->miLeft = 3;
	pSplit->miRight = 4;
	pSplit->mpOther = pCopied;
	pSub = OPNMalloc<CEvolveSubOne>("Sub");
	pSub->miBase = 5;
	pSub->miSub = 6;
	pShadow = OPNMalloc<CEvolveShadowOne>("Shadow");
	pShadow->CEvolveBaseOne::miBase = 7;
	pShadow->miBase = 8;
	pSaverUser = OPNMalloc<CEvolveSaverUserOne>("SaverUser");
	pSaverUser->miSaved = 9;
	pSaverUser->miU = 10;
	pMover = OPNMalloc<CEvolveMoverOne>("Mover");
	pMover->mcSecond.mpAny = pCopied;

	ORoot()->Add(pCopied);
	ORoot()->Add(pSplit);
	ORoot()->Add(pSub);
	ORoot()->Add(pShadow);
	ORoot()->Add(pSaverUser);
	ORoot()->Add(pMover);
	pCopied = NULL;
	pSplit = NULL;
	pSub = NULL;
	pShadow = NULL;
	pSaverUser = NULL;
	pMover = NULL;
	ObjectsFlush();
	TestEvolverEnd(pcDatabase, pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// The further classes' rules.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverSplit(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveSplitTwo*		pcSplit;
	Ptr<CEvolveSplitTwo>	pRight;
	int32					iRight;

	//A field copied across is gone from the map; one declared to point to another class isn't copied.
	pcSplit = (CEvolveSplitTwo*)pcObject;
	if (pcOld->Contains("miLeft") || !pcOld->Contains("mpOther") || pcOld->GetPointer("mpOther").IsNull())
	{
		return false;
	}
	ReturnOnFalse(pcOld->GetInt32("miRight", &iRight));
	pRight = OPMalloc<CEvolveSplitTwo>();
	pRight->miLeft = iRight;
	pcSplit->mpRight = pRight;
	giEvolverSplits++;
	return true;
}
static bool TestEvolverSub(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveSubTwo*	pcSub;

	//In its base's rule's place, so does the base's part too.
	pcSub = (CEvolveSubTwo*)pcObject;
	pcSub->miBaseGained = pcSub->miBase * 2;
	pcSub->miSubGained = pcSub->miSub * 2;
	return true;
}
static bool TestEvolverSaver(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CObjectReader*	pcReader;
	int32			iSaved;

	if (pcOld->BlockVersion() != 1)
	{
		return false;
	}
	pcReader = pcOld->ReadBlock();
	ReturnOnFalse(pcReader->ReadInt32(&iSaved));
	((CEvolveSaverTwo*)pcObject)->mlSaved = iSaved;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// InstanceChange rules of the base and of a class derived from it, each
// noting the object it ran on.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverBaseInstance(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	gszEvolverInstanceRuns.Append("Base:");
	gszEvolverInstanceRuns.Append(pcObject->GetName());
	gszEvolverInstanceRuns.Append(" ");
	return true;
}
static bool TestEvolverSubInstance(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	gszEvolverInstanceRuns.Append("Sub:");
	gszEvolverInstanceRuns.Append(pcObject->GetName());
	gszEvolverInstanceRuns.Append(" ");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes one object under another and hangs them from the instance, and a
// third from an object of the store it points to.  The pointer declared
// to point to another class wasn't copied, and the object the split's
// rule made wasn't evolved again.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverSplitInstance(CBaseObject* pcObject, CEvolver* pcEvolver)
{
	CEvolveSplitTwo*		pcSplit;
	Ptr<CEvolveSplitTwo>	pMade;

	pcSplit = (CEvolveSplitTwo*)pcObject;
	if (pcSplit->mpOther.IsNotNull() || pcSplit->mpRight->mpRight.IsNotNull())
	{
		return false;
	}
	pMade = OPMalloc<CEvolveSplitTwo>();
	pMade->miLeft = 11;
	pMade->mpRight = OPMalloc<CEvolveSplitTwo>();
	pMade->mpRight->miLeft = 12;
	pcSplit->mpOther = pMade;
	pMade = OPMalloc<CEvolveSplitTwo>();
	pMade->miLeft = 13;
	pcSplit->mpRight->mpRight = pMade;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The further rows; with bAll, every class the store holds has one, the
// moved class's as bEmbeddedMoved says.
//
//////////////////////////////////////////////////////////////////////////
static void TestEvolverMoreRows(CEvolver* pcEvolver, bool bAll, bool bEmbeddedMoved)
{
	pcEvolver->AddFieldChange("CEvolveBase", TestEvolverBase);
	pcEvolver->AddFieldChange("CEvolveSaver", TestEvolverSaver);
	if (bAll)
	{
		pcEvolver->AddFieldChange("CEvolveCopied", CEvolver::EvolveEmpty);
		pcEvolver->AddFieldChange("CEvolveSplit", TestEvolverSplit);
		pcEvolver->AddFieldChange("CEvolveSub", TestEvolverSub);
		pcEvolver->AddFieldChange("CEvolveMover", CEvolver::EvolveEmpty, bEmbeddedMoved);
		pcEvolver->AddInstanceChange("CEvolveBase", TestEvolverBaseInstance);
		pcEvolver->AddInstanceChange("CEvolveSub", TestEvolverSubInstance);
		pcEvolver->AddInstanceChange("CEvolveSplit", TestEvolverSplitInstance);
	}
	else
	{
		//The derived class's InstanceChange row before its base's.
		pcEvolver->AddInstanceChange("CEvolveSub", TestEvolverSubInstance);
		pcEvolver->AddInstanceChange("CEvolveBase", TestEvolverBaseInstance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class whose every field is copied, refused with no rule and evolved
// by the empty one; a split, the object its rule makes not evolved
// again; a pointer declared to point to another class not copied; a
// derived class whose own fields changed, refused with only its base's
// rule and evolved by its own; a field of one name in a base and a
// derived class, each copied to its own; a base that declares no fields
// serving the class derived from it; and a class whose embedded objects
// moved, refused unless its row says so.  The objects an InstanceChange
// rule makes are in the store after.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverMore(void)
{
	CFileUtil					cFileUtil;
	CCodabase*					pcDatabase;
	CSequence*					pcSequence;
	CEvolver					cEvolver;
	CChars						szFailures;
	Ptr<CEvolveCopiedTwo>		pCopied;
	Ptr<CEvolveSplitTwo>		pSplit;
	Ptr<CEvolveSubTwo>			pSub;
	Ptr<CEvolveShadowTwo>		pShadow;
	Ptr<CEvolveSaverUserTwo>	pSaverUser;
	Ptr<CEvolveMoverTwo>		pMover;
	char						szDirectory[] = "Output" _FS_ "Evolver" _FS_ "More";

	TestEvolverWriteMore(szDirectory);

	//Only the bases' rules.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverMoreRows(&cEvolver, false, false);
	szFailures.Init();
	AssertFalse(cEvolver.Check(&szFailures));
	AssertTrue(szFailures.Contains("class [CEvolveCopied] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveSplit] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveSub]'s own fields changed and it has no rule of its own"));
	AssertTrue(szFailures.Contains("class [CEvolveMover] changed and has no rule"));
	AssertTrue(szFailures.Contains("class [CEvolveSub]'s InstanceChange row comes before its base [CEvolveBase]'s, which runs first on its instances"));
	AssertFalse(szFailures.Contains("CEvolveShadow"));
	AssertFalse(szFailures.Contains("CEvolveSaverUser"));
	szFailures.Kill();
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//Every class a row, the moved class's not saying so.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverMoreRows(&cEvolver, true, false);
	szFailures.Init();
	AssertFalse(cEvolver.Check(&szFailures));
	AssertString("class [CEvolveMover]'s embedded objects aren't where they were, and its row doesn't say its rules repoint what pointed into them", szFailures.Text());
	szFailures.Kill();
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//The base's InstanceChange rule runs on the instances of the classes derived from it, before a derived class's own.
	giEvolverSplits = 0;
	gszEvolverInstanceRuns.Init();
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverMoreRows(&cEvolver, true, true);
	AssertTrue(cEvolver.Evolve());
	AssertSize(1, cEvolver.NumInstances("CEvolveSplit"));
	AssertInt(1, giEvolverSplits);
	AssertString("Base:Sub Base:Shadow Sub:Sub ", gszEvolverInstanceRuns.Text());
	gszEvolverInstanceRuns.Kill();
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	pCopied = gcObjects.Get("Copied");
	AssertTrue(pCopied.IsNotNull());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
	AssertInt(1, pCopied->miA);
	AssertInt(2, pCopied->miB);

	pSplit = gcObjects.Get("Split");
	AssertInt(3, pSplit->miLeft);
	AssertInt(4, pSplit->mpRight->miLeft);

	//What the InstanceChange rule made was written.
	AssertTrue(pSplit->mpOther.IsNotNull());
	AssertInt(11, pSplit->mpOther->miLeft);
	AssertInt(12, pSplit->mpOther->mpRight->miLeft);
	AssertInt(13, pSplit->mpRight->mpRight->miLeft);

	pSub = gcObjects.Get("Sub");
	AssertInt(5, pSub->miBase);
	AssertInt(10, pSub->miBaseGained);
	AssertInt(6, pSub->miSub);
	AssertInt(12, pSub->miSubGained);

	pShadow = gcObjects.Get("Shadow");
	AssertInt(7, pShadow->CEvolveBaseTwo::miBase);
	AssertInt(14, pShadow->miBaseGained);
	AssertInt(8, pShadow->miBase);

	pSaverUser = gcObjects.Get("SaverUser");
	AssertLong(9, pSaverUser->mlSaved);
	AssertInt(10, pSaverUser->miU);

	pMover = gcObjects.Get("Mover");
	AssertTrue(pMover->mcFirst.mpAny.IsNull());
	AssertLong(pCopied.GetIndex(), pMover->mcSecond.mpAny.GetIndex());

	pCopied = NULL;
	pSplit = NULL;
	pSub = NULL;
	pShadow = NULL;
	pSaverUser = NULL;
	pMover = NULL;
	TestEvolverEnd(pcDatabase, pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


#define TEST_EVOLVER_CRASH			"Output" _FS_ "Evolver" _FS_ "Crash"
#define TEST_EVOLVER_CRASHED		"Output" _FS_ "Evolver" _FS_ "Crashed"


//////////////////////////////////////////////////////////////////////////
//
// The store's files copied as they are on the disk now: what a crash now
// would leave.  Codabase.lock, beside the two directories, is left out: it
// holds nothing, and the HCP65's kernal won't open it to read while the
// store has it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverCrashNow(CEvolver* pcEvolver)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_EVOLVER_CRASHED);
	return cFileUtil.TouchDir(TEST_EVOLVER_CRASHED) &&
		cFileUtil.CopyDir(TEST_EVOLVER_CRASH _FS_ "Primary", TEST_EVOLVER_CRASHED _FS_ "Primary") &&
		cFileUtil.CopyDir(TEST_EVOLVER_CRASH _FS_ "Backup", TEST_EVOLVER_CRASHED _FS_ "Backup");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the program of version iVersion (1 or 2) opens the store in
// szDirectory and reads its Node1 as that version wrote it or its
// evolver made it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestEvolverCrashOpens(const char* szDirectory, int iVersion)
{
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	CPointer		pNode;
	SLogConfig		sLogConfig;
	bool			bOpens;

	//Opening recovers a commit a crash interrupted, which it logs.
	sLogConfig = gcLogger.SetSilent();
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, (uint32)iVersion, iVersion);
	pNode = gcObjects.Get("Node1");
	gcLogger.SetConfig(&sLogConfig);
	bOpens = pNode.IsNotNull() && (gcObjects.GetSchemaCheck() == SC_Passed) && !gcObjects.GetSchema()->IsEvolving();
	if (bOpens && (iVersion == 1))
	{
		bOpens = ((CEvolveNodeOne*)pNode.Object())->miValue == 1;
	}
	else if (bOpens)
	{
		bOpens = ((CEvolveNodeTwo*)pNode.Object())->mlValue == 1000;
	}
	pNode = NULL;
	TestEvolverEnd(pcDatabase, pcSequence);
	return bOpens;
}


//////////////////////////////////////////////////////////////////////////
//
// A store evolved from major version 1 to 2, the process dying during
// the run and during the commit that ends it.  Each batch is a commit,
// the first holding the mark: a crash between them leaves the store
// marked, refused by every program and evolver, and one during the last
// leaves it marked or, with the mark that the primary was complete,
// evolved.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverCrash(bool bRewriteMark)
{
	CFileUtil		cFileUtil;
	CCodabase*		pcDatabase;
	CSequence*		pcSequence;
	CEvolver		cEvolver;
	SLogConfig		sLogConfig;
	char			szBackup[] = TEST_EVOLVER_CRASH _FS_ "Backup";
	char			szCrashedBackup[] = TEST_EVOLVER_CRASHED _FS_ "Backup";

	TestEvolverWriteOne(TEST_EVOLVER_CRASH, EVOLVER_ALL);

	//Every instance evolved and its batch committed when the DatabaseChange rule after copies the store.
	TestEvolverBegin(TEST_EVOLVER_CRASH, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	cEvolver.AddDatabaseChangeAfter(TestEvolverCrashNow);
	AssertTrue(cEvolver.Evolve());
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//A crash then leaves the store marked.
	AssertFalse(TestEvolverCrashOpens(TEST_EVOLVER_CRASHED, 1));
	AssertFalse(TestEvolverCrashOpens(TEST_EVOLVER_CRASHED, 2));
	TestEvolverBegin(TEST_EVOLVER_CRASHED, &pcDatabase, &pcSequence, 2, 2);
	AssertTrue(gcObjects.GetSchema()->IsEvolving());
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cEvolver.Evolve());
	gcLogger.SetConfig(&sLogConfig);
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//A crash during the last commit: the backup is as the store was before it.
	AssertTrue(cFileUtil.RemoveDir(szBackup));
	AssertTrue(cFileUtil.TouchDir(szBackup));
	AssertTrue(cFileUtil.CopyDir(szCrashedBackup, szBackup));
	WriteCodabaseCrashMarks(TEST_EVOLVER_CRASH, bRewriteMark);
	AssertFalse(TestEvolverCrashOpens(TEST_EVOLVER_CRASH, 1));
	AssertBool(bRewriteMark, TestEvolverCrashOpens(TEST_EVOLVER_CRASH, 2));

	cFileUtil.RemoveDir(TEST_EVOLVER_CRASH);
	cFileUtil.RemoveDir(TEST_EVOLVER_CRASHED);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestEvolver(void)
{
	BeginTests();

	TestEvolverChecks();
	TestEvolverEvolve(false);
	TestEvolverEvolve(true);
	TestEvolverWrongOrder();
	TestEvolverBlockLeft();
	TestEvolverFile();
	TestEvolverLayers(false);
	TestEvolverLayers(true);
	TestEvolverMergeUnlisted(false);
	TestEvolverMergeUnlisted(true);
	TestEvolverOwnClassUnreached();
	TestEvolverMore();
	TestEvolverCrash(false);
	TestEvolverCrash(true);

	TestStatistics();
}
