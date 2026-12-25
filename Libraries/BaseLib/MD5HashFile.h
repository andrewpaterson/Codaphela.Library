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
#ifndef __MD5_HASH_FILE_H__
#define __MD5_HASH_FILE_H__
#include "MD5.h"
#include "Numbers.h"
#include "HashFile.h"


#define MD5_HASH_PIECE	((uint32)(64 KB))  //The most bytes given to MD5Update at once.


enum ELastMD5Operation
{
	LMD5OP_None,
	LMD5OP_Read,
	LMD5OP_Write
};


//A file that passes reads and writes to another and hashes them with MD5.
class CMD5HashFile : public CHashFile
{
public:
	CAbstractFile*		mpcFile;

	SMD5Context			msMD5Context;
	bool				mbResetMD5OnSeek;
	bool				mbResetMD5OnOperationChange;
	bool				mbHashing;
	ELastMD5Operation	meLastOp;

	void		Init(CAbstractFile*	pcFile);  //Don't pass through a file type of hash file again unless you enjoy being stupid.
	void		Kill(void) override;

	bool		Open(EFileMode eFileMode) override;
	bool		Close(void) override;
	lsize		Read(void* pvBuffer, lsize iSize, lsize iCount) override;
	bool		Seek(filePos iOffset, EFileSeekOrigin eSeekOrigin) override;
	lsize		Write(const void* pvBuffer, lsize iSize, lsize iCount) override;
	filePos		Tell(void) override;
	bool		IsOpen(void) override;
	filePos		Size(void) override;
	bool		Truncate(filePos iSize) override;
	bool		Flush(void) override;
	bool		Delete(void) override;
	const char*	GetFilename(void) const override;

	void		StopHashing(void) override;
	void		StartHashing(void) override;
	void		ResetHash(void) override;
	void		CopyContextToDest(SMD5Context* psDestContext) override;
	void		CopyContextFromSource(SMD5Context* psSourceContext) override;
	void		CopyDigestToDest(void* pvDest) override;
	void		Dump(void);

protected:
	void		HashBytes(uint8* puiBytes, lsize uiBytes);
};


//Helper function to make creating basic files easier.
CMD5HashFile*	MD5HashFile(CAbstractFile* pcFile);


#endif // __MD5_HASH_FILE_H__

