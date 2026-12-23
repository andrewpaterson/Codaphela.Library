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
#include "CPPSyntaxes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxUnaryExpression::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression::Init(pcTree, pcParent);
	meOperator = CT_Subtract;
	mbPostfix = false;
	mpcOperand = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxUnaryExpression::PrettyPrint(CChars* pszDest, int iDepth)
{
	if (mbPostfix)
	{
		PrintNode(pszDest, mpcOperand, iDepth);
		PrintKeyword(pszDest, meOperator);
	}
	else
	{
		PrintKeyword(pszDest, meOperator);
		PrintNode(pszDest, mpcOperand, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxUnaryExpression::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Enum(&meOperator);
	pcFields->Bool(&mbPostfix);
	pcFields->Child(&mpcOperand);
}


//////////////////////////////////////////////////////////////////////////
//
// What an expression that is &e takes the address of, neither in parentheses,
// or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPSyntaxUnaryExpression::AddressOperand(CCPPSyntax* pcExpression)
{
	CCPPSyntax*	pcUnary;

	pcUnary = CPPSkipParentheses(pcExpression);
	if (!pcUnary || (pcUnary->GetKind() != CPPS_UnaryExpression) || (((CCPPSyntaxUnaryExpression*)pcUnary)->meOperator != CT_BitwiseAnd))
	{
		return NULL;
	}
	return CPPSkipParentheses(((CCPPSyntaxUnaryExpression*)pcUnary)->mpcOperand);
}
