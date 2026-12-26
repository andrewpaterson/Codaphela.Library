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
#ifndef __LINK_LIST_ALIGNED_H__
#define __LINK_LIST_ALIGNED_H__
#include "LinkedListBlock.h"


//Where an aligned element's allocation starts, and how it was aligned.
struct SAlignedData
{
	lsize	uiSize;
	void*	pvAlloc;  //This is the original allocation pointer.
	void*	pvAllocEnd;  //One past the allocation's last byte.
	uint8	iAlignment;
	int8	iOffset;
};


//An aligned element's size and alignment as CLinkedListBlockAligned writes it.
struct SAlignedDataDesc
{
	lsize	uiSize;
	uint8	iAlignment;
	int8	iOffset;

	void	Init(lsize uiSize, uint8 uiAlignment, int8 iOffset);
	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};


//A CLinkedListBlockAligned element's header: how it was aligned, then its link.
struct SLLAlignedNode
{
	SAlignedData	sAligned;
	SLLNode			sNode;
};


//A linked list of elements each allocated apart at a given alignment.
//Design page: Docs/libraries/baselib/collections.md
class CLinkedListBlockAligned : public CBaseLinkedListBlock
{
public:
	void				Init(void);
	void				Init(CMallocator* pcMalloc);
	void				Kill(void);

	void*				InsertAfterTail(lsize uiSize, uint16 uiAlignment, int16 iOffset);
	void*				InsertBeforeHead(lsize uiSize, uint16 uiAlignment, int16 iOffset);
	void*				InsertBeforeNode(void* pvPos, lsize uiSize, uint16 uiAlignment, int16 iOffset);
	void*				InsertAfterNode(void* pvPos, lsize uiSize, uint16 uiAlignment, int16 iOffset);
	void*				Add(lsize uiSize, uint16 uiAlignment);

	SLLAlignedNode*		AllocateDetached(lsize uiSize, uint16 uiAlignment, int16 iOffset);
	void				Remove(void* pvData);
	bool				SafeRemove(void* pvData);
	void				RemoveTail(void);
	void				FreeDetached(void* pvNodeData);
	void				FreeNode(SLLAlignedNode* psNode);
	void*				Grow(void* pvData, lsize uiNewSize);

	bool				Write(CFileWriter* pcFileWriter);
	bool				Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);

	SLLAlignedNode*		CalculateActualStart(void* pvMem, uint16 uiAlignment, int16 iOffset);
	SLLAlignedNode*		GetNode(void* pvMem);

	lsize				ByteSize(void);

protected:
	lsize				GetNodeSize(void* pvMem);

	bool				WriteHeader(CFileWriter* pcFileWriter);
	bool				WriteData(CFileWriter* pcFileWriter);
	bool				ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements);
	bool				ReadData(CFileReader* pcFileReader, size iNumElements);
};


#endif // __LINK_LIST_ALIGNED_H__

