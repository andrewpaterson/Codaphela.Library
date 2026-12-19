#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectFileGeneral.h"
#include "StandardLib/ObjectDescriptions.h"
#include "TestLib/Assert.h"
#include "DescribedObjectTestClasses.h"


#define TEST_DESCRIBED_OBJECT_DIRECTORY		"Output" _FS_ "DescribedObject"


//////////////////////////////////////////////////////////////////////////
//
// Each version of CDescribed is tested in an object system of its own:
// its constructor and classes are made afresh for it.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class P>
void TestDescribedObjectBegin(void)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	ObjectsInit();
	gcObjects.AddConstructor<CDescribedLeaf>();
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
// The first version of the class, written to a file with field
// descriptions (bDescribed) or without.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectWriteOne(const char* szFilename, bool bDescribed)
{
	Ptr<CDescribedOne>	pOne;
	bool				bResult;

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();

	pOne = ONMalloc<CDescribedOne>("Described");
	pOne->mcPart.miA = 11;
	pOne->mcPart.mi32B = 12;
	pOne->mcLostPart.mi = 13;
	pOne->mcLostPart.mp = ONMalloc<CDescribedLeaf>("LostPartLeaf", 14);
	pOne->mcLostPart.mf32 = 15.0f;
	pOne->mcLostPart.msz.Set("lost part");
	pOne->mpKept = ONMalloc<CDescribedLeaf>("KeptLeaf", 16);
	pOne->mpLost = ONMalloc<CDescribedLeaf>("LostLeaf", 17);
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

	bResult = WriteNamedObjectFile(&pOne, szFilename, bDescribed);
	AssertTrue(bResult);

	ORoot()->Remove(pOne);
	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written with the class as it was is read with the class as it
// is: each field still there is read, wherever it now is; a lost field,
// pointer, string or embedded object is passed over; a field gained, or
// changed in type or length, is as the allocation left it (zero); Load
// reads the older version Save wrote, and the block's end passes over
// what it doesn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectChangedClass(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedTwo>	pTwo;
	bool				bDescribed;

	cFileUtil.RemoveDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Changed", true);

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();

	bDescribed = false;
	pTwo = (CDescribedTwo*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "Changed", "Described", &bDescribed);
	AssertTrue(pTwo.IsNotNull());
	AssertTrue(bDescribed);
	ORoot()->Add(pTwo);

	AssertInt(11, pTwo->mcPart.miA);
	AssertInt(12, pTwo->mcPart.mi32B);
	AssertInt(0, pTwo->mcPart.miGained);
	AssertTrue(pTwo->mpKept.IsNotNull());
	AssertInt(16, pTwo->mpKept->mi);
	AssertInt(20, pTwo->miFirst);
	AssertInt(21, pTwo->miSecond);
	AssertInt(0, pTwo->miGained);
	AssertInt(0, pTwo->mi32Gained);
	AssertInt(0, pTwo->mChanged);
	AssertString("kept", pTwo->msz.Text());
	AssertInt(0, pTwo->maiChanged[0]);
	AssertInt(0, pTwo->maiChanged[1]);
	AssertInt(0, pTwo->maiChanged[2]);
	AssertInt(0, pTwo->muiLoadedVersion);
	AssertInt(25, pTwo->miSaved);
	AssertInt(0, pTwo->miSavedLater);
	AssertInt(0, pTwo->miSavedLatest);

	//The objects only the lost fields pointed to aren't read.
	AssertFalse(gcObjects.Contains("LostLeaf"));
	AssertFalse(gcObjects.Contains("LostPartLeaf"));

	ORoot()->Remove(pTwo);
	pTwo = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// The class as it is, written with field descriptions and read back:
// its Save's block is read as the version it saves now.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectSameClass(const char* szName, bool bDescribed)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedTwo>	pTwo;
	bool				bResult;
	bool				bReadDescribed;
	CChars				szFilename;

	szFilename.Init(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_);
	szFilename.Append(szName);
	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();
	pTwo = ONMalloc<CDescribedTwo>("Described");
	pTwo->mi32Gained = 31;
	pTwo->mChanged = 32;
	pTwo->mcPart.mi32B = 33;
	pTwo->mcPart.miA = 34;
	pTwo->mcPart.miGained = 35;
	pTwo->mpKept = ONMalloc<CDescribedLeaf>("KeptLeaf", 36);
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
	bResult = WriteNamedObjectFile(&pTwo, szFilename.Text(), bDescribed);
	AssertTrue(bResult);
	ORoot()->Remove(pTwo);
	pTwo = NULL;
	TestDescribedObjectEnd();

	TestDescribedObjectBegin<CDescribedTwo, CDescribedPartTwo>();
	bReadDescribed = !bDescribed;
	pTwo = (CDescribedTwo*)ReadNamedObjectFile(szFilename.Text(), "Described", &bReadDescribed);
	AssertTrue(pTwo.IsNotNull());
	AssertBool(bDescribed, bReadDescribed);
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
// A file without field descriptions is read as it always was, and says
// it has none; a file written so by the class as it was isn't read by
// the class as it is (its fields don't line up), so is refused or wrong:
// the reason a program asks *pbDescribed.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectPlain(void)
{
	CFileUtil			cFileUtil;
	Ptr<CDescribedOne>	pOne;
	bool				bDescribed;

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "PlainOne", false);

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	bDescribed = true;
	pOne = (CDescribedOne*)ReadNamedObjectFile(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "PlainOne", "Described", &bDescribed);
	AssertTrue(pOne.IsNotNull());
	AssertFalse(bDescribed);
	ORoot()->Add(pOne);
	AssertInt(11, pOne->mcPart.miA);
	AssertInt(12, pOne->mcPart.mi32B);
	AssertInt(13, pOne->mcLostPart.mi);
	AssertInt(14, pOne->mcLostPart.mp->mi);
	AssertString("lost part", pOne->mcLostPart.msz.Text());
	AssertInt(16, pOne->mpKept->mi);
	AssertInt(17, pOne->mpLost->mi);
	AssertInt(18, pOne->mi32Lost);
	AssertFloat(19.0f, pOne->mChanged, 0);
	AssertInt(22, pOne->miLost);
	AssertString("lost", pOne->mszLost.Text());
	AssertInt(24, pOne->maiChanged[1]);
	AssertInt(26, pOne->miSavedLater);
	ORoot()->Remove(pOne);
	pOne = NULL;
	TestDescribedObjectEnd();
}


//////////////////////////////////////////////////////////////////////////
//
// NamedObjectFileKind tells a file with field descriptions from one
// without, before its objects are read, and says None for a file that
// isn't there or isn't a chunk file of objects (an empty one).
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectKind(void)
{
	CFileUtil	cFileUtil;
	size		uiObjects;

	cFileUtil.MakeDir(TEST_DESCRIBED_OBJECT_DIRECTORY);
	TestDescribedObjectWriteOne(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindPlain", false);
	TestDescribedObjectWriteOne(TEST_DESCRIBED_OBJECT_DIRECTORY _FS_ "KindDescribed", true);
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
// The descriptions themselves: a class's fields by kind, its embedded
// classes added with it, and written and read back the same.
//
//////////////////////////////////////////////////////////////////////////
void TestDescribedObjectDescriptions(void)
{
	CObjectDescriptions			cDescriptions;
	CObjectDescriptions			cRead;
	CObjectClassDescription*	pcDescription;
	Ptr<CDescribedOne>			pOne;
	CMemoryFile					cMemory;
	CFileBasic					cFile;
	int32						iIndex;
	size						i;

	TestDescribedObjectBegin<CDescribedOne, CDescribedPartOne>();
	pOne = OMalloc<CDescribedOne>();

	cDescriptions.Init();
	iIndex = cDescriptions.Add(&pOne);
	AssertInt(0, iIndex);  //Its embedded classes after it.
	AssertSize(3, cDescriptions.NumClasses());
	AssertString("CDescribedPart", cDescriptions.Get(1)->mszName.Text());
	AssertString("CDescribedLostPart", cDescriptions.Get(2)->mszName.Text());
	AssertInt(0, cDescriptions.Add(&pOne));
	AssertSize(3, cDescriptions.NumClasses());

	pcDescription = cDescriptions.Get("CDescribed");
	AssertNotNull(pcDescription);
	AssertString("CDescribed", pcDescription->mszName.Text());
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
		AssertString(cDescriptions.Get((int32)i)->mszName.Text(), cRead.Get((int32)i)->mszName.Text());
	}
	pcDescription = cRead.Get("CDescribed");
	AssertNotNull(pcDescription);
	AssertSize(6, pcDescription->macUnmanaged.NumElements());
	for (i = 0; i < 6; i++)
	{
		AssertTrue(pcDescription->macUnmanaged.Get(i)->Equals(cDescriptions.Get("CDescribed")->macUnmanaged.Get(i)));
	}

	cRead.Kill();
	cDescriptions.Kill();
	pOne = NULL;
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

	TestDescribedObjectDescriptions();
	TestDescribedObjectChangedClass();
	TestDescribedObjectSameClass("Same", true);
	TestDescribedObjectSameClass("SamePlain", false);
	TestDescribedObjectPlain();
	TestDescribedObjectKind();

	cFileUtil.RemoveDir(TEST_DESCRIBED_OBJECT_DIRECTORY);

	TestStatistics();
}

