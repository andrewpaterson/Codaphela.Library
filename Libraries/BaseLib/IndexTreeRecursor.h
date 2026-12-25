#ifndef __INDEX_TREE_RECURSOR_H__
#define __INDEX_TREE_RECURSOR_H__
#include "ArrayChar.h"
#include "ArrayTemplatePtr.h"
#include "IndexTreeNodeDebug.h"


//The key and node buffers start at this size and only ever grow, so recursing up and down the tree does not
//reallocate them.
#define INDEX_TREE_RECURSOR_KEY_CHUNK_SIZE	64


//The node a recursive walk of an index tree is at, and the key down to it.
class CIndexTreeRecursor : public CIndexTreeNodeDebug
{
protected:
	CArrayChar							macKey;
	CArrayTemplatePtr<CIndexTreeNode>	mapcParents;  //The node each Push left, the last one the current node's parent.
	CIndexTreeNode*						mpcCurrent;

public:
	void				Init(CIndexTreeNode* pcRoot);
	void				Kill(void);

	bool				Push(CIndexTreeNode* pcChild, uint8 c);
	void				Pop(void);

	void				GenerateBad(void);

	CIndexTreeNode*		GetNode(void) const;

	void				GetKey(void* pc, size* piKeySize, size uiMaxKeySize);
	size				GetKeySize(void) const;
};


#endif // __INDEX_TREE_RECURSOR_H__

