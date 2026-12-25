#include <string.h>
#include "BaseLib/TrueMallocator.h"
#include "BaseLib/StdRandom.h"
#include "TestLib/Assert.h"


#define TEST_TRUE_MALLOCATOR_MEMORY		0x10000
#define TEST_TRUE_MALLOCATOR_ALLOCATIONS	200
#define TEST_TRUE_MALLOCATOR_LARGE_MEMORY	0x30000


uint8	gauiTestTrueMallocatorMemory[TEST_TRUE_MALLOCATOR_MEMORY];
uint8	gauiTestTrueMallocatorLargeMemory[TEST_TRUE_MALLOCATOR_LARGE_MEMORY];


//////////////////////////////////////////////////////////////////////////
//
// All of the memory is one free block to start with, and is again when everything is freed.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorInit(void)
{
	CTrueMallocator	cMallocator;
	lsize			uiLargest;

	AssertTrue(cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY));
	AssertTrue(cMallocator.IsValid());
	AssertSize(0, cMallocator.NumAllocations());
	AssertSize(0, cMallocator.AllocatedBytes());
	uiLargest = cMallocator.LargestFree();
	AssertTrue(uiLargest >= TEST_TRUE_MALLOCATOR_MEMORY - 4 * TRUE_MALLOCATOR_ALIGNMENT);
	AssertTrue(uiLargest < TEST_TRUE_MALLOCATOR_MEMORY);
	AssertTrue(cMallocator.Contains(&gauiTestTrueMallocatorMemory[100]));
	AssertFalse(cMallocator.Contains(&gauiTestTrueMallocatorMemory[TEST_TRUE_MALLOCATOR_MEMORY - 1]));
	cMallocator.Kill();

	AssertFalse(cMallocator.Init(gauiTestTrueMallocatorMemory, 8));
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Memory is aligned, doesn't overlap, keeps what is written to it and is all given back.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorMallocFree(void)
{
	CTrueMallocator	cMallocator;
	uint8*			apui[10];
	size			uiLargest;
	size			i;
	size			j;
	bool			bAligned;
	bool			bKept;

	cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY);
	uiLargest = cMallocator.LargestFree();

	bAligned = true;
	for (i = 0; i < 10; i++)
	{
		apui[i] = (uint8*)cMallocator.Malloc((lsize)i * 13);
		AssertNotNull(apui[i]);
		bAligned &= ((ptr)apui[i] & (TRUE_MALLOCATOR_ALIGNMENT - 1)) == 0;
		AssertTrue(cMallocator.Size(apui[i]) >= i * 13);
		memset(apui[i], (int)i, (lsize)i * 13);
	}
	AssertTrue(bAligned);
	AssertSize(10, cMallocator.NumAllocations());
	AssertTrue(cMallocator.IsValid());

	bKept = true;
	for (i = 0; i < 10; i++)
	{
		for (j = 0; j < i * 13; j++)
		{
			bKept &= apui[i][j] == i;
		}
	}
	AssertTrue(bKept);

	//Every other one, then the rest, so freed blocks are joined to free blocks on both sides.
	for (i = 0; i < 10; i += 2)
	{
		cMallocator.Free(apui[i]);
		AssertTrue(cMallocator.IsValid());
	}
	for (i = 1; i < 10; i += 2)
	{
		cMallocator.Free(apui[i]);
		AssertTrue(cMallocator.IsValid());
	}
	cMallocator.Free(NULL);
	AssertSize(0, cMallocator.NumAllocations());
	AssertSize(0, cMallocator.AllocatedBytes());
	AssertTrue(cMallocator.PeakBytes() >= 10 * TRUE_MALLOCATOR_MIN_BLOCK);
	AssertSize(uiLargest, cMallocator.LargestFree());

	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Memory runs out, and what doesn't fit (or is too big to ask for) is NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorFull(void)
{
	CTrueMallocator	cMallocator;
	void*			pv;
	void*			pvLast;
	size			uiCount;

	cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY);
	AssertNull(cMallocator.Malloc(TEST_TRUE_MALLOCATOR_MEMORY));
	AssertNull(cMallocator.Malloc((size)-1));
	AssertNull(cMallocator.Malloc((size)-1 - 4));
	AssertNull(cMallocator.Malloc(0x7FFFFFFF));
	AssertNotNull(cMallocator.Malloc(cMallocator.LargestFree()));
	AssertNull(cMallocator.Malloc(1));
	AssertTrue(cMallocator.IsValid());
	cMallocator.Kill();

	cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY);
	uiCount = 0;
	pvLast = NULL;
	for (;;)
	{
		pv = cMallocator.Malloc(100);
		if (!pv)
		{
			break;
		}
		pvLast = pv;
		uiCount++;
	}
	AssertTrue(uiCount > TEST_TRUE_MALLOCATOR_MEMORY / 160);
	AssertTrue(cMallocator.IsValid());
	cMallocator.Free(pvLast);
	AssertNotNull(cMallocator.Malloc(100));
	AssertTrue(cMallocator.IsValid());
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Realloc shrinks in place, grows in place into a free block after it, moves when it has to and keeps what was in
// the memory.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorRealloc(void)
{
	CTrueMallocator	cMallocator;
	uint8*			pui;
	uint8*			puiAfter;
	uint8*			puiMoved;
	uint8*			puiBlocker;
	size			i;
	bool			bKept;

	cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY);
	pui = (uint8*)cMallocator.Realloc(NULL, 100);
	AssertNotNull(pui);
	for (i = 0; i < 100; i++)
	{
		pui[i] = (uint8)i;
	}

	//Shrinking stays where it is.
	AssertPointer(pui, cMallocator.Realloc(pui, 40));
	AssertTrue(cMallocator.IsValid());

	//Growing into the free memory after it stays where it is too.
	AssertPointer(pui, cMallocator.Realloc(pui, 1000));
	AssertTrue(cMallocator.IsValid());
	bKept = true;
	for (i = 0; i < 40; i++)
	{
		bKept &= pui[i] == i;
	}
	AssertTrue(bKept);

	//With a used block after it, growing moves it.
	puiBlocker = (uint8*)cMallocator.Malloc(16);
	puiMoved = (uint8*)cMallocator.Realloc(pui, 2000);
	AssertNotNull(puiMoved);
	AssertFalse(puiMoved == pui);
	bKept = true;
	for (i = 0; i < 40; i++)
	{
		bKept &= puiMoved[i] == i;
	}
	AssertTrue(bKept);
	AssertSize(2, cMallocator.NumAllocations());
	AssertTrue(cMallocator.IsValid());

	//The block freed by the move is used again.
	puiAfter = (uint8*)cMallocator.Malloc(500);
	AssertPointer(pui, puiAfter);

	//Too big leaves the memory as it was.
	AssertNull(cMallocator.Realloc(puiMoved, TEST_TRUE_MALLOCATOR_MEMORY));
	AssertTrue(puiMoved[39] == 39);
	AssertNull(cMallocator.Realloc(puiMoved, (size)-1));

	cMallocator.Free(puiAfter);
	cMallocator.Free(puiBlocker);
	cMallocator.Free(puiMoved);
	AssertSize(0, cMallocator.NumAllocations());
	AssertTrue(cMallocator.IsValid());
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Random allocations, reallocations and frees keep the blocks consistent and the memory unchanged.  When everything
// is freed the memory is one block again.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorRandom(void)
{
	CTrueMallocator	cMallocator;
	CRandom			cRandom;
	uint8*			apui[TEST_TRUE_MALLOCATOR_ALLOCATIONS];
	size			auiSizes[TEST_TRUE_MALLOCATOR_ALLOCATIONS];
	size			uiLargest;
	size			uiSize;
	size			i;
	size			j;
	size			k;
	int				iAction;
	bool			bValid;
	bool			bKept;
	bool			bWritten;
	uint8*			pui;

	cMallocator.Init(gauiTestTrueMallocatorMemory, TEST_TRUE_MALLOCATOR_MEMORY);
	uiLargest = cMallocator.LargestFree();
	cRandom.Init(1234);
	for (i = 0; i < TEST_TRUE_MALLOCATOR_ALLOCATIONS; i++)
	{
		apui[i] = NULL;
		auiSizes[i] = 0;
	}

	bValid = true;
	bKept = true;
	for (k = 0; k < 3000; k++)
	{
		i = (size)cRandom.Next(0, TEST_TRUE_MALLOCATOR_ALLOCATIONS - 1);
		iAction = cRandom.Next(0, 2);
		uiSize = (size)cRandom.Next(0, (cRandom.Next(0, 9) == 0) ? 3000 : 200);
		if (apui[i])
		{
			for (j = 0; j < auiSizes[i]; j++)
			{
				bKept &= apui[i][j] == (uint8)(i + j);
			}
		}

		bWritten = false;
		if (!apui[i] || (iAction == 0))
		{
			cMallocator.Free(apui[i]);
			apui[i] = (uint8*)cMallocator.Malloc(uiSize);
			bWritten = apui[i] != NULL;
		}
		else if (iAction == 1)
		{
			pui = (uint8*)cMallocator.Realloc(apui[i], uiSize);
			if (pui)
			{
				apui[i] = pui;
				bWritten = true;
			}
		}
		else
		{
			cMallocator.Free(apui[i]);
			apui[i] = NULL;
		}

		if (bWritten)
		{
			for (j = 0; j < uiSize; j++)
			{
				apui[i][j] = (uint8)(i + j);
			}
		}
		auiSizes[i] = bWritten ? uiSize : (apui[i] ? auiSizes[i] : 0);
		if ((k % 50) == 0)
		{
			bValid &= cMallocator.IsValid();
		}
	}
	AssertTrue(bValid);
	AssertTrue(bKept);
	AssertTrue(cMallocator.IsValid());

	for (i = 0; i < TEST_TRUE_MALLOCATOR_ALLOCATIONS; i++)
	{
		cMallocator.Free(apui[i]);
	}
	AssertSize(0, cMallocator.NumAllocations());
	AssertSize(uiLargest, cMallocator.LargestFree());
	AssertTrue(cMallocator.IsValid());

	cRandom.Kill();
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Blocks and free space bigger than 64KB.  Sizes are lsize: with the W65C816's 16 bit size they wrapped and
// the heap overwrote itself.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorLarge(void)
{
	CTrueMallocator	cMallocator;
	uint8*			pui1;
	uint8*			pui2;
	uint8*			pui3;
	lsize			uiLargest;

	AssertTrue(cMallocator.Init(gauiTestTrueMallocatorLargeMemory, TEST_TRUE_MALLOCATOR_LARGE_MEMORY));
	uiLargest = cMallocator.LargestFree();
	AssertTrue(uiLargest > 0x20000);

	pui1 = (uint8*)cMallocator.Malloc(100000);
	AssertNotNull(pui1);
	AssertTrue(cMallocator.Size(pui1) >= 100000);
	memset(pui1, 0x5A, 100000);
	pui2 = (uint8*)cMallocator.Malloc(70000);
	AssertNotNull(pui2);
	memset(pui2, 0xA5, 70000);
	AssertTrue((pui2 >= pui1 + 100000) || (pui2 + 70000 <= pui1));
	AssertTrue(cMallocator.IsValid());
	AssertLSize(2, cMallocator.NumAllocations());
	AssertTrue(cMallocator.AllocatedBytes() >= 170000);
	AssertInt(0x5A, pui1[99999]);
	AssertInt(0xA5, pui2[69999]);

	//Too big for what is left.
	AssertNull(cMallocator.Malloc(100000));

	//Freeing the first gives back its 100000 bytes; growing the second keeps what it had.
	cMallocator.Free(pui1);
	AssertTrue(cMallocator.LargestFree() >= 100000);
	pui3 = (uint8*)cMallocator.Malloc(90000);
	AssertNotNull(pui3);
	cMallocator.Free(pui3);
	pui2 = (uint8*)cMallocator.Realloc(pui2, 90000);
	AssertNotNull(pui2);
	AssertInt(0xA5, pui2[0]);
	AssertInt(0xA5, pui2[69999]);
	AssertTrue(cMallocator.IsValid());

	cMallocator.Free(pui2);
	AssertLSize(0, cMallocator.NumAllocations());
	AssertLSize(0, cMallocator.AllocatedBytes());
	AssertTrue(cMallocator.PeakBytes() >= 170000);
	AssertLSize(uiLargest, cMallocator.LargestFree());
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// CTrueMallocator's Mapping and BlockSize, which are protected.
//
//////////////////////////////////////////////////////////////////////////
class CTestTrueMallocatorMapping : public CTrueMallocator
{
public:
	void	Map(lsize uiSize, int* piFirst, int* piSecond) { Mapping(uiSize, piFirst, piSecond); }
	lsize	Block(lsize uiBytes) { return BlockSize(uiBytes); }
};


//////////////////////////////////////////////////////////////////////////
//
// The free list Mapping should give a block of uiSize: its first level is
// the size's highest bit (from TRUE_MALLOCATOR_FIRST_SHIFT, below that the
// first level's list for each size) and its second the 4 bits below it,
// worked out the plain way.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrueMallocatorReferenceMapping(lsize uiSize, int* piFirst, int* piSecond)
{
	int		iHighest;

	if (uiSize < TRUE_MALLOCATOR_SMALL_BLOCK)
	{
		*piFirst = 0;
		*piSecond = (int)(uiSize >> TRUE_MALLOCATOR_ALIGNMENT_LOG2);
		return;
	}
	iHighest = 0;
	while ((uiSize >> iHighest) > 1)
	{
		iHighest++;
	}
	*piFirst = iHighest - TRUE_MALLOCATOR_FIRST_SHIFT + 1;
	*piSecond = (int)((uiSize >> (iHighest - TRUE_MALLOCATOR_SECOND_LOG2)) ^ TRUE_MALLOCATOR_SECOND_LEVELS);
}


//////////////////////////////////////////////////////////////////////////
//
// Mapping (which works in 16 bits, from the size's words) against the
// plain way: around every power of two up to the biggest block, around
// every sixteenth of each, and pseudo random sizes of every width.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorMapping(void)
{
	CTestTrueMallocatorMapping	cMallocator;
	lsize						uiSize;
	lsize						uiPower;
	uint32						uiRandom;
	int							iFirst;
	int							iSecond;
	int							iExpectedFirst;
	int							iExpectedSecond;
	int							iBit;
	int							iSixteenth;
	int							iDelta;
	int							iWrong;
	int							i;

	iWrong = 0;
	for (iBit = 0; (lsize)1 << iBit < TRUE_MALLOCATOR_MAX_SIZE; iBit++)
	{
		uiPower = (lsize)1 << iBit;
		for (iSixteenth = 0; iSixteenth < 16; iSixteenth++)
		{
			for (iDelta = -2; iDelta <= 2; iDelta++)
			{
				uiSize = uiPower + (uiPower / 16) * (lsize)iSixteenth + (lsize)iDelta;
				if ((uiSize == 0) || (uiSize >= TRUE_MALLOCATOR_MAX_SIZE))
				{
					continue;
				}
				cMallocator.Map(uiSize, &iFirst, &iSecond);
				TestTrueMallocatorReferenceMapping(uiSize, &iExpectedFirst, &iExpectedSecond);
				if ((iFirst != iExpectedFirst) || (iSecond != iExpectedSecond))
				{
					iWrong++;
				}
			}
		}
	}
	uiRandom = 12345;
	for (i = 0; i < 4000; i++)
	{
		uiRandom = uiRandom * 1103515245u + 12345u;
		uiSize = (lsize)((uiRandom >> 2) & 0x3FFFFFFF) >> ((uiRandom >> 27) & 31);
		if (uiSize == 0)
		{
			continue;
		}
		cMallocator.Map(uiSize, &iFirst, &iSecond);
		TestTrueMallocatorReferenceMapping(uiSize, &iExpectedFirst, &iExpectedSecond);
		if ((iFirst != iExpectedFirst) || (iSecond != iExpectedSecond))
		{
			iWrong++;
		}
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Memory is allocated from every region added, a region with something in it can't be taken away and one with nothing
// in it can, after which nothing comes from it.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorRegions(void)
{
	CTrueMallocator	cMallocator;
	uint8*			puiFirst;
	uint8*			puiSecond;
	void*			apv[TEST_TRUE_MALLOCATOR_ALLOCATIONS];
	size			uiHalf;
	size			uiCount;
	size			uiInFirst;
	size			uiInSecond;
	size			i;

	//Nothing to allocate from until a region is added.
	cMallocator.Init();
	AssertFalse(cMallocator.IsValid());
	AssertNull(cMallocator.Malloc(16));
	AssertFalse(cMallocator.AddRegion(gauiTestTrueMallocatorMemory, 8));

	uiHalf = TEST_TRUE_MALLOCATOR_MEMORY / 2;
	puiFirst = gauiTestTrueMallocatorMemory;
	puiSecond = &gauiTestTrueMallocatorMemory[uiHalf];
	AssertTrue(cMallocator.AddRegion(puiFirst, uiHalf));
	AssertTrue(cMallocator.IsValid());
	AssertTrue(cMallocator.IsRegionFree(puiFirst));
	AssertTrue(cMallocator.Contains(&puiFirst[100]));
	AssertFalse(cMallocator.Contains(&puiSecond[100]));

	AssertTrue(cMallocator.AddRegion(puiSecond, uiHalf));
	AssertTrue(cMallocator.IsValid());
	AssertTrue(cMallocator.Contains(&puiSecond[100]));

	//A block is never bigger than a region, though both together have room for it.
	AssertNull(cMallocator.Malloc(uiHalf));

	uiCount = 0;
	uiInFirst = 0;
	uiInSecond = 0;
	for (i = 0; i < TEST_TRUE_MALLOCATOR_ALLOCATIONS; i++)
	{
		apv[i] = cMallocator.Malloc(400);
		if (!apv[i])
		{
			break;
		}
		AssertTrue(cMallocator.Contains(apv[i]));
		if ((uint8*)apv[i] < puiSecond)
		{
			uiInFirst++;
		}
		else
		{
			uiInSecond++;
		}
		uiCount++;
	}
	AssertTrue(uiCount > TEST_TRUE_MALLOCATOR_MEMORY / 500);
	AssertTrue(uiCount < TEST_TRUE_MALLOCATOR_ALLOCATIONS);
	AssertTrue(uiInFirst > uiHalf / 500);
	AssertTrue(uiInSecond > uiHalf / 500);
	AssertSize(uiCount, cMallocator.NumAllocations());
	AssertTrue(cMallocator.IsValid());
	AssertFalse(cMallocator.IsRegionFree(puiFirst));
	AssertFalse(cMallocator.IsRegionFree(puiSecond));
	AssertFalse(cMallocator.RemoveRegion(puiSecond));
	AssertFalse(cMallocator.RemoveRegion(&puiSecond[TRUE_MALLOCATOR_ALIGNMENT * 8]));

	for (i = 0; i < uiCount; i++)
	{
		if ((uint8*)apv[i] >= puiSecond)
		{
			cMallocator.Free(apv[i]);
			apv[i] = NULL;
		}
	}
	AssertTrue(cMallocator.IsValid());
	AssertFalse(cMallocator.IsRegionFree(puiFirst));
	AssertTrue(cMallocator.IsRegionFree(puiSecond));
	AssertTrue(cMallocator.RemoveRegion(puiSecond));
	AssertFalse(cMallocator.RemoveRegion(puiSecond));
	AssertTrue(cMallocator.IsValid());
	AssertSize(uiInFirst, cMallocator.NumAllocations());
	AssertFalse(cMallocator.Contains(&puiSecond[100]));

	//The first region is full and the second is gone.
	AssertNull(cMallocator.Malloc(400));

	for (i = 0; i < uiCount; i++)
	{
		cMallocator.Free(apv[i]);
	}
	AssertTrue(cMallocator.IsValid());
	AssertSize(0, cMallocator.NumAllocations());
	AssertSize(0, cMallocator.AllocatedBytes());
	AssertTrue(cMallocator.RemoveRegion(puiFirst));
	AssertFalse(cMallocator.IsValid());
	AssertNull(cMallocator.Malloc(16));
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// True if pv's uiBytes are within one uiBoundary of addresses.
//
//////////////////////////////////////////////////////////////////////////
static bool TestTrueMallocatorIsWithin(void* pv, lsize uiBytes, lsize uiBoundary)
{
	lsize	uiFirst;
	lsize	uiLast;

	uiFirst = (lsize)pv;
	uiLast = uiFirst + uiBytes - 1;
	return (uiFirst & ~(uiBoundary - 1)) == (uiLast & ~(uiBoundary - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// MallocWithin's memory doesn't cross a boundary in a region that crosses
// many, what it leaves before a boundary can still be allocated, and it is
// all given back.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorWithin(void)
{
	CTrueMallocator	cMallocator;
	CRandom			cRandom;
	void*			apv[TEST_TRUE_MALLOCATOR_ALLOCATIONS];
	lsize			auiBytes[TEST_TRUE_MALLOCATOR_ALLOCATIONS];
	lsize			uiBoundary;
	lsize			uiBytes;
	lsize			uiLargest;
	size			uiCount;
	size			uiWithin;
	size			i;
	size			j;
	void*			pv;

	uiBoundary = 0x1000;
	AssertTrue(cMallocator.Init(gauiTestTrueMallocatorLargeMemory, TEST_TRUE_MALLOCATOR_LARGE_MEMORY));
	uiLargest = cMallocator.LargestFree();

	//More than a boundary can't be within one, and a boundary must be a power of two that a block fits in.
	AssertNull(cMallocator.MallocWithin(uiBoundary + 1, uiBoundary));
	AssertNull(cMallocator.MallocWithin(16, 0x1001));
	AssertNull(cMallocator.MallocWithin(16, TRUE_MALLOCATOR_ALIGNMENT));
	AssertNull(cMallocator.MallocWithin(16, 0));
	AssertSize(0, cMallocator.NumAllocations());

	//A whole boundary of bytes starts on one.
	pv = cMallocator.MallocWithin(uiBoundary, uiBoundary);
	AssertNotNull(pv);
	AssertSize(0, (lsize)pv & (uiBoundary - 1));
	AssertTrue(cMallocator.IsValid());
	cMallocator.Free(pv);
	AssertTrue(cMallocator.IsValid());
	AssertSize(uiLargest, cMallocator.LargestFree());

	//Mixed with Malloc's, which may cross: every one is where it was asked to be and keeps what is written to it.
	cRandom.Init(8944);
	uiCount = 0;
	uiWithin = 0;
	for (i = 0; i < TEST_TRUE_MALLOCATOR_ALLOCATIONS; i++)
	{
		uiBytes = 1 + (lsize)cRandom.Next(0, 0xBFF);
		if (i % 3 == 2)
		{
			apv[uiCount] = cMallocator.Malloc(uiBytes);
		}
		else
		{
			apv[uiCount] = cMallocator.MallocWithin(uiBytes, uiBoundary);
			if (apv[uiCount])
			{
				AssertTrue(TestTrueMallocatorIsWithin(apv[uiCount], uiBytes, uiBoundary));
				uiWithin++;
			}
		}
		if (!apv[uiCount])
		{
			continue;
		}
		AssertSize(0, (lsize)apv[uiCount] & (TRUE_MALLOCATOR_ALIGNMENT - 1));
		AssertTrue(cMallocator.Size(apv[uiCount]) >= uiBytes);
		memset(apv[uiCount], (int)(uiCount & 0xFF), uiBytes);
		auiBytes[uiCount] = uiBytes;
		uiCount++;

		//Every so often one from the middle goes back, so that free blocks are among the used.
		if ((i % 5 == 4) && (uiCount > 2))
		{
			j = uiCount / 2;
			cMallocator.Free(apv[j]);
			uiCount--;
			apv[j] = apv[uiCount];
			auiBytes[j] = auiBytes[uiCount];
			memset(apv[j], (int)(j & 0xFF), auiBytes[j]);
		}
	}
	AssertTrue(cMallocator.IsValid());
	AssertTrue(uiWithin > TEST_TRUE_MALLOCATOR_ALLOCATIONS / 4);
	AssertSize(uiCount, cMallocator.NumAllocations());
	for (i = 0; i < uiCount; i++)
	{
		for (j = 0; j < auiBytes[i]; j++)
		{
			if (((uint8*)apv[i])[j] != (uint8)(i & 0xFF))
			{
				break;
			}
		}
		AssertSize(auiBytes[i], j);
	}

	for (i = 0; i < uiCount; i++)
	{
		cMallocator.Free(apv[i]);
	}
	AssertTrue(cMallocator.IsValid());
	AssertSize(0, cMallocator.NumAllocations());
	AssertSize(0, cMallocator.AllocatedBytes());
	AssertSize(uiLargest, cMallocator.LargestFree());

	//Until nothing has a boundary's worth free: Malloc's blocks could still be had where they may cross.
	uiCount = 0;
	for (i = 0; i < TEST_TRUE_MALLOCATOR_ALLOCATIONS; i++)
	{
		apv[i] = cMallocator.MallocWithin(uiBoundary - 0x100, uiBoundary);
		if (!apv[i])
		{
			break;
		}
		AssertTrue(TestTrueMallocatorIsWithin(apv[i], uiBoundary - 0x100, uiBoundary));
		uiCount++;
	}
	AssertTrue(uiCount >= TEST_TRUE_MALLOCATOR_LARGE_MEMORY / uiBoundary - 2);
	AssertTrue(uiCount <= TEST_TRUE_MALLOCATOR_LARGE_MEMORY / uiBoundary + 1);
	AssertTrue(cMallocator.IsValid());
	for (i = 0; i < uiCount; i++)
	{
		cMallocator.Free(apv[i]);
	}
	AssertTrue(cMallocator.IsValid());
	AssertSize(uiLargest, cMallocator.LargestFree());
	cRandom.Kill();
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block may be all of TRUE_MALLOCATOR_MAX_SIZE, as LargestFree says of a region that big, and no more.
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocatorLargestBlock(void)
{
	CTestTrueMallocatorMapping	cMallocator;
	lsize						uiLargest;
	int							iFirst;
	int							iSecond;

	uiLargest = TRUE_MALLOCATOR_MAX_SIZE - TRUE_MALLOCATOR_HEADER;
	AssertLSize(TRUE_MALLOCATOR_MAX_SIZE, cMallocator.Block(uiLargest));
	AssertLSize(TRUE_MALLOCATOR_MAX_SIZE, cMallocator.Block(uiLargest - 1));
	AssertLSize(0, cMallocator.Block(uiLargest + 1));
	AssertLSize(0, cMallocator.Block(MAX_LSIZE));
	cMallocator.Map(TRUE_MALLOCATOR_MAX_SIZE, &iFirst, &iSecond);
	AssertTrue(iFirst < TRUE_MALLOCATOR_FIRST_LEVELS);
	AssertInt(0, iSecond);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTrueMallocator(void)
{
	BeginTests();

	TestTrueMallocatorInit();
	TestTrueMallocatorMapping();
	TestTrueMallocatorMallocFree();
	TestTrueMallocatorFull();
	TestTrueMallocatorRealloc();
	TestTrueMallocatorRandom();
	TestTrueMallocatorLarge();
	TestTrueMallocatorRegions();
	TestTrueMallocatorWithin();
	TestTrueMallocatorLargestBlock();

	TestStatistics();
}

