#ifndef __INDEX_TREE_NODE_FILE_H__
#define __INDEX_TREE_NODE_FILE_H__
#include "FileIndex.h"
#include "IndexTreeNode.h"
#include "IndexTreeFileDataCallback.h"
#include "IndexTreeChildNode.h"


#define INDEX_TREE_NODE_RECORD_HEADER	14	//The bytes of a node's record before its data: sizes, indexes and flags.


//A node of the index tree on disk, as held in memory: its children and its data.
class CIndexTreeNodeFile : public CIndexTreeNode
{
private:
	CFileDataIndex			mcFileIndex;  //The node as last written: a dirty node's is out of date until it is written again.

public:
	void					Init(CIndexTree* pcIndexTree, CIndexTreeNodeFile* pcParent, size uiFirstIndex, size uiLastIndex, CFileDataIndex cFileIndex, size uiIndexInParent);
	void					Init(CIndexTree* pcIndexTree, CIndexTreeNodeFile* pcParent, size uiFirstIndex, size uiLastIndex, size uiIndexInParent);
	void					Init(CIndexTree* pcIndexTree, CIndexTreeNodeFile* pcParent, size uiFirstIndex, size uiLastIndex, size uiDataSize, size uiIndexInParent);
	void					Init(CIndexTree* pcIndexTree, CIndexTreeNodeFile* pcParent, CFileDataIndex cFileIndex, size uiIndexInParent);
	void					Init(CIndexTree* pcIndexTree, CIndexTreeNodeFile* pcParent, size uiIndexInParent);

	size					InitFromBuffer(void* pvBuffer, size iMaxBufferSize, CIndexTreeFileDataCallback* pcCallback);

	void					SetFileIndex(uint32 uiFile, uint32 uiIndex);
	CFileDataIndex*			GetFileIndex(void);

	CIndexTreeChildNode*	Get(size uiIndex);
	bool					SetFile(size uiIndex, CFileDataIndex cFileNode);
	bool					SetMemory(size uiIndex, CIndexTreeNodeFile* pcNode);

	bool					ClearIndex(size uiIndex);
	bool					ClearIndexAndUncontain(size uiIndex);

	CIndexTreeChildNode*	GetNode(size i);
	CIndexTreeChildNode*	GetNodes(void);
	size					NumValidIndexes(void);
	size					NumValidMemoryIndexes(void);

	void					RemapChildNodes(CIndexTreeNodeFile* pcOldNode, CIndexTreeNodeFile* pcNewNode);

	size					FindPrevLastIndex(void);
	size					FindNextFirstIndex(void);

	void					SetChildrensParent(void);

	size					CalculateNodeSize(void);
	size					CalculateDataBufferSize(CIndexTreeFileDataCallback* pcCallback);
	size					CalculateFileSize(CIndexTreeFileDataCallback* pcCallback);
	size					WriteToBuffer(void* pvBuffer, size iBufferSize, CIndexTreeFileDataCallback* pcCallback);

	bool					HasFile(void) const;
	bool					HasOnlyFileNodes(void);
	bool					HasChildWithFlags(size uiFlags);
	bool					ConvertToFileNode(CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		GetValidMemoryNode(size iIndex);

	bool					ValidateNodesEmpty(void);
	bool					ValidateParent(void);
	void					Print(CChars* psz, bool bHex);
	void					Dump(void);

protected:
	bool					Uncontain(size uiIndex);
};


#endif // __INDEX_TREE_NODE_FILE_H__

