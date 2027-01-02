/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ASM_FILE_SOURCE_H__
#define __ASM_FILE_SOURCE_H__
#include "BaseLib/DirectoryWatcher.h"
#include "BaseLib/FileBasic.h"
#include "AsmSource.h"


#define ASM_FILE_SOURCE_BLOCK	4096	//What is in memory of the file, unless a line is longer.


//Source text in a file, read a block at a time: a line given is in the block, and the file is never all in memory.  It
//stays open from Init to Kill.  Its lines are those the file has in memory after PassifyNewlines, whichever line ends
//it has.
//
//IsWhole is false once a block couldn't be read, there was no memory for a line longer than the block, or the file was
//found to have changed since Init.
class CAsmFileSource : public CAsmSource
{
protected:
	CFileBasic	mcFile;
	SFileStamp	msStamp;	//The file's when it was opened.
	filePos		mulliLeft;	//How much of it isn't read yet.
	bool		mbOpen;
	char*		mszBlock;
	size		muiSize;	//mszBlock's, but for a byte for a '\0'.
	size		muiLine;	//Where in the block the next line starts,
	size		muiEnd;		//and where what was read ends.
	bool		mbDone;
	bool		mbWhole;

public:
	bool			Init(const char* szFileName);
	void			Kill(void);

	void			Rewind(void) override;
	const char*		NextLine(void) override;
	bool			IsWhole(void) const override;

protected:
	size			FindLineEnd(void);
	const char*		EndReturns(size uiReturn);
	bool			ReadBlock(void);
	bool			Grow(void);
	void			CheckUnchanged(void);
};


#endif // __ASM_FILE_SOURCE_H__

