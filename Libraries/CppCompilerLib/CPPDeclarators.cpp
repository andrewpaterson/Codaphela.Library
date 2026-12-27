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
#include "CPPUnit.h"
#include "CPPDeclarators.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeclarators::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeclarators::Kill(void)
{
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a declarator declares.  pcDeclarator may be NULL for the base type.  An
// array without a size gets it from pcInitialiser, and auto is what the initialiser
// makes it (AutoType).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser)
{
	SCPP65Type*	psType;

	if (IsDecltypeAuto(pcSpecifiers))
	{
		psType = pcInitialiser ? DecltypeType(pcInitialiser) : NULL;
		if (!pcInitialiser)
		{
			mpcDiagnostics->Error(pcNode, "decltype(auto) needs an initialiser to take its type from");
		}
		return psType;
	}
	psType = IsAuto(pcSpecifiers) ? AutoType(pcSpecifiers, pcDeclarator, pcNode, pcInitialiser) : GetBaseType(pcSpecifiers, pcNode);
	if (psType && pcSpecifiers && (pcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)))
	{
		//The base type's own qualifiers stay (a typedef of const int).
		psType = mpcUnit->GetTypes()->Qualified(psType, psType->bConst || (pcSpecifiers->muiFlags & CPPDS_CONST), psType->bVolatile || (pcSpecifiers->muiFlags & CPPDS_VOLATILE));
	}
	if (!psType || !pcDeclarator)
	{
		return psType;
	}
	psType = GetDeclaratorType(psType, pcDeclarator, pcNode, pcInitialiser);
	psType = psType ? CompletedArray(psType, pcInitialiser) : NULL;
	if (psType && pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_CONSTEXPR))
	{
		//A constexpr object is const: constexpr int* p is int* const.  A function and a reference are as they are.
		//[dcl.constexpr] 9
		psType = mpcUnit->GetTypes()->Qualified(psType, true, psType->bVolatile);
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// An array of unknown bound (a typedef of one: typedef int A[]; A a = {1,
// 2};) with the bound its initialiser gives it; any other type, or with no
// initialiser, as it is.  [dcl.array] 3
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::CompletedArray(SCPP65Type* psType, CCPPSyntax* pcInitialiser)
{
	SCPP65Type*	psArray;
	int64		lliCount;

	if (!psType->IsArray() || (psType->iCount != 0) || !pcInitialiser)
	{
		return psType;
	}
	lliCount = GetInitialiserCount(mpcUnit->GetTypeChecker()->StringInitialiser(pcInitialiser, psType->psBase), psType->psBase);
	if (lliCount <= 0)
	{
		return psType;
	}
	psArray = mpcUnit->GetTypes()->Array(psType->psBase, (int)lliCount);
	return mpcUnit->GetTypes()->Qualified(psArray, psType->bConst, psType->bVolatile);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declarator is of a declaration that makes no object: an extern
// one, a typedef, or a static data member's in its class.  An array there
// may have no bound, an incomplete type that is completed where the object
// is defined.  [dcl.array] 3, [class.static.data] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::DeclaresNoObject(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntax*	pcDeclaration;
	uint32		uiFlags;

	for (pcDeclaration = pcDeclarator->mpcParent; pcDeclaration && ((pcDeclaration->GetKind() == CPPS_Declarator) || (pcDeclaration->GetKind() == CPPS_InitDeclarator)); pcDeclaration = pcDeclaration->mpcParent)
	{
	}
	if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_SimpleDeclaration) || !((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSpecifiers)
	{
		return false;
	}
	uiFlags = ((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSpecifiers->muiFlags;
	if ((uiFlags & CPPDS_STATIC) && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_ClassSpecifier))
	{
		return true;
	}
	return (uiFlags & (CPPDS_EXTERN | CPPDS_TYPEDEF)) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a parameter, a function's or a template's, is declared with.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetParameterType(CCPPSyntaxParameter* pcParameter)
{
	return GetType(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, pcParameter);
}


//////////////////////////////////////////////////////////////////////////
//
// Applies a declarator to a type: the pointer and reference operators first, then
// the array and function suffixes from the last, then a nested declarator, as in
// int (*pf)(int) (a pointer to a function).  [dcl.meaning]  A parameter's array
// without a size (char* argv[]) is a pointer.  [dcl.fct]  It stops at pcFunction
// if that is given, for the type a function with that suffix returns.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetDeclaratorType(SCPP65Type* psType, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser, CCPPSyntaxFunctionSuffix* pcFunction)
{
	CCPPSyntaxPointerOperator*	pcPointer;
	CCPPSyntax*					pcSuffix;
	CCPPSyntaxArraySuffix*		pcArray;
	CCPPClass*					pcClass;
	size						i;
	int64						lliCount;

	for (i = 0; i < pcDeclarator->NumPointers(); i++)
	{
		pcPointer = pcDeclarator->GetPointer(i);
		if (!CheckPointer(FormOf(psType), pcDeclarator, i, pcNode))
		{
			return NULL;
		}
		switch (pcPointer->meKind)
		{
		case CPPP_Pointer:
			psType = mpcUnit->QualifiedPointer(mpcUnit->GetTypes()->Pointer(psType), pcPointer);
			break;
		case CPPP_Reference:
		case CPPP_RValueReference:
			psType = mpcUnit->GetTypes()->Reference(psType, pcPointer->meKind == CPPP_RValueReference);
			break;
		case CPPP_MemberPointer:
			pcClass = pcPointer->mpcClass ? mpcUnit->GetNames()->GetNameClass(pcPointer->mpcClass, pcNode) : NULL;
			if (!pcClass)
			{
				mpcDiagnostics->Error(pcNode, "The class of a pointer to a member is not supported by the compiler yet");
				return NULL;
			}
			psType = mpcUnit->QualifiedPointer(mpcUnit->GetTypes()->MemberPointer(pcClass, psType), pcPointer);
			break;
		default:
			mpcDiagnostics->Error(pcNode, "This declarator is not supported by the compiler yet");
			return NULL;
		}
	}

	for (i = pcDeclarator->macpSuffixes.NumElements(); i > 0; i--)
	{
		pcSuffix = pcDeclarator->macpSuffixes.GetPtr(i - 1);
		if (pcSuffix == pcFunction)
		{
			return psType;
		}
		if (pcSuffix->GetKind() == CPPS_FunctionSuffix)
		{
			psType = GetFunctionType(psType, (CCPPSyntaxFunctionSuffix*)pcSuffix, pcNode);
			if (!psType)
			{
				return NULL;
			}
			continue;
		}

		pcArray = (CCPPSyntaxArraySuffix*)pcSuffix;
		if (!pcArray->mpcSize && (i == 1) && !pcDeclarator->mpcNested && pcDeclarator->mpcParent && (pcDeclarator->mpcParent->GetKind() == CPPS_Parameter))
		{
			psType = mpcUnit->GetTypes()->Pointer(psType);
			continue;
		}
		if (!pcArray->mpcSize && (i == 1) && !pcDeclarator->mpcNested && !pcInitialiser && ((pcDeclarator->mpcParent && (pcDeclarator->mpcParent->GetKind() == CPPS_TypeId)) || DeclaresNoObject(pcDeclarator)))
		{
			//A<int[]>, extern int a[]; and typedef int A[];: an array of unknown bound, an incomplete type, its count 0.
			//[dcl.array] 3
			lliCount = 0;
		}
		else if (!pcArray->mpcSize)
		{
			lliCount = ((i == 1) && !pcDeclarator->mpcNested) ? GetInitialiserCount(mpcUnit->GetTypeChecker()->StringInitialiser(pcInitialiser, psType), psType) : 0;
			if (lliCount <= 0)
			{
				mpcDiagnostics->Error(pcNode, "An array needs a size or an initialiser");
				return NULL;
			}
		}
		else if (!mpcUnit->GetFolder()->Constant(pcArray->mpcSize, &lliCount))
		{
			mpcUnit->GetFolder()->ConstantError(pcArray->mpcSize, "An array size must be a positive constant");
			return NULL;
		}
		else if (lliCount <= 0)
		{
			mpcDiagnostics->Error(pcArray->mpcSize, "An array size must be a positive constant");
			return NULL;
		}
		if (psType->IsClass() && !mpcUnit->GetClasses()->CompleteClass(psType->pcClass, pcNode))
		{
			return NULL;
		}
		if (pcArray->mpcSize && (i == 1) && !pcDeclarator->mpcNested && psType->IsInteger() && mpcUnit->GetTypeChecker()->IsStringLiteral(mpcUnit->GetTypeChecker()->StringInitialiser(pcInitialiser, psType)) &&
			(GetInitialiserCount(mpcUnit->GetTypeChecker()->StringInitialiser(pcInitialiser, psType), psType) > lliCount + (mpcUnit->IsCSource() ? 1 : 0)))
		{
			//char a[3] = "abc" has no room for the string's end (which C lets go).  [dcl.init.string] 2
			mpcDiagnostics->Error(pcNode, "The string has more characters, with its end, than the array has elements");
			return NULL;
		}
		if (!CheckElement(FormOf(psType), pcNode))
		{
			return NULL;
		}
		psType = mpcUnit->GetTypes()->Array(psType, (int)lliCount);
	}

	if (pcDeclarator->mpcNested)
	{
		return GetDeclaratorType(psType, pcDeclarator->mpcNested, pcNode, pcInitialiser, pcFunction);
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// What a type is, as far as what a declarator may make of it goes.
//
//////////////////////////////////////////////////////////////////////////
ECPPTypeForm CCPPDeclarators::FormOf(SCPP65Type* psType)
{
	if (psType->IsVoid())
	{
		return CPPTF_Void;
	}
	if (psType->IsReference())
	{
		return CPPTF_Reference;
	}
	if (psType->IsArray())
	{
		return CPPTF_Array;
	}
	return psType->IsFunction() ? CPPTF_Function : CPPTF_Object;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function may return a type of the form: not an array or a
// function, which is an error (and false).  [dcl.fct] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::IsReturnable(ECPPTypeForm eReturn, CCPPSyntax* pcNode)
{
	return ((eReturn != CPPTF_Array) && (eReturn != CPPTF_Function)) || mpcDiagnostics->ErrorOnce(pcNode, "A function can't return an array or a function: it returns a pointer or a reference to one");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declarator's pointer or reference uiPointer can be made of a
// type of the form, or an error.  Two references written out, int& & r, are
// wrong: one a typedef or a template's parameter brings is the one
// reference.  [dcl.ptr] 4, [dcl.ref] 1, 5, 6, [dcl.mptr] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::CheckPointer(ECPPTypeForm eForm, CCPPSyntaxDeclarator* pcDeclarator, size uiPointer, CCPPSyntax* pcNode)
{
	ECPPPointer	eKind;
	ECPPPointer	ePrevious;

	eKind = pcDeclarator->GetPointer(uiPointer)->meKind;
	if ((eKind == CPPP_Reference) || (eKind == CPPP_RValueReference))
	{
		ePrevious = (uiPointer > 0) ? pcDeclarator->GetPointer(uiPointer - 1)->meKind : CPPP_Pointer;
		if ((ePrevious == CPPP_Reference) || (ePrevious == CPPP_RValueReference))
		{
			return mpcDiagnostics->ErrorOnce(pcNode, "A reference to a reference can't be declared");
		}
		return (eForm != CPPTF_Void) || mpcDiagnostics->ErrorOnce(pcNode, "A reference to void can't be declared");
	}
	if (eForm == CPPTF_Reference)
	{
		return mpcDiagnostics->ErrorOnce(pcNode, "A pointer to a reference can't be declared");
	}
	return (eKind != CPPP_MemberPointer) || (eForm != CPPTF_Void) || mpcDiagnostics->ErrorOnce(pcNode, "A pointer to a member that is void can't be declared");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an array's elements can be of the form, or an error.
// [dcl.array] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::CheckElement(ECPPTypeForm eElement, CCPPSyntax* pcNode)
{
	return (eElement == CPPTF_Object) || (eElement == CPPTF_Array) || mpcDiagnostics->ErrorOnce(pcNode, "An array's elements can't be void, references or functions");
}


//////////////////////////////////////////////////////////////////////////
//
// The form of the type the specifiers name.  The type itself is worked out,
// saying nothing, only where a name can be of any (a typedef, a template's
// parameter) or decltype gives it.  One that isn't known is an object's.
//
//////////////////////////////////////////////////////////////////////////
ECPPTypeForm CCPPDeclarators::BaseForm(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntax* pcNode)
{
	CCPPSyntaxTypeSpecifier*	pcType;
	CCPPSymbol*					pcSymbol;
	SCPP65Type*					psType;

	pcType = pcSpecifiers ? pcSpecifiers->mpcType : NULL;
	if (!pcType)
	{
		return (pcSpecifiers && (pcSpecifiers->muiTypeKeywords & CPPTK_VOID)) ? CPPTF_Void : CPPTF_Object;
	}
	if (pcType->GetKind() == CPPS_NamedTypeSpecifier)
	{
		pcSymbol = ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName->mpcSymbol;
		if (pcSymbol && ((pcSymbol->meKind == CPPSK_Class) || (pcSymbol->meKind == CPPSK_ClassTemplate) || (pcSymbol->meKind == CPPSK_Enum)))
		{
			return CPPTF_Object;
		}
	}
	else if ((pcType->GetKind() != CPPS_DecltypeSpecifier) || IsDecltypeAuto(pcSpecifiers))
	{
		return CPPTF_Object;
	}
	mpcDiagnostics->BeginSilentTrial();
	psType = GetBaseType(pcSpecifiers, pcNode);
	mpcDiagnostics->EndSilentTrial();
	return psType ? FormOf(psType) : CPPTF_Object;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the type of a declaration that nothing may ask for can be, as
// GetDeclaratorType finds when it is: no pointer to a reference, array of
// references, function that returns an array, and so on, in the type or a
// function's parameters.  An error for one that can't.  Its form is in
// *peForm.  Array bounds aren't worked out, nor classes laid out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::CheckForm(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, ECPPTypeForm* peForm)
{
	CCPPSyntaxNameComponent*	pcLast;
	CCPPSyntax*					pcSuffix;
	size						i;

	*peForm = BaseForm(pcSpecifiers, pcNode);
	pcLast = (pcDeclarator && pcDeclarator->GetName()) ? pcDeclarator->GetName()->GetLast() : NULL;
	if (pcLast && (pcLast->meKind == CPPNC_Conversion) && pcLast->mpcType && !CheckForm(pcLast->mpcType->mpcSpecifiers, pcLast->mpcType->mpcDeclarator, pcNode, peForm))
	{
		//operator int&*(): what it returns is in its name.
		return false;
	}
	for (; pcDeclarator; pcDeclarator = pcDeclarator->mpcNested)
	{
		for (i = 0; i < pcDeclarator->NumPointers(); i++)
		{
			if (!CheckPointer(*peForm, pcDeclarator, i, pcNode))
			{
				return false;
			}
			*peForm = ((pcDeclarator->GetPointer(i)->meKind == CPPP_Reference) || (pcDeclarator->GetPointer(i)->meKind == CPPP_RValueReference)) ? CPPTF_Reference : CPPTF_Object;
		}
		for (i = pcDeclarator->macpSuffixes.NumElements(); i > 0; i--)
		{
			pcSuffix = pcDeclarator->macpSuffixes.GetPtr(i - 1);
			if (!((pcSuffix->GetKind() == CPPS_FunctionSuffix) ? CheckFunctionForm((CCPPSyntaxFunctionSuffix*)pcSuffix, pcNode, peForm) : CheckElement(*peForm, pcNode)))
			{
				return false;
			}
			*peForm = (pcSuffix->GetKind() == CPPS_FunctionSuffix) ? CPPTF_Function : CPPTF_Array;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// CheckForm for a function's parameters and what it returns, *peReturn, but
// for one that says it after them.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::CheckFunctionForm(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntax* pcNode, ECPPTypeForm* peReturn)
{
	CCPPSyntaxParameter*	pcParameter;
	ECPPTypeForm			eParameter;
	size					i;

	if (pcSuffix->mpcTrailingReturn && !CheckForm(pcSuffix->mpcTrailingReturn->mpcSpecifiers, pcSuffix->mpcTrailingReturn->mpcDeclarator, pcNode, peReturn))
	{
		return false;
	}
	for (i = 0; i < pcSuffix->macpParameters.NumElements(); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		if (!CheckForm(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, pcParameter, &eParameter) || ((eParameter == CPPTF_Void) && !IsWholeVoid(pcSuffix, pcParameter)))
		{
			return false;
		}
	}
	return IsReturnable(*peReturn, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter of type void is what one may be: a function's whole
// parameter list, with no name, (void), which is no parameters.  An error
// (and false) if not.  [dcl.fct] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::IsWholeVoid(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntaxParameter* pcParameter)
{
	if ((pcSuffix->macpParameters.NumElements() == 1) && !(pcParameter->mpcDeclarator && pcParameter->mpcDeclarator->GetName()))
	{
		return true;
	}
	return mpcDiagnostics->ErrorOnce(pcParameter, "A parameter can't be void: (void) alone, with no name, is no parameters");
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the function that is declared with the specifiers and the
// declarator, which has its name.  A conversion function returns the type
// its name says, and a constructor, as it has none, void.  NULL after an
// error.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetDeclaredFunctionType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxTypeId*			pcConversion;
	SCPP65Type*					psReturn;

	pcSuffix = pcDeclarator->GetFunctionSuffix();
	pcConversion = (pcDeclarator->GetName()->GetLast()->meKind == CPPNC_Conversion) ? pcDeclarator->GetName()->GetLast()->mpcType : NULL;
	if (!pcSuffix || (!pcConversion && pcSpecifiers && pcSpecifiers->NamesType()))
	{
		return GetType(pcSpecifiers, pcDeclarator, pcDeclarator);
	}
	psReturn = pcConversion ? GetTypeIdType(pcConversion) : &mpcUnit->GetTypes()->msVoid;
	return psReturn ? GetFunctionType(psReturn, pcSuffix, pcDeclarator) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A function type: what it returns and its parameters' types.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetFunctionType(SCPP65Type* psReturn, CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntax* pcNode)
{
	CArrayCPP65Types	apsParameters;
	SCPP65Type*			psType;

	if (!IsReturnable(FormOf(psReturn), pcNode))
	{
		return NULL;
	}
	apsParameters.Init();
	psType = NULL;
	if (GetParameterTypes(pcSuffix, &apsParameters, NULL))
	{
		psType = mpcUnit->GetTypes()->Function(psReturn, &apsParameters, pcSuffix->mbVariadic, pcSuffix->IsConst(), pcSuffix->IsVolatile());
	}
	apsParameters.Kill();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The types of a function's parameters, as its type has them (CCPPFunctionDeclarer::
// ParameterType), and their defaults in papcDefaults, if wanted.
// Args... args, and any pack expansion a parameter is declared with
// (Pair<Count<Ts...>, Ts>... p, or the P... of int (*)(P...)), is a parameter
// for each of its packs' elements.  False after an error.  [temp.variadic] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::GetParameterTypes(CCPPSyntaxFunctionSuffix* pcSuffix, CArrayCPP65Types* papsTypes, CArraySyntax* papcDefaults)
{
	CCPPSyntaxParameter*	pcParameter;
	CArrayCPP65Types		apsDeclared;
	SCPP65Type*				psType;
	size					i;
	size					j;
	bool					bResult;

	bResult = true;
	apsDeclared.Init();
	for (i = 0; bResult && (i < pcSuffix->macpParameters.NumElements()); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		apsDeclared.ReInit();
		bResult = ParameterDeclares(pcParameter, &apsDeclared);
		for (j = 0; bResult && (j < apsDeclared.NumElements()); j++)
		{
			psType = apsDeclared.GetPtr(j);
			if (psType->IsVoid())
			{
				bResult = IsWholeVoid(pcSuffix, pcParameter);
				break;
			}
			papsTypes->Add(mpcUnit->GetFunctionDeclarer()->ParameterType(psType));
			if (papcDefaults)
			{
				papcDefaults->Add(pcParameter->mpcDefault);
			}
		}
	}
	apsDeclared.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a parameter declares, as it is written (an array is one), or
// for a pack expansion, that of each of its packs' elements.  False after
// an error.  [temp.variadic] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::ParameterDeclares(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsTypes)
{
	SCPP65Type*				psType;
	CArrayCPPBindingPtrs	apsPacks;
	CCPPPackElements		cElements;
	size					j;
	size					uiPack;
	bool					bResult;

	apsPacks.Init();
	uiPack = 1;
	mpcUnit->GetPacks()->FindParameterPacks(pcParameter, &apsPacks);
	bResult = (apsPacks.NumElements() == 0) || mpcUnit->GetPacks()->PackExpansionLength(&apsPacks, NULL, pcParameter, &uiPack);
	cElements.Init(&apsPacks);
	for (j = 0; bResult && (j < uiPack); j++)
	{
		if (apsPacks.NumElements() > 0)
		{
			cElements.Enter(j);
		}
		psType = GetParameterType(pcParameter);
		bResult = psType != NULL;
		if (bResult)
		{
			papsTypes->Add(psType);
		}
	}
	cElements.Kill();
	apsPacks.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the bounds a declarator is written with are constants above 0,
// for a type nothing asks for: an error for one that isn't.  What the
// elements are is let be, as a typedef may name an array of a class not
// yet defined.  [dcl.array] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::CheckBounds(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxArraySuffix*	pcArray;
	int64					lliCount;
	size					i;
	bool					bResult;

	bResult = true;
	for (; pcDeclarator; pcDeclarator = pcDeclarator->mpcNested)
	{
		for (i = 0; i < pcDeclarator->macpSuffixes.NumElements(); i++)
		{
			pcArray = (pcDeclarator->macpSuffixes.GetPtr(i)->GetKind() == CPPS_ArraySuffix) ? (CCPPSyntaxArraySuffix*)pcDeclarator->macpSuffixes.GetPtr(i) : NULL;
			if (!pcArray || !pcArray->mpcSize)
			{
				continue;
			}
			if (!mpcUnit->GetFolder()->Constant(pcArray->mpcSize, &lliCount))
			{
				mpcUnit->GetFolder()->ConstantError(pcArray->mpcSize, "An array size must be a positive constant");
				bResult = false;
			}
			else if (lliCount <= 0)
			{
				bResult = mpcDiagnostics->Error(pcArray->mpcSize, "An array size must be a positive constant");
			}
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The number of elements an initialiser gives an array of psElement without
// a size: the elements of a list (its values grouped as the elements take
// them: P a[] = { 1, 2, 3, 4 } is two of a P with two members), or a
// string's characters and its zero.  0 if it gives none.
//
//////////////////////////////////////////////////////////////////////////
int CCPPDeclarators::GetInitialiserCount(CCPPSyntax* pcInitialiser, SCPP65Type* psElement)
{
	CArrayUint8		auiBytes;
	int				iCount;

	if (!pcInitialiser)
	{
		return 0;
	}
	if (pcInitialiser->GetKind() == CPPS_InitializerList)
	{
		return (int)mpcUnit->GetPacks()->ListElements(mpcUnit->GetDesugarings()->BracedFor(mpcUnit->GetTypes()->Array(psElement, 0), pcInitialiser))->NumElements();
	}
	if (mpcUnit->GetTypeChecker()->IsStringLiteral(pcInitialiser))
	{
		auiBytes.Init();
		iCount = mpcUnit->GetStrings()->DecodeString(pcInitialiser, &auiBytes) ? ((int)auiBytes.NumElements() / mpcUnit->GetStrings()->StringElementBytes(pcInitialiser)) + 1 : 0;
		auiBytes.Kill();
		return iCount;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the specifiers are auto: the type is the initialiser's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::IsAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	return pcSpecifiers && !pcSpecifiers->mpcType && (pcSpecifiers->muiTypeKeywords & CPPTK_AUTO);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the specifiers are decltype(auto): the type is the initialiser's
// as decltype has it, a reference where that is one.  [dcl.spec.auto] 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeclarators::IsDecltypeAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	CCPPSyntax*	pcOperand;

	if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_DecltypeSpecifier))
	{
		return false;
	}
	pcOperand = ((CCPPSyntaxDecltypeSpecifier*)pcSpecifiers->mpcType)->mpcOperand;
	return pcOperand && (pcOperand->GetKind() == CPPS_TypeId) && IsAuto(((CCPPSyntaxTypeId*)pcOperand)->mpcSpecifiers);
}


//////////////////////////////////////////////////////////////////////////
//
// The type auto is in the declaration of a variable (pcNode, with its
// declarator and initialiser): what the initialiser makes it, which must
// be the same for each variable the declaration declares.  [dcl.spec.auto] 7
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::AutoType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcFirst;
	SCPP65Type*						psType;
	SCPP65Type*						psFirst;

	psType = DeduceAuto(pcSpecifiers, pcDeclarator, pcInitialiser, pcNode);
	if (!psType || (pcNode->GetKind() != CPPS_InitDeclarator) || !pcNode->mpcParent || (pcNode->mpcParent->GetKind() != CPPS_SimpleDeclaration))
	{
		return psType;
	}
	pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcNode->mpcParent;
	pcFirst = (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(0);
	if (pcFirst != pcNode)
	{
		mpcDiagnostics->BeginQuiet();
		psFirst = DeduceAuto(pcSpecifiers, pcFirst->mpcDeclarator, pcFirst->mpcInitializer, pcFirst);
		mpcDiagnostics->EndQuiet();
		if (psFirst && !psFirst->Same(psType))
		{
			mpcDiagnostics->Error(pcNode, "auto is not the same type for each variable of the declaration");
			return NULL;
		}
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// What auto is for one declarator and its initialiser, as a template's T
// is for a parameter declared so and that argument: auto x = e is e's
// type without its const (an array's or a function's a pointer), auto* p
// what e points to, auto& r what e is, and auto&& r that or, for what has
// a name, a reference to it.  auto l = {1, 2} is a std::initializer_list
// of the list's elements, and auto x{e} auto x = e.  [dcl.spec.auto] 7,
// [temp.deduct.call]
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::DeduceAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcInitialiser, CCPPSyntax* pcNode)
{
	CCPP65Types*	pcTypes;
	SCPP65Type*		psType;
	size			uiPointers;
	ECPPPointer		eLast;

	if (pcInitialiser && (pcInitialiser->GetKind() == CPPS_ParenthesisedInitializer) && (mpcUnit->GetPacks()->ListElements(pcInitialiser)->NumElements() == 1))
	{
		pcInitialiser = mpcUnit->GetPacks()->ListElements(pcInitialiser)->GetPtr(0);
	}
	if (!pcInitialiser || (pcInitialiser->GetKind() == CPPS_ParenthesisedInitializer))
	{
		mpcDiagnostics->Error(pcNode, "auto needs an initialiser to take its type from");
		return NULL;
	}
	if ((pcInitialiser->GetKind() == CPPS_InitializerList) && pcNode && (pcNode->GetKind() == CPPS_InitDeclarator) && (((CCPPSyntaxInitDeclarator*)pcNode)->meInitializer == CPPI_Braces))
	{
		//auto x{e} is auto x = e (as C++17 has it, and MSVC).
		if (mpcUnit->GetPacks()->ListElements(pcInitialiser)->NumElements() != 1)
		{
			mpcDiagnostics->Error(pcNode, "auto x{...} needs one value");
			return NULL;
		}
		pcInitialiser = mpcUnit->GetPacks()->ListElements(pcInitialiser)->GetPtr(0);
	}
	if (pcInitialiser->GetKind() == CPPS_InitializerList)
	{
		//auto l = {1, 2} is a std::initializer_list<int>.  [dcl.spec.auto] 7
		if (pcDeclarator && (pcDeclarator->NumPointers() > 0))
		{
			mpcDiagnostics->Error(pcNode, "auto with a pointer or reference from a list in braces is not supported by the compiler yet");
			return NULL;
		}
		psType = mpcUnit->GetDesugarings()->BracedListType(pcInitialiser, pcNode);
		return psType ? mpcUnit->GetTypes()->Qualified(psType, (pcSpecifiers->muiFlags & CPPDS_CONST) != 0, false) : NULL;
	}

	pcTypes = mpcUnit->GetTypes();
	uiPointers = pcDeclarator ? pcDeclarator->NumPointers() : 0;
	eLast = uiPointers ? pcDeclarator->GetPointer(uiPointers - 1)->meKind : CPPP_Pointer;
	if ((eLast == CPPP_Reference) || (eLast == CPPP_RValueReference))
	{
		psType = mpcUnit->GetTypeChecker()->IsRvalue(pcInitialiser) ? NULL : mpcUnit->GetTypeChecker()->PlaceOf(pcInitialiser);
		if (psType && (eLast == CPPP_RValueReference) && (uiPointers == 1) && !(pcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)))
		{
			//auto&& of what has a name is a reference to it.
			return pcTypes->Reference(psType);
		}
		psType = psType ? psType : mpcUnit->GetTypeChecker()->ValueTypeOf(pcInitialiser);
		uiPointers--;
	}
	else
	{
		psType = mpcUnit->GetTypeChecker()->ValueTypeOf(pcInitialiser);
		if (psType && (psType->IsArray() || psType->IsFunction()))
		{
			psType = pcTypes->Pointer(psType->ElementType());
		}
		else if (psType && psType->IsPointer() && mpcUnit->GetTypeChecker()->IsStringLiteral(CPPSkipParentheses(pcInitialiser)))
		{
			//A string literal's characters are const.
			psType = pcTypes->Pointer(pcTypes->Qualified(psType->psBase, true, false));
		}
		psType = psType ? psType->Unqualified() : NULL;
	}
	if (!psType)
	{
		mpcUnit->GetTypeChecker()->ReportTypeOf(pcInitialiser);
		return NULL;
	}
	for (; uiPointers > 0; uiPointers--)
	{
		if ((pcDeclarator->GetPointer(uiPointers - 1)->meKind != CPPP_Pointer) || !psType->IsPointer())
		{
			mpcDiagnostics->Error(pcNode, "The initialiser is not what the declarator makes of auto");
			return NULL;
		}
		psType = psType->psBase;
	}

	//const auto takes the type without the const it has.
	return pcTypes->Qualified(psType, psType->bConst && !(pcSpecifiers->muiFlags & CPPDS_CONST), psType->bVolatile && !(pcSpecifiers->muiFlags & CPPDS_VOLATILE));
}


//////////////////////////////////////////////////////////////////////////
//
// __underlying_type(Enum): the integer type the enum's values are, its
// fixed one (enum E : short) or the one the compiler gave it.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::UnderlyingType(CCPPSyntax* pcOperand, CCPPSyntax* pcNode)
{
	SCPP65Type*	psType;

	psType = (pcOperand && (pcOperand->GetKind() == CPPS_TypeId)) ? GetTypeIdType((CCPPSyntaxTypeId*)pcOperand) : NULL;
	if (!psType || !psType->pcEnum)
	{
		if (psType)
		{
			mpcDiagnostics->Error(pcNode, "__underlying_type is of an enum");
		}
		return NULL;
	}
	return psType->eInteger ? mpcUnit->GetTypes()->IntegerOfKind(psType->eInteger) : mpcUnit->GetTypes()->Integer(psType->iBytes, psType->bSigned);
}


//////////////////////////////////////////////////////////////////////////
//
// decltype(operand).  A name, or a member of an object, with no
// parentheses round it is the type the thing it names was declared with
// (EntityType).  Any other expression is its type: a reference to it if
// the expression is an lvalue (so decltype((a)) is int& where decltype(a)
// is int), an rvalue reference if it is an xvalue, and for a prvalue the
// type alone, which has no const unless it is a class's.  Nothing is
// worked out.  [dcl.type.simple] 4, [expr] 6
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::DecltypeType(CCPPSyntax* pcOperand)
{
	SCPP65Type*		psType;

	//The operand isn't evaluated.
	mpcUnit->GetContext()->EnterUnevaluated();
	psType = OperandType(pcOperand);
	mpcUnit->GetContext()->LeaveUnevaluated();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// What DecltypeType gives.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::OperandType(CCPPSyntax* pcOperand)
{
	SCPP65Type*		psType;
	SCPP65Type*		psPlace;

	if (pcOperand->GetKind() == CPPS_TypeId)
	{
		//__typeof__(type).
		return GetTypeIdType((CCPPSyntaxTypeId*)pcOperand);
	}
	psType = EntityType(pcOperand);
	if (psType)
	{
		return psType;
	}

	psType = mpcUnit->GetTypeChecker()->DeclaredTypeOf(pcOperand);
	if (!psType)
	{
		if (mpcUnit->GetContext()->GetSubstitution())
		{
			//The template can't take the arguments, which is no error yet.  [temp.deduct] 8
			mpcUnit->GetTypeChecker()->RepeatTypeOf(pcOperand);
		}
		else
		{
			mpcUnit->GetTypeChecker()->ReportTypeOf(pcOperand);
		}
		return NULL;
	}
	if (psType->IsReference())
	{
		//A call or a cast that gives a reference.
		return psType;
	}
	psPlace = mpcUnit->GetTypeChecker()->PlaceOf(pcOperand);
	if (psPlace && !mpcUnit->GetTypeChecker()->IsRvalue(pcOperand))
	{
		return mpcUnit->GetTypes()->Reference(psPlace);
	}
	if (psPlace && (CPPSkipParentheses(pcOperand)->GetKind() == CPPS_MemberExpression))
	{
		//Make().m: a field of an object that is going, an xvalue.
		return mpcUnit->GetTypes()->Reference(psPlace, true);
	}
	psType = mpcUnit->GetTypeChecker()->ValueTypeOf(pcOperand);
	return (psType && !psType->IsClass()) ? psType->Unqualified() : psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The type the thing a name, or the member of object.member, names was
// declared with: a variable's, a field's (a reference field's is the
// reference, and a const object's field isn't const for that), a function's,
// and for what a lambda captured the variable's own.  NULL if the operand
// isn't a name or a member alone, or names none of them.
// [dcl.type.simple] 4
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::EntityType(CCPPSyntax* pcOperand)
{
	CCPPBoundName	cBound;
	SCPP65Type*		psType;

	cBound.meWhat = CPPBN_Nothing;
	if (pcOperand->GetKind() == CPPS_IdExpression)
	{
		psType = mpcUnit->GetTypeChecker()->QualifiedFieldType(pcOperand);
		if (psType)
		{
			return psType;
		}
		if (pcOperand->NamesFunction())
		{
			psType = mpcUnit->GetTypeChecker()->TypeOf(pcOperand);
			return (psType && psType->IsPointer()) ? psType->psBase : NULL;
		}
		mpcUnit->GetBinder()->BindName((CCPPSyntaxIdExpression*)pcOperand, &cBound);
	}
	else if ((pcOperand->GetKind() == CPPS_MemberExpression) && mpcUnit->GetBinder()->NamesStaticFunction((CCPPSyntaxMemberExpression*)pcOperand))
	{
		cBound.meWhat = CPPBN_Function;
	}
	else if ((pcOperand->GetKind() != CPPS_MemberExpression) || !mpcUnit->GetBinder()->BindMemberOf((CCPPSyntaxMemberExpression*)pcOperand, &cBound))
	{
		return NULL;
	}

	switch (cBound.meWhat)
	{
	case CPPBN_Variable:
		return cBound.mpcVariable->mpsType;
	case CPPBN_Function:
		//T::k, which the arguments make a function: the parser didn't know it for one.  Or object.k.
		psType = mpcUnit->GetTypeChecker()->TypeOf(pcOperand);
		return (psType && psType->IsPointer()) ? psType->psBase : NULL;
	case CPPBN_EnclosingConstant:
		//A constant of the function a lambda is in, which the lambda doesn't capture.
		return mpcUnit->GetClosures()->EnclosingConstantObjectType(cBound.mpcSymbol);
	case CPPBN_Field:
		return cBound.mpsField->psType;
	case CPPBN_Capture:
		//The closure's field is the variable's copy, or a reference to it.
		return cBound.mpsCapture->bReference ? cBound.mpsField->psType->WithoutReference() : cBound.mpsField->psType;
	default:
		//A field named in another member's declaration, decltype(x) u;, or a parameter named in a later parameter's
		//type, before the function has its variables: decltype(c)*.
		psType = mpcUnit->GetTypeChecker()->NamedFieldType(pcOperand);
		return (!psType && (pcOperand->GetKind() == CPPS_IdExpression)) ? mpcUnit->GetTypeChecker()->DeclaredParameterType((CCPPSyntaxIdExpression*)pcOperand) : psType;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type that a (possibly qualified) name of an alias template with its
// arguments is: the alias template's that a template template parameter of
// the name is bound to (psParameter), or the name's own.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::AliasTemplateType(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, SCPPBinding* psParameter)
{
	CCPPSymbol*	pcMember;
	CCPPClass*	pcClass;
	CCPPClass*	pcDeclaring;

	if (psParameter)
	{
		return AliasArgumentsType(pcName->GetLast(), psParameter->pcAlias, psParameter->AliasBindings(), pcNode);
	}
	if (pcName->macpComponents.NumElements() < 2)
	{
		return AliasArgumentsType(pcName->GetLast(), pcName->mpcSymbol, mpcUnit->GetNames()->MemberBindings(pcName->mpcSymbol, pcName), pcNode);
	}

	//A<char>::Q<int> is the Q of A<char>, a specialisation's own if it is one, and sees its arguments.  [temp.mem] 1,
	//[temp.class.spec.mfunc] 1
	pcClass = mpcUnit->GetNames()->QualifyingClass(pcName, pcNode);
	pcMember = pcClass ? pcClass->FindMemberSymbol(pcName->mpcSymbol->mlliName, CPPSK_AliasTemplate, &pcDeclaring) : NULL;
	return AliasArgumentsType(pcName->GetLast(), pcMember ? pcMember : pcName->mpcSymbol, pcMember ? pcDeclaring->mpcBindings : NULL, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Name<arguments> where Name is template<...> using Name = type: the type,
// with the template's parameters the arguments, and pcOuter those of the
// class instance it is a member of (NULL if of none).  An alias template
// has no instances of its own: it is the type each time.  [temp.alias] 2
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::AliasArgumentsType(CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcAliasSymbol, CCPPTemplateArguments* pcOuter, CCPPSyntax* pcNode)
{
	CCPPSyntaxAliasDeclaration*	pcAlias;
	CCPPTemplateArguments*		pcBindings;
	SCPP65Type*					psType;
	CChars						szArguments;

	pcAlias = (CCPPSyntaxAliasDeclaration*)pcAliasSymbol->mpcDeclaration;
	if (!pcAlias || (pcAlias->GetKind() != CPPS_AliasDeclaration) || !pcAlias->mpcParent || (pcAlias->mpcParent->GetKind() != CPPS_TemplateDeclaration))
	{
		mpcDiagnostics->Error(pcNode, "This type is not supported by the compiler yet");
		return NULL;
	}
	szArguments.Init();
	pcBindings = mpcUnit->GetArgumentBinder()->BindArguments((CCPPSyntaxTemplateDeclaration*)pcAlias->mpcParent, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcNode);
	szArguments.Kill();
	if (!pcBindings)
	{
		return NULL;
	}
	pcBindings->mpcOuter = pcOuter ? pcOuter : pcBindings->mpcOuter;
	mpcUnit->GetContext()->EnterBindings(pcBindings);
	psType = GetTypeIdType(pcAlias->mpcType);
	mpcUnit->GetContext()->LeaveBindings();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the enum pcSymbol that pcName names.  A member of a class
// template's instance named through it (S<long>::E) is that instance's, so
// it is worked out with the instance's bindings, as a member typedef is.
// [temp.inst] 1
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::NamedEnumType(CCPPSyntaxName* pcName, CCPPSymbol* pcSymbol, CCPPSyntax* pcNode)
{
	CCPPSymbol*		pcMember;
	CCPPClass*		pcMemberClass;
	SCPP65Type*		psType;

	if (CCPPEnums::IsOutsideTemplates(pcSymbol->mpcDeclaration))
	{
		return mpcUnit->GetEnums()->EnumType(pcSymbol, NULL);
	}
	pcMemberClass = NULL;
	pcMember = mpcUnit->GetNames()->QualifiedMember(pcName, CPPSK_Enum, pcNode, &pcMemberClass);
	if (!pcMember || !pcMemberClass || !pcMemberClass->mpcBindings)
	{
		return mpcUnit->GetEnums()->EnumType(pcMember ? pcMember : pcSymbol, NULL);
	}
	mpcUnit->GetContext()->EnterBindings(pcMemberClass->mpcBindings);
	psType = mpcUnit->GetEnums()->EnumType(pcMember, NULL);
	mpcUnit->GetContext()->LeaveBindings();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a name is: a typedef's, an enum, a class, a template's instance or
// what a template's parameter is bound to.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::NamedType(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSymbol*		pcMember;
	CCPPClass*		pcMemberClass;
	SCPP65Type*		psMemberType;
	CCPPClass*		pcClass;
	SCPPBinding*	psBinding;
	size			uiRefused;

	if (!mpcUnit->GetNames()->CheckSpecialisationMember(pcName, pcNode))
	{
		return NULL;
	}
	uiRefused = mpcUnit->GetArgumentBinder()->NumRefusedArguments();
	pcMember = mpcUnit->GetNames()->QualifiedMember(pcName, CPPSK_Typedef, pcNode, &pcMemberClass);
	if (!pcMember && (mpcUnit->GetArgumentBinder()->NumRefusedArguments() != uiRefused) && !mpcUnit->GetNames()->QualifyingClass(pcName, pcNode))
	{
		//typename V<typename T::type>::type, T with no type: there is no such V, whatever its type would be.  [temp.deduct] 8
		mpcDiagnostics->Error(pcNode, "What qualifies the name is no instance: its template can't have these arguments");
		return NULL;
	}
	if (!mpcUnit->GetBinder()->CheckTypeName(pcMember ? pcMember : pcName->mpcSymbol, pcName) && mpcUnit->GetContext()->GetSubstitution())
	{
		//The template can't take these arguments.  [temp.deduct] 8
		return NULL;
	}
	mpcUnit->GetAttributes()->WarnDeprecatedSymbol(pcMember ? pcMember : pcName->mpcSymbol, pcName);
	if (!pcMember && !mpcUnit->GetNames()->CheckBaseMemberName(pcName, pcNode))
	{
		return NULL;
	}
	if (pcMember)
	{
		mpcUnit->GetContext()->EnterBindings(pcMemberClass->mpcBindings);
		psMemberType = GetSymbolType(pcMember, pcNode);
		mpcUnit->GetContext()->LeaveBindings();
		return psMemberType;
	}
	if (pcName->mpcSymbol)
	{
		switch (pcName->mpcSymbol->meKind)
		{
		case CPPSK_Enum:
			return NamedEnumType(pcName, pcName->mpcSymbol, pcNode);
		case CPPSK_Typedef:
			return GetSymbolType(pcName->mpcSymbol, pcNode);
		case CPPSK_AliasTemplate:
			return AliasTemplateType(pcName, pcNode);
		case CPPSK_TypeParameter:
			psBinding = mpcUnit->GetContext()->FindBinding(pcName->mpcSymbol);
			if (!psBinding || !psBinding->psType)
			{
				mpcDiagnostics->Error(pcNode, "A template parameter used outside an instantiation");
				return NULL;
			}
			return psBinding->psType;
		case CPPSK_TemplateTemplateParameter:
			psBinding = mpcUnit->GetContext()->FindBinding(pcName->mpcSymbol);
			if (psBinding && psBinding->pcAlias)
			{
				return AliasTemplateType(pcName, pcNode, psBinding);
			}
			pcClass = mpcUnit->GetNames()->GetNameClass(pcName, pcNode);
			return pcClass ? pcClass->mpsType : NULL;
		case CPPSK_Class:
		case CPPSK_ClassTemplate:
			pcClass = mpcUnit->GetNames()->GetNameClass(pcName, pcNode);
			return pcClass ? pcClass->mpsType : NULL;
		case CPPSK_BuiltinType:
			if (mpcUnit->GetSemanticPass())
			{
				//Only checking: the host's __builtin_va_list, a char* as MSVC's va_list is.
				return mpcUnit->GetTypes()->Pointer(&mpcUnit->GetTypes()->msChar);
			}
			break;
		default:
			break;
		}
	}
	else
	{
		//typename C::template In<long>, C bound to a class, or typename C::E, an enum.
		pcClass = mpcUnit->GetNames()->QualifiedClass(pcName, pcNode);
		if (pcClass)
		{
			return pcClass->mpsType;
		}
		pcMember = mpcUnit->GetNames()->QualifiedMember(pcName, CPPSK_Enum, pcNode, &pcMemberClass);
		if (pcMember)
		{
			return NamedEnumType(pcName, pcMember, pcNode);
		}
	}
	if (pcName->GetQualifier())
	{
		//typename T::Missing with T int: no class with a member type of the name.  [temp.res] 3, [temp.inst] 1
		mpcDiagnostics->Error(pcNode, "What qualifies the name is no class with a member type of that name");
		return NULL;
	}
	if (!pcName->mpcSymbol)
	{
		//A class's member type is named through the class outside it (S::I).  [basic.lookup.unqual] 1
		mpcDiagnostics->Error(pcNode, "The type's name isn't declared where it is used");
		return NULL;
	}
	mpcDiagnostics->Error(pcNode, "This type is not supported by the compiler yet");
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type the specifiers name.  long is 4 bytes, as on Windows.  char is signed.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetBaseType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntax* pcNode)
{
	uint32								uiKeywords;
	bool								bSigned;
	CCPPSyntaxTypeSpecifier*			pcType;
	CCPPSyntaxClassSpecifier*			pcClassSpecifier;
	CCPPSyntaxElaboratedTypeSpecifier*	pcElaborated;
	CCPPSymbol*							pcSymbol;
	CCPPClass*							pcClass;

	if (!pcSpecifiers)
	{
		return &mpcUnit->GetTypes()->msInt;
	}

	pcType = pcSpecifiers->mpcType;
	if (pcType)
	{
		if (pcType->GetKind() == CPPS_DecltypeSpecifier)
		{
			if (((CCPPSyntaxDecltypeSpecifier*)pcType)->mbUnderlyingType)
			{
				return UnderlyingType(((CCPPSyntaxDecltypeSpecifier*)pcType)->mpcOperand, pcNode);
			}
			return DecltypeType(((CCPPSyntaxDecltypeSpecifier*)pcType)->mpcOperand);
		}
		if (pcType->GetKind() == CPPS_EnumSpecifier)
		{
			return mpcUnit->GetEnums()->EnumType(((CCPPSyntaxEnumSpecifier*)pcType)->mpcSymbol, (CCPPSyntaxEnumSpecifier*)pcType);
		}
		if (pcType->GetKind() == CPPS_ClassSpecifier)
		{
			//The class is laid out when it is first needed whole.
			pcClassSpecifier = (CCPPSyntaxClassSpecifier*)pcType;
			pcClass = pcClassSpecifier->mpcSymbol ? mpcUnit->GetClasses()->DefinedClass(pcClassSpecifier, pcNode) : mpcUnit->GetClasses()->GetUnnamedClass(pcClassSpecifier);
			return pcClass->mpsType;
		}
		if (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier)
		{
			pcElaborated = (CCPPSyntaxElaboratedTypeSpecifier*)pcType;
			if (pcElaborated->meKey == CT_enum)
			{
				pcSymbol = pcElaborated->mpcName->mpcSymbol;
				return (pcSymbol && (pcSymbol->meKind == CPPSK_Enum)) ? NamedEnumType(pcElaborated->mpcName, pcSymbol, pcNode) : &mpcUnit->GetTypes()->msInt;
			}
			//struct timsort names the class even when a function timsort was declared first.
			pcSymbol = pcElaborated->mpcName->mpcSymbol;
			while (pcSymbol && (pcSymbol->meKind != CPPSK_Class) && (pcSymbol->meKind != CPPSK_ClassTemplate))
			{
				pcSymbol = pcSymbol->mpcNext;
			}
			if (!pcSymbol && pcElaborated->mpcName->mpcSymbol && (pcElaborated->mpcName->mpcSymbol->meKind == CPPSK_Enum))
			{
				//struct E of an enum E.  [dcl.type.elab] 3
				mpcDiagnostics->Error(pcNode, "The name is an enum's: struct, class and union name a class");
				return NULL;
			}
			pcClass = mpcUnit->GetNames()->GetComponentClass(pcElaborated->mpcName->GetLast(), pcSymbol ? pcSymbol : pcElaborated->mpcName->mpcSymbol, pcNode);
			if (pcClass)
			{
				return pcClass->mpsType;
			}
		}
		else if (pcType->GetKind() == CPPS_NamedTypeSpecifier)
		{
			return NamedType(((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName, pcNode);
		}
		mpcDiagnostics->Error(pcNode, "This type is not supported by the compiler yet");
		return NULL;
	}

	//long double is double, as MSVC.
	uiKeywords = pcSpecifiers->muiTypeKeywords;
	bSigned = (uiKeywords & CPPTK_UNSIGNED) == 0;
	if (uiKeywords & CPPTK_FLOAT)
	{
		return mpcUnit->GetTypes()->Float(4);
	}
	if (uiKeywords & CPPTK_DOUBLE)
	{
		return (pcSpecifiers->miLongs >= 1) ? mpcUnit->GetTypes()->LongDouble() : mpcUnit->GetTypes()->Float(8);
	}
	if ((pcSpecifiers->miLongs >= 2) || (uiKeywords & CPPTK_INT64))
	{
		return mpcUnit->GetTypes()->Integer(8, bSigned);
	}
	if (uiKeywords & CPPTK_AUTO)
	{
		mpcDiagnostics->Error(pcSpecifiers, "auto can only be the type of a variable with an initialiser");
		return NULL;
	}
	if (uiKeywords & CPPTK_VOID)
	{
		return &mpcUnit->GetTypes()->msVoid;
	}
	if (uiKeywords & CPPTK_BOOL)
	{
		return &mpcUnit->GetTypes()->msBool;
	}
	//Each a type of its own, though as wide as another.  [basic.fundamental]
	if (uiKeywords & (CPPTK_CHAR | CPPTK_INT8))
	{
		//char, signed char and unsigned char are three types (char is signed here).  MSVC's __int8 is char.
		return !bSigned ? &mpcUnit->GetTypes()->msUnsignedChar : ((uiKeywords & CPPTK_SIGNED) ? &mpcUnit->GetTypes()->msSignedChar : &mpcUnit->GetTypes()->msChar);
	}
	if (uiKeywords & CPPTK_WCHAR_T)
	{
		return &mpcUnit->GetTypes()->msWChar;
	}
	if (uiKeywords & CPPTK_CHAR16_T)
	{
		return &mpcUnit->GetTypes()->msChar16;
	}
	if (uiKeywords & CPPTK_CHAR32_T)
	{
		return &mpcUnit->GetTypes()->msChar32;
	}
	if (uiKeywords & (CPPTK_SHORT | CPPTK_INT16))
	{
		return bSigned ? &mpcUnit->GetTypes()->msShort : &mpcUnit->GetTypes()->msUnsignedShort;
	}
	if (uiKeywords & CPPTK_INT32)
	{
		//MSVC's __int32: int where int is 4 bytes, else long.
		return mpcUnit->GetTypes()->Integer(4, bSigned);
	}
	if (pcSpecifiers->miLongs == 1)
	{
		return mpcUnit->GetTypes()->Long(bSigned);
	}
	if (uiKeywords & (CPPTK_INT | CPPTK_SIGNED | CPPTK_UNSIGNED))
	{
		return bSigned ? &mpcUnit->GetTypes()->msInt : &mpcUnit->GetTypes()->msUnsignedInt;
	}
	mpcDiagnostics->Error(pcNode, "This type is not supported by the compiler yet");
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetTypeIdType(CCPPSyntaxTypeId* pcTypeId)
{
	return GetType(pcTypeId->mpcSpecifiers, pcTypeId->mpcDeclarator, pcTypeId);
}


//////////////////////////////////////////////////////////////////////////
//
// The type a typedef, variable or parameter symbol was declared with.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeclarators::GetSymbolType(CCPPSymbol* pcSymbol, CCPPSyntax* pcNode)
{
	CCPPSyntax*					pcDeclaration;
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxParameter*		pcParameter;

	pcDeclaration = pcSymbol->mpcDeclaration;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator) && ((CCPPSyntaxInitDeclarator*)pcDeclaration)->GetDeclaration())
	{
		pcInit = (CCPPSyntaxInitDeclarator*)pcDeclaration;
		return GetType(pcInit->GetDeclaration()->mpcSpecifiers, pcInit->mpcDeclarator, pcNode, pcInit->mpcInitializer);
	}
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Parameter))
	{
		pcParameter = (CCPPSyntaxParameter*)pcDeclaration;
		return GetType(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, pcNode);
	}
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_AliasDeclaration))
	{
		return GetTypeIdType(((CCPPSyntaxAliasDeclaration*)pcDeclaration)->mpcType);
	}
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_UsingDeclaration))
	{
		//using typename D<T>::type;, D<T> known only in the instance.  [namespace.udecl] 20
		return NamedType(((CCPPSyntaxUsingDeclaration*)pcDeclaration)->mpcName, pcNode);
	}
	mpcDiagnostics->Error(pcNode, "This declaration is not supported by the compiler yet");
	return NULL;
}

