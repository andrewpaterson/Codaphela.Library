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
#ifndef __CALC_OBJECT_H__
#define __CALC_OBJECT_H__


class CChars;
class CCalculatorError;
//What a calculator's parser makes: an expression, an operator or a definition.
class CCalcObject
{
protected:
	CCalculatorError* mpcError;

public:
	virtual void	Init(CCalculatorError* pcError) =0;
	virtual void	Kill(void) =0;
	virtual bool	IsExpression(void) const =0;
	virtual bool	IsOperator(void) const =0;
	virtual bool	IsVariableDefinition(void) const =0;
	virtual void	Print(CChars* psz) =0;
			void	Dump(void);
};


#endif // __CALC_OBJECT_H__

