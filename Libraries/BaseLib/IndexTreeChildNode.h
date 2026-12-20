#ifndef __INDEX_TREE_CHILD_NODE_H__
#define __INDEX_TREE_CHILD_NODE_H__
#include "FileIndex.h"


#define INDEX_TREE_FILE_NODE_UNALLOCATED	0xFFFFFFFF
#define INDEX_TREE_FILE_NODE_UNALLOCATED_BYTE	0xFF  //Each byte of INDEX_TREE_FILE_NODE_UNALLOCATED (nodes are cleared with it).
#define INDEX_TREE_FILE_NODE_MEMORY			0x01010101
#define INDEX_TREE_FILE_NODE_FILE			0x02020202


class CIndexTreeNodeFile;
//One child slot of a CIndexTreeNodeFile: empty, a node in memory or one on disk.
class CIndexTreeChildNode
{
public:
	uint32		iType;
	union
	{
		CFileDataIndex				mcFile;
		CIndexTreeNodeFile*			mpcMemory;
	} u;

	void	Init(CFileDataIndex cFile);
	void	Init(CFileDataIndex* pcFile);
	void	Init(uint32 uiFile, uint32 uiIndex);
	void	Init(CIndexTreeNodeFile* pcMemory);
	void	Clear(void);

	bool	IsValid(void) const;
	bool	IsMemory(void) const;
	bool	IsFile(void) const;
	bool	IsUnallocated(void) const;
};


#endif // __INDEX_TREE_CHILD_NODE_H__

