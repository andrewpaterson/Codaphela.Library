/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2022 Andrew Paterson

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
#ifndef __P_P_WHITE_SPACE_H__
#define __P_P_WHITE_SPACE_H__
#include "GeneralToken.h"
#include "PPToken.h"


class CPPWhitespace : public CPPToken
{
public:
	PP_TOKEN_CONSTRUCT(CPPWhitespace);
	void	Init(int iLine, int iColumn, char* szFileName);
	void	Kill(void);
	bool	IsWhitespace(void) const;
	char*	Print(CChars* psz);
	void	Copy(CPPToken* pcSource, CPPTokenMemory* pcTokens);
	bool	IsEmpty(void);
};


#endif // !__P_P_WHITE_SPACE_H__

