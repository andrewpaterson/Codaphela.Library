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
#ifndef __CALCULATOR_H__
#define __CALCULATOR_H__
#include "Number.h"
#include "CalcConstExpression.h"
#include "CalculatorVariables.h"
#include "CalculatorError.h"


class CCalcObject;
class CCalcExpression;
class CCalcObjectArray;
class CCalculatorSymbols;
class CArrayCalculatorOperators;
class CCalculatorOperator;
class CCalcOperator;


//A calculator: builds expression trees, keeps variables and evaluates them.
//Design page: Docs/libraries/baselib/numbers.md
class CCalculator
{
public:
	CCalculatorSymbols*			mpcSymbols;

	CCalculatorVariables		mcVariables;
	CCalculatorError			mcErrors;

	bool						mbSkipWhitespace;

	void						Init(CCalculatorSymbols* pcSymbols);
	void						Init(CCalculatorSymbols* pcSymbols, bool bUseUserError);
	void						Init(CCalculatorSymbols* pcSymbols, bool bSkipWhitespace, bool bUseUserError);
	void						Kill(void);

	CNumber						Eval(CCalcExpression* pcExpression);
	CNumber						Eval(void);

	CCalcExpression*			BuildExpression(CCalcObjectArray* pcArray);
	CCalcExpression*			CleanExpression(CCalcExpression* pcExpression);
	void						RecurseCleanExpression(CCalcExpression* pcExpression);
	void						StripParentheses(CCalcExpression** ppcExpression);
	void						ConvertToUnaryOperators(CCalcObjectArray* papcExpressions);
	void						ConvertToUnaryOperator(CCalcOperator* pcOperator);
	size						GetMinPrecedence(CCalcObjectArray* papcExpressions);
	size						FindLastUnary(CCalcObjectArray* papcExpressions, size iIndex);
	bool						SetError(CChars* pszFirst, CCalcObjectArray* papcExpressions, const char* szLeft, const char* szMiddle, const char* szRight);
	void						SetError(const char* szError);
	void						Print(CChars* psz, CCalcObjectArray* papcExpressions);
	void						Print(CChars* psz, CCalcObject* pcExpression);
	void						Print(CChars* psz);
	bool						HasError(void) const;
	const char*					GetError(void) const;
	void						ClearError(void);

	CArrayCalculatorOperators*	GetOperators(void) const;
	CCalculatorOperator*		GetAssignment(void) const;
	CCalculatorVariables*		GetVariables(void);
	CCalculatorError*			GetErrors(void);
	CCalculatorSymbols*			GetSymbols(void) const;
	bool						IsSkipWhitespace(void) const;

	void						Add(CCalcVariableDefinition* pcVariableDefinition);
	void						Add(CCalcExpression* pcExpression);
	void						Add(CCalcObject* pcObject);

	void						Dump(CCalcObjectArray* papcExpressions);
	void						Dump(CCalcObject* pcExpression);
};


#endif // __CALCULATOR_H__

