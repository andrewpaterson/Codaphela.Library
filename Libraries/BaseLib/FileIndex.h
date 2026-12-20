#ifndef __FILE_INDEX_H__
#define __FILE_INDEX_H__
#include "AbstractFile.h"


class CFileDataIndex;
//A place in a set of files: a file's number and a byte offset into it.
class CFilePosIndex
{
public:
	filePos			mulliFilePos;
	uint32			muiFile;

public:
	void			Init(void);
	void			Init(uint32 uiFile, filePos ulliFilePos);
	void			Kill(void);

	bool			HasFile(void) const;
	void			SetIndex(uint32 uiFile, filePos ulliFilePos);

	CFileDataIndex	ToFileDataIndex(uint32 uiDataSize);
};


//A place in a set of files: a file's number and an element's index in it.
class CFileDataIndex
{
public:
	uint32	muiIndex;
	uint32	muiFile;

public:
	void			Init(void);
	void			Init(uint32 uiFile, uint32 uiIndex);
	void			Kill(void);

	bool			HasFile(void) const;
	void			SetIndex(uint32 uiFile, uint32 uiIndex);
	void			SetIndex(CFileDataIndex* pcSource);

	bool			Equals(CFileDataIndex* pcOther);

	CFilePosIndex	ToFilePosIndex(lsize uiDataSize);
};


#endif // __FILE_INDEX_H__

