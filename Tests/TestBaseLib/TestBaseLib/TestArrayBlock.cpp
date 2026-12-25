#include "BaseLib/GlobalMemory.h"
#include "BaseLib/ArrayBlock.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Mallocators.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/PointerRemapper.h"
#include "BaseLib/SystemAllocator.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockRemoveBatch(void)
{
	CArrayBlock		cArray;
	size			i;

	cArray.Init(1);
	for (i = 0; i < 6; i++)
	{
		cArray.Add((char*)&i);
	}

	cArray.RemoveBatch(1, 1, 3, 1);

	AssertSize(3, cArray.NumElements());

	AssertChar(0, *((char*)cArray.Get(0)));
	AssertChar(2, *((char*)cArray.Get(1)));
	AssertChar(4, *((char*)cArray.Get(2)));
	cArray.Kill();


	cArray.Init(1);
	for (i = 0; i < 6; i++)
	{
		cArray.Add((char*)&i);
	}

	cArray.RemoveBatch(0, 2, 2, 1);

	AssertSize(2, cArray.NumElements());

	AssertChar(2, *((char*)cArray.Get(0)));
	AssertChar(5, *((char*)cArray.Get(1)));
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CompareArrayBlockKey(const void* pvLeft, const void* pvRight)
{
	uint16	uiLeft;
	uint16	uiRight;

	memcpy(&uiLeft, pvLeft, sizeof(uint16));
	memcpy(&uiRight, pvRight, sizeof(uint16));
	if (uiLeft < uiRight)
	{
		return -1;
	}
	else if (uiLeft > uiRight)
	{
		return 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class B, class S>
class CTestSearchArrayBlock : public B
{
public:
	bool Search(void* pvData, S iLeft, S iRight, DataCompare fCompare, S* piIndex)
	{
		return B::BinarySearch(pvData, iLeft, iRight, fCompare, piIndex);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class B, class S>
void TestArrayBlockFindInSorted(void)
{
	CTestSearchArrayBlock<B, S>	cArray;
	size						auiElementSizes[] = { 2, 3, 8, 13 };
	S							iSize;
	S							iCount;
	S							i;
	uint16						uiKey;
	char						acElement[16];
	S							iIndex;
	bool						bFound;
	S							iLeft;
	S							iRight;
	S							iExpected;

	for (iSize = 0; iSize < 4; iSize++)
	{
		for (iCount = 0; iCount <= 33; iCount++)
		{
			cArray.Init(auiElementSizes[iSize]);
			memset(acElement, 0, 16);
			for (i = 0; i < iCount; i++)
			{
				uiKey = (uint16)(i * 2 + 1);
				memcpy(acElement, &uiKey, sizeof(uint16));
				acElement[2] = (char)i;
				cArray.Add(acElement);
			}

			//Every present key (odd) is found at its index and every absent key (even) gives its insertion index.
			for (uiKey = 0; uiKey <= iCount * 2 + 1; uiKey++)
			{
				memcpy(acElement, &uiKey, sizeof(uint16));
				iIndex = 999;
				bFound = cArray.FindInSorted(acElement, CompareArrayBlockKey, &iIndex);
				AssertBool((uiKey & 1) && (uiKey < iCount * 2), bFound);
				AssertSize((size)(uiKey / 2), (size)iIndex);
			}

			//A search of part of the array only looks between its left and right indices.
			if (iCount >= 4)
			{
				iLeft = 1;
				iRight = iCount - 2;
				for (uiKey = 0; uiKey <= iCount * 2 + 1; uiKey++)
				{
					memcpy(acElement, &uiKey, sizeof(uint16));
					bFound = cArray.Search(acElement, iLeft, iRight, CompareArrayBlockKey, &iIndex);
					AssertBool((uiKey & 1) && ((S)(uiKey / 2) >= iLeft) && ((S)(uiKey / 2) <= iRight), bFound);
					iExpected = uiKey / 2;
					if (iExpected < iLeft)
					{
						iExpected = iLeft;
					}
					else if (iExpected > iRight + 1)
					{
						iExpected = iRight + 1;
					}
					AssertSize((size)iExpected, (size)iIndex);
				}
			}
			cArray.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// TakeFrom moves the elements without copying them, and leaves the
// source an empty array that can be added to and must be killed.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void TestArrayBlockTakeFrom(void)
{
	M		cSource;
	M		cDest;
	void*	pvData;

	cSource.Init(&gcSystemAllocator, sizeof(int32), 4);
	*(int32*)cSource.Add() = 11;
	*(int32*)cSource.Add() = 22;
	*(int32*)cSource.Add() = 33;
	pvData = cSource.GetData();

	cDest.TakeFrom(&cSource);
	AssertPointer(pvData, cDest.GetData());
	AssertTrue(cDest.NumElements() == 3);
	AssertTrue(cDest.ChunkSize() == 4);
	AssertInt((int32)22, *(int32*)cDest.Get(1));

	AssertNull(cSource.GetData());
	AssertTrue(cSource.IsEmpty());
	AssertTrue(cSource.ChunkSize() == 4);

	//Neither is tied to the other any more.
	*(int32*)cSource.Add() = 44;
	AssertTrue(cSource.NumElements() == 1);
	AssertInt((int32)44, *(int32*)cSource.Get(0));
	AssertTrue(cDest.NumElements() == 3);
	*(int32*)cDest.Add() = 55;
	AssertInt((int32)11, *(int32*)cDest.Get(0));
	AssertInt((int32)55, *(int32*)cDest.Get(3));

	cSource.Kill();
	cDest.Kill();

	//An empty source gives an empty array.
	cSource.Init(sizeof(int32));
	cDest.TakeFrom(&cSource);
	AssertTrue(cDest.IsEmpty());
	AssertNull(cDest.GetData());
	cSource.Kill();
	cDest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An array read from a file that ends inside its elements: Read fails and
// the array holds no memory (it kept what it had allocated for them).
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockReadCutShort(void)
{
	CArrayBlock		cArray;
	CArrayBlock		cRead;
	CMemoryFile*	pcWritten;
	CFileBasic		cWritten;
	CFileBasic		cCut;
	int32			i;

	cArray.Init(sizeof(int32));
	for (i = 0; i < 100; i++)
	{
		cArray.Add(&i);
	}
	pcWritten = MemoryFile();
	cWritten.Init(pcWritten);
	cWritten.Open(EFM_ReadWrite_Create);
	AssertTrue(cArray.Write(&cWritten));
	cWritten.Close();
	cArray.Kill();
	AssertTrue(pcWritten->GetBufferSize() > 100 * sizeof(int32));

	//Whole, it reads.
	cCut.Init(MemoryFile(pcWritten->GetBufferPointer(), pcWritten->GetBufferSize()));
	cCut.Open(EFM_Read);
	AssertTrue(cRead.Read(&cCut));
	AssertTrue(cRead.NumElements() == 100);
	AssertInt(99, *(int32*)cRead.Get(99));
	cRead.Kill();
	cCut.Close();
	cCut.Kill();

	//Without its last 40 bytes, it doesn't.
	cCut.Init(MemoryFile(pcWritten->GetBufferPointer(), pcWritten->GetBufferSize() - 40));
	cCut.Open(EFM_Read);
	AssertFalse(cRead.Read(&cCut));
	AssertNull(cRead.GetData());
	AssertTrue(cRead.NumElements() == 0);
	cRead.Kill();
	cCut.Close();
	cCut.Kill();

	cWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Several elements removed by their indices: in order, the rest stay as they
// were; not in order, the last ones fill the gaps.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockRemoveSeveral(void)
{
	CArrayBlock		cArray;
	size			auiRemove[] = { 0, 2, 5 };
	size			i;
	int				iOrder;

	for (iOrder = 0; iOrder < 2; iOrder++)
	{
		cArray.Init(1);
		for (i = 0; i < 6; i++)
		{
			*(char*)cArray.Add() = (char)i;
		}
		cArray.RemoveAt(auiRemove, 3, iOrder == 0);
		AssertSize(3, cArray.NumElements());
		if (iOrder == 0)
		{
			AssertChar(1, *(char*)cArray.Get(0));
			AssertChar(3, *(char*)cArray.Get(1));
			AssertChar(4, *(char*)cArray.Get(2));
		}
		else
		{
			AssertChar(3, *(char*)cArray.Get(0));
			AssertChar(1, *(char*)cArray.Get(1));
			AssertChar(4, *(char*)cArray.Get(2));
		}
		cArray.RemoveAt(auiRemove, 0, iOrder == 0);
		AssertSize(3, cArray.NumElements());
		cArray.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An element can't be inserted past the end, though the array has memory
// there.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockInsertPastEnd(void)
{
	CArrayBlock		cArray;
	uint16			uiData;
	size			uiNum;

	uiData = 7;
	cArray.Init(sizeof(uint16));
	AssertNull(cArray.InsertAt(1));
	AssertNull(cArray.InsertNumAt(2, 1));
	do
	{
		cArray.Add(&uiData);
		uiNum = cArray.NumElements();
	}
	while (cArray.AllocatedElements() < uiNum + 2);

	AssertNull(cArray.InsertAt(uiNum + 1));
	AssertNull(cArray.InsertAt(&uiData, uiNum + 1));
	AssertNull(cArray.InsertNumAt(3, uiNum + 1));
	AssertSize(uiNum, cArray.NumElements());

	AssertNotNull(cArray.InsertAt(&uiData, uiNum));
	AssertNotNull(cArray.InsertNumAt(3, uiNum + 1));
	AssertSize(uiNum + 4, cArray.NumElements());
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ints, and structs of them, are four bytes each in the file whatever an
// int is in memory, and so is their share of the header's element size.
// One too big for this target's int refuses the array.
//
//////////////////////////////////////////////////////////////////////////
struct STestArrayBlockInts
{
	int	aiValues[2];
	int	iName;
};


void TestArrayBlockInts(void)
{
	CArrayTemplate<STestArrayBlockInts>	asWritten;
	CArrayTemplate<STestArrayBlockInts>	asRead;
	STestArrayBlockInts*				psInts;
	CMemoryFile							cMemory;
	CFileBasic							cFile;
	int32								ai32[6];
	lsize								uiData;
	int									i;

	asWritten.Init();
	psInts = asWritten.Add();
	psInts->aiValues[0] = 32767;
	psInts->aiValues[1] = -32767 - 1;
	psInts->iName = -1;
	psInts = asWritten.Add();
	psInts->aiValues[0] = 0;
	psInts->aiValues[1] = 1;
	psInts->iName = 2;

	cMemory.Init();
	cFile.Init(&cMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(asWritten.WriteInts(&cFile));

	//The element size, the count and the chunk size are the three uint32s before the elements.
	uiData = cMemory.GetBufferSize() - sizeof(ai32);
	memcpy(ai32, RemapSinglePointer(cMemory.GetBufferPointer(), (ptrdiff_t)(uiData - 12)), 12);
	AssertTrue(ai32[0] == 12);
	AssertTrue(ai32[1] == 2);
	memcpy(ai32, RemapSinglePointer(cMemory.GetBufferPointer(), (ptrdiff_t)uiData), sizeof(ai32));
	AssertTrue(ai32[0] == 32767);
	AssertTrue(ai32[1] == -32767L - 1);
	AssertTrue(ai32[2] == -1);
	AssertTrue(ai32[3] == 0);
	AssertTrue(ai32[4] == 1);
	AssertTrue(ai32[5] == 2);

	cFile.Seek(0);
	AssertTrue(asRead.ReadInts(&cFile));
	AssertSize(2, asRead.NumElements());
	for (i = 0; i < 2; i++)
	{
		AssertInt(asWritten.Get(i)->aiValues[0], asRead.Get(i)->aiValues[0]);
		AssertInt(asWritten.Get(i)->aiValues[1], asRead.Get(i)->aiValues[1]);
		AssertInt(asWritten.Get(i)->iName, asRead.Get(i)->iName);
	}
	asRead.Kill();

	//A value only an int of four bytes holds.
	ai32[4] = 32768L;
	cFile.Seek((filePos)uiData);
	AssertTrue(cFile.WriteData(ai32, sizeof(ai32)));
	cFile.Seek(0);
	if (sizeof(int) == sizeof(int32))
	{
		AssertTrue(asRead.ReadInts(&cFile));
		AssertMemory(&ai32[4], &asRead.Get(1)->aiValues[1], sizeof(int32));
		asRead.Kill();
	}
	else
	{
		AssertFalse(asRead.ReadInts(&cFile));
	}
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
	asWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A batch of nothing, a range that starts past the end and a chunk size of 0
// change nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockNothingToDo(void)
{
	CArrayBlock		cArray;
	int32			i;
	bool			bSame;

	cArray.Init(sizeof(int32));
	for (i = 0; i < 6; i++)
	{
		cArray.Add(&i);
	}

	cArray.InsertBatch(1, 2, 0, 1);
	AssertSize(6, cArray.NumElements());
	cArray.InsertBatch(1, 0, 3, 1);
	AssertSize(6, cArray.NumElements());

	cArray.RemoveRange(8, 10);
	AssertSize(6, cArray.NumElements());
	cArray.RemoveRange(6, 7);
	AssertSize(6, cArray.NumElements());

	AssertFalse(cArray.SetChunkSize(0));
	AssertTrue(cArray.SetChunkSize(cArray.ChunkSize() * 2));

	bSame = true;
	for (i = 0; i < 6; i++)
	{
		bSame &= (*(int32*)cArray.Get((size)i) == i);
	}
	AssertTrue(bSame);

	cArray.RemoveRange(4, 10);
	AssertSize(4, cArray.NumElements());
	cArray.Kill();

	cArray._Init();
	AssertFalse(cArray.SetChunkSize(4));
}


//////////////////////////////////////////////////////////////////////////
//
// More elements than the count can hold are refused, the array left as it
// was.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void TestArrayBlockAddTooMany(void)
{
	M					cArray;
	int32				i;
	SLogConfig			sLogConfig;
	typename M::Count	uiMax;

	cArray.Init(sizeof(int32));
	for (i = 0; i < 3; i++)
	{
		cArray.Add(&i);
	}

	uiMax = M::SizePolicy::Max;
	sLogConfig = gcLogger.SetSilent();
	AssertTrue(cArray.AddNum(uiMax - 1) == M::SizePolicy::NotFound);
	AssertNull(cArray.InsertNumAt(uiMax - 1, 1));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cArray.NumElements() == 3);
	AssertInt(2, (int)*(int32*)cArray.Get(2));
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An array whose allocator or header can't be read is left empty, whatever was
// in its memory, and may be killed.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockReadNoHeader(void)
{
	CArrayBlock*	pcArray;
	CMemoryFile*	pcMemory;
	CFileBasic		cFile;

	pcArray = (CArrayBlock*)malloc(sizeof(CArrayBlock));
	pcMemory = MemoryFile();
	cFile.Init(pcMemory);
	cFile.Open(EFM_Write_Create);
	cFile.Close();

	memset((void*)pcArray, 0xaa, sizeof(CArrayBlock));
	cFile.Open(EFM_Read);
	AssertFalse(pcArray->Read(&cFile));
	cFile.Close();
	AssertTrue(pcArray->IsEmpty());
	AssertNull(pcArray->GetData());
	pcArray->Kill();

	cFile.Open(EFM_Write_Create);
	AssertTrue(WriteMallocator(&cFile, &gcSystemAllocator));
	cFile.Close();

	memset((void*)pcArray, 0xaa, sizeof(CArrayBlock));
	cFile.Open(EFM_Read);
	AssertFalse(pcArray->Read(&cFile));
	cFile.Close();
	AssertTrue(pcArray->IsEmpty());
	AssertNull(pcArray->GetData());
	pcArray->Kill();

	cFile.Kill();
	free(pcArray);
}


//////////////////////////////////////////////////////////////////////////
//
// A finalised array has room for its elements and no more, and can still be
// added to.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlockFinalise(void)
{
	CArrayBlock	cArray;
	int32		i;
	bool		bResult;

	cArray.Init(sizeof(int32));
	cArray.Finalise();
	AssertSize(0, cArray.AllocatedElements());
	for (i = 0; i < 37; i++)
	{
		cArray.Add(&i);
	}
	AssertTrue(cArray.AllocatedElements() > 37);
	cArray.Finalise();
	AssertSize(37, cArray.AllocatedElements());
	AssertSize(37, cArray.NumElements());
	cArray.Finalise();
	AssertSize(37, cArray.AllocatedElements());

	for (i = 37; i < 100; i++)
	{
		cArray.Add(&i);
	}
	cArray.RemoveAt(99);
	cArray.Finalise();
	AssertSize(99, cArray.AllocatedElements());
	bResult = true;
	for (i = 0; i < 99; i++)
	{
		bResult &= (*((int32*)cArray.Get((size)i)) == i);
	}
	AssertTrue(bResult);

	cArray.RemoveRange(0, 99);
	cArray.Finalise();
	AssertSize(0, cArray.AllocatedElements());
	i = 7;
	cArray.Add(&i);
	AssertInt(7, *((int32*)cArray.Get(0)));
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayBlock(void)
{
	BeginTests();
	MemoryInit();

	TestArrayBlockRemoveBatch();
	TestArrayBlockRemoveSeveral();
	TestArrayBlockInsertPastEnd();
	TestArrayBlockReadCutShort();
	TestArrayBlockInts();
	TestArrayBlockFindInSorted<CArrayBlock, size>();
	TestArrayBlockFindInSorted<CArrayLargeBlock, lsize>();
	TestArrayBlockTakeFrom<CArrayBlock>();
	TestArrayBlockTakeFrom<CArrayLargeBlock>();
	TestArrayBlockNothingToDo();
	TestArrayBlockAddTooMany<CArrayBlock>();
	TestArrayBlockAddTooMany<CArrayLargeBlock>();
	TestArrayBlockReadNoHeader();
	TestArrayBlockFinalise();

	MemoryKill();
	TestStatistics();
}

