#include "Logger.h"
#include "GlobalMemory.h"
#include "StackMemory.h"
#include "MapHelper.h"
#include "SetBlock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::_Init(void)
{
	mapArray._Init();
	miLargestDataSize = 0;
	mbOverwrite = false;
	mpcDataFree = NULL;
	mpcDataIO = this;
	mfCompare = NULL;
	mpcMalloc = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Init(bool bOverwrite)
{
	Init(&gcSystemAllocator, NULL, &CompareSNodeData, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Init(CMallocator* pcMalloc, bool bOverwrite)
{
	Init(pcMalloc, NULL, &CompareSNodeData, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Init(DataCompare fCompare, bool bOverwrite)
{
	Init(&gcSystemAllocator, fCompare, &CompareSNode, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Init(CMallocator* pcMalloc, DataCompare fCompare, bool bOverwrite)
{
	Init(pcMalloc, fCompare, &CompareSNode, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Init(CMallocator* pcMalloc, DataCompare fCompare, DataCompare fNodeCompare, bool bOverwrite)
{
	size	iHoldingBufferSize;
	size	iHoldingBuffers;

	CMalloc::Init(pcMalloc);

	iHoldingBufferSize = 256;
	iHoldingBuffers = 4;

	mfCompare = fCompare;
	mapArray.Init(pcMalloc, sizeof(void*), iHoldingBufferSize, iHoldingBuffers, fNodeCompare);
	miLargestDataSize = 0;
	mbOverwrite = bOverwrite;
	mpcDataFree = NULL;
	mpcDataIO = this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Kill(void)
{
	SArraySortedIterator	sIter;
	SSNode**				ppsNode;

	//Every node, the holding arrays' too, as they are: there may be no memory to sort them in.
	ppsNode = (SSNode**)mapArray.StartIteration(&sIter);
	while (ppsNode != NULL)
	{
		FreeNode(*ppsNode);
		ppsNode = (SSNode**)mapArray.Iterate(&sIter);
	}

	miLargestDataSize = 0;
	mapArray.Kill();
	CMalloc::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::ReInit(void)
{
	CMallocator*		pcMalloc;
	DataCompare			fCompare;
	DataCompare			fNodeCompare;
	bool				bOverwrite;
	CDataFree*			pcDataFree;
	CDataIO*			pcDataIO;

	fNodeCompare = mapArray.GetCompare();
	pcMalloc = mpcMalloc;
	fCompare = mfCompare;
	//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
	bOverwrite = mbOverwrite;
	pcDataFree = mpcDataFree;
	pcDataIO = mpcDataIO;

	Kill();
	Init(pcMalloc, fCompare, fNodeCompare, bOverwrite);
	SetDataFreeCallback(pcDataFree);
	SetDataIOCallback(pcDataIO);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::FreeNode(SSNode* psNode)
{
	if (mpcDataFree)
	{
		mpcDataFree->FreeData(psNode);
	}
	mpcMalloc->Free(psNode);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CSetBlock::Get(const void* pvData, size iDataSize)
{
	SSNode*		psNode;

	psNode = GetNode(pvData, iDataSize);
	if (!psNode)
	{
		return NULL;
	}

	return GetData(psNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CSetBlock::Put(const void* pvData, size iDataSize)
{
	SSNode*		psNode;
	SSNode*		psExisting;
	SSNode**	ppsExisting;
	void*		pvDestData;
	bool		bResult;
	void*		pvExistingData;

	//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
	if (iDataSize > MAX_KEY_SIZE)
	{
		gcLogger.Error2(__METHOD__, " Data too long.  Cannot Put.", NULL);
		return NULL;
	}

	if (!mbOverwrite)
	{
		pvExistingData = Get(pvData, iDataSize);
		if (pvExistingData)
		{
			gcLogger.Error2(__METHOD__, " Data already exists.  Cannot Put.", NULL);
			return NULL;
		}
	}

	psNode = AllocateNode(iDataSize);
	if (!psNode)
	{
		return NULL;
	}

	pvDestData = RemapSinglePointer(psNode, sizeof(SSNode));
	memcpy(pvDestData, pvData, iDataSize);

	//One that is there gives its place to the new one, which needs no memory and has the same key, so the same order.  It
	//is freed last, as the bytes put may be its own.
	//noinspection DuplicatedCode: CMapBlock has nodes of another type.
	if (mbOverwrite)
	{
		ppsExisting = (SSNode**)mapArray.Get(&psNode);
		if (ppsExisting != NULL)
		{
			psExisting = *ppsExisting;
			*ppsExisting = psNode;
			FreeNode(psExisting);
			return pvDestData;
		}
	}

	bResult = mapArray.Add(&psNode);
	if (bResult)
	{
		return pvDestData;
	}
	else
	{
		mpcMalloc->Free(psNode);
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Remove(const void* pvData, size iDataSize)
{
	SSNode*		psNode;

	//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
	psNode = GetNode(pvData, iDataSize);
	if (psNode)
	{
		mapArray.Remove(&psNode);
		FreeNode(psNode);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Has(const void* pvData, size iDataSize)
{
	SSNode* psNode;

	psNode = GetNode(pvData, iDataSize);
	return psNode != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSNode* CSetBlock::GetNode(const void* pvData, size iDataSize)
{
	SSNode**	ppsNode;
	SSNode*		psSourceNode;
	void*		pvSourceData;
	char		ac[MAX_KEY_SIZE + sizeof(SSNode)];

	if (iDataSize > MAX_KEY_SIZE)
	{
		gcLogger.Error2(__METHOD__, " Data too long.  Cannot Get.", NULL);
		return NULL;
	}

	psSourceNode = (SSNode*)ac;

	psSourceNode->fCompare = mfCompare;
	psSourceNode->iDataSize = iDataSize;
	pvSourceData = RemapSinglePointer(psSourceNode, sizeof(SSNode));
	memcpy(pvSourceData, pvData, iDataSize);

	ppsNode = (SSNode**)mapArray.Get(&psSourceNode);

	if (!ppsNode)
	{
		return NULL;
	}

	return *ppsNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSetBlock::NumElements(void)
{
	return mapArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSetBlock::GetSortedSize(void) const
{
	return mapArray.GetSortedSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSetBlock::GetHoldingSize(void)
{
	return mapArray.GetHoldingSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::GetIterated(SSNode** ppsNode, void** ppvData, size* piDataSize)
{
	void*		pvData;
	SSNode*		psNode;

	if (!ppsNode)
	{
		return false;
	}

	psNode = *ppsNode;
	pvData = RemapSinglePointer(psNode, sizeof(SSNode));
	SafeAssign(ppvData, pvData);
	SafeAssign(piDataSize, psNode->iDataSize);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::StartIteration(SSetBlockIterator* psIterator, void** ppvData, size* piDataSize)
{
	return GetIterated((SSNode**)mapArray.StartIteration(psIterator), ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Iterate(SSetBlockIterator* psIterator, void** ppvData, size* piDataSize)
{
	return GetIterated((SSNode**)mapArray.Iterate(psIterator), ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSNode* CSetBlock::GetNode(SSetBlockIterator* psIterator)
{
	SSNode** ppsNode;

	ppsNode = (SSNode**)mapArray.GetIterated(psIterator);
	if (ppsNode)
	{
		return *ppsNode;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CMapBlock's header is written the same way: the two classes share no base.
bool CSetBlock::WriteSetBlockHeader(CFileWriter* pcFileWriter)
{
	bool	bResult;

	InsertHoldingIntoSorted();
	if (mapArray.GetHoldingSize() != 0)
	{
		return gcLogger.Error2(__METHOD__, " There is no memory to merge the set's nodes.", NULL);
	}

	bResult = WriteMallocator(pcFileWriter, mpcMalloc);
	if (!bResult)
	{
		return false;
	}

	bResult = mapArray.WriteHeader(pcFileWriter, ARRAY_FILE_POINTER_SIZE);
	if (!bResult)
	{
		return false;
	}

	bResult = mapArray.GetSortedArray()->WriteHeader(pcFileWriter, ARRAY_FILE_POINTER_SIZE);
	if (!bResult)
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::ReadSetBlockHeader(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size* puiNumElements, CLifeInit<CMallocator>* pcMallocLife)
{
	CMallocator*	pcMalloc;
	bool			bResult;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	//noinspection UndescribedMethod: ArrayBlockSorted.md has its section.
	bResult = mapArray.ReadHeader(pcMalloc, pcFileReader, fCompare ? &CompareSNode : &CompareSNodeData, ARRAY_FILE_POINTER_SIZE, sizeof(SSNode*));
	//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
	if (!bResult)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	bResult = mapArray.ReadSortedHeader(pcFileReader, ARRAY_FILE_POINTER_SIZE, puiNumElements);
	if (!bResult)
	{
		mapArray.Kill();
		return MallocLifeFailed(pcMallocLife);
	}

	CMalloc::Init(pcMalloc);

	mpcDataFree = pcDataFree;
	mpcDataIO = pcDataIO;
	mbOverwrite = true;
	mfCompare = fCompare;
	miLargestDataSize = 0;

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSNode* CSetBlock::WriteSizes(CFileWriter* pcFileWriter, size iIndex)
{
	SSNode**	ppsNode;
	SSNode*		psNode;

	ppsNode = (SSNode**)mapArray.GetInSorted(iIndex);
	if (!ppsNode)
	{
		return NULL;
	}

	psNode = *ppsNode;
	if (psNode)
	{
		if (!pcFileWriter->WriteSize(psNode->iDataSize))
		{
			return NULL;
		}
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSNode* CSetBlock::ReadSizes(CFileReader* pcFileReader, size uiDataSize)
{
	size		iDataSize;

	if (!pcFileReader->ReadSize(&iDataSize))
	{
		return NULL;
	}
	if (!MapSizeFromFile(&iDataSize, uiDataSize))
	{
		return NULL;
	}
	//The size is the file's: with the node's own it mustn't wrap round.
	if (iDataSize > MAX_SIZE - sizeof(SSNode))
	{
		return NULL;
	}
	return AllocateNode(iDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteSetBlockHeader(pcFileWriter);
	if (!bResult)
	{
		return false;
	}

	return WriteSetBlockElements(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::WriteSetBlockElements(CFileWriter* pcFileWriter)
{
	size		iNumElements;
	size		i;
	bool		bResult;
	SSNode*		psNode;

	//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
	iNumElements = mapArray.GetSortedSize();
	for (i = 0; i < iNumElements; i++)
	{
		psNode = WriteSizes(pcFileWriter, i);
		if (!psNode)
		{
			return false;
		}

		bResult = mpcDataIO->WriteData(pcFileWriter, psNode);
		if (!bResult)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, NULL, this, NULL, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Read(CFileReader* pcFileReader, DataCompare fCompare, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, fCompare, this, NULL, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Read(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, fCompare, pcDataIO, pcDataFree, MAP_ANY_SIZE, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
// Read, each element refused if the file has it another size than given.
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::Read(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size uiDataSize, CLifeInit<CMallocator>* pcMallocLife)
{
	size	uiNumElements;

	if (!ReadSetBlockHeader(pcFileReader, fCompare, pcDataIO, pcDataFree, &uiNumElements, pcMallocLife))
	{
		return MallocLifeFailed(pcMallocLife);
	}

	if (!ReadSetBlockElements(pcFileReader, uiNumElements, uiDataSize))
	{
		return MallocLifeFailed(pcMallocLife);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::ReadSetBlockElements(CFileReader* pcFileReader, size uiNumElements, size uiDataSize)
{
	size	i;
	SSNode*	psNode;

	//The sorted array grows as they are read: the count is the file's, and a damaged one can ask for any amount.
	for (i = 0; i < uiNumElements; i++)
	{
		psNode = ReadSizes(pcFileReader, uiDataSize);
		//noinspection DuplicatedCode: CMapBlock's, over nodes of its own type: the two classes share no base.
		if (!psNode)
		{
			Kill();
			return false;
		}

		if (!mpcDataIO->ReadData(pcFileReader, psNode))
		{
			//Not FreeNode: the free callback mustn't be told of a node whose bytes aren't there.
			mpcMalloc->Free(psNode);
			Kill();
			return false;
		}

		if (!mapArray.GetSortedArray()->Add(&psNode))
		{
			FreeNode(psNode);
			Kill();
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::WriteData(CFileWriter* pcFileWriter, void* pvData)
{
	bool		bResult;
	SSNode*		psNode;

	psNode = (SSNode*)pvData;
	pvData = RemapSinglePointer(psNode, sizeof(SSNode));
	bResult = pcFileWriter->WriteData(pvData, psNode->iDataSize);
	if (!bResult)
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::ReadData(CFileReader* pcFileReader, void* pvData)
{
	SSNode*		psNode;
	bool		bResult;

	psNode = (SSNode*)pvData;
	pvData = RemapSinglePointer(psNode, sizeof(SSNode));
	bResult = pcFileReader->ReadData(pvData, psNode->iDataSize);
	if (!bResult)
	{
		return NULL;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSNode* CSetBlock::AllocateNode(size iDataSize)
{
	SSNode*	psNode;

	psNode = (SSNode*)mpcMalloc->Malloc(sizeof(SSNode) + iDataSize);
	if (!psNode)
	{
		return NULL;
	}

	psNode->iDataSize = iDataSize;
	psNode->fCompare = mfCompare;

	if (psNode->iDataSize > miLargestDataSize)
	{
		miLargestDataSize = psNode->iDataSize;
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayBlockSorted* CSetBlock::GetArray(void)
{
	return &mapArray;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::SetDataFreeCallback(CDataFree* pcDataFree)
{
	mpcDataFree = pcDataFree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::SetDataIOCallback(CDataIO* pcDataIO)
{
	mpcDataIO = pcDataIO;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::InsertHoldingIntoSorted(void)
{
	mapArray.InsertHoldingIntoSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::GetInSorted(size iIndex, void** ppvData)
{
	SSNode**	ppsNode;
	void*		pvData;

	ppsNode = (SSNode**)mapArray.GetInSorted(iIndex);
	if (ppsNode)
	{
		pvData = RemapSinglePointer(*ppsNode, sizeof(SSNode));

		*ppvData = pvData;
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::PutInSorted(size iIndex, void** ppvData, size uiDataSize)
{
	SSNode**	ppsNode;
	SSNode*		psNode;

	if (iIndex > mapArray.GetSortedSize())
	{
		return false;
	}

	psNode = AllocateNode(uiDataSize);
	if (!psNode)
	{
		return false;
	}

	ppsNode = (SSNode**)mapArray.GetInSorted(iIndex);
	if (ppsNode)
	{
		*ppsNode = psNode;
	}
	else if (!mapArray.GetSortedArray()->Add(&psNode))
	{
		mpcMalloc->Free(psNode);
		return false;
	}
	*ppvData = GetData(psNode);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CSetBlock::GetData(SSNode* psNode)
{
	return RemapSinglePointer(psNode, sizeof(SSNode));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CSetBlock::ByteSize(void)
{
	SArraySortedIterator	sIter;
	SSNode**				ppsNode;
	SSNode*					psNode;
	lsize					uiSize;

	uiSize = mapArray.ByteSize();
	for (ppsNode = (SSNode**)mapArray.StartIteration(&sIter); ppsNode != NULL; ppsNode = (SSNode**)mapArray.Iterate(&sIter))
	{
		psNode = *ppsNode;
		uiSize += (lsize)sizeof(SSNode) + psNode->iDataSize;
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Pack(void)
{
	InsertHoldingIntoSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSetBlock::Sort(void)
{
	return mapArray.Sort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSetBlock::IsSorted(void)
{
	return mapArray.IsSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSetBlock::Dump(void)
{
	mapArray.Dump();
}

