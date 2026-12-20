#ifndef __FILE_ITERATOR_RETURN_H__
#define __FILE_ITERATOR_RETURN_H__
#include "FileSystemIterator.h"
#include "PackFileIterator.h"


enum EFileIteratorReturnType
{
	FIRT_Unknown,
	FIRT_FileSystem,
	FIRT_PackFiles,
};


#define FILE_SYSTEM_RANK 8192


//One file a CFileIterator gives back: its path, its node and its rank.
class CFileIteratorReturn
{
protected:
	EFileIteratorReturnType		meType;
	CChars						mszFullName;
	CBaseFileNode*				mpsNode;
	uint32						muiFileRank;

public:
	void						Init(void);
	void						Init(EFileIteratorReturnType eType, CBaseFileNode* pcNode, uint32 uiFileRank);
	void						Kill(void);

	void						InsertInName(size iIndex, const char* szText);

	EFileIteratorReturnType		GetType(void) const;
	const char*					GetFullName(void) const;
	CBaseFileNode*				GetNode(void) const;
	uint32						GetFileRank(void) const;
};


#endif // __FILE_ITERATOR_RETURN_H__

