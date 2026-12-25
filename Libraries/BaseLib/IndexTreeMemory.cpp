#include "Numbers.h"
#include "GlobalMemory.h"
#include "DataOrderers.h"
#include "LifeCycle.h"
#include "Logger.h"
#include "MapHelper.h"
#include "IndexTreeMemory.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::_Init(void)
{
	CIndexTree::_Init();
	mpcRoot = NULL;
	miSize = 0;
	mpcDataFree = NULL;
	mpcDataIO = NULL;
	mpcDataSize = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(void)
{
	Init(LifeLocal<CMallocator>(&gcSystemAllocator), IKR_No, MAX_DATA_SIZE, MAX_KEY_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	Init(LifeLocal<CMallocator>(&gcSystemAllocator), eKeyReverse, MAX_DATA_SIZE, MAX_KEY_SIZE, cDataOrderer, this, this, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(EIndexKeyReverse eKeyReverse)
{
	Init(LifeLocal<CMallocator>(&gcSystemAllocator), eKeyReverse, MAX_DATA_SIZE, MAX_KEY_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse)
{
	Init(cMalloc, eKeyReverse, MAX_DATA_SIZE, MAX_KEY_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CLifeInit<CMallocator> cMalloc, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	Init(cMalloc, IKR_No, MAX_DATA_SIZE, MAX_KEY_SIZE, LifeNull<CIndexTreeDataOrderer>(), pcDataIO, pcDataSize, pcDataFree);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize)
{
	Init(cMalloc, eKeyReverse, iMaxDataSize, iMaxKeySize, LifeNull<CIndexTreeDataOrderer>(), this, this, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CIndexTreeConfig* pcConfig, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	if (pcConfig)
	{
		Init(pcConfig->GetMalloc(), pcConfig->GetKeyReverse(), pcConfig->GetMaxDataSize(), pcConfig->GetMaxKeySize(), pcConfig->GetDataOrderer(), pcDataIO, pcDataSize, pcDataFree);
	}
	else
	{
		Init(LifeLocal<CMallocator>(&gcSystemAllocator), pcDataIO, pcDataSize, pcDataFree);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	Init(cMalloc, eKeyReverse, iMaxDataSize, iMaxKeySize, cDataOrderer, this, this, NULL	);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	CIndexTree::Init(cMalloc, eKeyReverse, sizeof(CIndexTreeNodeMemory), sizeof(CIndexTreeNodeMemory) + sizeof(CIndexTreeDataNode), sizeof(CIndexTreeNodeMemory*), iMaxDataSize, iMaxKeySize, cDataOrderer);
	mpcRoot = AllocateRoot();
	miSize = 0;
	mpcDataFree = pcDataFree;
	mpcDataIO = pcDataIO;
	mpcDataSize = pcDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Kill(void)
{
	RecurseKill(mpcRoot);
	CIndexTree::Kill();
	mpcRoot = NULL;;
	miSize = 0;
	mpcDataFree = NULL;
	mpcDataIO = NULL;
	mpcDataSize = NULL;

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::ReInit(void)
{
	//The tree keeps its mallocator and orderer, whoever frees them: only the nodes go.
	RecurseKill(mpcRoot);
	if (mpcDataOrderer)
	{
		mpcDataOrderer->Empty();
	}
	mpcRoot = AllocateRoot();
	miSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::RecurseKill(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	size					uiNumIndexes;

	if (pcNode != NULL)
	{
		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			RecurseKill(pcChild);
		}
		if (mpcDataFree)
		{
			if (pcNode->HasData())
			{
				mpcDataFree->FreeData(GetDataForNode(pcNode));
			}
		}
		FreeNode(pcNode);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::AllocateRoot(void)
{
	CIndexTreeNodeMemory*	pcNode;

	pcNode = (CIndexTreeNodeMemory*)Malloc(CalculateRootNodeSize());
	if (pcNode)
	{
		pcNode->Init(this, NULL, 0, MAX_UINT8, 0);
	}
	return pcNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::AllocateNode(CIndexTreeNodeMemory* pcParent, size uiIndexInParent)
{
	CIndexTreeNodeMemory*	pcNode;

	pcNode = (CIndexTreeNodeMemory*)Malloc(SizeofNode());
	if (pcNode)
	{
		pcNode->Init(this, pcParent, uiIndexInParent);
	}
	return pcNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetNodeForData(void* pvData)
{
	return (CIndexTreeNodeMemory*)CIndexTree::GetNodeForData(pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetRoot(void) const
{
	return mpcRoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetNode(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory*	pcCurrent;
	size					i;
	size					c;
	bool					bExecute;

	if ((iKeySize == 0) || (puiKey == NULL) || (mpcRoot == NULL))
	{
		return NULL;
	}

	pcCurrent = mpcRoot;
	bExecute = StartKey(&i, iKeySize);
	while (bExecute)
	{
		c = ((uint8*)puiKey)[i];

		pcCurrent = pcCurrent->Get(c);
		if (pcCurrent == NULL)
		{
			return NULL;
		}
		bExecute = LoopKey(&i, iKeySize);
	}
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetNodeFromLongestPartialKey(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory*	pcCurrent;
	size					i;
	size					c;
	bool					bExecute;
	CIndexTreeNodeMemory*	pcFound;

	if ((iKeySize == 0) || (puiKey == NULL) || (mpcRoot == NULL))
	{
		return NULL;
	}

	pcFound = NULL;
	pcCurrent = mpcRoot;
	bExecute = StartKey(&i, iKeySize);
	while (bExecute)
	{
		c = ((uint8*)puiKey)[i];

		pcCurrent = pcCurrent->Get(c);
		if (pcCurrent == NULL)
		{
			break;
		}
		if (pcCurrent->HasData())
		{
			pcFound = pcCurrent;
		}
		bExecute = LoopKey(&i, iKeySize);
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Get(uint8* puiKey, size iKeySize, void* pvDestData, size* puiDataSize, size uiMaxDataSize)
{
	CIndexTreeNodeMemory*	pcNode;
	size					uiDataSize;

	pcNode = GetNode(puiKey, iKeySize);
	return GetNodeData(pcNode, uiDataSize, puiDataSize, pvDestData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::GetLongestPartial(uint8* puiKey, size iKeySize, void* pvDestData, size* puiDataSize, size uiMaxDataSize)
{
	CIndexTreeNodeMemory*	pcNode;
	size					uiDataSize;

	pcNode = GetNodeFromLongestPartialKey(puiKey, iKeySize);
	return GetNodeData(pcNode, uiDataSize, puiDataSize, pvDestData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::GetNodeData(CIndexTreeNodeMemory* pcNode, size& uiDataSize, size* puiDataSize, void* pvDestData, size uiMaxDataSize)
{
	void* pvData;

	if (pcNode == NULL)
	{
		return false;
	}

	if (pcNode->HasData())
	{
		GetReorderData(pcNode);

		uiDataSize = pcNode->GetDataSize();
		SafeAssign(puiDataSize, uiDataSize);
		if (pvDestData)
		{
			pvData = pcNode->GetDataPtr();
			IndexTreeCopyData(pvDestData, pvData, MinDataSize(uiDataSize, uiMaxDataSize));
		}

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
void* CIndexTreeMemory::Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize)
{
	CIndexTreeNodeMemory*	pcCurrent;
	CIndexTreeNodeMemory*	pcReallocatedCurrent;
	size					uiDataSize;
	bool					bNewNode;

	ReturnNullOnFalse(ValidatePut(iKeySize, iDataSize));

	uiDataSize = iDataSize;

	pcCurrent = GetOrAllocateKey(puiKey, iKeySize);
	if (pcCurrent == NULL)
	{
		return NULL;
	}

	bNewNode = !pcCurrent->HasData();

	pcReallocatedCurrent = SetNodeData(pcCurrent, pvData, uiDataSize);
	if (pcReallocatedCurrent == NULL)
	{
		RemoveEmptyNodes(pcCurrent);
		return NULL;
	}
	pcCurrent = pcReallocatedCurrent;

	if (bNewNode)
	{
		miSize++;
		InsertReorderData(pcCurrent);
	}
	PutReorderData(pcCurrent);

	return pcCurrent->GetDataPtr();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetOrAllocateKey(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory*	pcCurrent;
	CIndexTreeNodeMemory*	pcChild;
	size					c;
	bool					bExecute;
	size					i;

	if ((iKeySize == 0) || (mpcRoot == NULL))
	{
		return NULL;
	}

	pcCurrent = mpcRoot;
	bExecute = StartKey(&i, iKeySize);
	while (bExecute)
	{
		c = ((uint8*)puiKey)[i];
		pcChild = SetOldWithCurrent(pcCurrent, c);
		if (pcChild == NULL)
		{
			RemoveEmptyNodes(pcCurrent);
			return NULL;
		}
		pcCurrent = pcChild;
		bExecute = LoopKey(&i, iKeySize);
	}
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::SetNodeData(CIndexTreeNodeMemory* pcCurrent, const void* pvData, size uiDataSize)
{
	CIndexTreeNodeMemory*	pcReallocatedCurrent;
	size					uiOldDataSize;

	uiOldDataSize = pcCurrent->GetDataSize();
	if (uiDataSize > uiOldDataSize)
	{
		pcReallocatedCurrent = ReallocateNodeForLargerData(pcCurrent, pvData, uiDataSize);
	}
	else if (uiDataSize < uiOldDataSize)
	{
		FreeNodeData(pcCurrent);
		pcReallocatedCurrent = ReallocateNodeForSmallerData(pcCurrent, pvData, uiDataSize);
	}
	else
	{
		FreeNodeData(pcCurrent);
		pcReallocatedCurrent = pcCurrent;
		pcReallocatedCurrent->SetData(pvData, uiDataSize);
	}
	return pcReallocatedCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::ReallocateNodeForIndex(CIndexTreeNodeMemory* pcNode, size uiIndex)
{
	CIndexTreeNodeMemory*	pcOldNode;
	size					tNewNodeSize;

	if (pcNode->ContainsIndex(uiIndex))
	{
		return pcNode;
	}

	tNewNodeSize = pcNode->CalculateRequiredNodeSizeForIndex(uiIndex);

	pcOldNode = pcNode;
	pcNode = (CIndexTreeNodeMemory*)Realloc(pcNode, tNewNodeSize);
	if (pcNode)
	{
		pcNode->Contain(uiIndex);

		RemapNodePointers(pcOldNode, pcNode);
		return pcNode;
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
CIndexTreeNodeMemory* CIndexTreeMemory::ReallocateNodeForLargerData(CIndexTreeNodeMemory* pcNode, const void* pvData, size uiDataSize)
{
	size					tNewNodeSize;
	CIndexTreeNodeMemory*	pcOldNode;

	tNewNodeSize = pcNode->CalculateRequiredNodeSizeForData(uiDataSize);

	pcOldNode = pcNode;
	pcNode = (CIndexTreeNodeMemory*)Realloc(pcNode, tNewNodeSize);
	if (pcNode)
	{
		FreeNodeData(pcNode);
		pcNode->SetData(pvData, uiDataSize);

		RemapNodePointers(pcOldNode, pcNode);
		return pcNode;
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
CIndexTreeNodeMemory* CIndexTreeMemory::ReallocateNodeForSmallerData(CIndexTreeNodeMemory* pcNode, const void* pvData, size uiDataSize)
{
	size					tNewNodeSize;
	CIndexTreeNodeMemory*	pcOldNode;

	pcNode->SetData(pvData, uiDataSize);

	tNewNodeSize = pcNode->CalculateRequiredNodeSizeForCurrent();
	pcOldNode = pcNode;
	pcNode = (CIndexTreeNodeMemory*)Realloc(pcNode, tNewNodeSize);
	if (pcNode)
	{
		RemapNodePointers(pcOldNode, pcNode);
		return pcNode;
	}
	else
	{
		//The block is only larger than it need be.
		return pcOldNode;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::ReallocateNodeForRemove(CIndexTreeNodeMemory* pcNode, size uiNewNodeSize)
{
	CIndexTreeNodeMemory* pcOldNode;

	pcOldNode = pcNode;
	pcNode = (CIndexTreeNodeMemory*)Realloc(pcNode, uiNewNodeSize);
	if (pcNode)
	{
		RemapNodePointers(pcOldNode, pcNode);
		return pcNode;
	}
	else
	{
		//The block is only larger than it need be.
		return pcOldNode;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::RemapNodePointers(CIndexTreeNodeMemory* pcOldNode, CIndexTreeNodeMemory* pcNode)
{
	CIndexTreeNodeMemory*		pcParent;

	if (pcOldNode != pcNode)
	{
		pcParent = (CIndexTreeNodeMemory*)pcNode->GetParent();
		if (pcParent)
		{
			pcParent->RemapChildNodes(pcOldNode, pcNode);
		}
		pcNode->SetChildrensParent();

		if (mpcDataOrderer)
		{
			pcNode->RemapDataLinks(pcOldNode, mpcDataOrderer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::SetOldWithCurrent(CIndexTreeNodeMemory* pcParent, size uiIndexInParent)
{
	CIndexTreeNodeMemory*	pcNew;
	CIndexTreeNodeMemory*	pcChildNodeOnParent;
	CIndexTreeNodeMemory*	pcReallocedParent;

	pcChildNodeOnParent = pcParent->Get(uiIndexInParent);
	if (pcChildNodeOnParent == NULL)
	{
		pcNew = AllocateNode(pcParent, uiIndexInParent);
		if (pcNew == NULL)
		{
			return NULL;
		}
		pcReallocedParent = ReallocateNodeForIndex(pcParent, uiIndexInParent);
		if (pcReallocedParent == NULL)
		{
			Free(pcNew);
			return NULL;
		}
		pcReallocedParent->Set(uiIndexInParent, pcNew);
		if (pcReallocedParent != pcParent)
		{
			pcReallocedParent->SetChildrensParent();
		}
		return pcNew;
	}
	else
	{
		return pcChildNodeOnParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Remove(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory*	pcCurrent;

	pcCurrent = GetNode(puiKey, iKeySize);
	if (pcCurrent == NULL)
	{
		return false;
	}
	return Remove(pcCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Remove(CIndexTreeNodeMemory*	pcCurrent)
{
	if (pcCurrent->GetDataSize() == 0)
	{
		return false;
	}

	RemoveReorderData(pcCurrent);
	FreeNodeData(pcCurrent);
	RemoveEmptyNodes(ReallocateNodeForSmallerData(pcCurrent, NULL, 0));

	miSize--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::RemoveEmptyNodes(CIndexTreeNodeMemory* pcNode)
{
	CIndexTreeNodeMemory*	pcParent;
	size					c;

	for (;;)
	{
		pcParent = (CIndexTreeNodeMemory*)pcNode->GetParent();
		if (!pcParent || !pcNode->IsEmpty())
		{
			return;
		}

		c = pcNode->GetIndexInParent();
		if (pcParent == mpcRoot)
		{
			pcParent->ClearIndex(c);
		}
		else if (pcParent->ClearAndUncontain(c))
		{
			pcParent = ReallocateNodeForRemove(pcParent, pcParent->CalculateRequiredNodeSizeForCurrent());
		}
		Free(pcNode);
		pcNode = pcParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::FreeNodeData(CIndexTreeNodeMemory* pcNode)
{
	if (mpcDataFree && pcNode->HasData())
	{
		mpcDataFree->FreeData(GetDataForNode(pcNode));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::FindAll(CArrayVoidPtr* papvElements)
{
	RecurseFindAll(mpcRoot, papvElements);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::RecurseFindAll(CIndexTreeNodeMemory* pcNode, CArrayVoidPtr* papvElements)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	void*					pvData;
	size					uiNumIndexes;

	if (pcNode != NULL)
	{
		pvData = pcNode->GetDataPtr();
		if (pvData != NULL)
		{
			papvElements->Add(pvData);
		}

		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			RecurseFindAll(pcChild, papvElements);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::WriteConfig(CFileWriter* pcFileWriter)
{
	CIndexTreeMemoryConfig				cConfig;
	CLifeInit<CMallocator>				cMalloc;
	CLifeInit<CIndexTreeDataOrderer>	cDataOrderer;
	bool								bResult;

	cMalloc.Init(mpcMalloc, mcMallocLife.MustFree(), mcMallocLife.MustKill());
	cDataOrderer.Init(mpcDataOrderer, mcDataOrdererLife.MustFree(), mcDataOrdererLife.MustKill());
	cConfig.Init(cMalloc, meReverseKey, (int)miMaxDataSize, (int)miMaxKeySize, cDataOrderer);
	bResult = cConfig.Write(pcFileWriter);
	cConfig.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::WriteIndexTreeHeader(CFileWriter* pcFileWriter)
{
	if (!pcFileWriter)
	{
		return false;
	}

	if (!WriteConfig(pcFileWriter))
	{
		return false;
	}

	if (!pcFileWriter->WriteSize(miSize))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Write(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(WriteIndexTreeHeader(pcFileWriter));
	return WriteElements(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::WriteElements(CFileWriter* pcFileWriter)
{
	SIndexTreeMemoryUnsafeIterator	sIter;
	void*							pvData;
	size							iDataSize;
	size							iKeySize;
	bool							bResult;
	uint8							acKey[MAX_KEY_SIZE];
	size							iCount;

	iCount = 0;
	bResult = StartIteration(&sIter, &pvData, &iDataSize);
	while (bResult)
	{
		iKeySize = GetKey(pvData, acKey, MAX_KEY_SIZE);
		bResult = WriteElement(pcFileWriter, acKey, iKeySize, pvData, iDataSize);
		if (!bResult)
		{
			return false;
		}

		bResult = Iterate(&sIter, &pvData, &iDataSize);
		iCount ++;
	}
	return miSize == iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::WriteElement(CFileWriter* pcFileWriter, void* pvKey, size iKeySize, void* pvValue, size iValueSize)
{
	SIndexIOElement		sElement;
	size				iWriteValueSize;

	if (!pcFileWriter->WriteSize(iKeySize))
	{
		return false;
	}
	iWriteValueSize = mpcDataSize->AdjustDataSize(pvValue, iValueSize);
	if (!pcFileWriter->WriteSize(iWriteValueSize))
	{
		return false;
	}
	if (!pcFileWriter->WriteData(pvKey, iKeySize))
	{
		return false;
	}
	sElement.Init(iKeySize, iValueSize, pvValue);
	if (!mpcDataIO->WriteData(pcFileWriter, &sElement))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::WriteData(CFileWriter* pcFileWriter, void* pvData)
{
	SIndexIOElement* sElement;

	sElement = (SIndexIOElement*)pvData;
	return pcFileWriter->WriteData(sElement->pvData, sElement->iValueSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ReadConfig(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	CIndexTreeMemoryConfig	cConfig;
	bool					bResult;

	bResult = cConfig.Read(pcFileReader);
	if (bResult)
	{
		Init(cConfig.GetMalloc(), cConfig.GetKeyReverse(), cConfig.GetMaxDataSize(), cConfig.GetMaxKeySize(), cConfig.GetDataOrderer(), pcDataIO, pcDataSize, pcDataFree);
	}
	cConfig.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Read(CFileReader* pcFileReader)
{
	return Read(pcFileReader, this, this, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Read(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	//Do not call .Init() before Read().

	size	iCount;

	iCount = ReadIndexTreeHeader(pcFileReader, pcDataIO, pcDataSize, pcDataFree);
	if (iCount == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}

	if (!ReadElements(pcFileReader, iCount))
	{
		Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::ReadIndexTreeHeader(CFileReader* pcFileReader)
{
	return ReadIndexTreeHeader(pcFileReader, this, this, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::ReadIndexTreeHeader(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	size	iCount;

	if (!ReadConfig(pcFileReader, pcDataIO, pcDataSize, pcDataFree))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (!pcFileReader->ReadSize(&iCount))
	{
		Kill();
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ReadElements(CFileReader* pcFileReader, size iCount)
{
	size	i;
	bool	bResult;

	for (i = 0; i < iCount; i++)
	{
		bResult = ReadElement(pcFileReader);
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
bool CIndexTreeMemory::ReadElement(CFileReader* pcFileReader)
{
	uint8				acKey[MAX_KEY_SIZE];
	size				iKeySize;
	size				iValueSize;
	SIndexIOElement		sElement;

	if (!pcFileReader->ReadSize(&iKeySize))
	{
		return false;
	}
	if (!pcFileReader->ReadSize(&iValueSize))
	{
		return false;
	}
	//The key's size is the file's: Put checks it too, but the key is read first.  Put checks the value's too, if the
	//tree is to hold it: mpcDataIO may keep it elsewhere.
	if (!ValidateKeySize(iKeySize))
	{
		return false;
	}
	if (!pcFileReader->ReadData(acKey, iKeySize))
	{
		return false;
	}
	sElement.Init(iKeySize, iValueSize, acKey);
	if (!mpcDataIO->ReadData(pcFileReader, &sElement))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ReadData(CFileReader* pcFileReader, void* pvData)
{
	SIndexIOElement* sElement;

	sElement = (SIndexIOElement*)pvData;
	pvData = Put((uint8*)sElement->pvData, sElement->iKeySize, NULL, sElement->iValueSize);
	if (!pvData)
	{
		return false;
	}
	return pcFileReader->ReadData(pvData, sElement->iValueSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::NumElements(void) const
{
	return miSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::SetDataFreeCallback(CDataFree* pcDataFree)
{
	mpcDataFree = pcDataFree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::SetDataIOCallback(CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize)
{
	mpcDataIO = pcDataIO;
	mpcDataSize = pcDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::GetKey(void* pvData, uint8* puiDestKey, size iDestKeySize)
{
	CIndexTreeNodeMemory*	pcNode;

	if (pvData == NULL)
	{
		return 0;
	}

	pcNode = GetNodeForData(pvData);

	GetReorderData(pcNode);

	return GetNodeKey(pcNode, puiDestKey, iDestKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::GetNodeKeySize(CIndexTreeNode* pcNode)
{
	size	iKeySize;

	iKeySize = 0;
	while (pcNode != mpcRoot)
	{
		iKeySize++;
		pcNode = pcNode->GetParent();
	}
	return iKeySize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::GetNodeKey(CIndexTreeNode* pcNode, uint8* puiDestKey, size iDestKeySize)
{
	size	iKeySize;
	size	iLength;

	if (pcNode == NULL)
	{
		return 0;
	}

	iKeySize = 0;
	iLength = 0;
	while (pcNode && pcNode != mpcRoot)
	{
		if (iKeySize < iDestKeySize)
		{
			puiDestKey[iKeySize] = (uint8)pcNode->GetIndexInParent();
			iLength++;
		}
		iKeySize++;
		pcNode = (CIndexTreeNodeMemory*)pcNode->GetParent();
	}

	if (meReverseKey == IKR_No)
	{
		//The key is already reversed by revese node traversal.
		ReverseBytes(puiDestKey, iLength);
	}
	else if (meReverseKey == IKR_Unknown)
	{
		gcLogger.Error2(__METHOD__, " Don't know how to order key bytes for direction [IKR_Unknown].", NULL);
		return false;
	}

	if (iKeySize < iDestKeySize)
	{
		puiDestKey[iKeySize] = 0;
	}

	return iKeySize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::GetNodeDataSize(CIndexTreeNode* pcNode)
{
	if (pcNode->HasData())
	{
		return pcNode->GetDataSize();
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
size CIndexTreeMemory::GetNodeData(CIndexTreeNode* pcNode, void* pvDestData, size iDestDataSize)
{
	void*	pvData;
	size	iDataSize;

	if (pcNode->HasData())
	{
		iDataSize = pcNode->GetDataSize();
		pvData = pcNode->GetDataPtr();
		if (iDataSize > iDestDataSize)
		{
			IndexTreeCopyData(pvDestData, pvData, iDestDataSize);
		}
		else
		{
			IndexTreeCopyData(pvDestData, pvData, iDataSize);
		}
		return iDataSize;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The node to go on from after the key, with the slot to look in next in
// *piIndex (which is left alone if the key is there).  If the key has been
// removed it is the deepest node of its path that is left, and the slot the
// path went on through, which is empty: the walk goes on to the next.
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::GetIteratorNode(uint8* puiKey, size iKeySize, size* piIndex)
{
	CIndexTreeNodeMemory*	pcCurrent;
	CIndexTreeNodeMemory*	pcChild;
	size					i;
	bool					bExecute;

	pcCurrent = mpcRoot;
	bExecute = StartKey(&i, iKeySize);
	while (bExecute)
	{
		pcChild = pcCurrent->Get(puiKey[i]);
		if (pcChild == NULL)
		{
			*piIndex = puiKey[i];
			return pcCurrent;
		}
		pcCurrent = pcChild;
		bExecute = LoopKey(&i, iKeySize);
	}
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize)
{
	SIndexTreeMemoryUnsafeIterator	sIter;
	size							iDataSize;
	bool							bResult;

	psIterator->Init();
	if (mpcRoot == NULL)
	{
		psIterator->Kill();
		return false;  //Never Init'd, or Killed.  An empty tree has nothing to iterate.
	}
	psIterator->iIndex = mpcRoot->GetFirstIndex();

	bResult = StartIteration(&sIter, NULL, NULL, 0, NULL, NULL);
	psIterator->iIndex = sIter.iIndex;

	if (bResult)
	{
		SetIteratorKey(psIterator, sIter.pcNode);
		CopyData((uint8*)puiKey, psIterator->acKey.GetData(), psIterator->iKeyLength, iMaxKeySize);
		SafeAssign(piKeySize, psIterator->iKeyLength);
		if (piDataSize)
		{
			iDataSize = GetNodeDataSize(sIter.pcNode);
			*piDataSize = iDataSize;
		}
		if (pvData)
		{
			GetNodeData(sIter.pcNode, pvData, iMaxDataSize);
		}
	}
	else
	{
		psIterator->Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// False at the end, which frees the iterator's key.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIndexTreeFile's UnsafeIterate, over the memory tree's own nodes and iterator, which CIndexTree doesn't have.
bool CIndexTreeMemory::Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize)
{
	SIndexTreeMemoryUnsafeIterator	sIter;
	size							iDataSize;
	bool							bResult;

	if (!psIterator->IsLive())
	{
		return false;
	}
	sIter.iIndex = psIterator->iIndex;
	sIter.pcNode = GetIteratorNode(psIterator->acKey.GetData(), psIterator->iKeyLength, &sIter.iIndex);

	bResult = Iterate(&sIter, NULL, NULL, 0, NULL, NULL);
	psIterator->iIndex = sIter.iIndex;

	if (bResult)
	{
		SetIteratorKey(psIterator, sIter.pcNode);
		CopyData((uint8*)puiKey, psIterator->acKey.GetData(), psIterator->iKeyLength, iMaxKeySize);
		SafeAssign(piKeySize, psIterator->iKeyLength);
		if (piDataSize)
		{
			iDataSize = GetNodeDataSize(sIter.pcNode);
			*piDataSize = iDataSize;
		}
		if (pvData)
		{
			GetNodeData(sIter.pcNode, pvData, iMaxDataSize);
		}
	}
	else
	{
		psIterator->Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The iterator's key becomes pcNode's (the key array grows if it is long).
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIndexTreeFile's, over the memory tree's own nodes and iterator, which CIndexTree doesn't have.
void CIndexTreeMemory::SetIteratorKey(SIndexTreeMemoryIterator* psIterator, CIndexTreeNodeMemory* pcNode)
{
	psIterator->iKeyLength = GetNodeKeySize(pcNode);
	psIterator->acKey.Resize(psIterator->iKeyLength);
	GetNodeKey(pcNode, psIterator->acKey.GetData(), psIterator->iKeyLength);
}


//////////////////////////////////////////////////////////////////////////
//
// StartIteration does this; an iterator that might be killed before it
// starts needs it first.
//
//////////////////////////////////////////////////////////////////////////
void SIndexTreeMemoryIterator::Init(void)
{
	acKey.Init();
	iKeyLength = 0;
	iIndex = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the key of an iteration that was stopped before its end (an
// iteration that ends frees it).  It can be called more than once.
//
//////////////////////////////////////////////////////////////////////////
void SIndexTreeMemoryIterator::Kill(void)
{
	acKey.Kill();
	iKeyLength = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the iteration has not ended (or been killed).
//
//////////////////////////////////////////////////////////////////////////
bool SIndexTreeMemoryIterator::IsLive(void) const
{
	return acKey.IsEmbedded() || acKey.IsArray();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* piDataSize)
{
	if (mpcRoot == NULL)
	{
		return false;  //Never Init'd, or Killed.  An empty tree has nothing to iterate.
	}

	psIterator->pcNode = mpcRoot;
	psIterator->iIndex = mpcRoot->GetFirstIndex();

	return Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIndexTreeFile's UnsafeIterate, over the memory tree's own nodes and iterator, which CIndexTree doesn't have.
bool CIndexTreeMemory::Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* piDataSize)
{
	void*	pvDataTemp;
	size	iKeySize;

	if (StepNext(psIterator))
	{
		pvDataTemp = psIterator->pcNode->GetDataPtr();
		if (ppvData)
		{
			*ppvData = pvDataTemp;
		}
		if (piDataSize)
		{
			*piDataSize = psIterator->pcNode->GetDataSize();
		}
		if (puiKey)
		{
			iKeySize = GetNodeKey(psIterator->pcNode, puiKey, iMaxKeySize);
			if (piKeySize)
			{
				*piKeySize = iKeySize;
			}
		}
		else if (piKeySize)
		{
			*piKeySize = GetNodeKeySize(psIterator->pcNode);
		}

		GetReorderData(psIterator->pcNode);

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
bool CIndexTreeMemory::StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* piDataSize)
{
	return StartIteration(psIterator, NULL, NULL, miMaxDataSize, ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* piDataSize)
{
	return Iterate(psIterator, NULL, NULL, miMaxDataSize, ppvData, piDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::StepNext(SIndexTreeMemoryUnsafeIterator* psIterator)
{
	CIndexTreeNodeMemory*	pcChild;
	void*					pvData;
	CIndexTreeNodeMemory*	pcParent;

	for (;;)
	{
		pcChild = psIterator->pcNode->Get(psIterator->iIndex);

		if (pcChild != NULL)
		{
			psIterator->pcNode = pcChild;
			psIterator->iIndex = pcChild->GetFirstIndex();

			pvData = pcChild->GetDataPtr();
			if (pvData != NULL)
			{
				return true;
			}
		}
		else
		{
			for (;;)
			{
				psIterator->iIndex++;
				if (psIterator->iIndex > psIterator->pcNode->GetLastIndex())
				{
					pcParent = (CIndexTreeNodeMemory*)psIterator->pcNode->GetParent();
					if (pcParent == NULL)
					{
						return false;
					}
					psIterator->iIndex = pcParent->FindIndex(psIterator->pcNode);
					psIterator->pcNode = pcParent;
				}
				else
				{
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ValidateSize(void)
{
	size iSizeFromRecursion;

	iSizeFromRecursion = RecurseSize(mpcRoot);

	if (miSize != iSizeFromRecursion)
	{
		return false;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ValidateIndexTree(void)
{
	bool bResult;

	bResult = ValidateLimits();
	bResult &= ValidateNodeTree();
	bResult &= ValidateSize();
	bResult &= ValidateParentIndex();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Print(CChars* pszDest, bool bShowFlags, bool bShowSize)
{
	CChars				sz;
	lsize				uiSize;

	sz.Init();
	sz.Append("= [IndexTreeMemory]");
	if (bShowSize)
	{
		uiSize = ByteSize();
		sz.Append("[");
		sz.Append((uint64)uiSize);
		sz.Append("] ");
	}

	sz.Append('=', mpcRoot->NumIndexes() * 2 - sz.Length() + 18);
	pszDest->AppendNewLine(sz);
	sz.Kill();

	PrintChildren(pszDest, bShowFlags, bShowSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz, true, true);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::PrintChildren(CChars* pszDest, bool bShowFlags, bool bShowSize)
{
	CIndexTreeRecursor	cCursor;

	cCursor.Init(mpcRoot);

	DebugNodeChildren(pszDest, mpcRoot, -1, bShowFlags, bShowSize);
	RecursePrintNodes(pszDest, &cCursor, bShowFlags, bShowSize);

	cCursor.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::DebugNodeChildren(CChars* pszDest, CIndexTreeNodeMemory* pcCurrent, size uiIndexFromParent, bool bShowFlags, bool bShowSize)
{
	CChars	szMemory;
	CChars	sz;
	CChars	szFlags;

	szMemory.Init();
	pcCurrent->PrintDescription(&szMemory, uiIndexFromParent);

	szFlags.Init();
	if (bShowFlags)
	{
		szFlags.Append(" (");
		pcCurrent->GetFlagsString(&szFlags);
		szFlags.Append(")");
	}
	if (bShowSize)
	{
		szFlags.Append(" [");
		szFlags.Append(pcCurrent->CalculateRequiredNodeSizeForCurrent());
		szFlags.Append("]");
	}

	sz.Init();
	sz.Append(" Memory: ");
	sz.Append(szMemory);
	sz.Append(&szFlags);
	pszDest->AppendNewLine(sz);
	sz.Kill();

	szFlags.Kill();
	szMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::RecursePrintNodes(CChars* pszDest, CIndexTreeRecursor* pcCursor, bool bShowFlags, bool bShowSize)
{
	CIndexTreeNodeMemory*	pcNode;
	size					i;
	size					iKeySize;
	CIndexTreeNodeMemory*	pcChild;
	CStackMemory<32>		cStack;
	uint8*					pvKey;
	CChars					szKey;
	bool					bHasNodes;
	bool					bHasData;
	size					iFirst;
	size					iLast;

	pcNode = (CIndexTreeNodeMemory*)pcCursor->GetNode();
	if (pcNode != NULL)
	{
		bHasNodes = pcNode->HasNodes();
		bHasData = pcNode->HasData();
		if (bHasData)
		{
			iKeySize = GetNodeKeySize(pcNode);
			pvKey = (uint8*)cStack.Init(iKeySize);
			GetNodeKey(pcNode, pvKey, iKeySize);

			szKey.Init("Key: ------------- [");
			szKey.AppendData2((const char*)pvKey, iKeySize);
			szKey.Append("] -------------");
			pszDest->AppendNewLine(szKey);
			szKey.Kill();

			DebugKey(pszDest, pvKey, iKeySize, true, bShowFlags, bShowSize, false);
			cStack.Kill();
		}

		if (bHasNodes)
		{
			iFirst = pcNode->GetFirstIndex();
			iLast = pcNode->GetLastIndex();
			for (i = iFirst; i <= iLast; i++)
			{
				pcChild = pcNode->Get(i);
				pcCursor->Push(pcChild, (uint8)i);
				RecursePrintNodes(pszDest, pcCursor, bShowFlags, bShowSize);
			}
		}
	}
	pcCursor->Pop();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeMemory::DebugKey(CChars* pszDest, uint8* puiKey, size iKeySize, bool bSkipRoot, bool bShowFlags, bool bShowSize, bool bKeyAlreadyReversed)
{
	CIndexTreeNodeMemory*	pcCurrent;
	size					c;
	size					i;
	bool					bExecute;

	pcCurrent = mpcRoot;

	if (!bSkipRoot)
	{
		DebugNodeChildren(pszDest, pcCurrent, -1, bShowFlags, bShowSize);
	}

	if (bKeyAlreadyReversed)
	{
		i = 0;
		bExecute = i < iKeySize;
	}
	else
	{
		bExecute = StartKey(&i, iKeySize);
	}

	while (bExecute)
	{
		c = ((uint8*)puiKey)[i];
		if (pcCurrent != NULL)
		{
			pcCurrent = DebugNode(pszDest, pcCurrent, c, bShowFlags, bShowSize);
		}
		else
		{
			pszDest->Append("Broken Node!");
			pszDest->AppendNewLine();
		}

		if (bKeyAlreadyReversed)
		{
			i++;
			bExecute = i < iKeySize;
		}
		else
		{
			bExecute = LoopKey(&i, iKeySize);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeMemory* CIndexTreeMemory::DebugNode(CChars* pszDest, CIndexTreeNodeMemory* pcParent, size uiIndexInParent, bool bShowFlags, bool bShowSize)
{
	CIndexTreeNodeMemory* pcChild;

	pcChild = pcParent->Get(uiIndexInParent);
	if (pcChild)
	{
		DebugNodeChildren(pszDest, pcChild, uiIndexInParent, bShowFlags, bShowSize);
		return pcChild;
	}
	else
	{
		//Data for key does not exist.
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::RecurseSize(void)
{
	return RecurseSize(mpcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::RecurseSize(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	size					uiNumIndexes;
	size					uiCount;

	uiCount = 0;

	if (pcNode != NULL)
	{
		if (pcNode->HasData())
		{
			uiCount++;
		}

		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			uiCount += RecurseSize(pcChild);
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeMemory::ByteSize(void)
{
	return RecurseByteSize(mpcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeMemory::RecurseByteSize(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	lsize					uiSize;
	size					uiNumIndexes;

	uiSize = 0;
	if (pcNode != NULL)
	{
		uiSize += pcNode->CalculateRequiredNodeSizeForCurrent();

		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			uiSize += RecurseByteSize(pcChild);
		}
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ValidateLimits(void)
{
	CIndexTreeRecursor	cCursor;
	bool				bResult;

	cCursor.Init(mpcRoot);
	bResult = RecurseValidateLimits(&cCursor);
	cCursor.Kill();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::RecurseValidateLimits(CIndexTreeRecursor* pcCursor)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	size					iFirst;
	size					iLast;
	bool					bResult;
	CIndexTreeNodeMemory*	pcFirst;
	CIndexTreeNodeMemory*	pcLast;
	CIndexTreeNodeMemory*	pcNode;

	pcNode = (CIndexTreeNodeMemory*)pcCursor->GetNode();
	if (pcNode != NULL)
	{
		if (pcNode->HasNodes())
		{
			iFirst = pcNode->GetFirstIndex();
			iLast = pcNode->GetLastIndex();

			if (pcNode != mpcRoot)
			{
				if (!pcNode->ContainsIndex(iFirst))
				{
					pcCursor->GenerateBad();
					gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] for key [", pcCursor->GetBadKey(), "] did not contain first index [", SizeToString(iFirst), "].", NULL);
					return false;
				}
				if (!pcNode->ContainsIndex(iLast))
				{
					pcCursor->GenerateBad();
					gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] for key [", pcCursor->GetBadKey(), "] did not contain last index [", SizeToString(iLast), "].", NULL);
					return false;
				}

				pcFirst = pcNode->Get(iFirst);
				if (pcFirst == NULL)
				{
					pcCursor->GenerateBad();
					gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] for key [", pcCursor->GetBadKey(), "] first child [", SizeToString(iFirst), "] was NULL.", NULL);
					return false;
				}

				pcLast = pcNode->Get(iLast);
				if (pcLast == NULL)
				{
					pcCursor->GenerateBad();
					gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] for key [", pcCursor->GetBadKey(), "] last child [", SizeToString(iLast), "] was NULL.", NULL);
					return false;
				}
			}

			for (i = iFirst; i <= iLast; i++)
			{
				pcChild = pcNode->Get(i);
				pcCursor->Push(pcChild, (uint8)i);
				bResult = RecurseValidateLimits(pcCursor);
				if (!bResult)
				{
					pcCursor->Pop();
					return false;
				}
			}
		}
	}
	pcCursor->Pop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ValidateParentIndex(void)
{
	CIndexTreeRecursor	cCursor;
	bool				bResult;

	cCursor.Init(mpcRoot);
	bResult = RecurseValidateParentIndex(&cCursor);
	cCursor.Kill();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::RecurseValidateParentIndex(CIndexTreeRecursor* pcCursor)
{
	CIndexTreeNodeMemory*	pcNode;
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	bool					bResult;
	CIndexTreeNodeMemory*	pcChildsParent;
	size					uiIndexInParent;
	size					iFirst;
	size					iLast;

	pcNode = (CIndexTreeNodeMemory*)pcCursor->GetNode();
	if (pcNode != NULL)
	{
		if (pcNode->HasNodes())
		{
			iFirst = pcNode->GetFirstIndex();
			iLast = pcNode->GetLastIndex();
			for (i = iFirst; i <= iLast; i++)
			{
				pcChild = pcNode->Get(i);
				if (pcChild != NULL)
				{
					pcChildsParent = (CIndexTreeNodeMemory*)pcChild->GetParent();
					if (pcChildsParent != pcNode)
					{
						pcCursor->GenerateBad();
						gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] points to the wrong parent node.", NULL);
						return false;
					}

					uiIndexInParent = pcChild->GetIndexInParent();
					if (uiIndexInParent != i)
					{
						pcCursor->GenerateBad();
						gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] points to the wrong parent node.", NULL);
						return false;
					}
				}
			}

			iFirst = pcNode->GetFirstIndex();
			iLast = pcNode->GetLastIndex();
			for (i = iFirst; i <= iLast; i++)
			{
				pcChild = pcNode->Get(i);
				pcCursor->Push(pcChild, (uint8)i);
				bResult = RecurseValidateParentIndex(pcCursor);
				if (!bResult)
				{
					pcCursor->Pop();
					return false;
				}
			}

		}
	}
	pcCursor->Pop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::ValidateNodeTree(void)
{
	CIndexTreeRecursor	cCursor;
	bool				bResult;

	cCursor.Init(mpcRoot);
	bResult = RecurseValidateNodeTree(&cCursor);
	cCursor.Kill();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::RecurseValidateNodeTree(CIndexTreeRecursor* pcCursor)
{
	CIndexTreeNodeMemory*	pcNode;
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	bool					bResult;
	CIndexTreeNodeMemory*	pcBackNode;
	size					iCount;
	size					iFirst;
	size					iLast;

	pcNode = (CIndexTreeNodeMemory*)pcCursor->GetNode();
	if (pcNode != NULL)
	{
		if (pcNode->GetIndexTree() != this)
		{
			pcCursor->GenerateBad();
			gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] does not point back into its Index Tree.", NULL);
			return false;
		}

		pcBackNode = pcNode;
		iCount = 0;
		while (pcBackNode != mpcRoot)
		{
			pcBackNode = pcBackNode->GetParent();
			iCount++;
			if (iCount > MAX_KEY_SIZE)
			{
				pcCursor->GenerateBad();
				gcLogger.Error2(__METHOD__, " Node [", pcCursor->GetBadNode(), "] does not point back to its root node.", NULL);
				return false;
			}
		}

		if (pcNode->HasNodes())
		{
			iFirst = pcNode->GetFirstIndex();
			iLast = pcNode->GetLastIndex();
			for (i = iFirst; i <= iLast; i++)
			{
				pcChild = pcNode->Get(i);
				pcCursor->Push(pcChild, (uint8)i);
				bResult = RecurseValidateNodeTree(pcCursor);
				if (!bResult)
				{
					pcCursor->Pop();
					return false;
				}
			}

		}
	}
	pcCursor->Pop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeMemory::HasKey(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory* pcNode;

	pcNode = GetNode(puiKey, iKeySize);
	if (pcNode == NULL)
	{
		return false;
	}

	if (pcNode->HasData())
	{
		HasKeyReorderData(pcNode);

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
size CIndexTreeMemory::GetDataSize(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeMemory* pcNode;

	pcNode = GetNode(puiKey, iKeySize);
	if (pcNode == NULL)
	{
		return 0;
	}

	//A node that is only on the way to longer keys has no data to reorder.
	if (pcNode->HasData())
	{
		GetReorderData(pcNode);
	}

	return pcNode->GetDataSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::AdjustDataSize(void* pvValue, size iValueSize)
{
	return iValueSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::NumAllocatedNodes(void)
{
	return RecurseNumNodes(mpcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::RecurseNumNodes(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	size					uiNumIndexes;

	if (pcNode != NULL)
	{
		size count = 1;
		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			count += RecurseNumNodes(pcChild);
		}
		return count;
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
size CIndexTreeMemory::CountListSize(void)
{
	return RecurseCountListSize(mpcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::RecurseCountListSize(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	size					uiNumIndexes;
	size					uiCount;

	if (pcNode != NULL)
	{
		uiNumIndexes = pcNode->NumIndexes();
		uiCount = uiNumIndexes;
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			uiCount += RecurseCountListSize(pcChild);
		}
		return uiCount;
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
size CIndexTreeMemory::NonNullElements(void)
{
	return RecurseNonNullElements(mpcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeMemory::RecurseNonNullElements(CIndexTreeNodeMemory* pcNode)
{
	size					i;
	CIndexTreeNodeMemory*	pcChild;
	void*					pvData;
	size					uiNumIndexes;
	size					uiCount;

	uiCount = 0;
	if (pcNode != NULL)
	{
		pvData = pcNode->GetDataPtr();
		if (pvData != NULL)
		{
			uiCount++;
		}

		uiNumIndexes = pcNode->NumIndexes();
		for (i = 0; i < uiNumIndexes; i++)
		{
			pcChild = pcNode->GetNode(i);
			uiCount += RecurseNonNullElements(pcChild);
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIndexIOElement::Init(size iKeySize, size iValueSize, void* pvData)
{
	this->iKeySize = iKeySize;
	this->iValueSize = iValueSize;
	this->pvData = pvData;
}

