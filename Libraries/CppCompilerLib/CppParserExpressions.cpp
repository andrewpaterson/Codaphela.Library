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
#include "CTIdentifier.h"
#include "CTUserLiteral.h"
#include "CppParser.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression*		pcLeft;
	CCPPSyntaxExpression*		pcRight;
	CCPPSyntaxBinaryExpression*	pcComma;

	//expression , assignment-expression  [expr.comma]
	pcLeft = ParseAssignmentExpression(pcParent);
	if (!pcLeft)
	{
		return NULL;
	}

	while (Is(CT_Comma))
	{
		Next();
		pcRight = ParseAssignmentExpression(pcParent);
		if (!pcRight)
		{
			return NULL;
		}
		pcComma = mpcMemory->Create<CCPPSyntaxBinaryExpression>(pcParent);
		pcComma->meOperator = CT_Comma;
		pcComma->mpcLeft = pcLeft;
		pcComma->mpcRight = pcRight;
		pcLeft->mpcParent = pcComma;
		pcRight->mpcParent = pcComma;
		pcComma->SetTokens(pcLeft->miFirstToken, PreviousToken());
		pcLeft = pcComma;
	}
	return pcLeft;
}


//////////////////////////////////////////////////////////////////////////
//
// A binary expression of two operands read, up to the token before the current one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::MakeBinary(CCPPSyntax* pcParent, CCPPSyntaxExpression* pcLeft, ECppTokens eOperator, CCPPSyntax* pcRight)
{
	CCPPSyntaxBinaryExpression*	pcBinary;

	pcBinary = mpcMemory->Create<CCPPSyntaxBinaryExpression>(pcParent);
	pcBinary->meOperator = eOperator;
	pcBinary->mpcLeft = pcLeft;
	pcBinary->mpcRight = pcRight;
	pcLeft->mpcParent = pcBinary;
	pcRight->mpcParent = pcBinary;
	pcBinary->SetTokens(pcLeft->miFirstToken, PreviousToken());
	return pcBinary;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseAssignmentExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression*		pcLeft;
	CCPPSyntax*					pcRight;
	CCPPSyntaxThrowExpression*	pcThrow;
	ECppTokens					eOperator;

	//conditional-expression, logical-or-expression assignment-operator initializer-clause or throw-expression.
	//[expr.ass] [except.throw]
	if (Is(CT_throw))
	{
		pcThrow = mpcMemory->Create<CCPPSyntaxThrowExpression>(pcParent);
		pcThrow->miFirstToken = CurrentToken();
		Next();
		if (!Is(CT_SemiColon) && !Is(CT_CloseRoundBracket) && !Is(CT_Comma) && !Is(CT_Colon))
		{
			pcThrow->mpcOperand = ParseAssignmentExpression(pcThrow);
			if (!pcThrow->mpcOperand)
			{
				return NULL;
			}
		}
		pcThrow->miLastToken = PreviousToken();
		return pcThrow;
	}

	pcLeft = ParseConditionalExpression(pcParent);
	if (!pcLeft)
	{
		return NULL;
	}

	if (Peek(0) && Peek(0)->IsReservedWord() && IsCPPAssignment(((CCTReservedWord*)Peek(0))->GetToken()))
	{
		eOperator = ((CCTReservedWord*)Peek(0))->GetToken();
		Next();
		pcRight = ParseInitializerClause(pcParent);
		if (!pcRight)
		{
			return NULL;
		}
		return MakeBinary(pcParent, pcLeft, eOperator, pcRight);
	}
	return pcLeft;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseConditionalExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression*				pcCondition;
	CCPPSyntaxConditionalExpression*	pcConditional;
	bool								bNoGreater;

	//logical-or-expression ? expression : assignment-expression  [expr.cond]
	pcCondition = ParseBinaryExpression(pcParent, 3);
	if (!pcCondition)
	{
		return NULL;
	}

	if (!Is(CT_QuestionMark))
	{
		return pcCondition;
	}
	Next();

	pcConditional = mpcMemory->Create<CCPPSyntaxConditionalExpression>(pcParent);
	pcConditional->mpcCondition = pcCondition;
	pcCondition->mpcParent = pcConditional;
	bNoGreater = mbNoGreater;
	mbNoGreater = false;
	pcConditional->mpcTrue = ParseExpression(pcConditional);
	mbNoGreater = bNoGreater;
	if (!pcConditional->mpcTrue || !Expect(CT_Colon))
	{
		return NULL;
	}
	pcConditional->mpcFalse = ParseAssignmentExpression(pcConditional);
	if (!pcConditional->mpcFalse)
	{
		return NULL;
	}
	pcConditional->SetTokens(pcCondition->miFirstToken, PreviousToken());
	return pcConditional;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseConstantExpression(CCPPSyntax* pcParent)
{
	return ParseConditionalExpression(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CCPPParser::GetBinaryPrecedence(void)
{
	CCPPToken*	pcToken;

	//Higher binds tighter.  In a template argument list '>' ends the argument.  [expr] [temp.names] 3
	pcToken = Peek(0);
	if (!pcToken || !pcToken->IsReservedWord())
	{
		return 0;
	}

	switch (((CCTReservedWord*)pcToken)->GetToken())
	{
	case CT_MemberFunctionPointerIndirection:
	case CT_MemberByPointerFunctionPointerIndirection:
		return 13;
	case CT_Multiply:
	case CT_Divide:
	case CT_Modulus:
		return 12;
	case CT_Add:
	case CT_Subtract:
		return 11;
	case CT_LeftShift:
		return 10;
	case CT_RightShift:
		return (mbNoGreater || IsHalf()) ? 0 : 10;
	case CT_LessThan:
	case CT_LessThanEqualTo:
	case CT_GreaterThanEqualTo:
		return 9;
	case CT_GreaterThan:
		return mbNoGreater ? 0 : 9;
	case CT_EqualTo:
	case CT_NotEqualTo:
		return 8;
	case CT_BitwiseAnd:
		return 7;
	case CT_BitwiseXor:
		return 6;
	case CT_BitwiseOr:
		return 5;
	case CT_LogicalAnd:
		return 4;
	case CT_LogicalOr:
		return 3;
	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseBinaryExpression(CCPPSyntax* pcParent, int iMinPrecedence)
{
	CCPPSyntaxExpression*		pcLeft;
	CCPPSyntaxExpression*		pcRight;
	ECppTokens					eOperator;
	int							iPrecedence;

	//Precedence climbing over the left associative binary operators.
	pcLeft = ParseCastExpression(pcParent);
	if (!pcLeft)
	{
		return NULL;
	}

	for (;;)
	{
		iPrecedence = GetBinaryPrecedence();
		if ((iPrecedence == 0) || (iPrecedence < iMinPrecedence))
		{
			return pcLeft;
		}

		eOperator = ((CCTReservedWord*)Peek(0))->GetToken();
		Next();
		pcRight = ParseBinaryExpression(pcParent, iPrecedence + 1);
		if (!pcRight)
		{
			return NULL;
		}
		pcLeft = MakeBinary(pcParent, pcLeft, eOperator, pcRight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsCastAhead(void)
{
	SCPPTentative		sTentative;
	CCPPSyntaxTypeId*	pcType;
	CCPPSyntax*			pcSpecifier;
	bool				bCast;

	//( type-id ) cast-expression.  The current token is '('.  [expr.cast]
	BeginTentative(&sTentative);
	Next();
	if (!IsTypeIdStart())
	{
		EndTentative(&sTentative, false);
		return false;
	}

	pcType = ParseTypeId(NULL);
	bCast = pcType && Is(CT_CloseRoundBracket);
	pcSpecifier = (bCast && pcType->mpcSpecifiers) ? pcType->mpcSpecifiers->mpcType : NULL;
	if (pcSpecifier && (pcSpecifier->GetKind() == CPPS_NamedTypeSpecifier) && ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifier)->mpcName->IsQualifiedByDecltype())
	{
		//( decltype(e)::name ) is a cast only if the name is a type, which the parser was not told.
		Next();
		bCast = IsDecltypeMemberCast(((CCPPSyntaxNamedTypeSpecifier*)pcSpecifier)->mpcName);
	}
	else if (bCast && pcType->mpcDeclarator && pcType->mpcDeclarator->IsFunction())
	{
		//( S() ) reads as the type of a function too, and is a value in parentheses where no operand follows.  [dcl.ambig.res] 2
		Next();
		bCast = IsOperandAhead();
	}
	return EndTentative(&sTentative, bCast);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether ( decltype(e)::name ), which read as a type-id and has been
// passed, is a cast: it is if its operand follows, and is the member's
// value in parentheses if what follows is no operand (;  ]  /  == ...).
// Before + - * and &, which begin an operand and also continue an
// expression, the name says which (DecltypeMemberIsType), and where the
// parser can't tell it is taken as a cast.  [expr.cast], [dcl.type.simple]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsDecltypeMemberCast(CCPPSyntaxName* pcName)
{
	int	iType;

	iType = Peek(0) ? DecltypeMemberIsType(pcName) : -1;
	return (iType != -1) ? (iType == 1) : IsOperandAhead();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the operand of a cast can begin here, after the brackets of its
// type.  What begins one and also continues an expression ( + - * & and an
// open bracket) is taken to begin it.  [expr.cast] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsOperandAhead(void)
{
	CCPPToken*	pcToken;

	pcToken = Peek(0);
	if (!pcToken)
	{
		return false;
	}
	if (!pcToken->IsReservedWord())
	{
		return true;
	}
	switch (((CCTReservedWord*)pcToken)->GetToken())
	{
	case CT_Add:
	case CT_Subtract:
	case CT_Multiply:
	case CT_BitwiseAnd:
		return true;
	case CT_SemiColon:
	case CT_CloseRoundBracket:
	case CT_CloseSquareBracket:
	case CT_CloseCurlyBracket:
	case CT_OpenSquareBracket:
	case CT_Comma:
	case CT_QuestionMark:
	case CT_Colon:
	case CT_Member:
	case CT_MemberByPointer:
		return false;
	default:
		return !IsCPPAssignment(((CCTReservedWord*)pcToken)->GetToken()) && (GetBinaryPrecedence() == 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member decltype(e)::name names is a type (1) or not (0),
// where the parser can tell (-1 where it can't): e is the name of a
// variable or a parameter declared with a class's name, or a call of a
// function by its name whose declarations all return a class by its name,
// in which the member is found.
//
//////////////////////////////////////////////////////////////////////////
int CCPPParser::DecltypeMemberIsType(CCPPSyntaxName* pcName)
{
	CCPPSyntaxTypeId*			pcDecltype;
	CCPPSyntax*					pcOperand;
	CCPPSymbol*					pcSymbol;
	int64						lliMember;
	int							iType;
	int							iFound;

	if (pcName->macpComponents.NumElements() != 2)
	{
		return -1;
	}
	pcDecltype = ((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(0))->mpcType;
	pcOperand = (pcDecltype && pcDecltype->mpcSpecifiers && pcDecltype->mpcSpecifiers->mpcType && (pcDecltype->mpcSpecifiers->mpcType->GetKind() == CPPS_DecltypeSpecifier)) ? ((CCPPSyntaxDecltypeSpecifier*)pcDecltype->mpcSpecifiers->mpcType)->mpcOperand : NULL;
	lliMember = GetTokenIdentifier(((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(1))->miName);
	if (pcOperand && (pcOperand->GetKind() == CPPS_IdExpression))
	{
		pcSymbol = ((CCPPSyntaxIdExpression*)pcOperand)->mpcName->mpcSymbol;
		return pcSymbol ? DeclaredClassMemberIsType(pcSymbol->mpcDeclaration, false, lliMember) : -1;
	}
	if (pcOperand && (pcOperand->GetKind() == CPPS_CallExpression) && ((CCPPSyntaxCallExpression*)pcOperand)->mpcCallee && (((CCPPSyntaxCallExpression*)pcOperand)->mpcCallee->GetKind() == CPPS_IdExpression))
	{
		//decltype(f())::name: what each overload of f returns has the member, all as a type or all not.
		pcSymbol = ((CCPPSyntaxIdExpression*)((CCPPSyntaxCallExpression*)pcOperand)->mpcCallee)->mpcName->mpcSymbol;
		iFound = -1;
		for (; pcSymbol; pcSymbol = pcSymbol->mpcNext)
		{
			iType = (pcSymbol->meKind == CPPSK_Function) ? DeclaredClassMemberIsType(pcSymbol->mpcDeclaration, true, lliMember) : -1;
			if ((iType == -1) || ((iFound != -1) && (iFound != iType)))
			{
				return -1;
			}
			iFound = iType;
		}
		return iFound;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether lliMember is a type (1) or not (0) in the class a declaration
// declares its variable (bFunction false) or its function's return
// (bFunction true) with by the class's name, no more; -1 if the parser
// can't tell.  See DecltypeMemberIsType.
//
//////////////////////////////////////////////////////////////////////////
int CCPPParser::DeclaredClassMemberIsType(CCPPSyntax* pcDeclaration, bool bFunction, int64 lliMember)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSymbol*					pcSymbol;

	pcSpecifiers = NULL;
	pcDeclarator = NULL;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Parameter) && !bFunction)
	{
		pcSpecifiers = ((CCPPSyntaxParameter*)pcDeclaration)->mpcSpecifiers;
		pcDeclarator = ((CCPPSyntaxParameter*)pcDeclaration)->mpcDeclarator;
	}
	else if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator) && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_SimpleDeclaration))
	{
		pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcDeclaration->mpcParent)->mpcSpecifiers;
		pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
	}
	else if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_FunctionDefinition) && bFunction)
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcSpecifiers;
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcDeclarator;
	}
	if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_NamedTypeSpecifier) || !pcDeclarator || (pcDeclarator->NumPointers() != 0) || pcDeclarator->mpcNested ||
		(pcDeclarator->macpSuffixes.NumElements() != (bFunction ? 1 : 0)) || (bFunction && !pcDeclarator->IsFunction()))
	{
		return -1;
	}
	pcSymbol = ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName->mpcSymbol;
	if (!pcSymbol || (pcSymbol->meKind != CPPSK_Class) || !pcSymbol->mpcMembers)
	{
		return -1;
	}
	pcSymbol = pcSymbol->mpcMembers->FindMember(lliMember);
	if (!pcSymbol)
	{
		return -1;
	}
	return pcSymbol->IsType() ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseCastExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxCastExpression*	pcCast;
	bool						bNoGreater;

	if (Is(CT_OpenRoundBracket) && IsCastAhead())
	{
		pcCast = mpcMemory->Create<CCPPSyntaxCastExpression>(pcParent);
		pcCast->miFirstToken = CurrentToken();
		Next();
		bNoGreater = mbNoGreater;
		mbNoGreater = false;
		pcCast->mpcType = ParseTypeId(pcCast);
		mbNoGreater = bNoGreater;
		if (!pcCast->mpcType || !Expect(CT_CloseRoundBracket))
		{
			return NULL;
		}

		if (Is(CT_OpenCurlyBracket))
		{
			Error("Compound literals are not C++.");
			return NULL;
		}
		pcCast->mpcOperand = ParseCastExpression(pcCast);
		if (!pcCast->mpcOperand)
		{
			return NULL;
		}
		pcCast->miLastToken = PreviousToken();
		return pcCast;
	}
	return ParseUnaryExpression(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
// ( expression ), in which a > is greater than, whatever it is outside.  NULL is an error.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseBracketedExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression*	pcExpression;
	bool					bNoGreater;

	if (!Expect(CT_OpenRoundBracket))
	{
		return NULL;
	}
	bNoGreater = mbNoGreater;
	mbNoGreater = false;
	pcExpression = ParseExpression(pcParent);
	mbNoGreater = bNoGreater;
	if (!pcExpression || !Expect(CT_CloseRoundBracket))
	{
		return NULL;
	}
	return pcExpression;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseUnaryExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxUnaryExpression*		pcUnary;
	CCPPSyntaxNoexceptExpression*	pcNoexcept;
	CCPPToken*						pcToken;
	ECppTokens						eToken;

	//[expr.unary]
	pcToken = Peek(0);
	if (!pcToken)
	{
		Error("Expected an expression.");
		return NULL;
	}

	if (pcToken->IsReservedWord())
	{
		eToken = ((CCTReservedWord*)pcToken)->GetToken();
		switch (eToken)
		{
		case CT_Increment:
		case CT_Decrement:
		case CT_Multiply:
		case CT_BitwiseAnd:
		case CT_Add:
		case CT_Subtract:
		case CT_LogicalNot:
		case CT_BitwiseNot:
			pcUnary = mpcMemory->Create<CCPPSyntaxUnaryExpression>(pcParent);
			pcUnary->miFirstToken = CurrentToken();
			pcUnary->meOperator = eToken;
			Next();
			pcUnary->mpcOperand = ParseCastExpression(pcUnary);
			if (!pcUnary->mpcOperand)
			{
				return NULL;
			}
			pcUnary->miLastToken = PreviousToken();
			return pcUnary;

		case CT_sizeof:
		case CT_alignof:
		case CT___alignof__:
			return ParseSizeofExpression(pcParent);

		case CT_noexcept:
			pcNoexcept = mpcMemory->Create<CCPPSyntaxNoexceptExpression>(pcParent);
			pcNoexcept->miFirstToken = CurrentToken();
			Next();
			pcNoexcept->mpcOperand = ParseBracketedExpression(pcNoexcept);
			if (!pcNoexcept->mpcOperand)
			{
				return NULL;
			}
			pcNoexcept->miLastToken = PreviousToken();
			return pcNoexcept;

		case CT_new:
			return ParseNewExpression(pcParent);

		case CT_delete:
			return ParseDeleteExpression(pcParent);

		case CT___extension__:
			Next();
			return ParseCastExpression(pcParent);

		case CT_ScopeResolution:
			if (IsAhead(1, CT_new))
			{
				return ParseNewExpression(pcParent);
			}
			if (IsAhead(1, CT_delete))
			{
				return ParseDeleteExpression(pcParent);
			}
			break;

		default:
			break;
		}
	}
	return ParsePostfixExpression(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParsePostfixExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxExpression*			pcExpression;
	CCPPSyntaxSubscriptExpression*	pcSubscript;
	CCPPSyntaxCallExpression*		pcCall;
	CCPPSyntaxMemberExpression*		pcMember;
	CCPPSyntaxUnaryExpression*		pcUnary;
	bool							bNoGreater;

	//[expr.post]
	pcExpression = ParsePrimaryExpression(pcParent);
	if (!pcExpression)
	{
		return NULL;
	}

	for (;;)
	{
		if (Is(CT_OpenSquareBracket))
		{
			pcSubscript = mpcMemory->Create<CCPPSyntaxSubscriptExpression>(pcParent);
			pcSubscript->miFirstToken = pcExpression->miFirstToken;
			pcSubscript->mpcArray = pcExpression;
			pcExpression->mpcParent = pcSubscript;
			Next();
			bNoGreater = mbNoGreater;
			mbNoGreater = false;
			pcSubscript->mpcIndex = Is(CT_OpenCurlyBracket) ? (CCPPSyntax*)ParseBracedInitList(pcSubscript) : (CCPPSyntax*)ParseExpression(pcSubscript);
			mbNoGreater = bNoGreater;
			if (!pcSubscript->mpcIndex || !Expect(CT_CloseSquareBracket))
			{
				return NULL;
			}
			pcSubscript->miLastToken = PreviousToken();
			pcExpression = pcSubscript;
		}
		else if (Is(CT_OpenRoundBracket))
		{
			pcCall = mpcMemory->Create<CCPPSyntaxCallExpression>(pcParent);
			pcCall->miFirstToken = pcExpression->miFirstToken;
			pcCall->mpcCallee = pcExpression;
			pcExpression->mpcParent = pcCall;
			Next();
			bNoGreater = mbNoGreater;
			mbNoGreater = false;
			if (!ParseExpressionList(&pcCall->macpArguments, pcCall, CT_CloseRoundBracket))
			{
				mbNoGreater = bNoGreater;
				return NULL;
			}
			mbNoGreater = bNoGreater;
			if (!Expect(CT_CloseRoundBracket))
			{
				return NULL;
			}
			pcCall->miLastToken = PreviousToken();
			pcExpression = pcCall;
			if ((miTemplates > 0) && (miTentative == 0) && (pcCall->macpArguments.NumElements() == 0) && (pcCall->mpcCallee->GetKind() == CPPS_IdExpression) &&
				((CCPPSyntaxIdExpression*)pcCall->mpcCallee)->mpcName->IsSimple() && !((CCPPSyntaxIdExpression*)pcCall->mpcCallee)->mpcName->mpcSymbol &&
				!IsReservedName(TokenIdentifier(((CCPPSyntaxIdExpression*)pcCall->mpcCallee)->mpcName->GetLast()->miName)))
			{
				//(Not a name reserved for the compiler, __builtin_trap(), which nothing declares.)
				//f() with no arguments can't depend on a template parameter: f is found where the template is written.
				//[temp.res] 10, [temp.dep] 1
				ErrorAt(pcCall->miFirstToken, (char*)"The function isn't declared, and no argument depends on a template parameter for it to be found later");
			}
		}
		else if (Is(CT_Member) || Is(CT_MemberByPointer))
		{
			pcMember = mpcMemory->Create<CCPPSyntaxMemberExpression>(pcParent);
			pcMember->miFirstToken = pcExpression->miFirstToken;
			pcMember->mpcObject = pcExpression;
			pcMember->mbArrow = Is(CT_MemberByPointer);
			pcExpression->mpcParent = pcMember;
			Next();
			mbMemberName = true;
			pcMember->mpcName = ParseName(pcMember, false, NULL);
			mbMemberName = false;
			if (!pcMember->mpcName)
			{
				return NULL;
			}
			pcMember->miLastToken = PreviousToken();
			pcExpression = pcMember;
			CheckDependentMemberTemplate(pcMember);
		}
		else if (Is(CT_Increment) || Is(CT_Decrement))
		{
			pcUnary = mpcMemory->Create<CCPPSyntaxUnaryExpression>(pcParent);
			pcUnary->miFirstToken = pcExpression->miFirstToken;
			pcUnary->meOperator = ((CCTReservedWord*)Peek(0))->GetToken();
			pcUnary->mbPostfix = true;
			pcUnary->mpcOperand = pcExpression;
			pcExpression->mpcParent = pcUnary;
			Next();
			pcUnary->miLastToken = PreviousToken();
			pcExpression = pcUnary;
		}
		else
		{
			return pcExpression;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTypeId* CCPPParser::CreateSimpleTypeId(CCPPSyntax* pcParent)
{
	CCPPSyntaxTypeId*				pcType;
	CCPPSyntaxKeywordSpecifier*		pcKeyword;
	ECppTokens						eToken;

	//The simple type specifiers of int(x) or unsigned long(x).  [expr.type.conv]
	pcType = mpcMemory->Create<CCPPSyntaxTypeId>(pcParent);
	pcType->miFirstToken = CurrentToken();
	pcType->mpcSpecifiers = mpcMemory->Create<CCPPSyntaxDeclSpecifiers>(pcType);
	pcType->mpcSpecifiers->miFirstToken = CurrentToken();
	while (Peek(0) && Peek(0)->IsReservedWord() && IsSimpleTypeKeyword(((CCTReservedWord*)Peek(0))->GetToken()))
	{
		eToken = ((CCTReservedWord*)Peek(0))->GetToken();
		pcKeyword = mpcMemory->Create<CCPPSyntaxKeywordSpecifier>(pcType->mpcSpecifiers);
		pcKeyword->meKeyword = eToken;
		pcKeyword->SetTokens(CurrentToken(), CurrentToken());
		pcType->mpcSpecifiers->macpSpecifiers.Add(pcKeyword);
		pcType->mpcSpecifiers->CountTypeKeyword(eToken);
		Next();
	}
	pcType->mpcSpecifiers->miLastToken = PreviousToken();
	pcType->miLastToken = PreviousToken();
	return pcType;
}


//////////////////////////////////////////////////////////////////////////
//
// A type-id that is one type specifier and nothing else: the type of T(x)
// and of decltype(e)(x), and decltype(e) as a name's qualifier.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTypeId* CCPPParser::WrapTypeSpecifier(CCPPSyntax* pcParent, CCPPSyntaxTypeSpecifier* pcSpecifier)
{
	CCPPSyntaxTypeId*	pcType;

	pcType = mpcMemory->Create<CCPPSyntaxTypeId>(pcParent);
	pcType->mpcSpecifiers = mpcMemory->Create<CCPPSyntaxDeclSpecifiers>(pcType);
	pcSpecifier->mpcParent = pcType->mpcSpecifiers;
	pcType->mpcSpecifiers->mpcType = pcSpecifier;
	pcType->mpcSpecifiers->macpSpecifiers.Add(pcSpecifier);
	pcType->mpcSpecifiers->SetTokens(pcSpecifier->miFirstToken, pcSpecifier->miLastToken);
	pcType->SetTokens(pcSpecifier->miFirstToken, pcSpecifier->miLastToken);
	return pcType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseConstructExpression(CCPPSyntax* pcParent, CCPPSyntaxTypeId* pcType)
{
	CCPPSyntaxConstructExpression*	pcConstruct;
	ECPPInitializer					eKind;

	//T(x) or T{x}.  [expr.type.conv]
	pcConstruct = mpcMemory->Create<CCPPSyntaxConstructExpression>(pcParent);
	pcConstruct->miFirstToken = pcType->miFirstToken;
	pcConstruct->mpcType = pcType;
	pcType->mpcParent = pcConstruct;
	pcConstruct->mpcInitializer = ParseInitializer(pcConstruct, &eKind);
	if (!pcConstruct->mpcInitializer)
	{
		return NULL;
	}
	pcConstruct->miLastToken = PreviousToken();
	return pcConstruct;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParsePrimaryExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxLiteralExpression*		pcLiteral;
	CCPPSyntaxThisExpression*			pcThis;
	CCPPSyntaxParenthesisedExpression*	pcParentheses;
	CCPPSyntaxIdExpression*				pcId;
	CCPPSyntaxTypeId*					pcType;
	CCPPSyntaxTypeidExpression*			pcTypeid;
	CCPPSyntaxNamedTypeSpecifier*		pcNamed;
	CCPPSyntaxDecltypeSpecifier*		pcDecltype;
	CCPPSyntaxName*						pcName;
	CCPPToken*							pcToken;
	ECppTokens							eToken;
	bool								bNoGreater;

	//[expr.prim]
	pcToken = Peek(0);
	if (!pcToken)
	{
		Error("Expected an expression.");
		return NULL;
	}

	if (IsStringPart())
	{
		return ParseStringExpression(pcParent);
	}

	if (pcToken->IsNumber() || pcToken->IsChar() || pcToken->IsBool() || pcToken->Is(CT_nullptr) || pcToken->IsUserLiteral())
	{
		pcLiteral = mpcMemory->Create<CCPPSyntaxLiteralExpression>(pcParent);
		pcLiteral->miLiteral = CurrentToken();
		pcLiteral->SetTokens(CurrentToken(), CurrentToken());
		Next();
		return pcLiteral;
	}

	if (pcToken->IsReservedWord())
	{
		eToken = ((CCTReservedWord*)pcToken)->GetToken();
		switch (eToken)
		{
		case CT_this:
			pcThis = mpcMemory->Create<CCPPSyntaxThisExpression>(pcParent);
			pcThis->SetTokens(CurrentToken(), CurrentToken());
			Next();
			return pcThis;

		case CT_OpenRoundBracket:
			pcParentheses = mpcMemory->Create<CCPPSyntaxParenthesisedExpression>(pcParent);
			pcParentheses->miFirstToken = CurrentToken();
			Next();
			bNoGreater = mbNoGreater;
			mbNoGreater = false;
			pcParentheses->mpcExpression = ParseExpression(pcParentheses);
			mbNoGreater = bNoGreater;
			if (!pcParentheses->mpcExpression || !Expect(CT_CloseRoundBracket))
			{
				return NULL;
			}
			pcParentheses->miLastToken = PreviousToken();
			return pcParentheses;

		case CT_OpenSquareBracket:
			return ParseLambdaExpression(pcParent);

		case CT_static_cast:
		case CT_dynamic_cast:
		case CT_reinterpret_cast:
		case CT_const_cast:
			return ParseNamedCastExpression(pcParent);

		case CT_typeid:
			pcTypeid = mpcMemory->Create<CCPPSyntaxTypeidExpression>(pcParent);
			pcTypeid->miFirstToken = CurrentToken();
			Next();
			if (!Expect(CT_OpenRoundBracket))
			{
				return NULL;
			}
			bNoGreater = mbNoGreater;
			mbNoGreater = false;
			if (IsTypeIdStart() && IsTypeIdAhead(CT_CloseRoundBracket))
			{
				pcTypeid->mpcType = ParseTypeId(pcTypeid);
			}
			else
			{
				pcTypeid->mpcOperand = ParseExpression(pcTypeid);
			}
			mbNoGreater = bNoGreater;
			if ((!pcTypeid->mpcType && !pcTypeid->mpcOperand) || !Expect(CT_CloseRoundBracket))
			{
				return NULL;
			}
			pcTypeid->miLastToken = PreviousToken();
			return pcTypeid;

		case CT_typename:
			//typename T::X(a), typename T::X() and typename T::X{a}: the typename-specifier alone is the type, and
			//what follows it is the object's initialiser, never a declarator (typename T::X() is no function type
			//here).  [expr.type.conv] 1
			pcType = mpcMemory->Create<CCPPSyntaxTypeId>(pcParent);
			pcType->miFirstToken = CurrentToken();
			pcType->mpcSpecifiers = mpcMemory->Create<CCPPSyntaxDeclSpecifiers>(pcType);
			pcType->mpcSpecifiers->miFirstToken = CurrentToken();
			pcType->mpcSpecifiers->mpcType = ParseTypenameSpecifier(pcType->mpcSpecifiers);
			if (!pcType->mpcSpecifiers->mpcType)
			{
				return NULL;
			}
			pcType->mpcSpecifiers->macpSpecifiers.Add(pcType->mpcSpecifiers->mpcType);
			pcType->mpcSpecifiers->miLastToken = PreviousToken();
			pcType->miLastToken = PreviousToken();
			if (!Is(CT_OpenRoundBracket) && !Is(CT_OpenCurlyBracket))
			{
				Error("Expected '(' or '{' after the type.");
				return NULL;
			}
			return ParseConstructExpression(pcParent, pcType);

		case CT_decltype:
			if (IsDecltypeQualifier())
			{
				//decltype(e)::name
				break;
			}
			//decltype(e)(x) and decltype(e){x} make an object of the type of e.  [expr.type.conv]
			pcDecltype = ParseDecltypeSpecifier(pcParent, CT_decltype, false);
			if (!pcDecltype)
			{
				return NULL;
			}
			if (!Is(CT_OpenRoundBracket) && !Is(CT_OpenCurlyBracket))
			{
				Error("Expected '(' or '{' after the type.");
				return NULL;
			}
			return ParseConstructExpression(pcParent, WrapTypeSpecifier(pcParent, pcDecltype));

		case CT_ScopeResolution:
		case CT_operator:
		case CT_BitwiseNot:
			break;

		default:
			if (IsSimpleTypeKeyword(eToken))
			{
				pcType = CreateSimpleTypeId(pcParent);
				if (!Is(CT_OpenRoundBracket) && !Is(CT_OpenCurlyBracket))
				{
					Error("Expected '(' or '{' after the type.");
					return NULL;
				}
				return ParseConstructExpression(pcParent, pcType);
			}
			Error("Expected an expression.");
			return NULL;
		}
	}

	if (pcToken->IsIdentifier() && IsTypeTraitName())
	{
		return ParseTypeTraitExpression(pcParent);
	}

	if (IsNameStart())
	{
		pcId = mpcMemory->Create<CCPPSyntaxIdExpression>(pcParent);
		pcId->miFirstToken = CurrentToken();
		pcName = ParseName(pcId, false, NULL);
		if (!pcName)
		{
			return NULL;
		}

		if (pcName->mpcSymbol && pcName->mpcSymbol->IsType() && (Is(CT_OpenRoundBracket) || Is(CT_OpenCurlyBracket)) && !IsUnknownMember(pcName))
		{
			//A type name followed by ( or { makes an object.
			CheckTypename(pcName);
			pcNamed = mpcMemory->Create<CCPPSyntaxNamedTypeSpecifier>(pcParent);
			pcNamed->mpcName = pcName;
			pcName->mpcParent = pcNamed;
			pcNamed->SetTokens(pcId->miFirstToken, PreviousToken());
			return ParseConstructExpression(pcParent, WrapTypeSpecifier(pcParent, pcNamed));
		}

		pcId->mpcName = pcName;
		pcId->miLastToken = PreviousToken();
		return pcId;
	}

	Error("Expected an expression.");
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// [captures] (parameters) mutable noexcept -> type { body }, the parameters
// and what follows them optional.  The captures are read where the lambda
// is (an init-capture's initialiser is the enclosing function's); an
// init-capture's name and the parameters are in scope in the body, which
// is read as a function's.  [expr.prim.lambda]
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseLambdaExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxLambdaExpression*		pcLambda;
	CCPPSyntaxLambdaCapture*		pcCapture;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxFunctionSuffix*		pcSuffix;
	CCPPScope*						pcSaved;
	size							i;
	bool							bDeclaringTemplate;
	bool							bNoGreater;
	bool							bLambdaDeclarator;
	SCPPLabelsStart					sLabels;

	pcLambda = mpcMemory->Create<CCPPSyntaxLambdaExpression>(pcParent);
	pcLambda->miFirstToken = CurrentToken();
	Expect(CT_OpenSquareBracket);
	if (Is(CT_BitwiseAnd) && (IsAhead(1, CT_CloseSquareBracket) || IsAhead(1, CT_Comma)))
	{
		pcLambda->meDefault = CPPLC_Reference;
		Next();
	}
	else if (Is(CT_Assignment))
	{
		pcLambda->meDefault = CPPLC_Copy;
		Next();
	}
	while (!Is(CT_CloseSquareBracket))
	{
		if (((pcLambda->macpCaptures.NumElements() > 0) || (pcLambda->meDefault != CPPLC_None)) && !Expect(CT_Comma))
		{
			return NULL;
		}
		pcCapture = ParseLambdaCapture(pcLambda);
		if (!pcCapture)
		{
			return NULL;
		}
		pcLambda->macpCaptures.Add(pcCapture);
	}
	Next();

	//Its function call operator: auto, with no name, and the parameters (none when there are no parentheses).
	pcDefinition = mpcMemory->Create<CCPPSyntaxFunctionDefinition>(pcLambda);
	pcDefinition->miFirstToken = pcLambda->miFirstToken;
	pcDefinition->mpcSpecifiers = mpcMemory->Create<CCPPSyntaxDeclSpecifiers>(pcDefinition);
	pcDefinition->mpcSpecifiers->muiTypeKeywords = CPPTK_AUTO;
	pcDefinition->mpcSpecifiers->SetTokens(pcLambda->miFirstToken, PreviousToken());
	pcDeclarator = mpcMemory->Create<CCPPSyntaxDeclarator>(pcDefinition);
	pcDeclarator->miFirstToken = CurrentToken();
	pcDefinition->mpcDeclarator = pcDeclarator;
	pcLambda->mpcDefinition = pcDefinition;
	if (Is(CT_OpenRoundBracket))
	{
		bLambdaDeclarator = mbLambdaDeclarator;
		mbLambdaDeclarator = true;
		pcSuffix = ParseFunctionSuffix(pcDeclarator, NULL);
		mbLambdaDeclarator = bLambdaDeclarator;
		if (!pcSuffix)
		{
			return NULL;
		}
	}
	else
	{
		pcSuffix = mpcMemory->Create<CCPPSyntaxFunctionSuffix>(pcDeclarator);
		pcSuffix->SetTokens(CurrentToken(), CurrentToken() - 1);
		pcSuffix->mpcScope = PushScope(CPPSC_Function, NULL);
		PopScope(pcSuffix->mpcScope);
	}
	pcDeclarator->macpSuffixes.Add(pcSuffix);
	pcDeclarator->miLastToken = PreviousToken();
	pcDefinition->mpcScope = pcSuffix->mpcScope;

	//The body, with the parameters and the init-captures' names in scope.
	pcSaved = mpcScope;
	mpcScope = pcSuffix->mpcScope;
	for (i = 0; i < pcLambda->macpCaptures.NumElements(); i++)
	{
		pcCapture = (CCPPSyntaxLambdaCapture*)pcLambda->macpCaptures.GetPtr(i);
		if (pcCapture->mpcInitializer)
		{
			pcCapture->mpcSymbol = Declare(((CCTIdentifier*)mpcTokeniser->Get(pcCapture->miName))->miIdentifier, pcCapture->miName, CPPSK_Variable, pcCapture, mpcScope);
		}
	}
	bDeclaringTemplate = mbDeclaringTemplate;
	mbDeclaringTemplate = false;
	bNoGreater = mbNoGreater;
	mbNoGreater = false;
	BeginLabels(&sLabels);
	pcDefinition->mpcBody = Is(CT_OpenCurlyBracket) ? ParseCompoundStatement(pcDefinition, true) : NULL;
	EndLabels(&sLabels);
	mbNoGreater = bNoGreater;
	mbDeclaringTemplate = bDeclaringTemplate;
	mpcScope = pcSaved;
	if (!pcDefinition->mpcBody)
	{
		Error("Expected the lambda's body.");
		return NULL;
	}
	pcDefinition->meBody = CPPFB_Body;
	pcDefinition->SetTokens(pcLambda->miFirstToken, PreviousToken());
	pcLambda->miLastToken = PreviousToken();
	return pcLambda;
}


//////////////////////////////////////////////////////////////////////////
//
// One capture: this, name or &name (an expression of the variable, read
// here), or name = initialiser and &name = initialiser.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxLambdaCapture* CCPPParser::ParseLambdaCapture(CCPPSyntaxLambdaExpression* pcLambda)
{
	CCPPSyntaxLambdaCapture*	pcCapture;
	CCPPSyntaxExpression*		pcName;

	pcCapture = mpcMemory->Create<CCPPSyntaxLambdaCapture>(pcLambda);
	pcCapture->miFirstToken = CurrentToken();
	if (Accept(CT_this))
	{
		pcCapture->meKind = CPPLC_This;
		pcCapture->miLastToken = PreviousToken();
		return pcCapture;
	}
	pcCapture->meKind = Accept(CT_BitwiseAnd) ? CPPLC_Reference : CPPLC_Copy;
	if (!IsIdentifier())
	{
		Error("Expected a name to capture.");
		return NULL;
	}
	pcCapture->miName = CurrentToken();
	if (IsAhead(1, CT_Assignment))
	{
		Next();
		Next();
		pcCapture->mpcInitializer = ParseInitializerClause(pcCapture);
		if (!pcCapture->mpcInitializer)
		{
			return NULL;
		}
	}
	else
	{
		pcName = ParsePrimaryExpression(pcCapture);
		if (!pcName || (pcName->GetKind() != CPPS_IdExpression))
		{
			Error("Expected a name to capture.");
			return NULL;
		}
		pcCapture->mpcName = (CCPPSyntaxIdExpression*)pcName;
	}
	if (Is(CT_Elipsis))
	{
		//[args...] and [&args...]; an init-capture is no pack.  [expr.prim.lambda] 24
		if (pcCapture->mpcInitializer)
		{
			Error("A capture with an initialiser can't be a pack expansion.");
			return NULL;
		}
		pcCapture->mbPack = true;
		Next();
	}
	if (!pcCapture->mpcInitializer && (pcCapture->meKind == pcLambda->meDefault))
	{
		//[=, a] and [&, &a].  [expr.prim.lambda] 8
		Error("The lambda captures that way already: after = a name is captured as &name, and after & as name.");
		return NULL;
	}
	pcCapture->miLastToken = PreviousToken();
	return pcCapture;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseStringExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxStringExpression*	pcString;
	CCPPToken*					pcToken;
	CCPPToken*					pcLiteral;
	int32						iSuffix;
	ECTEncoding					eEncoding;

	//Adjacent string literals are one.  [lex.string] 13
	pcString = mpcMemory->Create<CCPPSyntaxStringExpression>(pcParent);
	pcString->miFirstToken = CurrentToken();
	if (!IsStringPart())
	{
		Error("Expected a string.");
		return NULL;
	}

	//Those with user-defined suffixes must all have the same one.  [lex.ext] 8  Those with prefixes have the same
	//one: one without a prefix takes the others', and u8 with L is ill-formed, as joining any other two is for g++
	//(conditionally-supported).  [lex.string] 13
	iSuffix = -1;
	eEncoding = CTE_Narrow;
	while (IsStringPart())
	{
		pcToken = Peek(0);
		pcLiteral = pcToken->IsUserString() ? ((CCTUserLiteral*)pcToken)->mpcLiteral : pcToken;
		if (pcLiteral->IsString() && (((CCTString*)pcLiteral)->meEncoding != CTE_Narrow))
		{
			if ((eEncoding != CTE_Narrow) && (eEncoding != ((CCTString*)pcLiteral)->meEncoding))
			{
				Error("Adjacent string literals have different prefixes: only one without a prefix joins one with a prefix.");
			}
			eEncoding = ((CCTString*)pcLiteral)->meEncoding;
		}
		if (pcToken->IsUserString())
		{
			if ((iSuffix != -1) && (iSuffix != ((CCTUserLiteral*)pcToken)->miSuffix))
			{
				Error("Adjacent string literals have different user-defined suffixes.");
			}
			iSuffix = ((CCTUserLiteral*)pcToken)->miSuffix;
		}
		Next();
	}
	pcString->miLastToken = PreviousToken();
	return pcString;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsStringPart(void)
{
	CCPPToken*	pcToken;
	int64		lliName;

	//MSVC's __FUNCTION__, __FUNCSIG__ and __FUNCDNAME__ are string literals, as in __FUNCTION__ ".Java".
	pcToken = Peek(0);
	if (!pcToken)
	{
		return false;
	}
	if (pcToken->IsString() || pcToken->IsUserString())
	{
		return true;
	}
	lliName = GetIdentifier();
	return (lliName != -1) && ((lliName == mlliFunction) || (lliName == mlliFuncsig) || (lliName == mlliFuncdname));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsTypeTraitName(void)
{
	int		iLength;
	char*	szName;

	//Compiler intrinsics that take types, such as __is_trivially_constructible(T) and __builtin_offsetof(T, m).
	if (!IsAhead(1, CT_OpenRoundBracket))
	{
		return false;
	}
	szName = mpcTokeniser->GetIdentifier(GetIdentifier(), &iLength);
	if (!szName || (iLength < 5) || (szName[0] != '_') || (szName[1] != '_'))
	{
		return false;
	}
	if ((strncmp(szName, "__is_", 5) == 0) || (strncmp(szName, "__has_", 6) == 0) || (StringCompare(szName, "__underlying_type") == 0) || (StringCompare(szName, "__builtin_va_arg") == 0) || (StringCompare(szName, "__builtin_offsetof") == 0) || (StringCompare(szName, "__builtin_types_compatible_p") == 0))
	{
		return mpcScope->Find(GetIdentifier()) == NULL;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseTypeTraitExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxTypeTraitExpression*	pcTrait;
	CCPPSyntax*						pcArgument;
	SCPPTentative					sTentative;
	bool							bType;
	CCPPSyntaxTypeId*				pcType;

	pcTrait = mpcMemory->Create<CCPPSyntaxTypeTraitExpression>(pcParent);
	pcTrait->miFirstToken = CurrentToken();
	pcTrait->miName = CurrentToken();
	Next();
	Expect(CT_OpenRoundBracket);
	while (!Is(CT_CloseRoundBracket))
	{
		//Each argument is a type if it can be one.
		bType = false;
		if (IsTypeIdStart())
		{
			BeginTentative(&sTentative);
			pcType = ParseTypeId(pcTrait);
			bType = EndTentative(&sTentative, pcType && (Is(CT_Comma) || Is(CT_CloseRoundBracket) || Is(CT_Elipsis) || (pcType->mpcDeclarator && pcType->mpcDeclarator->mbPack)));
		}
		pcArgument = bType ? (CCPPSyntax*)ParseTypeId(pcTrait) : (CCPPSyntax*)ParseAssignmentExpression(pcTrait);
		if (!pcArgument)
		{
			return NULL;
		}

		//Args... and Args&...: each of a pack's types, as in a template argument list.  [temp.variadic] 5
		if (bType && ((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator && ((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator->mbPack)
		{
			((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator->mbPack = false;
			((CCPPSyntaxTypeId*)pcArgument)->mbPack = true;
		}
		if (bType && Accept(CT_Elipsis))
		{
			((CCPPSyntaxTypeId*)pcArgument)->mbPack = true;
		}
		pcTrait->macpArguments.Add(pcArgument);
		if (!Accept(CT_Comma))
		{
			break;
		}
	}
	if (!Expect(CT_CloseRoundBracket))
	{
		return NULL;
	}
	pcTrait->miLastToken = PreviousToken();
	return pcTrait;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseNamedCastExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxNamedCastExpression*	pcCast;
	bool							bNoGreater;

	//static_cast<T>(e) and the others.  [expr.static.cast]
	pcCast = mpcMemory->Create<CCPPSyntaxNamedCastExpression>(pcParent);
	pcCast->miFirstToken = CurrentToken();
	pcCast->meCast = ((CCTReservedWord*)Peek(0))->GetToken();
	Next();
	if (!Expect(CT_LessThan))
	{
		return NULL;
	}
	bNoGreater = mbNoGreater;
	mbNoGreater = true;
	pcCast->mpcType = ParseTypeId(pcCast);
	mbNoGreater = bNoGreater;
	if (!pcCast->mpcType)
	{
		return NULL;
	}
	if (!AcceptCloseAngle())
	{
		Error("Expected '>'.");
		return NULL;
	}
	pcCast->mpcOperand = ParseBracketedExpression(pcCast);
	if (!pcCast->mpcOperand)
	{
		return NULL;
	}
	pcCast->miLastToken = PreviousToken();
	return pcCast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseSizeofExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxSizeofExpression*	pcSizeof;
	CCPPSymbol*					pcSymbol;
	SCPPParserPosition			sPosition;
	bool						bType;
	bool						bNoGreater;

	//sizeof unary-expression, sizeof ( type-id ), sizeof...( pack ) and alignof ( type-id ).  [expr.sizeof]
	pcSizeof = mpcMemory->Create<CCPPSyntaxSizeofExpression>(pcParent);
	pcSizeof->miFirstToken = CurrentToken();
	pcSizeof->meKeyword = ((CCTReservedWord*)Peek(0))->GetToken();
	Next();

	if (Accept(CT_Elipsis))
	{
		pcSizeof->mbPack = true;
		if (!Expect(CT_OpenRoundBracket) || !IsIdentifier())
		{
			return NULL;
		}
		pcSizeof->miPack = CurrentToken();
		pcSymbol = mpcScope->Find(GetIdentifier());
		pcSizeof->mpcPackSymbol = pcSymbol;
		Resolve(CurrentToken(), pcSymbol, pcSymbol ? CPPTR_Reference : CPPTR_Unresolved);
		Next();
		if (!Expect(CT_CloseRoundBracket))
		{
			return NULL;
		}
		pcSizeof->miLastToken = PreviousToken();
		return pcSizeof;
	}

	bType = false;
	if (Is(CT_OpenRoundBracket))
	{
		sPosition = Mark();
		Next();
		bType = IsTypeIdStart() && IsTypeIdAhead(CT_CloseRoundBracket);
		if (bType)
		{
			bNoGreater = mbNoGreater;
			mbNoGreater = false;
			pcSizeof->mpcType = ParseTypeId(pcSizeof);
			mbNoGreater = bNoGreater;
			if (!pcSizeof->mpcType || !Is(CT_CloseRoundBracket))
			{
				Rewind(sPosition);
				bType = false;
			}
			else if (pcSizeof->mpcType->mpcSpecifiers && pcSizeof->mpcType->mpcSpecifiers->DefinesType())
			{
				//[expr.sizeof] 5, [expr.alignof] 1
				Error("A type can't be defined in sizeof or alignof.");
				return NULL;
			}
			else
			{
				Next();
			}
		}
		else
		{
			Rewind(sPosition);
		}
	}

	if (!bType)
	{
		if (pcSizeof->meKeyword == CT_alignof)
		{
			//alignof ( type-id ) only.  [expr.alignof] 1
			Error("alignof takes a type in brackets.");
			return NULL;
		}
		pcSizeof->mpcType = NULL;
		pcSizeof->mpcOperand = ParseUnaryExpression(pcSizeof);
		if (!pcSizeof->mpcOperand)
		{
			return NULL;
		}
	}
	pcSizeof->miLastToken = PreviousToken();
	return pcSizeof;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseNewExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxNewExpression*		pcNew;
	CCPPSyntaxPointerOperator*		pcPointer;
	CCPPSyntaxExpression*			pcSize;
	CCPPSyntaxDeclarator*			pcDeclarator;
	SCPPParserPosition				sPosition;
	ECPPInitializer					eKind;
	bool							bParenthesisedType;
	bool							bNoGreater;

	//[::] new ( placement ) new-type-id new-initializer or new ( type-id ).  [expr.new]
	pcNew = mpcMemory->Create<CCPPSyntaxNewExpression>(pcParent);
	pcNew->miFirstToken = CurrentToken();
	pcNew->mbGlobal = Accept(CT_ScopeResolution);
	Expect(CT_new);
	bNoGreater = mbNoGreater;
	mbNoGreater = false;

	if (Is(CT_OpenRoundBracket))
	{
		//new (T) is a parenthesised type unless a type follows it, as in new (pvMemory) T.
		sPosition = Mark();
		Next();
		bParenthesisedType = IsTypeIdStart() && IsTypeIdAhead(CT_CloseRoundBracket);
		if (bParenthesisedType)
		{
			ParseTypeId(NULL);
			bParenthesisedType = Is(CT_CloseRoundBracket);
			if (bParenthesisedType)
			{
				Next();
				bParenthesisedType = !IsTypeIdStart();
			}
		}
		Rewind(sPosition);

		if (bParenthesisedType)
		{
			Next();
			pcNew->mbParenthesisedType = true;
			pcNew->mpcType = ParseTypeId(pcNew);
			if (!pcNew->mpcType || !Expect(CT_CloseRoundBracket))
			{
				mbNoGreater = bNoGreater;
				return NULL;
			}
		}
		else
		{
			Next();
			pcNew->mbPlacement = true;
			if (!ParseExpressionList(&pcNew->macpPlacement, pcNew, CT_CloseRoundBracket) || !Expect(CT_CloseRoundBracket))
			{
				mbNoGreater = bNoGreater;
				return NULL;
			}
		}
	}

	if (!pcNew->mpcType)
	{
		if (Accept(CT_OpenRoundBracket))
		{
			pcNew->mbParenthesisedType = true;
			pcNew->mpcType = ParseTypeId(pcNew);
			if (!pcNew->mpcType || !Expect(CT_CloseRoundBracket))
			{
				mbNoGreater = bNoGreater;
				return NULL;
			}
		}
		else
		{
			//A new-type-id: type specifiers and pointer operators.  [ size ] follows.
			pcNew->mpcType = mpcMemory->Create<CCPPSyntaxTypeId>(pcNew);
			pcNew->mpcType->miFirstToken = CurrentToken();
			pcNew->mpcType->mpcSpecifiers = ParseDeclSpecifiers(pcNew->mpcType, CPPDC_TypeId);
			if (!pcNew->mpcType->mpcSpecifiers || (pcNew->mpcType->mpcSpecifiers->macpSpecifiers.NumElements() == 0))
			{
				mbNoGreater = bNoGreater;
				Error("Expected a type after new.");
				return NULL;
			}
			pcDeclarator = mpcMemory->Create<CCPPSyntaxDeclarator>(pcNew->mpcType);
			pcDeclarator->miFirstToken = CurrentToken();
			while (Is(CT_Multiply) || IsMemberPointerAhead())
			{
				pcPointer = ParsePointerOperator(pcDeclarator);
				if (!pcPointer)
				{
					mbNoGreater = bNoGreater;
					return NULL;
				}
				pcDeclarator->macpPrefix.Add(pcPointer);
			}
			pcDeclarator->miLastToken = PreviousToken();
			pcNew->mpcType->mpcDeclarator = pcDeclarator;
			pcNew->mpcType->miLastToken = PreviousToken();

			while (Is(CT_OpenSquareBracket))
			{
				Next();
				pcSize = ParseExpression(pcNew);
				if (!pcSize || !Expect(CT_CloseSquareBracket))
				{
					mbNoGreater = bNoGreater;
					return NULL;
				}
				pcNew->macpArraySizes.Add(pcSize);
			}
		}
	}

	if (Is(CT_OpenRoundBracket) || Is(CT_OpenCurlyBracket))
	{
		pcNew->mpcInitializer = ParseInitializer(pcNew, &eKind);
		if (!pcNew->mpcInitializer)
		{
			mbNoGreater = bNoGreater;
			return NULL;
		}
	}
	mbNoGreater = bNoGreater;
	pcNew->miLastToken = PreviousToken();
	return pcNew;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExpression* CCPPParser::ParseDeleteExpression(CCPPSyntax* pcParent)
{
	CCPPSyntaxDeleteExpression*	pcDelete;

	//[::] delete cast-expression and [::] delete [] cast-expression.  [expr.delete]
	pcDelete = mpcMemory->Create<CCPPSyntaxDeleteExpression>(pcParent);
	pcDelete->miFirstToken = CurrentToken();
	pcDelete->mbGlobal = Accept(CT_ScopeResolution);
	Expect(CT_delete);
	if (Is(CT_OpenSquareBracket) && IsAhead(1, CT_CloseSquareBracket))
	{
		pcDelete->mbArray = true;
		Next();
		Next();
	}
	pcDelete->mpcOperand = ParseCastExpression(pcDelete);
	if (!pcDelete->mpcOperand)
	{
		return NULL;
	}
	pcDelete->miLastToken = PreviousToken();
	return pcDelete;
}


//////////////////////////////////////////////////////////////////////////
//
// pcPattern, or its pack expansion if a ... is next.  [temp.variadic]
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::AcceptPackExpansion(CCPPSyntax* pcParent, CCPPSyntax* pcPattern)
{
	CCPPSyntaxPackExpansionExpression*	pcPack;

	if (!Is(CT_Elipsis))
	{
		return pcPattern;
	}
	pcPack = mpcMemory->Create<CCPPSyntaxPackExpansionExpression>(pcParent);
	pcPack->mpcPattern = pcPattern;
	pcPattern->mpcParent = pcPack;
	pcPack->SetTokens(pcPattern->miFirstToken, CurrentToken());
	Next();
	return pcPack;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxInitializerList* CCPPParser::ParseBracedInitList(CCPPSyntax* pcParent)
{
	CCPPSyntaxInitializerList*			pcList;
	CCPPSyntax*							pcElement;
	bool								bNoGreater;

	//{ initializer-clause , ... }  [dcl.init.list]
	pcList = mpcMemory->Create<CCPPSyntaxInitializerList>(pcParent);
	pcList->miFirstToken = CurrentToken();
	if (!Expect(CT_OpenCurlyBracket))
	{
		return NULL;
	}
	bNoGreater = mbNoGreater;
	mbNoGreater = false;
	while (!Is(CT_CloseCurlyBracket))
	{
		pcElement = ParseInitializerClause(pcList);
		if (!pcElement)
		{
			mbNoGreater = bNoGreater;
			return NULL;
		}
		pcElement = AcceptPackExpansion(pcList, pcElement);
		pcList->macpElements.Add(pcElement);
		if (!Accept(CT_Comma))
		{
			break;
		}
		if (Is(CT_CloseCurlyBracket))
		{
			pcList->mbTrailingComma = true;
		}
	}
	mbNoGreater = bNoGreater;
	if (!Expect(CT_CloseCurlyBracket))
	{
		return NULL;
	}
	pcList->miLastToken = PreviousToken();
	return pcList;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::ParseInitializerClause(CCPPSyntax* pcParent)
{
	//assignment-expression or braced-init-list.  [dcl.init]
	if (Is(CT_OpenCurlyBracket))
	{
		return ParseBracedInitList(pcParent);
	}
	return ParseAssignmentExpression(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ParseExpressionList(CArraySyntax* papcExpressions, CCPPSyntax* pcParent, ECppTokens eClose)
{
	CCPPSyntax*							pcExpression;

	//initializer-clause , ...  The closing token is not consumed.  [expr.post]
	while (!Is(eClose))
	{
		pcExpression = ParseInitializerClause(pcParent);
		if (!pcExpression)
		{
			return false;
		}
		pcExpression = AcceptPackExpansion(pcParent, pcExpression);
		papcExpressions->Add(pcExpression);
		if (!Accept(CT_Comma))
		{
			break;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In a template, t.F<1>() where t's type is a template parameter's (or made
// of one): F is a member template only after the keyword template, so
// without it the < is less than, which the parser doesn't take it as.
// [temp.names] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckDependentMemberTemplate(CCPPSyntaxMemberExpression* pcMember)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntax*					pcObject;
	CCPPSymbol*					pcSymbol;
	CCPPSyntax*					pcDeclaration;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;

	if ((miTemplates == 0) || (miTentative > 0) || (pcMember->mpcName->macpComponents.NumElements() != 1))
	{
		return;
	}
	pcComponent = pcMember->mpcName->GetLast();
	pcObject = pcMember->mpcObject ? pcMember->mpcObject->WithoutParentheses() : NULL;
	if (!pcComponent->mbTemplateArguments || pcComponent->mbTemplateKeyword || pcComponent->mpcSymbol || !pcObject || (pcObject->GetKind() != CPPS_IdExpression))
	{
		return;
	}
	pcSymbol = ((CCPPSyntaxIdExpression*)pcObject)->mpcName->mpcSymbol;
	pcDeclaration = pcSymbol ? pcSymbol->mpcDeclaration : NULL;
	pcSpecifiers = NULL;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Parameter))
	{
		pcSpecifiers = ((CCPPSyntaxParameter*)pcDeclaration)->mpcSpecifiers;
	}
	else if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator) && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_SimpleDeclaration))
	{
		pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcDeclaration->mpcParent)->mpcSpecifiers;
	}
	if (pcSpecifiers && pcSpecifiers->NamesTemplateParameter())
	{
		ErrorAt(pcComponent->miFirstToken, (char*)"A member template of an object whose type depends on a template parameter is named after the keyword template");
	}
}
