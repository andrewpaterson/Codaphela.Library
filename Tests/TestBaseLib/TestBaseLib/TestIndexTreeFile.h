#ifndef __TEST_INDEX_TREE_FILE_H__
#define __TEST_INDEX_TREE_FILE_H__
#include "BaseLib/IndexTreeFile.h"


class CTestIndexTreeFile : public CIndexTreeFile
{
public:
	void FakeInit(EIndexKeyReverse eKeyReverse)
	{
		CIndexTree::Init(LifeLocal<CMallocator>(&gcSystemAllocator), eKeyReverse, sizeof(CIndexTreeNodeFile), sizeof(CIndexTreeNodeFile) + sizeof(CIndexTreeDataNode), sizeof(CIndexTreeChildNode), MAX_DATA_SIZE, MAX_KEY_SIZE, LifeNull<CIndexTreeDataOrderer>());
		mpcRoot = NULL;
		mpcDurableFileControl = NULL;
	}

	lsize ByteSize(void)
	{
		return CIndexTreeFile::ByteSize();
	}

	lsize GetUserMemorySize(void)
	{
		return CIndexTreeFile::ByteSize();
	}
	lsize GetSystemMemorySize(void)
	{
		return CIndexTreeFile::GetSystemMemorySize();
	}

	CIndexedFiles* GetIndexFiles(void)
	{
		return CIndexTreeFile::GetIndexFiles();
	}

	void GetFiles(CArrayIndexedFilePtr* pac)
	{
		return CIndexTreeFile::GetFiles(pac);
	}

	CIndexedFile* GetFile(int iFile)
	{
		return CIndexTreeFile::GetFile(iFile);
	}

	uint32 NumNodes(void)
	{
		return CIndexTreeFile::NumNodes();
	}

	lsize NumMemoryNodes(void)
	{
		return CIndexTreeFile::NumMemoryNodes();
	}

	lsize NumMemoryElements(void)
	{
		return CIndexTreeFile::NumMemoryElements();
	}

	bool ValidateIndexTree(bool bReadNodes)
	{
		return CIndexTreeFile::ValidateIndexTree(bReadNodes);
	}

	bool ValidateIndexTree(void)
	{
		return CIndexTreeFile::ValidateIndexTree();
	}

	bool ValidateKey(void* pvKey, size iKeySize)
	{
		return CIndexTreeFile::ValidateKey((uint8*)pvKey, iKeySize);
	}

	CIndexTreeNodeFile* GetNode(const void* pvKey, size iKeySize)
	{
		return CIndexTreeFile::GetNode((uint8*)pvKey, iKeySize);
	}

	size GetNodeKeySize(CIndexTreeNodeFile* pcNode)
	{
		return CIndexTreeFile::GetNodeKeySize(pcNode);
	}

	size GetNodeKey(CIndexTreeNodeFile* pcNode, uint8* pvDestKey, size iDestKeySize)
	{
		return CIndexTreeFile::GetNodeKey(pcNode, pvDestKey, iDestKeySize);
	}

	CIndexTreeNodeFile* GetRoot(void)
	{
		return CIndexTreeFile::GetRoot();
	}

	void GetNodeKey(CIndexTreeNodeFile* pcNode, CArrayChar* pacKey)
	{
		CIndexTree::GetNodeKey(pcNode, pacKey);
	}

	CIndexTreeNodeFile* GetMemoryNode(uint8* puiKey, size iKeySize)
	{
		return CIndexTreeFile::GetMemoryNode(puiKey, iKeySize);
	}

	size WriteNodeToBuffer(CIndexTreeNodeFile* pcNode, void* pvBuffer, size uiBufferSize)
	{
		return pcNode->WriteToBuffer(pvBuffer, uiBufferSize, mpcDataCallback);
	}

	CIndexTreeNodeFile* AllocateNodeFromBuffer(CIndexTreeNodeFile* pcParent, size uiIndexInParent, void* pvBuffer, int iMaxBufferSize)
	{
		return CIndexTreeFile::AllocateNodeFromBuffer(pcParent, uiIndexInParent, pvBuffer, iMaxBufferSize);
	}

	void FreeNode(CIndexTreeNodeFile* pcNode)
	{
		CIndexTreeFile::FreeNode(pcNode);
	}

	CIndexTreeNodeFile* ReadNode(CIndexTreeNodeFile* pcParent, size uiIndexInParent)
	{
		return CIndexTreeFile::ReadNode(pcParent, uiIndexInParent);
	}

	CIndexTreeNodeFile* ReadMemoryNode(CIndexTreeNodeFile* pcParent, size uiIndexInParent)
	{
		return CIndexTreeFile::ReadMemoryNode(pcParent, uiIndexInParent);
	}

	CIndexTreeNodeFile* ParentPut(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiDataSize)
	{
		return CIndexTreeFile::ParentPut(pcParent, uiIndexInParent, uiDataSize);
	}

	CIndexTreeNodeFile* ParentPut(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiDataSize, uint8 uiFirstIndex, uint8 uiLastIndex)
	{
		return CIndexTreeFile::ParentPut(pcParent, uiIndexInParent, uiDataSize, uiFirstIndex, uiLastIndex);
	}

	bool ValidateLimits(void)
	{
		return CIndexTreeFile::ValidateLimits(false);
	}

	void DebugKey(CChars* pszDest, const char* szKey)
	{
		CIndexTreeFile::DebugKey(pszDest, (uint8*)szKey, strlen(szKey), true, false, false, false);
	}

	void PrintNodeFileIndexes(CIndexTreeNodeFile* pcNode, CChars* pszDest)
	{
		CIndexTreeFile::PrintNodeFileIndexes(pcNode, pszDest);
	}

	bool FlushDeleted(void)
	{
		return CIndexTreeFile::FlushDeleted();
	}

	CListCharsMinimal* GetNodesStringKeys(CArrayVoidPtr* apvNodes)
	{
		return CIndexTreeFile::GetNodesStringKeys(apvNodes);
	}
};


#endif // __TEST_INDEX_TREE_FILE_H__


