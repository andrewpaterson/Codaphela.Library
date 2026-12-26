#include "DataMacro.h"
#include "SystemAllocator.h"
#include "GlobalMemory.h"
#include "LinkedListBlock.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlock::Init(void)
{
	Init(&gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlock::Init(CMallocator* pcMalloc)
{
	CBaseLinkedListBlock::Init(pcMalloc, sizeof(SLLBlockNode));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlock::Kill(void)
{
	CBaseLinkedListBlock::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CLinkedListBlock::GetNodeSize(void* pvData)
{
	SLLBlockNode*		psNodeHeader;

	psNodeHeader = (SLLBlockNode*)DataGetNode(pvData);
	return psNodeHeader->uiSize + muiNodeSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CLinkedListBlock::GetDataSize(void* pvData)
{
	SLLBlockNode* psNodeHeader;

	psNodeHeader = (SLLBlockNode*)DataGetNode(pvData);
	return psNodeHeader->uiSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CLinkedListBlock::ByteSize(void)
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
void* CLinkedListBlock::InsertAfterTail(lsize uiDataSize)
{
	SLLBlockNode* psNode;

	psNode = AllocateDetached(uiDataSize);
	return CBaseLinkedListBlock::InsertDetachedAfterTail(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlock::Add(lsize uiDataSize)
{
	return InsertAfterTail(uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlock::InsertBeforeHead(lsize uiDataSize)
{
	SLLBlockNode* psNode;

	psNode = AllocateDetached(uiDataSize);
	return CBaseLinkedListBlock::InsertDetachedBeforeHead(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlock::InsertBeforeNode(lsize uiDataSize, void* pvPos)
{
	SLLBlockNode*	psNode;
	SLLBlockNode*	psNodePos;

	psNodePos = DataGetNode(pvPos);
	psNode = AllocateDetached(uiDataSize);
	return CBaseLinkedListBlock::InsertDetachedBeforeNode(psNode, psNodePos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CLinkedListBlock::InsertAfterNode(lsize uiDataSize, void* pvPos)
{
	SLLBlockNode*	psNode;
	SLLBlockNode*	psNodePos;

	psNodePos = DataGetNode(pvPos);
	psNode = AllocateDetached(uiDataSize);
	return CBaseLinkedListBlock::InsertDetachedAfterNode(psNode, psNodePos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SLLBlockNode* CLinkedListBlock::AllocateDetached(lsize uiDataSize)
{
	SLLBlockNode*		psNode;

	psNode = (SLLBlockNode*)CBaseLinkedListBlock::AllocateDetached(uiDataSize);
	if (psNode == NULL)
	{
		return NULL;
	}
	psNode->uiSize = uiDataSize;
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SLLBlockNode* CLinkedListBlock::DataGetNode(void* pvData)
{
	return (SLLBlockNode*)CBaseLinkedListBlock::DataGetNode(pvData);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CLinkedListBlock::InsertDetachedAfterTail(void* pvData)
{
	SLLBlockNode* psNode;

	psNode = DataGetNode(pvData);
	CBaseLinkedListBlock::InsertDetachedAfterTail(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the aligned list and the list template have the same: each calls its own header and data functions.
bool CLinkedListBlock::Write(CFileWriter* pcFileWriter)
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
bool CLinkedListBlock::WriteHeader(CFileWriter* pcFileWriter)
{
	SLinkedListBlockDesc	sHeader;
	size					iNumElements;

	iNumElements = NumElements();
	sHeader.Init(iNumElements, LINKED_LIST_BLOCK_FILE_NODE_SIZE);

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
bool CLinkedListBlock::WriteData(CFileWriter* pcFileWriter)
{
	void*	pvData;
	lsize	iSize;

	pvData = GetHead();
	while (pvData)
	{
		iSize = GetDataSize(pvData);
		if (!pcFileWriter->WriteSize(iSize))
		{
			return false;
		}
		if (!pcFileWriter->WriteData(pvData, iSize))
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
//noinspection DuplicatedCode: the aligned list and the list template have the same: each calls its own header and data functions.
bool CLinkedListBlock::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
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
bool CLinkedListBlock::ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, size* piNumElements)
{
	SLinkedListBlockDesc	sDesc;

	if (!sDesc.Read(pcFileReader))
	{
		return false;
	}

	if (LINKED_LIST_BLOCK_FILE_NODE_SIZE != sDesc.uiNodeSize)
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
bool CLinkedListBlock::ReadData(CFileReader* pcFileReader, size iNumElements)
{
	size			i;
	void*			pvData;
	lsize			iSize;
	SLLBlockNode*	psNode;

	for (i = 0; i < iNumElements; i++)
	{
		//The size is the file's: with the node's own it mustn't wrap round.
		if (!pcFileReader->ReadSize(&iSize) || (iSize > MAX_LSIZE - muiNodeSize))
		{
			return false;
		}

		psNode = AllocateDetached(iSize);
		if (psNode == NULL)
		{
			return false;
		}
		pvData = CBaseLinkedListBlock::InsertDetachedAfterTail(psNode);
		if (!pcFileReader->ReadData(pvData, iSize))
		{
			return false;
		}
	}
	return true;
}

