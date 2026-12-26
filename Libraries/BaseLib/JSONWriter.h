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

** ------------------------------------------------------------------------ **/
#ifndef __JSON_WRITER_H__
#define __JSON_WRITER_H__
#include "Chars.h"


//Writes JSON (RFC 8259) onto the end of a CChars, a value at a time.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CJSONWriter
{
protected:
	CChars*		mpszDest;	//Not held.
	size		muiStart;	//How long the text was before anything was written.

public:
	void	Init(CChars* pszDest);
	void	Kill(void);

	void	StartObject(const char* szName = NULL);
	void	EndObject(void);
	void	StartArray(const char* szName = NULL);
	void	EndArray(void);

	void	WriteString(const char* szName, const char* szValue);
	void	WriteString(const char* szName, const char* szValue, size uiLength);
	void	WriteInt(const char* szName, int64 iValue);
	void	WriteBool(const char* szName, bool bValue);
	void	WriteNull(const char* szName);
	void	WriteWritten(const char* szName, const char* szJSON);

protected:
	void	StartValue(const char* szName);
	void	AppendString(const char* szText, size uiLength);
};


#endif // __JSON_WRITER_H__

