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
#ifndef __BASE_LINKED_LIST_BLOCK_H__
#define __BASE_LINKED_LIST_BLOCK_H__
#include "DataMacro.h"
#include "FileIO.h"
#include "Malloc.h"
#include "LinkedList.h"


//The node sizes of a 32 bit build.  Files hold these rather than the sizes of the nodes in memory so a file is the
//same in 32 and 64 bit builds.
#define LINKED_LIST_FILE_NODE_SIZE			8	//sizeof(SLLNode)
#define LINKED_LIST_BLOCK_FILE_NODE_SIZE	12	//sizeof(SLLBlockNode)


//The count and node size a CLinkedListBlock writes before its elements.
struct SLinkedListBlockDesc
{
	size	iNumElements;
	size	uiNodeSize;

	void	Init(size iNumElements, size uiNodeSize);
	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};


//The header CLinkedListTemplate writes before its elements.
struct SLinkedListTemplateDesc
{
	size	iNumElements;
	size	uiNodeSize;
	lsize	uiDataSize;

	void	Init(size iNumElements, size uiNodeSize, lsize uiDataSize);
	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};


//A linked list that allocates each element with its node header in front.
class CBaseLinkedListBlock : public CMalloc
{
protected:
	CLinkedList		mcList;
	size			muiNodeSize;

public:
	void		Init(size uiNodeSize);
	void		Init(CMallocator* pcMalloc, size uiNodeSize);
	void		Kill(void);

	void*		InsertAfterTail(lsize uiDataSize);
	void*		InsertBeforeHead(lsize uiDataSize);
	void*		InsertBeforeNode(lsize uiDataSize, void* pvPos);
	void*		InsertAfterNode(lsize uiDataSize, void* pvPos);

	void*		GetHead(void);
	void*		GetTail(void);
	void*		GetNext(void* pvData);
	void*		GetPrev(void* pvData);

	void		RemoveTail(void);
	void		Remove(void* pvData);
	bool		SafeRemove(void* pvData);

	void		MoveToHead(void* pvData);
	void		MoveToTTail(void* pvData);

	void*		InsertDetachedAfterTail(SLLNode* psNode);
	void*		InsertDetachedBeforeHead(SLLNode* psNode);
	void*		InsertDetachedBeforeNode(SLLNode* psData, SLLNode* psPos);
	void*		InsertDetachedAfterNode(SLLNode* psData, SLLNode* psPos);

	void		Detach(SLLNode* psNodeHeader);
	void		Detach(void* pvData);

	void		FreeDetached(void* pvData);
	size		NumElements(void);

	void*		Get(size iNum);
	size		IndexOf(void* pvData);
	bool		IsInList(void* pvData);

	void		BubbleSort(DataCompare fCompare);
	void		InsertDetachedIntoSorted(DataCompare fCompare, void* pvData);

protected:
	SLLNode*	AllocateDetached(lsize uiDataSize);

	void		Swap(void* pvData1, void* pvData2);
	void*		NodeGetData(SLLNode* psNode);
	SLLNode*	DataGetNode(void* pvData);
};


#endif // __BASE_LINKED_LIST_BLOCK_H__

