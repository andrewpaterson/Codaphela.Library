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
#ifndef __C_P_P_TOKEN_CURSOR_H__
#define __C_P_P_TOKEN_CURSOR_H__
#include "CppTokeniser.h"
#include "CTReservedWord.h"


//Where the parser is.  bHalf is set when the first '>' of a '>>' closed a template argument list.  [temp.names] 3
struct SCPPParserPosition
{
	int		iToken;
	bool	bHalf;
};


//The parser's place in a unit's tokens (CCPPParser derives from it): the token it is at, what is ahead, moving on,
//and a place to go back to (Mark, Rewind).  A '>>' closing two template argument lists is read as two '>'s, the
//second the half left of it.
class CCPPTokenCursor
{
private:
	CCPPTokeniser*		mpcCursorTokeniser;
	int					miNumTokens;
	int					miToken;
	bool				mbHalf;
	CCTReservedWord		mcGreaterThan;			//The second '>' of a '>>'.

public:
	void				InitCursor(CCPPTokeniser* pcTokeniser);
	CCPPToken*			Peek(int iAhead = 0);
	bool				Is(ECppTokens eToken);
	bool				IsAhead(int iAhead, ECppTokens eToken);
	bool				IsIdentifier(void);
	bool				IsIdentifierAhead(int iAhead);
	int64				GetIdentifier(int iAhead = 0);
	bool				IsEnd(void) const;
	void				Next(void);
	bool				Accept(ECppTokens eToken);
	bool				IsCloseAngle(void);
	ECppTokens			ReservedWord(void);
	bool				AcceptCloseAngle(void);
	SCPPParserPosition	Mark(void);
	void				Rewind(SCPPParserPosition sPosition);
	int					CurrentToken(void) const;
	int					PreviousToken(void) const;
	int					NumTokens(void) const;
	bool				IsHalf(void) const;
};


#endif // !__C_P_P_TOKEN_CURSOR_H__

