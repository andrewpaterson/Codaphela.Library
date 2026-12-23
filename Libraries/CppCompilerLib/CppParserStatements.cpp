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
#include "CTIdentifier.h"
#include "CppParser.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxCompoundStatement* CCPPParser::ParseCompoundStatement(CCPPSyntax* pcParent, bool bNewScope)
{
	CCPPSyntaxCompoundStatement*	pcCompound;
	CCPPSyntaxStatement*			pcStatement;
	CCPPScope*						pcScope;

	//{ statements }  [stmt.block]
	pcCompound = mpcMemory->Create<CCPPSyntaxCompoundStatement>(pcParent);
	pcCompound->miFirstToken = CurrentToken();
	if (!Expect(CT_OpenCurlyBracket))
	{
		return NULL;
	}

	pcScope = NULL;
	if (bNewScope)
	{
		pcScope = PushScope(CPPSC_Block, NULL);
		pcCompound->mpcScope = pcScope;
	}

	while (!IsEnd() && !Is(CT_CloseCurlyBracket))
	{
		pcStatement = ParseStatement(pcCompound);
		if (!pcStatement)
		{
			PopScope(pcScope);
			return NULL;
		}
		pcCompound->macpStatements.Add(pcStatement);
	}

	PopScope(pcScope);
	if (!Expect(CT_CloseCurlyBracket))
	{
		return NULL;
	}
	pcCompound->miLastToken = PreviousToken();
	return pcCompound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxStatement*			pcStatement;
	CCPPSyntaxExpressionStatement*	pcExpression;
	CCPPSyntaxLabelStatement*		pcLabel;
	CCPPSyntaxBreakStatement*		pcBreak;
	CCPPSyntaxContinueStatement*	pcContinue;
	CCPPSyntaxGotoStatement*		pcGoto;
	CCPPSyntaxSkippedStatement*		pcSkipped;
	CCPPSyntaxAttributedStatement*	pcAttributed;
	SCPPParserPosition				sStart;
	SCPPParserState					sState;
	int								iErrors;
	int64							lliLabel;
	size							uiLabel;
	CCPPSymbol*						pcLabelSymbol;

	//[stmt.stmt]  A statement that can't be parsed is skipped and kept as its tokens.
	sStart = Mark();
	sState = SaveState();
	iErrors = miErrors;
	mbNoGreater = false;
	pcStatement = NULL;

	if (Is(CT_OpenSquareBracket) && IsAhead(1, CT_OpenSquareBracket) && !IsDeclarationStatement(CPPDC_Block))
	{
		//[[attributes]] statement, as [[fallthrough]];  [stmt.pre]
		pcAttributed = mpcMemory->Create<CCPPSyntaxAttributedStatement>(pcParent);
		pcAttributed->miFirstToken = CurrentToken();
		ParseAttributes(&pcAttributed->macpAttributes, pcAttributed);
		pcAttributed->mpcStatement = ParseStatement(pcAttributed);
		if (pcAttributed->mpcStatement)
		{
			pcAttributed->miLastToken = PreviousToken();
			pcStatement = pcAttributed;
		}
	}
	else
	{
		//The statements a keyword starts, by the keyword; then what is known by more than its first token.
		switch (ReservedWord())
		{
		case CT_OpenCurlyBracket:
			pcStatement = ParseCompoundStatement(pcParent, true);
			break;
		case CT_if:
			pcStatement = ParseIfStatement(pcParent);
			break;
		case CT_switch:
			pcStatement = ParseConditionStatement<CCPPSyntaxSwitchStatement>(pcParent, CT_switch);
			break;
		case CT_while:
			pcStatement = ParseConditionStatement<CCPPSyntaxWhileStatement>(pcParent, CT_while);
			break;
		case CT_do:
			pcStatement = ParseDoStatement(pcParent);
			break;
		case CT_for:
			pcStatement = ParseForStatement(pcParent);
			break;
		case CT_return:
			pcStatement = ParseReturnStatement(pcParent);
			break;
		case CT_case:
		case CT_default:
			pcStatement = ParseCaseStatement(pcParent);
			break;
		case CT_try:
			pcStatement = ParseTryStatement(pcParent);
			break;
		case CT_break:
			pcBreak = mpcMemory->Create<CCPPSyntaxBreakStatement>(pcParent);
			pcBreak->miFirstToken = CurrentToken();
			Next();
			if (Expect(CT_SemiColon))
			{
				pcBreak->miLastToken = PreviousToken();
				pcStatement = pcBreak;
			}
			break;
		case CT_continue:
			pcContinue = mpcMemory->Create<CCPPSyntaxContinueStatement>(pcParent);
			pcContinue->miFirstToken = CurrentToken();
			Next();
			if (Expect(CT_SemiColon))
			{
				pcContinue->miLastToken = PreviousToken();
				pcStatement = pcContinue;
			}
			break;
		case CT_goto:
			pcGoto = mpcMemory->Create<CCPPSyntaxGotoStatement>(pcParent);
			pcGoto->miFirstToken = CurrentToken();
			Next();
			if (IsIdentifier())
			{
				pcGoto->miLabel = CurrentToken();
				if (miTentative == 0)
				{
					//Its label may come after it: it is resolved as the function body ends (EndLabels).
					maiGotos.Add(pcGoto->miLabel);
				}
				Next();
				if (Expect(CT_SemiColon))
				{
					pcGoto->miLastToken = PreviousToken();
					pcStatement = pcGoto;
				}
			}
			else
			{
				Error("Expected a label.");
			}
			break;
		case CT_SemiColon:
			pcExpression = mpcMemory->Create<CCPPSyntaxExpressionStatement>(pcParent);
			pcExpression->SetTokens(CurrentToken(), CurrentToken());
			Next();
			pcStatement = pcExpression;
			break;
		default:
			if (IsIdentifier() && IsAhead(1, CT_Colon))
			{
				//label: statement  [stmt.label]
				pcLabel = mpcMemory->Create<CCPPSyntaxLabelStatement>(pcParent);
				pcLabel->miFirstToken = CurrentToken();
				pcLabel->miName = CurrentToken();
				if (miTentative == 0)
				{
					//A label's scope is its function: it is declared once there.  [stmt.label] 1
					lliLabel = GetIdentifier();
					for (uiLabel = muiLabelsStart; uiLabel < malliLabels.NumElements(); uiLabel++)
					{
						if (malliLabels.GetValue(uiLabel) == lliLabel)
						{
							ErrorAt(pcLabel->miName, "The label is declared twice in the function");
							break;
						}
					}
					//Its symbol is the function's, found by the gotos alone: in no scope.  [stmt.label] 1
					malliLabels.Add(lliLabel);
					pcLabelSymbol = mpcSymbols->CreateSymbol(lliLabel, CPPSK_Label, pcLabel, mpcScope);
					mapcLabels.Add(&pcLabelSymbol);
					Resolve(pcLabel->miName, pcLabelSymbol, CPPTR_Declaration);
				}
				Next();
				Next();
				if (Is(CT_CloseCurlyBracket))
				{
					//(C++23 allows it; C++14 doesn't.)  [stmt.label] 1
					if ((miTentative == 0) && !IsSkimming(pcLabel->miFirstToken))
					{
						ErrorAt(pcLabel->miName, "A label is followed by a statement");
					}
					pcLabel->miLastToken = PreviousToken();
					pcStatement = pcLabel;
				}
				else
				{
					pcLabel->mpcStatement = ParseStatement(pcLabel);
					if (pcLabel->mpcStatement)
					{
						pcLabel->miLastToken = PreviousToken();
						pcStatement = pcLabel;
					}
				}
			}
			else if ((Is(CT_asm) || Is(CT___asm__)) && (IsAhead(1, CT_OpenRoundBracket) || IsAhead(1, CT_volatile) || IsAhead(1, CT___volatile__)))
			{
				//asm statements are kept as their tokens.
				Next();
				while (Is(CT_volatile) || Is(CT___volatile__) || Is(CT_goto) || Is(CT_inline))
				{
					Next();
				}
				if (Is(CT_OpenRoundBracket) && SkipBalanced() && Expect(CT_SemiColon))
				{
					pcSkipped = mpcMemory->Create<CCPPSyntaxSkippedStatement>(pcParent);
					pcSkipped->SetTokens(sStart.iToken, PreviousToken());
					pcStatement = pcSkipped;
				}
			}
			else if (IsDeclarationStatement(CPPDC_Block))
			{
				pcStatement = ParseDeclarationStatement(pcParent, CPPDC_Block);
			}
			else
			{
				//expression ;  [stmt.expr]
				pcExpression = mpcMemory->Create<CCPPSyntaxExpressionStatement>(pcParent);
				pcExpression->miFirstToken = CurrentToken();
				pcExpression->mpcExpression = ParseExpression(pcExpression);
				if (pcExpression->mpcExpression && Expect(CT_SemiColon))
				{
					pcExpression->miLastToken = PreviousToken();
					pcStatement = pcExpression;
				}
			}

			mbNoGreater = sState.bNoGreater;
			break;
		}
	}
	if (pcStatement)
	{
		return pcStatement;
	}

	if (miTentative > 0)
	{
		return NULL;
	}

	//Recover: skip the statement and keep its tokens.
	RecoverAt(sStart, &sState, true);
	if (miErrors == iErrors)
	{
		ErrorAt(sStart.iToken, "Could not parse the statement.");
	}
	pcSkipped = mpcMemory->Create<CCPPSyntaxSkippedStatement>(pcParent);
	pcSkipped->SetTokens(sStart.iToken, PreviousToken());
	return pcSkipped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsDeclarationStatement(ECPPDeclarationContext eContext)
{
	CCPPToken*					pcToken;
	ECppTokens					eToken;
	SCPPTentative				sTentative;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxDeclarator*		pcDeclarator;
	bool						bFollows;

	//A statement that could be a declaration is a declaration.  [stmt.ambig]
	pcToken = Peek(0);
	if (!pcToken)
	{
		return false;
	}

	if (Is(CT_OpenSquareBracket) && IsAhead(1, CT_OpenSquareBracket))
	{
		//[[ starts attributes, never a lambda.  It is a declaration if one follows them.  [dcl.attr.grammar] 7
		BeginTentative(&sTentative);
		while (Is(CT_OpenSquareBracket) && IsAhead(1, CT_OpenSquareBracket))
		{
			if (!SkipBalanced())
			{
				return EndTentative(&sTentative, false);
			}
		}
		bFollows = IsDeclarationStatement(eContext);
		return EndTentative(&sTentative, bFollows);
	}

	if (pcToken->IsReservedWord())
	{
		eToken = ((CCTReservedWord*)pcToken)->GetToken();
		if (IsDeclSpecifierKeyword(eToken))
		{
			return true;
		}
		switch (eToken)
		{
		case CT_class:
		case CT_struct:
		case CT_union:
		case CT_enum:
		case CT_using:
		case CT_static_assert:
		case CT_template:
		case CT_namespace:
		case CT___declspec:
		case CT___attribute__:
		case CT___extension__:
		case CT_alignas:
			return true;
		default:
			break;
		}
		if (!IsTypeStartKeyword(eToken) && (eToken != CT_ScopeResolution))
		{
			return false;
		}
	}
	else if (pcToken->IsIdentifier())
	{
		if (!IsTypeNameAhead() && !IsIdentifierAhead(1))
		{
			return false;
		}
	}
	else
	{
		return false;
	}

	if (Is(CT_ScopeResolution) && !IsTypeNameAhead())
	{
		return false;
	}

	BeginTentative(&sTentative);
	pcSpecifiers = ParseDeclSpecifiers(NULL, eContext);
	pcDeclarator = NULL;
	if (pcSpecifiers && (pcSpecifiers->macpSpecifiers.NumElements() > 0))
	{
		pcDeclarator = ParseDeclarator(NULL, CPPDK_Named, eContext);
	}
	bFollows = Is(CT_SemiColon) || Is(CT_Comma) || Is(CT_Assignment) || Is(CT_OpenCurlyBracket) || Is(CT_OpenRoundBracket) || Is(CT_OpenSquareBracket) || ((eContext == CPPDC_ForInit) && Is(CT_Colon));
	if ((eContext == CPPDC_Condition) && !(Is(CT_Assignment) || Is(CT_OpenCurlyBracket)))
	{
		bFollows = false;
	}
	return EndTentative(&sTentative, pcDeclarator && pcDeclarator->GetName() && bFollows);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseDeclarationStatement(CCPPSyntax* pcParent, ECPPDeclarationContext eContext)
{
	CCPPSyntaxDeclarationStatement*	pcStatement;

	//[stmt.dcl]
	if (Is(CT_template))
	{
		//[temp] 2
		Error((char*)"A template is declared only at namespace or class scope, not in a block");
		return NULL;
	}
	pcStatement = mpcMemory->Create<CCPPSyntaxDeclarationStatement>(pcParent);
	pcStatement->miFirstToken = CurrentToken();
	pcStatement->mpcDeclaration = ParseDeclaration(pcStatement, eContext);
	if (!pcStatement->mpcDeclaration)
	{
		return NULL;
	}
	pcStatement->miLastToken = PreviousToken();
	return pcStatement;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::ParseCondition(CCPPSyntax* pcParent)
{
	//An expression, or a declaration with an initialiser, as in if (CFoo* p = Get()).  [stmt.select]
	if (IsDeclarationStatement(CPPDC_Condition))
	{
		return ParseSimpleDeclaration(pcParent, CPPDC_Condition);
	}
	return ParseExpression(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseIfStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxIfStatement*	pcIf;

	//if ( condition ) statement else statement  [stmt.if]
	pcIf = mpcMemory->Create<CCPPSyntaxIfStatement>(pcParent);
	pcIf->miFirstToken = CurrentToken();
	Expect(CT_if);
	if (!Expect(CT_OpenRoundBracket))
	{
		return NULL;
	}
	pcIf->mpcScope = PushScope(CPPSC_Block, NULL);
	pcIf->mpcScope->mbControl = true;
	pcIf->mpcCondition = ParseCondition(pcIf);
	if (!pcIf->mpcCondition || !Expect(CT_CloseRoundBracket))
	{
		PopScope(pcIf->mpcScope);
		return NULL;
	}
	pcIf->mpcThen = ParseStatement(pcIf);
	if (pcIf->mpcThen && Accept(CT_else))
	{
		pcIf->mpcElse = ParseStatement(pcIf);
		if (!pcIf->mpcElse)
		{
			PopScope(pcIf->mpcScope);
			return NULL;
		}
	}
	PopScope(pcIf->mpcScope);
	if (!pcIf->mpcThen)
	{
		return NULL;
	}
	pcIf->miLastToken = PreviousToken();
	return pcIf;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseDoStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxDoStatement*	pcDo;

	//do statement while ( expression ) ;  [stmt.do]
	pcDo = mpcMemory->Create<CCPPSyntaxDoStatement>(pcParent);
	pcDo->miFirstToken = CurrentToken();
	Expect(CT_do);
	pcDo->mpcBody = ParseStatement(pcDo);
	if (!pcDo->mpcBody || !Expect(CT_while) || !Expect(CT_OpenRoundBracket))
	{
		return NULL;
	}
	pcDo->mpcCondition = ParseExpression(pcDo);
	if (!pcDo->mpcCondition || !Expect(CT_CloseRoundBracket) || !Expect(CT_SemiColon))
	{
		return NULL;
	}
	pcDo->miLastToken = PreviousToken();
	return pcDo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseForStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxForStatement*			pcFor;
	CCPPSyntaxRangeForStatement*	pcRange;
	CCPPSyntaxExpressionStatement*	pcInit;
	CCPPSyntaxDeclarationStatement*	pcDeclaration;
	CCPPScope*						pcScope;
	SCPPTentative					sTentative;
	int								iFirstToken;
	bool							bRange;

	//for ( init condition ; increment ) statement  [stmt.for]  for ( declaration : range ) statement  [stmt.ranged]
	iFirstToken = CurrentToken();
	Expect(CT_for);
	if (!Expect(CT_OpenRoundBracket))
	{
		return NULL;
	}
	pcScope = PushScope(CPPSC_Block, NULL);
	pcScope->mbControl = true;

	if (IsDeclarationStatement(CPPDC_ForInit))
	{
		BeginTentative(&sTentative);
		ParseDeclSpecifiers(NULL, CPPDC_ForInit);
		ParseDeclarator(NULL, CPPDK_Named, CPPDC_ForInit);
		bRange = EndTentative(&sTentative, Is(CT_Colon));

		if (bRange)
		{
			pcRange = mpcMemory->Create<CCPPSyntaxRangeForStatement>(pcParent);
			pcRange->miFirstToken = iFirstToken;
			pcRange->mpcScope = pcScope;
			pcRange->mpcSpecifiers = ParseDeclSpecifiers(pcRange, CPPDC_ForInit);
			if (!pcRange->mpcSpecifiers)
			{
				PopScope(pcScope);
				return NULL;
			}
			pcRange->mpcDeclarator = ParseDeclarator(pcRange, CPPDK_Named, CPPDC_ForInit);
			if (!pcRange->mpcDeclarator || !Expect(CT_Colon))
			{
				PopScope(pcScope);
				return NULL;
			}
			DeclareDeclarator(pcRange->mpcSpecifiers, pcRange->mpcDeclarator, pcRange, CPPDC_ForInit);
			pcRange->mpcRange = ParseInitializerClause(pcRange);
			if (!pcRange->mpcRange || !Expect(CT_CloseRoundBracket))
			{
				PopScope(pcScope);
				return NULL;
			}
			pcRange->mpcBody = ParseStatement(pcRange);
			PopScope(pcScope);
			if (!pcRange->mpcBody)
			{
				return NULL;
			}
			pcRange->miLastToken = PreviousToken();
			return pcRange;
		}
	}

	pcFor = mpcMemory->Create<CCPPSyntaxForStatement>(pcParent);
	pcFor->miFirstToken = iFirstToken;
	pcFor->mpcScope = pcScope;

	if (Is(CT_SemiColon))
	{
		Next();
	}
	else if (IsDeclarationStatement(CPPDC_ForInit))
	{
		pcDeclaration = mpcMemory->Create<CCPPSyntaxDeclarationStatement>(pcFor);
		pcDeclaration->miFirstToken = CurrentToken();
		pcDeclaration->mpcDeclaration = ParseSimpleDeclaration(pcDeclaration, CPPDC_ForInit);
		if (!pcDeclaration->mpcDeclaration)
		{
			PopScope(pcScope);
			return NULL;
		}
		pcDeclaration->miLastToken = PreviousToken();
		pcFor->mpcInitialiser = pcDeclaration;
	}
	else
	{
		pcInit = mpcMemory->Create<CCPPSyntaxExpressionStatement>(pcFor);
		pcInit->miFirstToken = CurrentToken();
		pcInit->mpcExpression = ParseExpression(pcInit);
		if (!pcInit->mpcExpression || !Expect(CT_SemiColon))
		{
			PopScope(pcScope);
			return NULL;
		}
		pcInit->miLastToken = PreviousToken();
		pcFor->mpcInitialiser = pcInit;
	}

	if (!Is(CT_SemiColon))
	{
		pcFor->mpcCondition = ParseCondition(pcFor);
		if (!pcFor->mpcCondition)
		{
			PopScope(pcScope);
			return NULL;
		}
	}
	if (!Expect(CT_SemiColon))
	{
		PopScope(pcScope);
		return NULL;
	}

	if (!Is(CT_CloseRoundBracket))
	{
		pcFor->mpcIncrement = ParseExpression(pcFor);
		if (!pcFor->mpcIncrement)
		{
			PopScope(pcScope);
			return NULL;
		}
	}
	if (!Expect(CT_CloseRoundBracket))
	{
		PopScope(pcScope);
		return NULL;
	}

	pcFor->mpcBody = ParseStatement(pcFor);
	PopScope(pcScope);
	if (!pcFor->mpcBody)
	{
		return NULL;
	}
	pcFor->miLastToken = PreviousToken();
	return pcFor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseReturnStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxReturnStatement*	pcReturn;

	//return expression ; or return braced-init-list ;  [stmt.return]
	pcReturn = mpcMemory->Create<CCPPSyntaxReturnStatement>(pcParent);
	pcReturn->miFirstToken = CurrentToken();
	Expect(CT_return);
	if (!Is(CT_SemiColon))
	{
		if (Is(CT_OpenCurlyBracket))
		{
			pcReturn->mpcValue = ParseBracedInitList(pcReturn);
		}
		else
		{
			pcReturn->mpcValue = ParseExpression(pcReturn);
		}
		if (!pcReturn->mpcValue)
		{
			return NULL;
		}
	}
	if (!Expect(CT_SemiColon))
	{
		return NULL;
	}
	pcReturn->miLastToken = PreviousToken();
	return pcReturn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseCaseStatement(CCPPSyntax* pcParent)
{
	CCPPSyntaxCaseStatement*	pcCase;

	//case constant-expression : statement and default : statement  [stmt.label]
	pcCase = mpcMemory->Create<CCPPSyntaxCaseStatement>(pcParent);
	pcCase->miFirstToken = CurrentToken();
	if (Accept(CT_case))
	{
		pcCase->mpcValue = ParseConstantExpression(pcCase);
		if (!pcCase->mpcValue)
		{
			return NULL;
		}
	}
	else
	{
		Expect(CT_default);
	}
	if (!Expect(CT_Colon))
	{
		return NULL;
	}

	//A label at the end of a block labels nothing; compilers allow it.
	if (!Is(CT_CloseCurlyBracket))
	{
		pcCase->mpcStatement = ParseStatement(pcCase);
		if (!pcCase->mpcStatement)
		{
			return NULL;
		}
	}
	pcCase->miLastToken = PreviousToken();
	return pcCase;
}


//////////////////////////////////////////////////////////////////////////
//
// A try block, or with pcFunction a function-try-block, which is that
// function's body (CCPPSyntaxTryStatement::IsFunctionBody): its member
// initializers come between try and the block, and are the function's as
// they are without a try.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxStatement* CCPPParser::ParseTryStatement(CCPPSyntax* pcParent, CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxTryStatement*		pcTry;
	CCPPSyntaxCatchHandler*		pcHandler;

	//try [ctor-initializer] compound-statement handlers  [except]
	pcTry = mpcMemory->Create<CCPPSyntaxTryStatement>(pcParent);
	pcTry->miFirstToken = CurrentToken();
	Expect(CT_try);
	if (pcFunction && Is(CT_Colon) && !ParseMemberInitializers(pcFunction))
	{
		return NULL;
	}
	pcTry->mpcBlock = ParseCompoundStatement(pcTry, true);
	if (!pcTry->mpcBlock)
	{
		return NULL;
	}

	while (Is(CT_catch))
	{
		pcHandler = mpcMemory->Create<CCPPSyntaxCatchHandler>(pcTry);
		pcHandler->miFirstToken = CurrentToken();
		Next();
		if (!Expect(CT_OpenRoundBracket))
		{
			return NULL;
		}
		pcHandler->mpcScope = PushScope(CPPSC_Block, NULL);
		if (!Accept(CT_Elipsis))
		{
			pcHandler->mpcParameter = ParseParameter(pcHandler);
			if (!pcHandler->mpcParameter)
			{
				PopScope(pcHandler->mpcScope);
				return NULL;
			}
		}
		if (!Expect(CT_CloseRoundBracket))
		{
			PopScope(pcHandler->mpcScope);
			return NULL;
		}
		pcHandler->mpcBlock = ParseCompoundStatement(pcHandler, false);
		PopScope(pcHandler->mpcScope);
		if (!pcHandler->mpcBlock)
		{
			return NULL;
		}
		pcHandler->miLastToken = PreviousToken();
		pcTry->macpHandlers.Add(pcHandler);
	}

	if (pcTry->macpHandlers.NumElements() == 0)
	{
		Error("Expected a catch handler.");
		return NULL;
	}
	pcTry->miLastToken = PreviousToken();
	return pcTry;
}


//////////////////////////////////////////////////////////////////////////
//
// A function body's labels and gotos start (a lambda's are its own):
// *psStart keeps the enclosing body's, which EndLabels puts back.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::BeginLabels(SCPPLabelsStart* psStart)
{
	psStart->uiLabels = muiLabelsStart;
	psStart->uiGotos = muiGotosStart;
	muiLabelsStart = malliLabels.NumElements();
	muiGotosStart = maiGotos.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The function body has ended: each of its gotos is a reference to the
// label of its name, the first if it is declared twice, and an error if it
// is declared nowhere.  [stmt.goto] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::EndLabels(SCPPLabelsStart* psStart)
{
	size	i;
	size	j;
	int		iToken;
	int64	lliName;

	for (i = muiGotosStart; i < maiGotos.NumElements(); i++)
	{
		iToken = maiGotos.GetValue(i);
		lliName = ((CCTIdentifier*)mpcTokeniser->Get(iToken))->miIdentifier;
		for (j = muiLabelsStart; j < malliLabels.NumElements(); j++)
		{
			if (malliLabels.GetValue(j) == lliName)
			{
				Resolve(iToken, *mapcLabels.Get(j), CPPTR_Reference);
				break;
			}
		}
		if ((j == malliLabels.NumElements()) && !IsSkimming(iToken))
		{
			ErrorAt(iToken, (char*)"The goto names a label the function hasn't");
		}
	}
	maiGotos.SetUsedElements(muiGotosStart);
	malliLabels.SetUsedElements(muiLabelsStart);
	mapcLabels.SetUsedElements(muiLabelsStart);
	muiLabelsStart = psStart->uiLabels;
	muiGotosStart = psStart->uiGotos;
}

