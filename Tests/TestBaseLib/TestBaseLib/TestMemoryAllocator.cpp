#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/DataMemory.h"
#include "BaseLib/DataMemoryAllocator.h"
#include "BaseLib/FreeListAllocator.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/CountingAllocator.h"
#include "BaseLib/TrackingAllocator.h"
#include "BaseLib/ReuseAllocator.h"
#include "BaseLib/Mallocators.h"
#include "BaseLib/LocalMallocatorConstructors.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayBlockSorted.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/CharsImmutable.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/IndexTreeMemory.h"
#include "BaseLib/LinkedListBlock.h"
#include "BaseLib/LinkedListBlockAligned.h"
#include "BaseLib/LinkedListTemplate.h"
#include "BaseLib/MapIntString.h"
#include "BaseLib/MapIntTemplate.h"
#include "BaseLib/MapLongTemplate.h"
#include "BaseLib/MapStringString.h"
#include "BaseLib/MapStringTemplate.h"
#include "BaseLib/SafeArrayBlock.h"
#include "BaseLib/SafeLinkedListBlock.h"
#include "BaseLib/SetString.h"
#include "BaseLib/SetTemplate.h"
#include "BaseLib/TreeTemplate.h"
#include "TestLib/Assert.h"
#include "ConstructorsTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorFree(void)
{
	MemoryInit();

	CMemoryAllocator		cAlloc;
	CConstructorTestClass*	pcTest;

	gcConstructors.Add<CConstructorTestClass>("CConstructorTestClass");

	cAlloc.Init();
	AssertSize(0, cAlloc.GetMemory()->NumElements());

	pcTest = (CConstructorTestClass*)gcConstructors.Construct("CConstructorTestClass", &cAlloc);
	AssertSize(1, cAlloc.GetMemory()->NumElements());

	pcTest->k = 7;
	AssertInt(3, pcTest->Method1());
	AssertInt(7, pcTest->k);
	
	cAlloc.Free(pcTest);
	AssertSize(0, cAlloc.GetMemory()->NumElements());

	cAlloc.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorReadWrite(void)
{
	MemoryInit();

	CMemoryAllocator		cAlloc;
	CFileBasic				cFile;
	CMemoryAllocator		cAllocIn;
	int32					i;
	SMemoryFreeListParams*	psBlockParams;

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);

	cFile.WriteInt32(789);

	cAlloc.Init(16, false);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(24  , 16  , 32*32);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(32  , 24  , 28*32);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(40  , 32  , 24*32);

	AssertTrue(cAlloc.Write(&cFile));

	cFile.WriteInt32(124);

	cFile.Close();
	cAlloc.Kill();

	cFile.Open(EFM_Read);

	cFile.ReadInt32(&i);
	AssertInt((int32)789, i);

	AssertTrue(cAllocIn.Read(&cFile));

	cFile.ReadInt32(&i);
	cFile.Close();
	cFile.Kill();
	AssertInt((int32)124, i);

#ifdef BUILD_64
	AssertSize(32, cAllocIn.GetMemory()->ByteSize());
#elif defined(__W65C816__)
	AssertSize(14, cAllocIn.GetMemory()->ByteSize());
#else
	AssertSize(16, cAllocIn.GetMemory()->ByteSize());
#endif // BUILD_64
	AssertSize(16, cAllocIn.GetMemory()->GetDefaultAlignment());
#ifdef BUILD_64
	AssertSize(64, cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListSizeLimit());
#else
	AssertSize(56, cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListSizeLimit());
#endif // BUILD_64
	AssertSize(3, cAllocIn.GetMemory()->GetFreeListParams()->NumParams());

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(0);
	AssertNotNull(psBlockParams);
	AssertSize(32*32, psBlockParams->iChunkSize);
	AssertSize(17, psBlockParams->iMinElementSize);
	AssertSize(24, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(1);
	AssertNotNull(psBlockParams);
	AssertSize(28*32, psBlockParams->iChunkSize);
	AssertSize(25, psBlockParams->iMinElementSize);
	AssertSize(32, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(2);
	AssertNotNull(psBlockParams);
	AssertSize(24*32, psBlockParams->iChunkSize);
	AssertSize(33, psBlockParams->iMinElementSize);
	AssertSize(40, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(3);
	AssertNull(psBlockParams);

	cAllocIn.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mallocator whose name in the file is too long for the buffer it is read
// into (it was logged, and then read past the buffer's end all the same), or
// doesn't end, isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorsReadBadName(void)
{
	CFileBasic		cFile;
	SLogConfig		sLogConfig;
	char			szName[2000];
	int				i;

	MemoryInit();

	memset(szName, 'M', sizeof(szName));
	for (i = 0; i < 3; i++)
	{
		cFile.Init(MemoryFile());
		cFile.Open(EFM_Write_Create);
		if (i == 0)
		{
			AssertTrue(cFile.WriteSize((size)sizeof(szName)));
			AssertTrue(cFile.WriteData(szName, sizeof(szName)));
		}
		else if (i == 1)
		{
			AssertTrue(cFile.WriteSize((size)4));
			AssertTrue(cFile.WriteData(szName, 4));
		}
		else
		{
			AssertTrue(cFile.WriteSize((size)0));
		}
		cFile.Close();

		cFile.Open(EFM_Read);
		sLogConfig = gcLogger.SetSilent();
		AssertNull(gcMallocators.Read(&cFile).GetLife());
		gcLogger.SetConfig(&sLogConfig);
		cFile.Close();
		cFile.Kill();
	}

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As the system allocator: freeing NULL does nothing, and a Realloc of NULL
// is a Malloc, which is how an array asks for its first memory.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorNull(CMallocator* pcMalloc)
{
	CArrayTemplate<int32>	aiValues;
	void*					pv;
	int32					i;

	AssertFalse(pcMalloc->Free(NULL));

	pv = pcMalloc->Realloc(NULL, 24);
	AssertNotNull(pv);
	memset(pv, 1, 24);
	AssertTrue(pcMalloc->Free(pv));

	aiValues.Init(pcMalloc);
	for (i = 0; i < 100; i++)
	{
		*aiValues.Add() = i;
	}
	AssertInt(0, *aiValues.Get(0));
	AssertInt(99, *aiValues.Get(99));
	aiValues.Kill();
	aiValues.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorsNull(void)
{
	CMemoryAllocator		cMemory;
	CDataMemoryAllocator	cDataMemory;
	CGlobalMemoryAllocator	cGlobal;
	CFreeListAllocator		cFreeList;
	void*					pv;

	MemoryInit();
	DataMemoryInit();

	cMemory.Init();
	TestMallocatorNull(&cMemory);
	AssertSize(0, cMemory.GetMemory()->NumElements());
	cMemory.Kill();

	cDataMemory.Init();
	TestMallocatorNull(&cDataMemory);
	AssertSize(0, cDataMemory.GetMemory()->NumElements());
	cDataMemory.Kill();

	TestMallocatorNull(&cGlobal);

	//A free list's allocator gives elements of one size only, and leaves one that can't grow as it was.
	cFreeList.Init(2000);
	TestMallocatorNull(&cFreeList);
	pv = cFreeList.Realloc(NULL, 100);
	AssertNull(cFreeList.Realloc(pv, 2001));
	AssertPointer(pv, cFreeList.Realloc(pv, 2000));
	AssertTrue(cFreeList.Free(pv));
	cFreeList.Kill();

	DataMemoryKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The size classes read are the allocator's own: those every other data memory has stay as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorDataReadWrite(void)
{
	CDataMemoryAllocator	cAlloc;
	CDataMemoryAllocator	cAllocIn;
	CMemoryFreeListParams	cParams;
	CFileBasic				cFile;
	size					uiNumParams;

	MemoryInit();
	DataMemoryInit();
	uiNumParams = gcDataMemoryFreeListParams.NumParams();

	cParams.Init(sizeof(SDataMemoryAllocation), false);
	cParams.AddParamBlock(24, 16, 32);
	cParams.AddParamBlock(40, 24, 32);
	cAlloc.Init(&cParams);

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(cAlloc.Write(&cFile));
	cFile.Seek(0);
	AssertTrue(cAllocIn.Read(&cFile));
	cFile.Close();
	cFile.Kill();

	AssertSize(2, cAllocIn.GetMemory()->GetFreeListParams()->NumParams());
	AssertSize(uiNumParams, gcDataMemoryFreeListParams.NumParams());
	AssertNotNull(cAllocIn.Malloc(30));
	AssertNotNull(cAllocIn.Malloc(300));

	cAllocIn.Kill();
	cAlloc.Kill();
	cParams.Kill();
	DataMemoryKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A counting or tracking allocator is written as the one it is over.  A reuse allocator can't be read back.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorWriteWrapped(void)
{
	CMemoryAllocator	cAlloc;
	CCountingAllocator	cCounting;
	CTrackingAllocator	cTracking;
	CReuseAllocator		cReuse;
	CMallocator*		pcRead;
	CLifeInit<CMallocator>	cRead;
	CFileBasic			cFile;
	SLogConfig			sLogConfig;

	MemoryInit();
	LocalMallocatorsInit(&gcConstructors, &gcMallocators);
	cAlloc.Init(16);
	cCounting.Init(&cAlloc);
	cTracking.Init(&cAlloc);
	cReuse.Init(100);

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(gcMallocators.Write(&cFile, &cCounting));
	AssertTrue(gcMallocators.Write(&cFile, &cTracking));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(gcMallocators.Write(&cFile, &cReuse));
	gcLogger.SetConfig(&sLogConfig);

	cFile.Seek(0);
	cRead = gcMallocators.Read(&cFile);
	pcRead = cRead.GetLife();
	AssertNotNull(pcRead);
	AssertString("CMemoryAllocator", pcRead->ClassName());
	AssertSize(16, ((CMemoryAllocator*)pcRead)->GetMemory()->GetDefaultAlignment());
	cRead.Kill();
	cRead = gcMallocators.Read(&cFile);
	pcRead = cRead.GetLife();
	AssertNotNull(pcRead);
	AssertString("CMemoryAllocator", pcRead->ClassName());
	cRead.Kill();
	cFile.Close();
	cFile.Kill();

	cReuse.Kill();
	cTracking.Kill();
	cCounting.Kill();
	cAlloc.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Over a global mallocator too: its short name is written, and it is what is read back.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorWriteWrappedGlobal(void)
{
	CCountingAllocator	cCounting;
	CTrackingAllocator	cTracking;
	CFileBasic			cFile;

	MemoryInit();
	cCounting.Init(&gcSystemAllocator);
	cTracking.Init(&gcMemoryAllocator);
	AssertString(gcSystemAllocator.ShortName(), cCounting.ShortName());
	AssertString(gcMemoryAllocator.ShortName(), cTracking.ShortName());

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(gcMallocators.Write(&cFile, &cCounting));
	AssertTrue(gcMallocators.Write(&cFile, &cTracking));
	cFile.Seek(0);
	AssertPointer(&gcSystemAllocator, gcMallocators.Read(&cFile).GetLife());
	AssertPointer(&gcMemoryAllocator, gcMallocators.Read(&cFile).GetLife());
	cFile.Close();
	cFile.Kill();

	cTracking.Kill();
	cCounting.Kill();
	MemoryKill();
}


//A local mallocator that counts those read and those killed.
class CTestLifeMallocator : public CMemoryAllocator
{
CONSTRUCTABLE(CTestLifeMallocator)
public:
	static int	miRead;
	static int	miKilled;

	bool	Read(CFileReader* pcFileReader) override
	{
		if (!CMemoryAllocator::Read(pcFileReader))
		{
			return false;
		}
		miRead++;
		return true;
	}

	void	Kill(void) override
	{
		miKilled++;
		CMemoryAllocator::Kill();
	}
};


int	CTestLifeMallocator::miRead = 0;
int	CTestLifeMallocator::miKilled = 0;


typedef bool (*TestLifeWriter)(void*, CFileWriter*);
typedef bool (*TestLifeReader)(void*, CFileReader*, CLifeInit<CMallocator>*);
typedef void (*TestLifeKiller)(void*);


#ifdef __LIBC65__
#define TEST_LIFE_CUT_STEP	13
#else
#define TEST_LIFE_CUT_STEP	1
#endif // __LIBC65__



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeMemory(CMemoryFile* pcMemoryFile, CArrayChar* pacBytes)
{
	pacBytes->Init();
	pacBytes->AddNum((size)pcMemoryFile->GetBufferSize());
	memcpy(pacBytes->GetData(), pcMemoryFile->GetBufferPointer(), pacBytes->NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// A collection written, killed and read back: its mallocator is a new one like
// the old, whose life the reader is given to end.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeOf(void* pvWritten, void* pvRead, TestLifeWriter fWrite, TestLifeReader fRead, TestLifeKiller fKill, int iNumRead)
{
	CFileBasic				cFile;
	CMemoryFile*			pcMemoryFile;
	CArrayChar				acWritten;
	CArrayChar				acAgain;
	CLifeInit<CMallocator>	cLifeInit;
	CLife<CMallocator>		cLife;
	CMallocator*			pcMalloc;
	SLogConfig				sLogConfig;
	size					i;
	int						iFailed;
	int						iUnended;

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(fWrite(pvWritten, &cFile));
	fKill(pvWritten);
	TestMallocatorLifeMemory(pcMemoryFile, &acWritten);

	//Written again it is the same file, so the mallocator read has the class and the settings of the one written.
	CTestLifeMallocator::miRead = 0;
	CTestLifeMallocator::miKilled = 0;
	AssertTrue(cFile.Seek(0));
	AssertTrue(fRead(pvRead, &cFile, &cLifeInit));
	AssertInt(iNumRead, CTestLifeMallocator::miRead);
	AssertInt(iNumRead - 1, CTestLifeMallocator::miKilled);
	AssertTrue(cLifeInit.MustKill());
	AssertTrue(cLifeInit.MustFree());
	cLifeInit.ConfigureLife(&cLife, &pcMalloc);
	AssertString("CTestLifeMallocator", pcMalloc->ClassName());
	AssertTrue(cFile.Close());
	cFile.Kill();

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(fWrite(pvRead, &cFile));
	TestMallocatorLifeMemory(pcMemoryFile, &acAgain);
	AssertSize(acWritten.NumElements(), acAgain.NumElements());
	AssertMemory(acWritten.GetData(), acAgain.GetData(), acWritten.NumElements());
	acAgain.Kill();

	//The collection's Kill leaves the mallocator to its life.
	fKill(pvRead);
	AssertInt(iNumRead - 1, CTestLifeMallocator::miKilled);
	cLife.Kill();
	AssertNull(pcMalloc);
	AssertInt(iNumRead, CTestLifeMallocator::miKilled);

	//With nothing to give the life to, the file is refused and the mallocator made from it ended.
	sLogConfig = gcLogger.SetSilent();
	AssertTrue(cFile.Seek(0));
	AssertFalse(fRead(pvRead, &cFile, NULL));
	AssertInt(CTestLifeMallocator::miRead, CTestLifeMallocator::miKilled);
	AssertTrue(cFile.Close());
	cFile.Kill();

	//Cut short anywhere it isn't read, and there is no life for the caller to end.
	iFailed = 0;
	iUnended = 0;
	for (i = 0; i < acWritten.NumElements(); i += TEST_LIFE_CUT_STEP)
	{
		cFile.Init(MemoryFile(acWritten.GetData(), i));
		cFile.Open(EFM_Read);
		memset((void*)&cLifeInit, 0xCD, sizeof(cLifeInit));
		iFailed += fRead(pvRead, &cFile, &cLifeInit) ? 0 : 1;
		iUnended += ((cLifeInit.GetLife() == NULL) && (CTestLifeMallocator::miRead == CTestLifeMallocator::miKilled)) ? 0 : 1;
		cFile.Close();
		cFile.Kill();
	}
	gcLogger.SetConfig(&sLogConfig);
	AssertInt((int)((acWritten.NumElements() + TEST_LIFE_CUT_STEP - 1) / TEST_LIFE_CUT_STEP), iFailed);
	AssertInt(0, iUnended);
	acWritten.Kill();
}

template<class T> bool TestLifeWrite(void* pv, CFileWriter* pcFile) { return ((T*)pv)->Write(pcFile); }
template<class T> bool TestLifeRead(void* pv, CFileReader* pcFile, CLifeInit<CMallocator>* pcLife) { return ((T*)pv)->Read(pcFile, pcLife); }
template<class T> bool TestLifeReadCompare(void* pv, CFileReader* pcFile, CLifeInit<CMallocator>* pcLife) { return ((T*)pv)->Read(pcFile, &CompareInt, pcLife); }
template<class T> bool TestLifeWriteString(void* pv, CFileWriter* pcFile) { return ((T*)pv)->WriteString(pcFile); }
template<class T> bool TestLifeReadString(void* pv, CFileReader* pcFile, CLifeInit<CMallocator>* pcLife) { return ((T*)pv)->ReadString(pcFile, pcLife); }
template<class T> void TestLifeKill(void* pv) { ((T*)pv)->Kill(); }
bool TestLifeWriteInts(void* pv, CFileWriter* pcFile) { return ((CArrayInt*)pv)->WriteInts(pcFile); }
bool TestLifeReadInts(void* pv, CFileReader* pcFile, CLifeInit<CMallocator>* pcLife) { return ((CArrayInt*)pv)->ReadInts(pcFile, pcLife); }
bool TestLifeWriteTree(void* pv, CFileWriter* pcFile) { return ((CTreeTemplate<int>*)pv)->WriteTreeTemplate(pcFile); }
bool TestLifeReadTree(void* pv, CFileReader* pcFile, CLifeInit<CMallocator>* pcLife) { return ((CTreeTemplate<int>*)pv)->ReadTreeTemplate(pcFile, pcLife); }


//////////////////////////////////////////////////////////////////////////
//
// The check itself isn't a template, so that a program with little memory
// doesn't have a copy of it for every collection.
//
//////////////////////////////////////////////////////////////////////////
template<class T>
void TestMallocatorLifeOf(T* pcWritten, TestLifeWriter fWrite, TestLifeReader fRead, int iNumRead = 1)
{
	T	cRead;

	TestMallocatorLifeOf(pcWritten, &cRead, fWrite, fRead, &TestLifeKill<T>, iNumRead);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeArrays(void)
{
	CTestLifeMallocator	cMalloc;
	CArrayInt			ai;
	CArrayBit			ab;
	CArrayBlockSorted	as;
	CSafeArrayBlock		aSafe;
	CChars				sz;
	CCharsImmutable		szImmutable;
	int					i;

	MemoryInit();
	gcMallocators.Add(gcConstructors.Add<CTestLifeMallocator>());
	cMalloc.Init(32);

	ai.Init(&cMalloc);
	ab.Init(&cMalloc);
	as.Init(&cMalloc, sizeof(int), 8, 2, &CompareInt);
	aSafe.Init(&cMalloc, sizeof(int));
	for (i = 0; i < 20; i++)
	{
		ai.Add(i);
		ab.Add((i % 3) == 0);
		as.Add(&i);
		aSafe.Add(&i);
	}
	TestMallocatorLifeOf(&ai, &TestLifeWrite<CArrayInt>, &TestLifeRead<CArrayInt>);
	ai.Init(&cMalloc);
	ai.Add(7);
	TestMallocatorLifeOf(&ai, &TestLifeWriteInts, &TestLifeReadInts);
	TestMallocatorLifeOf(&ab, &TestLifeWrite<CArrayBit>, &TestLifeRead<CArrayBit>);
	//Its file has a mallocator for the big array too, which is read and ended.
	TestMallocatorLifeOf(&as, &TestLifeWrite<CArrayBlockSorted>, &TestLifeReadCompare<CArrayBlockSorted>, 2);
	TestMallocatorLifeOf(&aSafe, &TestLifeWrite<CSafeArrayBlock>, &TestLifeRead<CSafeArrayBlock>);

	sz.Init(&cMalloc);
	sz.Append("A string with a mallocator of its own");
	TestMallocatorLifeOf(&sz, &TestLifeWriteString<CChars>, &TestLifeReadString<CChars>);
	szImmutable.Init("A string too long to be kept in the object itself", &cMalloc);
	TestMallocatorLifeOf(&szImmutable, &TestLifeWriteString<CCharsImmutable>, &TestLifeReadString<CCharsImmutable>);

	cMalloc.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeMaps(void)
{
	CTestLifeMallocator			cMalloc;
	//noinspection NotForNewCode: its Read is what is tested.
	CMapStringTemplate<int>		mStringInt;
	//noinspection NotForNewCode: its Read is what is tested.
	CMapStringString			mStringString;
	CMapIntTemplate<int>		mIntInt;
	CMapLongTemplate<int>		mLongInt;
	CMapIntString				mIntString;
	CSetTemplate<int>			sInt;
	//noinspection NotForNewCode: its Read is what is tested.
	CSetString					sString;
	int							i;
	char						sz[2];

	MemoryInit();
	gcMallocators.Add(gcConstructors.Add<CTestLifeMallocator>());
	cMalloc.Init(32);

	mStringInt.Init(&cMalloc);
	mStringString.Init(&cMalloc);
	mIntInt.Init(&cMalloc);
	mLongInt.Init(&cMalloc, true);
	mIntString.Init(&cMalloc);
	sInt.Init(&cMalloc, &CompareInt);
	sString.Init(&cMalloc);
	sz[1] = '\0';
	for (i = 0; i < 5; i++)
	{
		sz[0] = (char)('a' + i);
		AssertTrue(mStringInt.Put(sz, &i));
		AssertTrue(mStringString.Put(sz, "Value"));
		AssertTrue(mIntInt.Put(i, &i));
		AssertTrue(mLongInt.Put((int64)i, &i));
		AssertTrue(mIntString.Put(i, "Value"));
		AssertTrue(sInt.Put(&i));
		AssertTrue(sString.Put(sz));
	}
	//noinspection NotForNewCode: its Read is what is tested.
	TestMallocatorLifeOf(&mStringInt, &TestLifeWrite<CMapStringTemplate<int> >, &TestLifeRead<CMapStringTemplate<int> >);
	//noinspection NotForNewCode: its Read is what is tested.
	TestMallocatorLifeOf(&mStringString, &TestLifeWrite<CMapStringString>, &TestLifeRead<CMapStringString>);
	TestMallocatorLifeOf(&mIntInt, &TestLifeWrite<CMapIntTemplate<int> >, &TestLifeRead<CMapIntTemplate<int> >);
	TestMallocatorLifeOf(&mLongInt, &TestLifeWrite<CMapLongTemplate<int> >, &TestLifeRead<CMapLongTemplate<int> >);
	TestMallocatorLifeOf(&mIntString, &TestLifeWrite<CMapIntString>, &TestLifeRead<CMapIntString>);
	TestMallocatorLifeOf(&sInt, &TestLifeWrite<CSetTemplate<int> >, &TestLifeReadCompare<CSetTemplate<int> >);
	//noinspection NotForNewCode: its Read is what is tested.
	TestMallocatorLifeOf(&sString, &TestLifeWrite<CSetString>, &TestLifeRead<CSetString>);

	cMalloc.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeLists(void)
{
	CTestLifeMallocator			cMalloc;
	CLinkedListTemplate<int>	li;
	CLinkedListBlock			lBlock;
	CLinkedListBlockAligned		lAligned;
	CSafeLinkedListBlock		lSafe;
	CTreeTemplate<int>			tree;
	int*						piRoot;
	int							i;

	MemoryInit();
	gcMallocators.Add(gcConstructors.Add<CTestLifeMallocator>());
	cMalloc.Init(32);

	li.Init(&cMalloc);
	lBlock.Init(&cMalloc);
	lAligned.Init(&cMalloc);
	lSafe.Init(&cMalloc);
	tree.Init(&cMalloc);
	piRoot = tree.InsertRoot();
	*piRoot = 9;
	for (i = 0; i < 5; i++)
	{
		*li.Add() = i;
		memset(lBlock.Add(i + 1), i, i + 1);
		memset(lAligned.Add(i + 1, 16), i, i + 1);
		memset(lSafe.Add(i + 1), i, i + 1);
		AssertNotNull(tree.InsertOnRightOfChildren(piRoot, &i));
	}
	TestMallocatorLifeOf(&li, &TestLifeWrite<CLinkedListTemplate<int> >, &TestLifeRead<CLinkedListTemplate<int> >);
	TestMallocatorLifeOf(&lBlock, &TestLifeWrite<CLinkedListBlock>, &TestLifeRead<CLinkedListBlock>);
	TestMallocatorLifeOf(&lAligned, &TestLifeWrite<CLinkedListBlockAligned>, &TestLifeRead<CLinkedListBlockAligned>);
	TestMallocatorLifeOf(&lSafe, &TestLifeWrite<CSafeLinkedListBlock>, &TestLifeRead<CSafeLinkedListBlock>);
	TestMallocatorLifeOf(&tree, &TestLifeWriteTree, &TestLifeReadTree);

	cMalloc.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each string's mallocator is ended as the string is copied into the array, whose
// own mallocator has it then: Read has no life to give.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeArrayChars(void)
{
	CTestLifeMallocator	cMalloc;
	CArrayChars			aszWritten;
	CArrayChars			aszRead;
	CFileBasic			cFile;

	MemoryInit();
	gcMallocators.Add(gcConstructors.Add<CTestLifeMallocator>());
	cMalloc.Init(32);
	aszWritten.Init(&cMalloc);
	aszWritten.Add("One");
	aszWritten.Add("Two");
	aszWritten.Add("Three");

	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(aszWritten.Write(&cFile));
	aszWritten.Kill();
	cMalloc.Kill();

	CTestLifeMallocator::miRead = 0;
	CTestLifeMallocator::miKilled = 0;
	AssertTrue(cFile.Seek(0));
	aszRead.Init();
	AssertTrue(aszRead.Read(&cFile));
	AssertInt(3, CTestLifeMallocator::miRead);
	AssertInt(3, CTestLifeMallocator::miKilled);
	AssertSize(3, aszRead.NumElements());
	AssertString("One", aszRead.GetText(0));
	AssertString("Two", aszRead.GetText(1));
	AssertString("Three", aszRead.GetText(2));
	aszRead.Kill();
	AssertTrue(cFile.Close());
	cFile.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeKind(CLifeInit<CMallocator> cWritten, const char* szClassName, bool bLocal)
{
	CLife<CMallocator>			cWrittenLife;
	CMallocator*				pcWritten;
	CLifeInit<CMallocator>		cReadInit;
	CLife<CMallocator>			cReadLife;
	CMallocator*				pcRead;
	CLinkedListTemplate<int>	liWritten;
	CLinkedListTemplate<int>	liRead;
	CLinkedListTemplate<int>	liOther;
	CFileBasic					cFile;
	int							i;

	cWritten.ConfigureLife(&cWrittenLife, &pcWritten);
	liWritten.Init(pcWritten);
	for (i = 0; i < 10; i++)
	{
		*liWritten.Add() = i;
	}
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(liWritten.Write(&cFile));
	liWritten.Kill();
	cWrittenLife.Kill();

	AssertTrue(cFile.Seek(0));
	AssertTrue(liRead.Read(&cFile, &cReadInit));
	AssertBool(bLocal, cReadInit.MustKill());
	AssertBool(bLocal, cReadInit.MustFree());
	cReadInit.ConfigureLife(&cReadLife, &pcRead);
	AssertPointer(pcRead, liRead.GetMallocator());
	AssertString(szClassName, pcRead->ClassName());
	AssertInt(9, *liRead.GetTail());

	//Another collection has it after the one read is killed, and one does after none has.
	liOther.Init(pcRead);
	*liOther.Add() = 1;
	liRead.Kill();
	*liOther.Add() = 2;
	AssertInt(2, *liOther.GetTail());
	liOther.Kill();
	liOther.Init(pcRead);
	*liOther.Add() = 3;
	AssertInt(3, *liOther.GetTail());
	liOther.Kill();
	cReadLife.Kill();
	AssertNull(pcRead);

	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The mallocators LifeAlloc makes come back to be ended as it said, and the global
// ones as they are.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeKinds(void)
{
	MemoryInit();
	LocalMallocatorsInit(&gcConstructors, &gcMallocators);

	TestMallocatorLifeKind(CMemoryAllocator::Create(32), "CMemoryAllocator", true);
	TestMallocatorLifeKind(CFreeListAllocator::Create(64), "CFreeListAllocator", true);
	TestMallocatorLifeKind(CScratchPadAllocator::Create(1024), "CScratchPadAllocator", true);
	TestMallocatorLifeKind(LifeLocal<CMallocator>(&gcSystemAllocator), gcSystemAllocator.ClassName(), false);
	TestMallocatorLifeKind(LifeLocal<CMallocator>(&gcMemoryAllocator), gcMemoryAllocator.ClassName(), false);

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A life that was read is handed to an index tree as one LifeAlloc made is: the
// tree ends it.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorLifeHandedOn(void)
{
	CTestLifeMallocator		cMalloc;
	CArrayInt				ai;
	CIndexTreeMemory		cTree;
	CLifeInit<CMallocator>	cLifeInit;
	CFileBasic				cFile;

	MemoryInit();
	gcMallocators.Add(gcConstructors.Add<CTestLifeMallocator>());
	cMalloc.Init(32);
	ai.Init(&cMalloc);
	ai.Add(5);
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(ai.Write(&cFile));
	ai.Kill();
	cMalloc.Kill();

	CTestLifeMallocator::miRead = 0;
	CTestLifeMallocator::miKilled = 0;
	AssertTrue(cFile.Seek(0));
	AssertTrue(ai.Read(&cFile, &cLifeInit));
	AssertInt(5, ai.GetValue(0));
	ai.Kill();
	cTree.Init(cLifeInit, IKR_No);
	AssertNotNull(cTree.Put((uint8*)"Key", 3, "Data", 5));
	AssertInt(0, CTestLifeMallocator::miKilled);
	cTree.Kill();
	AssertInt(1, CTestLifeMallocator::miRead);
	AssertInt(1, CTestLifeMallocator::miKilled);

	AssertTrue(cFile.Close());
	cFile.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocator(void)
{
	BeginTests();

	TestMemoryAllocatorFree();
	TestMemoryAllocatorReadWrite();
	TestMallocatorsReadBadName();
	TestMallocatorsNull();
	TestMemoryAllocatorDataReadWrite();
	TestMemoryAllocatorWriteWrapped();
	TestMemoryAllocatorWriteWrappedGlobal();
	TestMallocatorLifeArrays();
	TestMallocatorLifeMaps();
	TestMallocatorLifeLists();
	TestMallocatorLifeArrayChars();
	TestMallocatorLifeKinds();
	TestMallocatorLifeHandedOn();

	TestStatistics();
}

