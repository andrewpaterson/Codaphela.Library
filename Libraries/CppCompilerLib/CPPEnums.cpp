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
#include "CTInt.h"
#include "CPPUnit.h"
#include "CPPConstants.h"
#include "CPPEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// The unit's diagnostics and types, asked for once.
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcTypes = pcUnit->GetTypes();
	mcSpecialised.Init();
	mcEnumeratorValues.Init();
	mcEnumeratorBodyTypes.Init();
	mcUnnamed.Init();
	mcSymbolsMemory.Init(1024);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::Kill(void)
{
	mcSymbolsMemory.Kill();
	mcUnnamed.Kill();
	mcEnumeratorBodyTypes.Kill();
	mcEnumeratorValues.Kill();
	mcSpecialised.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol of an enum without a name, which the parser declares none for:
// one of no name (-1), in the scope the enum is in, so its type is its own as
// a named one's is.  Made once.  [dcl.enum] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPEnums::UnnamedSymbol(CCPPSyntaxEnumSpecifier* pcSpecifier)
{
	CCPPSymbol**	ppcSymbol;
	CCPPSymbol*		pcSymbol;
	CCPPScope*		pcScope;

	ppcSymbol = mcUnnamed.Get(pcSpecifier);
	if (ppcSymbol)
	{
		return *ppcSymbol;
	}
	pcScope = (pcSpecifier->mpcScope && pcSpecifier->mpcScope->mpcParent) ? pcSpecifier->mpcScope->mpcParent->GetDeclarationScope() : NULL;
	pcSymbol = (CCPPSymbol*)mcSymbolsMemory.Add(sizeof(CCPPSymbol));
	pcSymbol->Init(-1, CPPSK_Enum, pcSpecifier, pcScope);
	pcSymbol->mpcMembers = pcSpecifier->mpcScope;
	mcUnnamed.Put(pcSpecifier, &pcSymbol);
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// An enum's type (pcEnum's, or an unnamed enum's from pcSpecifier).  Its
// underlying type is the one given ("enum E : uint8"), int for a scoped enum,
// or else [dcl.enum] the first of int, unsigned int, long, unsigned long, long
// long and unsigned long long that holds all its enumerators: TRIERROR =
// 0xffffffff makes ETristate an unsigned long on the W65C816, where int is 16
// bits.  pcSpecifier can be NULL or a forward declaration.  An enum in a template is
// each instance's own, worked out with the instance's bindings (InstanceOf).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPEnums::EnumType(CCPPSymbol* pcEnum, CCPPSyntaxEnumSpecifier* pcSpecifier)
{
	SCPP65Type*				psType;
	SCPP65Type**			ppsSpecialised;
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*				pcClass;
	bool					bEnter;

	pcBindings = NULL;
	pcClass = NULL;
	pcEnum = (!pcEnum && pcSpecifier && !pcSpecifier->mpcName) ? UnnamedSymbol(pcSpecifier) : pcEnum;
	if (pcEnum)
	{
		ppsSpecialised = mcSpecialised.Get(pcEnum);
		if (ppsSpecialised)
		{
			return *ppsSpecialised;
		}
		pcBindings = InstanceOf(pcEnum, &pcClass);
		psType = mpcTypes->FindEnum(pcEnum, pcBindings);
		if (psType)
		{
			if (!psType->pcEnumFunction && pcEnum->mpcScope && ((pcEnum->mpcScope->meKind == CPPSC_Function) || (pcEnum->mpcScope->meKind == CPPSC_Block)))
			{
				psType->pcEnumFunction = mpcUnit->GetClosures()->LocalFunction(pcEnum->mpcDeclaration);
			}
			return psType;
		}
	}

	bEnter = pcBindings && (pcBindings != mpcUnit->GetContext()->GetBindings());
	if (bEnter)
	{
		mpcUnit->GetContext()->EnterBindings(pcBindings);
	}
	psType = MakeEnumType(pcEnum, pcSpecifier, pcBindings);
	if (bEnter)
	{
		mpcUnit->GetContext()->LeaveBindings();
	}
	if (pcEnum && psType)
	{
		//One outside templates has no instance, but is named for the local class or class without a name it is in.
		psType->pcEnumClass = pcClass ? pcClass : mpcUnit->GetNames()->EnclosingInstance(pcEnum);
		psType->pcEnumTypedef = (pcSpecifier && (pcEnum->mlliName < 0)) ? CCPPSyntaxSimpleDeclaration::NamingTypedef(pcSpecifier) : NULL;
		if (pcEnum->mpcScope && ((pcEnum->mpcScope->meKind == CPPSC_Function) || (pcEnum->mpcScope->meKind == CPPSC_Block)) && !psType->pcEnumFunction)
		{
			//A local enum is named for its function (CCPPMangler::AppendType).
			psType->pcEnumFunction = mpcUnit->GetClosures()->LocalFunction(pcEnum->mpcDeclaration);
		}
	}
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The bindings of the template instance pcEnum is in (in ppcClass the class
// it is a member of, if it is one), or NULL for an enum in no template.  A
// member of a class template, or of a member class of one, is its instance's
// (CCPPNames::EnclosingInstance); an enum local to a function in a template
// is the instance of the function being written's.  Without an instance in
// use it is the template's own, NULL.  [temp.inst] 1, [temp.mem.class]
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPEnums::InstanceOf(CCPPSymbol* pcEnum, CCPPClass** ppcClass)
{
	CCPPScope*		pcScope;
	CCPPClass*		pcClass;
	bool			bLocal;

	*ppcClass = NULL;
	pcScope = pcEnum->mpcScope;
	if (!pcScope || (pcScope->meKind == CPPSC_Namespace) || IsOutsideTemplates(pcEnum->mpcDeclaration))
	{
		return NULL;
	}
	if (pcScope->meKind == CPPSC_Class)
	{
		pcClass = mpcUnit->GetNames()->EnclosingInstance(pcEnum);
		*ppcClass = pcClass;
		return pcClass ? pcClass->mpcBindings : NULL;
	}

	//A local enum is its function's, though another template's bindings are in use (deducing Id(A)'s E).
	return mpcUnit->GetClosures()->LocalBindings(pcEnum, &bLocal);
}


//////////////////////////////////////////////////////////////////////////
//
// The enum's type (EnumType), made with the bindings in use, the instance's
// (pcBindings).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPEnums::MakeEnumType(CCPPSymbol* pcEnum, CCPPSyntaxEnumSpecifier* pcSpecifier, CCPPTemplateArguments* pcBindings)
{
	SCPP65Type*							psType;
	SCPP65Type*							psBase;
	CCPPSyntaxEnumerator*				pcEnumerator;
	CCPPSymbol**						ppcMember;
	SMapIterator						sIter;
	CCPPSyntax*							pcDeclaration;
	CCPPSyntaxElaboratedTypeSpecifier*	pcOpaque;
	int64								lliValue;
	int64								lliMin;
	int64								lliMax;
	int									iBytes;
	bool								bSigned;
	bool								bNonNegative;
	bool								bUnsigned;
	bool								bAnyUnsigned;
	bool								bHeld;
	SCPP65Type**						ppsValue;
	bool								bScoped;
	bool								bEntered;
	size								i;

	bNonNegative = false;
	//The specifier with the enumerators: the symbol's declaration, or the parent of one of its enumerators.
	if ((!pcSpecifier || !pcSpecifier->mbBody) && pcEnum)
	{
		pcSpecifier = NULL;
		pcDeclaration = pcEnum->mpcDeclaration;
		if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_EnumSpecifier) && ((CCPPSyntaxEnumSpecifier*)pcDeclaration)->mbBody)
		{
			pcSpecifier = (CCPPSyntaxEnumSpecifier*)pcDeclaration;
		}
		else if (pcEnum->mpcMembers && pcEnum->mpcMembers->mcSymbols.StartIteration(&sIter, NULL, NULL, (void**)&ppcMember, NULL) && ppcMember && *ppcMember)
		{
			pcDeclaration = (*ppcMember)->mpcDeclaration;
			if (pcDeclaration && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_EnumSpecifier))
			{
				pcSpecifier = (CCPPSyntaxEnumSpecifier*)pcDeclaration->mpcParent;
			}
		}
	}

	iBytes = mpcTypes->msInt.iBytes;
	bSigned = true;
	psBase = NULL;
	bScoped = pcSpecifier && pcSpecifier->mbScoped;
	if (!pcSpecifier && pcEnum && pcEnum->mpcDeclaration && (pcEnum->mpcDeclaration->GetKind() == CPPS_ElaboratedTypeSpecifier))
	{
		//Only an opaque declaration seen (enum class E : char;): its key and type underneath are the enum's, and the
		//definition must agree with them.  [dcl.enum] 2, 3, 5
		pcOpaque = (CCPPSyntaxElaboratedTypeSpecifier*)pcEnum->mpcDeclaration;
		bScoped = pcOpaque->mbScoped;
		if (pcOpaque->mpcBase)
		{
			psBase = mpcUnit->GetDeclarators()->GetTypeIdType(pcOpaque->mpcBase);
			psBase = (psBase && psBase->IsInteger()) ? psBase->Unqualified() : NULL;
		}
	}
	if (pcSpecifier && pcSpecifier->mpcBase)
	{
		//Fixed: enum E : short is a short underneath, though int is as wide.  Each value given is one of that type's.
		//[dcl.enum] 5
		bEntered = EnterOutsideBindings(pcSpecifier);
		psBase = mpcUnit->GetDeclarators()->GetTypeIdType(pcSpecifier->mpcBase);
		psBase = (psBase && psBase->IsInteger()) ? psBase->Unqualified() : NULL;
		if (psBase)
		{
			FixedEnumerators(pcSpecifier, psBase);
		}
		if (bEntered)
		{
			mpcUnit->GetContext()->LeaveBindings();
		}
		ForgetEnumeratorBodyTypes(pcSpecifier);
	}
	else if (pcSpecifier && !pcSpecifier->mbScoped)
	{
		lliValue = 0;
		lliMin = 0;
		lliMax = 0;
		bNonNegative = true;
		bUnsigned = false;
		bAnyUnsigned = false;
		bHeld = true;
		for (i = 0; i < pcSpecifier->macpEnumerators.NumElements(); i++)
		{
			pcEnumerator = (CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(i);
			if (pcEnumerator->mpcValue && !mpcUnit->GetFolder()->QuietConstant(pcEnumerator->mpcValue, &lliValue))
			{
				//One that can't be worked out here (sizeof(T) in a class template's enum, with no T) leaves it an int:
				//what is wrong with it is said where it is checked (CheckEnumerators).
				break;
			}
			if (!pcEnumerator->mpcValue && (i > 0))
			{
				//One more than the one before it, which may be one only unsigned long long holds, or none.  [dcl.enum] 5
				bHeld &= !bUnsigned || (lliValue != -1);
				bUnsigned |= lliValue == CPPIntegerMost(8, true);
				lliValue = (int64)((uint64)lliValue + 1);
			}
			SetEnumeratorBodyType(pcSpecifier, i, (!pcEnumerator->mpcValue && bUnsigned) ? mpcTypes->Integer(8, false) : NULL);
			if (pcEnumerator->mpcValue)
			{
				ppsValue = mcEnumeratorBodyTypes.Get(pcEnumerator);
				bUnsigned = (lliValue < 0) && ppsValue && !(*ppsValue)->bSigned && ((*ppsValue)->iBytes == 8);
			}
			bAnyUnsigned |= bUnsigned;
			lliMin = (!bUnsigned && (lliValue < lliMin)) ? lliValue : lliMin;
			lliMax = (!bUnsigned && (lliValue > lliMax)) ? lliValue : lliMax;
		}
		ForgetEnumeratorBodyTypes(pcSpecifier);
		bNonNegative = (i == pcSpecifier->macpEnumerators.NumElements()) && (lliMin >= 0);

		if (!bHeld || (bAnyUnsigned && (lliMin < 0)))
		{
			//[dcl.enum] 7
			mpcDiagnostics->ReportOnce(pcSpecifier, "No integer type holds all the enumeration's values");
		}
		else if (bAnyUnsigned)
		{
			iBytes = 8;
			bSigned = false;
		}
		else if ((lliMin >= mpcTypes->msInt.Least()) && (lliMax <= mpcTypes->msInt.Most()))
		{
			//int.
		}
		else if ((lliMin >= 0) && (lliMax <= mpcTypes->msUnsignedInt.Most()))
		{
			bSigned = false;
		}
		else if ((lliMin >= CPPIntegerLeast(4, true)) && (lliMax <= CPPIntegerMost(4, true)))
		{
			iBytes = 4;
		}
		else if ((lliMin >= 0) && (lliMax <= CPPIntegerMost(4, false)))
		{
			iBytes = 4;
			bSigned = false;
		}
		else
		{
			iBytes = 8;
		}
	}

	if (pcEnum)
	{
		psType = mpcTypes->Enum(pcEnum, pcBindings, psBase ? psBase : mpcTypes->Integer(iBytes, bSigned), bScoped);
		psType->bNonNegativeEnum = bNonNegative;
		psType->bFixedEnum = psBase != NULL;
		mpcUnit->GetObserver()->EnumMade(mpcUnit, psType);
		return psType;
	}
	return psBase ? psBase : mpcTypes->Integer(iBytes, bSigned);
}


//////////////////////////////////////////////////////////////////////////
//
// An enumerator's type: its enum's.  While EnumType is working the enum's
// out, the one its value has (SetEnumeratorBodyType), as before the enum's
// closing brace.  pcClass is the class a name finds it in (S<long>::A, s.A),
// whose instance's enum it is.  [dcl.enum] 5, [temp.inst] 1
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPEnums::EnumeratorType(CCPPSymbol* pcSymbol, CCPPClass* pcClass)
{
	CCPPSyntax*					pcEnumerator;
	CCPPSyntaxEnumSpecifier*	pcSpecifier;
	SCPP65Type**				ppsBodyType;
	SCPP65Type*					psType;

	pcEnumerator = pcSymbol->mpcDeclaration;
	if (!pcEnumerator || !pcEnumerator->mpcParent || (pcEnumerator->mpcParent->GetKind() != CPPS_EnumSpecifier))
	{
		return &mpcTypes->msInt;
	}
	ppsBodyType = mcEnumeratorBodyTypes.Get((CCPPSyntaxEnumerator*)pcEnumerator);
	if (ppsBodyType)
	{
		return *ppsBodyType;
	}
	pcSpecifier = (CCPPSyntaxEnumSpecifier*)pcEnumerator->mpcParent;
	if (!pcClass || !pcClass->mpcBindings)
	{
		return EnumType(pcSpecifier->mpcSymbol, pcSpecifier);
	}
	mpcUnit->GetContext()->EnterBindings(pcClass->mpcBindings);
	psType = EnumType(pcSpecifier->mpcSymbol, pcSpecifier);
	mpcUnit->GetContext()->LeaveBindings();
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// An enumerator is one more than the one before it unless it is given a
// value: the nearest one at or before it that is given a value (or the
// first, 0) plus how far before it that one is.  Only that value is worked
// out (GivenEnumeratorValue).  Working out every value before it, each of
// which can name the one before it (urlmon.h's BINDSTATUS_CONNECTING =
// (BINDSTATUS_FINDINGRESOURCE + 1) and so on 78 times), doubled the work
// with each enumerator.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::EnumeratorValue(CCPPSymbol* pcSymbol, int64* plliValue)
{
	CCPPSyntaxEnumerator*		pcEnumerator;
	CCPPSyntaxEnumerator*		pcOther;
	CCPPSyntaxEnumSpecifier*	pcEnum;
	size						i;
	size						uiIndex;
	size						uiValued;
	size						uiNumEnumerators;
	int64						lliValue;

	pcEnumerator = (CCPPSyntaxEnumerator*)pcSymbol->mpcDeclaration;
	if (!pcEnumerator || !pcEnumerator->mpcParent || (pcEnumerator->mpcParent->GetKind() != CPPS_EnumSpecifier))
	{
		return false;
	}
	pcEnum = (CCPPSyntaxEnumSpecifier*)pcEnumerator->mpcParent;

	uiNumEnumerators = pcEnum->macpEnumerators.NumElements();
	for (uiIndex = 0; uiIndex < uiNumEnumerators; uiIndex++)
	{
		if (pcEnum->macpEnumerators.GetPtr(uiIndex) == pcEnumerator)
		{
			break;
		}
	}
	if (uiIndex == uiNumEnumerators)
	{
		return false;
	}

	//Without one given a value at or before it, it is as far from the first as the first's 0.
	lliValue = 0;
	uiValued = 0;
	for (i = uiIndex + 1; i > 0; i--)
	{
		pcOther = (CCPPSyntaxEnumerator*)pcEnum->macpEnumerators.GetPtr(i - 1);
		if (pcOther->mpcValue)
		{
			uiValued = i - 1;
			if (!GivenEnumeratorValue(pcEnum, uiValued, &lliValue))
			{
				return false;
			}
			break;
		}
	}
	*plliValue = lliValue + (int64)(uiIndex - uiValued);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value an enumerator is given in an enum with a fixed underlying type
// (enum E : unsigned char) is one of that type's: an error if not.
// [dcl.enum] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::CheckEnumeratorFits(CCPPSyntaxEnumSpecifier* pcEnum, CCPPSyntaxEnumerator* pcEnumerator, int64 lliValue)
{
	SCPP65Type*	psBase;

	psBase = pcEnum->mpcBase ? mpcUnit->GetDeclarators()->GetTypeIdType(pcEnum->mpcBase) : NULL;
	if (psBase && !mpcUnit->GetArgumentBinder()->ConstantFits(psBase->Unqualified(), lliValue))
	{
		mpcDiagnostics->ReportOnce(pcEnumerator->mpcValue, "The constant's value isn't one of the type it is converted to");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An enum's enumerators when it is declared (pcType, a declaration's
// type, may be anything else): a value given that is definitely no
// constant (it overflows, divides by zero, takes too long ...) is an error
// even if nothing uses it.  One the compiler can't work out yet is left to
// where it is used.  [dcl.enum] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::CheckEnumerators(CCPPSyntax* pcType)
{
	CCPPSyntaxEnumSpecifier*	pcSpecifier;
	CCPPSyntaxEnumerator*		pcEnumerator;
	int64						lliValue;
	size						uiErrors;
	size						i;
	bool						bConstant;
	bool						bWide;
	bool						bResult;

	if (!pcType || (pcType->GetKind() != CPPS_EnumSpecifier) || !((CCPPSyntaxEnumSpecifier*)pcType)->mbBody)
	{
		return true;
	}
	pcSpecifier = (CCPPSyntaxEnumSpecifier*)pcType;
	bResult = true;
	bWide = false;
	for (i = 0; i < pcSpecifier->macpEnumerators.NumElements(); i++)
	{
		pcEnumerator = (CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(i);
		if (!pcEnumerator->mpcValue)
		{
			continue;
		}
		mpcDiagnostics->BeginQuiet();
		bConstant = mpcUnit->GetFolder()->Constant(pcEnumerator->mpcValue, &lliValue);
		mpcDiagnostics->EndQuiet();
		bWide |= bConstant && ((lliValue < 0) || (lliValue == CPPIntegerMost(8, true)));
		if (!bConstant && mpcUnit->GetConstants()->IsReasonDefinite())
		{
			bResult &= mpcUnit->GetFolder()->ConstantError(pcEnumerator->mpcValue, "An enumerator's value must be a constant");
		}
	}
	if (bResult && pcSpecifier->mpcSymbol && (pcSpecifier->mpcBase || (bWide && !pcSpecifier->mbScoped)) && !OutsideDeclaration(pcSpecifier))
	{
		//A fixed underlying type holds each value, and some type holds them all without one ([dcl.enum] 7), whether or not the enum is used (EnumType says where one doesn't).
		//[dcl.enum] 5.  A class template's member enum defined outside it is each instance's, and held to that one's type.
		uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
		EnumType(pcSpecifier->mpcSymbol, pcSpecifier);
		bResult = mpcDiagnostics->GetErrors()->NumErrors() == uiErrors;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// template<> enum A<int>::E : int { ... };: A<int>'s E has these enumerators,
// not the ones its class template's has.  It is the type A<int>::E already is,
// with the underlying type it was declared with.  [temp.expl.spec] 1, 6,
// [dcl.enum] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::Specialise(CCPPSyntaxEnumSpecifier* pcSpecifier)
{
	CCPPClass*	pcClass;
	CCPPSymbol*	pcEnum;
	SCPP65Type*	psType;
	SCPP65Type*	psBase;

	pcEnum = pcSpecifier->mpcSymbol ? mpcUnit->GetNames()->MemberToSpecialise(pcSpecifier->mpcName, pcSpecifier, CPPSK_Enum, &pcClass) : NULL;
	if (!pcEnum)
	{
		return false;
	}

	mpcUnit->GetContext()->EnterBindings(pcClass->mpcBindings);
	psType = EnumType(pcEnum, NULL);
	mpcUnit->GetContext()->LeaveBindings();
	psBase = pcSpecifier->mpcBase ? mpcUnit->GetDeclarators()->GetTypeIdType(pcSpecifier->mpcBase) : (pcSpecifier->mbScoped ? &mpcTypes->msInt : NULL);
	psBase = (psBase && psBase->IsInteger()) ? psBase->Unqualified() : NULL;
	if (!psType || !psBase || (psType->iBytes != psBase->iBytes) || (psType->bSigned != psBase->bSigned) || (psType->eInteger != psBase->eInteger))
	{
		return mpcDiagnostics->Error(pcSpecifier, "An enum declared again is scoped as it was, with the same underlying type");
	}
	FixedEnumerators(pcSpecifier, psBase);
	ForgetEnumeratorBodyTypes(pcSpecifier);
	mcSpecialised.Put(pcSpecifier->mpcSymbol, &psType);
	pcClass->mapcSpecialised.Add(pcSpecifier->mpcSymbol);
	return CheckEnumerators(pcSpecifier);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol whose members are the enumerators of an enum's type: an
// explicit specialisation's, for an instance's that is one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPEnums::Definition(SCPP65Type* psEnum)
{
	CCPPSymbol*	pcSpecialised;

	pcSpecialised = psEnum->pcEnumClass ? psEnum->pcEnumClass->FindSpecialised(psEnum->pcEnum->mlliName) : NULL;
	return pcSpecialised ? pcSpecialised : psEnum->pcEnum;
}


//////////////////////////////////////////////////////////////////////////
//
// The values given in an enum with a fixed underlying type, psBase, are that
// type's; its enumerators are of it until its closing brace.  [dcl.enum] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::FixedEnumerators(CCPPSyntaxEnumSpecifier* pcSpecifier, SCPP65Type* psBase)
{
	CCPPSyntaxEnumerator*	pcEnumerator;
	int64					lliValue;
	size					i;

	for (i = 0; i < pcSpecifier->macpEnumerators.NumElements(); i++)
	{
		pcEnumerator = (CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(i);
		if (pcEnumerator->mpcValue && mpcUnit->GetFolder()->Constant(pcEnumerator->mpcValue, &lliValue))
		{
			CheckEnumeratorFits(pcSpecifier, pcEnumerator, lliValue);
		}
		SetEnumeratorBodyType(pcSpecifier, i, psBase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The value enumerator uiEnumerator of pcEnum is given (it has one).  In an
// enum outside every template its value doesn't depend on the bindings it
// is asked in, so it is folded once and kept, and the values given before
// it are folded first, in order: one that names the enumerator before it
// then finds that value kept.  Folded within each other instead, urlmon.h's
// 78 BINDSTATUS_s (each the one before + 1) went 78 folds deep, which ran
// Debug's stack out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::GivenEnumeratorValue(CCPPSyntaxEnumSpecifier* pcEnum, size uiEnumerator, int64* plliValue)
{
	CCPPSyntaxEnumerator*	pcEnumerator;
	CCPPSyntaxEnumerator*	pcBefore;
	int64*					plliKept;
	int64					lliBefore;
	size					i;

	pcEnumerator = (CCPPSyntaxEnumerator*)pcEnum->macpEnumerators.GetPtr(uiEnumerator);
	if (!IsOutsideTemplates(pcEnum))
	{
		return FoldEnumeratorValue(pcEnum, pcEnumerator, plliValue);
	}

	plliKept = mcEnumeratorValues.Get(pcEnumerator);
	if (plliKept)
	{
		*plliValue = *plliKept;
		return true;
	}
	for (i = 0; i < uiEnumerator; i++)
	{
		pcBefore = (CCPPSyntaxEnumerator*)pcEnum->macpEnumerators.GetPtr(i);
		if (pcBefore->mpcValue && !mcEnumeratorValues.HasKey(pcBefore) && FoldEnumeratorValue(pcEnum, pcBefore, &lliBefore))
		{
			mcEnumeratorValues.Put(pcBefore, &lliBefore);
		}
	}
	if (!FoldEnumeratorValue(pcEnum, pcEnumerator, plliValue))
	{
		return false;
	}
	mcEnumeratorValues.Put(pcEnumerator, plliValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member enum of a class template that is defined outside it
// (template<class U> enum A<U>::E : int { e = sizeof(U) }) names its own
// declaration's parameters, so what it is written with is worked out with
// the instance's arguments bound to those (CCPPInstantiator::RenameBindings).
// False, and nothing entered, for any other enum; the caller leaves the
// bindings when it is true.  [temp.mem.enum] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::EnterOutsideBindings(CCPPSyntaxEnumSpecifier* pcEnum)
{
	CCPPSyntaxTemplateDeclaration*	pcOutside;
	CCPPClass*						pcClass;

	pcOutside = OutsideDeclaration(pcEnum);
	if (!pcOutside || !pcEnum->mpcSymbol)
	{
		return false;
	}
	InstanceOf(pcEnum->mpcSymbol, &pcClass);
	if (!pcClass || !pcClass->mpcBindings)
	{
		return false;
	}
	mpcUnit->GetContext()->EnterBindings(mpcUnit->GetInstantiator()->RenameBindings(pcClass, pcOutside));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value pcEnumerator (of pcEnum) is given, folded, and checked against
// the enum's fixed type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::FoldEnumeratorValue(CCPPSyntaxEnumSpecifier* pcEnum, CCPPSyntaxEnumerator* pcEnumerator, int64* plliValue)
{
	bool	bEntered;
	bool	bFolded;

	bEntered = EnterOutsideBindings(pcEnum);
	bFolded = mpcUnit->GetFolder()->Constant(pcEnumerator->mpcValue, plliValue);
	if (bFolded)
	{
		CheckEnumeratorFits(pcEnum, pcEnumerator, *plliValue);
	}
	if (bEntered)
	{
		mpcUnit->GetContext()->LeaveBindings();
	}
	return bFolded;
}


//////////////////////////////////////////////////////////////////////////
//
// The template declaration that defines pcEnum outside its class template
// (its name is qualified: enum A<U>::E), or NULL for an enum defined in
// its class or in no template.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPEnums::OutsideDeclaration(CCPPSyntaxEnumSpecifier* pcEnum)
{
	CCPPSyntax*	pcNode;

	if (!pcEnum->mpcName || pcEnum->mpcName->IsSimple())
	{
		return NULL;
	}
	for (pcNode = pcEnum->mpcParent; pcNode; pcNode = pcNode->mpcParent)
	{
		if (pcNode->GetKind() == CPPS_TemplateDeclaration)
		{
			return (((CCPPSyntaxTemplateDeclaration*)pcNode)->macpParameters.NumElements() > 0) ? (CCPPSyntaxTemplateDeclaration*)pcNode : NULL;
		}
		if ((pcNode->GetKind() != CPPS_DeclSpecifiers) && (pcNode->GetKind() != CPPS_SimpleDeclaration))
		{
			return NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in no template declaration and no lambda (a generic
// lambda is a template too): what it means can't depend on bindings.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPEnums::IsOutsideTemplates(CCPPSyntax* pcNode)
{
	ECPPSyntax	eKind;

	for (; pcNode; pcNode = pcNode->mpcParent)
	{
		eKind = pcNode->GetKind();
		if ((eKind == CPPS_TemplateDeclaration) || (eKind == CPPS_LambdaExpression))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Enumerator uiEnumerator of pcSpecifier (its value, if it has one, just
// folded) has its type until the enum's is made: psFixed (the underlying
// type given), else its value's, else the one before it's (int for the
// first).  The enumerators after it, whose values may name it, then type
// it without working out the enum's type within the enum's type.
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::SetEnumeratorBodyType(CCPPSyntaxEnumSpecifier* pcSpecifier, size uiEnumerator, SCPP65Type* psFixed)
{
	CCPPSyntaxEnumerator*	pcEnumerator;
	SCPP65Type**			ppsBefore;
	SCPP65Type*				psType;

	pcEnumerator = (CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(uiEnumerator);
	psType = psFixed;
	if (!psType && pcEnumerator->mpcValue)
	{
		psType = mpcUnit->GetFolder()->ConstantTypeOf(pcEnumerator->mpcValue);
	}
	if (!psType && (uiEnumerator > 0))
	{
		ppsBefore = mcEnumeratorBodyTypes.Get((CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(uiEnumerator - 1));
		psType = ppsBefore ? *ppsBefore : NULL;
	}
	if (!psType)
	{
		psType = &mpcTypes->msInt;
	}
	mcEnumeratorBodyTypes.Put((CCPPSyntaxEnumerator*)pcEnumerator, &psType);
}


//////////////////////////////////////////////////////////////////////////
//
// pcSpecifier's enumerators have its type again (EnumType has made it).
//
//////////////////////////////////////////////////////////////////////////
void CCPPEnums::ForgetEnumeratorBodyTypes(CCPPSyntaxEnumSpecifier* pcSpecifier)
{
	size	i;

	for (i = 0; i < pcSpecifier->macpEnumerators.NumElements(); i++)
	{
		mcEnumeratorBodyTypes.Remove((CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(i));
	}
}
