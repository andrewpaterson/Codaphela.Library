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
#ifndef __P_P_DIRECTIVE_H__
#define __P_P_DIRECTIVE_H__
#include "GeneralToken.h"
#include "PPToken.h"
#include "PPLine.h"


enum EPreprocessorDirective
{
	PPD_ifdef,
	PPD_ifndef,
	PPD_endif,
	PPD_else,
	PPD_if,
	PPD_elif,

	PPD_define,
	PPD_include,
	PPD_undef,
	PPD_error,
	PPD_pragma,
	PPD_include_next,
	PPD_warning,
	PPD_line,
	PPD_null,
	PPD_unknown,
	PPD_nomore,
};


class CPPDirective : public CPPTokenListHolder
{
protected:
	EPreprocessorDirective	meType;

public:
	PP_TOKEN_CONSTRUCT(CPPDirective);
	void	Init(int iLine, int iColumn, char* szFileName);
	void	Init(EPreprocessorDirective eType, int iLine, int iColumn, char* szFileName);
	bool	IsDirective(void) const;
	void	Set(EPreprocessorDirective eType);
	char*	Print(CChars* psz);
	void	Copy(CPPToken* pcSource, CPPTokenMemory* pcTokens);
	bool	Is(EPreprocessorDirective eType);
	EPreprocessorDirective	GetType(void) const;
	bool	IsConditional(void) const;
	bool	NeedsNewLine(void);
};


#endif // !__P_P_LINE_H__

