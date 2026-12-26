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
#include "IntegerHelper.h"
#include "SystemAllocator.h"
#include "GlobalMemory.h"
#include "Memory32.h"
#include "LinkedListBlockAligned.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::Init(void)
{
	CBaseLinkedListBlock::Init(sizeof(SLLNode));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::Init(CMallocator* pcMalloc)
{
	CBaseLinkedListBlock::Init(pcMalloc, sizeof(SLLNode));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::Kill(void)
{
	SLLAlignedNode*		psNode;
	SLLAlignedNode*		psNode2;
	void*				pvData;

	pvData = HeaderGetData<SLLNode, void>((SLLNode*)mcList.GetHead());  //Yes this is the correct macro.
	psNode = DataGetHeader<SLLAlignedNode, void>(pvData);
	while (psNode)
	{
		pvData = HeaderGetData<SLLNode, void>((SLLNode*)psNode->sNode.psNext);  //Yes this is the correct macro.
		psNode2 = DataGetHeader<SLLAlignedNode, void>(pvData);
		FreeNode(psNode);
		psNode = psNode2;
	}
	mcList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::FreeNode(SLLAlignedNode* psNode)
{
	Free(psNode->sAligned.pvAlloc);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::InsertAfterTail(lsize uiSize, uint16 uiAlignment, int16 iOffset)
{
	SLLAlignedNode*	psNode;

	psNode = AllocateDetached(uiSize, uiAlignment, iOffset);
	if (psNode == NULL)
	{
		return NULL;
	}
	return CBaseLinkedListBlock::InsertDetachedAfterTail(&psNode->sNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::InsertBeforeHead(lsize uiSize, uint16 uiAlignment, int16 iOffset)
{
	SLLAlignedNode* psNode;

	psNode = AllocateDetached(uiSize, uiAlignment, iOffset);
	if (psNode == NULL)
	{
		return NULL;
	}
	return CBaseLinkedListBlock::InsertDetachedBeforeHead(&psNode->sNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::InsertBeforeNode(void* pvPos, lsize uiSize, uint16 uiAlignment, int16 iOffset)
{
	SLLAlignedNode*	psNode;
	SLLAlignedNode*	psNodePos;

	psNode = AllocateDetached(uiSize, uiAlignment, iOffset);
	if (psNode == NULL)
	{
		return NULL;
	}
	psNodePos = DataGetHeader<SLLAlignedNode, void>(pvPos);
	return CBaseLinkedListBlock::InsertDetachedBeforeNode(&psNode->sNode, psNodePos ? &psNodePos->sNode : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::InsertAfterNode(void* pvPos, lsize uiSize, uint16 uiAlignment, int16 iOffset)
{
	SLLAlignedNode*	psNode;
	SLLAlignedNode*	psNodePos;

	psNode = AllocateDetached(uiSize, uiAlignment, iOffset);
	if (psNode == NULL)
	{
		return NULL;
	}
	psNodePos = DataGetHeader<SLLAlignedNode, void>(pvPos);
	return CBaseLinkedListBlock::InsertDetachedAfterNode(&psNode->sNode, psNodePos ? &psNodePos->sNode : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLLAlignedNode* CLinkedListBlockAligned::AllocateDetached(lsize uiSize, uint16 uiAlignment, int16 iOffset)
{
	void*				pvMem;
	lsize				iTotalSize;
	SLLAlignedNode*		psNode;
	uint8				iCaclulatedOffset;

	if ((iOffset < -128) || (iOffset > 127))
	{
		return NULL;
	}
	if ((uiAlignment == 0) || (uiAlignment > 255))
	{
		return NULL;
	}

	iCaclulatedOffset = ::CalculateOffset((int16)(iOffset - (int16)sizeof(SLLAlignedNode)), uiAlignment);
	iTotalSize = uiSize + sizeof(SLLAlignedNode) + uiAlignment - 1;

	pvMem = Malloc(iTotalSize);
	if (pvMem != NULL)
	{
		psNode = CalculateActualStart(pvMem, uiAlignment, iCaclulatedOffset);
		psNode->sAligned.iAlignment = (uint8)uiAlignment;
		psNode->sAligned.iOffset = (int8)iOffset;
		psNode->sAligned.uiSize = uiSize;
		psNode->sAligned.pvAlloc = pvMem;
		psNode->sAligned.pvAllocEnd = RemapSinglePointer(pvMem, iTotalSize);
		psNode->sNode.psNext = NULL;
		psNode->sNode.psPrev = NULL;

		return psNode;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::Add(lsize uiSize, uint16 uiAlignment)
{
	return InsertAfterTail(uiSize, uiAlignment, 0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CLinkedListBlock's: each asks its own kind of node its size, and none of it is virtual.
lsize CLinkedListBlockAligned::ByteSize(void)
{
	lsize	iSize;
	void*	pvNode;

	iSize = 0;

	pvNode = GetHead();
	while (pvNode)
	{
		iSize += GetNodeSize(pvNode);
		pvNode = GetNext(pvNode);
	}

	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CLinkedListBlockAligned::GetNodeSize(void* pvMem)
{
	SLLAlignedNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<SLLAlignedNode, void>(pvMem);
	return (lsize)((ptr)psNodeHeader->sAligned.pvAllocEnd - (ptr)psNodeHeader->sAligned.pvAlloc);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SLLAlignedNode* CLinkedListBlockAligned::CalculateActualStart(void* pvMem, uint16 uiAlignment, int16 iOffset)
{
	ptr		iStart;
	size	iByteDiff;
	size	iActualOffset;

	iStart = (ptr)pvMem;

	iByteDiff = iStart % uiAlignment;
	if (iByteDiff == 0)
	{
		return (SLLAlignedNode*)(iStart + iOffset);
	}
	else
	{
		iActualOffset = ((uiAlignment - iByteDiff) + iOffset) % uiAlignment;
		return (SLLAlignedNode*)(iStart + iActualOffset);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLLAlignedNode* CLinkedListBlockAligned::GetNode(void* pvMem)
{
	if (pvMem)
	{
		return (SLLAlignedNode*)((uint8*)pvMem - sizeof(SLLAlignedNode));
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::Remove(void* pvData)
{
	Detach(pvData);
	FreeDetached(pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLinkedListBlockAligned::SafeRemove(void* pvData)
{
	if (IsInList(pvData))
	{
		Remove(pvData);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::RemoveTail(void)
{
	void*	pvTail;

	pvTail = GetTail();
	if (pvTail)
	{
		Remove(pvTail);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlockAligned::FreeDetached(void* pvData)
{
	SLLAlignedNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<SLLAlignedNode, void>(pvData);
	if (psNodeHeader)
	{
		FreeNode(psNodeHeader);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlockAligned::Grow(void* pvData, lsize uiNewSize)
{
	SLLAlignedNode*		psNodeHeader;
	void*				pvNew;
	lsize				uiSize;

	psNodeHeader = DataGetHeader<SLLAlignedNode, void>(pvData);

	if (uiNewSize == 0)
	{
		Remove(pvData);
		return NULL;
	}

	//What the allocation has room for: pvData and a size too large to be had can come past the end of the addresses.
	if ((lsize)((ptr)psNodeHeader->sAligned.pvAllocEnd - (ptr)pvData) >= uiNewSize)
	{
		psNodeHeader->sAligned.uiSize = uiNewSize;
		return pvData;
	}
	else
	{
		pvNew = InsertAfterNode(pvData, uiNewSize, psNodeHeader->sAligned.iAlignment, psNodeHeader->sAligned.iOffset);
		if (pvNew == NULL)
		{
			return NULL;
		}
		uiSize = (uiNewSize < psNodeHeader->sAligned.uiSize) ? uiNewSize : psNodeHeader->sAligned.uiSize;
		memcpy32(pvNew, pvData, uiSize);
		Remove(pvData);
		return pvNew;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CLinkedListBlock's: each calls its own header and data functions, and none of them is virtual.
bool CLinkedListBlockAligned::Write(CFileWriter* pcFileWriter)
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
//noinspection DuplicatedCode: CLinkedListBlock's, with the aligned list's own description of itself.
bool CLinkedListBlockAligned::WriteHeader(CFileWriter* pcFileWriter)
{
	SLinkedListBlockDesc	sHeader;
	size					iNumElements;

	iNumElements = NumElements();
	sHeader.Init(iNumElements, LINKED_LIST_FILE_NODE_SIZE);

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
bool CLinkedListBlockAligned::WriteData(CFileWriter* pcFileWriter)
{
	void*				pvData;
	lsize				uiSize;
	SLLAlignedNode*		psNode;
	SAlignedDataDesc	sDataDesc;

	pvData = GetHead();
	while (pvData)
	{

		psNode = DataGetHeader<SLLAlignedNode, void>(pvData);

		uiSize = psNode->sAligned.uiSize;
		sDataDesc.Init(uiSize, psNode->sAligned.iAlignment, psNode->sAligned.iOffset);

		if (!sDataDesc.Write(pcFileWriter))
		{
			return false;
		}
		if (!pcFileWriter->WriteData(pvData, uiSize))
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
bool CLinkedListBlockAligned::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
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
//noinspection DuplicatedCode: CLinkedListBlock's, with the aligned list's own description of itself.
bool CLinkedListBlockAligned::ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements)
{
	SLinkedListBlockDesc	sDesc;

	if (!sDesc.Read(pcFileReader))
	{
		return false;
	}

	if (LINKED_LIST_FILE_NODE_SIZE != sDesc.uiNodeSize)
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
bool CLinkedListBlockAligned::ReadData(CFileReader* pcFileReader, size iNumElements)
{
	size				i;
	void*				pvData;
	lsize				uiSize;
	SAlignedDataDesc	sDataDesc;
	SLLAlignedNode*		psNode;

	for (i = 0; i < iNumElements; i++)
	{
		if (!sDataDesc.Read(pcFileReader))
		{
			return false;
		}

		//They are the file's: the size with the node's own and the alignment's mustn't wrap round.
		uiSize = sDataDesc.uiSize;
		if ((sDataDesc.iAlignment == 0) || (uiSize > MAX_LSIZE - sizeof(SLLAlignedNode) - sDataDesc.iAlignment))
		{
			return false;
		}
		psNode = AllocateDetached(uiSize, sDataDesc.iAlignment, sDataDesc.iOffset);
		if (psNode == NULL)
		{
			return false;
		}
		pvData = CBaseLinkedListBlock::InsertDetachedAfterTail(&psNode->sNode);
		if (!pcFileReader->ReadData(pvData, uiSize))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SAlignedDataDesc::Init(lsize uiSize, uint8 uiAlignment, int8 iOffset)
{
	this->uiSize = uiSize;
	this->iAlignment = uiAlignment;
	this->iOffset = iOffset;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SAlignedDataDesc::Write(CFileWriter* pcFileWriter)
{
	//Laid out as the struct is in a 32 bit build, including the two bytes of padding.
	return pcFileWriter->WriteSize(uiSize) &&
		   pcFileWriter->WriteInt8(iAlignment) &&
		   pcFileWriter->WriteInt8(iOffset) &&
		   pcFileWriter->WriteInt16((uint16)0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SAlignedDataDesc::Read(CFileReader* pcFileReader)
{
	uint16	uiPadding;

	return pcFileReader->ReadSize(&uiSize) &&
		   pcFileReader->ReadInt8(&iAlignment) &&
		   pcFileReader->ReadInt8(&iOffset) &&
		   pcFileReader->ReadInt16(&uiPadding);
}

