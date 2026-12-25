#ifndef __INDEX_TREE_WRITER_H__
#define __INDEX_TREE_WRITER_H__
#include "IndexTreeMemory.h"


class CIndexTreeFile;
class CIndexTreeNodeFile;


//Writes a CIndexTreeMemory to a directory as a CIndexTreeFile's files.
class CIndexTreeWriter
{
public:
	bool	Write(CIndexTreeMemory* pcIndexTree, char* szDirectory);

protected:
	bool	RecurseAllocate(CIndexTreeNodeMemory* pcMemoryNode, CIndexTreeFile* pcFileTree, CIndexTreeNodeFile* pcFileNode);
	bool	RecurseWrite(CIndexTreeFile* pcFileTree, CIndexTreeNodeFile* pcFileNode);
};

#endif // __INDEX_TREE_WRITER_H__

