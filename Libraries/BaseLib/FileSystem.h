/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __FILE_SYSTEM_H__
#define __FILE_SYSTEM_H__
#include "FileSystemGeneral.h"


class CFileSystemIterator;


//The files under a folder on disk, read once into a tree of names.
//Design page: Docs/libraries/baselib/pack-files.md
class CFileSystem
{
protected:
	CSystemFilenames	mcNames;
	CChars				mszDirectory;

public:
	bool					Init(const char* szDirectory);
	void					Kill(void);

	const char*				GetFilename(const char* szFilename);
	CFileNodeSystemFile*	GetFileNode(const char* szName, CChars* pszRemainingName);
	CChars*					GetFullDirectoryName(void);
	void					GetFiles(CArraySystemFilePtr* pcSystemFiles);
	void					GetFiles(CArraySystemFilePtr* pcSystemFiles, const char* szExtension);

	CSystemFileNode*		StartIteration(CFileSystemIterator* psIter);
	CSystemFileNode*		Iterate(CFileSystemIterator* psIter);
	void					StopIteration(CFileSystemIterator* psIter);

protected:
	bool					ReadDirectory(void);
};


#endif // __FILE_SYSTEM_H__

