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
afilePos with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __ABSTRACT_FILE_H__
#define __ABSTRACT_FILE_H__
#include "FileMode.h"
#include "FilePosition.h"


//A file to read and write: on disk (CDiskFile), in memory (CMemoryFile) or elsewhere; used through a
//CFileBasic.
//Design page: Docs/libraries/baselib/files.md
class CAbstractFile
{
public:
	bool	mbBasicFileMustFree;  //Set by helpers

public:
			void		Init(void);
	virtual void		Kill(void) =0;
	virtual bool		Open(EFileMode eFileMode) =0;
	virtual bool		Close(void) =0;
	virtual lsize		Read(void* pvBuffer, lsize iSize, lsize iCount) =0;
	virtual bool		Seek(filePos iOffset, EFileSeekOrigin eSeekOrigin) =0;
	virtual lsize		Write(const void* pvBuffer, lsize iSize, lsize iCount) =0;
	virtual filePos		Tell(void) =0;
	virtual bool		IsOpen(void) =0;
	virtual filePos		Size(void) =0;
	virtual bool		Truncate(filePos iSize) =0;
	virtual bool		Flush(void) =0;
	virtual bool		Delete(void) =0;
	virtual const char*	GetFilename(void) const =0;
};


#endif // __ABSTRACT_FILE_H__

