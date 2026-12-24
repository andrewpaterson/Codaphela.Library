/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TEXT_ROWS_H__
#define __TEXT_ROWS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"


//A text as its rows, as a text area has them: split at each line feed, which is in no row.  A carriage return is part
//of its row, a text that ends with a line feed has an empty last row, and an empty text has one empty row.  So the rows
//joined with line feeds are the text again, byte for byte, and a missing last line feed or a changed line ending is a
//change of rows like any other.  (CTextContent's lines aren't such: "a" and "a" with a line feed are both its one
//line.)
class CTextRows
{
protected:
	CLargeChars					mszText;
	CArrayLargeTemplate<lsize>	mauiStarts;  //Each row's first byte.

public:
	void	Init(void);
	void	Init(const char* szText);
	void	Init(const char* szText, lsize uiLength);
	void	Kill(void);

	void	Set(const char* szText, lsize uiLength);
	void	ReplaceRows(lsize uiStartRow, lsize uiEndRow, const char* szRows, lsize uiLength, lsize uiNumRows);

	char*	Text(void);
	lsize	Length(void) const;
	lsize	NumRows(void) const;
	char*	GetRow(lsize uiRow);
	lsize	GetRowStart(lsize uiRow);
	lsize	GetRowEnd(lsize uiRow);
	lsize	GetRowLength(lsize uiRow);
	bool	RowsEqual(lsize uiStartRow, lsize uiEndRow, CTextRows* pcOther, lsize uiOtherStartRow, lsize uiOtherEndRow);
	void	AppendRows(CLargeChars* pszDest, lsize uiStartRow, lsize uiEndRow);

protected:
	void	SplitRows(void);
};


#endif // __TEXT_ROWS_H__

