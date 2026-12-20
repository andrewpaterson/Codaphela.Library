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
#ifndef __CSV_FILE_IMMUTABLE_H__
#define __CSV_FILE_IMMUTABLE_H__
#include "CSVFile.h"
#include "ArrayIntAndPointer.h"
#include "ListCharsMinimal.h"


//One row of a CCSVFileImmutable: its cells packed in one allocation.
struct SCSVRowImmutable : public CListCharsMinimal
{
	void		Dump(void);
};


//Reads a delimited text file into rows, each packed into one allocation.
class CCSVFileImmutable : public CCSVFile
{
public:
	CArrayIntAndPointer		mapsCSVRows;

	void				Init(char cSeparator);
	void				Kill(void);

	bool				ReadLine(void);
	bool				ReadLine(char* szString, int32 iMaxLength);
	bool				ReadLine(filePos iFileOffset, SCSVRowImmutable** ppsCSVRow);
	SCSVRowImmutable*	AllocateRow(char* szText);
	void				FreeRow(SCSVRowImmutable* psCSVRow);
	void				ReadAllLines(void);
	void				Dump(void);
	size				NumRows(void) const;
	SCSVRowImmutable*	Get(size iRowNum);
};


#endif // __CSV_FILE_IMMUTABLE_H__

