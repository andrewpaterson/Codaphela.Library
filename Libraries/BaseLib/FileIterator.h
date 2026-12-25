#ifndef __FILE_ITERATOR_H__
#define __FILE_ITERATOR_H__
#include "PackFileIterator.h"
#include "FileIteratorReturn.h"


//Where a walk of files has got to; the walk gives back duplicates too.
class CFileIterator
{
public:
	uint32					muiPackFileIndex;
	CPackFileIterator		mcPackFileIterator;
	CFileSystemIterator		mcFileSystemIterator;
	bool					mbMoveOn;
	bool					mbFileSystem;

	CFileIteratorReturn		mcCurrent;
	bool					mbHasCurrent;

	void					Init(void);
	void					Kill(void);

	CFileIteratorReturn*	GetCurrent(void);
	CFileIteratorReturn*	SetCurrent(EFileIteratorReturnType eType, CBaseFileNode* pcNode, int iFileRank, char* szOffset);
	CFileIteratorReturn*	SetCurrent(void);
};


#endif // __FILE_ITERATOR_H__

