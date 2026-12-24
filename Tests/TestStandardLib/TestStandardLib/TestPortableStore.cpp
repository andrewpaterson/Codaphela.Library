#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectSchema.h"
#include "TestLib/Assert.h"
#include "PortableStoreTestClasses.h"


//A store and a file of objects written by a 64 bit build and kept, which every build is to open
//(PortableStoresPlan.txt step 2).  Until the plan's step 6 a build of other sizes refuses both.
#define TEST_PORTABLE_OUTPUT		"Output" _FS_ "PortableStore"
#define TEST_PORTABLE_WRITTEN_FILE	"Output" _FS_ "PortableStore" _FS_ "Portable"
#define TEST_PORTABLE_WRITTEN_STORE	"Output" _FS_ "PortableStore" _FS_ "Written"
#define TEST_PORTABLE_OPENED_STORE	"Output" _FS_ "PortableStore" _FS_ "Opened"
#define TEST_PORTABLE_KEPT_FILE		"Input" _FS_ "PortableStore" _FS_ "Portable"
#define TEST_PORTABLE_KEPT_STORE	"Input" _FS_ "PortableStore" _FS_ "Store"
#define TEST_PORTABLE_SCHEMA		"Portable"
#define TEST_PORTABLE_RECORD_SIZE	8192


//////////////////////////////////////////////////////////////////////////
//
// Whether this build has the sizes of the build that wrote the kept
// store and file: an int of 4 bytes, a size and a pointer of 8.
//
//////////////////////////////////////////////////////////////////////////
static bool TestPortableStoreIsWritingBuild(void)
{
	return (sizeof(int) == 4) && (sizeof(size) == 8) && (sizeof(void*) == 8);
}


//////////////////////////////////////////////////////////////////////////
//
// An object system over the store in szDirectory, or over none for NULL.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreBegin(const char* szDirectory, CCodabase** ppcDatabase, CSequence** ppcSequence)
{
	MemoryInit();
	TypesInit();
	DataIOInit();
	if (szDirectory != NULL)
	{
		*ppcSequence = CSequenceFactory::Create(szDirectory, DS_No);
		*ppcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
		(*ppcDatabase)->Open();
		ObjectsInit(*ppcDatabase, *ppcSequence);
	}
	else
	{
		ObjectsInit();
	}
	gcObjects.SetSchemaIdentity(TEST_PORTABLE_SCHEMA, 1, 0);
	gcObjects.AddConstructor<CPortableLeaf>();
	gcObjects.AddConstructor<CPortablePart>();
	gcObjects.AddConstructor<CPortableThing>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreEnd(CCodabase* pcDatabase, CSequence* pcSequence)
{
	if (pcDatabase != NULL)
	{
		pcDatabase->Close();
		SafeKill(pcDatabase);
		SafeKill(pcSequence);
		ObjectsKill(false);
	}
	else
	{
		ObjectsFlush();
		ObjectsKill();
	}
	DataIOKill();
	TypesKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of pThing set from iBase, each kind of field to a value of
// its own that the W65C816 holds too.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreFill(Ptr<CPortableThing> pThing, int iBase)
{
	SPortableFace*	psFace;
	int				i;

	pThing->mcPart.miCount = iBase + 1;
	pThing->mcPart.muiLength = (size)(iBase + 2);
	pThing->miInt = iBase + 3;
	pThing->miNegative = -(iBase + 4);
	pThing->maiInts[0] = iBase + 5;
	pThing->maiInts[1] = -32767 - 1;
	pThing->maiInts[2] = 32767;
	pThing->muiSize = (size)(iBase + 6);
	pThing->muiNone = MAX_SIZE;
	pThing->mauiSizes[0] = 65534;
	pThing->mauiSizes[1] = MAX_SIZE;
	pThing->muiLarge = (lsize)iBase + 70000;
	pThing->muiLargeNone = MAX_LSIZE;
	pThing->mePlain = PP_Second;
	pThing->meSigned = PS_Below;
	pThing->meWide = PW_High;
	pThing->meByte = PB_High;
	pThing->mi32 = -(int32)iBase - 100000;
	pThing->mi64 = ((int64)iBase << 40) + 7;
	pThing->mf32 = (float32)iBase + 0.5f;
	pThing->mb = true;
	pThing->msz.Set("portable ");
	pThing->msz.Append(iBase);
	pThing->msFixed.iValue = iBase + 8;
	pThing->msFixed.uiShort = (uint16)(iBase + 9);
	pThing->msFixed.uiByte = (uint8)(iBase + 10);
	pThing->msFixed.uiPadding = 0;
	pThing->msFixed.fValue = (float32)iBase + 0.25f;
	pThing->msSizes.uiWidth = (size)(iBase + 11);
	pThing->msSizes.uiHeight = MAX_SIZE;
	pThing->mpvUnsaved = pThing->maiInts;
	pThing->miSaved = -(iBase + 12);
	pThing->muiSaved = (size)(iBase + 13);
	for (i = 0; i < 5; i++)
	{
		pThing->maiSaved.Add(iBase * (i - 2));
	}
	for (i = 0; i < 2; i++)
	{
		psFace = pThing->masFaces.Add();
		psFace->aiCorner[0] = iBase + i;
		psFace->aiCorner[1] = iBase + i + 1;
		psFace->aiCorner[2] = -1;
		psFace->iName = i;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That pThing has what TestPortableStoreFill gave it, but for the
// pointer that isn't saved, which loads as NULL.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreCheck(Ptr<CPortableThing> pThing, int iBase)
{
	SPortableFace*	psFace;
	CChars			sz;
	int				i;

	AssertInt(iBase + 1, pThing->mcPart.miCount);
	AssertSize((size)(iBase + 2), pThing->mcPart.muiLength);
	AssertInt(iBase + 3, pThing->miInt);
	AssertInt(-(iBase + 4), pThing->miNegative);
	AssertInt(iBase + 5, pThing->maiInts[0]);
	AssertInt(-32767 - 1, pThing->maiInts[1]);
	AssertInt(32767, pThing->maiInts[2]);
	AssertSize((size)(iBase + 6), pThing->muiSize);
	AssertSize(MAX_SIZE, pThing->muiNone);
	AssertSize(65534, pThing->mauiSizes[0]);
	AssertSize(MAX_SIZE, pThing->mauiSizes[1]);
	AssertTrue(pThing->muiLarge == (lsize)iBase + 70000);
	AssertTrue(pThing->muiLargeNone == MAX_LSIZE);
	AssertTrue(pThing->mePlain == PP_Second);
	AssertTrue(pThing->meSigned == PS_Below);
	AssertTrue(pThing->meWide == PW_High);
	AssertTrue(pThing->meByte == PB_High);
	AssertTrue(pThing->mi32 == -(int32)iBase - 100000);
	AssertLong(((int64)iBase << 40) + 7, pThing->mi64);
	AssertFloat((float32)iBase + 0.5f, pThing->mf32, 3);
	AssertTrue(pThing->mb);
	sz.Init("portable ");
	sz.Append(iBase);
	AssertString(sz.Text(), pThing->msz.Text());
	sz.Kill();
	AssertTrue(pThing->msFixed.iValue == iBase + 8);
	AssertTrue(pThing->msFixed.uiShort == (uint16)(iBase + 9));
	AssertTrue(pThing->msFixed.uiByte == (uint8)(iBase + 10));
	AssertFloat((float32)iBase + 0.25f, pThing->msFixed.fValue, 3);
	AssertSize((size)(iBase + 11), pThing->msSizes.uiWidth);
	AssertSize(MAX_SIZE, pThing->msSizes.uiHeight);
	AssertNull(pThing->mpvUnsaved);
	AssertInt(-(iBase + 12), pThing->miSaved);
	AssertSize((size)(iBase + 13), pThing->muiSaved);
	AssertSize(5, pThing->maiSaved.NumElements());
	for (i = 0; i < 5; i++)
	{
		AssertInt(iBase * (i - 2), pThing->maiSaved.GetValue(i));
	}
	AssertSize(2, pThing->masFaces.NumElements());
	for (i = 0; i < 2; i++)
	{
		psFace = pThing->masFaces.Get(i);
		AssertInt(iBase + i, psFace->aiCorner[0]);
		AssertInt(iBase + i + 1, psFace->aiCorner[1]);
		AssertInt(-1, psFace->aiCorner[2]);
		AssertInt(i, psFace->iName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The objects the store and the file hold: a thing named "Portable" with
// a named leaf, pointing to a second thing with a leaf of its own.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPortableThing> TestPortableStoreMake(void)
{
	Ptr<CPortableThing>	pThing;
	Ptr<CPortableThing>	pNext;

	pThing = OPNMalloc<CPortableThing>("Portable");
	ORoot()->Add(pThing);
	TestPortableStoreFill(pThing, 100);
	pThing->mpLeaf = OPNMalloc<CPortableLeaf>("PortableLeaf", 21, "first leaf");
	pNext = OPMalloc<CPortableThing>();
	pThing->mpNext = pNext;
	TestPortableStoreFill(pNext, 200);
	pNext->mpLeaf = OPMalloc<CPortableLeaf>(-22, "second leaf");
	return pThing;
}


//////////////////////////////////////////////////////////////////////////
//
// That pThing and what it points to are as TestPortableStoreMake made
// them.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreCheckAll(Ptr<CPortableThing> pThing)
{
	AssertTrue(pThing.IsNotNull());
	if (pThing.IsNull())
	{
		return;
	}
	TestPortableStoreCheck(pThing, 100);
	AssertTrue(pThing->mpLeaf.IsNotNull());
	AssertTrue(pThing->mpNext.IsNotNull());
	if (pThing->mpLeaf.IsNull() || pThing->mpNext.IsNull())
	{
		return;
	}
	AssertInt(21, pThing->mpLeaf->miNumber);
	AssertString("first leaf", pThing->mpLeaf->mszText.Text());
	TestPortableStoreCheck(pThing->mpNext, 200);
	AssertTrue(pThing->mpNext->mpNext.IsNull());
	AssertTrue(pThing->mpNext->mpLeaf.IsNotNull());
	if (pThing->mpNext->mpLeaf.IsNull())
	{
		return;
	}
	AssertInt(-22, pThing->mpNext->mpLeaf->miNumber);
	AssertString("second leaf", pThing->mpNext->mpLeaf->mszText.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The file of objects.  The build that wrote the kept file writes it
// again, the same byte for byte, and reads the kept one.  A build of
// other sizes is refused it.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStoreFile(void)
{
	Ptr<CPortableThing>	pThing;
	CNaiveFile			cKept;
	CNaiveFile			cWritten;
	bool				bRefused;
	SLogConfig			sLogConfig;

	if (TestPortableStoreIsWritingBuild())
	{
		TestPortableStoreBegin(NULL, NULL, NULL);
		pThing = TestPortableStoreMake();
		AssertTrue(WriteNamedObjectFile(&pThing, TEST_PORTABLE_WRITTEN_FILE));
		ORoot()->Remove(pThing);
		pThing = NULL;
		TestPortableStoreEnd(NULL, NULL);

		AssertTrue(cKept.Init()->Read(TEST_PORTABLE_KEPT_FILE "." OBJECT_FILE_EXTENSION));
		AssertTrue(cWritten.Init()->Read(TEST_PORTABLE_WRITTEN_FILE "." OBJECT_FILE_EXTENSION));
		AssertLong(cKept.Size(), cWritten.Size());
		if (cKept.Size() == cWritten.Size())
		{
			AssertMemory(cKept.Get(), cWritten.Get(), (size)cKept.Size());
		}
		cWritten.Kill();
		cKept.Kill();
	}

	TestPortableStoreBegin(NULL, NULL, NULL);
	AssertInt(NOF_Described, NamedObjectFileKind(TEST_PORTABLE_KEPT_FILE));
	bRefused = false;
	sLogConfig = gcLogger.SetSilent();
	pThing = ReadNamedObjectFile(TEST_PORTABLE_KEPT_FILE, "Portable", &bRefused);
	gcLogger.SetConfig(&sLogConfig);
	if (TestPortableStoreIsWritingBuild())
	{
		AssertFalse(bRefused);
		AssertTrue(pThing.IsNotNull());
		if (pThing.IsNotNull())
		{
			ORoot()->Add(pThing);
			TestPortableStoreCheckAll(pThing);
			ORoot()->Remove(pThing);
		}
	}
	else
	{
		AssertTrue(bRefused);
		AssertTrue(pThing.IsNull());
	}
	pThing = NULL;
	TestPortableStoreEnd(NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The record at oi of the store in szDirectory, read straight from its
// Codabase into pvRecord; its size, 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
static lsize TestPortableStoreGetRecord(const char* szDirectory, OIndex oi, char* pvRecord)
{
	CCodabase*	pcDatabase;
	lsize		uiSize;

	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	AssertTrue(pcDatabase->Open());
	uiSize = 0;
	if (!pcDatabase->Get(oi, &uiSize, pvRecord, TEST_PORTABLE_RECORD_SIZE) || (uiSize > TEST_PORTABLE_RECORD_SIZE))
	{
		uiSize = 0;
	}
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The store.  The build that wrote the kept store writes it again, its
// objects' records and its schema's the same byte for byte, and opens a
// copy of the kept one.  A build of other sizes is refused it.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStoreStore(void)
{
	CFileUtil			cFileUtil;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	Ptr<CPortableThing>	pThing;
	OIndex				aoi[5];
	char				acKept[TEST_PORTABLE_RECORD_SIZE];
	char				acWritten[TEST_PORTABLE_RECORD_SIZE];
	lsize				uiKept;
	lsize				uiWritten;
	size				i;
	SLogConfig			sLogConfig;

	AssertTrue(cFileUtil.TouchDir(TEST_PORTABLE_OPENED_STORE));
	AssertTrue(cFileUtil.CopyDir(TEST_PORTABLE_KEPT_STORE, TEST_PORTABLE_OPENED_STORE));

	if (TestPortableStoreIsWritingBuild())
	{
		AssertTrue(cFileUtil.TouchDir(TEST_PORTABLE_WRITTEN_STORE));
		TestPortableStoreBegin(TEST_PORTABLE_WRITTEN_STORE, &pcDatabase, &pcSequence);
		pThing = TestPortableStoreMake();
		aoi[0] = pThing->GetIndex();
		aoi[1] = pThing->mpLeaf->GetIndex();
		aoi[2] = pThing->mpNext->GetIndex();
		aoi[3] = pThing->mpNext->mpLeaf->GetIndex();
		aoi[4] = SCHEMA_O_INDEX;
		AssertTrue(ObjectsFlush());
		pThing = NULL;
		TestPortableStoreEnd(pcDatabase, pcSequence);

		for (i = 0; i < 5; i++)
		{
			uiKept = TestPortableStoreGetRecord(TEST_PORTABLE_OPENED_STORE, aoi[i], acKept);
			uiWritten = TestPortableStoreGetRecord(TEST_PORTABLE_WRITTEN_STORE, aoi[i], acWritten);
			AssertTrue(uiKept != 0);
			AssertLong((int64)uiKept, (int64)uiWritten);
			if (uiKept == uiWritten)
			{
				AssertMemory(acKept, acWritten, (size)uiKept);
			}
		}
	}

	TestPortableStoreBegin(TEST_PORTABLE_OPENED_STORE, &pcDatabase, &pcSequence);
	AssertInt(SC_Unchecked, gcObjects.GetSchemaCheck());
	sLogConfig = gcLogger.SetSilent();
	pThing = gcObjects.Get("Portable");
	gcLogger.SetConfig(&sLogConfig);
	if (TestPortableStoreIsWritingBuild())
	{
		AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
		TestPortableStoreCheckAll(pThing);
	}
	else
	{
		AssertInt(SC_Refused, gcObjects.GetSchemaCheck());
		AssertTrue(pThing.IsNull());
	}
	pThing = NULL;
	TestPortableStoreEnd(pcDatabase, pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStore(void)
{
	CFileUtil	cFileUtil;

	BeginTests();

	cFileUtil.RemoveDir(TEST_PORTABLE_OUTPUT);
	cFileUtil.TouchDir(TEST_PORTABLE_OUTPUT);

	TestPortableStoreFile();
	TestPortableStoreStore();

	cFileUtil.RemoveDir(TEST_PORTABLE_OUTPUT);

	TestStatistics();
}

