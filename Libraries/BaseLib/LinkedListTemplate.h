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
#ifndef __LINKED_LIST_TEMPLATE_H__
#define __LINKED_LIST_TEMPLATE_H__
#include "BaseLinkedListBlock.h"
#include "ConstructorCall.h"
#include "SystemAllocator.h"


//A linked list of Ms, each allocated apart, that stay where they are.
template<class M>
class CLinkedListTemplate : public CBaseLinkedListBlock, public CPostMalloc<M>
{
private:
	uint32	muiDataSize;

public:
	void			Init(void);
	void			Init(CMallocator* pcMalloc);
	void			Kill(void);

	M*				InsertAfterTail(void);
	M*				InsertBeforeHead(void);
	M*				InsertBeforeNode(M* psPos);
	M*				InsertAfterNode(M* psPos);
	M*				Add(void);

	M*				GetHead(void);
	M*				GetTail(void);
	M*				GetNext(M* pvData);
	M*				GetPrev(M* pvData);

	void			Remove(M* pvData);
	bool			SafeRemove(M* pvData);

	lsize			ByteSize(void);

	bool			Write(CFileWriter* pcFileWriter);
	bool			Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);

	void			InsertDetachedAfterTail(M* pvData);

protected:
	SLLNode*		AllocateDetached(void);
	SLLNode*		DataGetNode(M* pvData);

	bool			WriteHeader(CFileWriter* pcFileWriter);
	bool			WriteData(CFileWriter* pcFileWriter);
	bool			ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements);
	bool			ReadData(CFileReader* pcFileReader, size iNumElements);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CLinkedListTemplate<M>::Init(void)
{
	Init(&gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CLinkedListTemplate<M>::Init(CMallocator* pcMalloc)
{
	CBaseLinkedListBlock::Init(pcMalloc, sizeof(SLLNode));
	muiDataSize = sizeof(M);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CLinkedListTemplate<M>::Kill(void)
{
	CBaseLinkedListBlock::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::GetHead(void)
{
	return (M*)CBaseLinkedListBlock::GetHead();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::GetTail(void)
{
	return (M*)CBaseLinkedListBlock::GetTail();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::GetNext(M* pvData)
{
	return (M*)CBaseLinkedListBlock::GetNext(pvData);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::GetPrev(M* pvData)
{
	return (M*)CBaseLinkedListBlock::GetPrev(pvData);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CLinkedListTemplate<M>::Remove(M* pvData)
{
	CBaseLinkedListBlock::Remove(pvData);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CLinkedListTemplate<M>::SafeRemove(M* pvData)
{
	return CBaseLinkedListBlock::SafeRemove(pvData);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
lsize CLinkedListTemplate<M>::ByteSize(void)
{
	lsize	iSize;
	M*		pvNode;

	iSize = 0;

	pvNode = GetHead();
	while (pvNode)
	{
		iSize += muiNodeSize + muiDataSize;
		pvNode = GetNext(pvNode);
	}

	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::InsertAfterTail(void)
{
	SLLNode*	psNode;

	psNode = AllocateDetached();
	return (M*)CBaseLinkedListBlock::InsertDetachedAfterTail(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::Add(void)
{
	return InsertAfterTail();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::InsertBeforeHead(void)
{
	SLLNode* psNode;

	psNode = AllocateDetached();
	return (M*)CBaseLinkedListBlock::InsertDetachedBeforeHead(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::InsertBeforeNode(M* psPos)
{
	SLLNode*	psNode;
	SLLNode*	psNodePos;

	psNodePos = DataGetNode(psPos);
	psNode = AllocateDetached();
	return (M*)CBaseLinkedListBlock::InsertDetachedBeforeNode(psNode, psNodePos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CLinkedListTemplate<M>::InsertAfterNode(M* psPos)
{
	SLLNode*	psNode;
	SLLNode*	psNodePos;

	psNodePos = DataGetNode(psPos);
	psNode = AllocateDetached();
	return (M*)CBaseLinkedListBlock::InsertDetachedAfterNode(psNode, psNodePos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
SLLNode* CLinkedListTemplate<M>::AllocateDetached(void)
{
	return CBaseLinkedListBlock::AllocateDetached(muiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
SLLNode* CLinkedListTemplate<M>::DataGetNode(M* pvData)
{
	return (SLLNode*)CBaseLinkedListBlock::DataGetNode(pvData);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CLinkedListTemplate<M>::InsertDetachedAfterTail(M* pvData)
{
	SLLNode* psNode;

	psNode = DataGetNode(pvData);
	CBaseLinkedListBlock::InsertDetachedAfterTail(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CLinkedListBlock's: each calls its own header and data functions, and none of them is virtual.
template<class M>
bool CLinkedListTemplate<M>::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteMallocator(pcFileWriter, mpcMalloc);
	if (!bResult)
	{
		return false;
	}

	bResult = WriteHeader(pcFileWriter);
	if (!bResult)
	{
		return false;
	}

	bResult = WriteData(pcFileWriter);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CLinkedListTemplate<M>::WriteHeader(CFileWriter* pcFileWriter)
{
	SLinkedListTemplateDesc		sHeader;
	size						iNumElements;

	iNumElements = NumElements();
	sHeader.Init(iNumElements, LINKED_LIST_FILE_NODE_SIZE, muiDataSize);

	if (!sHeader.Write(pcFileWriter))
	{
		return false;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CLinkedListTemplate<M>::WriteData(CFileWriter* pcFileWriter)
{
	M*		pvData;

	pvData = GetHead();
	while (pvData)
	{
		if (!pcFileWriter->WriteData(pvData, muiDataSize))
		{
			return false;
		}

		pvData = GetNext(pvData);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CLinkedListBlock's: each calls its own header and data functions, and none of them is virtual.
template<class M>
bool CLinkedListTemplate<M>::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	//Do not call .Init() before Read().

	size			iNumElements;
	bool			bResult;
	CMallocator*	pcMalloc;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	bResult = ReadHeader(pcFileReader, pcMalloc, &iNumElements);
	if (!bResult)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	bResult = ReadData(pcFileReader, iNumElements);
	if (!bResult)
	{
		//A list that can't be read holds nothing: its caller, which mustn't Init it, can't know to Kill it.
		Kill();
		MallocLifeFailed(pcMallocLife);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CLinkedListTemplate<M>::ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements)
{
	SLinkedListTemplateDesc	sDesc;

	if (!sDesc.Read(pcFileReader))
	{
		return false;
	}

	if (LINKED_LIST_FILE_NODE_SIZE != sDesc.uiNodeSize)
	{
		return false;
	}
	if (sizeof(M) != sDesc.uiDataSize)
	{
		return false;
	}

	Init(pcMalloc);
	*piNumElements = sDesc.iNumElements;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CLinkedListTemplate<M>::ReadData(CFileReader* pcFileReader, size iNumElements)
{
	size	i;
	M*		pvData;

	for (i = 0; i < iNumElements; i++)
	{
		pvData = InsertAfterTail();
		if ((pvData == NULL) || !pcFileReader->ReadData(pvData, muiDataSize))
		{
			return false;
		}
	}
	return true;
}


#endif // __LINKED_LIST_TEMPLATE_H__

