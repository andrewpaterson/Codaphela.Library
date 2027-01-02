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
#include <string.h>
#include <math.h>
#include "CTInt.h"
#include "CTShort.h"
#include "CTLongLong.h"
#include "CTChar.h"
#include "CTBoolean.h"
#include "CTString.h"
#include "CTIdentifier.h"
#include "CTUserLiteral.h"
#include "CppTokeniser.h"
#include "CPP65IRFrontEnd.h"
#include "CPPSyntaxTree.h"
#include "CPPConstants.h"
#include "CPPSemanticPass.h"
#include "CPPTypeWriter.h"
#include "LiteralHelper.h"
#include "CTFloat.h"
#include "CTDouble.h"
#include "CTLongDouble.h"
#include "CPPUnit.h"
#include "CPPConstantFolder.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPConstantFolder::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcContext = pcUnit->GetContext();
	mpcTypes = pcUnit->GetTypes();
	mpcConstants = pcUnit->GetConstants();
	mpcBinder = pcUnit->GetBinder();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcTokeniser = pcUnit->GetTokeniser();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPConstantFolder::Kill(void)
{
	mpcTokeniser = NULL;
	mpcDeclarators = NULL;
	mpcBinder = NULL;
	mpcConstants = NULL;
	mpcTypes = NULL;
	mpcContext = NULL;
	mpcDiagnostics = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a constant expression, of an integer or a floating point
// type: what the syntax tree folds to (Fold), or else, where Fold says
// running may give it, what running it gives (RunConstant).  False if it
// isn't a constant.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::Evaluate(CCPPSyntax* pcExpression, SCPPConstant* psValue)
{
	ECPPFold	eFold;

	mpcConstants->ClearReason();
	mpcUnit->GetStatistics()->Count(CPPCC_Constants);
	eFold = Fold(pcExpression, psValue);
	if (eFold == CPPFO_Folded)
	{
		mpcUnit->GetStatistics()->Count(CPPCC_ConstantsFolded);
		return true;
	}
	psValue->psFloat = NULL;
	if ((eFold == CPPFO_Run) && RunConstant(pcExpression, psValue))
	{
		mpcUnit->GetStatistics()->Count(CPPCC_ConstantsRun);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a constant expression of an integer type (Evaluate).
// False if it isn't a constant, or is a floating point one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::Constant(CCPPSyntax* pcExpression, int64* plliValue)
{
	SCPPConstant	sValue;

	if (!Evaluate(pcExpression, &sValue) || sValue.psFloat)
	{
		return false;
	}
	*plliValue = sValue.lliValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a constant expression of a floating point type, worked out
// as the target would: each float result is rounded to float.  Rounding
// a double result of float operands to float rounds correctly, as a
// double has more than twice a float's precision.  What the tree can't
// fold is run, as an integer's is (Evaluate).  False if it isn't a
// constant, or is an integer one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::FloatConstant(CCPPSyntax* pcExpression, double* pfValue)
{
	SCPPConstant	sValue;

	mpcUnit->GetStatistics()->Count(CPPCC_FloatConstants);
	if (!Evaluate(pcExpression, &sValue) || !sValue.psFloat)
	{
		return false;
	}
	mpcUnit->GetStatistics()->Count(CPPCC_FloatConstantsFolded);
	*pfValue = sValue.dValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Works out a constant expression from its syntax tree, an integer or a
// floating point one (SCPPConstant), the one walk for both.  An integer
// is kept as its type keeps it (ConstantOfType): unsigned and narrow
// arithmetic wraps.  What it is made of is worked out by Evaluate: what
// the tree can't give may be run.  What doesn't fold either isn't a
// constant or, by its kind, may be one only running it gives
// (CPPFO_Run): a name, a member or an element (of a constant object), *
// of a pointer, .* and ->*, a comparison or a difference (of what aren't
// integers), a cast but dynamic_cast, an object made, and an operator
// function's call.
//
//////////////////////////////////////////////////////////////////////////
ECPPFold CCPPConstantFolder::Fold(CCPPSyntax* pcExpression, SCPPConstant* psValue)
{
	bool	bRunnable;

	bRunnable = false;
	if (FoldTree(pcExpression, psValue, &bRunnable))
	{
		return CPPFO_Folded;
	}
	return bRunnable ? CPPFO_Run : CPPFO_NotConstant;
}


//////////////////////////////////////////////////////////////////////////
//
// Fold's walk of the tree: true if it folded, else *pbRunnable says
// whether running may give the value.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::FoldTree(CCPPSyntax* pcExpression, SCPPConstant* psValue, bool* pbRunnable)
{
	CCPPSyntaxUnaryExpression*		pcUnary;
	CCPPSyntaxBinaryExpression*		pcBinary;
	CCPPSyntaxConditionalExpression*	pcConditional;
	CCPPSyntaxSizeofExpression*		pcSizeof;
	CCPPSyntaxCastExpression*		pcCast;
	CCPPSyntaxNamedCastExpression*	pcNamedCast;
	CCPPSyntaxConstructExpression*	pcConstruct;
	CCPPSyntaxImplicitArgument*		pcImplicit;
	CArraySyntax*					papcElements;
	SCPP65Type*						psType;
	SCPPLiteralCall*				psCall;
	SCPPConstant					sLeft;
	SCPPConstant					sRight;
	CCPPToken*						pcToken;
	double							dValue;

	pcExpression = CPPSkipParentheses(pcExpression);
	if (!pcExpression)
	{
		return false;
	}
	psValue->SetInteger(0);

	switch (pcExpression->GetKind())
	{
	case CPPS_ImplicitArgument:
		pcImplicit = (CCPPSyntaxImplicitArgument*)pcExpression;
		if (!pcImplicit->mbConstant)
		{
			return false;
		}
		if (pcImplicit->mpsType->IsFloat())
		{
			psValue->psFloat = pcImplicit->mpsType;
			psValue->dValue = pcImplicit->mfValue;
			return true;
		}
		psValue->lliValue = pcImplicit->mlliValue;
		return true;

	case CPPS_LiteralExpression:
	case CPPS_StringExpression:
		if (mpcUnit->GetDesugarings()->UserLiteralToken(pcExpression))
		{
			//12_km and "abc"_len are their literal operators' calls.  [lex.ext] 2
			psCall = mpcUnit->GetDesugarings()->GetLiteralCall(pcExpression);
			return psCall && ConstexprResult(psCall->pcFunction, pcExpression, psValue);
		}
		if (pcExpression->GetKind() == CPPS_StringExpression)
		{
			return false;
		}
		pcToken = mpcTokeniser->Get(((CCPPSyntaxLiteralExpression*)pcExpression)->miLiteral);
		if (TokenFloat(pcToken, &dValue, &psType))
		{
			psValue->psFloat = psType;
			psValue->dValue = dValue;
			return true;
		}
		return TokenConstant(pcToken, &psValue->lliValue);

	case CPPS_IdExpression:
		*pbRunnable = true;
		if (NameConstant((CCPPSyntaxIdExpression*)pcExpression, &psValue->lliValue))
		{
			return true;
		}
		return ConstexprFloat((CCPPSyntaxIdExpression*)pcExpression, psValue);

	case CPPS_UnaryExpression:
		pcUnary = (CCPPSyntaxUnaryExpression*)pcExpression;
		*pbRunnable = pcUnary->meOperator == CT_Multiply;
		if (CallsOperator(pcUnary))
		{
			*pbRunnable = true;
			return false;
		}
		if (!Evaluate(pcUnary->mpcOperand, &sLeft))
		{
			return false;
		}
		if (sLeft.psFloat)
		{
			if ((pcUnary->meOperator != CT_Subtract) && (pcUnary->meOperator != CT_Add))
			{
				return false;
			}
			psValue->SetFloat(sLeft.psFloat, (pcUnary->meOperator == CT_Subtract) ? -sLeft.dValue : sLeft.dValue);
			return true;
		}
		return UnaryConstant(pcUnary, sLeft.lliValue, &psValue->lliValue);

	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcExpression;
		*pbRunnable = IsCPPComparison(pcBinary->meOperator) || (pcBinary->meOperator == CT_Subtract) || pcBinary->IsMemberPointerOperator();
		if (CallsOperator(pcBinary))
		{
			*pbRunnable = true;
			return false;
		}
		if (!Evaluate(pcBinary->mpcLeft, &sLeft))
		{
			return false;
		}
		if (!sLeft.psFloat && (((pcBinary->meOperator == CT_LogicalAnd) && (sLeft.lliValue == 0)) || ((pcBinary->meOperator == CT_LogicalOr) && (sLeft.lliValue != 0))))
		{
			//The right isn't worked out, so needn't be a constant.  [expr.const] 2
			psValue->lliValue = (sLeft.lliValue != 0);
			return true;
		}
		if (!Evaluate(pcBinary->mpcRight, &sRight))
		{
			return false;
		}
		if (sLeft.psFloat || sRight.psFloat)
		{
			return BinaryFloat(pcBinary->meOperator, &sLeft, &sRight, psValue);
		}
		return BinaryConstant(pcBinary, sLeft.lliValue, sRight.lliValue, &psValue->lliValue);

	case CPPS_ConditionalExpression:
		pcConditional = (CCPPSyntaxConditionalExpression*)pcExpression;
		if (!Evaluate(pcConditional->mpcCondition, &sLeft) || sLeft.psFloat)
		{
			return false;
		}
		return Evaluate(sLeft.lliValue ? pcConditional->mpcTrue : pcConditional->mpcFalse, psValue);

	case CPPS_CastExpression:
		pcCast = (CCPPSyntaxCastExpression*)pcExpression;
		*pbRunnable = true;
		return CastConstant(pcCast->mpcType, pcCast->mpcOperand, psValue);

	case CPPS_NamedCastExpression:
		//static_cast<int>(3 > 2), as (int)(3 > 2) is.  No other named cast of a number is a constant ([expr.const] 2).
		pcNamedCast = (CCPPSyntaxNamedCastExpression*)pcExpression;
		*pbRunnable = pcNamedCast->meCast != CT_dynamic_cast;
		return (pcNamedCast->meCast == CT_static_cast) && CastConstant(pcNamedCast->mpcType, pcNamedCast->mpcOperand, psValue);

	case CPPS_ConstructExpression:
		pcConstruct = (CCPPSyntaxConstructExpression*)pcExpression;
		*pbRunnable = true;
		psType = mpcDeclarators->GetTypeIdType(pcConstruct->mpcType);
		papcElements = mpcUnit->GetTypeChecker()->ConstructElements(pcConstruct);
		if (psType && psType->IsFloat() && papcElements && (papcElements->NumElements() <= 1))
		{
			//float(-1) as (float)-1 is; float() is 0.
			if ((papcElements->NumElements() == 1) && !Evaluate(papcElements->GetPtr(0), &sLeft))
			{
				return false;
			}
			if (papcElements->NumElements() == 1)
			{
				psValue->SetFloatOf(psType, &sLeft);
			}
			else
			{
				psValue->SetFloat(psType, 0.0);
			}
			return true;
		}
		if (!psType || !(psType->IsInteger() || psType->IsPointer()) || !papcElements || (papcElements->NumElements() > 1))
		{
			return false;
		}
		if ((papcElements->NumElements() == 1) && (!Evaluate(papcElements->GetPtr(0), &sLeft) || sLeft.psFloat))
		{
			return false;
		}
		psValue->lliValue = ConstantOfType(psType, (papcElements->NumElements() == 1) ? sLeft.lliValue : 0);
		return true;

	case CPPS_TypeTraitExpression:
		return mpcUnit->GetTypeChecker()->TypeTrait((CCPPSyntaxTypeTraitExpression*)pcExpression, &psValue->lliValue);

	case CPPS_NoexceptExpression:
		//The operand is unevaluated, but it must still be well formed: noexcept(f(1, 2)) of an f that takes one
		//argument is an error where it is a constant too (a static_assert, a template argument).  [expr.unary.noexcept] 1
		if (!mpcUnit->GetTypeChecker()->UnevaluatedTypeOf(((CCPPSyntaxNoexceptExpression*)pcExpression)->mpcOperand))
		{
			return false;
		}
		psValue->lliValue = !mpcUnit->GetExceptions()->MayThrow(((CCPPSyntaxNoexceptExpression*)pcExpression)->mpcOperand);
		return true;

	case CPPS_CallExpression:
		if (FloatBuiltin(pcExpression, &dValue, &psType))
		{
			psValue->psFloat = psType;
			psValue->dValue = dValue;
			return true;
		}
		return ConstexprCall((CCPPSyntaxCallExpression*)pcExpression, psValue);

	case CPPS_SizeofExpression:
		pcSizeof = (CCPPSyntaxSizeofExpression*)pcExpression;
		if (pcSizeof->mbPack)
		{
			return mpcUnit->GetPacks()->PackSize(pcSizeof->mpcPackSymbol, &psValue->lliValue);
		}
		if ((pcSizeof->meKeyword != CT_sizeof) && (pcSizeof->meKeyword != CT_alignof))
		{
			return false;
		}
		psType = mpcUnit->GetTypeChecker()->OperandType(pcSizeof->mpcType, pcSizeof->mpcOperand);
		if (!psType || psType->IsVoid() || psType->IsFunction() || (psType->IsArray() && (psType->iCount == 0)))
		{
			//Nothing that has no size: void, a function, an array of unknown bound.  [expr.sizeof] 1
			return false;
		}
		psType = psType->WithoutReference();
		if (psType->ElementType()->IsClass() && !mpcUnit->GetClasses()->CompleteWhere(psType->ElementType()->pcClass, pcExpression))
		{
			return false;
		}
		psValue->lliValue = (pcSizeof->meKeyword == CT_alignof) ? mpcUnit->GetClasses()->ObjectAlignment(psType) : psType->iBytes;
		return true;

	case CPPS_MemberExpression:
	case CPPS_SubscriptExpression:
		*pbRunnable = true;
		return false;

	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// left op right where either is a floating point constant: + - * / in
// their common floating point type, rounded as it keeps it; a comparison,
// && and || an int, 1 or 0 (a NaN compares unequal to everything).  Any
// other operator isn't one the folder works out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::BinaryFloat(ECppTokens eOperator, SCPPConstant* psLeft, SCPPConstant* psRight, SCPPConstant* psValue)
{
	double	dLeft;
	double	dRight;

	psLeft->AsDouble(&dLeft);
	psRight->AsDouble(&dRight);
	switch (eOperator)
	{
	case CT_Add:		psValue->SetFloat(mpcTypes->FloatArithmetic(psLeft->psFloat, psRight->psFloat), dLeft + dRight);	return true;
	case CT_Subtract:	psValue->SetFloat(mpcTypes->FloatArithmetic(psLeft->psFloat, psRight->psFloat), dLeft - dRight);	return true;
	case CT_Multiply:	psValue->SetFloat(mpcTypes->FloatArithmetic(psLeft->psFloat, psRight->psFloat), dLeft * dRight);	return true;
	case CT_Divide:		psValue->SetFloat(mpcTypes->FloatArithmetic(psLeft->psFloat, psRight->psFloat), dLeft / dRight);	return true;
	case CT_LessThan:				psValue->SetInteger(dLeft < dRight);	return true;
	case CT_GreaterThan:			psValue->SetInteger(dLeft > dRight);	return true;
	case CT_LessThanEqualTo:		psValue->SetInteger(dLeft <= dRight);	return true;
	case CT_GreaterThanEqualTo:		psValue->SetInteger(dLeft >= dRight);	return true;
	case CT_EqualTo:				psValue->SetInteger(dLeft == dRight);	return true;
	case CT_NotEqualTo:				psValue->SetInteger(dLeft != dRight);	return true;
	case CT_LogicalAnd:				psValue->SetInteger((dLeft != 0) && (dRight != 0));	return true;
	case CT_LogicalOr:				psValue->SetInteger((dLeft != 0) || (dRight != 0));	return true;
	default:			return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The constant a cast of a constant is: to an integer or a pointer type,
// (int)(3 > 2), static_cast<char>(300), and (int)1.5, a floating point
// constant with the part after its point taken away ([conv.fpint] 1); to
// a floating point type, (float)1.1 rounded to a float.  False if it
// isn't one the folder works out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::CastConstant(CCPPSyntaxTypeId* pcType, CCPPSyntax* pcOperand, SCPPConstant* psValue)
{
	SCPP65Type*		psType;
	SCPPConstant	sOperand;

	psType = mpcDeclarators->GetTypeIdType(pcType);
	if (!psType || !Evaluate(pcOperand, &sOperand))
	{
		return false;
	}
	if (psType->IsFloat())
	{
		psValue->SetFloatOf(psType, &sOperand);
		return true;
	}
	if (!(psType->IsInteger() || psType->IsPointer()) || (sOperand.psFloat && !psType->IsInteger()))
	{
		return false;
	}
	psValue->SetInteger(ConstantOfType(psType, sOperand.psFloat ? (int64)sOperand.dValue : sOperand.lliValue));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a name that is a floating point variable declared constexpr
// (a const one isn't a constant: [expr.const] 2), which is its
// initialiser's as its type.  False for any other name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstexprFloat(CCPPSyntaxIdExpression* pcId, SCPPConstant* psValue)
{
	CCPPSymbol*		pcSymbol;
	CCPPVariable*	pcVariable;
	CCPPBoundName	cBound;

	//S::d, a static member of a class (a field's name in it), is the variable its name is bound to.
	pcSymbol = pcId->mpcName->mpcSymbol;
	if (pcSymbol && (pcSymbol->meKind == CPPSK_Variable))
	{
		pcVariable = mpcUnit->GetVariable(pcSymbol);
	}
	else
	{
		mpcBinder->BindName(pcId, &cBound);
		pcVariable = (cBound.meWhat == CPPBN_Variable) ? cBound.mpcVariable : NULL;
	}
	return pcVariable && pcVariable->mpsType->IsFloat() && ConstexprVariable(pcVariable, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a floating point variable, if it is declared constexpr.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstexprVariable(CCPPVariable* pcVariable, SCPPConstant* psValue)
{
	CCPPSyntax*		pcInitialiser;
	SCPPConstant	sInitialiser;

	pcInitialiser = ConstexprInitialiser(pcVariable);
	if (!pcInitialiser || !Evaluate(pcInitialiser, &sInitialiser))
	{
		return false;
	}
	psValue->SetFloatOf(pcVariable->mpsType->Unqualified(), &sInitialiser);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a variable declared constexpr is initialised with (the element of a
// list of one), there or, for a static member, in its class.  NULL if it
// isn't constexpr.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPConstantFolder::ConstexprInitialiser(CCPPVariable* pcVariable)
{
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;

	pcInit = mpcUnit->GetInstantiator()->VariableDeclarator(pcVariable);
	pcDeclaration = pcInit ? pcInit->GetDeclaration() : NULL;
	if (!pcDeclaration || !pcDeclaration->mpcSpecifiers || !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_CONSTEXPR))
	{
		return NULL;
	}
	return mpcUnit->GetPacks()->WithoutBraces(pcInit->mpcInitializer ? pcInit->mpcInitializer : pcVariable->mpcInClassInitialiser);
}


//////////////////////////////////////////////////////////////////////////
//
// The integer a name is the constant of: an enumerator, a static const
// member, a variable template's instance, a template's value parameter,
// or a const integer variable initialised with a constant.  False for any
// other name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::NameConstant(CCPPSyntaxIdExpression* pcId, int64* plliValue)
{
	CCPPSymbol*		pcSymbol;
	SCPPBinding*	psBinding;
	CCPPVariable*	pcVariable;
	CCPPClass*		pcClass;
	CCPPSymbol*		pcEnumerator;
	CCPPSymbol*		pcMember;
	bool			bResult;
	size			uiRefused;

	pcSymbol = pcId->mpcName->mpcSymbol;
	if (!pcSymbol || (pcSymbol->meKind == CPPSK_Enumerator))
	{
		uiRefused = mpcUnit->GetArgumentBinder()->NumRefusedArguments();
		pcEnumerator = mpcUnit->GetNames()->NamedEnumerator(pcId->mpcName, pcId, &pcClass);
		if (pcEnumerator && (pcClass || (mpcUnit->GetArgumentBinder()->NumRefusedArguments() == uiRefused)))
		{
			mpcContext->EnterBindings(pcClass ? pcClass->mpcBindings : mpcContext->GetBindings());
			bResult = mpcUnit->GetEnums()->EnumeratorValue(pcEnumerator, plliValue);
			mpcContext->LeaveBindings();
			return bResult;
		}
		if (mpcUnit->GetArgumentBinder()->NumRefusedArguments() != uiRefused)
		{
			//Count<-1>::V: there is no such class for V to be the enumerator of.
			return false;
		}
	}

	//A static const member: SNarrow::Max, SIZE::Max with SIZE bound to a class, or Max in its class.  Its
	//initialiser is worked out with the bindings of the class that declares it.
	pcClass = NULL;
	if (!pcSymbol || (pcSymbol->meKind == CPPSK_Field))
	{
		pcMember = mpcUnit->GetNames()->QualifiedMember(pcId->mpcName, CPPSK_Field, pcId, &pcClass);
		if (pcMember && !mpcBinder->CanName(pcMember, pcId->mpcName))
		{
			return false;
		}
		if (pcMember)
		{
			pcSymbol = pcMember;
		}
		else
		{
			pcClass = NULL;
		}
	}
	if (!pcSymbol)
	{
		return false;
	}
	if (pcSymbol->meKind == CPPSK_Enumerator)
	{
		return mpcUnit->GetEnums()->EnumeratorValue(pcSymbol, plliValue);
	}
	if (pcSymbol->meKind == CPPSK_VariableTemplate)
	{
		return VariableTemplateValue(pcId, plliValue);
	}
	if (pcSymbol->meKind == CPPSK_ValueParameter)
	{
		psBinding = mpcUnit->GetContext()->FindBinding(pcSymbol);
		if (!psBinding || !psBinding->sValue.IsAddress())
		{
			*plliValue = psBinding ? psBinding->sValue.lliValue : 0;
			return psBinding != NULL;
		}
		//A reference to a constant is that constant.
		pcVariable = psBinding->sValue.psEntity->psType->IsReference() ? psBinding->sValue.psEntity->pcVariable : NULL;
		return pcVariable && pcVariable->mpcSymbol && ConstInteger(pcVariable->mpcSymbol, pcVariable->mpcClass, plliValue);
	}
	return ConstInteger(pcSymbol, pcClass, plliValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a const integer initialised with a constant (by its
// definition, where extern const int k; declared it first), or of a static
// const member of pcClass (NULL for one the unit has once) initialised in
// its class, or after it by its definition (const int S::k = 8;) once that
// is read.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstInteger(CCPPSymbol* pcSymbol, CCPPClass* pcClass, int64* plliValue)
{
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntax*						pcInitialiser;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPVariable*					pcVariable;
	CCPPTemplateArguments*			pcBindings;
	bool							bResult;

	pcInit = (CCPPSyntaxInitDeclarator*)pcSymbol->mpcDeclaration;
	if (((pcSymbol->meKind != CPPSK_Variable) && (pcSymbol->meKind != CPPSK_Field)) || !pcInit || (pcInit->GetKind() != CPPS_InitDeclarator))
	{
		return false;
	}
	pcVariable = (!pcInit->mpcInitializer && (pcSymbol->meKind == CPPSK_Variable)) ? mpcUnit->GetVariable(pcSymbol) : NULL;
	if (pcVariable && pcVariable->mpcDefinition)
	{
		pcInit = pcVariable->mpcDefinition;
	}
	pcInitialiser = pcInit->mpcInitializer;
	pcBindings = pcClass ? pcClass->mpcBindings : NULL;
	if (!pcInitialiser && (pcSymbol->meKind == CPPSK_Field))
	{
		pcVariable = pcClass ? mpcUnit->GetClasses()->FindStatic(pcClass, pcSymbol->mlliName) : mpcUnit->GetVariable(pcSymbol);
		pcInitialiser = pcVariable ? pcVariable->mpcOutsideInitialiser : NULL;
		if (!pcInitialiser && pcClass && pcClass->mpcTemplate)
		{
			//template<class T> const int W<T>::k = 3; is each instance's, defined with the unit's data.
			pcInitialiser = mpcUnit->GetInstantiator()->InstanceStaticInitialiser(pcClass, pcSymbol, &pcBindings);
		}
	}
	if (!pcInitialiser)
	{
		return false;
	}
	pcDeclaration = pcInit->GetDeclaration();
	if (!pcDeclaration || !pcDeclaration->mpcSpecifiers || !(pcDeclaration->mpcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_CONSTEXPR)))
	{
		return false;
	}
	if ((pcSymbol->meKind == CPPSK_Field) && !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_STATIC))
	{
		return false;
	}
	pcVariable = (pcSymbol->meKind == CPPSK_Variable) ? mpcUnit->GetVariable(pcSymbol) : NULL;
	if (pcVariable && (!pcVariable->mpsType->IsInteger() || pcVariable->mpsType->bVolatile))
	{
		//(A volatile const's value is read when the program runs.  [expr.const] 2)
		return false;
	}
	//const int k{4}; and static const int d = {e + 1};: the one element is the value.  [dcl.init.list] 3
	pcInitialiser = mpcUnit->GetPacks()->WithoutBraces(pcInitialiser);
	//The variable's value is its initialiser's, which can't be the variable's again (constexpr int a = a + 1).
	mpcContext->EnterBindings(pcClass ? pcBindings : mpcContext->GetBindings());
	bResult = mpcContext->EnterWorking(CPPWK_Initialiser, pcInitialiser);
	if (bResult)
	{
		bResult = Constant(pcInitialiser, plliValue);
		mpcContext->LeaveWorking();
	}
	else
	{
		mpcConstants->SetReason("It needs its own value");
	}
	mpcContext->LeaveBindings();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The constant a static member is, named through an object as object.k:
// what object is worked out for is the caller's.  False for one that isn't
// a constant.  [expr.const] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::MemberConstant(CCPPVariable* pcVariable, SCPPConstant* psValue)
{
	int64	lliValue;

	if (pcVariable->mpsType->IsFloat())
	{
		return ConstexprVariable(pcVariable, psValue);
	}
	if (!pcVariable->mpcSymbol || !ConstInteger(pcVariable->mpcSymbol, pcVariable->mpcClass, &lliValue))
	{
		return false;
	}
	psValue->SetInteger(lliValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// op operand, of an integer constant: ! gives 0 or 1, and + - ~ work in
// the expression's type, the operand promoted to it.  A signed negation
// that overflows is no constant.  [expr] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::UnaryConstant(CCPPSyntaxUnaryExpression* pcUnary, int64 lliOperand, int64* plliValue)
{
	SCPP65Type*	psType;

	if (pcUnary->meOperator == CT_LogicalNot)
	{
		*plliValue = !lliOperand;
		return true;
	}
	//Otherwise the operand is promoted to the expression's type, and the result kept in it.
	psType = ConstantTypeOf(pcUnary);
	lliOperand = ConstantOfType(psType, lliOperand);
	switch (pcUnary->meOperator)
	{
	case CT_Add:			*plliValue = lliOperand;																	break;
	case CT_Subtract:		*plliValue = (int64)(0 - (uint64)lliOperand);	ConstantOverflow(pcUnary, *plliValue, true);
		//A signed one that overflows is no constant.  [expr] 4
		if (psType && psType->IsInteger() && psType->bSigned && IRSignedOverflows(IRO_Neg, psType->iBytes * 8, (uint64)lliOperand, 0, (uint64)*plliValue))
		{
			mpcConstants->SetReason("Its signed arithmetic overflows");
			return false;
		}
		break;
	case CT_BitwiseNot:		*plliValue = ~lliOperand;																	break;
	default:				return false;
	}
	*plliValue = ConstantOfType(psType, *plliValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The error that what must be a constant isn't (szMessage), with why if
// running it said why: "An array size must be a positive constant: It
// divides by zero, in f(int)".  Always false.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstantError(CCPPSyntax* pcNode, const char* szMessage)
{
	CChars	szError;
	bool	bResult;

	szError.Init();
	ConstantMessage(szMessage, &szError);
	bResult = mpcDiagnostics->Error(pcNode, szError.Text());
	szError.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An expression that must be a constant, where errors may be dropped (a
// class laid out, a function declared): its value if it has one
// (*pbConstant; a floating point one's truncated).  If it is ill formed, or can never be a constant, why is
// deferred (CCPPDiagnostics::Defer), the type checker's errors or
// szMessage with the reason, and false is returned.  What the compiler
// can't work out yet is no error.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::DeferredConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant)
{
	return CheckedConstant(pcExpression, szMessage, plliValue, pbConstant, true);
}


//////////////////////////////////////////////////////////////////////////
//
// As DeferredConstant, where errors are said: why it is no constant is an
// error here (in quiet code it only makes it fail).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ReportedConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant)
{
	return CheckedConstant(pcExpression, szMessage, plliValue, pbConstant, false);
}


//////////////////////////////////////////////////////////////////////////
//
// DeferredConstant (bDefer) or ReportedConstant.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::CheckedConstant(CCPPSyntax* pcExpression, const char* szMessage, int64* plliValue, bool* pbConstant, bool bDefer)
{
	CCPP65TypeChecker*	pcTypeChecker;
	SCPPConstant		sValue;
	CChars				szError;
	bool				bKept;

	*pbConstant = false;
	pcTypeChecker = mpcUnit->GetTypeChecker();
	if (!pcTypeChecker->TypeOf(pcExpression))
	{
		bKept = bDefer ? pcTypeChecker->DeferTypeOf(pcExpression) : pcTypeChecker->RepeatTypeOf(pcExpression);
		if (!bKept)
		{
			bDefer ? mpcDiagnostics->Defer(pcExpression->miFirstToken, szMessage) : mpcDiagnostics->Error(pcExpression, szMessage);
		}
		return false;
	}

	mpcConstants->ClearReason();
	mpcDiagnostics->BeginQuiet();
	*pbConstant = Evaluate(pcExpression, &sValue);
	if (!*pbConstant && (mpcConstants->GetReason()[0] == '\0'))
	{
		//What the tree can't fold, run (as a static_assert's is), says why it is none: a call of what isn't constexpr.
		*pbConstant = mpcConstants->Value(pcExpression, pcTypeChecker->ValueTypeOf(pcExpression), &sValue);
	}
	mpcDiagnostics->EndQuiet();
	if (*pbConstant)
	{
		//(A floating point constant's value as an integer, truncated.)
		*plliValue = sValue.psFloat ? (int64)sValue.dValue : sValue.lliValue;
	}
	if (!*pbConstant && mpcConstants->IsReasonDefinite())
	{
		szError.Init();
		ConstantMessage(szMessage, &szError);
		bDefer ? mpcDiagnostics->Defer(pcExpression->miFirstToken, szError.Text()) : mpcDiagnostics->Error(pcExpression, szError.Text());
		szError.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szMessage, and the reason the last constant asked for had no value if
// running it gave one.
//
//////////////////////////////////////////////////////////////////////////
void CCPPConstantFolder::ConstantMessage(const char* szMessage, CChars* pszDest)
{
	pszDest->Append(szMessage);
	if (mpcConstants->GetReason()[0] != '\0')
	{
		pszDest->Append(": ");
		pszDest->Append(mpcConstants->GetReason());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constant of the type can be run (CCPPConstants::Value): an
// integer, a bool or a floating point number.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::IsRunnableType(SCPP65Type* psType)
{
	return psType->IsInteger() || (psType->eKind == CPP65TK_Bool) || psType->IsFloat();
}


//////////////////////////////////////////////////////////////////////////
//
// What the tree folder can't give: a member or an element of a constant
// object, what a pointer or reference to one is, a cast of a floating
// point constant, a comparison or a difference of two that aren't integers
// (floating point constants, addresses), and an object where an integer is
// wanted, which is what its constexpr conversion function gives
// (ObjectConstantType).  It is asked only of what Fold says may be run
// (CPPFO_Run), and only an expression that needs running (NamesConstexpr)
// is run; its value is the interpreter's, an integer's or a floating
// point number's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::RunConstant(CCPPSyntax* pcExpression, SCPPConstant* psValue)
{
	SCPP65Type*	psType;

	pcExpression = CPPSkipParentheses(pcExpression);
	if (!pcExpression)
	{
		return false;
	}
	psType = ObjectConstantType(pcExpression);
	if (psType)
	{
		return mpcConstants->Value(pcExpression, psType, psValue);
	}
	if (!NamesConstexpr(pcExpression) && !CallsOperator(pcExpression))
	{
		return false;
	}
	//Its type, which may ask for its constant (a static member's, to see that it needs no definition): that asking
	//is answered no, and the type comes back.
	if (!mpcContext->EnterWorking(CPPWK_RunType, pcExpression))
	{
		return false;
	}
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcExpression);
	mpcContext->LeaveWorking();
	if (!psType || !IsRunnableType(psType))
	{
		return false;
	}
	return mpcConstants->Value(pcExpression, psType, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a unary or binary operator is an operator function's call, of an
// object or an enum's value: its value is what running that gives, if it is
// constexpr, and not the built-in operator's on what the operands convert
// to.  [over.match.oper] 3, [expr.const] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::CallsOperator(CCPPSyntax* pcExpression)
{
	bool	bCalls;

	if (!mpcContext->EnterWorking(CPPWK_OperatorConstant, pcExpression))
	{
		return false;
	}
	mpcDiagnostics->BeginSilent();
	bCalls = mpcBinder->HasOperatorFunction(pcExpression);
	mpcDiagnostics->EndSilent();
	mpcContext->LeaveWorking();
	return bCalls;
}


//////////////////////////////////////////////////////////////////////////
//
// The integer type an object is where an integer constant is wanted: what
// its class's one conversion function to an integer gives, when that is
// constexpr.  NULL for anything else.  [expr.const] 5
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPConstantFolder::ObjectConstantType(CCPPSyntax* pcExpression)
{
	CCPPFunction*	pcConversion;
	SCPP65Type*		psType;

	if (!mpcContext->EnterWorking(CPPWK_ObjectConstant, pcExpression))
	{
		//Its type is being worked out, which asked whether it is a constant: it isn't known to be an object.
		return NULL;
	}
	mpcDiagnostics->BeginQuiet();
	psType = mpcUnit->GetTypeChecker()->ValueTypeOf(pcExpression);
	pcConversion = (psType && psType->IsClass()) ? mpcBinder->FindIntegerConversion(psType->pcClass, pcExpression) : NULL;
	mpcDiagnostics->EndQuiet();
	mpcContext->LeaveWorking();
	return (pcConversion && pcConversion->mbConstexpr) ? pcConversion->mpsReturn->WithoutReference()->Unqualified() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the expression names a variable or function declared constexpr
// or, through an object, a static constant member, has a string literal, or
// takes an address: what only running it can give the value of.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::NamesConstexpr(CCPPSyntax* pcNode)
{
	CCPPSymbol*						pcSymbol;
	SCPPBinding*					psBinding;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	size							i;
	CCPPVariable*					pcVariable;
	SCPPConstant					sConstant;
	bool							bConstant;

	if (!pcNode)
	{
		return false;
	}
	if (mpcUnit->GetTypeChecker()->IsStringLiteral(pcNode) || ((pcNode->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcNode)->meOperator == CT_BitwiseAnd)))
	{
		return true;
	}
	if (pcNode->GetKind() == CPPS_IdExpression)
	{
		pcSymbol = ((CCPPSyntaxIdExpression*)pcNode)->mpcName->mpcSymbol;
		psBinding = (pcSymbol && (pcSymbol->meKind == CPPSK_ValueParameter)) ? mpcContext->FindBinding(pcSymbol) : NULL;
		if (psBinding && psBinding->sValue.IsAddress())
		{
			//A template's pointer or reference parameter is the address its argument is: a constant.
			return true;
		}
		pcSpecifiers = pcSymbol ? pcSymbol->DeclSpecifiers() : NULL;
		return pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_CONSTEXPR);
	}
	if (pcNode->GetKind() == CPPS_MemberExpression)
	{
		mpcDiagnostics->BeginSilent();
		pcVariable = mpcBinder->MemberStatic((CCPPSyntaxMemberExpression*)pcNode);
		bConstant = pcVariable && MemberConstant(pcVariable, &sConstant);
		mpcDiagnostics->EndSilent();
		if (bConstant)
		{
			return true;
		}
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		if (NamesConstexpr(pcNode->GetChild(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The type Constant works pcExpression out in, or NULL (64 bit) if that is
// being found already: TypeOf can ask for the constant whose type it is
// finding.  Other constants on the way have their own types.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPConstantFolder::ConstantTypeOf(CCPPSyntax* pcExpression)
{
	SCPP65Type*	psType;

	if (!mpcContext->EnterWorking(CPPWK_ConstantType, pcExpression))
	{
		return NULL;
	}
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcExpression);
	mpcContext->LeaveWorking();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a call of a constexpr function that gives an integer or a
// floating point number, if it has one: worked out by running it
// (CCPPConstants).  A call of any
// other function is no constant, and isn't looked at.  [expr.const] 2.2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstexprCall(CCPPSyntaxCallExpression* pcCall, SCPPConstant* psValue)
{
	CCPPBoundCall	cBound;
	bool			bBound;

	mpcDiagnostics->BeginSilent();
	bBound = mpcBinder->Bind(pcCall, &cBound, false);
	mpcDiagnostics->EndSilent();
	if (bBound && ((cBound.meHow == CPPBC_Pointer) || (cBound.meHow == CPPBC_MemberPointer)))
	{
		//p(3) and (x.*p)(3): what function a constant pointer is to is known by running it.  [expr.const] 2
		return RunConstant(pcCall, psValue);
	}
	return bBound && ConstexprResult(cBound.mpcFunction, pcCall, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The integer or floating point number an expression that is a call of
// pcFunction gives (a call, or a literal with a suffix, which is its
// literal operator's), if the function is constexpr: the call is run.
// False if it isn't a constant.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::ConstexprResult(CCPPFunction* pcFunction, CCPPSyntax* pcExpression, SCPPConstant* psValue)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	SCPP65Type*						psType;

	pcDefinition = pcFunction ? pcFunction->mpcDefinition : NULL;
	if (!pcDefinition || !pcDefinition->mpcSpecifiers || !(pcDefinition->mpcSpecifiers->muiFlags & CPPDS_CONSTEXPR))
	{
		return false;
	}
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcExpression);
	if (!psType || !IsRunnableType(psType))
	{
		return false;
	}
	return mpcConstants->Value(pcExpression, psType, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// lliValue as an integer (or pointer) of psType holds it: cut to its width,
// then sign or zero extended.  Unchanged for other types and NULL.
//
//////////////////////////////////////////////////////////////////////////
int64 CCPPConstantFolder::ConstantOfType(SCPP65Type* psType, int64 lliValue)
{
	if (!psType || !(psType->IsInteger() || psType->IsPointer()))
	{
		return lliValue;
	}
	switch (psType->iBytes)
	{
	case 1:		return psType->bSigned ? (int64)(int8)lliValue : (int64)(uint8)lliValue;
	case 2:		return psType->bSigned ? (int64)(int16)lliValue : (int64)(uint16)lliValue;
	case 8:		return lliValue;
	default:	return psType->bSigned ? (int64)(int32)lliValue : (int64)(uint32)lliValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// left op right, of constants: the operands converted to their common type
// (the left's promoted for a shift), the arithmetic on that type (unsigned
// divides, shifts and compares as unsigned) and the result kept in the
// expression's type.  The sum's, product's and shift's exact values are
// checked for overflow.  False (not a constant) for a divide by 0, a shift
// by a negative count or by the type's width or more, and the most
// negative 64 bit value divided by -1.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::BinaryConstant(CCPPSyntaxBinaryExpression* pcBinary, int64 lliLeft, int64 lliRight, int64* plliValue)
{
	SCPP65Type*	psResult;
	SCPP65Type*	psOperands;
	SCPP65Type*	psLeft;
	SCPP65Type*	psRight;
	bool		bUnsigned;
	int			iBits;
	uint64		a;
	uint64		b;
	int64		lliResult;

	psResult = ConstantTypeOf(pcBinary);
	psOperands = psResult;
	if (pcBinary->meOperator == CT_LogicalAnd)
	{
		*plliValue = lliLeft && lliRight;
		return true;
	}
	if (pcBinary->meOperator == CT_LogicalOr)
	{
		*plliValue = lliLeft || lliRight;
		return true;
	}
	if (IsCPPComparison(pcBinary->meOperator))
	{
		psLeft = ConstantTypeOf(pcBinary->mpcLeft);
		psRight = ConstantTypeOf(pcBinary->mpcRight);
		psLeft = psLeft ? psLeft->WithoutReference() : NULL;
		psRight = psRight ? psRight->WithoutReference() : NULL;
		psOperands = (psLeft && psRight && psLeft->IsInteger() && psRight->IsInteger()) ? mpcTypes->Arithmetic(psLeft, psRight) : NULL;
	}
	bUnsigned = psOperands && psOperands->IsInteger() && !psOperands->bSigned;
	lliLeft = ConstantOfType(psOperands, lliLeft);
	if ((pcBinary->meOperator == CT_LeftShift) || (pcBinary->meOperator == CT_RightShift))
	{
		iBits = (psOperands && psOperands->IsInteger()) ? psOperands->iBytes * 8 : 64;
		if ((lliRight < 0) || (lliRight >= iBits))
		{
			return false;
		}
	}
	else
	{
		lliRight = ConstantOfType(psOperands, lliRight);
	}
	a = (uint64)lliLeft;
	b = (uint64)lliRight;

	switch (pcBinary->meOperator)
	{
	case CT_Add:				lliResult = (int64)(a + b);		ConstantOverflow(pcBinary, lliResult, false);	break;
	case CT_Subtract:			lliResult = (int64)(a - b);		ConstantOverflow(pcBinary, lliResult, true);	break;
	case CT_Multiply:			lliResult = (int64)(a * b);		ConstantOverflow(pcBinary, lliResult, false);	break;
	case CT_LeftShift:			lliResult = (int64)(a << b);	ConstantOverflow(pcBinary, lliResult, false);	break;
	case CT_RightShift:			lliResult = bUnsigned ? (int64)(a >> b) : (lliLeft >> b);	break;
	case CT_BitwiseAnd:			lliResult = (int64)(a & b);		break;
	case CT_BitwiseOr:			lliResult = (int64)(a | b);		break;
	case CT_BitwiseXor:			lliResult = (int64)(a ^ b);		break;
	case CT_EqualTo:			*plliValue = a == b;													return true;
	case CT_NotEqualTo:			*plliValue = a != b;													return true;
	case CT_LessThan:			*plliValue = bUnsigned ? (a < b) : (lliLeft < lliRight);				return true;
	case CT_LessThanEqualTo:	*plliValue = bUnsigned ? (a <= b) : (lliLeft <= lliRight);			return true;
	case CT_GreaterThan:		*plliValue = bUnsigned ? (a > b) : (lliLeft > lliRight);				return true;
	case CT_GreaterThanEqualTo:	*plliValue = bUnsigned ? (a >= b) : (lliLeft >= lliRight);			return true;
	case CT_Divide:
	case CT_Modulus:
		if ((b == 0) || (!bUnsigned && (lliLeft == (int64)MIN_INT64) && (lliRight == -1)))
		{
			return false;
		}
		if (pcBinary->meOperator == CT_Divide)
		{
			lliResult = bUnsigned ? (int64)(a / b) : (lliLeft / lliRight);
		}
		else
		{
			lliResult = bUnsigned ? (int64)(a % b) : (lliLeft % lliRight);
		}
		break;
	default:
		return false;
	}

	//A signed sum, difference, product, left shift or quotient that overflows is no constant: the least number
	//divided by -1 is one.  [expr] 4, [expr.shift] 2
	if (!bUnsigned && psOperands && psOperands->IsInteger() && psOperands->bSigned && IsSignedOverflow(pcBinary->meOperator, psOperands->iBytes * 8, lliLeft, lliRight, lliResult))
	{
		mpcConstants->SetReason(((pcBinary->meOperator == CT_Divide) || (pcBinary->meOperator == CT_Modulus)) ? "It divides by zero, or the least number by -1" : "Its signed arithmetic overflows");
		return false;
	}
	*plliValue = ConstantOfType(psResult, lliResult);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if a signed constant's left op right (iBits wide) that gave
// lliResult overflows (IRSignedOverflows), or is the least number divided
// by -1.  The operator's opcode is the front end's (CPPArithmeticOpcode).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::IsSignedOverflow(ECppTokens eOperator, int iBits, int64 lliLeft, int64 lliRight, int64 lliResult)
{
	uint16	uiOpcode;

	if ((eOperator == CT_Divide) || (eOperator == CT_Modulus))
	{
		return (lliRight == -1) && IRSignedOverflows(IRO_Neg, iBits, (uint64)lliLeft, 0, 0);
	}
	//The sum, difference, product and left shift: the operators whose opcodes wrap.
	uiOpcode = CPPArithmeticOpcode(eOperator, true);
	return (uiOpcode != IRO_None) && IsIRSignedWrapping(uiOpcode) && IRSignedOverflows(uiOpcode, iBits, (uint64)lliLeft, (uint64)lliRight, (uint64)lliResult);
}


//////////////////////////////////////////////////////////////////////////
//
// Warns if lliValue, an integer constant expression's exact value, doesn't
// fit its type: an int expression that is right with a 32 bit int can
// silently be wrong with the W65C816's 16 bit one ("12000 * 6").  Unsigned
// arithmetic wraps by definition; bUnsignedWraps says if this one is meant to
// (subtraction and negation are, a sum, product or shift that loses bits is
// taken as a mistake).
//
//////////////////////////////////////////////////////////////////////////
void CCPPConstantFolder::ConstantOverflow(CCPPSyntax* pcExpression, int64 lliValue, bool bUnsignedWraps)
{
	SCPP65Type*	psType;
	int64		lliMin;
	int64		lliMax;
	CChars		szMessage;

	if (!mpcContext->EnterWorking(CPPWK_Warning, NULL))
	{
		return;
	}
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcExpression);
	mpcContext->LeaveWorking();
	if (!psType || !psType->IsInteger() || (psType->iBytes >= 8))
	{
		return;
	}
	if (!psType->bSigned && bUnsignedWraps)
	{
		return;
	}
	lliMin = psType->Least();
	lliMax = psType->Most();
	if ((lliValue >= lliMin) && (lliValue <= lliMax))
	{
		return;
	}

	szMessage.Init("Integer overflow: the constant expression is ");
	szMessage.Append(lliValue)->Append(", which doesn't fit its ")->Append(psType->iBytes * 8)->Append(" bit ")->Append(psType->bSigned ? "signed" : "unsigned")->Append(" type.");
	mpcDiagnostics->Warning(pcExpression, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A literal token's value: a number's, a character's, a bool's, nullptr's
// (0).  False for a floating point number and a user-defined literal.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::TokenConstant(CCPPToken* pcToken, int64* plliValue)
{
	if (pcToken->IsNumber())
	{
		switch (((CCTNumber*)pcToken)->meType)
		{
		case CTNT_Int:
			*plliValue = ((CCTInt*)pcToken)->muiValue;
			if (((CCTInt*)pcToken)->IsSigned())
			{
				*plliValue = (int32)((CCTInt*)pcToken)->muiValue;
			}
			return true;
		case CTNT_Short:
			*plliValue = ((CCTShort*)pcToken)->muiValue;
			return true;
		case CTNT_LongLong:
			*plliValue = (int64)((CCTLongLong*)pcToken)->muiValue;
			return true;
		default:
			return false;
		}
	}
	if (pcToken->IsChar())
	{
		*plliValue = (int8)((CCTChar*)pcToken)->mcChar;
		return true;
	}
	if (pcToken->IsBool())
	{
		*plliValue = ((CCTBoolean*)pcToken)->mbBool ? 1 : 0;
		return true;
	}
	if (pcToken->IsUserLiteral())
	{
		return false;
	}
	*plliValue = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A floating point number token's value and type (float, double or long
// double).  False for any other token.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::TokenFloat(CCPPToken* pcToken, double* pfValue, SCPP65Type** ppsType)
{
	if (!pcToken->IsNumber())
	{
		return false;
	}
	switch (((CCTNumber*)pcToken)->meType)
	{
	case CTNT_Float:
		*pfValue = ((CCTFloat*)pcToken)->mfValue;
		*ppsType = mpcTypes->Float(4);
		return true;
	case CTNT_Double:
		*pfValue = ((CCTDouble*)pcToken)->mfValue;
		*ppsType = mpcTypes->Float(8);
		return true;
	case CTNT_LongDouble:
		*pfValue = (double)((CCTLongDouble*)pcToken)->mfValue;
		*ppsType = mpcTypes->LongDouble();
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A call of one of GCC's floating point constant builtins
// (CCPPBuiltins::FloatBuiltinValue): its value and type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::FloatBuiltin(CCPPSyntax* pcExpression, double* pfValue, SCPP65Type** ppsType)
{
	CCPPSyntaxCallExpression*	pcCall;
	CCPPSyntax*					pcCallee;
	CCPPSyntaxName*				pcName;
	int64						lliName;
	bool						bFloat;

	pcCall = (CCPPSyntaxCallExpression*)pcExpression;
	pcCallee = CPPSkipParentheses(pcCall->mpcCallee);
	if (!pcCallee || (pcCallee->GetKind() != CPPS_IdExpression))
	{
		return false;
	}
	pcName = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName;
	if (!pcName || (pcName->macpComponents.NumElements() != 1))
	{
		return false;
	}
	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	if (!mpcUnit->GetBuiltins()->FloatBuiltinValue(lliName, pcCall->macpArguments.NumElements(), pfValue, &bFloat))
	{
		return false;
	}
	*ppsType = bFloat ? &mpcTypes->msFloat : &mpcTypes->msDouble;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The bits of a floating point value of psType (as a 32 bit value for a float).
// A NaN narrowed to a float keeps its sign, its quiet bit and the top of its
// payload, as the host's conversion would quieten a signalling one.
//
//////////////////////////////////////////////////////////////////////////
int64 CCPPConstantFolder::FloatBits(SCPP65Type* psType, double fValue)
{
	float	fSingle;
	uint32	uiBits;
	uint64	ulliBits;

	if (psType->iBytes == 4)
	{
		if (fValue != fValue)
		{
			memcpy(&ulliBits, &fValue, sizeof(uint64));
			uiBits = (uint32)((ulliBits & 0x000FFFFFFFFFFFFFULL) >> 29);
			uiBits = (uint32)((ulliBits >> 32) & 0x80000000) | 0x7F800000 | (uiBits ? uiBits : 1);
			return (int64)(int32)uiBits;
		}
		fSingle = (float)fValue;
		memcpy(&uiBits, &fSingle, sizeof(uint32));
		return (int64)(int32)uiBits;
	}
	memcpy(&ulliBits, &fValue, sizeof(uint64));
	return (int64)ulliBits;
}


//////////////////////////////////////////////////////////////////////////
//
// A constant's value as a floating point number, written to *pfValue: a
// double returned in a 32-bit x86 build comes back in the x87, whose load
// quietens a signalling NaN (numeric_limits' signaling_NaN).
//
//////////////////////////////////////////////////////////////////////////
void SCPPConstant::AsDouble(double* pfValue) const
{
	*pfValue = psFloat ? dValue : (double)lliValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the constant a floating point one of psType with psFrom's value.
//
//////////////////////////////////////////////////////////////////////////
void SCPPConstant::SetFloatOf(SCPP65Type* psType, const SCPPConstant* psFrom)
{
	double	d;

	psFrom->AsDouble(&d);
	SetFloat(psType, d);
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the constant a floating point one of psType (float, double or
// long double), dValue rounded as the type keeps it.  A NaN is kept as it
// is: the host's float would quieten a signalling one, and FloatBits makes
// the float's bits of it.
//
//////////////////////////////////////////////////////////////////////////
void SCPPConstant::SetFloat(SCPP65Type* psType, double d)
{
	psFloat = psType;
	dValue = ((psType->iBytes == 4) && (d == d)) ? (double)(float)d : d;
	lliValue = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the constant an integer one.
//
//////////////////////////////////////////////////////////////////////////
void SCPPConstant::SetInteger(int64 lli)
{
	psFloat = NULL;
	dValue = 0;
	lliValue = lli;
}


//////////////////////////////////////////////////////////////////////////
//
// Constant, without reporting an error when the expression isn't constant
// (most aren't: it is only looking), and without changing whether an
// earlier quiet evaluation failed.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::QuietConstant(CCPPSyntax* pcExpression, int64* plliValue)
{
	bool	bConstant;

	mpcDiagnostics->BeginTrial();
	bConstant = Constant(pcExpression, plliValue);
	mpcDiagnostics->EndTrial();
	return bConstant;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a variable template's instance that is a const or
// constexpr integer (size<long>): its initialiser, worked out with its
// template's parameters its arguments.  False if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPConstantFolder::VariableTemplateValue(CCPPSyntaxIdExpression* pcId, int64* plliValue)
{
	CCPPVariable*					pcVariable;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxInitDeclarator*		pcInit;
	bool							bResult;

	pcVariable = mpcUnit->GetInstantiator()->VariableInstance(pcId->mpcName, pcId);
	if (!pcVariable || !pcVariable->mpsType->IsInteger())
	{
		return false;
	}
	pcInit = mpcUnit->GetInstantiator()->VariableDeclarator(pcVariable);
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	if (!pcSimple->mpcSpecifiers || !(pcSimple->mpcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_CONSTEXPR)) || !pcInit->mpcInitializer)
	{
		return false;
	}
	mpcContext->EnterBindings(pcVariable->mpcBindings);
	bResult = Constant(pcInit->mpcInitializer, plliValue);
	mpcContext->LeaveBindings();
	if (bResult)
	{
		*plliValue = ConstantOfType(pcVariable->mpsType, *plliValue);
	}
	return bResult;
}
