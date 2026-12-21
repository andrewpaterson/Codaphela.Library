#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Sequence.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectSchema.h"
#include "TestLib/Assert.h"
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
// A new schema: its identity as given, this build's sizes, no class, a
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
	AssertTrue(cSchema.HasThisBuildsSizes());
	AssertSize(0, cSchema.NumClasses());
	AssertInt(FIRST_PROGRAM_CLASS_TYPE, cSchema.GetNextClassType());
	AssertFalse(cSchema.IsEvolving());
	AssertInt(SCHEMA_NO_CLASS_TYPE, cSchema.GetClassType("CAnything"));
	AssertNull(cSchema.GetClass("CAnything"));
	AssertNull(cSchema.GetClass((size)0));

	szSizes.Init();
	cSchema.AppendSizes(&szSizes);
	szExpected.Init("int [");
	szExpected.Append((int32)sizeof(int));
	szExpected.Append("], size [");
	szExpected.Append((int32)sizeof(size));
	szExpected.Append("], pointer [");
	szExpected.Append((int32)sizeof(void*));
	szExpected.Append("]");
	AssertString(szExpected.Text(), szSizes.Text());
	szSizes.Clear();
	CObjectSchema::AppendThisBuildsSizes(&szSizes);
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
	AssertTrue(cRead.HasThisBuildsSizes());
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
	AssertString("CDescribedBase", pcReadDescription->maszBases.Get(0)->Text());
	AssertString("CArray<CDescribedLeaf>", pcReadDescription->macPointers.Get(1)->szClass.Text());

	cRead.ClearEvolving();
	AssertFalse(cRead.IsEvolving());
	AssertInt(0, cRead.GetEvolvingFrom());

	//Not a schema: its magic is wrong.
	cFile.Seek(0);
	iWrong = OBJECT_DESCRIPTIONS;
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

	TestStatistics();
}

