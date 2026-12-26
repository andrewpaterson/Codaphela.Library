#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectDescriptions.h"
#include "StandardLib/ObjectFileGeneral.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/ChunkFileObjectWriter.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "TestLib/Assert.h"
#include "DescribedObjectTestClasses.h"


#define TEST_DESCRIBED_OBJECT_DIRECTORY		"Output" _FS_ "DescribedObject"


//////////////////////////////////////////////////////////////////////////
//
// Each version of CDescribed is tested in an object system of its own:
// its constructor and classes are made afresh for it.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class P, class L = CDescribedLeaf>
void TestDescribedObjectBegin(void)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	ObjectsInit();
	gcObjects.AddConstructor<L>();
	gcObjects.AddConstructor<CDescribedLostPart>();
	gcObjects.AddConstructor<P>();
	gcObjects.AddConstructor<M>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectEnd(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TypesKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file of objects as one was written before files held their
// schema.
//
//////////////////////////////////////////////////////////////////////////
class CChunkFileObjectWriterWithoutSchema : public CChunkFileObjectWriter
{
CONSTRUCTABLE(CChunkFileObjectWriterWithoutSchema)
public:
	bool	HoldsSchema(void) override
	{
		return false;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestDescribedObjectWriteWithoutSchema(CBaseObject* pcObject, const char* szName)
{
	CExternalObjectSerialiser				cSerialiser;
	CChunkFileObjectWriterWithoutSchema		cWriter;
	bool									bResult;

	cWriter.Init(TEST_DESCRIBED_OBJECT_DIRECTORY, "", szName);
	cSerialiser.Init(&cWriter);
	bResult = cSerialiser.Write(pcObject);
	cSerialiser.Kill();
	cWriter.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The first version of the class, written to a file in the test's
// directory holding its schema (bSchema), or as one was written before
// files held their schema.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectWriteOne(const char* szName, bool bSchema = true)
{
	CChars				szFilename;

	Ptr<CDescribedOne>	pOne;
	bool				bResult;

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();

	pOne = OPNMalloc<CDescribedOne>("Described");
	pOne->mcPart.miA = 11;
	pOne->mcPart.mi32B = 12;
	pOne->mcLostPart.mi = 13;
	pOne->mcLostPart.mp = OPNMalloc<CDescribedLeaf>("LostPartLeaf", 14);
	pOne->mcLostPart.mf32 = 15.0f;
	pOne->mcLostPart.msz.Set("lost part");
	pOne->mpKept = OPNMalloc<CDescribedLeaf>("KeptLeaf", 16);
	pOne->mpLost = OPNMalloc<CDescribedLeaf>("LostLeaf", 17);
	pOne->mi32Lost = 18;
	pOne->mChanged = 19.0f;
	pOne->miFirst = 20;
	pOne->miSecond = 21;
	pOne->miLost = 22;
	pOne->msz.Set("kept");
	pOne->mszLost.Set("lost");
	pOne->maiChanged[0] = 23;
	pOne->maiChanged[1] = 24;
	pOne->miSaved = 25;
	pOne->miSavedLater = 26;
	ORoot()->Add(pOne);

	if (bSchema)
	{
		szFilename.Init(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_);
		szFilename.Append(szName);
		bResult = WriteNamedObjectFile(&pOne, szFilename.Text());
		szFilename.Kill();
	}
	else
	{
		bResult = TestDescribedObjectWriteWithoutSchema(&pOne, szName);
	}
	AssertTrue(bResult);

	ORoot()->Remove(pOne);
	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written with the class as it was doesn't read with the class as
// it is: the read fails, says the file was refused, and none of its
// objects is read.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectChangedClass(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedTwo>	pTwo;
	bool				bRefused;
	SLogConfig			sLogConfig;

	cFileUtil.RemoveDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne("Changed");

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();

	bRefused = false;
	sLogConfig = gcLogger.SetSilent();
	pTwo = (CDescribedTwo*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Changed", "Described", &bRefused);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pTwo.IsNull());
	AssertTrue(bRefused);
	AssertFalse(gcObjects.Contains("KeptLeaf"));
	AssertFalse(gcObjects.Contains("LostLeaf"));
	AssertFalse(gcObjects.Contains("LostPartLeaf"));

	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// The class written is as it was, but a class an object it points to is
// of isn't: a field gained, or its Save's block a later version.  The
// whole read fails, a class mismatched.
//
//////////////////////////////////////////////////////////////////////////
template<class L>
void TestDescribedObjectChangedLeaf(const char* szName)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedOne>	pOne;
	CChars				szFilename;
	bool				bRefused;
	SLogConfig			sLogConfig;

	szFilename.Init(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_);
	szFilename.Append(szName);
	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne(szName);

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne, L>();
	bRefused = false;
	sLogConfig = gcLogger.SetSilent();
	pOne = (CDescribedOne*)ReadNamedObjectFile(szFilename.Text(), "Described", &bRefused);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pOne.IsNull());
	AssertTrue(bRefused);
	AssertFalse(gcObjects.Contains("Described"));
	AssertFalse(gcObjects.Contains("KeptLeaf"));
	TestDescribedObjectEnd();

	//The same file reads with the leaf as it was.
	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	bRefused = true;
	pOne = (CDescribedOne*)ReadNamedObjectFile(szFilename.Text(), "Described", &bRefused);
	AssertTrue(pOne.IsNotNull());
	AssertFalse(bRefused);
	AssertInt(16, pOne->mpKept->mi);
	pOne = NULL;
	TestDescribedObjectEnd();

	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class deprecated since its objects were written: they load, as its
// description is the same, and writing them again fails.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectDeprecated(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedOne>	pOne;
	bool				bRefused;
	bool				bResult;
	SLogConfig			sLogConfig;

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne("Deprecated");

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne, CDescribedLeafDeprecated>();
	bRefused = true;
	pOne = (CDescribedOne*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Deprecated", "Described", &bRefused);
	AssertTrue(pOne.IsNotNull());
	AssertFalse(bRefused);
	AssertInt(16, pOne->mpKept->mi);
	AssertTrue(pOne->mpKept->GetClass()->IsDeprecated());
	AssertFalse(pOne->GetClass()->IsDeprecated());
	ORoot()->Add(pOne);

	sLogConfig = gcLogger.SetSilent();
	bResult = WriteNamedObjectFile(&pOne, TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "DeprecatedAgain");
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bResult);

	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// A file that can't be made, another being where its folder would, isn't
// written, and nothing begun for it is left (an ASan build finds what is).
// Once it can be made it is written.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectUnwritable(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedOne>	pOne;
	SLogConfig			sLogConfig;
	bool				bResult;

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	AssertTrue(cFileUtil.WritePrivate(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "InTheWay", "A file", 6));

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	pOne = OPNMalloc<CDescribedOne>("Described");
	ORoot()->Add(pOne);

	sLogConfig = gcLogger.SetSilent();
	bResult = WriteNamedObjectFile(&pOne, TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "InTheWay" _FS_ "Unwritable");
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bResult);

	AssertTrue(cFileUtil.Delete(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "InTheWay"));
	AssertTrue(WriteNamedObjectFile(&pOne, TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "InTheWay" _FS_ "Unwritable"));

	ORoot()->Remove(pOne);
	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// How a class as it is now differs from its description: a field gained,
// lost, moved or renamed, or changed in kind, in any of the four kinds
// of field; nothing, for the same fields in the same order.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectDifferences(void)
{
	CObjectClassDescription	cWritten;
	CObjectClassDescription	cNow;
	CChars					szDifference;

	cWritten.Init("CChanging");
	cWritten.macEmbedded.Add()->Init("mcPart", "CPart", PT_Undefined, 0, 0);
	cWritten.macPointers.Add()->Init("mp", "", PT_Undefined, 0, 0);
	cWritten.macPrimitives.Add()->Init("mi32", "Int32", PT_Undefined, 0, 0);
	cWritten.macUnmanaged.Add()->Init("miA", "", PT_int32, 4, 1);
	cWritten.macUnmanaged.Add()->Init("miB", "", PT_int32, 4, 1);
	AssertInt(OCM_Unchecked, cWritten.meMatch);

	szDifference.Init();
	cNow.Init("CChanging");
	cNow.macEmbedded.Add()->Init("mcPart", "CPart", PT_Undefined, 0, 0);
	cNow.macPointers.Add()->Init("mp", "", PT_Undefined, 0, 0);
	cNow.macPrimitives.Add()->Init("mi32", "Int32", PT_Undefined, 0, 0);
	cNow.macUnmanaged.Add()->Init("miA", "", PT_int32, 4, 1);
	cNow.macUnmanaged.Add()->Init("miB", "", PT_int32, 4, 1);
	AssertFalse(cWritten.Differs(&cNow, &szDifference));
	AssertString("", szDifference.Text());

	//Gained.
	cNow.macUnmanaged.Add()->Init("miC", "", PT_int32, 4, 1);
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [miC] has been gained", szDifference.Text());
	cNow.macUnmanaged.Get(2)->Kill();
	cNow.macUnmanaged.RemoveAt(2);

	//Lost.
	szDifference.Clear();
	cNow.macPointers.Get(0)->Kill();
	cNow.macPointers.RemoveAt(0);
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [mp] has been lost", szDifference.Text());
	cNow.macPointers.Add()->Init("mp", "", PT_Undefined, 0, 0);

	//Moved: the same fields in another order.
	szDifference.Clear();
	cNow.macUnmanaged.Get(0)->szName.Set("miB");
	cNow.macUnmanaged.Get(1)->szName.Set("miA");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [miA] has [miB] in its place", szDifference.Text());
	cNow.macUnmanaged.Get(0)->szName.Set("miA");
	cNow.macUnmanaged.Get(1)->szName.Set("miB");

	//Changed in kind: an unmanaged field's length, a primitive's class, an embedded object's class.
	szDifference.Clear();
	cNow.macUnmanaged.Get(1)->uiLength = 2;
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [miB] has changed in kind", szDifference.Text());
	cNow.macUnmanaged.Get(1)->uiLength = 1;
	szDifference.Clear();
	cNow.macPrimitives.Get(0)->szClass.Set("Float32");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [mi32] has changed in kind", szDifference.Text());
	cNow.macPrimitives.Get(0)->szClass.Set("Int32");
	szDifference.Clear();
	cNow.macEmbedded.Get(0)->szClass.Set("COtherPart");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [mcPart] has changed in kind", szDifference.Text());
	cNow.macEmbedded.Get(0)->szClass.Set("CPart");

	//Its Save's version.
	szDifference.Clear();
	cNow.muiSaveVersion = 1;
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("its Save wrote version [0] and writes version [1] now", szDifference.Text());
	cNow.muiSaveVersion = 0;

	//A pointer field declared to point at another class, a field moved to a base, and the bases themselves.
	szDifference.Clear();
	cNow.macPointers.Get(0)->szClass.Set("CArray<CLeaf>");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [mp] has changed in kind", szDifference.Text());
	cNow.macPointers.Get(0)->szClass.Set("");
	szDifference.Clear();
	cNow.macUnmanaged.Get(0)->szDeclaringClass.Set("CBase");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("the field [miA] has changed in kind", szDifference.Text());
	cNow.macUnmanaged.Get(0)->szDeclaringClass.Set("");
	szDifference.Clear();
	cNow.maszBases.Add("CBase");
	cNow.maszBases.Add("CBaseOfBase");
	AssertTrue(cWritten.Differs(&cNow, &szDifference));
	AssertString("its bases were [] and are [CBase, CBaseOfBase] now", szDifference.Text());
	cNow.maszBases.Kill();
	cNow.maszBases.Init();

	szDifference.Clear();
	AssertFalse(cWritten.Differs(&cNow, &szDifference));

	szDifference.Kill();
	cNow.Kill();
	cWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class as it is, written to a file holding its schema and read back:
// its Save's block is read as the version it saves now.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectSameClass(const char* szName)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedTwo>	pTwo;
	bool				bResult;
	bool				bRefused;
	CChars				szFilename;

	szFilename.Init(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_);
	szFilename.Append(szName);
	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();
	pTwo = OPNMalloc<CDescribedTwo>("Described");
	pTwo->mi32Gained = 31;
	pTwo->mChanged = 32;
	pTwo->mcPart.mi32B = 33;
	pTwo->mcPart.miA = 34;
	pTwo->mcPart.miGained = 35;
	pTwo->mpKept = OPNMalloc<CDescribedLeaf>("KeptLeaf", 36);
	pTwo->miSecond = 37;
	pTwo->miGained = 38;
	pTwo->miFirst = 39;
	pTwo->msz.Set("as it is");
	pTwo->maiChanged[0] = 40;
	pTwo->maiChanged[1] = 41;
	pTwo->maiChanged[2] = 42;
	pTwo->miSaved = 43;
	pTwo->miSavedLater = 44;
	pTwo->miSavedLatest = 45;
	ORoot()->Add(pTwo);
	bResult = WriteNamedObjectFile(&pTwo, szFilename.Text());
	AssertTrue(bResult);
	ORoot()->Remove(pTwo);
	pTwo = NULL;
	TestDescribedObjectEnd();

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();
	bRefused = true;
	pTwo = (CDescribedTwo*)ReadNamedObjectFile(szFilename.Text(), "Described", &bRefused);
	AssertTrue(pTwo.IsNotNull());
	AssertFalse(bRefused);
	ORoot()->Add(pTwo);
	AssertInt(31, pTwo->mi32Gained);
	AssertInt(32, pTwo->mChanged);
	AssertInt(33, pTwo->mcPart.mi32B);
	AssertInt(34, pTwo->mcPart.miA);
	AssertInt(35, pTwo->mcPart.miGained);
	AssertTrue(pTwo->mpKept.IsNotNull());
	AssertInt(36, pTwo->mpKept->mi);
	AssertInt(37, pTwo->miSecond);
	AssertInt(38, pTwo->miGained);
	AssertInt(39, pTwo->miFirst);
	AssertString("as it is", pTwo->msz.Text());
	AssertInt(40, pTwo->maiChanged[0]);
	AssertInt(41, pTwo->maiChanged[1]);
	AssertInt(42, pTwo->maiChanged[2]);
	AssertInt(1, pTwo->muiLoadedVersion);
	AssertInt(43, pTwo->miSaved);
	AssertInt(44, pTwo->miSavedLater);
	AssertInt(45, pTwo->miSavedLatest);
	ORoot()->Remove(pTwo);
	pTwo = NULL;
	TestDescribedObjectEnd();

	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written before files held their schema is refused, as one of
// another schema, major version or build is, with nothing in it read; a
// file of another minor version reads.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectRefusedFiles(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedOne>	pOne;
	bool				bRefused;
	SLogConfig			sLogConfig;
	size				i;
	const char*			aszNames[] = { "Old", "Other", "Test", "Test" };
	uint32				auiMajors[] = { 1, 1, 2, 1 };
	bool				abRefused[] = { true, true, true, false };

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne("Plain", false);

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	bRefused = false;
	sLogConfig = gcLogger.SetSilent();
	pOne = (CDescribedOne*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Plain", "Described", &bRefused);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(pOne.IsNull());
	AssertTrue(bRefused);
	AssertFalse(gcObjects.Contains("KeptLeaf"));
	TestDescribedObjectEnd();

	//Written by the program "Test" at version 1.0.
	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	gcObjects.SetSchemaIdentity("Test", 1, 0);
	pOne = OPNMalloc<CDescribedOne>("Described");
	pOne->mpKept = OPNMalloc<CDescribedLeaf>("KeptLeaf", 16);
	ORoot()->Add(pOne);
	AssertTrue(WriteNamedObjectFile(&pOne, TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Versioned"));
	ORoot()->Remove(pOne);
	pOne = NULL;
	TestDescribedObjectEnd();

	//Read by a program of no name, "Other" 1.0, "Test" 2.0, and "Test" 1.3.
	for (i = 0; i < 4; i++)
	{
		TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
		if (i > 0)
		{
			gcObjects.SetSchemaIdentity(aszNames[i], auiMajors[i], 3);
		}
		bRefused = !abRefused[i];
		sLogConfig = gcLogger.SetSilent();
		pOne = (CDescribedOne*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Versioned", "Described", &bRefused);
		gcLogger.SetConfig(&sLogConfig);
		AssertBool(abRefused[i], bRefused);
		AssertBool(abRefused[i], pOne.IsNull());
		AssertBool(!abRefused[i], gcObjects.Contains("KeptLeaf"));
		pOne = NULL;
		TestDescribedObjectEnd();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NamedObjectFileKind tells a file holding its schema from one written
// before files held theirs, before its objects are read, and says None for a file that
// isn't there or isn't a chunk file of objects (an empty one).
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectKind(void)
{
	CFileUtil	cFileUtil;
	size		uiObjects;

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne("KindPlain", false);
	TestDescribedObjectWriteOne("KindDescribed");
	AssertTrue(cFileUtil.Touch(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindEmpty." OBJECT_FILE_EXTENSION));

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	uiObjects = gcObjects.NumMemoryIndexes();
	AssertInt(NOF_Plain, NamedObjectFileKind(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindPlain"));
	AssertInt(NOF_Described, NamedObjectFileKind(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindDescribed"));
	AssertInt(NOF_Described, NamedObjectFileKind(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindDescribed." OBJECT_FILE_EXTENSION));
	AssertInt(NOF_None, NamedObjectFileKind(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindNothing"));
	AssertInt(NOF_None, NamedObjectFileKind(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindEmpty"));
	AssertSize(uiObjects, gcObjects.NumMemoryIndexes());  //None of the files' objects was read.
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's schema: a class's fields by kind and its Save's version, its
// embedded classes added with it, and written and read back the same.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectFileSchema(void)
{
	CObjectSchema				cDescriptions;
	CObjectSchema				cRead;
	CObjectClassDescription*	pcDescription;
	Ptr<CDescribedOne>			pOne;
	CMemoryFile					cMemory;
	CFileBasic					cFile;
	bool						bAdded;
	size						i;

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	pOne = OPMalloc<CDescribedOne>();

	cDescriptions.Init();
	bAdded = false;
	AssertTrue(cDescriptions.AddObjectClasses(&pOne, &bAdded));
	AssertTrue(bAdded);
	AssertSize(3, cDescriptions.NumClasses());  //Its embedded classes after it.
	AssertString("CDescribed", cDescriptions.GetClass((size)0)->mszName.Text());
	AssertString("CDescribedPart", cDescriptions.GetClass(1)->mszName.Text());
	AssertString("CDescribedLostPart", cDescriptions.GetClass(2)->mszName.Text());
	AssertInt(pOne->GetClass()->GetType(), cDescriptions.GetClassType("CDescribed"));
	bAdded = false;
	AssertTrue(cDescriptions.AddObjectClasses(&pOne, &bAdded));
	AssertFalse(bAdded);
	AssertSize(3, cDescriptions.NumClasses());

	pcDescription = cDescriptions.GetClass("CDescribed");
	AssertNotNull(pcDescription);
	AssertString("CDescribed", pcDescription->mszName.Text());
	AssertInt(0, pcDescription->muiSaveVersion);
	AssertInt(OCM_Unchecked, pcDescription->meMatch);
	AssertSize(2, pcDescription->macEmbedded.NumElements());
	AssertString("mcPart", pcDescription->macEmbedded.Get(0)->szName.Text());
	AssertString("CDescribedPart", pcDescription->macEmbedded.Get(0)->szClass.Text());
	AssertString("mcLostPart", pcDescription->macEmbedded.Get(1)->szName.Text());
	AssertSize(2, pcDescription->macPointers.NumElements());
	AssertString("mpKept", pcDescription->macPointers.Get(0)->szName.Text());
	AssertSize(2, pcDescription->macPrimitives.NumElements());
	AssertString("mChanged", pcDescription->macPrimitives.Get(1)->szName.Text());
	AssertString("Float", pcDescription->macPrimitives.Get(1)->szClass.Text());
	AssertSize(6, pcDescription->macUnmanaged.NumElements());
	AssertString("maiChanged", pcDescription->macUnmanaged.Get(5)->szName.Text());
	AssertInt(PT_int32, pcDescription->macUnmanaged.Get(5)->eType);
	AssertInt(4, pcDescription->macUnmanaged.Get(5)->uiElementSize);
	AssertInt(2, pcDescription->macUnmanaged.Get(5)->uiLength);
	AssertInt(PT_String, pcDescription->macUnmanaged.Get(3)->eType);

	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cDescriptions.Write(&cFile));
	cFile.Seek(0);
	cRead.Init();
	AssertTrue(cRead.Read(&cFile));
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();

	AssertSize(3, cRead.NumClasses());
	for (i = 0; i < 3; i++)
	{
		AssertString(cDescriptions.GetClass(i)->mszName.Text(), cRead.GetClass(i)->mszName.Text());
	}
	pcDescription = cRead.GetClass("CDescribed");
	AssertNotNull(pcDescription);
	AssertInt(0, pcDescription->muiSaveVersion);
	AssertSize(6, pcDescription->macUnmanaged.NumElements());
	for (i = 0; i < 6; i++)
	{
		AssertTrue(pcDescription->macUnmanaged.Get(i)->Equals(cDescriptions.GetClass("CDescribed")->macUnmanaged.Get(i)));
	}

	cRead.Kill();
	cDescriptions.Kill();
	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// Each field's description says which class's Class() declares it, a
// class's says the bases that declare its fields, nearest first, and a
// pointer field's the class it's declared to point to in full.  A base
// that declares no field is among them by its M_Class().
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectDeclaringClasses(void)
{
	Ptr<CDescribedDerived>		pDerived;
	CObjectClassDescription		cDescription;
	SObjectFieldDescription*	psField;
	CClass*						pcClass;

	TestDescribedObjectBegin<CDescribedDerived, CDescribedBase>();
	pDerived = OPMalloc<CDescribedDerived>();

	pcClass = pDerived->GetClass();
	AssertSize(2, pcClass->NumBases());
	AssertString("CDescribedMiddle", pcClass->GetBase(0));
	AssertString("CDescribedBase", pcClass->GetBase(1));
	AssertNull(pcClass->GetBase(2));

	cDescription.Init(&pDerived);
	AssertString("CDescribedDerived", cDescription.mszName.Text());
	AssertSize(2, cDescription.maszBases.NumElements());
	AssertString("CDescribedMiddle", cDescription.maszBases.Get(0)->Text());
	AssertString("CDescribedBase", cDescription.maszBases.Get(1)->Text());

	AssertSize(3, cDescription.macPointers.NumElements());
	psField = cDescription.macPointers.Get(0);
	AssertString("mpLeaf", psField->szName.Text());
	AssertString("CDescribedLeaf", psField->szClass.Text());
	AssertString("CDescribedBase", psField->szDeclaringClass.Text());
	psField = cDescription.macPointers.Get(1);
	AssertString("mpLeaves", psField->szName.Text());
	AssertString("CArray<CDescribedLeaf>", psField->szClass.Text());
	psField = cDescription.macPointers.Get(2);
	AssertString("mpAny", psField->szName.Text());
	AssertString("", psField->szClass.Text());

	AssertSize(2, cDescription.macUnmanaged.NumElements());
	psField = cDescription.macUnmanaged.Get(0);
	AssertString("mi", psField->szName.Text());
	AssertString("CDescribedBase", psField->szDeclaringClass.Text());
	psField = cDescription.macUnmanaged.Get(1);
	AssertString("mj", psField->szName.Text());
	AssertString("CDescribedDerived", psField->szDeclaringClass.Text());
	cDescription.Kill();

	pDerived = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObject(void)
{
	CFileUtil	cFileUtil;

	BeginTests();

	TestDescribedObjectFileSchema();
	TestDescribedObjectDifferences();
	TestDescribedObjectDeclaringClasses();
	TestDescribedObjectChangedClass();
	TestDescribedObjectChangedLeaf<CDescribedLeafGained>("LeafGained");
	TestDescribedObjectChangedLeaf<CDescribedLeafLater>("LeafLater");
	TestDescribedObjectDeprecated();
	TestDescribedObjectUnwritable();
	TestDescribedObjectSameClass("Same");
	TestDescribedObjectRefusedFiles();
	TestDescribedObjectKind();

	cFileUtil.RemoveDir(TEST_DESCRIBED_OBJECT_DIRECTORY);

	TestStatistics();
}

