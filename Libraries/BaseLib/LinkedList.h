#ifndef __LINKED_LIST_H__
#define __LINKED_LIST_H__
#include "PrimitiveTypes.h"
#include "DataCompare.h"


//The two links a node of a CLinkedList starts with.
struct SLLNode
{
	SLLNode*	psNext;
	SLLNode*	psPrev;
};


//A doubly linked list of nodes its caller allocates; it allocates nothing.
//Design page: Docs/libraries/baselib/collections.md
class CLinkedList
{
protected:
	SLLNode*	mpsHead;
	SLLNode*	mpsTail;

public:
	void		Init(void);
	void		Kill(void);

	void		InsertAfterTail(SLLNode* psNewNode);
	void		InsertBeforeHead(SLLNode* psNewNode);
	void		InsertBeforeNode(SLLNode* psExistingNode, SLLNode* psNewNode);
	void		InsertAfterNode(SLLNode* psExistingNode, SLLNode* psNewNode);

	SLLNode*	GetHead(void) const;
	SLLNode*	GetTail(void) const;
	SLLNode*	GetNext(SLLNode* psExistingNode);
	SLLNode*	GetPrev(SLLNode* psExistingNode);

	void		RemoveTail(void);
	void		Remove(SLLNode* psNode);
	bool		SafeRemove(SLLNode* psNode);

	void		MoveToHead(SLLNode* psNode);
	void		MoveToTTail(SLLNode* psNode);
	void		RemapNode(SLLNode* psOldNode, SLLNode* psNewNode);

	size		NumElements(void);

	SLLNode*	Get(size iNum);
	size		IndexOf(SLLNode* psExistingNode);
	bool		IsInList(SLLNode* psNode);

	void		BubbleSort(DataCompare fCompare, size iOffset);
	void		Swap(SLLNode* psNode1, SLLNode* psNode2);
	void		InsertIntoSorted(DataCompare fCompare, SLLNode* psNode, size iOffset);

protected:
	void		SetNextOf(SLLNode* psNode, SLLNode* psNext);
	void		SetPrevOf(SLLNode* psNode, SLLNode* psPrev);
};


#endif // __LINKED_LIST_H__

