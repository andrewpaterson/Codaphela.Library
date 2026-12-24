#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Sequence.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Root.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/NamedObjectFile.h"
#include "TestLib/Assert.h"
#include "TestLib/CodabaseCrash.h"
#include "DescribedObjectTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectSchemaBegin(void)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	ObjectsInit();
	gcObjects.AddConstructor<CDescribedLeaf>();
	gcObjects.AddConstructor<CDescribedBase>();
	gcObjects.AddConstructor<CDescribedDerived>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectSchemaEnd(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A description of a class of one unmanaged field, for the schema to
// own.
//
//////////////////////////////////////////////////////////////////////////
static CObjectClassDescription* TestObjectSchemaClass(const char* szClassName)
{
	CObjectClassDescription*	pcDescription;

	pcDescription = NewMalloc<CObjectClassDescription>();
	pcDescription->Init(szClassName);
	pcDescription->macUnmanaged.Add()->Init("mi", "", PT_int32, 4, 1, szClassName);
	return pcDescription;
}


//////////////////////////////////////////////////////////////////////////
//
// A new schema: its identity as given, the sizes on disk, no class, a
// program's first class number next and no evolution under way.  Its
// record's index is one the index sequence never gives.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaNew(void)
{
	CObjectSchema	cSchema;
	CChars			szSizes;
	CChars			szExpected;

	cSchema.Init();
	AssertString("", cSchema.GetName());
	AssertInt(0, cSchema.GetMajorVersion());
	AssertInt(0, cSchema.GetMinorVersion());
	cSchema.Kill();

	cSchema.Init("Sculpt", 3, 7);
	AssertString("Sculpt", cSchema.GetName());
	AssertInt(3, cSchema.GetMajorVersion());
	AssertInt(7, cSchema.GetMinorVersion());
	AssertTrue(cSchema.HasSizesOnDisk());
	AssertSize(0, cSchema.NumClasses());
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, cSchema.GetNextClassType());
	AssertFalse(cSchema.IsEvolving());
	AssertInt(SCHEMA_NO_CLASS_TYPE, cSchema.GetClassType("CAnything"));
	AssertNull(cSchema.GetClass("CAnything"));
	AssertNull(cSchema.GetClass((size)0));

	szSizes.Init();
	cSchema.AppendSizes(&szSizes);
	szExpected.Init("int [4], size [8], pointer [8]");
	AssertString(szExpected.Text(), szSizes.Text());
	szSizes.Clear();
	CObjectSchema::AppendSizesOnDisk(&szSizes);
	AssertString(szExpected.Text(), szSizes.Text());
	szExpected.Kill();
	szSizes.Kill();

	cSchema.SetMinorVersion(8);
	AssertInt(8, cSchema.GetMinorVersion());
	cSchema.SetIdentity("Game", 4, 1);
	AssertString("Game", cSchema.GetName());
	AssertInt(4, cSchema.GetMajorVersion());
	AssertInt(1, cSchema.GetMinorVersion());
	cSchema.Kill();

	AssertLong(MAX_O_INDEX, SCHEMA_O_INDEX);  //A sequence's end, which it hands out one short of.
}


//////////////////////////////////////////////////////////////////////////
//
// Classes added by number: a program's class takes the next number, a
// built-in keeps its own, and a name or number held already is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaClasses(void)
{
	CObjectSchema				cSchema;
	CObjectClassDescription*	pcDescription;
	uint32						uiClassType;

	cSchema.Init("Sculpt", 1, 0);

	uiClassType = cSchema.TakeNextClassType();
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, uiClassType);
	AssertTrue(cSchema.AddClass(uiClassType, TestObjectSchemaClass("CFirst")));
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 1, cSchema.GetNextClassType());
	AssertTrue(cSchema.AddClass(BCT_Root, TestObjectSchemaClass("CRoot")));
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 1, cSchema.GetNextClassType());
	AssertTrue(cSchema.AddClass(FIRST_PROGRAM_CLASS_TYPE + 5, TestObjectSchemaClass("CLater")));
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 6, cSchema.GetNextClassType());

	AssertSize(3, cSchema.NumClasses());
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, cSchema.GetClassType("CFirst"));
	AssertInt(BCT_Root, cSchema.GetClassType("CRoot"));
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 5, cSchema.GetClassType("CLater"));
	AssertString("CRoot", cSchema.GetClass(1)->mszName.Text());
	AssertInt(BCT_Root, cSchema.GetClassTypeAt(1));
	AssertInt(SCHEMA_NO_CLASS_TYPE, cSchema.GetClassTypeAt(3));
	AssertString("CLater", cSchema.GetClass("CLater")->mszName.Text());

	pcDescription = TestObjectSchemaClass("CFirst");
	AssertFalse(cSchema.AddClass(cSchema.GetNextClassType(), pcDescription));
	SafeKill(pcDescription);
	pcDescription = TestObjectSchemaClass("COther");
	AssertFalse(cSchema.AddClass(BCT_Root, pcDescription));
	AssertFalse(cSchema.AddClass(SCHEMA_NO_CLASS_TYPE, pcDescription));
	SafeKill(pcDescription);
	AssertSize(3, cSchema.NumClasses());

	cSchema.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The frozen layout written and read back: everything a schema holds,
// classes described from Class() among them.  Data that isn't a schema,
// or is of another layout, doesn't read and leaves no class.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaWriteRead(void)
{
	CObjectSchema				cSchema;
	CObjectSchema				cRead;
	CObjectClassDescription*	pcDescription;
	CObjectClassDescription*	pcReadDescription;
	Ptr<CDescribedDerived>		pDerived;
	CMemoryFile					cMemory;
	CFileBasic					cFile;
	CChars						szDifference;
	int32						iWrong;

	TestObjectSchemaBegin();
	pDerived = OPMalloc<CDescribedDerived>();

	cSchema.Init("Sculpt", 2, 5);
	pcDescription = NewMalloc<CObjectClassDescription>();
	pcDescription->Init(&pDerived);
	AssertTrue(cSchema.AddClass(cSchema.TakeNextClassType(), pcDescription));
	AssertTrue(cSchema.AddClass(BCT_Root, TestObjectSchemaClass("CRoot")));
	cSchema.MarkEvolving(2, 3);

	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cSchema.Write(&cFile));
	cFile.Seek(0);
	cRead.Init();
	AssertTrue(cRead.Read(&cFile));

	AssertString("Sculpt", cRead.GetName());
	AssertInt(2, cRead.GetMajorVersion());
	AssertInt(5, cRead.GetMinorVersion());
	AssertTrue(cRead.HasSizesOnDisk());
	AssertTrue(cRead.IsEvolving());
	AssertInt(2, cRead.GetEvolvingFrom());
	AssertInt(3, cRead.GetEvolvingTo());
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 1, cRead.GetNextClassType());
	AssertSize(2, cRead.NumClasses());
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, cRead.GetClassType("CDescribedDerived"));
	AssertInt(BCT_Root, cRead.GetClassType("CRoot"));
	pcReadDescription = cRead.GetClass("CDescribedDerived");
	AssertNotNull(pcReadDescription);
	szDifference.Init();
	AssertFalse(pcReadDescription->Differs(pcDescription, &szDifference));
	AssertString("", szDifference.Text());
	szDifference.Kill();
	AssertString("CDescribedMiddle", pcReadDescription->maszBases.Get(0)->Text());
	AssertString("CDescribedBase", pcReadDescription->maszBases.Get(1)->Text());
	AssertString("CArray<CDescribedLeaf>", pcReadDescription->macPointers.Get(1)->szClass.Text());

	cRead.ClearEvolving();
	AssertFalse(cRead.IsEvolving());
	AssertInt(0, cRead.GetEvolvingFrom());

	//Not a schema: its magic is wrong.
	cFile.Seek(0);
	iWrong = OBJECT_DATA;
	cFile.WriteInt32(iWrong);
	cFile.Seek(0);
	AssertFalse(cRead.Read(&cFile));
	AssertSize(0, cRead.NumClasses());

	//A layout this build doesn't read.
	cFile.Seek(0);
	cFile.WriteInt32((int32)OBJECT_SCHEMA);
	cFile.WriteInt32((int32)(OBJECT_SCHEMA_FORMAT + 1));
	cFile.Seek(0);
	AssertFalse(cRead.Read(&cFile));
	AssertSize(0, cRead.NumClasses());

	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
	cRead.Kill();
	cSchema.Kill();

	pDerived = NULL;
	TestObjectSchemaEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the uiSize bytes at pvData hold the text sz.
//
//////////////////////////////////////////////////////////////////////////
static bool TestObjectSchemaContains(void* pvData, lsize uiSize, const char* sz)
{
	lsize	i;
	size	uiLength;

	uiLength = (size)strlen(sz);
	for (i = 0; i + uiLength <= uiSize; i++)
	{
		if (memcmp((char*)pvData + i, sz, uiLength) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A database's schema: each class joins it as its first object is
// stored, under the number it was given, and is numbered from it in the
// next session whatever order the classes are registered in; a class new
// to the store takes a number none of them has.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaStore(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CDescribedDerived>	pDerived;
	Ptr<CDescribedMiddle>	pMiddle;
	CObjectSchema*			pcSchema;
	uint32					uiDerivedType;
	uint32					uiLeafType;
	uint32					uiNextType;
	size					uiNumClasses;
	lsize					uiRecordSize;
	char					acRecord[256];
	char					szDirectory[] = "Output" _FS_ "ObjectSchema" _FS_ "Store";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	MemoryInit();
	TypesInit();
	DataIOInit();
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CDescribedLeaf>();
	gcObjects.AddConstructor<CDescribedBase>();
	gcObjects.AddConstructor<CDescribedMiddle>();
	gcObjects.AddConstructor<CDescribedDerived>();

	pcSchema = gcObjects.GetSchema();
	AssertSize(0, pcSchema->NumClasses());
	pDerived = OPNMalloc<CDescribedDerived>("Derived");
	pDerived->mpLeaf = OPMalloc<CDescribedLeaf>(7);
	ORoot()->Add(pDerived);
	uiDerivedType = (uint32)pDerived->GetClass()->GetType();
	uiLeafType = (uint32)pDerived->mpLeaf->GetClass()->GetType();
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, uiDerivedType);
	AssertInt(FIRST_PROGRAM_CLASS_TYPE + 1, uiLeafType);
	AssertSize(0, pcSchema->NumClasses());
	AssertFalse(pcDatabase->Contains(SCHEMA_O_INDEX));

	ObjectsFlush();
	AssertTrue(pcDatabase->Contains(SCHEMA_O_INDEX));
	AssertInt(uiDerivedType, pcSchema->GetClassType("CDescribedDerived"));
	AssertInt(uiLeafType, pcSchema->GetClassType("CDescribedLeaf"));
	AssertInt(BCT_Root, pcSchema->GetClassType("CRoot"));
	AssertInt(SCHEMA_NO_CLASS_TYPE, pcSchema->GetClassType("CDescribedMiddle"));
	AssertString("CDescribedMiddle", pcSchema->GetClass("CDescribedDerived")->maszBases.Get(0)->Text());
	uiNumClasses = pcSchema->NumClasses();
	uiNextType = pcSchema->GetNextClassType();
	AssertLong(2, gcObjects.NumDatabaseNames());  //The root and Derived: the schema's record isn't counted.

	//Derived's record holds its class's number, not its name.
	AssertTrue(pcDatabase->Get("Derived", &uiRecordSize, acRecord, sizeof(acRecord)));
	AssertTrue(uiRecordSize < sizeof(acRecord));
	AssertFalse(TestObjectSchemaContains(acRecord, uiRecordSize, "CDescribedDerived"));
	AssertTrue(TestObjectSchemaContains(acRecord, uiRecordSize, "Derived"));

	pDerived = NULL;
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);

	//The next session: a class new to the store is registered first.
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CDescribedLeaf>();
	gcObjects.AddConstructor<CDescribedBase>();
	gcObjects.AddConstructor<CDescribedMiddle>();
	gcObjects.AddConstructor<CDescribedDerived>();

	pcSchema = gcObjects.GetSchema();
	AssertSize(uiNumClasses, pcSchema->NumClasses());
	AssertInt(uiDerivedType, pcSchema->GetClassType("CDescribedDerived"));
	pMiddle = OPMalloc<CDescribedMiddle>();
	AssertInt(uiNextType, (uint32)pMiddle->GetClass()->GetType());
	pDerived = gcObjects.Get("Derived");
	AssertTrue(pDerived.IsNotNull());
	AssertInt(uiDerivedType, (uint32)pDerived->GetClass()->GetType());
	AssertInt(7, pDerived->mpLeaf->mi);
	AssertInt(uiLeafType, (uint32)pDerived->mpLeaf->GetClass()->GetType());

	pMiddle = NULL;
	pDerived = NULL;
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	ObjectsKill(false);
	DataIOKill();
	TypesKill();
	MemoryKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A session of the store in szDirectory as the program named szName at
// major version uiMajor and minor version uiMinor has it: with the leaf
// as stored (1), as it is with a field gained (2) or saving a later
// version of its block (3), or without it (0).  Each session
// has its own memory, so its constructors are only those it adds.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectSchemaOpen(const char* szDirectory, CCodabase** ppcDatabase, CSequence** ppcSequence, const char* szName, uint32 uiMajor, uint32 uiMinor, int iLeaf)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	*ppcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	*ppcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	(*ppcDatabase)->Open();
	ObjectsInit(*ppcDatabase, *ppcSequence);
	gcObjects.SetSchemaIdentity(szName, uiMajor, uiMinor);
	if (iLeaf == 1)
	{
		gcObjects.AddConstructor<CDescribedLeaf>();
	}
	else if (iLeaf == 2)
	{
		gcObjects.AddConstructor<CDescribedLeafGained>();
	}
	else if (iLeaf == 3)
	{
		gcObjects.AddConstructor<CDescribedLeafLater>();
	}
	gcObjects.AddConstructor<CDescribedBase>();
	gcObjects.AddConstructor<CDescribedMiddle>();
	gcObjects.AddConstructor<CDescribedDerived>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectSchemaClose(CCodabase* pcDatabase, CSequence* pcSequence)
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
// Whether the store, opened as the program named szName at the versions
// given, can be used: its "Derived" loads.
//
//////////////////////////////////////////////////////////////////////////
static bool TestObjectSchemaOpens(const char* szDirectory, const char* szName, uint32 uiMajor, uint32 uiMinor, int iLeaf)
{
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CPointer				pDerived;
	SLogConfig				sLogConfig;
	bool					bOpens;

	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, szName, uiMajor, uiMinor, iLeaf);
	AssertInt(SC_Unchecked, gcObjects.GetSchemaCheck());
	sLogConfig = gcLogger.SetSilent();
	pDerived = gcObjects.Get("Derived");
	gcLogger.SetConfig(&sLogConfig);
	bOpens = pDerived.IsNotNull();
	AssertInt(bOpens ? SC_Passed : SC_Refused, gcObjects.GetSchemaCheck());
	pDerived = NULL;
	TestObjectSchemaClose(pcDatabase, pcSequence);
	return bOpens;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema's record of the store in szDirectory, read into pvRecord
// straight from its Codabase; its size, 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
static lsize TestObjectSchemaGetRecord(const char* szDirectory, char* pvRecord, lsize uiMaxSize)
{
	CCodabase*	pcDatabase;
	lsize		uiSize;

	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	AssertTrue(pcDatabase->Open());
	uiSize = 0;
	if (!pcDatabase->Get(SCHEMA_O_INDEX, &uiSize, pvRecord, uiMaxSize) || (uiSize > uiMaxSize))
	{
		uiSize = 0;
	}
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema's record of the store in szDirectory replaced with
// pvRecord, or removed for a size of 0, straight in its Codabase.
//
//////////////////////////////////////////////////////////////////////////
static void TestObjectSchemaPutRecord(const char* szDirectory, char* pvRecord, lsize uiSize)
{
	CCodabase*	pcDatabase;

	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	AssertTrue(pcDatabase->Open());
	if (uiSize == 0)
	{
		AssertTrue(pcDatabase->Remove(SCHEMA_O_INDEX));
	}
	else
	{
		AssertTrue(pcDatabase->Put(SCHEMA_O_INDEX, SCHEMA_OBJECT_NAME, pvRecord, uiSize));
	}
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
}


//////////////////////////////////////////////////////////////////////////
//
// The first place in pvRecord the uiCount numbers in auiNumbers are, one
// after another; -1 if they aren't.
//
//////////////////////////////////////////////////////////////////////////
static int64 TestObjectSchemaFind(char* pvRecord, lsize uiSize, uint32* auiNumbers, size uiCount)
{
	lsize	i;
	lsize	uiLength;

	uiLength = (lsize)uiCount * sizeof(uint32);
	for (i = 0; i + uiLength <= uiSize; i++)
	{
		if (memcmp(&pvRecord[i], auiNumbers, uiLength) == 0)
		{
			return (int64)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The check before a store's first use: it opens only in a program of
// its schema's name, at its major version, written with the same sizes,
// with every class it holds as stored, and not while an evolution of it
// is unfinished; a store holding objects but no schema is refused.  The
// minor version is the last writer's.  A file read beside it leaves its
// schema as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaCheck(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CDescribedDerived>	pDerived;
	Ptr<CDescribedLeaf>		pLeaf;
	char					szDirectory[] = "Output" _FS_ "ObjectSchema" _FS_ "Check";
	char					szFile[] = "Output" _FS_ "ObjectSchema" _FS_ "Check" _FS_ "Leaf";
	char					acRecord[4096];
	char					acChanged[4096];
	lsize					uiSize;
	uint32					auiSizes[5];
	int64					iSizes;
	size					uiClasses;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Test", 2, 1, 1);
	pDerived = OPNMalloc<CDescribedDerived>("Derived");
	pDerived->mpLeaf = OPMalloc<CDescribedLeaf>(7);
	ORoot()->Add(pDerived);
	ObjectsFlush();
	AssertString("Test", gcObjects.GetSchema()->GetName());
	AssertInt(2, gcObjects.GetSchema()->GetMajorVersion());
	AssertInt(1, gcObjects.GetSchema()->GetMinorVersion());
	pDerived = NULL;
	TestObjectSchemaClose(pcDatabase, pcSequence);

	AssertTrue(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Other", 2, 1, 1));
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 3, 1, 1));
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 0));
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 2));
	AssertTrue(TestObjectSchemaOpens(szDirectory, "Test", 2, 4, 1));  //A minor version of its own: it hasn't written.

	//A program at another minor version writes: the store's is then its.  The schema in memory has it once checked.
	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Test", 2, 5, 1);
	AssertInt(1, gcObjects.GetSchema()->GetMinorVersion());
	pDerived = gcObjects.Get("Derived");
	AssertTrue(pDerived.IsNotNull());
	pDerived->mj = 9;
	pDerived->SetDirty(true);
	ObjectsFlush();
	AssertInt(5, gcObjects.GetSchema()->GetMinorVersion());
	pDerived = NULL;
	TestObjectSchemaClose(pcDatabase, pcSequence);

	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 3));  //A leaf whose Save writes a later block.

	//As a 32 bit build and the W65C816 wrote before every build wrote the same: the record's sizes changed.  Then with
	//no schema at all.
	uiSize = TestObjectSchemaGetRecord(szDirectory, acRecord, sizeof(acRecord));
	AssertTrue(uiSize > 0);
	memcpy(acChanged, acRecord, (size)uiSize);
	auiSizes[0] = 2;
	auiSizes[1] = 5;
	auiSizes[2] = 4;
	auiSizes[3] = 8;
	auiSizes[4] = 8;
	iSizes = TestObjectSchemaFind(acChanged, uiSize, auiSizes, 5);
	AssertTrue(iSizes >= 0);
	auiSizes[3] = 4;
	auiSizes[4] = 4;
	memcpy(&acChanged[iSizes], auiSizes, sizeof(auiSizes));
	TestObjectSchemaPutRecord(szDirectory, acChanged, uiSize);
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));
	auiSizes[2] = 2;
	auiSizes[3] = 2;
	memcpy(&acChanged[iSizes], auiSizes, sizeof(auiSizes));
	TestObjectSchemaPutRecord(szDirectory, acChanged, uiSize);
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));
	TestObjectSchemaPutRecord(szDirectory, NULL, 0);
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));
	TestObjectSchemaPutRecord(szDirectory, acRecord, uiSize);
	AssertTrue(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));

	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Test", 2, 1, 1);
	AssertInt(5, gcObjects.GetSchema()->GetMinorVersion());
	pDerived = gcObjects.Get("Derived");
	AssertInt(9, pDerived->mj);

	//A file written and read in the session: its schema is its own, and the store's stays.
	uiClasses = gcObjects.GetSchema()->NumClasses();
	pLeaf = OPNMalloc<CDescribedLeaf>("FileLeaf", 12);
	AssertTrue(WriteNamedObjectFile(&pLeaf, szFile));
	pLeaf = NULL;
	pLeaf = ReadNamedObjectFile(szFile, "FileLeaf");
	AssertTrue(pLeaf.IsNotNull());
	AssertInt(12, pLeaf->mi);
	pLeaf = NULL;
	AssertString("Test", gcObjects.GetSchema()->GetName());
	AssertSize(uiClasses, gcObjects.GetSchema()->NumClasses());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());

	//An evolution started and not finished: the schema marked, written with a class new to it.
	gcObjects.GetSchema()->MarkEvolving(2, 3);
	pDerived->mpAny = OPMalloc<CDescribedMiddle>();
	pDerived->SetDirty(true);
	ObjectsFlush();
	pDerived = NULL;
	TestObjectSchemaClose(pcDatabase, pcSequence);
	AssertFalse(TestObjectSchemaOpens(szDirectory, "Test", 2, 1, 1));

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The process dies during the commit that gives a class to the schema
// and writes the class's first object.  The store comes back as before
// the commit, or, with bRewriteMark, as after it: either way its schema
// agrees with its records, because the schema is written in the commit.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchemaCrash(bool bRewriteMark)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	Ptr<CDescribedDerived>	pDerived;
	SLogConfig				sLogConfig;
	char					szDirectory[] = "Output" _FS_ "ObjectSchema" _FS_ "Crash";
	char					szBackup[] = "Output" _FS_ "ObjectSchema" _FS_ "Crash" _FS_ "Backup";
	char					szSaved[] = "Output" _FS_ "ObjectSchema" _FS_ "CrashSaved";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.RemoveDir(szSaved);
	cFileUtil.TouchDir(szDirectory);

	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Crash", 1, 0, 1);
	pDerived = OPNMalloc<CDescribedDerived>("Derived");
	pDerived->mj = 3;
	ORoot()->Add(pDerived);
	pDerived = NULL;
	ObjectsFlush();
	TestObjectSchemaClose(pcDatabase, pcSequence);
	AssertTrue(cFileUtil.TouchDir(szSaved));
	AssertTrue(cFileUtil.CopyDir(szBackup, szSaved));

	//The commit the process dies in: CDescribedLeaf joins the schema with its first object.
	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Crash", 1, 0, 1);
	AssertNull(gcObjects.GetSchema()->GetClass("CDescribedLeaf"));
	pDerived = gcObjects.Get("Derived");
	pDerived->mpLeaf = OPMalloc<CDescribedLeaf>(7);
	ORoot()->Add(pDerived->mpLeaf);
	pDerived = NULL;
	AssertTrue(ObjectsFlush());
	AssertNotNull(gcObjects.GetSchema()->GetClass("CDescribedLeaf"));
	TestObjectSchemaClose(pcDatabase, pcSequence);

	AssertTrue(cFileUtil.RemoveDir(szBackup));
	AssertTrue(cFileUtil.TouchDir(szBackup));
	AssertTrue(cFileUtil.CopyDir(szSaved, szBackup));
	WriteCodabaseCrashMarks(szDirectory, bRewriteMark);

	//Opening recovers the commit, which it logs.
	sLogConfig = gcLogger.SetSilent();
	TestObjectSchemaOpen(szDirectory, &pcDatabase, &pcSequence, "Crash", 1, 0, 1);
	gcLogger.SetConfig(&sLogConfig);
	pDerived = gcObjects.Get("Derived");
	AssertTrue(pDerived.IsNotNull());
	AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
	AssertInt(3, pDerived->mj);
	if (bRewriteMark)
	{
		AssertNotNull(gcObjects.GetSchema()->GetClass("CDescribedLeaf"));
		AssertTrue(pDerived->mpLeaf.IsNotNull());
		AssertInt(7, pDerived->mpLeaf->mi);
	}
	else
	{
		AssertNull(gcObjects.GetSchema()->GetClass("CDescribedLeaf"));
		AssertTrue(pDerived->mpLeaf.IsNull());
	}
	pDerived = NULL;
	TestObjectSchemaClose(pcDatabase, pcSequence);

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.RemoveDir(szSaved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectSchema(void)
{
	BeginTests();

	MemoryInit();
	TestObjectSchemaNew();
	TestObjectSchemaClasses();
	MemoryKill();
	TestObjectSchemaWriteRead();
	TestObjectSchemaStore();
	TestObjectSchemaCheck();
	TestObjectSchemaCrash(false);
	TestObjectSchemaCrash(true);

	TestStatistics();
}

