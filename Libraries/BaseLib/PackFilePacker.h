#ifndef __PACK_FILE_PACKER_H__
#define __PACK_FILE_PACKER_H__
#include "Chars.h"


class CPackFiles;
//Packs a folder into a pack file on disk, unpacks one, or lists its files.
class CPackFilePacker
{
public:
	bool	Pack(const char* szDestPakFile, const char* szSourceDirectory, char* szPackDirectory = NULL);
	bool	Unpack(const char* szSourcePakFile, const char* szDestDirectory, bool bRemoveDestDir = false);
	bool	List(char* szSourcePakFile, CChars* pszDest);
	void	List(CPackFiles* pcPackFiles, CChars* pszDest);
};


bool PackDirectory(char* szDestPakFile, char* szSourceDirectory, char* szPackDirectory);


#endif // __PACK_FILE_PACKER_H__

