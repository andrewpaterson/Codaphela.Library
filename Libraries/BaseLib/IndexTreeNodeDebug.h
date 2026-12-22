#ifndef __INDEX_TREE_NODE_DEBUG_H__
#define __INDEX_TREE_NODE_DEBUG_H__
#include "Chars.h"
#include "IndexTreeNode.h"


//Text of a bad node and its key, for the errors an index tree's checks log.
class CIndexTreeNodeDebug
{
protected:
	CChars	mszBadKey;
	CChars	mszBadNode;

public:
	void	Init(void);
	void	Kill(void);

	void		GenerateBad(CIndexTreeNode* pcCurrent, CArrayChar* acKey);
	const char*	GetBadKey(void) const;
	const char*	GetBadNode(void) const;

protected:
	void	GenerateBadNode(CIndexTreeNode* pcCurrent, bool bHex);
	bool	GenerateBadKey(CArrayChar* acKey);
};


#endif // __INDEX_TREE_NODE_DEBUG_H__

