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
#ifndef __CALC_BINARY_EXPRESSION_H__
#define __CALC_BINARY_EXPRESSION_H__
#include "CalcOperator.h"
#include "CalcExpression.h"
#include "CalculatorError.h"


//An expression of an operator between two operands, as a + b.
class CCalcBinaryExpression : public CCalcExpression
{
public:
	CCalcExpression*	mpcLeft;
	CCalcOperator*		mpcOp;
	CCalcExpression*	mpcRight;
	bool				mbPrintSpace;

	void		Init(CCalculatorError* pcError) override;
	void		Kill(void) override;
	CNumber		Evaluate(void) override;
	void		Set(CCalcExpression* pcLeft, CCalcOperator* pcOp, CCalcExpression* pcRight, bool bPrintSpace);
	bool		IsBinaryExpression(void) const override;
	void		Print(CChars* psz) override;
};


#endif // __CALC_BINARY_EXPRESSION_H__

