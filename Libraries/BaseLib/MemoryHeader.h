#ifndef __MEMORY_HEADER_H__
#define __MEMORY_HEADER_H__
#include "FreeList.h"
#include "PointerRemapper.h"
#include "ArrayVoidPtr.h"
#include "ArrayTemplate.h"
#include "LinkedListBlockAligned.h"
#include "ArrayTemplatePtr.h"


//Debug builds fill a freed allocation with this byte: all of it but its header's uiSize, which comes first in each header.
#define MEMORY_FREED_FILL	0xef


//The header before each allocation of a data memory: its size and its node.
struct SDataMemoryAllocation
{
	lsize		uiSize;
	SFNode*		psFreeListNode;
};


//The header before each allocation of a general memory: size, number and label.
struct SGeneralMemoryAllocation
{
	lsize	uiSize;
	lsize	uiAllocCount;
	char	szDebug[4];
#ifndef BUILD_64
	uint32	uiUnused;	//Keeps the header a multiple of 8 bytes so 8 byte aligned elements have 8 byte aligned data.
#endif // BUILD_64
};


//An entry of a data memory's ordered list of free lists: a stride and its list.
struct SFreeListDesc
{
	CFreeList*	pcFreeList;
	size		iStride;

	void	Init(size iStride);
	void	Init(CFreeList* pcFreeList, int iStride);
};


//A general memory's free list entry: a stride, alignment and offset and its list.
struct SAlignedFreeListDesc : SFreeListDesc
{
	uint8	iAlignment;
	int8	iOffset;

	void	Init(size iStride, uint16 uiAlignment, int16 iOffset);
	void	Init(CFreeList* pcFreeList, int iStride, uint16 uiAlignment, int16 iOffset);
};


//Where a walk over a memory's allocations has got to.
struct SMemoryIterator
{
	bool				bInFreeLists;

	SFreeListIterator	sFreeListIterator;
	CFreeList*			pcFreeList;

	void*				pvLarge;
};


//One allocation as a walk over a memory returns it, or the end of the walk.
struct SMemory
{
	bool	bValid;
	void*	pvMem;
	lsize	uiAllocCount;
	lsize	uiSize;

	void	Init(void);
	void	Set(SGeneralMemoryAllocation* psAllocation);
	void	Set(SDataMemoryAllocation* psAllocation);
};


typedef CArrayTemplate<SFreeListDesc>	CArrayFreeListDesc;
typedef CArrayTemplate<SAlignedFreeListDesc>	CArrayFreeListAlignedDesc;
typedef CArrayTemplatePtr<CFreeList>				CArrayFreeListPtrs;

int CompareAlignedFreeListDesc(const void* pv1, const void* pv2);
int CompareFreeListDesc(const void* pv1, const void* pv2);


#endif // __MEMORY_HEADER_H__

