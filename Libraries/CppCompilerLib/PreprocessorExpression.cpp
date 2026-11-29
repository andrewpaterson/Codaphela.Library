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
#include "BaseLib/StringHelper.h"
#include "LiteralHelper.h"
#include "CPPNameCharacters.h"
#include "PreprocessedTokens.h"
#include "PreprocessorExpression.h"


enum EPPOperator
{
	PPO_None,
	PPO_Multiply,
	PPO_Divide,
	PPO_Remainder,
	PPO_Add,
	PPO_Subtract,
	PPO_ShiftLeft,
	PPO_ShiftRight,
	PPO_Less,
	PPO_LessEqual,
	PPO_Greater,
	PPO_GreaterEqual,
	PPO_Equal,
	PPO_NotEqual,
	PPO_BitAnd,
	PPO_BitXor,
	PPO_BitOr,
	PPO_LogicalAnd,
	PPO_LogicalOr,
};


//Indexed by EPPOperator.  Higher binds tighter.
static int giPPOperatorPrecedence[] = { 0, 10, 10, 10, 9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 5, 4, 3, 2, 1 };


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SPPValue::Init(uint64 ulliValue, bool bUnsigned)
{
	this->ulliValue = ulliValue;
	this->bUnsigned = bUnsigned;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SPPValue::IsTrue(void) const
{
	return ulliValue != 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int64 SPPValue::Signed(void)
{
	return (int64)ulliValue;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
TRISTATE CPreprocessorExpression::Evaluate(CArrayPPExpressionTokens* pasTokens, size uiTextLength, CChars* pszError)
{
	CPreprocessorExpression		cExpression;
	TRISTATE					tResult;

	cExpression.Init(pasTokens, uiTextLength, pszError);
	tResult = cExpression.Evaluate();
	cExpression.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorExpression::Init(CArrayPPExpressionTokens* pasTokens, size uiTextLength, CChars* pszError)
{
	mpasTokens = pasTokens;
	miToken = 0;
	mbAfterToken = false;
	muiTextLength = uiTextLength;
	mpszError = pszError;
	mbError = false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorExpression::Kill(void)
{
	mpasTokens = NULL;
	mpszError = NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
TRISTATE CPreprocessorExpression::Evaluate(void)
{
	SPPValue	sValue;

	if (Peek() == NULL)
	{
		Error("Expected an expression");
		return TRIERROR;
	}
	sValue = Conditional(true);
	if (mbError)
	{
		return TRIERROR;
	}
	if (Peek() != NULL)
	{
		Error("Unexpected text");
		return TRIERROR;
	}
	return sValue.IsTrue() ? TRITRUE : TRIFALSE;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Conditional(bool bEvaluate)
{
	SPPValue	sCondition;
	SPPValue	sTrue;
	SPPValue	sFalse;
	SPPValue	sResult;

	sCondition = Binary(1, bEvaluate);
	if (mbError)
	{
		return sCondition;
	}

	if (!GetPunctuator("?"))
	{
		return sCondition;
	}

	sTrue = Conditional(bEvaluate && sCondition.IsTrue());
	if (mbError)
	{
		return sTrue;
	}

	if (!GetPunctuator(":"))
	{
		return Error("Expected ':'");
	}

	sFalse = Conditional(bEvaluate && !sCondition.IsTrue());
	if (mbError)
	{
		return sFalse;
	}

	//The usual arithmetic conversions apply to the second and third operands.
	sResult = sCondition.IsTrue() ? sTrue : sFalse;
	sResult.bUnsigned = sTrue.bUnsigned || sFalse.bUnsigned;
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Binary(int iMinPrecedence, bool bEvaluate)
{
	SPPValue	sLeft;
	SPPValue	sRight;
	int			iOperator;
	int			iPrecedence;
	bool		bEvaluateRight;

	sLeft = Unary(bEvaluate);
	if (mbError)
	{
		return sLeft;
	}

	for (;;)
	{
		iOperator = PeekBinaryOperator();
		if (iOperator == PPO_None)
		{
			return sLeft;
		}

		iPrecedence = giPPOperatorPrecedence[iOperator];
		if (iPrecedence < iMinPrecedence)
		{
			return sLeft;
		}
		Next();

		//&& and || do not evaluate their right operand when the left decides the result.
		bEvaluateRight = bEvaluate;
		if (iOperator == PPO_LogicalAnd)
		{
			bEvaluateRight = bEvaluate && sLeft.IsTrue();
		}
		else if (iOperator == PPO_LogicalOr)
		{
			bEvaluateRight = bEvaluate && !sLeft.IsTrue();
		}

		sRight = Binary(iPrecedence + 1, bEvaluateRight);
		if (mbError)
		{
			return sRight;
		}

		sLeft = Apply(iOperator, sLeft, sRight, bEvaluate);
		if (mbError)
		{
			return sLeft;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Apply(int iOperator, SPPValue sLeft, SPPValue sRight, bool bEvaluate)
{
	SPPValue	sResult;
	bool		bUnsigned;
	uint64		ulliLeft;
	uint64		ulliRight;
	int64		lliLeft;
	int64		lliRight;

	bUnsigned = sLeft.bUnsigned || sRight.bUnsigned;
	ulliLeft = sLeft.ulliValue;
	ulliRight = sRight.ulliValue;
	lliLeft = sLeft.Signed();
	lliRight = sRight.Signed();

	switch (iOperator)
	{
	case PPO_Multiply:
		sResult.Init(ulliLeft * ulliRight, bUnsigned);
		return sResult;

	case PPO_Divide:
	case PPO_Remainder:
		if (ulliRight == 0)
		{
			if (bEvaluate)
			{
				return Error("Division by zero");
			}
			sResult.Init(0, bUnsigned);
			return sResult;
		}
		if (bUnsigned)
		{
			sResult.Init((iOperator == PPO_Divide) ? (ulliLeft / ulliRight) : (ulliLeft % ulliRight), true);
		}
		else if ((lliRight == -1) && (ulliLeft == 0x8000000000000000ULL))
		{
			//INT64_MIN / -1 overflows; the remainder is zero.
			sResult.Init((iOperator == PPO_Divide) ? ulliLeft : 0, false);
		}
		else
		{
			sResult.Init((uint64)((iOperator == PPO_Divide) ? (lliLeft / lliRight) : (lliLeft % lliRight)), false);
		}
		return sResult;

	case PPO_Add:
		sResult.Init(ulliLeft + ulliRight, bUnsigned);
		return sResult;

	case PPO_Subtract:
		sResult.Init(ulliLeft - ulliRight, bUnsigned);
		return sResult;

	case PPO_ShiftLeft:
	case PPO_ShiftRight:
		//The result has the type of the left operand.
		if (ulliRight >= 64)
		{
			sResult.Init(((iOperator == PPO_ShiftRight) && !sLeft.bUnsigned && (lliLeft < 0)) ? (uint64)-1 : 0, sLeft.bUnsigned);
		}
		else if (iOperator == PPO_ShiftLeft)
		{
			sResult.Init(ulliLeft << ulliRight, sLeft.bUnsigned);
		}
		else if (sLeft.bUnsigned)
		{
			sResult.Init(ulliLeft >> ulliRight, true);
		}
		else
		{
			sResult.Init((uint64)(lliLeft >> ulliRight), false);
		}
		return sResult;

	case PPO_Less:
		sResult.Init(bUnsigned ? (ulliLeft < ulliRight) : (lliLeft < lliRight), false);
		return sResult;

	case PPO_LessEqual:
		sResult.Init(bUnsigned ? (ulliLeft <= ulliRight) : (lliLeft <= lliRight), false);
		return sResult;

	case PPO_Greater:
		sResult.Init(bUnsigned ? (ulliLeft > ulliRight) : (lliLeft > lliRight), false);
		return sResult;

	case PPO_GreaterEqual:
		sResult.Init(bUnsigned ? (ulliLeft >= ulliRight) : (lliLeft >= lliRight), false);
		return sResult;

	case PPO_Equal:
		sResult.Init(ulliLeft == ulliRight, false);
		return sResult;

	case PPO_NotEqual:
		sResult.Init(ulliLeft != ulliRight, false);
		return sResult;

	case PPO_BitAnd:
		sResult.Init(ulliLeft & ulliRight, bUnsigned);
		return sResult;

	case PPO_BitXor:
		sResult.Init(ulliLeft ^ ulliRight, bUnsigned);
		return sResult;

	case PPO_BitOr:
		sResult.Init(ulliLeft | ulliRight, bUnsigned);
		return sResult;

	case PPO_LogicalAnd:
		sResult.Init(sLeft.IsTrue() && sRight.IsTrue(), false);
		return sResult;

	case PPO_LogicalOr:
		sResult.Init(sLeft.IsTrue() || sRight.IsTrue(), false);
		return sResult;
	}

	return Error("Unknown operator");
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Unary(bool bEvaluate)
{
	SPPValue	sValue;

	if (GetPunctuator("!"))
	{
		sValue = Unary(bEvaluate);
		sValue.Init(!sValue.IsTrue(), false);
		return sValue;
	}
	else if (GetPunctuator("~"))
	{
		sValue = Unary(bEvaluate);
		sValue.ulliValue = ~sValue.ulliValue;
		return sValue;
	}
	else if (GetPunctuator("-"))
	{
		sValue = Unary(bEvaluate);
		sValue.ulliValue = (uint64)0 - sValue.ulliValue;
		return sValue;
	}
	else if (GetPunctuator("+"))
	{
		return Unary(bEvaluate);
	}
	return Primary(bEvaluate);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Primary(bool bEvaluate)
{
	SPPValue			sValue;
	SPPExpressionToken*	psToken;
	char				c;

	if (GetPunctuator("("))
	{
		sValue = Conditional(bEvaluate);
		if (mbError)
		{
			return sValue;
		}
		if (!GetPunctuator(")"))
		{
			return Error("Expected ')'");
		}
		return sValue;
	}

	psToken = Peek();
	if (psToken == NULL)
	{
		return Error("Expected a value");
	}
	c = psToken->szText[0];
	if (((c >= '0') && (c <= '9')) || ((c == '.') && (psToken->uiLength > 1) && (psToken->szText[1] >= '0') && (psToken->szText[1] <= '9')))
	{
		return Number(psToken);
	}
	//A character literal, with its prefix (L, u, U or u8) if it has one.
	if ((c == '\'') || (psToken->uiKind == PTK_Character))
	{
		return Character(psToken);
	}
	if (IsCPPNameCharacter(c))
	{
		//Identifiers left after macro expansion are 0, except for true and false.
		Next();
		if ((psToken->uiLength == 4) && (memcmp(psToken->szText, "true", 4) == 0))
		{
			sValue.Init(1, false);
		}
		else
		{
			sValue.Init(0, false);
		}
		return sValue;
	}
	return Error("Expected a value");
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Number(SPPExpressionToken* psToken)
{
	SPPValue				sValue;
	SNumberLiteral			sLiteral;
	ENumberLiteralResult	eResult;

	//The token is the pp-number.  [lex.ppnumber]
	Next();
	eResult = ParseNumberLiteral(psToken->szText, psToken->uiLength, &sLiteral);
	if (NumberLiteralError(eResult))
	{
		return Error(NumberLiteralError(eResult));
	}
	if (eResult == NLR_Floating)
	{
		return Error("Floating point in a preprocessor expression");
	}
	if (sLiteral.uiUserSuffix != 0)
	{
		return Error("User-defined literal in a preprocessor expression");
	}
	//A literal too large for intmax_t is uintmax_t.
	sValue.Init(sLiteral.ulliValue, sLiteral.bUnsigned || (sLiteral.ulliValue > 0x7FFFFFFFFFFFFFFFULL));
	return sValue;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Character(SPPExpressionToken* psToken)
{
	SPPValue			sValue;
	SCharacterLiteral	sLiteral;
	const char*			szError;
	int64				lliValue;

	//The value it has in code (ParseCharacterLiteral and CharacterLiteralValue, which the tokeniser uses too).
	szError = CharacterLiteralError(ParseCharacterLiteral(psToken->szText, psToken->uiLength, &sLiteral));
	if (szError)
	{
		return Error(szError);
	}
	Next();
	lliValue = CharacterLiteralValue(&sLiteral);
	sValue.Init((uint64)lliValue, false);
	return sValue;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CPreprocessorExpression::PeekBinaryOperator(void)
{
	//Indexed by EPPOperator.
	static const char*	gaszOperators[] = { NULL, "*", "/", "%", "+", "-", "<<", ">>", "<", "<=", ">", ">=", "==", "!=", "&", "^", "|", "&&", "||" };
	SPPExpressionToken*	psToken;
	int					i;

	psToken = Peek();
	if ((psToken == NULL) || (psToken->uiKind != PTK_Punctuator))
	{
		return PPO_None;
	}
	for (i = PPO_Multiply; i <= PPO_LogicalOr; i++)
	{
		if ((StrLen(gaszOperators[i]) == psToken->uiLength) && (memcmp(gaszOperators[i], psToken->szText, psToken->uiLength) == 0))
		{
			return i;
		}
	}
	return PPO_None;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPExpressionToken* CPreprocessorExpression::Peek(void)
{
	mbAfterToken = false;
	return mpasTokens->SafeGet(miToken);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CPreprocessorExpression::Next(void)
{
	miToken++;
	mbAfterToken = true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CPreprocessorExpression::GetPunctuator(const char* szPunctuator)
{
	SPPExpressionToken*	psToken;

	psToken = Peek();
	if ((psToken != NULL) && (psToken->uiKind == PTK_Punctuator) && (StrLen(szPunctuator) == psToken->uiLength) && (memcmp(szPunctuator, psToken->szText, psToken->uiLength) == 0))
	{
		Next();
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CPreprocessorExpression::Column(void)
{
	SPPExpressionToken*	psToken;

	//0 based, as the tokens' columns are.
	if (mbAfterToken)
	{
		psToken = mpasTokens->Get(miToken - 1);
		return psToken->uiColumn + psToken->uiLength;
	}
	psToken = mpasTokens->SafeGet(miToken);
	return psToken ? psToken->uiColumn : muiTextLength;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SPPValue CPreprocessorExpression::Error(const char* szError)
{
	SPPValue	sValue;

	if (!mbError)
	{
		mbError = true;
		mpszError->Append(szError);
		mpszError->Append(" at column ");
		mpszError->Append((int)Column() + 1);
		mpszError->Append(".");
	}
	sValue.Init(0, false);
	return sValue;
}

