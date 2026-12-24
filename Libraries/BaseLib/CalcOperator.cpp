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
#include "CalculatorError.h"
#include "CalculatorSymbols.h"
#include "CalcOperator.h"
#include "ErrorHandler.h"
#include "Number.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Init(CCalculatorError* pcError)
{
	mpcError = pcError;
	meOp = CO_Invalid;
	mpcSymbols = NULL;;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Kill(void)
{
	meOp = CO_Invalid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Set(ECalcOperator eOp, CCalculatorSymbols* pcSymbols)
{
	meOp = eOp;
	mpcSymbols = pcSymbols;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Evaluate(CNumber* pcAnswer, CNumber* pcNumberLeft, CNumber* pcNumberRight)
{
	int64	iLeft;
	int64	iRight;

	switch (meOp)
	{
	case CO_EqualTo:
		if (pcNumberLeft->Equals(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_NotEqualTo:
		if (!pcNumberLeft->Equals(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_GreaterThanEqualTo:
		if (pcNumberLeft->GreaterThanOrEquals(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_LessThanEqualTo:
		if (pcNumberLeft->LessThanOrEquals(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_LogicalOr:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->LogicalOr(pcNumberRight);
		break;
	case CO_LogicalAnd:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->LogicalAnd(pcNumberRight);
		break;
	case CO_Add:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->Add(pcNumberRight);
		break;
	case CO_Subtract:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->Subtract(pcNumberRight);
		break;
	case CO_Multiply:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->Multiply(pcNumberRight);
		break;
	case CO_Divide:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->Divide(pcNumberRight);
		break;
	case CO_Modulus:
		pcAnswer->Init(pcNumberLeft);
		pcAnswer->Modulus(pcNumberRight);
		break;
	case CO_LessThan:
		if (pcNumberLeft->LessThan(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_GreaterThan:
		if (pcNumberLeft->GreaterThan(pcNumberRight))
			pcAnswer->One();
		else
			pcAnswer->Zero();
		break;
	case CO_LeftShift:
		pcAnswer->Init(ShiftLeft(pcNumberLeft->LongValue(), pcNumberRight->IntValue()));
		break;
	case CO_RightShift:
		pcAnswer->Init(ShiftLeft(pcNumberLeft->LongValue(), -(int64)pcNumberRight->IntValue()));
		break;
	case CO_BitwiseAnd:
		iLeft = pcNumberLeft->LongValue();
		iRight = pcNumberRight->LongValue();
		pcAnswer->Init(iLeft & iRight);
		break;
	case CO_BitwiseOr:
		iLeft = pcNumberLeft->LongValue();
		iRight = pcNumberRight->LongValue();
		pcAnswer->Init(iLeft | iRight);
		break;
	case CO_BitwiseXor:
		iLeft = pcNumberLeft->LongValue();
		iRight = pcNumberRight->LongValue();
		pcAnswer->Init(iLeft ^ iRight);
		break;
	default:
		gcUserError.Set("Unknown binary operator in CCalcOperator::Evaluate");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Evaluate(CNumber* pcAnswer, CNumber* pcNumber)
{
	pcAnswer->Init(pcNumber);
	switch (meOp)
	{
	case CO_Increment:
		pcAnswer->Increment();
		break;
	case CO_Decrement:
		pcAnswer->Decrement();
		break;
	case CO_LogicalNot:
		pcAnswer->LogicalNot();
		break;
	case CO_BitwiseNot:
		pcAnswer->Init(~pcNumber->LongValue());
		break;
	case CO_UnaryAdd:
		break;
	case CO_UnarySubtract:
		pcAnswer->Negate();
		break;
	default:
		gcUserError.Set("Unknown unary operator in CCalcOperator::Evaluate");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shift of 64 bits or more moves every bit out, which C++ leaves to the
// processor.  One of less than 0 goes the other way.
//
//////////////////////////////////////////////////////////////////////////
int64 CCalcOperator::ShiftLeft(int64 iNumber, int64 iBits)
{
	if (iBits >= 64)
	{
		return 0;
	}
	if (iBits <= -64)
	{
		return (iNumber < 0) ? -1 : 0;
	}
	if (iBits < 0)
	{
		return iNumber >> (int)-iBits;
	}
	return (int64)((uint64)iNumber << (int)iBits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCalcOperator::IsExpression(void) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCalcOperator::IsOperator(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCalcOperator::IsVariableDefinition(void) const
{
	return false;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCalcOperator::IsBinary(void) const
{
	switch (meOp)
	{
	case CO_EqualTo:
	case CO_NotEqualTo:
	case CO_GreaterThanEqualTo:
	case CO_LessThanEqualTo:
	case CO_LogicalOr:
	case CO_LogicalAnd:
	case CO_Add:
	case CO_Subtract:
	case CO_Multiply:
	case CO_Divide:
	case CO_Modulus:
	case CO_LessThan:
	case CO_GreaterThan:
	case CO_LeftShift:
	case CO_RightShift:
	case CO_BitwiseAnd:
	case CO_BitwiseOr:
	case CO_BitwiseXor:
		return true;
	default:
		break;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCalcOperator::IsUnary(void) const
{
	switch (meOp)
	{
	case CO_Increment:
	case CO_Decrement:
	case CO_LogicalNot:
	case CO_BitwiseNot:
	case CO_UnaryAdd:
	case CO_UnarySubtract:
		return true;
	default:
		break;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECalcOperator CCalcOperator::GetOperator(void) const
{
	return meOp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::SetOperator(ECalcOperator eOp)
{
	meOp = eOp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCalcOperator::Print(CChars* psz)
{
	CCalculatorOperator* pcOperator;

	pcOperator = mpcSymbols->GetOperator(meOp);
	if (meOp != CO_Invalid)
	{
		psz->Append(pcOperator->GetSymbol());
	}
	else
	{
		psz->Append("INVALID_OPERATOR");
	}
}

