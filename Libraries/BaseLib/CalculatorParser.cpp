/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "PointerFunctions.h"
#include "StackMemory.h"
#include "CalculatorParser.h"
#include "CalculatorOperator.h"
#include "CalculatorSymbols.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalculatorParser::Init(CCalculator* pcCalculator)
{
	memset(this, 0, sizeof(CCalculatorParser));
	mpcCalculator = pcCalculator;
	mpcParser = NULL;
	mbSkipWhitespace = pcCalculator->IsSkipWhitespace();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalculatorParser::Kill(void)
{
	mpcParser = NULL;
	mpcCalculator = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcObject* CCalculatorParser::Parse(const char* szText)
{
	CCalcObject*	pcObject;
	CTextParser		cParser;

	cParser.Init(szText);
	pcObject = Parse(&cParser);
	cParser.Kill();
	mpcParser = NULL;

	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcObject* CCalculatorParser::Parse(CTextParser* pcParser, bool bErrorOnBadExpression)
{
	CCalcExpression*			pcExpression;
	CChars						sz;
	CCalcVariable*				pcIdentifier;
	CCalcVariableDefinition*	pcVariableDefinition;

	mpcCalculator->GetSymbols()->ValidateSymbols();

	mpcParser = pcParser;
	muiNumOperators = 0;

	mpcParser->PushPosition();
	pcIdentifier = Identifier();
	if (pcIdentifier)
	{
		if (Assignment())
		{
			mpcParser->PassPosition();
		}
		else
		{
			SafeKill(pcIdentifier);
			mpcParser->PopPosition();
		}
	}
	else
	{
		mpcParser->PopPosition();
	}

	pcExpression = Expression();
	if (!pcExpression)
	{
		if (bErrorOnBadExpression)
		{
			sz.Init("Cannot evaluate expression [");
			sz.Append(mpcParser->Start());
			sz.Append("]\n");
			mpcCalculator->SetError(sz.Text());
			sz.Kill();
		}

		SafeKill(pcIdentifier);
		return NULL;
	}

	pcExpression = mpcCalculator->CleanExpression(pcExpression);

	if (pcIdentifier)
	{
		pcVariableDefinition = NewMalloc<CCalcVariableDefinition>();
		pcVariableDefinition->Init(mpcCalculator->GetErrors());
		pcVariableDefinition->Set(pcIdentifier, pcExpression, mbSkipWhitespace);

		return pcVariableDefinition;
	}
	else
	{
		return pcExpression;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcExpression* CCalculatorParser::Expression(void)
{
	bool				bFirst;
	CCalcOperator*		pcOperator;
	CCalcExpression*	pcOperand;
	CCalcExpression*	pcExpression;
	CCalcObjectArray	apcExpressions;
	bool				bOperandNext;

	apcExpressions.Init();
	bFirst = true;
	bOperandNext = true;
	for (;;)
	{
		for (;;)
		{
			pcOperator = Operator(bOperandNext);
			if (!pcOperator)
			{
				break;
			}
			apcExpressions.Add(pcOperator);
			if ((pcOperator->GetOperator() != CO_Increment) && (pcOperator->GetOperator() != CO_Decrement))
			{
				bOperandNext = true;
			}
			if (!CountOperator())
			{
				apcExpressions.Kill();
				return NULL;
			}
		}

		pcOperand = Operand();
		if (mpcCalculator->HasError())
		{
			SafeKill(pcOperand);
			apcExpressions.Kill();
			return NULL;
		}

		if (!pcOperand && !pcOperator)
		{
			if (bFirst)
			{
				apcExpressions.Kill();
				return NULL;
			}
			else
			{
				pcExpression = mpcCalculator->BuildExpression(&apcExpressions);
				if (pcExpression)
				{
					apcExpressions.RemoveAll();
					apcExpressions.Kill();
					return pcExpression;
				}
				else
				{
					apcExpressions.Kill();
					return NULL;
				}
			}
		}
		apcExpressions.Add(pcOperand);
		bFirst = false;
		bOperandNext = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcExpression* CCalculatorParser::Operand(void)
{
	CCalcParentheses*		pcParentheses;
	CCalcConstExpression*	pcConst;
	CCalcVariable*			pcIdentifier;

	pcParentheses = Parentheses();
	if (pcParentheses)
	{
		return pcParentheses;
	}

	pcConst = Value();
	if (pcConst)
	{
		return pcConst;
	}

	pcIdentifier = Identifier();
	if (pcIdentifier)
	{
		return pcIdentifier;
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcVariable* CCalculatorParser::Identifier(void)
{
	ETristate				tResult;
	size					iLength;
	char*					sz;
	CCalcVariable*			pcIdentifier;
	CStackMemory<256>		cStack;
	CCalculatorVariables*	pcVariables;

	mpcParser->PushPosition();
	tResult = mpcParser->GetIdentifier(NULL, 0, &iLength, mbSkipWhitespace);
	mpcParser->PopPosition();
	if (tResult == TRITRUE)
	{
		pcVariables = mpcCalculator->GetVariables();
		sz = (char*)cStack.Init(iLength + 1);
		mpcParser->GetIdentifier(sz, iLength + 1, NULL, mbSkipWhitespace);
		pcIdentifier = NewMalloc<CCalcVariable>();
		pcIdentifier->Init(mpcCalculator->GetErrors());
		pcIdentifier->Set(sz, pcVariables);
		cStack.Kill();
		return pcIdentifier;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Steps over the assignment's symbol, if it is next.  A longer operator that
// starts with it, as == starts with =, isn't it.
//
//////////////////////////////////////////////////////////////////////////
bool CCalculatorParser::Assignment(void)
{
	CCalculatorOperator*		pcAssignment;
	CCalculatorOperator*		pcDefinition;
	CArrayCalculatorOperators*	pacOperators;
	size						uiLength;
	size						i;

	pcAssignment = mpcCalculator->GetAssignment();
	if (pcAssignment->GetOperator() == CO_Invalid)
	{
		return false;
	}

	uiLength = StrLen(pcAssignment->GetSymbol());
	pacOperators = mpcCalculator->GetOperators();
	mpcParser->PushPosition();
	for (i = CO_Invalid + 1; i <= CO_NumExplicitOperators; i++)
	{
		pcDefinition = pacOperators->Get(i);
		if ((pcDefinition->GetOperator() != CO_Invalid) && (StrLen(pcDefinition->GetSymbol()) > uiLength))
		{
			if (mpcParser->GetExactCharacterSequence(pcDefinition->GetSymbol(), mbSkipWhitespace) == TRITRUE)
			{
				mpcParser->PopPosition();
				return false;
			}
		}
	}
	mpcParser->PopPosition();

	return mpcParser->GetExactCharacterSequence(pcAssignment->GetSymbol(), mbSkipWhitespace) == TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// Counts an operator or a pair of parentheses.  One too many is an error.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: an error message made and set, as the others are; what each tests differs.
bool CCalculatorParser::CountOperator(void)
{
	CChars	sz;

	muiNumOperators++;
	if (muiNumOperators <= CALCULATOR_MAX_OPERATORS)
	{
		return true;
	}

	sz.Init("Expression has more than [");
	sz.Append(CALCULATOR_MAX_OPERATORS);
	sz.Append("] operators and parentheses.");
	mpcCalculator->SetError(sz.Text());
	sz.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a number whose decimal point has no digits after it, which the text
// parser doesn't take: 5.
//
//////////////////////////////////////////////////////////////////////////
ETristate CCalculatorParser::NumberEndingInPoint(CNumber* pcNumber)
{
	const char*		szStart;
	uint16			uiDigit;

	mpcParser->PushPosition();
	if (mbSkipWhitespace)
	{
		mpcParser->SkipWhitespace();
	}

	szStart = mpcParser->Position();
	while (mpcParser->GetDigit(&uiDigit) == TRITRUE)
	{
	}

	if ((mpcParser->Position() == szStart) || (mpcParser->GetExactCharacter('.', false) != TRITRUE))
	{
		mpcParser->PopPosition();
		return TRIFALSE;
	}

	pcNumber->Init(szStart, (size)(mpcParser->Position() - szStart));
	mpcParser->PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether 0x starts a hexadecimal number.  Not if an operator's symbol starts
// with an x: with x as multiply, 0x2 is 0 times 2.
//
//////////////////////////////////////////////////////////////////////////
bool CCalculatorParser::ReadsHexadecimal(void)
{
	CCalculatorOperator*		pcDefinition;
	CArrayCalculatorOperators*	pacOperators;
	size						i;
	char						cFirst;

	pacOperators = mpcCalculator->GetOperators();
	for (i = CO_Invalid + 1; i <= CO_NumExplicitOperators; i++)
	{
		pcDefinition = pacOperators->Get(i);
		if (pcDefinition->GetOperator() != CO_Invalid)
		{
			cFirst = pcDefinition->GetSymbol()[0];
			if ((cFirst == 'x') || (cFirst == 'X'))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcConstExpression* CCalculatorParser::Value(void)
{
	ETristate				tResult;
	CNumber					cNumber;
	uint64					ulli;
	uint16					uiDigit;
	uint16					uiNumDigits;
	CCalcConstExpression*	pcConst;

	if (ReadsHexadecimal() && (mpcParser->GetHexadecimal(&ulli, &uiNumDigits, mbSkipWhitespace) == TRITRUE))
	{
		if ((uiNumDigits == 16) && (mpcParser->GetDigit(&uiDigit, 16) == TRITRUE))
		{
			//The rest are read too: left, they are a second operand and a second error.
			mpcCalculator->SetError("Hexadecimal number has more than [16] digits.");
			while (mpcParser->GetDigit(&uiDigit, 16) == TRITRUE)
			{
			}
		}
		pcConst = NewMalloc<CCalcConstExpression>();
		pcConst->Init(mpcCalculator->GetErrors());
		pcConst->SetValue(cNumber.Init((int64)ulli));
		return pcConst;
	}

	//This should be a part of the STextParserConfig.
	tResult = mpcParser->GetNumber(&cNumber, mbSkipWhitespace);
	if (tResult != TRITRUE)
	{
		tResult = NumberEndingInPoint(&cNumber);
	}
	if (tResult == TRITRUE)
	{
		tResult = mpcParser->GetExactCharacter('L', false);
		if (tResult == false)
		{
			mpcParser->GetExactCharacter('l', false);
		}
		pcConst = NewMalloc<CCalcConstExpression>();
		pcConst->Init(mpcCalculator->GetErrors());
		pcConst->SetValue(&cNumber);
		return pcConst;
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an operand is next, an operator whose symbol starts with a letter is
// a name unless it can go before an operand: with x as multiply, the second
// x of 2 x x1.
//
//////////////////////////////////////////////////////////////////////////
bool CCalculatorParser::IsNameNotOperator(CCalculatorOperator* pcDefinition)
{
	if (!IsAsciiNameStart(pcDefinition->GetSymbol()[0]))
	{
		return false;
	}

	switch (pcDefinition->GetOperator())
	{
	case CO_Increment:
	case CO_Decrement:
	case CO_LogicalNot:
	case CO_BitwiseNot:
	case CO_Add:
	case CO_Subtract:
		return false;
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcOperator* CCalculatorParser::Operator(bool bOperandNext)
{
	ETristate					tResult;
	size						i;
	const char*					szSimpleOp;
	ECalcOperator				eOp;
	CArrayCalculatorOperators*	pacOperators;
	size						uiNumOperators;
	CCalcOperator*				pcOperator;
	CCalculatorOperator*		pcDefinition;

	mpcParser->PushPosition();

	pacOperators = mpcCalculator->GetOperators();
	uiNumOperators = CO_NumExplicitOperators;

	for (i = CO_Invalid + 1; i <= uiNumOperators; i++)
	{
		pcDefinition = pacOperators->Get(i);
		eOp = pcDefinition->GetOperator();
		if ((eOp != CO_Invalid) && !(bOperandNext && IsNameNotOperator(pcDefinition)))
		{
			szSimpleOp = pcDefinition->GetSymbol();
			tResult = mpcParser->GetExactCharacterSequence(szSimpleOp, mbSkipWhitespace);
			if (tResult == TRITRUE)
			{
				mpcParser->PassPosition();
				pcOperator = NewMalloc<CCalcOperator>();
				pcOperator->Init(mpcCalculator->GetErrors());
				pcOperator->Set(eOp, mpcCalculator->GetSymbols());
				return pcOperator;
			}
			else if (tResult == TRIERROR)
			{
				mpcParser->PopPosition();
				return NULL;
			}
		}
	}

	mpcParser->PopPosition();
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCalcParentheses* CCalculatorParser::Parentheses(void)
{
	ETristate			tResult;
	CCalcParentheses*	pcParentheses;
	CCalcExpression*	pcExpression;

	mpcParser->PushPosition();
	tResult = mpcParser->GetExactCharacter('(', mbSkipWhitespace);
	if (tResult == TRITRUE)
	{
		tResult = mpcParser->GetExactCharacter(')', mbSkipWhitespace);
		if (tResult == TRITRUE)
		{
			//Empty parentheses have no value.
			mpcCalculator->SetError("Empty parentheses [()] in expression.");
			mpcParser->PassPosition();
			return NULL;
		}
		else
		{
			pcExpression = CountOperator() ? Expression() : NULL;
			if (pcExpression)
			{
				tResult = mpcParser->GetExactCharacter(')', mbSkipWhitespace);
				if (tResult == TRITRUE)
				{
					mpcParser->PassPosition();
					pcParentheses = NewMalloc<CCalcParentheses>();
					pcParentheses->Init(mpcCalculator->GetErrors());
					pcParentheses->SetExpression(pcExpression);
					return pcParentheses;
				}
			}
			SafeKill(pcExpression);
			mpcParser->PopPosition();
			return NULL;
		}
	}
	else
	{
		mpcParser->PopPosition();
		return NULL;
	}
}

