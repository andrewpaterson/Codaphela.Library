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
#ifndef __C_T_IDENTIFIER_H__
#define __C_T_IDENTIFIER_H__
#include "CppToken.h"
#include "GeneralToken.h"


class CCTIdentifier : public CCPPToken
{
public:
	int32	miIdentifier;		//Its ID in the tokeniser's identifiers.

	CPP_TOKEN_CONSTRUCT(CCTIdentifier);
	void	Init(void);
	void	Init(int64 lliIdentifier);
	void	Kill(void);
	bool	IsIdentifier(void) const;
};


#endif // !__C_T_IDENTIFIER_H__

