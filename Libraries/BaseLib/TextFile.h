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
#ifndef __TEXT_FILE_H__
#define __TEXT_FILE_H__
#include "FileBasic.h"
#include "Chars.h"


//A text file read whole into memory, or a text written as a file.
//Facility: Text
class CTextFile
{
public:
	CChars		mszFilename;
	CLargeChars	mcText;

	CTextFile*	Init(void);
	void		Init(const char* szText);
	void		Kill(void);
	void		KillExceptBuffer(void);

	bool		Read(const char* szFilename);
	bool		Read(CAbstractFile* pcAbstractFile);
	bool		Read(CFileBasic* pcFile);
	bool		Write(const char* szFilename);

	char*		Text(void);
	char*		Text(lsize iOffset);
	lsize		Length(void) const;

	void		PassifyNewlines(void);
	void		Dump(void);
};


#endif // __TEXT_FILE_H__

