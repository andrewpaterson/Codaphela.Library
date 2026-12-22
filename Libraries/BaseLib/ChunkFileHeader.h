#ifndef __CHUNK_FILE_HEADER_H__
#define __CHUNK_FILE_HEADER_H__
#include "AbstractFile.h"
#include "ChunkFileName.h"


#define CHUNK_HEADER_MAGIC 0xb4d85f9a


//The header at the start of a chunk file, written as it is in memory.
struct SChunkFileHeader
{
	chunkName	miUserID;
	uint32		muiPadding;
	filePos		miChunkNamesPos;
	char		macMD5Hash[16];  //0's if not hashed.
	uint32		muiMagic;
	uint32		muiEndPadding;

	void		WriteInit(chunkName iUserID);
};


//The header before a chunk's data in a chunk file, written as it is in memory.
class CChunkHeader
{
public:
	chunkName	miName;
	uint32		muiPadding;
	filePos		miChunkSize;
	filePos		miChunkIndexPos;  // -1 if no index.
	char		macMD5Hash[16];  //0's if not hashed.
	uint32		muiMagic;
	uint32		muiEndPadding;

	void	WriteInit(void);
};


#endif // __CHUNK_FILE_HEADER_H__
