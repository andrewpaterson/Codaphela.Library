/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "Logger.h"
#include "DataMemory.h"
#include "IntegerHelper.h"


CMemoryFreeListParams gcDataMemoryFreeListParams;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::Init(void)
{
	Init(&gcDataMemoryFreeListParams);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::Init(CMemoryFreeListParams* pcFreeListParams)
{
	mcFreeLists.Init();
	mcLargeList.Init();
	mcOrder.Init();
	mcFreeListsByParams.Init();

	mpcFreeListParams = pcFreeListParams;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::Kill(void)
{
	CFreeList*	pcFreeList;

	mcOrder.Kill();

	pcFreeList = mcFreeLists.GetHead();
	while (pcFreeList)
	{
		pcFreeList->Kill();
		pcFreeList = mcFreeLists.GetNext(pcFreeList);
	}
	mcFreeLists.Kill();
	mcFreeListsByParams.Kill();

	mcLargeList.Kill();

	mpcFreeListParams = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::Compact(void)
{
	CFreeList*	pcFreeList;
	CFreeList*	pcNext;

	//Free the free lists that have no elements, and their unused nodes.
	pcFreeList = mcFreeLists.GetHead();
	while (pcFreeList)
	{
		pcNext = mcFreeLists.GetNext(pcFreeList);
		if (!pcFreeList->HasElements())
		{
			FreeFreeList(pcFreeList);
		}
		pcFreeList = pcNext;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::ReInit(void)
{
	CMemoryFreeListParams* pcFreeListParams;

	pcFreeListParams = mpcFreeListParams;

	Kill();
	Init(pcFreeListParams);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataMemory::Remove(void* pv)
{
	SDataMemoryAllocation*	psAlloc;
	CFreeList*				pcList;
	bool					bRemoved;

	psAlloc = DATA_MEMORY_GET_ALLOCATION(pv);
	if (psAlloc->uiSize <= mpcFreeListParams->GetMaxFreeListElementSize())
	{
		pcList = psAlloc->psFreeListNode->pcList;

		bRemoved = DeallocateInFreeList(pcList, psAlloc);
	}
	else
	{
		bRemoved = DeallocateInLargeList(psAlloc);
	}
	return bRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDataMemory::GetSize(void* pv)
{
	SDataMemoryAllocation*	psAlloc;

	psAlloc = DATA_MEMORY_GET_ALLOCATION(pv);
	return psAlloc->uiSize;
}


#ifdef _DEBUG
//////////////////////////////////////////////////////////////////////////
//
// Fills an element about to be freed, its header too but for its size,
// which the free list's callers may still read.
//
//////////////////////////////////////////////////////////////////////////
static void FillFreed(SDataMemoryAllocation* psAlloc)
{
	memset(RemapSinglePointer(psAlloc, sizeof(psAlloc->uiSize)), MEMORY_FREED_FILL, sizeof(*psAlloc) - sizeof(psAlloc->uiSize) + psAlloc->uiSize);
}
#endif // _DEBUG


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDataMemory::RemoveMultiple(CArrayVoidPtr* pav)
{
	size					i;
	void*					pv;
	SDataMemoryAllocation*	psAlloc;
	CFreeList*				pcList;
	SFNode*					psNode;
	size					uiNumElements;
	size					uiRemoved;

	pav->QuickSort();

	uiNumElements = pav->NumElements();
	i = 0;
	while (i < uiNumElements)
	{
		pv = pav->GetPtr(i);
		psAlloc = DATA_MEMORY_GET_ALLOCATION(pv);
		if (psAlloc->uiSize <= mpcFreeListParams->GetMaxFreeListElementSize())
		{
			psNode = psAlloc->psFreeListNode;
			pcList = psAlloc->psFreeListNode->pcList;

			uiRemoved = RemoveNode(pav, i, psAlloc, psNode, pcList);
			if (uiRemoved != 0)
			{
				i += uiRemoved;
			}
			else
			{
				uiRemoved = RemoveElements(pav, i, psNode, pcList);
				if (uiRemoved != 0)
				{
					i += uiRemoved;
				}
				else
				{
					gcLogger.Error2(__METHOD__, " Could not deallocate memory.", NULL);
					return i;
				}
			}
		}
		else
		{
			DeallocateInLargeList(psAlloc);
			i++;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDataMemory::RemoveNode(CArrayVoidPtr* pav, size i, SDataMemoryAllocation* psAlloc, SFNode* psNode, CFreeList* pcList)
{
#ifdef _DEBUG
	size					j;
#endif // _DEBUG
	void*					pvLast;
	SDataMemoryAllocation*	psPotentialLast;
	size					uiNodeElements;
	SDataMemoryAllocation*	psFirst;
	SDataMemoryAllocation*	psLast;
	size					uiNumElements;

	uiNumElements = pav->NumElements();
	psFirst = (SDataMemoryAllocation*)pcList->GetFirstNodeElement(psNode);
	if (psAlloc == psFirst)
	{
		psLast = (SDataMemoryAllocation*)pcList->GetLastNodeElement(psNode);

		if (psNode->bFull)
		{
			uiNodeElements = psNode->uiChunkSize;
		}
		else
		{
			uiNodeElements = pcList->NumNodeElements(psNode);
		}

		if ((i != 0) && (uiNodeElements != 0))
		{
			if (i + uiNodeElements - 1 < uiNumElements)
			{
				pvLast = pav->GetPtr(i + uiNodeElements - 1);
				psPotentialLast = DATA_MEMORY_GET_ALLOCATION(pvLast);

				if (psPotentialLast == psLast)
				{
#ifdef _DEBUG
					for (j = 0; j < uiNodeElements; j++)
					{
						FillFreed(DATA_MEMORY_GET_ALLOCATION(pav->GetPtr(i + j)));
					}
#endif // _DEBUG
					pcList->RemoveNode(psNode);
					return uiNodeElements;
				}
			}
		}
	}

	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CGeneralMemory's allocations have a header of their own.
size CDataMemory::RemoveElements(CArrayVoidPtr* pav, size i, SFNode* psNode, CFreeList* pcList)
{
	void*					pv;
	SDataMemoryAllocation*	psLast;
	size					uiCount;
	SDataMemoryAllocation*	psAlloc;
	size					uiNumElements;

	uiNumElements = pav->NumElements();

	psLast = (SDataMemoryAllocation*)pcList->GetLastNodeElement(psNode);

	uiCount = 0;
	pv = pav->GetPtr(i);
	psAlloc = DATA_MEMORY_GET_ALLOCATION(pv);

	while (psAlloc <= psLast)
	{
#ifdef _DEBUG
		FillFreed(psAlloc);
#endif // _DEBUG
		pcList->Remove(psNode, psAlloc);

		i++;
		uiCount++;
		if (i >= uiNumElements)
		{
			break;
		}
		pv = pav->GetPtr(i);
		psAlloc = DATA_MEMORY_GET_ALLOCATION(pv);
	}

	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDataMemory::Add(lsize uiSize)
{
	CFreeList*	pcFreeList;
	void*		pv;

	if (uiSize == 0)
	{
		return NULL;
	}
	if (uiSize <= mpcFreeListParams->GetMaxFreeListElementSize())
	{
		pcFreeList = GetOrAddFreeList(uiSize);
		if (pcFreeList == NULL)
		{
			return NULL;
		}
		pv = AllocateInFreeList(pcFreeList, uiSize);
		return pv;
	}
	else
	{
		pv = AllocateInLargeList(uiSize);
		return pv;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDataMemory::Grow(void* pvInitial, lsize uiSize)
{
	SDataMemoryAllocation*	psAlloc;
	CFreeList*				pcList;
	SMemoryFreeListParams*	psParams;
	void*					pvNew;

	psAlloc = DATA_MEMORY_GET_ALLOCATION(pvInitial);
	if (psAlloc->uiSize <= mpcFreeListParams->GetMaxFreeListElementSize())
	{
		psParams = mpcFreeListParams->GetFreeListParamsForSize(psAlloc->uiSize);
		if ((uiSize <= psParams->iMaxElementSize) && (uiSize >= psParams->iMinElementSize))
		{
			psAlloc->uiSize = uiSize;
			return pvInitial;
		}
		else
		{
			pcList = psAlloc->psFreeListNode->pcList;
			pvNew = Add(uiSize);
			if ((pvNew == NULL) && (uiSize != 0))
			{
				return NULL;
			}
			CopyAllocation(pvNew, pvInitial, uiSize, psAlloc->uiSize);
			DeallocateInFreeList(pcList, psAlloc);
			return pvNew;
		}
	}
	else
	{
		if (uiSize <= mpcFreeListParams->GetMaxFreeListElementSize())
		{
			pvNew = Add(uiSize);
			if ((pvNew == NULL) && (uiSize != 0))
			{
				return NULL;
			}
			CopyAllocation(pvNew, pvInitial, uiSize, psAlloc->uiSize);
			DeallocateInLargeList(psAlloc);
			return pvNew;
		}
		else
		{
			psAlloc = (SDataMemoryAllocation*)mcLargeList.Grow(psAlloc, uiSize + sizeof(SDataMemoryAllocation));
			if (psAlloc == NULL)
			{
				return NULL;
			}
			psAlloc->uiSize = uiSize;
			psAlloc->psFreeListNode = NULL;
			pvNew = RemapSinglePointer(psAlloc, sizeof(SDataMemoryAllocation));
			return pvNew;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::CopyAllocation(void* pvDest, void* pvSource, lsize uiDestSize, lsize uiSourceSize)
{
	lsize	uiSize;

	uiSize = (uiDestSize < uiSourceSize) ? uiDestSize : uiSourceSize;
	memcpy(pvDest, pvSource, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDataMemory::AllocateInFreeList(CFreeList* pcFreeList, size uiElementSize)
{
	SDataMemoryAllocation*	psMemoryAllocation;
	SFNode*					psNode;

	psMemoryAllocation = (SDataMemoryAllocation*)pcFreeList->Add(&psNode);
	if (psMemoryAllocation == NULL)
	{
		return NULL;
	}
	psMemoryAllocation->uiSize = uiElementSize;
	psMemoryAllocation->psFreeListNode = psNode;
	return RemapSinglePointer(psMemoryAllocation, sizeof(SDataMemoryAllocation));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataMemory::DeallocateInFreeList(CFreeList* pcFreeList, SDataMemoryAllocation* psAlloc)
{
	SFNode*			psFreeListNode;
	bool			bRemoved;

	psFreeListNode = psAlloc->psFreeListNode;

#ifdef _DEBUG
	FillFreed(psAlloc);
#endif // _DEBUG

	//Empty free lists are kept so allocating and freeing one element doesn't create and destroy a free list each time.  See Compact.
	bRemoved = pcFreeList->Remove(psFreeListNode, psAlloc);
	return bRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataMemory::FreeFreeList(CFreeList* pcFreeList)
{
	bool			bResult;
	SFreeListDesc	sDesc;
	size			iIndex;
	size			iStride;
	size			uiNumElements;

	uiNumElements = mcFreeListsByParams.NumElements();
	for (iIndex = 0; iIndex < uiNumElements; iIndex++)
	{
		if (*mcFreeListsByParams.Get(iIndex) == pcFreeList)
		{
			*mcFreeListsByParams.Get(iIndex) = NULL;
		}
	}

	iStride = pcFreeList->GetElementStride() - sizeof(SDataMemoryAllocation);
	sDesc.Init(iStride);
	bResult = mcOrder.FindInSorted(&sDesc, CompareFreeListDesc, &iIndex);
	if (bResult)
	{
		mcOrder.RemoveAt(iIndex);
	}
	pcFreeList->Kill();
	mcFreeLists.Remove(pcFreeList);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDataMemory::AllocateInLargeList(lsize uiSize)
{
	SDataMemoryAllocation*	psMemoryAllocation;

	psMemoryAllocation = (SDataMemoryAllocation*)mcLargeList.InsertAfterTail(uiSize + sizeof(SDataMemoryAllocation), DATA_MEMORY_ALIGNMENT, 0);
	if (psMemoryAllocation == NULL)
	{
		return NULL;
	}
	psMemoryAllocation->uiSize = uiSize;
	psMemoryAllocation->psFreeListNode = NULL;
	return RemapSinglePointer(psMemoryAllocation, sizeof(SDataMemoryAllocation));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataMemory::DeallocateInLargeList(SDataMemoryAllocation* psAlloc)
{
	mcLargeList.Remove(psAlloc);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFreeList* CDataMemory::GetOrAddFreeList(size iElementSize)
{
	SFreeListDesc			sDesc;
	bool					bResult;
	size					iIndex;
	SFreeListDesc*			psDesc;
	CFreeList*				pcList;
	SMemoryFreeListParams*	psParams;
	size					iStride;
	size					uiParamsIndex;
	CFreeList**				ppcList;

	psParams = mpcFreeListParams->GetFreeListParamsForSize(iElementSize);
	if (psParams == NULL)
	{
		gcLogger.Error2(__METHOD__, " No free list parameter for element size [", SizeToString(iElementSize), "].  Available parameter options [", SizeToString(mpcFreeListParams->NumParams()), "]." , NULL);
		return NULL;
	}

	uiParamsIndex = mpcFreeListParams->GetFreeListParamsIndexForSize(iElementSize);
	if (uiParamsIndex >= mcFreeListsByParams.NumElements())
	{
		mcFreeListsByParams.GrowToAtLeastNumElements(uiParamsIndex + 1, true, 0);
		if (uiParamsIndex >= mcFreeListsByParams.NumElements())
		{
			return NULL;
		}
	}
	ppcList = mcFreeListsByParams.Get(uiParamsIndex);
	if (*ppcList != NULL)
	{
		return *ppcList;
	}

	iStride = CalculateStride(psParams->iMaxElementSize, DATA_MEMORY_ALIGNMENT);

	sDesc.Init(iStride);
	bResult = mcOrder.FindInSorted(&sDesc, CompareFreeListDesc, &iIndex);
	if (bResult)
	{
		psDesc = mcOrder.Get(iIndex);
		pcList = psDesc->pcFreeList;
	}
	else
	{
		pcList = mcFreeLists.InsertAfterTail();
		if (pcList == NULL)
		{
			return NULL;
		}
		pcList->Init(psParams->iMaxListSize, DATA_MEMORY_ALIGNMENT);
		sDesc.pcFreeList = pcList;
		if (mcOrder.InsertAt(&sDesc, iIndex) == NULL)
		{
			pcList->Kill();
			mcFreeLists.Remove(pcList);
			return NULL;
		}
	}

	*ppcList = pcList;
	return pcList;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemory CDataMemory::StartIteration(SMemoryIterator* psIterator)
{
	void*		pvAllocation;
	SMemory		sResult;

	sResult.Init();
	pvAllocation = StartAllocations(psIterator);
	if (pvAllocation != NULL)
	{
		sResult.Set((SDataMemoryAllocation*)pvAllocation);
	}
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemory CDataMemory::Iterate(SMemoryIterator* psIterator)
{
	void*		pvAllocation;
	SMemory		sResult;

	sResult.Init();
	pvAllocation = IterateAllocations(psIterator);
	if (pvAllocation != NULL)
	{
		sResult.Set((SDataMemoryAllocation*)pvAllocation);
	}
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CDataMemory::GetTotalAllocatedMemory(void)
{
	SMemoryIterator		sIter;
	SMemory				sMem;
	uint64				ulliTotal;

	ulliTotal = 0;
	sMem = StartIteration(&sIter);
	while (sMem.bValid)
	{
		ulliTotal += sMem.uiSize;
		sMem = Iterate(&sIter);
	}

	return ulliTotal;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMemoryFreeListParams* CDataMemory::GetFreeListParams(void) const { return mpcFreeListParams; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataMemoryInit(void)
{
	gcDataMemoryFreeListParams.Init(sizeof(SDataMemoryAllocation), true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataMemoryKill(void)
{
	gcDataMemoryFreeListParams.Kill();
}


