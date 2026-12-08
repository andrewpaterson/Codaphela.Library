/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2021 Andrew Paterson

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
#ifndef __PREPROCESSOR_DIRECTIVE_H__
#define __PREPROCESSOR_DIRECTIVE_H__
#include "PPDirective.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ExternalString.h"


class CDirectiveMap;
class CPreprocessorDirective
{
protected:
	EPreprocessorDirective	meType;
	CChars					mszName;
	int64					mlliID;
	CDirectiveMap*			mpcDirectiveMap;

public:
	void					Init(CExternalString* pcName, EPreprocessorDirective eType, int64 lliID, CDirectiveMap* pcDirectiveMap);
	void					Kill(void);

	const char*				GetName(void) const;
	int						GetNameLength(void) const;
	EPreprocessorDirective	GetType(void) const;

	void					Dump(void);
};


#endif // !__PREPROCESSOR_DIRECTIVE_H__

