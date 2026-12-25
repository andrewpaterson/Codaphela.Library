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
#ifndef __DURABLE_FILE_H__
#define __DURABLE_FILE_H__
#include "ArrayIntAndPointer.h"
#include "FileMode.h"
#include "FileIO.h"
#include "FileBasic.h"
#include "DiskFile.h"
#include "LogFile.h"


#define COMMAND_CHUNK_SIZE	4096


//A write's file position and size in bytes, which nothing uses.
struct SDurableFileCommandWrite
{
	filePos	iPosition;
	lsize	iSize;
};


class CDurableFileController;
//A file changed only in a durable bracket, kept as a primary and a backup.
class CDurableFile : public CFileIO
{
private:
	CChars						mszFilename;
	CChars						mszRewriteName;

	CFileBasic					mcPrimaryFile;
	CFileBasic					mcRewriteFile;

	CDiskFile					mcPrimaryDiskFile;
	CDiskFile					mcRewriteDiskFile;

	CDurableFileController*		mpcController;

	CLogFile					mcLogFile;
	EFileMode					meOpenMode;
	bool						mbLogFileBegun;

public:
	bool		Init(CDurableFileController* pcController, const char* szFilename, const char* szRewriteName);
	bool		Kill(void);
	void		InitBasic(void);
	void		InitError(void);

	bool		HasChanges(void);
	bool		PrepareToWrite(bool bKeepReading);
	bool		WritePrimary(void);
	bool		WriteBackup(void);
	void		Abort(void);

	bool		IsDurable(void) const;
	bool		IsSync(void) const;
	bool		IsBegun(void) const;
	bool		IsEnding(void) const;

	lsize		Write(filePos iDistance, const void* pvSource, lsize iSize, lsize iCount);
	lsize		Write(EFileSeekOrigin eOrigin, filePos iDistance, const void* pvSource, lsize iSize, lsize iCount);
	lsize		Write(const void* pvSource, lsize iSize, lsize iCount) override;

	lsize		Read(filePos iDistance, void* pvDest, lsize iSize, lsize iCount);
	lsize		Read(EFileSeekOrigin eOrigin, filePos iDistance, void* pvDest, lsize iSize, lsize iCount);
	lsize		Read(void* pvDest, lsize iSize, lsize iCount) override;

	bool		Create(void);
	bool		Exists(void);

	filePos		Tell(void);
	filePos		Size(void);
	bool		Truncate(lsize iSize);

	size		GetNumWrites(void);
	void*		GetWriteData(size iWrite);
	void		AddFile(void);

	bool		CheckIdentical(bool bThorough, bool bLogError);
	bool		Delete(void);
	bool		DeleteAtCommit(void);

	bool		TestGetOpenedSinceBegin(void);
	bool		IsOpen(void);
	const char*	GetFilename(void) const;
	const char*	GetRewriteName(void) const;

	void		Dump(void);
	CFileBasic*	DumpGetPrimaryFile(void);

protected:
	bool		WriteLog(CDiskFile* pcFile);
	bool		Seek(EFileSeekOrigin eOrigin, filePos iDistance, bool bSeekForWrite);
	bool		OpenPrimaryForRead(void);
	bool		OpenPrimaryForWrite(void);

	bool		OpenPrimaryFile(bool bOpenForWrite);
};


#endif // __DURABLE_FILE_H__

