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
#include "AsmErrors.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::Init(void)
{
	mszErrors.Init();
	muiErrors = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::Kill(void)
{
	mszErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::Clear(void)
{
	mszErrors.Clear();
	muiErrors = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::Add(uint32 uiLine, uint32 uiColumn, const char* szMessage, const char* szDetail)
{
	mszErrors.Append(uiLine);
	mszErrors.Append(':');
	mszErrors.Append(uiColumn);
	AppendMessage(szMessage, szDetail);
}


//////////////////////////////////////////////////////////////////////////
//
// "source: message" or "source:line:column: message" when the line is known.
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::Add(const char* szSource, uint32 uiLine, uint32 uiColumn, const char* szMessage, const char* szDetail)
{
	mszErrors.Append(szSource);
	if (uiLine != 0)
	{
		mszErrors.Append(':');
		mszErrors.Append(uiLine);
		mszErrors.Append(':');
		mszErrors.Append(uiColumn);
	}
	AppendMessage(szMessage, szDetail);
}


//////////////////////////////////////////////////////////////////////////
//
// ": message 'detail'" and the end of the line.
//
//////////////////////////////////////////////////////////////////////////
void CAsmErrors::AppendMessage(const char* szMessage, const char* szDetail)
{
	mszErrors.Append(": ");
	mszErrors.Append(szMessage);
	if (szDetail)
	{
		mszErrors.Append(" '");
		mszErrors.Append(szDetail);
		mszErrors.Append('\'');
	}
	mszErrors.AppendNewLine();
	muiErrors++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAsmErrors::NumErrors(void) const
{
	return muiErrors;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAsmErrors::Text(void) const
{
	return mszErrors.Text();
}
