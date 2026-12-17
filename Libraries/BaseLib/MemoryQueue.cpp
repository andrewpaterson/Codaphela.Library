#include "PointerFunctions.h"
#include "MemoryQueue.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryQueue::Init(void* pvMemory, lsize uiByteSize)
{
	CCircularMemoryList::Init(pvMemory, uiByteSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryQueue::Kill(void)
{
	CCircularMemoryList::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether uiNewSize bytes at pvCacheBasedNew overlap an element.  An
// element is only ever added after the tail, or at the cache's start when
// there is no room after it, and only taken from the head, so every element
// lies from the head to the tail's end: one span, or two when the tail is
// below the head (the head to the cache's end, and the cache's start to the
// tail's end).  The ends are enough; walking every element made each Push
// cost the queue's length, so a backlog grew a producer's time with its
// square (17,000 elements queued took 45,000 pushes from 30 ms to 10 s,
// under ASan).
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryQueue::FindOverlapping(SMemoryCacheDescriptor* pvCacheBasedNew, lsize uiNewSize)
{
	SMemoryCacheDescriptor*	psHead;
	SMemoryCacheDescriptor*	psTail;
	ptr						uiNewStart;
	ptr						uiNewEnd;		//Exclusive.
	ptr						uiHead;
	ptr						uiTailEnd;		//Exclusive.

	if (IsEmpty())
	{
		return false;
	}

	psHead = GetFirstDescriptor();
	psTail = GetLastDescriptor();
	uiNewStart = (ptr)pvCacheBasedNew;
	uiNewEnd = uiNewStart + uiNewSize;
	uiHead = (ptr)psHead;
	uiTailEnd = (ptr)psTail + miDescriptorSize + psTail->GetSize();
	if (uiHead <= (ptr)psTail)
	{
		return (uiNewStart < uiTailEnd) && (uiNewEnd > uiHead);
	}
	else
	{
		//Push puts the new element after the tail or at the cache's start, both below the head.
		return (uiNewEnd > uiHead) || ((uiNewStart < uiTailEnd) && (uiNewEnd > (ptr)mpvCache));
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMemoryQueue::Push(lsize uiDataSize)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	lsize						uiRemainingAfterLast;
	lsize						uiTotalSize;
	bool						bOverlaps;
	SMemoryCacheDescriptor*		psCacheBasedTail;

	uiTotalSize = uiDataSize + miDescriptorSize;
	if ((mpsDetail == NULL) || (uiTotalSize > mpsDetail->muiCacheSize))
	{
		return NULL;
	}

	uiRemainingAfterLast = RemainingAfterTail();
	if (!IsEmpty())
	{
		if (uiTotalSize <= uiRemainingAfterLast)
		{
			psCacheBasedTail = GetLastDescriptor();
			psCacheBasedDescriptor = (SMemoryCacheDescriptor*)RemapSinglePointer(psCacheBasedTail, miDescriptorSize + psCacheBasedTail->GetSize());
		}
		else
		{
			//Cycle back to the beginning of the cache.
			psCacheBasedDescriptor = (SMemoryCacheDescriptor*)mpvCache;
		}
		bOverlaps = FindOverlapping(psCacheBasedDescriptor, uiTotalSize);
		if (bOverlaps)
		{
			return NULL;
		}
		psCacheBasedDescriptor = InsertNext(psCacheBasedDescriptor);
	}
	else
	{
		psCacheBasedDescriptor = OneAllocation();
	}

	psCacheBasedDescriptor->SetSize(uiDataSize);
	return GetData(psCacheBasedDescriptor);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMemoryQueue::Peek(lsize* puiDataSize)
{
	void*						pv;
	SMemoryCacheDescriptor*		psCacheBasedHead;

	if (!IsEmpty())
	{
		psCacheBasedHead = GetFirstDescriptor();
		pv = GetData(psCacheBasedHead);
		SafeAssign(puiDataSize, psCacheBasedHead->GetSize());
		return pv;
	}
	else
	{
		SafeAssign(puiDataSize, 0);
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryQueue::Drop(void* pvCacheBasedHead)
{
	SMemoryCacheDescriptor*		psDescriptor;

	psDescriptor = GetDescriptorNoRemap(pvCacheBasedHead);
	if (IsFirst(psDescriptor))
	{
		Deallocate(psDescriptor);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryQueue::Pop(void)
{
	lsize	uiDataSize;
	void*	pvData;

	pvData = Peek(&uiDataSize);
	if (!pvData)
	{
		return false;
	}

	return Drop(pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryQueue::GetFirst(void)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetFirstDescriptor();
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryQueue::GetLast(void)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetLastDescriptor();
	pvData = GetData(psDesc);
	return pvData;
}

