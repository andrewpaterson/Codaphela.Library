#ifndef __FILE_SYSTEM_ITERATOR_H__
#define __FILE_SYSTEM_ITERATOR_H__
#include "FileSystemGeneral.h"


//A directory a CFileSystemIterator is in, and the child it is at.
struct SFileSystemIteratorPosition
{
	CSystemFileNode*	pcNode;
	SFreeListIterator	sChild;
};


typedef CArrayTemplate<SFileSystemIteratorPosition>	CArrayFileSystemIteratorPosition;


//Where a walk over a CFileSystem's files has got to, one level a directory.
class CFileSystemIterator
{
protected:
	CArrayFileSystemIteratorPosition	macDepth;
	CSystemFileNode*					mpcCurrent;

public:
	void							Init(void);
	void							Kill(void);

	void							Push(CSystemFileNode* pcNode);
	SFileSystemIteratorPosition*	Peek(void);
	void							Pop(void);

	void							SetCurrent(CSystemFileNode* pcNode);
	CSystemFileNode*				Current(void);
};


#endif // __FILE_SYSTEM_ITERATOR_H__

