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
#ifndef __CALC_VARIABLE_DEFINITION_H__
#define __CALC_VARIABLE_DEFINITION_H__
#include "CalcVariable.h"

//A variable's name and the expression it stands for, as x = 3 * 2.
class CCalcVariableDefinition : public CCalcObject
{
protected:
	CCalcVariable*		mpcVariable;
	CCalcExpression*	mpcExpression;
	bool				mbPrintSpace;
	bool				mbEvaluating;	//So a definition that uses its own variable is found.

public:
	void				Init(CCalculatorError* pcError) override;
	void				Kill(void) override;
	void				Set(CCalcVariable* pcVariable, CCalcExpression* pcExpression, bool bPrintSpace);
	bool				Evaluate(CNumber* pcAnswer);
	void				Print(CChars* psz) override;
	char*				GetName(void) const;
	CCalcExpression*	GetExpression(void) const;

	bool				IsExpression(void) const override;
	bool				IsOperator(void) const override;
	bool				IsVariableDefinition(void) const override;
};


#endif // __CALC_VARIABLE_DEFINITION_H__

