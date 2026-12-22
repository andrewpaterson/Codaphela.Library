/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2005 Andrew Paterson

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
#ifndef __FILE_BASIC_H__
#define __FILE_BASIC_H__
#include "FileMode.h"
#include "AbstractFile.h"
#include "FileIO.h"


//An open CAbstractFile (a CDiskFile, a CMemoryFile) with CFileReader's and CFileWriter's typed reads and writes
//on it: what a file's reader or writer is given.
//Design page: Docs/libraries/baselib/files.md
class CFileBasic : public CFileIO
{
protected:
	CAbstractFile*	mpcFile;

public:
	void		Init(CAbstractFile*	pcFile);
	void		Kill(void);

	bool		Open(EFileMode eMode);
	bool		Close();

	bool		Seek(filePos iOffset, EFileSeekOrigin eOrigin);
	bool		Seek(filePos iOffset);

	bool		Flush(void);

	bool		Delete(void);

	bool		IsOpen(void) const;
	filePos		GetFileLength(void) const;
	filePos		GetFilePos(void);
	filePos		Tell(void);
	filePos		Size(void);  //Same as GetFileLength.

	bool		Truncate(filePos iSize);

	const char*		GetFilename(void) const;

	//Generally you shouldn't use this.  Use CFileWriter::WriteData instead.
	lsize		Write(const void* pvSource, lsize iSize, lsize iCount) override;
	//Generally you shouldn't use this.  Use CFileReader::ReadData instead.
	lsize		Read(void* pvDest, lsize iSize, lsize iCount) override;
};


#endif // __FILE_BASIC_H__

