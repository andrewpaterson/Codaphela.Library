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
#ifndef __LINKED_LIST_BLOCK_H__
#define __LINKED_LIST_BLOCK_H__
#include "BaseLinkedListBlock.h"


//A CLinkedListBlock element's header: its links and its size.
struct SLLBlockNode : public SLLNode
{
	lsize	uiSize;
};


//A linked list of elements of any size, each allocated apart.
//Design page: Docs/libraries/baselib/collections.md
class CLinkedListBlock : public CBaseLinkedListBlock
{
public:
	void			Init(void);
	void			Init(CMallocator* pcMalloc);
	void			Kill(void);

	void*			Add(lsize uiDataSize);

	lsize			ByteSize(void);
	lsize			GetDataSize(void* pvData);

	bool			Write(CFileWriter* pcFileWriter);
	bool			Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);

	void			InsertDetachedAfterTail(void* pvData);
	void*			InsertAfterTail(lsize uiDataSize);
	void*			InsertBeforeHead(lsize uiDataSize);
	void*			InsertBeforeNode(lsize uiDataSize, void* pvPos);
	void*			InsertAfterNode(lsize uiDataSize, void* pvPos);

protected:
	lsize			GetNodeSize(void* pvData);
	SLLBlockNode*	AllocateDetached(lsize uiDataSize);
	SLLBlockNode*	DataGetNode(void *pvData);

	bool			WriteHeader(CFileWriter* pcFileWriter);
	bool			WriteData(CFileWriter* pcFileWriter);
	bool			ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements);
	bool			ReadData(CFileReader* pcFileReader, size iNumElements);
};


#endif // __LINKED_LIST_BLOCK_H__

