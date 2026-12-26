#include "Logger.h"
#include "StackMemory.h"
#include "IntegerHelper.h"
#include "IndexTree.h"
#include "IndexTreeNode.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTree::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size uiSizeofNode, size uiSizeofDataNode, size uiSizeofNodePtr, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	bool bResult;

	cMalloc.ConfigureLife(&mcMallocLife, &mpcMalloc);

	meReverseKey = eKeyReverse;
	muiSizeofNode = uiSizeofNode;
	muiSizeofDataNode = uiSizeofDataNode;
	muiSizeofNodePtr = uiSizeofNodePtr;
	bResult = true;
	if ((iMaxKeySize == 0) || (iMaxKeySize > MAX_KEY_SIZE))
	{
		gcLogger.Error2(__METHOD__, " Max Key size [", SizeToString(iMaxKeySize), "] must be positive and <= [", SizeToString(MAX_KEY_SIZE), "].", NULL);
		iMaxKeySize = MAX_KEY_SIZE;
		bResult = false;
	}
	if ((iMaxDataSize == 0) || (iMaxDataSize > MAX_DATA_SIZE))
	{
		gcLogger.Error2(__METHOD__, " Data size [", SizeToString(iMaxDataSize), "] must be positive and <= [", SizeToString(MAX_DATA_SIZE), "].", NULL);
		iMaxDataSize = MAX_DATA_SIZE;
		bResult = false;
	}
	miMaxDataSize = iMaxDataSize;
	miMaxKeySize = iMaxKeySize;

	cDataOrderer.ConfigureLife(&mcDataOrdererLife, &mpcDataOrderer);
	if (mpcDataOrderer)
	{
		mpcDataOrderer->SetIndexTree(this);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::ClearFields(void)
{
	mpcMalloc = NULL;
	mpcDataOrderer = NULL;

	meReverseKey = IKR_Unknown;
	muiSizeofNode = 0;
	muiSizeofNodePtr = 0;
	muiSizeofDataNode = 0;
	miMaxDataSize = 0;
	miMaxKeySize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::_Init(void)
{
	mcDataOrdererLife._Init();
	mcMallocLife._Init();

	ClearFields();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::Kill(void)
{
	mcDataOrdererLife.Kill();
	mcMallocLife.Kill();

	ClearFields();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexTree::Malloc(lsize uiSize)
{
	return mpcMalloc->Malloc(uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::Free(void* pv)
{
	mpcMalloc->Free(pv);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexTree::Realloc(void* pv, lsize uiSize)
{
	return mpcMalloc->Realloc(pv, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::SizeofNode(void) const
{
	return muiSizeofNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::SizeofDataNode(void)
{
	return muiSizeofDataNode;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::SizeofNodePtr(void) const
{
	return muiSizeofNodePtr;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::FreeNode(CIndexTreeNode* pcNode)
{
	Free(pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTree::ValidatePut(size iKeySize, size iDataSize)
{
	if (!ValidateKeySize(iKeySize))
	{
		return false;
	}
	if ((iDataSize == 0) || (iDataSize > miMaxDataSize))
	{
		gcLogger.Error2(__METHOD__, "Data size [", SizeToString(iDataSize), "] must be positive and <= [", SizeToString(miMaxDataSize), "].", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTree::ValidateKeySize(size iKeySize)
{
	if ((iKeySize == 0) || (iKeySize > miMaxKeySize))
	{
		gcLogger.Error2(__METHOD__, "Key size [", SizeToString(iKeySize), "] must be positive and <= [", SizeToString(miMaxKeySize), "].", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::InsertReorderData(CIndexTreeNode* pcNode)
{
	if (mpcDataOrderer)
	{
		mpcDataOrderer->New(pcNode->GetNodeData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::GetReorderData(CIndexTreeNode* pcNode)
{
	if (mpcDataOrderer)
	{
		mpcDataOrderer->Get(pcNode->GetNodeData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::PutReorderData(CIndexTreeNode* pcNode)
{
	if (mpcDataOrderer)
	{
		mpcDataOrderer->Put(pcNode->GetNodeData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::RemoveReorderData(CIndexTreeNode* pcNode)
{
	if (mpcDataOrderer)
	{
		mpcDataOrderer->Remove(pcNode->GetNodeData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::HasKeyReorderData(CIndexTreeNode* pcNode)
{
	if (mpcDataOrderer)
	{
		mpcDataOrderer->HasKey(pcNode->GetNodeData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::CalculateRootNodeSize(void)
{
	return CalculateNodeSize(MAX_UINT8 + 1, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::CalculateNodeSize(size iRequiredIndices, size iDataSize)
{
	if (iDataSize == 0)
	{
		return SizeofNode() + iRequiredIndices * SizeofNodePtr();
	}
	else
	{
		return SizeofDataNode() + iDataSize + iRequiredIndices * SizeofNodePtr();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EIndexKeyReverse CIndexTree::ReverseKeys(void)
{
	return meReverseKey;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTree::StartKey(size* pi, size iKeySize)
{
	if (meReverseKey == IKR_No)
	{
		*pi = 0;
		return iKeySize != 0;
	}
	else if (meReverseKey == IKR_Yes)
	{
		if (iKeySize == 0)
		{
			*pi = 0;;
			return false;
		}
		else
		{
			*pi = iKeySize - 1;
			return true;
		}
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Don't know how to start key traversal for key direction [IKR_Unknown].", NULL);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTree::LoopKey(size* pi, size iKeySize)
{
	if (meReverseKey == IKR_No)
	{
		if (iKeySize == 0)
		{
			return false;
		}
		else
		{
			(*pi)++;
			return *pi < iKeySize;
		}
	}
	else if (meReverseKey == IKR_Yes)
	{
		if ((*pi == 0) || (iKeySize == 0))
		{
			return false;;
		}
		else
		{
			(*pi)--;
			return true;
		}
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Don't know how to loop key traversal for key direction [IKR_Unknown].", NULL);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNode* CIndexTree::GetNodeForDataNode(CIndexTreeDataNode* pcDataNode)
{
	return (CIndexTreeNode*)RemapSinglePointer(pcDataNode, -(ptrdiff_t)muiSizeofNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNode* CIndexTree::GetNodeForData(void* pvData)
{
	return (CIndexTreeNode*)RemapSinglePointer(pvData, -(ptrdiff_t)muiSizeofDataNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexTree::GetDataForNode(CIndexTreeNode* pcNode)
{
	return RemapSinglePointer(pcNode, muiSizeofDataNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTree::GetNodeKey(CIndexTreeNode* pcNode, CArrayChar* pacKey)
{
	size				iNodeSize;
	CStackMemory<2 KB>	cTemp;
	char*				szKey;

	if (pcNode != NULL)
	{
		iNodeSize = GetNodeKeySize(pcNode);
		szKey = (char*)cTemp.Init(iNodeSize);
		GetNodeKey(pcNode, (uint8*)szKey, iNodeSize);

		pacKey->Add(szKey, iNodeSize);

		cTemp.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeDataOrderer* CIndexTree::GetDataOrderer(void) const
{
	return mpcDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMallocator* CIndexTree::GetMalloc(void) const
{
	return mpcMalloc;
}


//////////////////////////////////////////////////////////////////////////
//
// The key of pcNode, whose bytes are the places of it and its parents below pcRoot in theirs.
// Of a key too long for puiDestKey it is the bytes nearest pcNode.
//
//////////////////////////////////////////////////////////////////////////
size CIndexTree::GetNodeKeyBelow(CIndexTreeNode* pcNode, CIndexTreeNode* pcRoot, uint8* puiDestKey, size iDestKeySize)
{
	size	iKeySize;
	size	iLength;

	if (pcNode == NULL)
	{
		return 0;
	}
	if (meReverseKey == IKR_Unknown)
	{
		gcLogger.Error2(__METHOD__, " Don't know how to order key bytes for direction [IKR_Unknown].", NULL);
		return 0;
	}

	iKeySize = 0;
	iLength = 0;
	while (pcNode && (pcNode != pcRoot))
	{
		if (iKeySize < iDestKeySize)
		{
			puiDestKey[iLength] = (uint8)pcNode->GetIndexInParent();
			iLength++;
		}
		iKeySize++;
		pcNode = pcNode->GetParent();
	}

	if (meReverseKey == IKR_No)
	{
		//The key is already reversed by reverse node traversal.
		ReverseBytes(puiDestKey, iLength);
	}

	if (iKeySize < iDestKeySize)
	{
		puiDestKey[iKeySize] = 0;
	}

	return iKeySize;
}

