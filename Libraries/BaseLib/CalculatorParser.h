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
#ifndef __CALCULATOR_PARSER_H__
#define __CALCULATOR_PARSER_H__
#include "CalcParentheses.h"
#include "Calculator.h"
#include "TextParser.h"
#include "CalcOperator.h"


//How many operators and pairs of parentheses one expression may have.  Each can be a call deeper to evaluate.
#ifdef __W65C816__
#define CALCULATOR_MAX_OPERATORS	64
#else
#define CALCULATOR_MAX_OPERATORS	1024
#endif // __W65C816__


//Parses text into a calculator's expressions and variable definitions.
//Design page: Docs/libraries/baselib/numbers.md
class CCalculatorParser
{
public:
	CCalculator*	mpcCalculator;
	CTextParser*	mpcParser;
	bool			mbSkipWhitespace;
	size			muiNumOperators;

public:
	void					Init(CCalculator* pcCalculator);
	void					Kill(void);

	CCalcObject*			Parse(const char* szText);
	CCalcObject*			Parse(CTextParser* pcParser, bool bErrorOnBadExpression = true);

	CCalcExpression*		Expression(void);
	CCalcExpression*		Operand(void);
	CCalcOperator*			Operator(bool bOperandNext);
	bool					IsNameNotOperator(CCalculatorOperator* pcDefinition);
	CCalcParentheses*		Parentheses(void);
	CCalcConstExpression*	Value(void);
	CCalcVariable*			Identifier(void);

protected:
	bool					Assignment(void);
	ETristate				NumberEndingInPoint(CNumber* pcNumber);
	bool					CountOperator(void);
	bool					ReadsHexadecimal(void);
};


#endif // __CALCULATOR_PARSER_H__

