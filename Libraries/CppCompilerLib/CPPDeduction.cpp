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
#include "CPPDeduction.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// Nothing is deduced yet for any of the template's parameters.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::Init(CCPPUnit* pcUnit, CCPPTemplate* pcTemplate)
{
	size	i;

	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcTemplate = pcTemplate;
	mapsDeduced.Init();
	masDeduced.Init();
	masPacks.Init();
	mbConflict = false;
	for (i = 0; i < pcTemplate->mpcDeclaration->macpParameters.NumElements(); i++)
	{
		mapsDeduced.Add(NULL);
		masDeduced.Add()->Set(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::Kill(void)
{
	masPacks.Kill();
	masDeduced.Kill();
	mapsDeduced.Kill();
	mpcTemplate = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces the function template's arguments from a call's, whose types are
// papsArguments (and papcArguments the expressions, or NULL: a forwarding
// reference takes an lvalue's type as a reference).  [temp.deduct.call]
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::Deduce(CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;

	pcSuffix = mpcTemplate->FunctionDeclarator() ? mpcTemplate->FunctionDeclarator()->GetFunctionSuffix() : NULL;
	DeduceParameters(pcSuffix, papsArguments, papcArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces a conversion function template's parameter from the type it is
// to convert to: operator T() to long has T long, operator T*() to char*
// T char.  Converting to what isn't a reference, the type is taken without
// its reference and its own const.  [temp.deduct.conv]
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceConversion(CCPPSyntaxTypeId* pcType, SCPP65Type* psTo)
{
	DeduceResult(pcType->mpcSpecifiers, pcType->mpcDeclarator, psTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces from the type a function that is declared as an instance of the
// template returns: template<> int g(); of template<class T> T g();.
// [temp.deduct.decl] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceReturned(SCPP65Type* psFunction)
{
	CCPPSyntaxNameComponent*	pcComponent;

	pcComponent = mpcTemplate->FunctionDeclarator()->GetName()->GetLast();
	if (pcComponent->meKind == CPPNC_Conversion)
	{
		DeduceConversion(pcComponent->mpcType, psFunction->psBase);
		return;
	}
	DeduceResult(mpcTemplate->FunctionSpecifiers(), mpcTemplate->FunctionDeclarator(), psFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces from psTo, the type of what the specifiers and the declarator
// declare: a conversion's type, or a function's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceResult(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psTo)
{
	CCPPSyntaxTypeSpecifier*	pcSpecifier;
	CCPPSyntaxNameComponent*	pcComponent;
	SCPP65Type*					psType;
	ECPPPointer					eOuter;

	pcSpecifier = pcSpecifiers ? pcSpecifiers->mpcType : NULL;
	if (!pcSpecifier || (pcSpecifier->GetKind() != CPPS_NamedTypeSpecifier))
	{
		return;
	}
	pcComponent = ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifier)->mpcName->GetLast();

	eOuter = (pcDeclarator && (pcDeclarator->NumPointers() > 0)) ? pcDeclarator->GetPointer(pcDeclarator->NumPointers() - 1)->meKind : CPPP_Pointer;
	psType = ((eOuter == CPPP_Reference) || (eOuter == CPPP_RValueReference)) ? psTo : psTo->WithoutReference()->Unqualified();
	psType = pcDeclarator ? StripDeclarator(pcDeclarator, psType) : psType;
	if (!psType)
	{
		return;
	}
	if (pcComponent->mbTemplateArguments)
	{
		DeduceFromInstance(pcComponent, psType);
		return;
	}
	DeduceType(((CCPPSyntaxNamedTypeSpecifier*)pcSpecifier)->mpcName->mpcSymbol, WithoutQualifiersOf(pcSpecifiers, psType));
}


//////////////////////////////////////////////////////////////////////////
//
// The template's type parameter of the symbol, if it has one that isn't
// deduced yet, is the type.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceType(CCPPSymbol* pcSymbol, SCPP65Type* psType)
{
	CCPPSyntax*	pcParameter;
	size		j;

	for (j = 0; j < mpcTemplate->mpcDeclaration->macpParameters.NumElements(); j++)
	{
		pcParameter = mpcTemplate->mpcDeclaration->macpParameters.GetPtr(j);
		if ((pcParameter->GetKind() == CPPS_TypeParameter) && (((CCPPSyntaxTypeParameter*)pcParameter)->mpcSymbol == pcSymbol))
		{
			if (!mapsDeduced.GetPtr(j))
			{
				mapsDeduced.SetPtr(j, psType);
			}
			else if (psType && IsConflict(psType, mapsDeduced.GetPtr(j)))
			{
				//One parameter deduced as two types: no deduction.  [temp.deduct.type] 2
				mbConflict = true;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template's non-type parameter of the symbol, if it has one that
// isn't deduced yet, is the value.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceValue(CCPPSymbol* pcSymbol, SCPPTemplateValue* psValue)
{
	CCPPSyntax*	pcParameter;
	size		j;

	for (j = 0; j < mpcTemplate->mpcDeclaration->macpParameters.NumElements(); j++)
	{
		pcParameter = mpcTemplate->mpcDeclaration->macpParameters.GetPtr(j);
		if ((pcParameter->GetKind() == CPPS_Parameter) && (((CCPPSyntaxParameter*)pcParameter)->mpcSymbol == pcSymbol) && !mapsDeduced.GetPtr(j))
		{
			mapsDeduced.SetPtr(j, &mpcUnit->GetTypes()->msInt);
			*masDeduced.Get(j) = *psValue;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template's template template parameter of the symbol is the template:
// the one it was deduced as before, if it was.  [temp.deduct.type] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceTemplate(CCPPSymbol* pcSymbol, SCPPTemplateValue* psTemplate)
{
	size	j;

	for (j = 0; pcSymbol && (j < mpcTemplate->mpcDeclaration->macpParameters.NumElements()); j++)
	{
		if ((mpcTemplate->mpcDeclaration->ParameterSymbol(j) != pcSymbol) || !mpcUnit->GetInstantiator()->ParameterTemplate(mpcTemplate->mpcDeclaration->macpParameters.GetPtr(j)))
		{
			continue;
		}
		mbConflict |= mapsDeduced.GetPtr(j) && !masDeduced.Get(j)->Same(psTemplate);
		mapsDeduced.SetPtr(j, &mpcUnit->GetTypes()->msInt);
		*masDeduced.Get(j) = *psTemplate;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for the class template that pcInstance is an instance of.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceTemplateOf(CCPPSymbol* pcSymbol, CCPPClass* pcInstance)
{
	SCPPBinding			sTemplate;
	SCPPTemplateValue	sValue;

	sTemplate.SetTemplate(NULL);
	sTemplate.pcTemplate = pcInstance->mpcTemplate->mpcPrimary;
	mpcUnit->GetTemplateEntities()->Template(&sTemplate, &sValue);
	DeduceTemplate(pcSymbol, &sValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the template's parameter uiParameter is a type, or a pack of them.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::IsTypeOnly(size uiParameter)
{
	CCPPSyntax*	pcParameter;

	pcParameter = mpcTemplate->mpcDeclaration->macpParameters.GetPtr(uiParameter);
	return (pcParameter->GetKind() == CPPS_TypeParameter) && !((CCPPSyntaxTypeParameter*)pcParameter)->mpcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces from each of a function suffix's parameters that has an argument
// type in papsArguments, until a parameter pack takes the rest.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceParameters(CCPPSyntaxFunctionSuffix* pcSuffix, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments)
{
	CCPPSyntaxParameter*	pcParameter;
	size					i;
	size					uiArgument;
	size					uiKnown;

	uiArgument = 0;
	for (i = 0; pcSuffix && (i < pcSuffix->macpParameters.NumElements()) && (uiArgument < papsArguments->NumElements()); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		if (!pcParameter->mpcDeclarator || !pcParameter->mpcDeclarator->IsPack())
		{
			DeduceParameter(pcParameter, papsArguments, papcArguments, uiArgument);
			uiArgument++;
		}
		else if (KnownPackSize(pcParameter, &uiKnown))
		{
			//A... a of the class's pack A, known already: as many arguments as A has, none deduced from.
			//[temp.deduct.call] 1
			uiArgument += uiKnown;
		}
		else
		{
			//Only the last is deduced from.  [temp.deduct.call] 1
			if (i + 1 == pcSuffix->macpParameters.NumElements())
			{
				DeduceElements(pcParameter, papsArguments, papcArguments, uiArgument);
			}
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter is a pack expansion of a pack that isn't the
// template's own, but bound already (the pack of the class a member
// template is in), and how many it expands to.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::KnownPackSize(CCPPSyntaxParameter* pcParameter, size* puiSize)
{
	CCPPTemplateArguments*	pcOuter;
	CArraySize				auiPacks;
	bool					bKnown;

	auiPacks.Init();
	mpcUnit->GetPacks()->FindTemplatePacks(pcParameter, mpcTemplate->mpcDeclaration, &auiPacks);
	bKnown = auiPacks.NumElements() == 0;
	auiPacks.Kill();
	if (!bKnown)
	{
		return false;
	}
	//A member template's class's pack is in its class's bindings, which deduction may be made outside of.
	pcOuter = (mpcTemplate->ClassAround() && mpcTemplate->ClassAround()->mpcBindings) ? mpcUnit->GetInstantiator()->MemberTemplateClassBindings(mpcTemplate) : NULL;
	if (pcOuter)
	{
		mpcUnit->GetContext()->EnterBindings(pcOuter);
	}
	bKnown = mpcUnit->GetPacks()->ParameterPackSize(pcParameter, puiSize);
	if (pcOuter)
	{
		mpcUnit->GetContext()->LeaveBindings();
	}
	return bKnown;
}


//////////////////////////////////////////////////////////////////////////
//
// A function parameter pack, the last parameter: each argument from
// uiFirst on is deduced from by itself, by the pack's pattern (Args*,
// Box<Args>, or Args alone), and gives an element of each of the packs
// the pattern names.  [temp.deduct.call] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceElements(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments, size uiFirst)
{
	CArrayCPPDeducedPacks	asFound;
	CCPPDeduction			cElement;
	size					i;

	asFound.Init();
	FindPacks(pcParameter, &asFound);
	for (i = uiFirst; i < papsArguments->NumElements(); i++)
	{
		cElement.Init(mpcUnit, mpcTemplate);
		cElement.DeduceParameter(pcParameter, papsArguments, papcArguments, i);
		DeduceElement(&cElement, &asFound);
		cElement.Kill();
	}
	AddPacks(&asFound);
	asFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds each of the template's packs that a pattern names, with no
// elements yet.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::FindPacks(CCPPSyntax* pcPattern, CArrayCPPDeducedPacks* pasFound)
{
	CArraySize			auiPacks;
	SCPPDeducedPack*	psFound;
	size				i;

	auiPacks.Init();
	mpcUnit->GetPacks()->FindTemplatePacks(pcPattern, mpcTemplate->mpcDeclaration, &auiPacks);
	for (i = 0; i < auiPacks.NumElements(); i++)
	{
		psFound = pasFound->Add();
		psFound->uiParameter = auiPacks.GetValue(i);
		psFound->papsTypes = mpcUnit->GetPacks()->NewPack();
		psFound->pasValues = IsTypeOnly(psFound->uiParameter) ? NULL : mpcUnit->GetPacks()->NewValuePack();
	}
	auiPacks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::AddPacks(CArrayCPPDeducedPacks* pasFound)
{
	size	i;

	for (i = 0; i < pasFound->NumElements(); i++)
	{
		AddPack(pasFound->Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what one argument of a function parameter pack was deduced as: an
// element of each pack in pasFound (a NULL type where it gave none; one of
// values or templates has a type too, if it gave one), and any other parameter as from
// a parameter of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceElement(CCPPDeduction* pcElement, CArrayCPPDeducedPacks* pasFound)
{
	SCPPDeducedPack*	psFound;
	SCPP65Type*			psType;
	size				i;
	size				j;

	mbConflict |= pcElement->mbConflict;
	for (i = 0; i < pcElement->mapsDeduced.NumElements(); i++)
	{
		psType = pcElement->mapsDeduced.GetPtr(i);
		psFound = NULL;
		for (j = 0; !psFound && (j < pasFound->NumElements()); j++)
		{
			psFound = (pasFound->Get(j)->uiParameter == i) ? pasFound->Get(j) : NULL;
		}
		if (psFound)
		{
			psFound->papsTypes->Add(psType);
			if (psFound->pasValues)
			{
				*psFound->pasValues->Add() = *pcElement->masDeduced.Get(i);
			}
		}
		else if (psType && IsTypeOnly(i))
		{
			DeduceType(mpcTemplate->mpcDeclaration->ParameterSymbol(i), psType);
		}
		else if (psType && pcElement->masDeduced.Get(i)->IsTemplate())
		{
			DeduceTemplate(mpcTemplate->mpcDeclaration->ParameterSymbol(i), pcElement->masDeduced.Get(i));
		}
		else if (psType)
		{
			DeduceValue(mpcTemplate->mpcDeclaration->ParameterSymbol(i), pcElement->masDeduced.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pack's elements deduced from a function parameter pack's arguments
// (DeduceElement): the ones it was deduced as before, from R (*)(Args...),
// if it was.  A pack none of the arguments gave an element of isn't deduced
// from them.  [temp.deduct.type] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::AddPack(SCPPDeducedPack* psFound)
{
	SCPPDeducedPack*	psPack;
	SCPP65Type*			psType;
	size				uiMissing;
	size				i;

	uiMissing = 0;
	for (i = 0; i < psFound->papsTypes->NumElements(); i++)
	{
		uiMissing += psFound->papsTypes->GetPtr(i) ? 0 : 1;
	}
	if (uiMissing == psFound->papsTypes->NumElements())
	{
		return;
	}
	psPack = FindPack(psFound->uiParameter);
	if (!psPack)
	{
		mbConflict |= psFound->pasValues && (uiMissing > 0);
		psPack = masPacks.Add();
		psPack->uiParameter = psFound->uiParameter;
		psPack->papsTypes = psFound->pasValues ? NULL : psFound->papsTypes;
		psPack->pasValues = psFound->pasValues;
		return;
	}
	mbConflict |= (psFound->pasValues ? psPack->pasValues->NumElements() : psPack->papsTypes->NumElements()) != psFound->papsTypes->NumElements();
	for (i = 0; !mbConflict && (i < psFound->papsTypes->NumElements()); i++)
	{
		psType = psFound->papsTypes->GetPtr(i);
		if (psType)
		{
			mbConflict = psFound->pasValues ? !psPack->pasValues->Get(i)->Same(psFound->pasValues->Get(i)) : !(psPack->papsTypes->GetPtr(i) && psType->Same(psPack->papsTypes->GetPtr(i)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces from the parameter i of a function, whose argument's type is
// papsArguments' i: a parameter declared as T, T*, T** ... or T& takes the
// argument's type, less the pointers, and less the const and volatile the
// parameter has (const T* of const int* is int) or, for T, the argument's
// own (a const int argument is int).  A function parameter pack is taken as one
// parameter, for one of its arguments (DeduceElements).  A parameter declared as
// Name<..., N, ...> (or a pointer or reference to one) deduces from the
// argument's instance of Name (DeduceFromInstance).  A pointer to a member
// deduces from the argument's pointer to member (DeduceMemberPointer).  T&&
// takes ForwardedType.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceParameter(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments, size i)
{
	CCPPSyntaxTypeSpecifier*	pcType;
	CCPPSyntaxName*				pcName;
	CCPPSyntax*					pcTemplateParameter;
	CCPPSymbol*					pcSymbol;
	CCPPSymbol*					pcAliased;
	SCPP65Type*					psArgument;
	SCPP65Type*					psArray;
	SCPP65Type*					psOverload;
	size						j;
	size						uiPointers;
	bool						bForwarding;
	bool						bAliasReference;

	psArgument = papsArguments->GetPtr(i);
	if (pcParameter->mpcDeclarator && !HasArray(pcParameter->mpcDeclarator) && NeedsPattern(pcParameter->mpcDeclarator))
	{
		//R (*)(A) and M C::* are matched as the forms of a type.  [temp.deduct.type] 8
		psOverload = papcArguments ? OverloadFor(pcParameter, papcArguments->GetPtr(i)) : NULL;
		psArgument = psOverload ? psOverload : psArgument;
		if (psArgument)
		{
			DeduceByPattern(pcParameter, psArgument);
			DeduceMemberPointer(pcParameter->mpcDeclarator, psArgument);
		}
		return;
	}
	DeduceMemberPointer(pcParameter->mpcDeclarator, psArgument);
	pcType = pcParameter->mpcSpecifiers ? pcParameter->mpcSpecifiers->mpcType : NULL;
	psArray = NULL;
	if (pcParameter->mpcDeclarator && HasArray(pcParameter->mpcDeclarator) && papsArguments->GetPtr(i))
	{
		//T (&a)[N] of an array: N is its bound and T its element's type.  [temp.deduct.type] 8
		//The argument as the array it is, not the pointer it decays to.
		//The argument needn't be a place: 0 for a char (*)[N].
		mpcDiagnostics->BeginTrial();
		psArgument = papcArguments ? mpcUnit->GetTypeChecker()->PlaceTypeOf(papcArguments->GetPtr(i)) : NULL;
		mpcDiagnostics->EndTrial();
		psArray = StripDeclarator(pcParameter->mpcDeclarator, psArgument ? psArgument : papsArguments->GetPtr(i));
		if (!psArray)
		{
			return;
		}
	}
	if (!pcType || (pcType->GetKind() != CPPS_NamedTypeSpecifier))
	{
		return;
	}
	pcName = ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName;
	//Id<T> of template<class T> using Id = T; is T, and R<T> of using R = T&&; is T&&.  [temp.alias] 2
	bAliasReference = false;
	pcAliased = AliasedParameter(pcParameter->mpcSpecifiers, &bAliasReference);
	pcSymbol = pcAliased ? pcAliased : pcName->mpcSymbol;
	if (pcName->GetLast() && pcName->GetLast()->mbTemplateArguments && !papsArguments->GetPtr(i) && papcArguments && (papcArguments->GetPtr(i)->GetKind() == CPPS_InitializerList))
	{
		DeduceFromList(pcName, papcArguments->GetPtr(i));
		return;
	}
	if (!pcAliased && pcName->GetLast() && pcName->GetLast()->mbTemplateArguments)
	{
		psArgument = papsArguments->GetPtr(i);
		psArgument = (psArgument && psArgument->IsReference()) ? psArgument->psBase : psArgument;
		for (uiPointers = NumPointersTo(pcParameter->mpcDeclarator); psArgument && (uiPointers > 0); uiPointers--)
		{
			psArgument = psArgument->IsPointer() ? psArgument->psBase : NULL;
		}
		if (psArgument && papcArguments && (NumPointersTo(pcParameter->mpcDeclarator) == 0) && AliasDeclaration(pcName->GetLast()->mpcSymbol))
		{
			//An alias that is a reference takes an array or a function as it is: using Cr = const T&;.
			psArray = ArrayPlace(papcArguments->GetPtr(i));
			psArgument = (psArray && AliasArguments(pcName->GetLast()->mpcSymbol, psArray->WithoutReference())) ? psArray->WithoutReference() : psArgument;
		}
		DeduceFromInstance(pcName->GetLast(), psArgument);
		return;
	}
	for (j = 0; j < mpcTemplate->mpcDeclaration->macpParameters.NumElements(); j++)
	{
		pcTemplateParameter = mpcTemplate->mpcDeclaration->macpParameters.GetPtr(j);
		if ((pcTemplateParameter->GetKind() != CPPS_TypeParameter) || (((CCPPSyntaxTypeParameter*)pcTemplateParameter)->mpcSymbol != pcSymbol))
		{
			continue;
		}
		bForwarding = IsForwardingReference(pcParameter) || (bAliasReference && (!pcParameter->mpcDeclarator || (pcParameter->mpcDeclarator->NumPointers() == 0)));
		if (psArray)
		{
			psArray = WithoutQualifiersOf(pcParameter->mpcSpecifiers, psArray);
			if (!mapsDeduced.GetPtr(j))
			{
				mapsDeduced.SetPtr(j, psArray);
			}
			return;
		}
		psArgument = papsArguments->GetPtr(i);
		uiPointers = NumPointersTo(pcParameter->mpcDeclarator);
		if (psArgument && papcArguments && (IsReference(pcParameter->mpcDeclarator) || ((uiPointers > 0) && EndsInReference(pcParameter->mpcDeclarator))))
		{
			//T& of an array or a function: T is the array or the function, not the pointer it decays to, and T*& has
			//nothing to take.  [temp.deduct.call] 2.  T&& takes the pointer (ForwardedType).
			psArray = ArrayPlace(papcArguments->GetPtr(i));
			psArgument = psArray ? psArray : psArgument;
		}
		if (bForwarding)
		{
			if (psArgument && !mapsDeduced.GetPtr(j))
			{
				mapsDeduced.SetPtr(j, ForwardedType(psArgument->WithoutReference(), papcArguments ? papcArguments->GetPtr(i) : NULL));
			}
			return;
		}
		if (psArgument && (!pcParameter->mpcDeclarator || (pcParameter->mpcDeclarator->NumPointers() == 0)))
		{
			//A parameter taken by value: the argument's own const and volatile don't count.  [temp.deduct.call] 2
			psArgument = psArgument->Unqualified();
		}
		for (; psArgument && uiPointers > 0; uiPointers--)
		{
			psArgument = psArgument->IsPointer() ? psArgument->psBase : NULL;
		}
		if (psArgument)
		{
			psArgument = WithoutQualifiersOf(pcParameter->mpcSpecifiers, psArgument);
		}
		if (psArgument && !mapsDeduced.GetPtr(j))
		{
			mapsDeduced.SetPtr(j, psArgument);
		}
		else if (psArgument && IsConflict(psArgument, mapsDeduced.GetPtr(j)))
		{
			//F(T, T) of 1 and 2L, or of a pointer and 0: T can't be both.  [temp.deduct.type] 2
			mbConflict = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type of an argument that is an array or a function, not the pointer it
// decays to, or NULL.  (An argument that is a value has no place, which is
// no error.)
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::ArrayPlace(CCPPSyntax* pcArgument)
{
	SCPP65Type*	psPlace;

	mpcDiagnostics->BeginTrial();
	psPlace = mpcUnit->GetTypeChecker()->PlaceTypeOf(pcArgument);
	mpcDiagnostics->EndTrial();
	return (psPlace && (psPlace->WithoutReference()->IsArray() || psPlace->WithoutReference()->IsFunction())) ? psPlace : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter is declared T&, an lvalue reference and nothing more.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::IsReference(CCPPSyntaxDeclarator* pcDeclarator)
{
	if (!pcDeclarator || (pcDeclarator->NumPointers() != 1) || HasArray(pcDeclarator))
	{
		return false;
	}
	return pcDeclarator->GetPointer(0)->meKind == CPPP_Reference;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the last of a declarator's pointer operators makes a reference.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::EndsInReference(CCPPSyntaxDeclarator* pcDeclarator)
{
	ECPPPointer	eLast;

	if (!pcDeclarator || (pcDeclarator->NumPointers() == 0))
	{
		return false;
	}
	eLast = pcDeclarator->GetPointer(pcDeclarator->NumPointers() - 1)->meKind;
	return (eLast == CPPP_Reference) || (eLast == CPPP_RValueReference);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pointers a declarator makes of its type: 2 for T** and T**&, and
// 0 for T&.
//
//////////////////////////////////////////////////////////////////////////
size CCPPDeduction::NumPointersTo(CCPPSyntaxDeclarator* pcDeclarator)
{
	size	uiPointers;

	uiPointers = pcDeclarator ? pcDeclarator->NumPointers() : 0;
	uiPointers -= EndsInReference(pcDeclarator) ? 1 : 0;
	return (uiPointers && (pcDeclarator->GetPointer(0)->meKind == CPPP_Pointer)) ? uiPointers : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A number or an object: a type two arguments deduce one parameter as only
// if they are both it (an array or a function might be a pointer instead).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::IsPlainType(SCPP65Type* psType)
{
	return psType->IsInteger() || psType->IsFloat() || psType->IsClass();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one parameter deduced as two types is no deduction: two numbers
// or objects that differ, or one of them and a pointer to an object (T of
// a pointer and of 0).  An array, a function or a pointer to one might be
// what the other becomes, and isn't said to differ.  [temp.deduct.type] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::IsConflict(SCPP65Type* psType, SCPP65Type* psDeduced)
{
	bool	bPlain;
	bool	bDeducedPlain;

	bPlain = IsPlainType(psType);
	bDeducedPlain = IsPlainType(psDeduced);
	if (bPlain && bDeducedPlain)
	{
		return !psType->Unqualified()->Same(psDeduced->Unqualified());
	}
	return (bPlain && psDeduced->IsPointer() && !psDeduced->psBase->IsFunction()) || (bDeducedPlain && psType->IsPointer() && !psType->psBase->IsFunction());
}


//////////////////////////////////////////////////////////////////////////
//
// const T (const T*, const T&) takes T without the const it has: psType
// without the const and volatile the specifiers have.  An array's are its
// elements' (const T& of a const int[2] is int[2]).  [basic.type.qualifier] 5
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::WithoutQualifiersOf(CCPPSyntaxDeclSpecifiers* pcSpecifiers, SCPP65Type* psType)
{
	uint32	uiFlags;

	uiFlags = pcSpecifiers ? pcSpecifiers->muiFlags : 0;
	if (!(uiFlags & (CPPDS_CONST | CPPDS_VOLATILE)))
	{
		return psType;
	}
	if (psType->IsArray())
	{
		return mpcUnit->GetTypes()->Array(WithoutQualifiersOf(pcSpecifiers, psType->psBase), psType->iCount);
	}
	return mpcUnit->GetTypes()->Qualified(psType, psType->bConst && !(uiFlags & CPPDS_CONST), psType->bVolatile && !(uiFlags & CPPDS_VOLATILE));
}


//////////////////////////////////////////////////////////////////////////
//
// True if the declarator, or one nested in it, has an array suffix.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::HasArray(CCPPSyntaxDeclarator* pcDeclarator)
{
	size	i;

	for (i = 0; i < pcDeclarator->macpSuffixes.NumElements(); i++)
	{
		if (pcDeclarator->macpSuffixes.GetPtr(i)->GetKind() == CPPS_ArraySuffix)
		{
			return true;
		}
	}
	return pcDeclarator->mpcNested && HasArray(pcDeclarator->mpcNested);
}


//////////////////////////////////////////////////////////////////////////
//
// The type a parameter's specifiers name, from psType, the type of its
// argument: what its declarator adds taken off outside in (a nested
// declarator, the array suffixes, then the pointers and references, last
// first), each array bound a template parameter names deduced (DeduceBound).
// A reference takes nothing off an argument that isn't one (an lvalue).
// NULL if the argument doesn't have that form.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::StripDeclarator(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psType)
{
	CCPPSyntaxPointerOperator*	pcOperator;
	CCPPSyntax*					pcSuffix;
	size						i;

	if (pcDeclarator->mpcNested)
	{
		psType = StripDeclarator(pcDeclarator->mpcNested, psType);
	}
	for (i = 0; psType && (i < pcDeclarator->macpSuffixes.NumElements()); i++)
	{
		pcSuffix = pcDeclarator->macpSuffixes.GetPtr(i);
		psType = psType->WithoutReference();
		if ((pcSuffix->GetKind() == CPPS_FunctionSuffix) && psType->IsFunction())
		{
			//What the function returns.
			psType = psType->psBase;
			continue;
		}
		if ((pcSuffix->GetKind() != CPPS_ArraySuffix) || !psType->IsArray())
		{
			return NULL;
		}
		DeduceBound(((CCPPSyntaxArraySuffix*)pcSuffix)->mpcSize, psType->iCount);
		psType = psType->psBase;
	}
	for (i = pcDeclarator->NumPointers(); psType && (i > 0); i--)
	{
		pcOperator = pcDeclarator->GetPointer(i - 1);
		if (pcOperator->meKind == CPPP_Pointer)
		{
			psType = psType->IsPointer() ? psType->psBase : NULL;
		}
		else if ((pcOperator->meKind == CPPP_Reference) || (pcOperator->meKind == CPPP_RValueReference))
		{
			psType = psType->WithoutReference();
		}
		else
		{
			return NULL;
		}
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// An array bound the template's non-type parameter is the name of takes
// the argument's bound (iCount; an unknown one deduces nothing).
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceBound(CCPPSyntax* pcSize, int iCount)
{
	CCPPSymbol*			pcSymbol;
	SCPPTemplateValue	sCount;

	pcSymbol = (pcSize && (iCount > 0)) ? GetArgumentSymbol(pcSize) : NULL;
	if (pcSymbol)
	{
		sCount.Set(iCount);
		DeduceValue(pcSymbol, &sCount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration of an alias template, or NULL if the symbol is none's.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxAliasDeclaration* CCPPDeduction::AliasDeclaration(CCPPSymbol* pcTemplate)
{
	CCPPSyntax*	pcAlias;

	pcAlias = (pcTemplate && (pcTemplate->meKind == CPPSK_AliasTemplate)) ? pcTemplate->mpcDeclaration : NULL;
	if (!pcAlias || (pcAlias->GetKind() != CPPS_AliasDeclaration) || !pcAlias->mpcParent || (pcAlias->mpcParent->GetKind() != CPPS_TemplateDeclaration))
	{
		return NULL;
	}
	return (CCPPSyntaxAliasDeclaration*)pcAlias;
}


//////////////////////////////////////////////////////////////////////////
//
// The template parameter that an alias template's name is one with, or is an
// rvalue reference to, *pbRvalue: the T of Id<T> and of R<T>, where using
// Id = T; and using R = T&&;, and through an alias of such an alias.  NULL
// if the specifiers name no alias, or one of any other type.  [temp.alias] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPDeduction::AliasedParameter(CCPPSyntaxDeclSpecifiers* pcSpecifiers, bool* pbRvalue)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntaxAliasDeclaration*	pcAlias;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntaxTypeParameter*	pcParameter;
	CCPPSymbol*					pcSymbol;
	CArraySyntax*				papcParameters;
	size						i;

	if (!pcSpecifiers->GetTypeName())
	{
		return NULL;
	}
	pcComponent = pcSpecifiers->GetTypeName()->GetLast();
	pcAlias = (pcComponent && pcComponent->mbTemplateArguments) ? AliasDeclaration(pcComponent->mpcSymbol) : NULL;
	if (!pcAlias)
	{
		return NULL;
	}

	//What the alias is: one of its own parameters' names, alone or with &&, or such an alias.
	pcDeclarator = pcAlias->mpcType->mpcDeclarator;
	if (pcDeclarator && (pcDeclarator->mpcNested || (pcDeclarator->macpSuffixes.NumElements() > 0) || (pcDeclarator->NumPointers() > 1) || ((pcDeclarator->NumPointers() == 1) && (pcDeclarator->GetPointer(0)->meKind != CPPP_RValueReference))))
	{
		return NULL;
	}
	*pbRvalue |= pcDeclarator && (pcDeclarator->NumPointers() == 1);
	pcSymbol = AliasedParameter(pcAlias->mpcType->mpcSpecifiers, pbRvalue);
	pcSymbol = pcSymbol ? pcSymbol : PlainParameter(pcAlias->mpcType->mpcSpecifiers);

	//And what the name is written with for that parameter: one of the parameters where the name is.
	papcParameters = &((CCPPSyntaxTemplateDeclaration*)pcAlias->mpcParent)->macpParameters;
	for (i = 0; pcSymbol && (i < papcParameters->NumElements()) && (i < pcComponent->macpTemplateArguments.NumElements()); i++)
	{
		pcParameter = (papcParameters->GetPtr(i)->GetKind() == CPPS_TypeParameter) ? (CCPPSyntaxTypeParameter*)papcParameters->GetPtr(i) : NULL;
		if (!pcParameter || pcParameter->mbPack)
		{
			return NULL;
		}
		if (pcParameter->mpcSymbol == pcSymbol)
		{
			return ArgumentParameter(pcComponent->macpTemplateArguments.GetPtr(i));
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type parameter that the specifiers are just the name of, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPDeduction::PlainParameter(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	CCPPSymbol*	pcSymbol;

	if (!pcSpecifiers || (pcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)) || !pcSpecifiers->GetTypeName())
	{
		return NULL;
	}
	pcSymbol = pcSpecifiers->GetTypeName()->mpcSymbol;
	return (pcSymbol && (pcSymbol->meKind == CPPSK_TypeParameter)) ? pcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type parameter that a template argument is just the name of, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPDeduction::ArgumentParameter(CCPPSyntax* pcArgument)
{
	CCPPSyntaxTypeId*	pcTypeId;

	pcArgument = CPPSkipParentheses(pcArgument);
	pcTypeId = (GetArgumentSymbol(pcArgument) && (pcArgument->GetKind() == CPPS_TypeId)) ? (CCPPSyntaxTypeId*)pcArgument : NULL;
	return (pcTypeId && !pcTypeId->mbPack) ? PlainParameter(pcTypeId->mpcSpecifiers) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the parameter is T&& (or Args&& ...), and not const T&&.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::IsForwardingReference(CCPPSyntaxParameter* pcParameter)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = pcParameter->mpcDeclarator;
	if (!pcDeclarator || (pcDeclarator->NumPointers() != 1) || (pcDeclarator->GetPointer(0)->meKind != CPPP_RValueReference))
	{
		return false;
	}
	return !pcParameter->mpcSpecifiers || !(pcParameter->mpcSpecifiers->muiFlags & CPPDS_CONST);
}


//////////////////////////////////////////////////////////////////////////
//
// What T is for an argument of type psArgument (not a reference) to T&&:
// U& for what has a name (so T&& is U&, and the argument binds as it is,
// with its own const), and U for a value or what is about to go (so T&&
// binds to it).  [temp.deduct.call] 3.  Not as the standard has it: an
// array or a function is a const pointer to it, so an array of each
// length isn't an instance of its own, and a string literal's characters
// are const, or Init("x") would choose Init(char*) over Init(const char*).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::ForwardedType(SCPP65Type* psArgument, CCPPSyntax* pcArgument)
{
	CCPP65Types*	pcTypes;
	SCPP65Type*		psPlace;

	pcTypes = mpcUnit->GetTypes();
	if (psArgument->IsArray())
	{
		return pcTypes->Qualified(pcTypes->Pointer(psArgument->psBase), true, false);
	}
	if (psArgument->IsFunction())
	{
		return pcTypes->Qualified(pcTypes->Pointer(psArgument), true, false);
	}
	if (!pcArgument)
	{
		return psArgument;
	}
	if (mpcUnit->GetTypeChecker()->IsStringLiteral(CPPSkipParentheses(pcArgument)))
	{
		return pcTypes->Qualified(pcTypes->Pointer(pcTypes->Qualified(psArgument->psBase, true, false)), true, false);
	}
	if (mpcUnit->GetTypeChecker()->IsRvalue(pcArgument))
	{
		//An xvalue has its object's const, which a number or a pointer that is only a value has none of.  [expr] 6
		mpcDiagnostics->BeginTrial();
		psPlace = mpcUnit->GetTypeChecker()->PlaceTypeOf(pcArgument);
		mpcDiagnostics->EndTrial();
		psPlace = psPlace ? psPlace->WithoutReference() : NULL;
		return (psPlace && psPlace->Equals(psArgument)) ? psPlace : psArgument->Unqualified();
	}

	//An array's or a function's type here is already the pointer it becomes, but its place is the array or the function.
	psPlace = mpcUnit->GetTypeChecker()->PlaceOf(pcArgument);
	if (psPlace && (psPlace->WithoutReference()->IsArray() || psPlace->WithoutReference()->IsFunction()))
	{
		return pcTypes->Qualified(psArgument, true, psArgument->bVolatile);
	}
	return pcTypes->Reference(psArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter declared as a pointer to a member of a template parameter, void
// (M::*f)(A*, V), deduces M as the class of the argument's pointer to member
// (&CTarget::Changed), and A and V from the parameters of the argument's member
// function, as a call's arguments deduce (DeduceParameters).
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceMemberPointer(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psArgument)
{
	CCPPSyntaxPointerOperator*	pcPointer;
	CCPPSyntaxDeclarator*		pcOuter;
	CCPPSyntax*					pcSuffix;
	size						i;

	psArgument = (psArgument && psArgument->IsReference()) ? psArgument->psBase : psArgument;
	if (!psArgument || !psArgument->IsMemberPointer() || !psArgument->pcClass)
	{
		return;
	}
	for (pcOuter = NULL; pcDeclarator; pcOuter = pcDeclarator, pcDeclarator = pcDeclarator->mpcNested)
	{
		for (i = 0; i < pcDeclarator->NumPointers(); i++)
		{
			pcPointer = pcDeclarator->GetPointer(i);
			if (pcPointer->meKind != CPPP_MemberPointer)
			{
				continue;
			}
			if (pcPointer->mpcClass && pcPointer->mpcClass->mpcSymbol)
			{
				DeduceType(pcPointer->mpcClass->mpcSymbol, psArgument->pcClass->mpsType);
			}

			//The member function's parameters follow the parentheses around (M::*f).
			pcSuffix = (pcOuter && (pcOuter->macpSuffixes.NumElements() > 0)) ? pcOuter->macpSuffixes.GetPtr(0) : NULL;
			if (pcSuffix && (pcSuffix->GetKind() == CPPS_FunctionSuffix) && psArgument->psBase && psArgument->psBase->IsFunction())
			{
				DeduceParameters((CCPPSyntaxFunctionSuffix*)pcSuffix, psArgument->psBase->papsParameters, NULL);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces the template parameters named in a parameter's template arguments,
// Name<M, J>, from the template arguments psArgument has for Name
// (ArgumentsFor), each of a pack's an argument of its own: Name's own packs
// needn't be where the parameter's arguments have one.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceFromInstance(CCPPSyntaxNameComponent* pcComponent, SCPP65Type* psArgument)
{
	CCPPTemplateArguments*	pcArguments;
	CArrayCPPBindings		asArguments;
	size					i;

	pcArguments = (psArgument && pcComponent->mpcSymbol) ? ArgumentsFor(pcComponent->mpcSymbol, psArgument) : NULL;
	if (!pcArguments)
	{
		return;
	}
	asArguments.Init();
	CCPPPatternMatch::FlattenArguments(pcArguments, &asArguments);
	for (i = 0; i < pcComponent->macpTemplateArguments.NumElements(); i++)
	{
		if (DeducePack(pcComponent->macpTemplateArguments.GetPtr(i), &asArguments, i))
		{
			//The pack expansion takes the rest of the arguments.
			break;
		}
		if (i >= asArguments.NumElements())
		{
			break;
		}
		DeduceArgument(pcComponent->macpTemplateArguments.GetPtr(i), asArguments.Get(i));
	}
	asArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces from one of the template arguments a parameter names, pcArgument,
// and the argument an instance has in its place, a type, a value or a
// template: just a parameter's name takes it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceArgument(CCPPSyntax* pcArgument, SCPPBinding* psBinding)
{
	CCPPSymbol*			pcSymbol;
	SCPPTemplateValue	sTemplate;

	pcSymbol = GetArgumentSymbol(pcArgument);
	if (psBinding->IsTemplate())
	{
		//X of Of<X> from Of<Box>.  [temp.deduct.type] 8
		mpcUnit->GetTemplateEntities()->Template(psBinding, &sTemplate);
		DeduceTemplate(pcSymbol, &sTemplate);
	}
	else if (psBinding->psType && ArgumentParameter(pcArgument))
	{
		DeduceType(pcSymbol, psBinding->psType);
	}
	else if (psBinding->psType && (CPPSkipParentheses(pcArgument)->GetKind() == CPPS_TypeId))
	{
		//A<T*> of A<int*>, A<const T> and A<B<T> >: the parameters the argument's type is made of.  [temp.deduct.type] 8
		DeduceFromTypeId((CCPPSyntaxTypeId*)CPPSkipParentheses(pcArgument), psBinding->psType);
	}
	else if (pcSymbol)
	{
		DeduceValue(pcSymbol, &psBinding->sValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces the template parameters a type's form was found to stand for.
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceFromMatch(CCPPPatternMatch* pcMatch)
{
	CCPPTemplateArguments*	pcDeduced;
	SCPPBinding*			psBinding;
	SCPPTemplateValue		sTemplate;
	size					i;

	pcDeduced = pcMatch->GetDeduced();
	for (i = 0; i < pcDeduced->macBindings.NumElements(); i++)
	{
		psBinding = pcDeduced->macBindings.Get(i);
		if (psBinding->IsTemplate() && psBinding->pcParameter)
		{
			mpcUnit->GetTemplateEntities()->Template(psBinding, &sTemplate);
			DeduceTemplate(psBinding->pcParameter, &sTemplate);
		}
		else if (psBinding->psType && psBinding->pcParameter)
		{
			DeduceType(psBinding->pcParameter, psBinding->psType);
		}
		else if (psBinding->IsPack() && psBinding->pcParameter)
		{
			DeduceWholePack(psBinding);
		}
		else if (psBinding->bDeduced && psBinding->pcParameter)
		{
			DeduceValue(psBinding->pcParameter, &psBinding->sValue);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces the template parameters a template argument's type (T* of A<T*>)
// is made of from the type the instance has for it (CCPPPatternMatch).  A
// type it names that nothing is deduced from, typename U::Type, is left for
// the call to ask.  [temp.deduct.type] 5, 8
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceFromTypeId(CCPPSyntaxTypeId* pcTypeId, SCPP65Type* psType)
{
	CCPPPatternMatch	cMatch;

	cMatch.Init(mpcUnit, mpcTemplate->mpcDeclaration);
	if (cMatch.MatchType(pcTypeId, psType))
	{
		DeduceFromMatch(&cMatch);
	}
	cMatch.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments a type has for the template a parameter names
// (Name of Name<M, J>), or NULL if it has none:
// - a class template's: those of the type's class if it is an instance of
//   it, or else of the one base that is (FindInstance); the primary template's
//   (A<int*>'s int*, not A<T*>'s T int).
// - a template template parameter's (C of C<T>): those of the type's class,
//   whose class template C then is.  [temp.deduct.type] 8
// - an alias template's: those that make its type the type (int for
//   template<class T> using Ptr = T*; and int*), or else, for a class or a
//   pointer to one, the type of one of its bases.  [temp.alias] 2,
//   [temp.deduct.call] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPDeduction::ArgumentsFor(CCPPSymbol* pcTemplate, SCPP65Type* psType)
{
	CCPPClass*	pcInstance;
	bool		bAmbiguous;

	if (pcTemplate->meKind == CPPSK_AliasTemplate)
	{
		return AliasArguments(pcTemplate, psType);
	}
	if (!psType->IsClass())
	{
		return NULL;
	}
	if (pcTemplate->meKind == CPPSK_TemplateTemplateParameter)
	{
		pcInstance = psType->pcClass->mpcTemplate ? psType->pcClass : NULL;
	}
	else
	{
		pcInstance = NULL;
		bAmbiguous = false;
		FindInstance(psType->pcClass, pcTemplate, &pcInstance, &bAmbiguous);
		pcInstance = bAmbiguous ? NULL : pcInstance;
	}
	if (!pcInstance || !pcInstance->mpcBindings)
	{
		return NULL;
	}
	if (pcTemplate->meKind == CPPSK_TemplateTemplateParameter)
	{
		DeduceTemplateOf(pcTemplate, pcInstance);
	}
	return pcInstance->TemplateArguments();
}


//////////////////////////////////////////////////////////////////////////
//
// The class, or the bases of it nearest it, that are instances of the class
// template: the first, *ppcFound, and *pbAmbiguous if there is another that
// differs, struct D : B<int>, B<long>.  The same one reached twice is one.
// [temp.deduct.call] 4, 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::FindInstance(CCPPClass* pcClass, CCPPSymbol* pcTemplate, CCPPClass** ppcFound, bool* pbAmbiguous)
{
	size	i;

	if (pcClass->mpcTemplate && (pcClass->mpcTemplate->mpcPrimary->mpcSymbol == pcTemplate))
	{
		*pbAmbiguous |= *ppcFound && (*ppcFound != pcClass);
		*ppcFound = pcClass;
		return;
	}
	mpcDiagnostics->BeginQuiet();
	mpcUnit->GetClasses()->ResolveBases(pcClass, NULL);
	mpcDiagnostics->EndQuiet();
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		FindInstance(pcClass->macBases.Get(i)->pcClass, pcTemplate, ppcFound, pbAmbiguous);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of an alias template that make its type psType, or that of
// the one base of psType's class that some do (BaseAliasArguments); NULL if
// none do, or those of two bases.  [temp.deduct.call] 4, 5
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPDeduction::AliasArguments(CCPPSymbol* pcTemplate, SCPP65Type* psType)
{
	CCPPSyntaxAliasDeclaration*	pcAlias;
	CCPPTemplateArguments*		pcArguments;
	CCPPClass*					pcFound;
	bool						bAmbiguous;

	pcAlias = AliasDeclaration(pcTemplate);
	if (!pcAlias)
	{
		return NULL;
	}
	pcArguments = MatchAlias(pcAlias, psType);
	pcArguments = pcArguments ? pcArguments : MatchAlias(pcAlias, psType->Unqualified());
	if (!pcArguments)
	{
		pcFound = NULL;
		bAmbiguous = false;
		pcArguments = BaseAliasArguments(pcAlias, psType, &pcFound, &bAmbiguous);
		pcArguments = bAmbiguous ? NULL : pcArguments;
	}
	return pcArguments;
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of the alias template that make its type that of a base of
// psType's class, or a pointer to the base where psType is a pointer to a
// class: the class found first, *ppcFound, and *pbAmbiguous if there is
// another.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPDeduction::BaseAliasArguments(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType, CCPPClass** ppcFound, bool* pbAmbiguous)
{
	CCPPTemplateArguments*	pcFound;
	CCPPTemplateArguments*	pcArguments;
	CCPPClass*				pcBase;
	SCPP65Type*				psClass;
	SCPP65Type*				psBase;
	size					i;

	psClass = psType->IsPointer() ? psType->psBase : psType;
	if (!psClass->IsClass())
	{
		return NULL;
	}
	mpcDiagnostics->BeginQuiet();
	mpcUnit->GetClasses()->ResolveBases(psClass->pcClass, NULL);
	mpcDiagnostics->EndQuiet();
	pcFound = NULL;
	for (i = 0; i < psClass->pcClass->macBases.NumElements(); i++)
	{
		pcBase = psClass->pcClass->macBases.Get(i)->pcClass;
		//(A class's own const is its reference's, const Al<T>&, and no part of the alias.)
		psBase = (psClass->bConst && psType->IsPointer()) ? mpcUnit->GetTypes()->Const(pcBase->mpsType) : pcBase->mpsType;
		psBase = psType->IsPointer() ? mpcUnit->GetTypes()->Pointer(psBase) : psBase;
		pcArguments = MatchAlias(pcAlias, psBase);
		if (pcArguments)
		{
			*pbAmbiguous |= *ppcFound && (*ppcFound != pcBase);
			*ppcFound = pcBase;
		}
		else
		{
			pcArguments = BaseAliasArguments(pcAlias, psBase, ppcFound, pbAmbiguous);
		}
		pcFound = pcFound ? pcFound : pcArguments;
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of the alias template that make its type psType, or a
// reference to it, const or not, as an argument of the type binds to: using
// Rf = const B<T>&;.  NULL if there are none.  [temp.deduct.call] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPDeduction::MatchAlias(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType)
{
	CCPP65Types*			pcTypes;
	CCPPTemplateArguments*	pcArguments;
	SCPP65Type*				psConst;

	pcArguments = MatchAliasType(pcAlias, psType);
	if (pcArguments || psType->IsReference())
	{
		return pcArguments;
	}
	pcTypes = mpcUnit->GetTypes();
	psConst = pcTypes->Qualified(psType, true, psType->bVolatile);
	pcArguments = MatchAliasType(pcAlias, pcTypes->Reference(psType));
	pcArguments = pcArguments ? pcArguments : MatchAliasType(pcAlias, pcTypes->Reference(psConst));
	pcArguments = pcArguments ? pcArguments : MatchAliasType(pcAlias, pcTypes->Reference(psType, true));
	return pcArguments ? pcArguments : MatchAliasType(pcAlias, pcTypes->Reference(psConst, true));
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of the alias template that make its type psType itself, or
// NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPDeduction::MatchAliasType(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType)
{
	CCPPPatternMatch		cMatch;
	CCPPTemplateArguments*	pcArguments;

	cMatch.Init(mpcUnit, (CCPPSyntaxTemplateDeclaration*)pcAlias->mpcParent);
	pcArguments = cMatch.MatchTypeId(pcAlias->mpcType, psType) ? cMatch.GetDeduced() : NULL;
	cMatch.Kill();
	return pcArguments;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter's declarator has a form DeduceParameter doesn't take
// apart itself: parentheses around one (a pointer to a function or to an
// array, R (*)(A)) or a pointer to a member (M C::*).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::NeedsPattern(CCPPSyntaxDeclarator* pcDeclarator)
{
	size	i;

	if (pcDeclarator->mpcNested && ((pcDeclarator->mpcNested->NumPointers() > 0) || pcDeclarator->mpcNested->mpcNested))
	{
		return true;
	}
	for (i = 0; i < pcDeclarator->NumPointers(); i++)
	{
		if (pcDeclarator->GetPointer(i)->meKind == CPPP_MemberPointer)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The type an overloaded function's name has as a parameter's argument: that
// of the one overload the parameter can be deduced from, or NULL if there
// isn't one alone.  [temp.deduct.call] 6
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::OverloadFor(CCPPSyntaxParameter* pcParameter, CCPPSyntax* pcArgument)
{
	CCPPPatternMatch	cMatch;
	CArrayCPP65Types	apsOverloads;
	SCPP65Type*			psFound;
	size				uiMatches;
	size				i;

	psFound = NULL;
	uiMatches = 0;
	apsOverloads.Init();
	mpcUnit->GetBinder()->GetAddressedTypes(pcArgument, &apsOverloads);
	for (i = 0; i < apsOverloads.NumElements(); i++)
	{
		cMatch.Init(mpcUnit, mpcTemplate->mpcDeclaration);
		if (MatchesParameter(&cMatch, pcParameter, apsOverloads.GetPtr(i)))
		{
			psFound = apsOverloads.GetPtr(i);
			uiMatches++;
		}
		cMatch.Kill();
	}
	apsOverloads.Kill();
	return (uiMatches == 1) ? psFound : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter's type matches an argument's, in the class of a member
// template: the X of R (*)(X) may be the class's own parameter.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::MatchesParameter(CCPPPatternMatch* pcMatch, CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument)
{
	CCPPTemplateArguments*	pcOuter;
	bool					bResult;

	pcOuter = (mpcTemplate->ClassAround() && mpcTemplate->ClassAround()->mpcBindings) ? mpcUnit->GetInstantiator()->MemberTemplateClassBindings(mpcTemplate) : NULL;
	if (pcOuter)
	{
		mpcUnit->GetContext()->EnterBindings(pcOuter);
	}
	bResult = pcMatch->MatchParameter(pcParameter, PatternArgument(pcParameter, psArgument));
	if (pcOuter)
	{
		mpcUnit->GetContext()->LeaveBindings();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An argument's type as a parameter's type is matched with: a function's
// pointer if it is a function and the parameter isn't a reference, with the
// const and volatile the parameter itself has, and a reference to it if it is
// one.  [temp.deduct.call] 2, 3, 4
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPDeduction::PatternArgument(CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument)
{
	CCPPSyntaxDeclarator*		pcInner;
	CCPPSyntaxDeclarator*		pcNested;
	CCPPSyntaxPointerOperator*	pcLast;
	CCPPSyntaxPointerOperator*	pcPointer;
	bool						bReference;
	bool						bConst;
	bool						bVolatile;

	psArgument = psArgument->WithoutReference();
	pcInner = pcParameter->mpcDeclarator;
	for (pcNested = pcInner->mpcNested; pcNested; pcNested = pcNested->mpcNested)
	{
		pcInner = (pcNested->NumPointers() > 0) ? pcNested : pcInner;
	}
	if (pcInner->NumPointers() == 0)
	{
		return psArgument;
	}
	pcLast = pcInner->GetPointer(pcInner->NumPointers() - 1);
	bReference = EndsInReference(pcInner);
	if (bReference && (pcInner->NumPointers() == 1))
	{
		//T (&f)(int) of a function, whose type here is the pointer it decays to: a reference to the function.
		if (psArgument->IsPointer() && !psArgument->IsMemberPointer() && psArgument->psBase->IsFunction())
		{
			psArgument = psArgument->psBase;
		}
		return mpcUnit->GetTypes()->Reference(psArgument, pcLast->meKind == CPPP_RValueReference);
	}

	//R (*f)(A) takes what the argument points to, whatever its own const and volatile, and R (*const& f)(A) one that
	//has neither.
	psArgument = psArgument->IsFunction() ? mpcUnit->GetTypes()->Pointer(psArgument) : psArgument;
	pcPointer = bReference ? pcInner->GetPointer(pcInner->NumPointers() - 2) : pcLast;
	bConst = CPPHasKeyword(&pcPointer->macpQualifiers, CT_const, CT___const__) || (bReference && psArgument->bConst);
	bVolatile = CPPHasKeyword(&pcPointer->macpQualifiers, CT_volatile, CT___volatile__) || (bReference && psArgument->bVolatile);
	psArgument = mpcUnit->GetTypes()->Qualified(psArgument->Unqualified(), bConst, bVolatile);
	return bReference ? mpcUnit->GetTypes()->Reference(psArgument, pcLast->meKind == CPPP_RValueReference) : psArgument;
}


//////////////////////////////////////////////////////////////////////////
//
// Deduces the template parameters a parameter's type is made of from its
// argument's type (CCPPPatternMatch).  [temp.deduct.type] 8
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceByPattern(CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument)
{
	CCPPPatternMatch	cMatch;

	cMatch.Init(mpcUnit, mpcTemplate->mpcDeclaration);
	if (MatchesParameter(&cMatch, pcParameter, psArgument))
	{
		DeduceFromMatch(&cMatch);
	}
	cMatch.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter std::initializer_list<T> (or a reference to one) and a
// braced list for it: T is its elements' type.  [temp.deduct.call] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceFromList(CCPPSyntaxName* pcName, CCPPSyntax* pcList)
{
	CCPPTemplate*	pcInitializerList;
	CArraySyntax*	papcElements;
	CCPPSymbol*		pcSymbol;
	SCPP65Type*		psElement;
	size			i;

	pcInitializerList = mpcUnit->GetDesugarings()->InitializerListTemplate();
	if (!pcInitializerList || (pcName->mpcSymbol != pcInitializerList->mpcSymbol) || (pcName->GetLast()->macpTemplateArguments.NumElements() != 1))
	{
		return;
	}
	pcSymbol = GetArgumentSymbol(pcName->GetLast()->macpTemplateArguments.GetPtr(0));
	papcElements = mpcUnit->GetPacks()->ListElements(pcList);
	for (i = 0; pcSymbol && (i < papcElements->NumElements()); i++)
	{
		psElement = mpcUnit->GetTypeChecker()->TypeOf(papcElements->GetPtr(i));
		if (psElement)
		{
			DeduceType(pcSymbol, psElement->WithoutReference()->Unqualified());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pack of the template's is the types, the values or the templates that
// what it is a part of gave it whole (R (*)(P...), or the Ints<I...> of
// Of<Ints<I...> >): the ones it was deduced as before, if it was.
// [temp.deduct.type] 2, 10
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::DeduceWholePack(SCPPBinding* psPack)
{
	SCPPDeducedPack*	psFound;
	size				j;

	for (j = 0; j < mpcTemplate->mpcDeclaration->macpParameters.NumElements(); j++)
	{
		if ((mpcTemplate->mpcDeclaration->ParameterSymbol(j) != psPack->pcParameter) || !mpcUnit->GetArgumentBinder()->IsPackParameter(mpcTemplate->mpcDeclaration, j))
		{
			continue;
		}
		psFound = FindPack(j);
		if (psFound)
		{
			mbConflict |= !(psPack->papsPack ? SameTypes(psFound->papsTypes, psPack->papsPack) : SameValues(psFound->pasValues, psPack->pasPack));
			return;
		}
		psFound = masPacks.Add();
		psFound->uiParameter = j;
		psFound->papsTypes = psPack->papsPack;
		psFound->pasValues = psPack->pasPack;
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the template's parameter uiParameter, a pack, was deduced as
// (masPacks), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPDeducedPack* CCPPDeduction::FindPack(size uiParameter)
{
	size	i;

	for (i = 0; i < masPacks.NumElements(); i++)
	{
		if (masPacks.Get(i)->uiParameter == uiParameter)
		{
			return masPacks.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::SameTypes(CArrayCPP65Types* papsTypes, CArrayCPP65Types* papsOthers)
{
	size	i;

	if (!papsTypes || !papsOthers || (papsTypes->NumElements() != papsOthers->NumElements()))
	{
		return false;
	}
	for (i = 0; i < papsTypes->NumElements(); i++)
	{
		if (!papsTypes->GetPtr(i) || !papsOthers->GetPtr(i) || !papsTypes->GetPtr(i)->Same(papsOthers->GetPtr(i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: an array of values is walked as SameTypes walks one of types; only the walk is shared.
bool CCPPDeduction::SameValues(CArrayCPPTemplateValues* pasValues, CArrayCPPTemplateValues* pasOthers)
{
	size	i;

	if (!pasValues || !pasOthers || (pasValues->NumElements() != pasOthers->NumElements()))
	{
		return false;
	}
	for (i = 0; i < pasValues->NumElements(); i++)
	{
		if (!pasValues->Get(i)->Same(pasOthers->Get(i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A template argument that is a pack expansion of the template's parameter
// packs (T..., I... or Box<T>...) deduces them from the instance's arguments
// from uiFirst on, each by itself.  True if the argument is one.
// [temp.deduct.type] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPDeduction::DeducePack(CCPPSyntax* pcArgument, CArrayCPPBindings* pasArguments, size uiFirst)
{
	CCPPSyntax*				pcPattern;
	CArrayCPPDeducedPacks	asFound;
	SCPPDeducedPack*		psFound;
	CCPPDeduction			cElement;
	size					j;

	if ((pcArgument->GetKind() == CPPS_TypeId) && ((CCPPSyntaxTypeId*)pcArgument)->mbPack)
	{
		pcPattern = pcArgument;
	}
	else if (pcArgument->GetKind() == CPPS_PackExpansionExpression)
	{
		pcPattern = ((CCPPSyntaxPackExpansionExpression*)pcArgument)->mpcPattern;
	}
	else
	{
		return false;
	}
	asFound.Init();
	FindPacks(pcArgument, &asFound);
	for (j = uiFirst; j < pasArguments->NumElements(); j++)
	{
		cElement.Init(mpcUnit, mpcTemplate);
		cElement.DeduceArgument(pcPattern, pasArguments->Get(j));
		DeduceElement(&cElement, &asFound);
		cElement.Kill();
	}
	if (uiFirst < pasArguments->NumElements())
	{
		AddPacks(&asFound);
	}
	for (j = 0; (uiFirst >= pasArguments->NumElements()) && (j < asFound.NumElements()); j++)
	{
		//There are none: the packs are empty.
		psFound = asFound.Get(j);
		if (!FindPack(psFound->uiParameter))
		{
			psFound->papsTypes = psFound->pasValues ? NULL : psFound->papsTypes;
			*masPacks.Add() = *psFound;
		}
	}
	asFound.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol a template argument is just the name of (J or T), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPDeduction::GetArgumentSymbol(CCPPSyntax* pcArgument)
{
	CCPPSyntaxTypeId*			pcTypeId;
	CCPPSyntaxTypeSpecifier*	pcType;

	pcArgument = CPPSkipParentheses(pcArgument);
	if (pcArgument->GetKind() == CPPS_IdExpression)
	{
		return ((CCPPSyntaxIdExpression*)pcArgument)->mpcName->mpcSymbol;
	}
	if (pcArgument->GetKind() != CPPS_TypeId)
	{
		return NULL;
	}
	pcTypeId = (CCPPSyntaxTypeId*)pcArgument;
	if (pcTypeId->mpcDeclarator && ((pcTypeId->mpcDeclarator->NumPointers() > 0) || (pcTypeId->mpcDeclarator->macpSuffixes.NumElements() > 0)))
	{
		return NULL;
	}
	pcType = pcTypeId->mpcSpecifiers ? pcTypeId->mpcSpecifiers->mpcType : NULL;
	if (!pcType || (pcType->GetKind() != CPPS_NamedTypeSpecifier))
	{
		return NULL;
	}
	return ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName->mpcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// None of the declaration's template parameters is deduced yet.  What has none (template <>, an explicit
// specialisation) is more special than any that has.
//
//////////////////////////////////////////////////////////////////////////
void CCPPPatternMatch::Init(CCPPUnit* pcUnit, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	SCPPBinding*	psBinding;
	size			i;

	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcDeclaration = pcDeclaration;
	mpcDeduced = pcUnit->GetInstantiator()->NewBindings();
	masDeferred.Init();
	for (i = 0; i < pcDeclaration->macpParameters.NumElements(); i++)
	{
		psBinding = mpcDeduced->macBindings.Add();
		memset(psBinding, 0, sizeof(SCPPBinding));
		psBinding->pcParameter = pcDeclaration->ParameterSymbol(i);
	}
	miScore = (pcDeclaration->macpParameters.NumElements() == 0) ? 1000 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPPatternMatch::Kill(void)
{
	masDeferred.Kill();
	mpcDeduced = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a specialisation's template arguments (papcPattern, X<T*, int>'s)
// match pcArguments, an instance's, with every one of its type parameters
// deduced (IsDeduced).  [temp.class.spec.match]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::Match(CArraySyntax* papcPattern, CCPPTemplateArguments* pcArguments)
{
	return MatchPattern(papcPattern, pcArguments) && IsDeduced();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a type written with the parameters (an alias template's, T* of
// template<class T> using Ptr = T*;) is psType for some arguments.  A
// parameter the type doesn't show (T of template<class T, class U> using
// Second = V<U>;) is left without one.  [temp.alias] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchTypeId(CCPPSyntaxTypeId* pcPattern, SCPP65Type* psType)
{
	return MatchType(pcPattern, psType) && MatchDeferred();
}


//////////////////////////////////////////////////////////////////////////
//
// The same for a function template's parameter (its specifiers and
// declarator) and its argument's type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchParameter(CCPPSyntaxParameter* pcParameter, SCPP65Type* psType)
{
	return MatchType(pcParameter, psType) && MatchDeferred();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every parameter for a type or a template was deduced, and the types the parameters
// are only used in (left until they were known: MatchDeferred) are their
// arguments'.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::IsDeduced(void)
{
	CCPPSymbol*		pcSymbol;
	SCPPBinding*	psBinding;
	size			i;

	for (i = 0; i < mpcDeduced->macBindings.NumElements(); i++)
	{
		psBinding = mpcDeduced->macBindings.Get(i);
		pcSymbol = psBinding->pcParameter;
		if (pcSymbol && (pcSymbol->meKind != CPPSK_ValueParameter) && !psBinding->psType && !psBinding->IsPack() && !psBinding->IsTemplate())
		{
			return false;
		}
	}
	return MatchDeferred();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a specialisation's template arguments (papcPattern) match an
// instance's arguments, each of a pack's elements an argument of its own
// (FlattenArguments).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchPattern(CArraySyntax* papcPattern, CCPPTemplateArguments* pcArguments)
{
	CArrayCPPBindings	asArguments;
	bool				bResult;

	asArguments.Init();
	FlattenArguments(pcArguments, &asArguments);
	bResult = MatchArguments(papcPattern, &asArguments);
	asArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a list of patterns (a specialisation's template arguments, or
// the parameters of a function type in one) matches the arguments, one
// each.  The parameters are deduced as they are met; a
// last pattern that expands one of its parameter packs (T...) takes the
// rest of the arguments (MatchPack), as one that is made of them (T*...)
// does (MatchElements).  The score counts how much of the
// arguments' structure the patterns name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchArguments(CArraySyntax* papcPattern, CArrayCPPBindings* pasArguments)
{
	CCPPSyntax*		pcPattern;
	SCPPBinding*	psArgument;
	SCPPBinding*	psBinding;
	SCPPBinding*	psPack;
	CCPPSymbol*		pcSymbol;
	size			i;
	size			k;
	int64			lliValue;

	for (i = 0, k = 0; i < papcPattern->NumElements(); i++)
	{
		pcPattern = papcPattern->GetPtr(i);
		if (IsPackExpansion(pcPattern))
		{
			psPack = ExpandedParameter(pcPattern);
			return (i + 1 == papcPattern->NumElements()) && (psPack ? MatchPack(psPack, pasArguments, k) : MatchElements(pcPattern, pasArguments, k));
		}
		if (k >= pasArguments->NumElements())
		{
			return false;
		}
		psArgument = pasArguments->Get(k++);
		if (psArgument->IsTemplate())
		{
			if (!MatchTemplate(pcPattern, psArgument))
			{
				return false;
			}
			continue;
		}
		if (psArgument->psType)
		{
			if (!MatchType(pcPattern, psArgument->psType))
			{
				return false;
			}
			continue;
		}

		//A non-type argument: a parameter of the specialisation takes it, a constant must equal it.
		pcSymbol = (pcPattern->GetKind() == CPPS_IdExpression) ? ((CCPPSyntaxIdExpression*)pcPattern)->mpcName->mpcSymbol : NULL;
		psBinding = pcSymbol ? mpcDeduced->FindOwn(pcSymbol) : NULL;
		if (psBinding)
		{
			if (!DeduceValue(psBinding, &psArgument->sValue))
			{
				return false;
			}
			continue;
		}
		if (psArgument->sValue.IsAddress() ? !mpcUnit->GetTemplateEntities()->Matches(pcPattern, &psArgument->sValue) : (psArgument->sValue.psEntity || !mpcUnit->GetFolder()->Constant(pcPattern, &lliValue) || (lliValue != psArgument->sValue.lliValue)))
		{
			return false;
		}
		miScore++;
	}
	return k == pasArguments->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's arguments one per element: a pack's types, values or
// templates are each an argument.
//
//////////////////////////////////////////////////////////////////////////
void CCPPPatternMatch::FlattenArguments(CCPPTemplateArguments* pcArguments, CArrayCPPBindings* pasArguments)
{
	SCPPBinding*	psBinding;
	SCPPBinding*	psElement;
	size			i;
	size			j;

	for (i = 0; i < pcArguments->macBindings.NumElements(); i++)
	{
		psBinding = pcArguments->macBindings.Get(i);
		if (!psBinding->IsPack())
		{
			*pasArguments->Add() = *psBinding;
			continue;
		}
		for (j = 0; j < psBinding->PackSize(); j++)
		{
			psElement = pasArguments->Add();
			*psElement = *psBinding;
			psElement->papsPack = NULL;
			psElement->pasPack = NULL;
			psElement->psType = psBinding->papsPack ? psBinding->papsPack->GetPtr(j) : NULL;
			if (psBinding->pasPack)
			{
				psElement->SetElement(psBinding->pasPack->Get(j));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The specifiers and the declarator (NULL if it has none) of a pattern
// for a type: a template argument that is a type-id, or a parameter of a
// function type.  False if the pattern is neither.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::PatternParts(CCPPSyntax* pcPattern, CCPPSyntaxDeclSpecifiers** ppcSpecifiers, CCPPSyntaxDeclarator** ppcDeclarator)
{
	if (pcPattern->GetKind() == CPPS_TypeId)
	{
		*ppcSpecifiers = ((CCPPSyntaxTypeId*)pcPattern)->mpcSpecifiers;
		*ppcDeclarator = ((CCPPSyntaxTypeId*)pcPattern)->mpcDeclarator;
		return *ppcSpecifiers != NULL;
	}
	if (pcPattern->GetKind() == CPPS_Parameter)
	{
		*ppcSpecifiers = ((CCPPSyntaxParameter*)pcPattern)->mpcSpecifiers;
		*ppcDeclarator = ((CCPPSyntaxParameter*)pcPattern)->mpcDeclarator;
		return *ppcSpecifiers != NULL;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pattern is a pack expansion: T..., N... or, of a function
// type's parameters, A... (the declarator has the dots).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::IsPackExpansion(CCPPSyntax* pcPattern)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxDeclarator*		pcDeclarator;

	if (pcPattern->GetKind() == CPPS_PackExpansionExpression)
	{
		return true;
	}
	if (!PatternParts(pcPattern, &pcSpecifiers, &pcDeclarator))
	{
		return false;
	}
	return ((pcPattern->GetKind() == CPPS_TypeId) && ((CCPPSyntaxTypeId*)pcPattern)->mbPack) || (pcDeclarator && pcDeclarator->IsPack());
}


//////////////////////////////////////////////////////////////////////////
//
// The binding of the parameter pack a pack expansion
// expands, if that is all it is (T..., not T*... or X<int>...), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPBinding* CCPPPatternMatch::ExpandedParameter(CCPPSyntax* pcPattern)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntax*					pcExpression;

	if (PatternParts(pcPattern, &pcSpecifiers, &pcDeclarator))
	{
		if (!NamedType(pcSpecifiers) || NamedType(pcSpecifiers)->mpcName->GetLast()->mbTemplateArguments || (pcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)) ||
			(pcDeclarator && ((pcDeclarator->NumPointers() > 0) || pcDeclarator->mpcNested || (pcDeclarator->macpSuffixes.NumElements() > 0))))
		{
			return NULL;
		}
		return mpcDeduced->FindOwn(NamedType(pcSpecifiers)->mpcName->mpcSymbol);
	}
	pcExpression = ((CCPPSyntaxPackExpansionExpression*)pcPattern)->mpcPattern->WithoutParentheses();
	if (pcExpression->GetKind() != CPPS_IdExpression)
	{
		return NULL;
	}
	return mpcDeduced->FindOwn(((CCPPSyntaxIdExpression*)pcExpression)->mpcName->mpcSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// The type specifiers name by a name (T, X<T>, typename T::Type), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNamedTypeSpecifier* CCPPPatternMatch::NamedType(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	return (pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_NamedTypeSpecifier)) ? (CCPPSyntaxNamedTypeSpecifier*)pcSpecifiers->mpcType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameter pack psPack takes the arguments from uiFirst on: all
// types for a type pack, all values for a non-type pack, and all templates
// it takes for one of templates.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchPack(SCPPBinding* psPack, CArrayCPPBindings* pasArguments, size uiFirst)
{
	SCPPBinding*	psArgument;
	bool			bTemplates;
	bool			bTypes;
	size			k;

	bTemplates = psPack->pcParameter && (psPack->pcParameter->meKind == CPPSK_TemplateTemplateParameter);
	bTypes = psPack->pcParameter && !bTemplates && (psPack->pcParameter->meKind != CPPSK_ValueParameter);
	if (bTypes)
	{
		psPack->papsPack = mpcUnit->GetPacks()->NewPack();
	}
	else
	{
		psPack->pasPack = mpcUnit->GetPacks()->NewValuePack();
	}
	for (k = uiFirst; k < pasArguments->NumElements(); k++)
	{
		psArgument = pasArguments->Get(k);
		if (((psArgument->psType != NULL) != bTypes) || (psArgument->IsTemplate() != bTemplates) || (bTemplates && !ParameterTakes(psPack->pcParameter, psArgument)))
		{
			return false;
		}
		if (bTypes)
		{
			psPack->papsPack->Add(psArgument->psType);
		}
		else if (bTemplates)
		{
			mpcUnit->GetTemplateEntities()->Template(psArgument, psPack->pasPack->Add());
		}
		else
		{
			*psPack->pasPack->Add() = psArgument->sValue;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The packs a pattern that is expanded is made of (T of T*..., K and V of
// Pair<K, V>...) take an element each from every argument from uiFirst on,
// which the pattern must match.  [temp.deduct.type] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchElements(CCPPSyntax* pcPattern, CArrayCPPBindings* pasArguments, size uiFirst)
{
	CArraySize				auiPacks;
	CArrayCPPDeducedPacks	asFound;
	SCPPDeducedPack*		psFound;
	size					uiDeferred;
	size					i;
	size					k;
	bool					bResult;

	auiPacks.Init();
	asFound.Init();
	mpcUnit->GetPacks()->FindTemplatePacks(pcPattern, mpcDeclaration, &auiPacks);
	for (i = 0; i < auiPacks.NumElements(); i++)
	{
		psFound = asFound.Add();
		psFound->uiParameter = auiPacks.GetValue(i);
		psFound->papsTypes = mpcUnit->GetPacks()->NewPack();
		psFound->pasValues = mpcUnit->GetPacks()->NewValuePack();
	}
	bResult = asFound.NumElements() > 0;
	uiDeferred = masDeferred.NumElements();
	for (k = uiFirst; bResult && (k < pasArguments->NumElements()); k++)
	{
		//What can only be worked out later would be with the packs, not their elements: the int of X<int>... can.
		bResult = pasArguments->Get(k)->psType && MatchType(pcPattern, pasArguments->Get(k)->psType) && !DefersPack(uiDeferred);
		for (i = 0; i < asFound.NumElements(); i++)
		{
			bResult &= TakeElement(mpcDeduced->macBindings.Get(asFound.Get(i)->uiParameter), asFound.Get(i));
		}
	}
	for (i = 0; bResult && (i < asFound.NumElements()); i++)
	{
		bResult = SamePack(mpcDeduced->macBindings.Get(asFound.Get(i)->uiParameter), asFound.Get(i));
	}
	asFound.Kill();
	auiPacks.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the patterns left from uiFirst on until the parameters are
// known names one of the packs.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::DefersPack(size uiFirst)
{
	CArraySize	auiPacks;
	size		i;
	bool		bPack;

	auiPacks.Init();
	for (i = uiFirst; i < masDeferred.NumElements(); i++)
	{
		mpcUnit->GetPacks()->FindTemplatePacks(masDeferred.Get(i)->pcPattern, mpcDeclaration, &auiPacks);
	}
	bPack = auiPacks.NumElements() > 0;
	auiPacks.Kill();
	return bPack;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves what one argument gave a pack to the elements found for it.  False
// if it is a pack of types and there was none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::TakeElement(SCPPBinding* psPack, SCPPDeducedPack* psFound)
{
	SCPP65Type*	psType;

	psType = psPack->psType;
	psFound->papsTypes->Add(psType);
	if (psPack->IsTemplate())
	{
		mpcUnit->GetTemplateEntities()->Template(psPack, &psPack->sValue);
	}
	*psFound->pasValues->Add() = psPack->sValue;
	psPack->psType = NULL;
	psPack->sValue.Set(0);
	psPack->SetTemplate(NULL);
	psPack->bDeduced = false;
	return psType || (psPack->pcParameter && (psPack->pcParameter->meKind == CPPSK_ValueParameter));
}


//////////////////////////////////////////////////////////////////////////
//
// The pack is the elements found for it, which must be the ones it has if
// another pattern gave it some.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::SamePack(SCPPBinding* psPack, SCPPDeducedPack* psFound)
{
	size	i;
	bool	bSame;

	if (!psPack->IsPack())
	{
		if (psPack->pcParameter && ((psPack->pcParameter->meKind == CPPSK_ValueParameter) || (psPack->pcParameter->meKind == CPPSK_TemplateTemplateParameter)))
		{
			psPack->pasPack = psFound->pasValues;
		}
		else
		{
			psPack->papsPack = psFound->papsTypes;
		}
		return true;
	}
	bSame = psPack->PackSize() == psFound->papsTypes->NumElements();
	for (i = 0; bSame && (i < psPack->PackSize()); i++)
	{
		bSame = psPack->papsPack ? psPack->papsPack->GetPtr(i)->Same(psFound->papsTypes->GetPtr(i)) : psPack->pasPack->Get(i)->Same(psFound->pasValues->Get(i));
	}
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an array bound in a pattern matches an array's (iCount, 0 for an
// unknown bound): none matches only an unknown bound; one of the
// specialisation's parameters takes a known one; a constant must equal it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchBound(CCPPSyntax* pcSize, int iCount)
{
	CCPPSymbol*		pcSymbol;
	SCPPBinding*		psBinding;
	SCPPTemplateValue	sCount;
	int64				lliValue;

	if (!pcSize)
	{
		return iCount == 0;
	}
	if (iCount == 0)
	{
		return false;
	}
	pcSize = CPPSkipParentheses(pcSize);
	pcSymbol = (pcSize->GetKind() == CPPS_IdExpression) ? ((CCPPSyntaxIdExpression*)pcSize)->mpcName->mpcSymbol : NULL;
	psBinding = pcSymbol ? mpcDeduced->FindOwn(pcSymbol) : NULL;
	if (psBinding)
	{
		sCount.Set(iCount);
		return DeduceValue(psBinding, &sCount);
	}
	return mpcUnit->GetFolder()->Constant(pcSize, &lliValue) && (lliValue == iCount);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pattern for a type matches a type argument: T, const T,
// volatile T, const volatile T, a
// class template's instance X<T>, an instance C<T> of a template the
// specialisation has for a parameter, and what a declarator makes of one (T*,
// T&, T[N], T[], R(A...), R (*)(A), M C::*, R (C::*)(A...) const), each of
// the parameters taking what stands where it is written.
// A type that names none of them where one can be deduced from (int,
// typename T::Type, an alias template's Void<T>) is the argument once they
// are known (MatchDeferred).  [temp.deduct.type] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchType(CCPPSyntax* pcPattern, SCPP65Type* psArgument)
{
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxNamedTypeSpecifier*	pcNamed;
	CCPPSyntaxNameComponent*		pcComponent;
	SCPPBinding*					psBinding;
	SCPPDeferredPattern*			psDeferred;
	CCPPTemplate*					pcTemplate;
	CArraySyntax*					papcArguments;
	CCPPSyntaxAliasDeclaration*		pcAlias;
	SCPP65Type*						psType;
	SCPPBinding						sTemplate;
	bool							bMatches;

	psType = psArgument;
	if (!PatternParts(pcPattern, &pcSpecifiers, &pcDeclarator) || (pcDeclarator && !MatchDeclarator(pcDeclarator, &psType)))
	{
		return false;
	}
	if (pcSpecifiers->muiFlags & CPPDS_CONST)
	{
		//const T matches a const type, T the type without its const.  An array of const elements is const: const T
		//matches const int[2], T taking int[2].  [basic.type.qualifier] 3
		if (!ElementType(psType)->bConst)
		{
			return false;
		}
		psType = WithoutQualifiers(psType, true, false);
		miScore++;
	}
	if (pcSpecifiers->muiFlags & CPPDS_VOLATILE)
	{
		//And volatile T a volatile type (numeric_limits<const volatile T> doesn't match const int).
		if (!ElementType(psType)->bVolatile)
		{
			return false;
		}
		psType = WithoutQualifiers(psType, false, true);
		miScore++;
	}

	//T takes the type.
	pcNamed = NamedType(pcSpecifiers);
	psBinding = pcNamed ? mpcDeduced->FindOwn(pcNamed->mpcName->mpcSymbol) : NULL;
	if (psBinding && (psBinding->pcParameter->meKind == CPPSK_TemplateTemplateParameter))
	{
		//C<T> or C<T...> matches an instance of any class template C can be, which C takes, its arguments matching.  It
		//says less than X<T> (a score of 1 more), and a list with a pack less than one without: a parameter for a template
		//can't stand for itself (CCPPInstantiator::BindAsItself), so the scores order the specialisations.
		if (!pcNamed->mpcName->GetLast()->mbTemplateArguments || !psType->IsClass() || !psType->pcClass->mpcTemplate || psType->bConst || psType->bVolatile)
		{
			return false;
		}
		sTemplate.SetTemplate(NULL);
		sTemplate.pcTemplate = psType->pcClass->mpcTemplate->mpcPrimary;
		if (!DeduceTemplate(psBinding, &sTemplate))
		{
			return false;
		}
		psBinding->psType = psType;
		papcArguments = &pcNamed->mpcName->GetLast()->macpTemplateArguments;
		if ((papcArguments->NumElements() > 0) && IsPackExpansion(papcArguments->GetPtr(papcArguments->NumElements() - 1)))
		{
			miScore--;
		}
		return MatchPattern(papcArguments, psType->pcClass->TemplateArguments());
	}
	if (psBinding)
	{
		return Deduce(psBinding, psType);
	}

	//X<T> matches an instance of the class template X with matching arguments.
	pcComponent = pcNamed ? pcNamed->mpcName->GetLast() : NULL;
	pcTemplate = (pcComponent && pcComponent->mbTemplateArguments && pcComponent->mpcSymbol && (pcComponent->mpcSymbol->meKind == CPPSK_ClassTemplate)) ? mpcUnit->GetInstantiator()->GetTemplate(pcComponent->mpcSymbol) : NULL;
	if (pcTemplate)
	{
		if (!psType->IsClass() || !psType->pcClass->mpcTemplate || (psType->pcClass->mpcTemplate->mpcPrimary != pcTemplate) || psType->bConst || psType->bVolatile)
		{
			return false;
		}
		miScore++;
		return MatchPattern(&pcComponent->macpTemplateArguments, psType->pcClass->TemplateArguments());
	}

	//Al<T>, an alias template's, matches what the alias's own type does, with the arguments that make it so.  [temp.alias] 2
	pcAlias = (pcComponent && pcComponent->mbTemplateArguments) ? CCPPDeduction::AliasDeclaration(pcComponent->mpcSymbol) : NULL;
	if (pcAlias && MatchAlias(pcAlias, &pcComponent->macpTemplateArguments, psType, &bMatches))
	{
		return bMatches;
	}

	psDeferred = masDeferred.Add();
	psDeferred->pcPattern = pcPattern;
	psDeferred->psArgument = psArgument;
	miScore += 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some arguments make the alias template's own type psType, and
// *pbMatches, whether those it is written with match them.  False if none
// do, or if one it is written with, that the alias's type doesn't show, has
// to be a type, Void<typename T::type>: the pattern is then left until the
// parameters are known (MatchDeferred).  Where that is only a parameter's
// name, the T of Second<T, U>, the parameter is left without a type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchAlias(CCPPSyntaxAliasDeclaration* pcAlias, CArraySyntax* papcPattern, SCPP65Type* psType, bool* pbMatches)
{
	CCPPPatternMatch	cAlias;
	CArrayCPPBindings	asArguments;
	CArrayCPPBindings	asShown;
	CArraySyntax		apcShown;
	SCPPBinding*		psArgument;
	size				i;
	bool				bMatched;
	bool				bPack;

	cAlias.Init(mpcUnit, (CCPPSyntaxTemplateDeclaration*)pcAlias->mpcParent);
	asArguments.Init();
	asShown.Init();
	apcShown.Init();
	bMatched = cAlias.MatchTypeId(pcAlias->mpcType, psType);
	if (bMatched)
	{
		FlattenArguments(cAlias.GetDeduced(), &asArguments);
	}
	bPack = false;
	for (i = 0; bMatched && (i < papcPattern->NumElements()); i++)
	{
		//(A pack expansion takes the rest of the arguments.)
		bPack = IsPackExpansion(papcPattern->GetPtr(i));
		psArgument = (i < asArguments.NumElements()) ? asArguments.Get(i) : NULL;
		if (bPack || (psArgument && (psArgument->psType || psArgument->bDeduced || psArgument->IsTemplate())))
		{
			apcShown.Add(papcPattern->GetPtr(i));
		}
		else
		{
			bMatched = CCPPDeduction::ArgumentParameter(papcPattern->GetPtr(i)) != NULL;
		}
		if (bPack)
		{
			break;
		}
	}
	for (i = 0; bMatched && (i < asArguments.NumElements()) && (bPack || (i < papcPattern->NumElements())); i++)
	{
		psArgument = asArguments.Get(i);
		if (psArgument->psType || psArgument->bDeduced || psArgument->IsTemplate())
		{
			*asShown.Add() = *psArgument;
		}
	}
	if (bMatched)
	{
		miScore += cAlias.GetScore();
		*pbMatches = MatchArguments(&apcShown, &asShown);
	}
	apcShown.Kill();
	asShown.Kill();
	asArguments.Kill();
	cAlias.Kill();
	return bMatched;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pattern matches an argument that is a template (S<C, int>'s C):
// one of the parameters takes it, or it is the class or alias template the
// pattern names.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchTemplate(CCPPSyntax* pcPattern, SCPPBinding* psArgument)
{
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxNamedTypeSpecifier*	pcNamed;
	CCPPSymbol*						pcSymbol;
	SCPPBinding*					psBinding;
	SCPPBinding						sNamed;

	pcNamed = PatternParts(pcPattern, &pcSpecifiers, &pcDeclarator) ? NamedType(pcSpecifiers) : NULL;
	pcSymbol = (pcNamed && !pcNamed->mpcName->GetLast()->mbTemplateArguments) ? pcNamed->mpcName->mpcSymbol : NULL;
	if (!pcSymbol)
	{
		return false;
	}
	psBinding = mpcDeduced->FindOwn(pcSymbol);
	if (psBinding)
	{
		return (pcSymbol->meKind == CPPSK_TemplateTemplateParameter) && DeduceTemplate(psBinding, psArgument);
	}
	miScore++;
	return mpcUnit->GetArgumentBinder()->NamedTemplate(&sNamed, pcNamed->mpcName) && sNamed.SameTemplate(psArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the parameters for a template takes the class template, or the
// alias template, which every place it is written must agree on, if its
// parameters are ones the parameter takes.  [temp.arg.template] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::DeduceTemplate(SCPPBinding* psBinding, SCPPBinding* psArgument)
{
	if (psBinding->IsTemplate())
	{
		return psBinding->SameTemplate(psArgument);
	}
	if (!ParameterTakes(psBinding->pcParameter, psArgument))
	{
		return false;
	}
	psBinding->SetTemplate(psArgument);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the template's parameter of the symbol, one for a template, takes
// the one psArgument has.  [temp.arg.template] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::ParameterTakes(CCPPSymbol* pcSymbol, SCPPBinding* psArgument)
{
	CCPPSyntax*	pcParameter;

	pcParameter = pcSymbol->mpcDeclaration;
	return !pcParameter || (pcParameter->GetKind() != CPPS_TypeParameter) || mpcUnit->GetArgumentBinder()->TakesTemplate((CCPPSyntaxTypeParameter*)pcParameter, psArgument, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The type whose const and volatile a type's are: an array's innermost
// element's, any other type itself.  [basic.type.qualifier] 3
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPPatternMatch::ElementType(SCPP65Type* psType)
{
	while (psType->IsArray())
	{
		psType = psType->psBase;
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The type without const (bConst) or volatile (bVolatile), an array's
// taken off its innermost elements.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPPatternMatch::WithoutQualifiers(SCPP65Type* psType, bool bConst, bool bVolatile)
{
	if (psType->IsArray())
	{
		return mpcUnit->GetTypes()->Array(WithoutQualifiers(psType->psBase, bConst, bVolatile), psType->iCount);
	}
	return mpcUnit->GetTypes()->Qualified(psType, psType->bConst && !bConst, psType->bVolatile && !bVolatile);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the parameters takes the type, which every
// place it is written must agree on (X<T, T> isn't X<int, char>).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::Deduce(SCPPBinding* psBinding, SCPP65Type* psType)
{
	if (psBinding->psType)
	{
		return psBinding->psType->Same(psType);
	}
	psBinding->psType = psType;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the parameters that isn't a type takes the value, which every
// place it is written must agree on (S<N, N> isn't S<1, 2>).
// [temp.deduct.type] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::DeduceValue(SCPPBinding* psBinding, SCPPTemplateValue* psValue)
{
	if (psBinding->bDeduced)
	{
		return psBinding->sValue.Same(psValue);
	}
	psBinding->sValue = *psValue;
	psBinding->psType = NULL;
	psBinding->bDeduced = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes what a pattern's declarator makes of its type off the argument's
// (*ppsType), outside in as the declarator applies it last (CCPPDeclarators::
// GetDeclaratorType): a nested declarator, the array and function suffixes
// from the first, then the pointers and references from the last.  False
// if the argument isn't made so.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchDeclarator(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type** ppsType)
{
	CCPPSyntax*		pcSuffix;
	SCPP65Type*		psType;
	size			i;

	if (pcDeclarator->mpcNested && !MatchDeclarator(pcDeclarator->mpcNested, ppsType))
	{
		return false;
	}
	psType = *ppsType;
	for (i = 0; i < pcDeclarator->macpSuffixes.NumElements(); i++)
	{
		pcSuffix = pcDeclarator->macpSuffixes.GetPtr(i);
		if (pcSuffix->GetKind() == CPPS_ArraySuffix)
		{
			//T[N] matches an array, N taking its bound, and T[] an array of unknown bound.
			if (!psType->IsArray() || !MatchBound(((CCPPSyntaxArraySuffix*)pcSuffix)->mpcSize, psType->iCount))
			{
				return false;
			}
		}
		else if ((pcSuffix->GetKind() != CPPS_FunctionSuffix) || !MatchFunction((CCPPSyntaxFunctionSuffix*)pcSuffix, psType))
		{
			return false;
		}
		psType = psType->psBase;
		miScore++;
	}
	for (i = pcDeclarator->NumPointers(); i > 0; i--)
	{
		if (!MatchPointer(pcDeclarator->GetPointer(i - 1), psType))
		{
			return false;
		}
		psType = psType->psBase;
		miScore++;
	}
	*ppsType = psType;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the type is what a pointer operator of a pattern makes: a
// pointer, a reference of its kind, or a pointer to a member of the class
// the operator names (MatchClass).  A pointer's const and volatile are the
// operator's: T* doesn't match int* const, T* const does.
// [temp.deduct.type] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchPointer(CCPPSyntaxPointerOperator* pcOperator, SCPP65Type* psType)
{
	if (((pcOperator->meKind == CPPP_Pointer) || (pcOperator->meKind == CPPP_MemberPointer)) &&
		((psType->bConst != CPPHasKeyword(&pcOperator->macpQualifiers, CT_const, CT___const__)) || (psType->bVolatile != CPPHasKeyword(&pcOperator->macpQualifiers, CT_volatile, CT___volatile__))))
	{
		return false;
	}

	switch (pcOperator->meKind)
	{
	case CPPP_Pointer:
		return psType->IsPointer();
	case CPPP_Reference:
		return psType->IsLvalueReference();
	case CPPP_RValueReference:
		return psType->IsRvalueReference();
	case CPPP_MemberPointer:
		return psType->IsMemberPointer() && pcOperator->mpcClass && MatchClass(pcOperator->mpcClass, psType->pcClass);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class a pointer to a member is of in a pattern (C::*) is
// pcClass: one of the parameters takes it, a class's name
// must be its.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchClass(CCPPSyntaxName* pcName, CCPPClass* pcClass)
{
	SCPPBinding*	psBinding;
	CCPPClass*		pcNamed;

	psBinding = mpcDeduced->FindOwn(pcName->mpcSymbol);
	if (psBinding)
	{
		return Deduce(psBinding, pcClass->mpsType);
	}
	mpcUnit->GetContext()->EnterBindings(NULL);
	mpcDiagnostics->BeginQuiet();
	pcNamed = mpcUnit->GetNames()->GetNameClass(pcName, pcName);
	mpcDiagnostics->EndQuiet();
	mpcUnit->GetContext()->LeaveBindings();
	miScore += 2;
	return pcNamed == pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the type is a function's with the parameters of a pattern's
// function suffix: as many (a pack takes the rest), each matching, with
// the ellipsis, const and volatile the suffix has.  What it returns is
// the pattern's next.  A parameter is matched as it is written: one that
// is declared an array, or const, isn't adjusted first ([dcl.fct] 5).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchFunction(CCPPSyntaxFunctionSuffix* pcSuffix, SCPP65Type* psType)
{
	CArrayCPPBindings	asParameters;
	SCPPBinding*		psParameter;
	size				i;
	bool				bResult;

	if (!psType->IsFunction() || (pcSuffix->mbVariadic != psType->bVariadic) || (pcSuffix->IsConst() != psType->bConstFunction) || (pcSuffix->IsVolatile() != psType->bVolatileFunction))
	{
		return false;
	}
	asParameters.Init();
	for (i = 0; psType->papsParameters && (i < psType->papsParameters->NumElements()); i++)
	{
		psParameter = asParameters.Add();
		memset(psParameter, 0, sizeof(SCPPBinding));
		psParameter->psType = psType->papsParameters->GetPtr(i);
	}
	//(void) is ().  [dcl.fct] 4
	bResult = (pcSuffix->NumParameters() == 0) ? (asParameters.NumElements() == 0) : MatchArguments(&pcSuffix->macpParameters, &asParameters);
	asParameters.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An int, a 0 or a template of its own for each type, value or template
// nothing deduced, and that has no default and is no pack: when templates are
// ordered, one that the types ordered by don't name may stay without.
// [temp.deduct.partial] 11
//
//////////////////////////////////////////////////////////////////////////
void CCPPDeduction::StandIns(void)
{
	CCPPSyntax*	pcParameter;
	size		i;

	for (i = 0; i < mapsDeduced.NumElements(); i++)
	{
		pcParameter = mpcTemplate->mpcDeclaration->macpParameters.GetPtr(i);
		if (mapsDeduced.GetPtr(i) || mpcUnit->GetArgumentBinder()->IsPackParameter(mpcTemplate->mpcDeclaration, i))
		{
			continue;
		}
		if (mpcUnit->GetInstantiator()->ParameterTemplate(pcParameter))
		{
			if (!((CCPPSyntaxTypeParameter*)pcParameter)->mpcDefault)
			{
				mapsDeduced.SetPtr(i, mpcUnit->GetInstantiator()->PlaceholderInstance((CCPPSyntaxTypeParameter*)pcParameter));
			}
			continue;
		}
		if ((pcParameter->GetKind() == CPPS_TypeParameter) ? !((CCPPSyntaxTypeParameter*)pcParameter)->mpcDefault : ((pcParameter->GetKind() == CPPS_Parameter) && !((CCPPSyntaxParameter*)pcParameter)->mpcDefault))
		{
			mapsDeduced.SetPtr(i, &mpcUnit->GetTypes()->msInt);
			masDeduced.Get(i)->Set(0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each pattern that was left until the parameters were known
// (MatchType) is the type of its argument with them:
// Void<typename T::Type> is void for a T that has a Type, and no type at
// all, so no match, for one that hasn't.  [temp.class.spec.match] 2,
// [temp.deduct] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPPatternMatch::MatchDeferred(void)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxDeclarator*		pcDeclarator;
	SCPPDeferredPattern*		psDeferred;
	SCPP65Type*					psType;
	CCPPTemplateArguments*		pcOuter;
	SCPPSubstitution			sSubstitution;
	size						i;
	bool						bResult;

	bResult = true;
	//A member template's parameter may name its class's (void (M::*)(S*) in a class template of S).
	pcOuter = mpcDeduced->mpcOuter;
	if (!pcOuter && (mpcUnit->GetContext()->GetBindings() != mpcDeduced))
	{
		mpcDeduced->mpcOuter = mpcUnit->GetContext()->GetBindings();
	}
	mpcUnit->GetContext()->EnterBindings(mpcDeduced);
	//That a type can't be made of the arguments there are is no failing of what is quiet around it.
	mpcDiagnostics->BeginTrial();
	for (i = 0; bResult && (i < masDeferred.NumElements()); i++)
	{
		psDeferred = masDeferred.Get(i);
		PatternParts(psDeferred->pcPattern, &pcSpecifiers, &pcDeclarator);
		sSubstitution = { NULL, psDeferred->pcPattern, NULL };
		mpcUnit->GetContext()->EnterSubstitution(&sSubstitution);
		psType = mpcUnit->GetDeclarators()->GetType(pcSpecifiers, pcDeclarator, psDeferred->pcPattern);
		mpcUnit->GetContext()->LeaveSubstitution();
		bResult = psType && psType->Same(psDeferred->psArgument);
	}
	mpcDiagnostics->EndTrial();
	mpcUnit->GetContext()->LeaveBindings();
	mpcDeduced->mpcOuter = pcOuter;
	return bResult;
}


CArrayCPP65Types* CCPPDeduction::GetTypes(void) { return &mapsDeduced; }
CArrayCPPTemplateValues* CCPPDeduction::GetValues(void) { return &masDeduced; }
CArrayCPPDeducedPacks* CCPPDeduction::GetPacks(void) { return &masPacks; }
bool CCPPDeduction::HasConflict(void) const { return mbConflict; }
CCPPTemplateArguments* CCPPPatternMatch::GetDeduced(void) const { return mpcDeduced; }
int CCPPPatternMatch::GetScore(void) const { return miScore; }
