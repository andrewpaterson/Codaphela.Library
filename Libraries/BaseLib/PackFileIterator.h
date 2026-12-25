#ifndef __PACK_FILE_ITERATOR_H__
#define __PACK_FILE_ITERATOR_H__
#include "PackFilesGeneral.h"


//One directory on a CPackFileIterator's stack, and the child it is at.
struct SPackFileIteratorPosition
{
	CFileNodePackFileNode*	pcNode;
	SFreeListIterator		sChild;
};


typedef CArrayTemplate<SPackFileIteratorPosition>	CArrayPackFileIteratorPosition;


//Where a walk over a pack file's files has got to.
class CPackFileIterator
{
protected:
	CArrayPackFileIteratorPosition	macDepth;
	CFileNodePackFileNode*			mpcCurrent;

public:
	void							Init(void);
	void							Kill(void);

	void							Push(CFileNodePackFileNode* pcNode);
	SPackFileIteratorPosition*		Peek(void);
	void							Pop(void);

	void							SetCurrent(CFileNodePackFileNode* pcNode);
	CFileNodePackFileNode*			Current(void);
};


#endif // __PACK_FILE_ITERATOR_H__

