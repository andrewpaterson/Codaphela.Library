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
#ifndef __C_P_P_MACRO_EXPANDER_H__
#define __C_P_P_MACRO_EXPANDER_H__
#include "BaseLib/ArrayTemplate.h"
#include "PreprocessedTokens.h"
#include "PPSourceStack.h"
#include "Define.h"


typedef CArrayTemplate<CArrayPreprocessedTokens> CArrayPreprocessedTokenArrays;


class CCPPPreprocessor;


//The preprocessor's tokens with their macros replaced (Next): a macro's arguments collected, its parameters
//substituted, # and ## done, and the result read again from a source of its own, which the stack keeps the macro
//disabled for while it is read.  [cpp.replace]  The tokens come from the preprocessor (NextRaw), with its directives
//done; the macros are its, and its errors and output.
//Design page: Docs/compiler/design/front-end.md
class CPPMacroExpander
{
protected:
	CCPPPreprocessor*	mpcPreprocessor;
	CPPSourceStack*		mpcSources;
	uint8				muiPendingFlags;		//Spacing of a macro that expanded to nothing, given to the next token.
	bool				mbInCondition;			//Expanding the expression of a #if.
	bool				mbDefinedOperand;		//The next identifier is the operand of defined.
	int					miLookAhead;			//Reading past a token to see what follows (a macro's arguments).
	int					miCounter;				//__COUNTER__.

public:
	void				Init(CCPPPreprocessor* pcPreprocessor, CPPSourceStack* pcSources);

	bool				Next(SPreprocessedToken* psToken);
	void				ExpandTokens(CArrayPreprocessedTokens* pacSource, CArrayPreprocessedTokens* pacDest);
	void				ExpandCondition(CArrayPreprocessedTokens* pacSource, CArrayPreprocessedTokens* pacDest);
	void				Recover(void);

	bool				IsInCondition(void) const;
	int					GetLookAhead(void) const;
	uint8				GetPendingFlags(void) const;
	void				SetPendingFlags(uint8 uiFlags);
	CArrayPreprocessedTokens*	GetBody(CDefine* pcDefine);

protected:
	bool				PeekOpenParenthesis(void);
	bool				CollectArguments(CDefine* pcDefine, SPreprocessedToken* psName, CArrayPreprocessedTokenArrays* pacArguments);
	bool				ExpandMacro(CDefine* pcDefine, SPreprocessedToken* psName, CArrayPreprocessedTokenArrays* pacArguments);
	bool				SubstituteParameters(CDefine* pcDefine, CArrayPreprocessedTokenArrays* pacArguments, int iExpansion, CArrayPreprocessedTokens* pacResult);
	void				PasteTokens(CArrayPreprocessedTokens* pacTokens, int iExpansion, CArrayPreprocessedTokens* pacFinal);
	void				ExpandArgument(CArrayPreprocessedTokens* pacRaw, CArrayPreprocessedTokens* pacExpanded);
	void				Stringify(CArrayPreprocessedTokens* pacArgument, SPreprocessedToken* psResult);
	bool				Paste(SPreprocessedToken* psLeft, SPreprocessedToken* psRight, int iExpansion, SPreprocessedToken* psResult);
	void				ExpandSpecial(CDefine* pcDefine, SPreprocessedToken* psToken);
	bool				SkipPragmaOperator(void);
	void				PartBody(CDefine* pcDefine);
};


#endif // !__C_P_P_MACRO_EXPANDER_H__

