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
#ifndef __FREE_LIST_H__
#define __FREE_LIST_H__
#include "IntegerHelper.h"
#include "LinkedListBlock.h"
#include "LinkedListTemplate.h"


#define FREE_LIST_MAGIC			0x7b
#define FREE_LIST_MAX_ALIGNMENT	128


class CFreeList;
//A free list's node: the header of a block of elements and their used bits.
struct SFNode
{
	uint8		bFull;
	int8		iOffset;
	uint32		uiUsed;			//Number of allocated elements in this node.
	size		uiChunkSize;
	CFreeList*	pcList;

	//Nodes with at least one unallocated element are linked so Add never searches full nodes.
	SFNode*		psNextNotFull;
	SFNode*		psPrevNotFull;
};


//What a free list is initialised with: element size, alignment and offset.
struct SFreeListParams
{
	uint8		uiAlignment;
	int8		iOffset;
	uint16		uiElementSize;
};


//Where a walk over a free list's used elements has got to.
struct SFreeListIterator
{
	SFNode*		psCurrent;  //Current FreeList node.
	size		iPosition;  //Element within this node.
};


//A pool of elements of one size, allocated in nodes and reused when freed.
//Facility: Memory kept from use to use
class CFreeList
{
protected:
	CLinkedListBlock	mcList;
	SFNode*				mpsUnused;
	SFNode*				mpsNotFullHead;
	size				muiNumElements;

	uint8				muiOffset;
	int8				miSuppliedOffset;
	uint8				muiAlignment;
	uint8				muiMagic;

	uint16				muiStride;
	uint16				muiElementSize;

	//Every node is a whole slab so the node holding an element is found by masking the element's address.  See GetSlabNode.
	bool				mbSlabs;

public:
	void		Init(size uiElementSize);
	void		Init(size uiElementSize, size uiAlignment);
	void		Init(size uiElementSize, size uiAlignment, int16 iOffset);
	void		Init(size uiElementSize, size uiAlignment, int16 iOffset, bool bSlabs);
	void		Kill(void);

	void*		Add(SFNode** ppsNode = NULL);
	void*		Add(void* pvData);
	bool		Remove(void* pvData);
	bool		Remove(SFNode* psNode, void* pvData);
	void*		Get(size iElement);
	void*		StartIteration(SFreeListIterator* psIterator);
	void*		Iterate(SFreeListIterator* psIterator);
	bool		RemoveDuringIteration(SFreeListIterator* psIterator);
	bool		Contains(void* pvData, bool bIsAllocated = true);
	size		NumElements(void) const;
	bool		HasElements(void) const;
	size		NumNodeElements(SFNode* psNode);
	size		NumNodes(void);
	size		GetElementSize(void) const;
	size		GetElementStride(void) const;
	size		GetNumAllocatedChunks(void);
	SFNode*		GetNode(size iNode);
	void*		GetElement(SFNode* psNode, size iPosition);
	uint8		GetOffset(void) const;
	uint8		GetAlignment(void) const;
	void*		GetBitArray(SFNode* psNode);
	SFNode*		FindNode(void* pvData, bool bIsAllocated = true);
	lsize		ByteSize(void);
	void*		GetFirstNodeElement(SFNode* psNode);
	void*		GetLastNodeElement(SFNode* psNode);
	void		RemoveNode(SFNode* psNode);
	void		GetParams(SFreeListParams* psParams);

	static SFNode*	GetSlabNode(void* pvData);

protected:
	SFNode*		AllocateNew(void);
	void		Deallocate(SFNode* psNode);
	void*		AllocateExisting(SFNode* psNode, size iPosition);
	void		LinkNotFull(SFNode* psNode);
	void		UnlinkNotFull(SFNode* psNode);
	size		FindFirstFreePosition(SFNode* psNode);
	bool		FindNextAllocatedElement(SFreeListIterator* psIterator);
	bool		FindPrevAllocatedElement(SFreeListIterator* psIterator);
	bool		RemoveExisiting(SFNode* psNode, size iPosition);
	lsize		CalculateStride(size uiElementSize);
	uint8		CalculateOffset(int16 iOffset);
	size		CalculateBitArraySize(size uiChunkSize);
	lsize		CalculateNodeSize(size uiChunkSize);
	size		CalculateSlabChunkSize(void);
	uint8		CalculateOffset(SFNode* psNode);
	void*		GetElementInNode(SFNode* psNode, size iPosition);
	bool		IsElementInNodeAllocated(SFNode* psNode, size iPosition);
	bool		RemoveExisiting(SFNode* psNode, void* pvData);
};


typedef CLinkedListTemplate<CFreeList> CLinkListFreeList;


#endif // __FREE_LIST_H__

