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
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/UnmanagedField.h"
#include "TestLib/Assert.h"
#include "PortableStoreTestClasses.h"


//A store and a file of objects written by a 64 bit build and kept, which every build is to open.  A schema still
//records its build's own int, size and pointer sizes, so a build of other sizes refuses both.
#define TEST_PORTABLE_OUTPUT		"Output" _FS_ "PortableStore"
#define TEST_PORTABLE_WRITTEN_FILE	"Output" _FS_ "PortableStore" _FS_ "Portable"
#define TEST_PORTABLE_PATCHED_FILE	"Output" _FS_ "PortableStore" _FS_ "PatchedPortable"
#define TEST_PORTABLE_UNCHECKED_FILE	"Output" _FS_ "PortableStore" _FS_ "Unchecked"
#define TEST_PORTABLE_WRITTEN_STORE	"Output" _FS_ "PortableStore" _FS_ "Written"
#define TEST_PORTABLE_OPENED_STORE	"Output" _FS_ "PortableStore" _FS_ "Opened"
#define TEST_PORTABLE_KEPT_FILE		"Input" _FS_ "PortableStore" _FS_ "Portable"
#define TEST_PORTABLE_WRITTEN_PLAIN	"Output" _FS_ "PortableStore" _FS_ "Plain"
#define TEST_PORTABLE_PATCHED_PLAIN	"Output" _FS_ "PortableStore" _FS_ "Patched"
#define TEST_PORTABLE_KEPT_PLAIN	"Input" _FS_ "PortableStore" _FS_ "Plain"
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
	gcObjects.AddConstructor<CPortablePlain>();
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
		//noinspection DuplicatedCode: this is the function this file's tests take their store down with; the other tests do it in line.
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
// Where the writing build's sizes are in the schema of the file in
// pcFile, the first three uint32s 4, 8 and 8 after the schema's magic;
// -1 if they aren't there.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a 65 suite makes each test file a program of its own, so it holds what it needs.
static int64 TestPortableStoreFindSizes(CNaiveFile* pcFile)
{
	char*	pc;
	lsize	uiSize;
	lsize	i;
	int32	iMagic;
	uint32	auiSizes[3];
	bool	bSchema;

	pc = (char*)pcFile->Get();
	uiSize = (lsize)pcFile->Size();
	iMagic = OBJECT_SCHEMA;
	auiSizes[0] = 4;
	auiSizes[1] = 8;
	auiSizes[2] = 8;
	bSchema = false;
	for (i = 0; i + sizeof(auiSizes) <= uiSize; i++)
	{
		if (!bSchema)
		{
			bSchema = memcmp(&pc[i], &iMagic, sizeof(iMagic)) == 0;
		}
		else if (memcmp(&pc[i], auiSizes, sizeof(auiSizes)) == 0)
		{
			return (int64)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// That the written file is the kept one byte for byte but for the
// build's sizes in its schema.  The kept file with this build's sizes in
// its schema is written to szPatched, which this build reads: a file is
// still refused without.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreCompare(const char* szKept, const char* szWritten, const char* szPatched)
{
	CNaiveFile	cKept;
	CNaiveFile	cWritten;
	int64		iSizes;
	uint32		auiSizes[3];
	char*		pcSizes;

	AssertTrue(cKept.Init()->Read(szKept));
	AssertTrue(cWritten.Init()->Read(szWritten));
	AssertLong(cKept.Size(), cWritten.Size());
	iSizes = TestPortableStoreFindSizes(&cKept);
	AssertTrue(iSizes > 0);
	if ((cKept.Size() == cWritten.Size()) && (iSizes > 0))
	{
		pcSizes = &((char*)cWritten.Get())[iSizes];
		memcpy(auiSizes, pcSizes, sizeof(auiSizes));
		AssertInt((uint32)sizeof(int), auiSizes[0]);
		AssertInt((uint32)sizeof(size), auiSizes[1]);
		AssertInt((uint32)sizeof(void*), auiSizes[2]);
		memcpy(pcSizes, &((char*)cKept.Get())[iSizes], sizeof(auiSizes));
		AssertMemory(cKept.Get(), cWritten.Get(), (size)cKept.Size());

		memcpy(&((char*)cKept.Get())[iSizes], auiSizes, sizeof(auiSizes));
		AssertTrue(cKept.Write(szPatched));
	}
	cWritten.Kill();
	cKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file of objects, with every kind of field, structs, and what a
// class saves itself.  Every build writes the kept file and reads it.
// As it was written, a build of other sizes is still refused it.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStoreFile(void)
{
	Ptr<CPortableThing>	pThing;
	bool				bRefused;
	SLogConfig			sLogConfig;

	TestPortableStoreBegin(NULL, NULL, NULL);
	pThing = TestPortableStoreMake();
	AssertTrue(WriteNamedObjectFile(&pThing, TEST_PORTABLE_WRITTEN_FILE));
	ORoot()->Remove(pThing);
	pThing = NULL;
	TestPortableStoreEnd(NULL, NULL);

	TestPortableStoreCompare(TEST_PORTABLE_KEPT_FILE "." OBJECT_FILE_EXTENSION, TEST_PORTABLE_WRITTEN_FILE "." OBJECT_FILE_EXTENSION, TEST_PORTABLE_PATCHED_FILE "." OBJECT_FILE_EXTENSION);

	TestPortableStoreBegin(NULL, NULL, NULL);
	AssertInt(NOF_Described, NamedObjectFileKind(TEST_PORTABLE_KEPT_FILE));
	bRefused = false;
	sLogConfig = gcLogger.SetSilent();
	pThing = ReadNamedObjectFile(TEST_PORTABLE_KEPT_FILE, "Portable", &bRefused);
	gcLogger.SetConfig(&sLogConfig);
	AssertBool(!TestPortableStoreIsWritingBuild(), bRefused);
	AssertBool(!TestPortableStoreIsWritingBuild(), pThing.IsNull());
	pThing = NULL;
	TestPortableStoreEnd(NULL, NULL);

	TestPortableStoreBegin(NULL, NULL, NULL);
	bRefused = true;
	pThing = ReadNamedObjectFile(TEST_PORTABLE_PATCHED_FILE, "Portable", &bRefused);
	AssertFalse(bRefused);
	AssertTrue(pThing.IsNotNull());
	if (pThing.IsNotNull())
	{
		ORoot()->Add(pThing);
		TestPortableStoreCheckAll(pThing);
		ORoot()->Remove(pThing);
	}
	pThing = NULL;
	TestPortableStoreEnd(NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// An object with a field that isn't known to be the same on every build
// isn't written: a struct nothing is said of, and a float96.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static void TestPortableStoreIsRefused(void)
{
	Ptr<M>		pObject;
	SLogConfig	sLogConfig;

	TestPortableStoreBegin(NULL, NULL, NULL);
	pObject = OPNMalloc<M>("Unchecked");
	ORoot()->Add(pObject);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(WriteNamedObjectFile(&pObject, TEST_PORTABLE_UNCHECKED_FILE));
	gcLogger.SetConfig(&sLogConfig);
	ORoot()->Remove(pObject);
	pObject = NULL;
	TestPortableStoreEnd(NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: TestPortableStoreIsRefused, a template, asserts for each class.
void TestPortableStoreUnchecked(void)
{
	TestPortableStoreIsRefused<CPortableUnchecked>();
	TestPortableStoreIsRefused<CPortableFloat96>();
}


//////////////////////////////////////////////////////////////////////////
//
// An element of uiMemory bytes holding uiValue is written, the way eDisk
// says, as uiDisk bytes holding uiExpected.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreWrites(EUnmanagedDisk eDisk, size uiMemory, size uiDisk, uint64 uiValue, uint64 uiExpected)
{
	CMemoryFile	cMemory;
	CFileBasic	cFile;
	uint64		uiWritten;

	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(WriteUnmanagedElements(&cFile, &uiValue, uiMemory, uiDisk, eDisk, 1));
	AssertLong((int64)uiDisk, (int64)cMemory.GetBufferSize());
	uiWritten = 0;
	if (cMemory.GetBufferSize() == uiDisk)
	{
		memcpy(&uiWritten, cMemory.GetBufferPointer(), uiDisk);
	}
	AssertTrue(uiWritten == uiExpected);
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// uiDisk bytes holding uiValue are read, the way eDisk says, into an
// element of uiMemory bytes, which then holds uiExpected; or, for
// bFits false, are refused as too big with the element left as it was.
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreReads(EUnmanagedDisk eDisk, size uiMemory, size uiDisk, uint64 uiValue, bool bFits, uint64 uiExpected)
{
	CMemoryFile	cMemory;
	CFileBasic	cFile;
	uint64		uiRead;
	bool		bTooBig;

	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cFile.WriteData(&uiValue, uiDisk));
	cFile.Seek(0);
	uiRead = 0;
	bTooBig = !bFits;
	AssertBool(bFits, ReadUnmanagedElements(&cFile, &uiRead, uiMemory, uiDisk, eDisk, 1, &bTooBig));
	AssertBool(!bFits, bTooBig);
	AssertTrue(uiRead == (bFits ? uiExpected : 0));
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of field at the widths every build has in memory (an int of
// 2 or 4 bytes, a size of 2, 4 or 8, an lsize of 4 or 8): its limits
// written and read, one past them refused, and all ones in a size, which
// is "none", all ones on disk and in every memory.  A size's largest
// value is so one less than all ones.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStoreElements(void)
{
	SPortableSizes	asSizes[2];
	uint64			auiSizes[2];
	CMemoryFile		cMemory;
	CFileBasic		cFile;
	int16			aiWritten[3];
	int16			aiRead[3];
	int32			ai32[3];
	bool			bTooBig;

	//An int of 2 bytes, 4 on disk.
	TestPortableStoreWrites(UD_Signed, 2, 4, 0x7FFF, 0x00007FFF);
	TestPortableStoreWrites(UD_Signed, 2, 4, 0x8000, 0xFFFF8000);
	TestPortableStoreWrites(UD_Signed, 2, 4, 0xFFFF, 0xFFFFFFFF);
	TestPortableStoreReads(UD_Signed, 2, 4, 0x00007FFF, true, 0x7FFF);
	TestPortableStoreReads(UD_Signed, 2, 4, 0x00008000, false, 0);
	TestPortableStoreReads(UD_Signed, 2, 4, 0xFFFF8000, true, 0x8000);
	TestPortableStoreReads(UD_Signed, 2, 4, 0xFFFF7FFF, false, 0);
	TestPortableStoreReads(UD_Signed, 2, 4, 0x7FFFFFFF, false, 0);
	TestPortableStoreReads(UD_Signed, 2, 4, 0x80000000, false, 0);
	TestPortableStoreReads(UD_Signed, 2, 4, 0xFFFFFFFF, true, 0xFFFF);

	//An int of 4 bytes is its bytes.
	TestPortableStoreWrites(UD_Signed, 4, 4, 0x80000000, 0x80000000);
	TestPortableStoreReads(UD_Signed, 4, 4, 0x7FFFFFFF, true, 0x7FFFFFFF);

	//A uint, or a plain enum with no negative value, of 2 bytes.
	TestPortableStoreWrites(UD_Unsigned, 2, 4, 0xFFFF, 0x0000FFFF);
	TestPortableStoreReads(UD_Unsigned, 2, 4, 0x0000FFFF, true, 0xFFFF);
	TestPortableStoreReads(UD_Unsigned, 2, 4, 0x00010000, false, 0);
	TestPortableStoreReads(UD_Unsigned, 2, 4, 0xFFFFFFFF, false, 0);

	//A size of 2 bytes, 8 on disk.
	TestPortableStoreWrites(UD_Size, 2, 8, 0, 0);
	TestPortableStoreWrites(UD_Size, 2, 8, 0xFFFE, 0xFFFE);
	TestPortableStoreWrites(UD_Size, 2, 8, 0xFFFF, 0xFFFFFFFFFFFFFFFFULL);
	TestPortableStoreReads(UD_Size, 2, 8, 0xFFFE, true, 0xFFFE);
	TestPortableStoreReads(UD_Size, 2, 8, 0xFFFF, false, 0);
	TestPortableStoreReads(UD_Size, 2, 8, 0x10000, false, 0);
	TestPortableStoreReads(UD_Size, 2, 8, 0xFFFFFFFFULL, false, 0);
	TestPortableStoreReads(UD_Size, 2, 8, 0xFFFFFFFFFFFFFFFEULL, false, 0);
	TestPortableStoreReads(UD_Size, 2, 8, 0xFFFFFFFFFFFFFFFFULL, true, 0xFFFF);

	//A size, or an lsize, of 4 bytes.
	TestPortableStoreWrites(UD_Size, 4, 8, 0xFFFFFFFEULL, 0xFFFFFFFEULL);
	TestPortableStoreWrites(UD_Size, 4, 8, 0xFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL);
	TestPortableStoreReads(UD_Size, 4, 8, 0xFFFFFFFEULL, true, 0xFFFFFFFEULL);
	TestPortableStoreReads(UD_Size, 4, 8, 0xFFFFFFFFULL, false, 0);
	TestPortableStoreReads(UD_Size, 4, 8, 0x100000000ULL, false, 0);
	TestPortableStoreReads(UD_Size, 4, 8, 0xFFFFFFFFFFFFFFFFULL, true, 0xFFFFFFFFULL);

	//A size of 8 bytes is its bytes.
	TestPortableStoreWrites(UD_Size, 8, 8, 0xFFFFFFFFFFFFFFFEULL, 0xFFFFFFFFFFFFFFFEULL);
	TestPortableStoreWrites(UD_Size, 8, 8, 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL);
	TestPortableStoreReads(UD_Size, 8, 8, 0xFFFFFFFFFFFFFFFFULL, true, 0xFFFFFFFFFFFFFFFFULL);

	//An array: each element its own, and one too big refuses the read.
	aiWritten[0] = 32767;
	aiWritten[1] = -32767 - 1;
	aiWritten[2] = -3;
	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(WriteUnmanagedElements(&cFile, aiWritten, sizeof(int16), sizeof(int32), UD_Signed, 3));
	AssertLong(12, (int64)cMemory.GetBufferSize());
	memcpy(ai32, cMemory.GetBufferPointer(), sizeof(ai32));
	AssertTrue(ai32[0] == 32767);
	AssertTrue(ai32[1] == -32767 - 1);
	AssertTrue(ai32[2] == -3);
	cFile.Seek(0);
	AssertTrue(ReadUnmanagedElements(&cFile, aiRead, sizeof(int16), sizeof(int32), UD_Signed, 3, &bTooBig));
	AssertFalse(bTooBig);
	AssertTrue(memcmp(aiWritten, aiRead, sizeof(aiRead)) == 0);
	ai32[1] = 40000;
	cFile.Seek(0);
	AssertTrue(cFile.WriteData(ai32, sizeof(ai32)));
	cFile.Seek(0);
	AssertFalse(ReadUnmanagedElements(&cFile, aiRead, sizeof(int16), sizeof(int32), UD_Signed, 3, &bTooBig));
	AssertTrue(bTooBig);
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();

	//A struct of sizes, each as a size is: MAX_SIZE is all ones, and one this build can't hold is refused.
	asSizes[0].uiWidth = 7;
	asSizes[0].uiHeight = MAX_SIZE;
	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(WriteUnmanagedElements(&cFile, asSizes, sizeof(SPortableSizes), 2 * sizeof(uint64), UD_Sizes, 1));
	AssertLong(16, (int64)cMemory.GetBufferSize());
	memcpy(auiSizes, cMemory.GetBufferPointer(), sizeof(auiSizes));
	AssertTrue(auiSizes[0] == 7);
	AssertTrue(auiSizes[1] == MAX_UINT64);
	cFile.Seek(0);
	AssertTrue(ReadUnmanagedElements(&cFile, &asSizes[1], sizeof(SPortableSizes), 2 * sizeof(uint64), UD_Sizes, 1, &bTooBig));
	AssertSize(7, asSizes[1].uiWidth);
	AssertSize(MAX_SIZE, asSizes[1].uiHeight);
	auiSizes[1] = (uint64)MAX_SIZE;
	cFile.Seek(0);
	AssertTrue(cFile.WriteData(auiSizes, sizeof(auiSizes)));
	cFile.Seek(0);
	AssertBool(sizeof(size) == sizeof(uint64), ReadUnmanagedElements(&cFile, &asSizes[1], sizeof(SPortableSizes), 2 * sizeof(uint64), UD_Sizes, 1, &bTooBig));
	AssertBool(sizeof(size) != sizeof(uint64), bTooBig);

	//What isn't known to be the same on every build.
	AssertFalse(WriteUnmanagedElements(&cFile, asSizes, sizeof(SPortableSizes), sizeof(SPortableSizes), UD_Unchecked, 1));
	AssertFalse(ReadUnmanagedElements(&cFile, asSizes, sizeof(SPortableSizes), sizeof(SPortableSizes), UD_Unchecked, 1, &bTooBig));
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreFillPlain(Ptr<CPortablePlain> pPlain)
{
	pPlain->miInt = 32767;
	pPlain->miNegative = -32767 - 1;
	pPlain->maiInts[0] = 1;
	pPlain->maiInts[1] = -2;
	pPlain->maiInts[2] = 3;
	pPlain->muiUnsigned = 65535U;
	pPlain->muiSize = 65534;
	pPlain->muiNone = MAX_SIZE;
	pPlain->mauiSizes[0] = 0;
	pPlain->mauiSizes[1] = MAX_SIZE;
	pPlain->muiLarge = 0xFFFFFFFEUL;
	pPlain->muiLargeNone = MAX_LSIZE;
	pPlain->mePlain = PP_First;
	pPlain->meSigned = PS_Below;
	pPlain->meWide = PW_High;
	pPlain->meByte = PB_High;
	pPlain->muiNamed = 513;
	pPlain->muiNamedNone = MAX_SIZE;
	pPlain->mi32 = 0x12345678L;
	pPlain->mpvUnsaved = pPlain->maiInts;
	pPlain->msz.Set("plain");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPortableStoreCheckPlain(Ptr<CPortablePlain> pPlain)
{
	AssertTrue(pPlain.IsNotNull());
	if (pPlain.IsNull())
	{
		return;
	}
	AssertInt(32767, pPlain->miInt);
	AssertInt(-32767 - 1, pPlain->miNegative);
	AssertInt(1, pPlain->maiInts[0]);
	AssertInt(-2, pPlain->maiInts[1]);
	AssertInt(3, pPlain->maiInts[2]);
	AssertTrue(pPlain->muiUnsigned == 65535U);
	AssertSize(65534, pPlain->muiSize);
	AssertSize(MAX_SIZE, pPlain->muiNone);
	AssertSize(0, pPlain->mauiSizes[0]);
	AssertSize(MAX_SIZE, pPlain->mauiSizes[1]);
	AssertTrue(pPlain->muiLarge == 0xFFFFFFFEUL);
	AssertTrue(pPlain->muiLargeNone == MAX_LSIZE);
	AssertTrue(pPlain->mePlain == PP_First);
	AssertTrue(pPlain->meSigned == PS_Below);
	AssertTrue(pPlain->meWide == PW_High);
	AssertTrue(pPlain->meByte == PB_High);
	AssertSize(513, pPlain->muiNamed);
	AssertSize(MAX_SIZE, pPlain->muiNamedNone);
	AssertTrue(pPlain->mi32 == 0x12345678L);
	AssertNull(pPlain->mpvUnsaved);
	AssertString("plain", pPlain->msz.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// A file of an object with only plain fields: ints, sizes and enums at
// the limits of the smallest build.  Every build writes the kept file and
// reads it.
//
//////////////////////////////////////////////////////////////////////////
void TestPortableStorePlain(void)
{
	Ptr<CPortablePlain>	pPlain;
	bool				bRefused;

	TestPortableStoreBegin(NULL, NULL, NULL);
	pPlain = OPNMalloc<CPortablePlain>("Plain");
	ORoot()->Add(pPlain);
	TestPortableStoreFillPlain(pPlain);
	AssertTrue(WriteNamedObjectFile(&pPlain, TEST_PORTABLE_WRITTEN_PLAIN));
	ORoot()->Remove(pPlain);
	pPlain = NULL;
	TestPortableStoreEnd(NULL, NULL);

	TestPortableStoreCompare(TEST_PORTABLE_KEPT_PLAIN "." OBJECT_FILE_EXTENSION, TEST_PORTABLE_WRITTEN_PLAIN "." OBJECT_FILE_EXTENSION, TEST_PORTABLE_PATCHED_PLAIN "." OBJECT_FILE_EXTENSION);

	TestPortableStoreBegin(NULL, NULL, NULL);
	bRefused = true;
	pPlain = ReadNamedObjectFile(TEST_PORTABLE_PATCHED_PLAIN, "Plain", &bRefused);
	AssertFalse(bRefused);
	if (pPlain.IsNotNull())
	{
		ORoot()->Add(pPlain);
		TestPortableStoreCheckPlain(pPlain);
		ORoot()->Remove(pPlain);
	}
	else
	{
		AssertTrue(pPlain.IsNotNull());
	}
	pPlain = NULL;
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

	TestPortableStoreElements();
	TestPortableStorePlain();
	TestPortableStoreFile();
	TestPortableStoreUnchecked();
	TestPortableStoreStore();

	cFileUtil.RemoveDir(TEST_PORTABLE_OUTPUT);

	TestStatistics();
}

