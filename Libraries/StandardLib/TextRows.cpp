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
#include <string.h>
#include "TextRows.h"


//////////////////////////////////////////////////////////////////////////
//
// One empty row.
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::Init(void)
{
	Init("", 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::Init(const char* szText)
{
	Init(szText, (lsize)StrLen(szText));
}


//////////////////////////////////////////////////////////////////////////
//
// The text is copied.
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::Init(const char* szText, lsize uiLength)
{
	mszText.Init();
	if (uiLength > 0)
	{
		mszText.Append(szText, uiLength);
	}
	mauiStarts.Init();
	SplitRows();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::Kill(void)
{
	mauiStarts.Kill();
	mszText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::Set(const char* szText, lsize uiLength)
{
	Kill();
	Init(szText, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::SplitRows(void)
{
	char*	szText;
	lsize	uiLength;
	lsize	ui;

	mauiStarts.ReInit();
	*mauiStarts.Add() = 0;
	szText = mszText.Text();
	uiLength = mszText.Length();
	for (ui = 0; ui < uiLength; ui++)
	{
		if (szText[ui] == '\n')
		{
			*mauiStarts.Add() = ui + 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rows [uiStartRow, uiEndRow) become the uiNumRows rows szRows is, joined
// with line feeds.  No rows for no rows puts rows in before uiStartRow, or
// after the last row.  A text keeps a row: when its every row is replaced
// by none, one empty row is left.
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::ReplaceRows(lsize uiStartRow, lsize uiEndRow, const char* szRows, lsize uiLength, lsize uiNumRows)
{
	CLargeChars	szText;
	lsize		uiNumOld;
	lsize		uiFrom;
	lsize		uiTo;

	uiNumOld = NumRows();
	if (uiEndRow > uiStartRow)
	{
		if (uiNumRows > 0)
		{
			uiFrom = GetRowStart(uiStartRow);
			uiTo = GetRowEnd(uiEndRow - 1);
		}
		else if (uiEndRow < uiNumOld)
		{
			uiFrom = GetRowStart(uiStartRow);
			uiTo = GetRowStart(uiEndRow);
		}
		else
		{
			//The last rows go with the line feed before them.
			uiFrom = (uiStartRow > 0) ? GetRowEnd(uiStartRow - 1) : 0;
			uiTo = mszText.Length();
		}
	}
	else if (uiNumRows > 0)
	{
		uiFrom = (uiStartRow < uiNumOld) ? GetRowStart(uiStartRow) : mszText.Length();
		uiTo = uiFrom;
	}
	else
	{
		return;
	}

	szText.Init();
	szText.Append(mszText.Text(), uiFrom);
	if ((uiEndRow == uiStartRow) && (uiStartRow >= uiNumOld))
	{
		szText.Append('\n');
	}
	if (uiLength > 0)
	{
		szText.Append(szRows, uiLength);
	}
	if ((uiEndRow == uiStartRow) && (uiStartRow < uiNumOld))
	{
		szText.Append('\n');
	}
	szText.Append(mszText.Text(uiTo), mszText.Length() - uiTo);
	Set(szText.Text(), szText.Length());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CTextRows::Text(void)
{
	return mszText.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextRows::Length(void) const
{
	return mszText.Length();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextRows::NumRows(void) const
{
	return mauiStarts.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The row is not terminated: it is GetRowLength bytes.
//
//////////////////////////////////////////////////////////////////////////
char* CTextRows::GetRow(lsize uiRow)
{
	return mszText.Text(GetRowStart(uiRow));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextRows::GetRowStart(lsize uiRow)
{
	return *mauiStarts.Get(uiRow);
}


//////////////////////////////////////////////////////////////////////////
//
// The row's end, before its line feed.
//
//////////////////////////////////////////////////////////////////////////
lsize CTextRows::GetRowEnd(lsize uiRow)
{
	if (uiRow + 1 < mauiStarts.NumElements())
	{
		return (*mauiStarts.Get(uiRow + 1)) - 1;
	}
	return mszText.Length();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextRows::GetRowLength(lsize uiRow)
{
	return GetRowEnd(uiRow) - GetRowStart(uiRow);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two runs of rows are as many and the same, byte for byte.
//
//////////////////////////////////////////////////////////////////////////
bool CTextRows::RowsEqual(lsize uiStartRow, lsize uiEndRow, CTextRows* pcOther, lsize uiOtherStartRow, lsize uiOtherEndRow)
{
	lsize	uiRow;
	lsize	uiLength;

	if (uiEndRow - uiStartRow != uiOtherEndRow - uiOtherStartRow)
	{
		return false;
	}
	for (uiRow = 0; uiRow < uiEndRow - uiStartRow; uiRow++)
	{
		uiLength = GetRowLength(uiStartRow + uiRow);
		if ((uiLength != pcOther->GetRowLength(uiOtherStartRow + uiRow)) || (memcmp(GetRow(uiStartRow + uiRow), pcOther->GetRow(uiOtherStartRow + uiRow), uiLength) != 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows joined with line feeds, with none after the last.
//
//////////////////////////////////////////////////////////////////////////
void CTextRows::AppendRows(CLargeChars* pszDest, lsize uiStartRow, lsize uiEndRow)
{
	if (uiEndRow > uiStartRow)
	{
		pszDest->Append(mszText.Text(GetRowStart(uiStartRow)), GetRowEnd(uiEndRow - 1) - GetRowStart(uiStartRow));
	}
}

