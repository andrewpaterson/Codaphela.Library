#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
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
	*ppcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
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
	pcDatabase->Close();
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

	pcNode = (CEvolveNodeTwo*)pcObject;
	ReturnOnFalse(pcOld->GetInt32("miValue", &iValue));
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
// as version 2's program opens it.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverEvolve(void)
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
	char						szDirectory[] = "Output" _FS_ "Evolver" _FS_ "Evolve";

	TestEvolverWriteOne(szDirectory, EVOLVER_ALL);

	giEvolverBefore = 0;
	giEvolverAfter = 0;
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	cEvolver.Init(&gcObjects, TEST_EVOLVER_SCHEMA, 2, 0);
	TestEvolverRows(&cEvolver, false);
	AssertTrue(cEvolver.Evolve());
	AssertFalse(cEvolver.IsStopped());
	AssertSize(2, cEvolver.NumInstances("CEvolveNode"));
	AssertSize(1, cEvolver.NumInstances("CEvolveDerived"));
	AssertSize(0, cEvolver.NumInstances("CEvolveKeeper"));
	AssertSize(1, cEvolver.NumInstances("CEvolveMergeB"));
	AssertInt(1, giEvolverBefore);
	AssertInt(1, giEvolverAfter);
	cEvolver.Kill();
	TestEvolverEnd(pcDatabase, pcSequence);

	//Version 2's program opens it.
	TestEvolverBegin(szDirectory, &pcDatabase, &pcSequence, 2, 2);
	pNode1 = gcObjects.Get("Node1");
	AssertTrue(pNode1.IsNotNull());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
	AssertLong(1000, pNode1->mlValue);
	AssertInt(7, pNode1->miGained);
	AssertString("one", pNode1->mszLabel.Text());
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
	AssertTrue(pcSchema->GetClass("CEvolveNode")->macUnmanaged.NumElements() == 3);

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
	CCodabase*			pcRemoved;
	CSequence*			pcGameSequence;
	CLayeredConnection	cLayered;

	void Init(const char* szLevel, const char* szGame, uint32 uiMajor, int iVersion)
	{
		CChars	sz;

		MemoryInit();
		TypesInit();
		DataIOInit();
		pcLevelSequence = CSequenceFactory::Create(szLevel, DS_No);
		pcLevel = CCodabaseFactory::Create(szLevel, IWT_No, DS_No);
		pcWritable = CCodabaseFactory::Create(szGame, IWT_No, DS_No);
		sz.Init(szGame);
		sz.Append(_FS_ "Removed");
		pcRemoved = CCodabaseFactory::CreateSmall(sz.Text(), IWT_No, DS_No);
		sz.Kill();
		pcGameSequence = CSequenceFactory::Create(szGame, DS_No);
		AssertTrue(pcWritable->Open());
		AssertTrue(pcRemoved->Open());
		cLayered.Init(pcWritable, pcRemoved, pcGameSequence);
		AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
		ObjectsInit(&cLayered, cLayered.GetSequence());
		gcObjects.SetSchemaIdentity(TEST_EVOLVER_SCHEMA, uiMajor, 0);
		TestEvolverAddConstructors(iVersion);
	}

	void Kill(void)
	{
		ObjectsKill(false);
		cLayered.Kill();
		AssertTrue(pcWritable->Close());
		AssertTrue(pcRemoved->Close());
		SafeKill(pcWritable);
		SafeKill(pcRemoved);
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
// top's records, among them the level's nodes copied up when the top
// pointed to them, which the level's own were evolved under.
//
//////////////////////////////////////////////////////////////////////////
void TestEvolverLayers(void)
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
	pAny = NULL;
	pNode1 = NULL;
	pNode2 = NULL;
	pNode3 = NULL;
	pReader = NULL;
	AssertTrue(ObjectsFlush());
	AssertSize(0, sStack.cLayered.LayerOf(SCHEMA_O_INDEX));
	AssertSize(0, sStack.cLayered.LayerOf(oiNode1));
	AssertSize(0, sStack.cLayered.LayerOf(oiMergeB));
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
	AssertSize(3, cEvolver.NumInstances("CEvolveNode"));
	AssertSize(1, cEvolver.NumInstances("CEvolveReader"));
	AssertSize(0, cEvolver.NumInstances("CEvolveHolder"));
	AssertSize(1, cEvolver.NumInstances("CEvolveMergeB"));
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
//
//////////////////////////////////////////////////////////////////////////
void TestEvolver(void)
{
	BeginTests();

	TestEvolverChecks();
	TestEvolverEvolve();
	TestEvolverWrongOrder();
	TestEvolverBlockLeft();
	TestEvolverFile();
	TestEvolverLayers();

	TestStatistics();
}
