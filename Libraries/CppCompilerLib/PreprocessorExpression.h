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
#ifndef __PREPROCESSOR_EXPRESSION_H__
#define __PREPROCESSOR_EXPRESSION_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/ArrayTemplate.h"


//The value of a #if expression.  C++14 [cpp.cond] evaluates in intmax_t or uintmax_t.
struct SPPValue
{
	uint64	ulliValue;
	bool	bUnsigned;

	void	Init(uint64 ulliValue, bool bUnsigned);
	bool	IsTrue(void) const;
	int64	Signed(void);
};


//A token of a #if expression as the evaluator reads it: its text (an alternative operator's, "&&" for and), its kind
//and where it starts, 0 based, in the condition's text as an error shows it (the tokens joined by spaces).
struct SPPExpressionToken
{
	const char*		szText;
	size			uiLength;
	uint8			uiKind;
	size			uiColumn;
};


typedef CArrayTemplate<SPPExpressionToken>	CArrayPPExpressionTokens;


//Evaluates the (already macro expanded) tokens of a #if or #elif.  An error says where it is in the condition's text
//as the tokens joined by spaces: at the start of the token reached, or at the end of a number or character just read.
class CPreprocessorExpression
{
protected:
	CArrayPPExpressionTokens*	mpasTokens;
	size		miToken;		//The next token...
	bool		mbAfterToken;	//...or the end of the one before it, where a literal just read ends.
	size		muiTextLength;
	CChars*		mpszError;
	bool		mbError;

public:
	static ETristate	Evaluate(CArrayPPExpressionTokens* pasTokens, size uiTextLength, CChars* pszError);

	void		Init(CArrayPPExpressionTokens* pasTokens, size uiTextLength, CChars* pszError);
	void		Kill(void);
	ETristate	Evaluate(void);

protected:
	SPPValue	Conditional(bool bEvaluate);
	SPPValue	Binary(int iMinPrecedence, bool bEvaluate);
	SPPValue	Unary(bool bEvaluate);
	SPPValue	Primary(bool bEvaluate);
	SPPValue	Number(SPPExpressionToken* psToken);
	SPPValue	Character(SPPExpressionToken* psToken);
	int			PeekBinaryOperator(void);
	SPPValue	Apply(int iOperator, SPPValue sLeft, SPPValue sRight, bool bEvaluate);
	SPPExpressionToken*	Peek(void);
	void		Next(void);
	bool		GetPunctuator(const char* szPunctuator);
	size		Column(void);
	SPPValue	Error(const char* szError);
};


#endif // __PREPROCESSOR_EXPRESSION_H__

