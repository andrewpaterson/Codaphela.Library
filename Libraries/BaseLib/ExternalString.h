/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __EXTERNAL_STRING_H__
#define __EXTERNAL_STRING_H__
#include "PrimitiveTypes.h"


//A piece of a text held elsewhere: a pointer and a length, nothing copied or allocated.
class CExternalString
{
public:
	const char*	msz;
	size		miLen;

	void	Init(void);
	void	Init(const char* sz, size iLen);
	void	Init(const char* szStart, const char* szLastCharInclusive);
	void	Clear(void);
	const char*	EndInclusive(void);
	void	Dump(void);
	bool	Equals(CExternalString* pcOther);
	bool	Equals(char* sz);
};


#endif // __EXTERNAL_STRING_H__

