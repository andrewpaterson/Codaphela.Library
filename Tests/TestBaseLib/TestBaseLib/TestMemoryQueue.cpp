#include "BaseLib/MemoryQueue.h"
#include "BaseLib/StdRandom.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FillQueueElement(void* pvData, size uiSize, char c)
{
	if (pvData && uiSize > 1)
	{
		memset(pvData, c, uiSize - 1);
		((char*)pvData)[uiSize - 1] = '\0';
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertQueueElement(CMemoryQueue* pcQueue, void* pvData, size iDataSize, char cExpected)
{
	char*						szData;
	CChars						szExpected;


	AssertLSize(iDataSize, pcQueue->GetSize(pvData));

	szData = (char*)pvData;
	szExpected.Init();
	szExpected.Append(cExpected, iDataSize - 1);
	AssertString(szExpected.Text(), szData);
	szExpected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* PushElement(CMemoryQueue* pcQueue, size uiSize, char c)
{
	void*	pv;

	pv = pcQueue->Push(uiSize);
	FillQueueElement(pv, uiSize, c);
	return pv;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueuePush(void)
{
	CMemoryQueue	cQueue;
	void*			pvQueue;
	void*			pvTemp;
	void*			pvC;
	void*			pvE;
	void*			pvF;
	lsize			uiDataSize;
	void*			pv;
	char			c;

	pvQueue = malloc(128 + sizeof(SCircularMemoryList));
	cQueue.Init(pvQueue, 128 + sizeof(SCircularMemoryList));

	AssertLSize(0, cQueue.NumElements());

	PushElement(&cQueue, 24, 'A');
	PushElement(&cQueue, 20, 'B');
	AssertLSize(2, cQueue.NumElements());
	AssertLSize(44 + 2 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());

	pv = cQueue.Peek(&uiDataSize);
	AssertQueueElement(&cQueue, pv, 24, 'A');
	cQueue.Drop(pv);

	AssertLSize(1, cQueue.NumElements());

	pv = cQueue.Peek(&uiDataSize);
	AssertQueueElement(&cQueue, pv, 20, 'B');
	cQueue.Drop(pv);

	AssertTrue(cQueue.IsEmpty());
	Pass();

	PushElement(&cQueue, 32, 'A');
	PushElement(&cQueue, 32, 'B');
	AssertLSize(2, cQueue.NumElements());
	AssertLSize(64 + 2 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());

	pvC = PushElement(&cQueue, 32, 'C');
	AssertNull(pvC);
	AssertLSize(2, cQueue.NumElements());
	AssertLSize(64 + 2 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());
	Pass();

	cQueue.ValidateCache();

	//Zeros: Remap reads nothing of the new memory before it has written it.
	pvTemp = malloc(196 + 5 * sizeof(SMemoryCacheDescriptor));
	memset(pvTemp, 0, 196 + 5 * sizeof(SMemoryCacheDescriptor));
	cQueue.Remap(pvTemp, 196 + 5 * sizeof(SMemoryCacheDescriptor));
	free(pvQueue);
	pvQueue = pvTemp;

	cQueue.ValidateCache();

	pvC = PushElement(&cQueue, 32, 'C');
	AssertNotNull(pvC);
	AssertLSize(3, cQueue.NumElements());
	AssertLSize(96 + 3 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());
	Pass();

	PushElement(&cQueue, 32, 'D');
	pvE = PushElement(&cQueue, 32, 'E');
	AssertNotNull(pvE);
	AssertLSize(5, cQueue.NumElements());
	AssertLSize(160 + 5 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());
	Pass();

	pvF = PushElement(&cQueue, 32, 'F');
	AssertNull(pvF);
	AssertLSize(5, cQueue.NumElements());
	AssertLSize(160 + 5 * sizeof(SMemoryCacheDescriptor), cQueue.GetAllocatedSize());
	Pass();

	cQueue.ValidateCache();

	for (c = 'A'; c < 'F'; c++)
	{
		pv = cQueue.Peek(&uiDataSize);
		AssertQueueElement(&cQueue, pv, 32, c);
		cQueue.Drop(pv);

		cQueue.ValidateCache();
	}
	pv = cQueue.Peek(&uiDataSize);
	AssertNull(pv);

	AssertLSize(0, cQueue.NumElements());
	AssertLSize(0, cQueue.GetAllocatedSize());
	AssertNull(cQueue.GetFirst());
	AssertNull(cQueue.GetLast());

	cQueue.Kill();
	free(pvQueue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueuePeek(void)
{
	CMemoryQueue	cQueue;
	void*			pvQueue;
	char			c;
	void*			pv;
	lsize			uiDataSize;

	//128 bytes in a 32 bit build; room for three elements and their descriptors.
	pvQueue = malloc(92 + 3 * sizeof(SMemoryCacheDescriptor) + sizeof(SCircularMemoryList));
	cQueue.Init(pvQueue, 92 + 3 * sizeof(SMemoryCacheDescriptor) + sizeof(SCircularMemoryList));

	AssertLSize(0, cQueue.NumElements());

	PushElement(&cQueue, 28, 'A');
	PushElement(&cQueue, 20, 'B');

	for (c = 'C'; c <= 'Z'; c++)
	{
		PushElement(&cQueue, 20 + (c % 3) * 4, c);

		pv = cQueue.Peek(&uiDataSize);
		AssertQueueElement(&cQueue, pv, 20 + ((c-2) % 3) * 4, c-2);
		cQueue.Drop(pv);

		cQueue.ValidateCache();
	}

	AssertLSize(2, cQueue.NumElements());

	cQueue.Kill();
	free(pvQueue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueueRemap(void)
{
	CMemoryQueue	cQueue;
	void*			pvQueue;
	void*			pvA;
	char			c;
	size			uiQueueSize;
	void*			pv;
	int				iExpectedCount;
	size			uiExpectedAllocatedSize;
	int				i;
	size			uiElementSize;

	//Every element is 20 bytes plus its descriptor (32 bytes in a 32 bit build).
	uiElementSize = 20 + sizeof(SMemoryCacheDescriptor);

	pvQueue = malloc(8 KB);
	cQueue.Init(pvQueue, uiElementSize + sizeof(SCircularMemoryList));

	pvA = PushElement(&cQueue, 20, 'A');
	cQueue.Remap(pvQueue, (lsize)3 * uiElementSize + sizeof(SCircularMemoryList));
	AssertTrue(cQueue.ValidateCache());
	AssertLSize(1, cQueue.NumElements());

	PushElement(&cQueue, 20, 'B');
	AssertTrue(cQueue.ValidateCache());
	AssertLSize(2, cQueue.NumElements());

	cQueue.Remap(pvQueue, (lsize)4 * uiElementSize + sizeof(SCircularMemoryList));
	AssertTrue(cQueue.ValidateCache());
	AssertLSize(2, cQueue.NumElements());

	cQueue.Drop(pvA);
	PushElement(&cQueue, 20, 'C');
	cQueue.Remap(pvQueue, (lsize)5 * uiElementSize + sizeof(SCircularMemoryList));

	PushElement(&cQueue, 20, 'D');
	PushElement(&cQueue, 20, 'E');
	PushElement(&cQueue, 20, 'F');
	AssertLSize(5, cQueue.NumElements());
	Pass();

	cQueue.Remap(pvQueue, (lsize)8 * uiElementSize + sizeof(SCircularMemoryList));
	cQueue.ValidateCache();
	AssertLSize(5, cQueue.NumElements());
	AssertLSize(8 * uiElementSize, cQueue.GetCacheSize());
	AssertLSize(5 * uiElementSize, cQueue.GetAllocatedSize());

	iExpectedCount = 5;
	uiExpectedAllocatedSize = (lsize)5 * uiElementSize;
	c = 'F' + 1;
	uiQueueSize = (lsize)9 * uiElementSize;
	for (;;)
	{
		cQueue.Pop();
		if (!PushElement(&cQueue, 20, c))
		{
			break;
		}
		if (!PushElement(&cQueue, 20, c + 1))
		{
			break;
		}
		AssertTrue(cQueue.ValidateCache());
		uiExpectedAllocatedSize += uiElementSize;
		iExpectedCount++;

		cQueue.Remap(pvQueue, uiQueueSize + sizeof(SCircularMemoryList));
		AssertTrue(cQueue.ValidateCache());

		AssertLSize(iExpectedCount, cQueue.NumElements());
		AssertLSize(uiExpectedAllocatedSize, cQueue.GetAllocatedSize());

		c = c + 2;
		uiQueueSize += uiElementSize / 2;
	}

	AssertLSize(8 * uiElementSize + 7 * (uiElementSize / 2), cQueue.GetCacheSize());
	AssertLSize(11, cQueue.NumElements());

	for (i = 0; i < 11; i++)
	{
		pv = cQueue.Peek(NULL);
		AssertQueueElement(&cQueue, pv, 20, 'I' + (char)i);
		cQueue.Drop(pv);

		AssertTrue(cQueue.ValidateCache());
	}

	pv = cQueue.Peek(NULL);
	AssertNull(pv);

	cQueue.Kill();
	free(pvQueue);
}


//////////////////////////////////////////////////////////////////////////
//
// Element iElement of a test's queue: its size and the character filling it.
//
//////////////////////////////////////////////////////////////////////////
size TestMemoryQueueElementSize(int iElement)
{
	return (size)(2 + ((size)iElement * 37) % 40);
}
char TestMemoryQueueElementChar(int iElement)
{
	return (char)('A' + iElement % 26);
}


//////////////////////////////////////////////////////////////////////////
//
// Pops the head, which should be element iElement as PushElement filled it.
// Checked byte by byte, not with an assert a byte: the 65 suites run this.
//
//////////////////////////////////////////////////////////////////////////
bool TestMemoryQueuePopElement(CMemoryQueue* pcQueue, int iElement)
{
	char*	szData;
	size	uiSize;
	char	c;
	size	i;
	bool	bGood;

	szData = (char*)pcQueue->Peek(NULL);
	if (szData == NULL)
	{
		return false;
	}
	uiSize = TestMemoryQueueElementSize(iElement);
	c = TestMemoryQueueElementChar(iElement);
	bGood = (pcQueue->GetSize(szData) == uiSize) && (szData[uiSize - 1] == '\0');
	for (i = 0; bGood && (i < uiSize - 1); i++)
	{
		bGood = (szData[i] == c);
	}
	pcQueue->Drop(szData);
	return bGood;
}


//////////////////////////////////////////////////////////////////////////
//
// FindOverlapping beside a walk of every element, as it was.
//
//////////////////////////////////////////////////////////////////////////
class CTestMemoryQueue : public CMemoryQueue
{
public:
	bool Overlapping(lsize uiOffset, lsize uiNewSize)
	{
		return FindOverlapping((SMemoryCacheDescriptor*)((uint8*)mpvCache + uiOffset), uiNewSize);
	}

	bool OverlappingWalked(lsize uiOffset, lsize uiNewSize)
	{
		SMemoryCacheDescriptor*	psNew;
		SMemoryCacheDescriptor*	psNext;

		if (IsEmpty())
		{
			return false;
		}
		psNew = (SMemoryCacheDescriptor*)((uint8*)mpvCache + uiOffset);
		psNext = GetFirstDescriptor();
		do
		{
			if (Overlaps(psNew, uiNewSize, psNext))
			{
				return true;
			}
			psNext = GetNextDescriptor(psNext);
		}
		while (!IsFirst(psNext));
		return false;
	}

	bool IsWrapped(void)
	{
		return !IsEmpty() && (GetLastDescriptor() < GetFirstDescriptor());
	}

	//Where Push may put an element: anywhere when the elements don't wrap, else below the head.
	lsize LastPushOffset(void)
	{
		if (IsWrapped())
		{
			return (lsize)((uint8*)GetFirstDescriptor() - (uint8*)mpvCache);
		}
		return GetCacheSize();
	}

	//The probes whose answers differ.
	size CompareOverlapping(void)
	{
		lsize	uiOffset;
		lsize	uiLast;
		lsize	uiNewSize;
		size	uiDiffer;

		uiDiffer = 0;
		uiLast = LastPushOffset();
		for (uiOffset = 0; uiOffset <= uiLast; uiOffset += 12)
		{
			for (uiNewSize = GetDescriptorSize() + 1; uiOffset + uiNewSize <= GetCacheSize(); uiNewSize += 20)
			{
				if (Overlapping(uiOffset, uiNewSize) != OverlappingWalked(uiOffset, uiNewSize))
				{
					uiDiffer++;
				}
			}
		}
		return uiDiffer;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Random pushes and pops, with the cache grown now and then (Remap in the
// same memory, as CSharedMemoryQueue grows it): after every fourth one, the
// places Push could put an element (a sample of them, as the 65 suites run
// this too) overlap as walking every element says, and the elements come out
// as they went in.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueueOverlapping(void)
{
	CTestMemoryQueue	cQueue;
	void*				pvQueue;
	CRandom				cRandom;
	int					iStep;
	int					iFirst;
	int					iNext;
	size				uiCacheSize;
	size				uiDiffer;
	int					iWrapped;
	int					iFull;
	size				uiSize;
	int					iBad;

	uiCacheSize = 6 * (sizeof(SMemoryCacheDescriptor) + 24);
	pvQueue = malloc(4 KB);
	cQueue.Init(pvQueue, uiCacheSize + sizeof(SCircularMemoryList));
	cRandom.Init(41);

	iFirst = 0;
	iNext = 0;
	uiDiffer = 0;
	iWrapped = 0;
	iFull = 0;
	iBad = 0;
	for (iStep = 0; iStep < 400; iStep++)
	{
		if ((iStep % 100 == 99) && (uiCacheSize + 64 + sizeof(SCircularMemoryList) <= 4 KB))
		{
			uiCacheSize += 64;
			cQueue.Remap(pvQueue, uiCacheSize + sizeof(SCircularMemoryList));
		}
		else if ((iFirst == iNext) || (cRandom.Next(0, 9) < 6))
		{
			uiSize = TestMemoryQueueElementSize(iNext);
			if (PushElement(&cQueue, uiSize, TestMemoryQueueElementChar(iNext)))
			{
				iNext++;
			}
			else
			{
				iFull++;
			}
		}
		else
		{
			if (!TestMemoryQueuePopElement(&cQueue, iFirst))
			{
				iBad++;
			}
			iFirst++;
		}

		if (!cQueue.ValidateCache() || (cQueue.NumElements() != (lsize)(iNext - iFirst)))
		{
			iBad++;
		}
		if (cQueue.IsWrapped())
		{
			iWrapped++;
		}
		if (iStep % 4 == 0)
		{
			uiDiffer += cQueue.CompareOverlapping();
		}
	}
	AssertInt(0, iBad);
	AssertSize(0, uiDiffer);
	AssertTrue(iWrapped > 20);
	AssertTrue(iFull > 20);

	cRandom.Kill();
	cQueue.Kill();
	free(pvQueue);
}


//////////////////////////////////////////////////////////////////////////
//
// A backlog of four hundred elements: pushed three for each popped, the cache
// grown when one won't fit (as CSharedMemoryQueue does), then all popped.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueueBacklog(void)
{
	CMemoryQueue	cQueue;
	void*			pvQueue;
	size			uiCacheSize;
	int				iFirst;
	int				iNext;
	int				iGrows;
	size			uiSize;
	int				iBad;

	uiCacheSize = 512;
	pvQueue = malloc(24 KB);
	cQueue.Init(pvQueue, uiCacheSize + sizeof(SCircularMemoryList));

	iFirst = 0;
	iGrows = 0;
	iBad = 0;
	for (iNext = 0; iNext < 600;)
	{
		uiSize = TestMemoryQueueElementSize(iNext);
		if (PushElement(&cQueue, uiSize, TestMemoryQueueElementChar(iNext)))
		{
			iNext++;
			if (iNext % 3 == 0)
			{
				if (!TestMemoryQueuePopElement(&cQueue, iFirst))
				{
					iBad++;
				}
				iFirst++;
			}
		}
		else
		{
			uiCacheSize += 512;
			if (uiCacheSize + sizeof(SCircularMemoryList) > 24 KB)
			{
				break;
			}
			cQueue.Remap(pvQueue, uiCacheSize + sizeof(SCircularMemoryList));
			iGrows++;
		}
	}
	AssertInt(600, iNext);
	AssertTrue(cQueue.ValidateCache());
	AssertLSize(400, cQueue.NumElements());
	AssertTrue(iGrows > 10);

	for (; iFirst < iNext; iFirst++)
	{
		if (!TestMemoryQueuePopElement(&cQueue, iFirst))
		{
			iBad++;
		}
	}
	AssertInt(0, iBad);
	AssertTrue(cQueue.IsEmpty());

	cQueue.Kill();
	free(pvQueue);
}


//////////////////////////////////////////////////////////////////////////
//
// A queue with no block holds nothing, and dropping nothing from it does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueueNoBlock(void)
{
	CMemoryQueue	cQueue;
	lsize			uiSize;

	cQueue.Init(NULL, 0);
	AssertNull(cQueue.Push(1));
	AssertNull(cQueue.Peek(&uiSize));
	AssertLSize(0, uiSize);
	AssertFalse(cQueue.Pop());
	AssertTrue(cQueue.Drop(NULL));
	cQueue.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryQueue(void)
{
	BeginTests();

	TestMemoryQueuePush();
	TestMemoryQueuePeek();
	TestMemoryQueueRemap();
	TestMemoryQueueOverlapping();
	TestMemoryQueueBacklog();
	TestMemoryQueueNoBlock();

	TestStatistics();
}

