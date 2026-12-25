#ifndef __CHUNK_FILE_FILE_SYSTEM_H__
#define __CHUNK_FILE_FILE_SYSTEM_H__
#include "ArrayChars.h"
#include "ArrayTemplatePrimitive.h"
#include "ChunkFile.h"


//Where CChunkFileFileSystem's walk of a chunk file's names has got to.
struct SChunkFilenameIterator
{
	CChars							szFullName;
	CArrayTemplatePrimitive<lsize>	aiIndex;  //Chunk numbers, one per open chunk.
	bool							bDone;
	CChars							szValue;

	void	Init(void);
	void	Kill(void);
};


//A chunk file's chunks named by paths, as files are in directories.
//Design page: Docs/libraries/baselib/pack-files.md
class CChunkFileFileSystem : public CFileIO
{
protected:
	CArrayChars		maszOpenChunkNames;		//The open chunks containing the last one, written or read (reads leave them open).
	CChars			mszLastChunkName;		//The last open chunk name.
	CChunkFile*		mpcChunkFile;

public:
	void		_Init(void);
	void		Init(CChunkFile* pcChunkFile);
	void		Kill(void);

	bool		WriteOpen(void);
	bool		WriteOpen(uint32 uiUserID);
	bool		WriteChunkBegin(const char* szChunkName);
	bool		WriteChunkEnd(void);
	bool		WriteClose(void);

	bool		ReadOpen(void);
	bool		ReadChunkBegin(const char* szChunkName);
	bool		ReadChunkEnd(void);
	bool		ReadClose(void);

	char*		StartNameIteration(SChunkFilenameIterator* psIter);
	char*		IterateName(SChunkFilenameIterator* psIter);
	bool		StopIteration(SChunkFilenameIterator* psIter);

	CChunkFile* GetChunkFile(void) const;

protected:
	bool		WriteChunkBegin(void);
	bool		WriteChunkEnd(const char* szChunkName);

	char*		FailIterate(SChunkFilenameIterator* psIter);

	size		FindChunkNamesMatching(CArrayChars* paszOpenChunkNames, CArrayChars* paszChunkNames);
	bool		WriteUnmatchedChunkEnds(size iMatchingOpen);
	bool		WriteNewUnmatchedChunks(size iMatchingOpen, CArrayChars* paszChunkNames);

	size		NumOpenOnPath(CArrayChars* paszChunkNames);
	void		ReadOpenChunksEnd(size uiKeep);
	bool		ReadChunkBeginFrom(CArrayChars* paszChunkNames, size uiDepth);

	lsize		Write(const void* pvSource, lsize iSize, lsize iCount) override;
	lsize		Read(void* pvDest, lsize iSize, lsize iCount) override;
};


#endif // __CHUNK_FILE_FILE_SYSTEM_H__

