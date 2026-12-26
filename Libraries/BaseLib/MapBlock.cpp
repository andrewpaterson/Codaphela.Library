#include "Logger.h"
#include "GlobalMemory.h"
#include "StackMemory.h"
#include "MapHelper.h"
#include "MapBlock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::_Init(void)
{
	mapArray._Init();
	miLargestKeySize = 0;
	mbOverwrite = false;
	mpcDataFree = NULL;
	mpcDataIO = this;
	mfKeyCompare = NULL;
	mpcMalloc = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Init(bool bOverwrite)
{
	Init(&gcSystemAllocator, NULL, &CompareMNodeKey, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Init(CMallocator* pcMalloc, bool bOverwrite)
{
	Init(pcMalloc, NULL, &CompareMNodeKey, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Init(DataCompare fKeyCompare, bool bOverwrite)
{
	Init(&gcSystemAllocator, fKeyCompare, &CompareMNode, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Init(CMallocator* pcMalloc, DataCompare fKeyCompare, bool bOverwrite)
{
	Init(pcMalloc, fKeyCompare, &CompareMNode, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Init(CMallocator* pcMalloc, DataCompare fKeyCompare, DataCompare fNodeCompare, bool bOverwrite)
{
	size	iHoldingBufferSize;
	size	iHoldingBuffers;

	CMalloc::Init(pcMalloc);

	iHoldingBufferSize = 256;
	iHoldingBuffers = 4;

	mfKeyCompare = fKeyCompare;
	mapArray.Init(pcMalloc, sizeof(void*), iHoldingBufferSize, iHoldingBuffers, fNodeCompare);
	miLargestKeySize = 0;
	mbOverwrite = bOverwrite;
	mpcDataFree = NULL;
	mpcDataIO = this;
}


//////////////////////////////////////////////////////////////////////////
//
// NO_INLINE: the reads call it wherever they can fail.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void CMapBlock::Kill(void)
{
	SArraySortedIterator	sIter;
	SMNode**				ppsNode;

	//Every node, the holding arrays' too, as they are: sorting them in first would compare keys, and a key compare
	//may read what a key points to, which may already be gone (a map of objects can be killed after its keys).
	ppsNode = (SMNode**)mapArray.StartIteration(&sIter);
	while (ppsNode != NULL)
	{
		FreeNode(*ppsNode);
		ppsNode = (SMNode**)mapArray.Iterate(&sIter);
	}

	miLargestKeySize = 0;
	mapArray.Kill();
	CMalloc::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::ReInit(void)
{
	CMallocator*		pcMalloc;
	DataCompare			fKeyCompare;
	DataCompare			fCompare;
	bool				bOverwrite;
	CDataFree*			pcDataFree;
	CDataIO*			pcDataIO;

	fCompare = mapArray.GetCompare();
	pcMalloc = mpcMalloc;
	fKeyCompare = mfKeyCompare;
	//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
	bOverwrite = mbOverwrite;
	pcDataFree = mpcDataFree;
	pcDataIO = mpcDataIO;

	Kill();
	Init(pcMalloc, fKeyCompare, fCompare, bOverwrite);
	SetDataFreeCallback(pcDataFree);
	SetDataIOCallback(pcDataIO);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::FreeNode(SMNode* psNode)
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
void* CMapBlock::Get(const void* pvKey, size iKeySize)
{
	void*	pvData;
	bool	bFound;

	bFound = Get(pvKey, iKeySize, &pvData, NULL);
	if (bFound)
	{
		return pvData;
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
bool CMapBlock::Get(const void* pvKey, size iKeySize, void** ppvData, size* piDataSize)
{
	SMNode*		psNode;
	void*		pvData;

	psNode = GetNode(pvKey, iKeySize);
	if (!psNode)
	{
		return false;
	}

	pvData = GetValue(psNode);

	SafeAssign(ppvData, pvData);
	SafeAssign(piDataSize, psNode->iValueSize);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Put(const void* pvKey, size iKeySize, const void* pvData, size iDataSize)
{
	return PrivatePut(pvKey, iKeySize, pvData, iDataSize) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMapBlock::Put(const void* pvKey, size iKeySize, size iDataSize)
{
	return PrivatePut(pvKey, iKeySize, NULL, iDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every value is a text that ends in its zero.  The map is killed if one isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::CheckTextValues(void)
{
	SMapIterator	sIter;
	void*			pvValue;
	size			uiValueSize;
	bool			bExists;

	bExists = StartIteration(&sIter, NULL, NULL, &pvValue, &uiValueSize);
	while (bExists)
	{
		if (!StrFills((char*)pvValue, uiValueSize))
		{
			Kill();
			return false;
		}
		bExists = Iterate(&sIter, NULL, NULL, &pvValue, &uiValueSize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value's bytes are left as they are if pvData is NULL.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: CSetBlock's nodes are of another type, with no value beside the key.
void* CMapBlock::PrivatePut(const void* pvKey, size iKeySize, const void* pvData, size iDataSize)
{
	SMNode*		psNode;
	SMNode*		psExisting;
	SMNode**	ppsExisting;
	void*		pvDestKey;
	void*		pvDestData;
	bool		bResult;
	void*		pvExistingData;

	//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
	if (iKeySize > MAX_KEY_SIZE)
	{
		gcLogger.Error2(__METHOD__, " Key too long.  Cannot Put.", NULL);
		return NULL;
	}

	if (!mbOverwrite)
	{
		pvExistingData = Get(pvKey, iKeySize);
		if (pvExistingData)
		{
			gcLogger.Error2(__METHOD__, " Key already exists.  Cannot Put.", NULL);
			return NULL;
		}
	}

	psNode = AllocateNode(iKeySize, iDataSize);
	if (!psNode)
	{
		return NULL;
	}

	RemapKeyAndData(psNode, &pvDestKey, &pvDestData);
	memcpy(pvDestKey, pvKey, iKeySize);
	if (pvData != NULL)
	{
		memcpy(pvDestData, pvData, iDataSize);
	}

	//One that is there gives its place to the new one, which needs no memory and has the same key, so the same order.  It
	//is freed last, as the bytes put may be its own.
	//noinspection DuplicatedCode: CSetBlock has nodes of another type.
	if (mbOverwrite)
	{
		ppsExisting = (SMNode**)mapArray.Get(&psNode);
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
bool CMapBlock::Remove(const void* pvKey, size iKeySize)
{
	SMNode*		psNode;

	//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
	psNode = GetNode(pvKey, iKeySize);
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
size CMapBlock::DataSize(void* pvKey, size iKeySize)
{
	SMNode* psNode;

	psNode = GetNode(pvKey, iKeySize);
	if (psNode)
	{
		return psNode->iValueSize;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::HasKey(const void* pvKey, size iKeySize)
{
	SMNode* psNode;

	psNode = GetNode(pvKey, iKeySize);
	return psNode != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMNode* CMapBlock::GetNode(const void* pvKey, size iKeySize)
{
	SMNode**	ppsNode;
	SMNode*		psSourceNode;
	void*		pvSourceKey;
	char		ac[MAX_KEY_SIZE + sizeof(SMNode)];

	if (iKeySize > MAX_KEY_SIZE)
	{
		gcLogger.Error2(__METHOD__, " Key too long.  Cannot Get.", NULL);
		return NULL;
	}

	psSourceNode = (SMNode*)ac;

	psSourceNode->fKeyCompare = mfKeyCompare;
	psSourceNode->iValueSize = 0;
	psSourceNode->iKeySize = iKeySize;
	pvSourceKey = RemapSinglePointer(psSourceNode, sizeof(SMNode));
	memcpy(pvSourceKey, pvKey, iKeySize);

	ppsNode = (SMNode**)mapArray.Get(&psSourceNode);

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
size CMapBlock::NumElements(void)
{
	return mapArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapBlock::GetSortedSize(void) const
{
	return mapArray.GetSortedSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapBlock::GetHoldingSize(void)
{
	return mapArray.GetHoldingSize();
}


//////////////////////////////////////////////////////////////////////////
//
// The first key and its data in the map's order, false if it is empty.
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::StartIteration(SMapIterator* psIterator, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize)
{
	return GetIterated((SMNode**)mapArray.StartIteration(psIterator), ppvKey, piKeySize, ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The next key and its data, false after the last.
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Iterate(SMapIterator* psIterator, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize)
{
	return GetIterated((SMNode**)mapArray.Iterate(psIterator), ppvKey, piKeySize, ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The key and the data of the node an iteration has reached, each given
// if asked for; false if ppsNode is NULL, the iteration's end.
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::GetIterated(SMNode** ppsNode, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize)
{
	void*		pvKey;
	void*		pvData;
	SMNode*		psNode;

	if (!ppsNode)
	{
		return false;
	}

	psNode = *ppsNode;
	pvKey = RemapSinglePointer(psNode, sizeof(SMNode));
	pvData = RemapSinglePointer(pvKey, psNode->iKeySize);
	SafeAssign(ppvKey, pvKey);
	SafeAssign(ppvData, pvData);
	SafeAssign(piKeySize, psNode->iKeySize);
	SafeAssign(piDataSize, psNode->iValueSize);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMNode* CMapBlock::GetNode(SMapIterator* psIterator)
{
	SMNode** ppsNode;

	ppsNode = (SMNode**)mapArray.GetIterated(psIterator);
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
bool CMapBlock::WriteMapBlockHeader(CFileWriter* pcFileWriter)
{
	bool	bResult;

	InsertHoldingIntoSorted();
	if (mapArray.GetHoldingSize() != 0)
	{
		return gcLogger.Error2(__METHOD__, " There is no memory to merge the map's nodes.", NULL);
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
bool CMapBlock::ReadMapBlockHeader(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size* puiNumElements, CLifeInit<CMallocator>* pcMallocLife)
{
	CMallocator*	pcMalloc;
	bool			bResult;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	//noinspection UndescribedMethod: ArrayBlockSorted.md has its section.
	bResult = mapArray.ReadHeader(pcMalloc, pcFileReader, fKeyCompare ? &CompareMNode : &CompareMNodeKey, ARRAY_FILE_POINTER_SIZE, sizeof(SMNode*));
	//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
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
	mfKeyCompare = fKeyCompare;
	miLargestKeySize = 0;

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMNode* CMapBlock::WriteSizes(CFileWriter* pcFileWriter, size iIndex)
{
	SMNode**	ppsNode;
	SMNode*		psNode;

	ppsNode = (SMNode**)mapArray.GetInSorted(iIndex);
	if (!ppsNode)
	{
		return NULL;
	}

	psNode = *ppsNode;
	if (psNode)
	{
		if (!pcFileWriter->WriteSize(psNode->iKeySize))
		{
			return NULL;
		}
		if (!pcFileWriter->WriteSize(psNode->iValueSize))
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
SMNode* CMapBlock::ReadSizes(CFileReader* pcFileReader, size uiKeySize, size uiValueSize)
{
	size		iKeySize;
	size		iDataSize;

	if (!pcFileReader->ReadSize(&iKeySize))
	{
		return NULL;
	}
	if (!pcFileReader->ReadSize(&iDataSize))
	{
		return NULL;
	}
	if (!MapSizeFromFile(&iKeySize, uiKeySize) || !MapSizeFromFile(&iDataSize, uiValueSize))
	{
		return NULL;
	}
	//The sizes are the file's: with the node's own they mustn't wrap round.
	if ((iKeySize > MAX_SIZE - sizeof(SMNode)) || (iDataSize > MAX_SIZE - sizeof(SMNode) - iKeySize))
	{
		return NULL;
	}
	return AllocateNode(iKeySize, iDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteMapBlockHeader(pcFileWriter);
	if (!bResult)
	{
		return false;
	}

	return WriteMapBlockElements(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::WriteMapBlockElements(CFileWriter* pcFileWriter)
{
	size		iNumElements;
	size		i;
	bool		bResult;
	SMNode*		psNode;

	//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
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
bool CMapBlock::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, NULL, this, NULL, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, fKeyCompare, this, NULL, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, fKeyCompare, pcDataIO, pcDataFree, MAP_ANY_SIZE, MAP_ANY_SIZE, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//
// Read, each key and value refused if the file has it another size than given.
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size uiKeySize, size uiValueSize, CLifeInit<CMallocator>* pcMallocLife)
{
	size	uiNumElements;

	if (!ReadMapBlockHeader(pcFileReader, fKeyCompare, pcDataIO, pcDataFree, &uiNumElements, pcMallocLife))
	{
		return MallocLifeFailed(pcMallocLife);
	}

	if (!ReadMapBlockElements(pcFileReader, uiNumElements, uiKeySize, uiValueSize))
	{
		return MallocLifeFailed(pcMallocLife);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::ReadMapBlockElements(CFileReader* pcFileReader, size uiNumElements, size uiKeySize, size uiValueSize)
{
	size	i;
	SMNode*	psNode;

	//The sorted array grows as they are read: the count is the file's, and a damaged one can ask for any amount.
	for (i = 0; i < uiNumElements; i++)
	{
		psNode = ReadSizes(pcFileReader, uiKeySize, uiValueSize);
		//noinspection DuplicatedCode: CSetBlock's, over nodes of its own type: the two classes share no base.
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
bool CMapBlock::WriteData(CFileWriter* pcFileWriter, void* pvData)
{
	bool		bResult;
	SMNode*		psNode;
	void*		pvValue;
	void*		pvKey;

	psNode = (SMNode*)pvData;
	RemapKeyAndData(psNode, &pvKey, &pvValue);
	bResult = pcFileWriter->WriteData(pvKey, psNode->iKeySize);
	if (!bResult)
	{
		return false;
	}

	bResult = pcFileWriter->WriteData(pvValue, psNode->iValueSize);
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
bool CMapBlock::ReadData(CFileReader* pcFileReader, void* pvData)
{
	SMNode*		psNode;
	void*		pvKey;
	void*		pvValue;
	bool		bResult;

	psNode = (SMNode*)pvData;
	RemapKeyAndData(psNode, &pvKey, &pvValue);
	bResult = pcFileReader->ReadData(pvKey, psNode->iKeySize);
	if (!bResult)
	{
		return NULL;
	}

	bResult = pcFileReader->ReadData(pvValue, psNode->iValueSize);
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
SMNode* CMapBlock::AllocateNode(size iKeySize, size iDataSize)
{
	SMNode*	psNode;

	psNode = (SMNode*)mpcMalloc->Malloc(sizeof(SMNode) + iKeySize + iDataSize);
	if (!psNode)
	{
		return NULL;
	}

	psNode->iKeySize = iKeySize;
	psNode->iValueSize = iDataSize;
	psNode->fKeyCompare = mfKeyCompare;

	if (psNode->iKeySize > miLargestKeySize)
	{
		miLargestKeySize = psNode->iKeySize;
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::RemapKeyAndData(SMNode* psNode, void** ppvKey, void** ppvData)
{
	*ppvKey = RemapSinglePointer(psNode, sizeof(SMNode));
	*ppvData = RemapSinglePointer(*ppvKey, psNode->iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayBlockSorted* CMapBlock::GetArray(void)
{
	return &mapArray;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::SetDataFreeCallback(CDataFree* pcDataFree)
{
	mpcDataFree = pcDataFree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::SetDataIOCallback(CDataIO* pcDataIO)
{
	mpcDataIO = pcDataIO;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::InsertHoldingIntoSorted(void)
{
	mapArray.InsertHoldingIntoSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::GetInSorted(size iIndex, void** ppvKey, void** ppvData)
{
	SMNode**	ppsNode;
	void*		pvKey;
	void*		pvData;

	ppsNode = (SMNode**)mapArray.GetInSorted(iIndex);
	if (ppsNode)
	{
		pvKey = RemapSinglePointer(*ppsNode, sizeof(SMNode));
		pvData = RemapSinglePointer(pvKey, (*ppsNode)->iKeySize);
		*ppvKey = pvKey;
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
bool CMapBlock::PutInSorted(size iIndex, void** ppvKey, size uiKeySize, void** ppvData, size uiValueSize)
{
	SMNode**	ppsNode;
	SMNode*		psNode;

	if (iIndex > mapArray.GetSortedSize())
	{
		return false;
	}

	psNode = AllocateNode(uiKeySize, uiValueSize);
	if (!psNode)
	{
		return false;
	}

	ppsNode = (SMNode**)mapArray.GetInSorted(iIndex);
	if (ppsNode)
	{
		FreeNode(*ppsNode);
		*ppsNode = psNode;
	}
	else if (!mapArray.GetSortedArray()->Add(&psNode))
	{
		mpcMalloc->Free(psNode);
		return false;
	}
	RemapKeyAndData(psNode, ppvKey, ppvData);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::RemoveInSorted(size iIndex)
{
	SMNode**	ppsNode;
	SMNode*		psNode;

	ppsNode = (SMNode**)mapArray.GetInSorted(iIndex);
	if (ppsNode == NULL)
	{
		return false;
	}

	psNode = *ppsNode;
	mapArray.GetSortedArray()->RemoveAt(iIndex, true);
	FreeNode(psNode);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMapBlock::GetValue(SMNode* psNode)
{
	return RemapSinglePointer(psNode, sizeof(SMNode) + psNode->iKeySize);

}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMapBlock::GetKey(SMNode* psNode)
{
	return RemapSinglePointer(psNode, sizeof(SMNode));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMapBlock::ByteSize(void)
{
	SArraySortedIterator	sIter;
	SMNode**				ppsNode;
	SMNode*					psNode;
	lsize					uiSize;

	uiSize = mapArray.ByteSize();
	for (ppsNode = (SMNode**)mapArray.StartIteration(&sIter); ppsNode != NULL; ppsNode = (SMNode**)mapArray.Iterate(&sIter))
	{
		psNode = *ppsNode;
		uiSize += (lsize)sizeof(SMNode) + psNode->iKeySize + psNode->iValueSize;
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Pack(void)
{
	InsertHoldingIntoSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapBlock::Sort(void)
{
	return mapArray.Sort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapBlock::IsSorted(void)
{
	return mapArray.IsSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapBlock::Dump(void)
{
	mapArray.Dump();
}

