#ifndef __INDEX_TREE_DATA_NODE_H__
#define __INDEX_TREE_DATA_NODE_H__
#include "PrimitiveTypes.h"
#include "LinkedList.h"


//The head of an index tree node's data: its size and its place in the order.
class CIndexTreeDataNode
{
protected:
	SLLNode		msListNode;
	uint16		muiDataSize;   // Size of object "pointed" to by this node.  The object is small: usually a OIndex, a pointer or a CFileId.

public:
	void		Init(size uiDataSize);
	void		Kill(void);

	size		GetDataSize(void) const;
	void		SetDataSize(size uiDataSize);
	SLLNode*	GetListNode(void);
};


#endif // __INDEX_TREE_DATA_NODE_H__

