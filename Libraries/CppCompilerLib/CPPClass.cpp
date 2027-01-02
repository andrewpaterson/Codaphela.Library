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
#include "CPPScope.h"
#include "CPPTemplate.h"
#include "CPPClass.h"
#include "CPPFunction.h"
#include "CPPLambda.h"
#include "CPPSyntaxEnums.h"


//A class the compiler knows: what it is asked about itself.


//////////////////////////////////////////////////////////////////////////
//
// The class as it is when it has only been named: nothing is known of what is in it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClass::Init(CCPPSymbol* pcSymbol, int64 lliName)
{
	mpcSymbol = pcSymbol;
	mlliName = lliName;
	mpsType = NULL;
	mpcBase = NULL;
	macBases.Init();
	macVirtualBases.Init();
	masBasePaths.Init();
	mbBasePathsKept = false;
	miOwnBytes = 0;
	macUsings.Init();
	macFields.Init();
	mapcMembers.Init();
	mcVtable.Init();
	meState = CPPCS_Declared;
	mpcLayingMember = NULL;
	mbEmpty = false;
	miAlign = 1;
	miAlignas = 0;
	mbUnion = false;
	mbTypeInfo = false;
	mbConstructors = false;
	mpcInheritedBase = NULL;
	mpcDestructor = NULL;
	mpcSpecifier = NULL;
	mpcTemplate = NULL;
	mpcEnclosing = NULL;
	mpcLocalFunction = NULL;
	mpcTypedef = NULL;
	mpcBindings = NULL;
	mpcPrimaryBindings = NULL;
	mszArguments.Init();
	mapcSpecialised.Init();
	msNeeded.Init(this, NULL);
	mbExternInstance = false;
	mbPlaceholder = false;
	mapcMovers[0] = NULL;
	mapcMovers[1] = NULL;
	mabMovers[0] = false;
	mabMovers[1] = false;
	mpcMovingAssignment = NULL;
	mbMovingAssignment = false;
	mbDestroysParts = false;
	mbDestroysPartsKnown = false;
	mpcCopyAssignment = NULL;
	mpcMoveAssignment = NULL;
	mpcDefaultedAssignment = NULL;
	mpcDefaultedMoveAssignment = NULL;
	mpsLambda = NULL;
	mpcDeleting = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPClass::Kill(void)
{
	mapcSpecialised.Kill();
	mszArguments.Kill();
	mcVtable.Kill();
	mapcMembers.Kill();
	macFields.Kill();
	macUsings.Kill();
	masBasePaths.Kill();
	macVirtualBases.Kill();
	macBases.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this class is an instance (of any arguments) of the class template
// pcSymbol names, and not one of the same name in another scope.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsInstanceNamed(CCPPSymbol* pcSymbol)
{
	return !mpcTemplate && (mlliName == pcSymbol->mlliName) && (!mpcSymbol || (mpcSymbol->mpcScope == pcSymbol->mpcScope));
}


//////////////////////////////////////////////////////////////////////////
//
// The virtual base pcBase (direct or not) and where a complete object puts
// it, or NULL if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
SCPPVirtualBase* CCPPClass::GetVirtualBase(CCPPClass* pcBase)
{
	size	i;

	for (i = 0; i < macVirtualBases.NumElements(); i++)
	{
		if (macVirtualBases.Get(i)->pcClass == pcBase)
		{
			return macVirtualBases.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the class's virtual bases pcBase is (its offset's place in the
// class's vtable part, CPP65_VTABLE_VIRTUAL_OFFSET), or -1.
//
//////////////////////////////////////////////////////////////////////////
int CCPPClass::GetVirtualBaseIndex(CCPPClass* pcBase)
{
	size	i;

	for (i = 0; i < macVirtualBases.NumElements(); i++)
	{
		if (macVirtualBases.Get(i)->pcClass == pcBase)
		{
			return (int)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The class and its bases, direct or not, by every way to each, as its
// bases are written: the class itself first, then each base followed by its
// own (depth first, as a complete object's subobjects are made).  What a
// question about the class's bases reads.  The bases as they are resolved:
// the unit resolves them first (CCPPClasses::BasePaths).  Worked out again for
// a class that isn't complete, kept once it is.
//
//////////////////////////////////////////////////////////////////////////
CArrayCPPBasePaths* CCPPClass::BasePaths(void)
{
	if (!mbBasePathsKept)
	{
		masBasePaths.ReInit();
		AddBasePaths(this, 0, NULL, false, true);
		mbBasePathsKept = IsComplete();
	}
	return &masBasePaths;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPClass::AddBasePaths(CCPPClass* pcClass, int iOffset, CCPPClass* pcVirtual, bool bVirtualEdge, bool bPublic)
{
	SCPPBasePath*	psPath;
	SCPPBase*		psBase;
	size			i;

	psPath = masBasePaths.Add();
	psPath->pcClass = pcClass;
	psPath->iOffset = iOffset;
	psPath->pcVirtual = pcVirtual;
	psPath->bVirtualEdge = bVirtualEdge;
	psPath->bPublic = bPublic;
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (psBase->bVirtual)
		{
			AddBasePaths(psBase->pcClass, 0, psBase->pcClass, true, bPublic && (psBase->eAccess == CPPA_Public));
		}
		else
		{
			AddBasePaths(psBase->pcClass, iOffset + psBase->iOffset, pcVirtual, false, bPublic && (psBase->eAccess == CPPA_Public));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcBase is a base of the class, direct or not.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasBase(CCPPClass* pcBase)
{
	CArrayCPPBasePaths*	pasPaths;
	size				i;

	pasPaths = BasePaths();
	for (i = 1; i < pasPaths->NumElements(); i++)
	{
		if (pasPaths->Get(i)->pcClass == pcBase)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// psField, found iOffset into psBase or, if pcVirtual isn't NULL, into that
// virtual base of psBase's: the results FindField has for it.
//
//////////////////////////////////////////////////////////////////////////
static SCPPField* FieldInBase(SCPPField* psField, SCPPBase* psBase, int iOffset, CCPPClass* pcVirtual, int* piOffset, CCPPClass** ppcVirtual)
{
	if (!pcVirtual && !psBase->bVirtual)
	{
		*piOffset = psBase->iOffset + iOffset;
		return psField;
	}

	//Through a virtual base: where it is in the base, which the object says.
	if (!ppcVirtual)
	{
		return NULL;
	}
	*ppcVirtual = pcVirtual ? pcVirtual : psBase->pcClass;
	*piOffset = iOffset;
	return psField;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member of the class is declared where it has been laid out to:
// one after the member being laid out isn't, unless it is a class that is
// declared before it is defined (struct In; In* p; struct In { };), whose
// symbol has the definition.  [basic.scope.class] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsDeclaredSoFar(CCPPSymbol* pcSymbol)
{
	CCPPSyntax*						pcDeclaration;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntax*						pcType;
	size							i;

	pcDeclaration = pcSymbol->mpcDeclaration;
	if (!mpcLayingMember || !pcDeclaration || (pcDeclaration->mpcTree != mpcLayingMember->mpcTree) || (pcDeclaration->miFirstToken <= mpcLayingMember->miLastToken))
	{
		return true;
	}
	for (i = 0; (i < mpcSpecifier->macpMembers.NumElements()) && (mpcSpecifier->macpMembers.GetPtr(i) != mpcLayingMember); i++)
	{
		pcSimple = CCPPSyntaxSimpleDeclaration::Of(mpcSpecifier->macpMembers.GetPtr(i));
		pcType = (pcSimple && pcSimple->mpcSpecifiers) ? pcSimple->mpcSpecifiers->mpcType : NULL;
		if (pcType && (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier) && ((CCPPSyntaxElaboratedTypeSpecifier*)pcType)->mpcName && (((CCPPSyntaxElaboratedTypeSpecifier*)pcType)->mpcName->mpcSymbol == pcSymbol))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The bases a member's name that the class doesn't declare is looked for
// in: those its using-declarations name it in, as they hide the others', or
// else all of them.  [class.member.lookup] 4, [namespace.udecl] 15
//
//////////////////////////////////////////////////////////////////////////
void CCPPClass::GetNamingBases(int64 lliName, CArrayCPPClasses* papcDest)
{
	size	i;

	for (i = 0; i < macUsings.NumElements(); i++)
	{
		if (macUsings.Get(i)->lliName == lliName)
		{
			papcDest->Add(macUsings.Get(i)->pcBase);
		}
	}
	if (papcDest->NumElements() > 0)
	{
		return;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		papcDest->Add(macBases.Get(i)->pcClass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The base that a using-declaration in the class names the member of
// (using Base::k;), NULL if none names it.  [namespace.udecl] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPClass::FindUsingBase(int64 lliName)
{
	size	i;

	for (i = 0; i < macUsings.NumElements(); i++)
	{
		if (macUsings.Get(i)->lliName == lliName)
		{
			return macUsings.Get(i)->pcBase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class declares the name as something that isn't a field, or
// not a static member (bStatic): its bases' members of the name are hidden.
// [class.member.lookup] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HidesBases(int64 lliName, bool bStatic)
{
	CCPPScope*					pcMembers;
	CCPPSymbol*					pcSymbol;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;

	pcMembers = mpcSpecifier ? mpcSpecifier->mpcScope : (mpcSymbol ? mpcSymbol->mpcMembers : NULL);
	pcSymbol = pcMembers ? pcMembers->FindHere(lliName) : NULL;
	if (!pcSymbol || (pcSymbol->meKind != CPPSK_Field))
	{
		return pcSymbol != NULL;
	}
	pcSpecifiers = pcSymbol->DeclSpecifiers();
	return (pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_STATIC)) != bStatic;
}


//////////////////////////////////////////////////////////////////////////
//
// The field of pcBase, a base of the class direct or not, that the name
// finds there: the results FindField has for it.
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPClass::FindFieldThrough(CCPPClass* pcBase, int64 lliName, int* piOffset, CCPPClass** ppcVirtual)
{
	CArrayCPPBasePaths*	pasPaths;
	SCPPBasePath*		psPath;
	SCPPField*			psField;
	CCPPClass*			pcVirtual;
	size				i;
	int					iOffset;

	pcVirtual = NULL;
	psField = pcBase->FindField(lliName, &iOffset, &pcVirtual);
	pasPaths = BasePaths();
	for (i = 1; psField && (i < pasPaths->NumElements()); i++)
	{
		psPath = pasPaths->Get(i);
		if (psPath->pcClass != pcBase)
		{
			continue;
		}
		if (!pcVirtual && !psPath->pcVirtual)
		{
			*piOffset = psPath->iOffset + iOffset;
			return psField;
		}
		if (!ppcVirtual)
		{
			return NULL;
		}
		*ppcVirtual = pcVirtual ? pcVirtual : psPath->pcVirtual;
		*piOffset = pcVirtual ? iOffset : (psPath->iOffset + iOffset);
		return psField;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A field of the class, of an anonymous union or struct in it, or of its bases,
// where the class doesn't declare the name as something else.
// *piOffset is set to its offset in this class.  [class.member.lookup] 4
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPClass::FindField(int64 lliName, int* piOffset, CCPPClass** ppcVirtual)
{
	SCPPField*		psField;
	SCPPField*		psMember;
	SCPPBase*		psBase;
	size			i;
	int				iOffset;
	CCPPClass*		pcVirtual;
	CCPPClass*		pcUsed;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		if (psField->lliName == lliName)
		{
			*piOffset = psField->iOffset;
			return psField;
		}
		if (!psField->pcSymbol && psField->psType->IsClass())
		{
			psMember = psField->psType->pcClass->FindField(lliName, &iOffset);
			if (psMember)
			{
				*piOffset = psField->iOffset + iOffset;
				return psMember;
			}
		}
	}
	if (macBases.NumElements() == 0)
	{
		return NULL;
	}
	pcUsed = FindUsingBase(lliName);
	if (pcUsed)
	{
		return FindFieldThrough(pcUsed, lliName, piOffset, ppcVirtual);
	}
	if (HidesBases(lliName, false))
	{
		return NULL;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		psBase = macBases.Get(i);
		pcVirtual = NULL;
		psField = psBase->pcClass->FindField(lliName, &iOffset, &pcVirtual);
		if (!psField)
		{
			continue;
		}
		return FieldInBase(psField, psBase, iOffset, pcVirtual, piOffset, ppcVirtual);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that declares the field, this one or a base of it: NULL for a
// field of neither (and for one of an anonymous union or struct, which is
// that's).
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPClass::FindFieldClass(SCPPField* psField)
{
	CCPPClass*	pcClass;
	size		i;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		if (macFields.Get(i) == psField)
		{
			return this;
		}
	}
	pcClass = NULL;
	for (i = 0; !pcClass && (i < macBases.NumElements()); i++)
	{
		pcClass = macBases.Get(i)->pcClass->FindFieldClass(psField);
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class whose member the field a name finds in this class is: this
// class, if it or an anonymous union or struct in it declares the field,
// or else the first base, virtual or not, that has it.  NULL if the name
// finds no field.  &D::v of a base B's field is an int B::*.
// [expr.unary.op] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPClass::FindFieldOwner(int64 lliName)
{
	SCPPField*	psField;
	CCPPClass*	pcOwner;
	size		i;
	int			iOffset;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		if ((psField->lliName == lliName) || (!psField->pcSymbol && psField->psType->IsClass() && psField->psType->pcClass->FindField(lliName, &iOffset)))
		{
			return this;
		}
	}
	pcOwner = FindUsingBase(lliName);
	if (pcOwner || HidesBases(lliName, false))
	{
		return pcOwner ? pcOwner->FindFieldOwner(lliName) : NULL;
	}
	for (i = 0; !pcOwner && (i < macBases.NumElements()); i++)
	{
		pcOwner = macBases.Get(i)->pcClass->FindFieldOwner(lliName);
	}
	return pcOwner;
}


//////////////////////////////////////////////////////////////////////////
//
// The field of the class's own that is the one of the name, or the
// anonymous union or struct that it is a member of.  NULL if neither has
// it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: only the loop over the fields is HasMemberMadeByCode's; this finds one by its name.
SCPPField* CCPPClass::FindOwnField(int64 lliName)
{
	SCPPField*	psField;
	size		i;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		if (psField->pcSymbol ? (psField->lliName == lliName) : (psField->psType->IsClass() && psField->psType->pcClass->FindOwnField(lliName)))
		{
			return psField;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the class's direct base of the number.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPClass::BaseType(size uiBase)
{
	return macBases.Get(uiBase)->pcClass->mpsType;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the class's field of the number, or of the elements where it
// is an array, of however many dimensions.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPClass::InnermostFieldType(size uiField)
{
	return macFields.Get(uiField)->psType->InnermostElement();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two names are of members of one union, which holds one of them
// at a time: the class, if it is one, or an anonymous one in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::InOneUnion(int64 lliFirst, int64 lliSecond)
{
	SCPPField*	psFirst;
	SCPPField*	psSecond;

	psFirst = FindOwnField(lliFirst);
	psSecond = FindOwnField(lliSecond);
	if (!psFirst || !psSecond)
	{
		return false;
	}
	if (psFirst != psSecond)
	{
		return mbUnion;
	}
	return !psFirst->pcSymbol && psFirst->psType->pcClass->InOneUnion(lliFirst, lliSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// FindField, for the field a symbol declares, of this class or a base.
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPClass::FindDeclaredField(CCPPSymbol* pcSymbol, int* piOffset, CCPPClass** ppcVirtual)
{
	SCPPField*		psField;
	SCPPField*		psMember;
	SCPPBase*		psBase;
	size			i;
	int				iOffset;
	CCPPClass*		pcVirtual;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		if (psField->pcSymbol == pcSymbol)
		{
			*piOffset = psField->iOffset;
			return psField;
		}
		if (!psField->pcSymbol && psField->psType->IsClass())
		{
			psMember = psField->psType->pcClass->FindDeclaredField(pcSymbol, &iOffset);
			if (psMember)
			{
				*piOffset = psField->iOffset + iOffset;
				return psMember;
			}
		}
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		psBase = macBases.Get(i);
		pcVirtual = NULL;
		psField = psBase->pcClass->FindDeclaredField(pcSymbol, &iOffset, &pcVirtual);
		if (!psField)
		{
			continue;
		}
		return FieldInBase(psField, psBase, iOffset, pcVirtual, piOffset, ppcVirtual);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// FindField, for the field a symbol declares, or where a template's instance
// has none that it does the one of its name: names in templates are not
// always resolved to the instance's fields.
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPClass::FindFieldSymbol(CCPPSymbol* pcSymbol, int* piOffset, CCPPClass** ppcVirtual)
{
	SCPPField*		psField;
	SCPPBase*		psBase;
	size			i;
	int				iOffset;
	CCPPClass*		pcVirtual;

	psField = FindDeclaredField(pcSymbol, piOffset, ppcVirtual);
	if (psField || mpcTemplate)
	{
		return psField ? psField : FindField(pcSymbol->mlliName, piOffset, ppcVirtual);
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		psBase = macBases.Get(i);
		pcVirtual = NULL;
		psField = psBase->pcClass->FindFieldSymbol(pcSymbol, &iOffset, &pcVirtual);
		if (psField)
		{
			return FieldInBase(psField, psBase, iOffset, pcVirtual, piOffset, ppcVirtual);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the class's fields an aggregate initialiser ({1, 2}) can
// give values to: all but its unnamed bit-fields, and of a union's the
// first.  [dcl.init.aggr] 16
//
//////////////////////////////////////////////////////////////////////////
size CCPPClass::NumAggregateFields(void)
{
	size	uiFields;

	for (uiFields = 0; AggregateField(uiFields); uiFields++)
	{
	}
	return uiFields;
}


//////////////////////////////////////////////////////////////////////////
//
// The field an aggregate initialiser's value uiValue (its place in the
// list, from 0) fills, or NULL when the class has no more to fill: its
// fields in order but for its unnamed bit-fields, and of a union the
// first only.  [dcl.init.aggr] 6, 16
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPClass::AggregateField(size uiValue)
{
	size	i;

	if (mbUnion && (uiValue > 0))
	{
		return NULL;
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		if (macFields.Get(i)->IsUnnamedBitField())
		{
			continue;
		}
		if (uiValue == 0)
		{
			return macFields.Get(i);
		}
		uiValue--;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether making an object of the class runs code: a constructor, a vtable pointer
// to set, a base or a field that needs it, or a default member initialiser.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::NeedsConstructor(void)
{
	SCPPField*		psField;
	SCPP65Type*		psType;
	size			i;

	if (mbConstructors || HasVtable())
	{
		return true;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (macBases.Get(i)->pcClass->NeedsConstructor())
		{
			return true;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		if (psField->pcInitialiser)
		{
			return true;
		}
		psType = psField->psType->ElementType();
		if (psType->IsClass() && psType->pcClass->NeedsConstructor())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's default constructor is trivial: the compiler's own,
// also where the class declares it = default, with nothing to do, or one
// that is deleted.
// [class.ctor] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasTrivialDefaultConstructor(void)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psType;
	size			i;
	bool			bDefault;

	bDefault = !mbConstructors;
	for (i = 0; i < mapcMembers.NumElements(); i++)
	{
		pcFunction = mapcMembers.GetPtr(i);
		if ((pcFunction->meKind == CPPFK_Constructor) && !pcFunction->mpcTemplate && (pcFunction->RequiredParameters() == 0))
		{
			if ((!pcFunction->mbImplicit && !pcFunction->mbDeleted) || pcFunction->mbDefaultedAfter)
			{
				//The class's own, or one it only declares, defined = default after the class.  [dcl.fct.def.default] 5
				return false;
			}
			bDefault = true;
		}
	}
	if (!bDefault || HasVtable() || HasVirtualBases())
	{
		return false;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (!macBases.Get(i)->pcClass->HasTrivialDefaultConstructor())
		{
			return false;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psType = InnermostFieldType(i);
		if (macFields.Get(i)->pcInitialiser || (psType->IsClass() && !psType->pcClass->HasTrivialDefaultConstructor()))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether S() and S{} zero an object of the class before its constructor
// is called: its default constructor isn't the program's, which one
// declared = default in the class isn't.  [dcl.init] 8,
// [dcl.fct.def.default] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsZeroedFirst(void)
{
	CCPPFunction*	pcFunction;
	size			i;

	for (i = 0; i < mapcMembers.NumElements(); i++)
	{
		pcFunction = mapcMembers.GetPtr(i);
		if ((pcFunction->meKind == CPPFK_Constructor) && !pcFunction->mpcTemplate && !pcFunction->mpcInherited && (pcFunction->RequiredParameters() == 0))
		{
			return pcFunction->mbImplicit && !pcFunction->mbDefaultedAfter;
		}
	}
	return !mbConstructors;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's destructor is virtual: declared so, or a base's is
// (which makes the class's own virtual, written or not).  [class.dtor] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasVirtualDestructor(void)
{
	size	i;

	if (mpcDestructor && mpcDestructor->mbVirtual)
	{
		return true;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (macBases.Get(i)->pcClass->HasVirtualDestructor())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a const object of the class has a member that can still change, a
// base's or a member's too: one that is mutable, or volatile.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasWritableField(void)
{
	SCPPField*		psField;
	SCPP65Type*		psType;
	size			i;

	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (macBases.Get(i)->pcClass->HasWritableField())
		{
			return true;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		psType = psField->psType->InnermostElement();
		if (psField->bMutable || psType->bVolatile || (psType->IsClass() && psType->pcClass->HasWritableField()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether destroying an object of the class runs code.  While the class is being
// laid out this asks whether its bases or fields need destroying.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::NeedsDestructor(void)
{
	SCPPField*		psField;
	SCPP65Type*		psType;
	size			i;

	if (mpcDestructor)
	{
		return true;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (macBases.Get(i)->pcClass->mpcDestructor)
		{
			return true;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psField = macFields.Get(i);
		psType = psField->psType->ElementType();
		if (psType->IsClass() && psType->pcClass->mpcDestructor)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the class has a move assignment: one it declares (= default too),
// or the compiler's, which it has only if it declares no copy constructor,
// copy assignment, move constructor or destructor (= default counts).
// Without one an rvalue is copy assigned.  [class.copy] 20
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasMoveAssignment(void)
{
	if (GetCopier(true, true, true) || mpcDefaultedMoveAssignment)
	{
		return true;
	}
	if (mpsLambda || GetCopier(true, false, true) || mpcDefaultedAssignment || GetCopier(false, false, true) || GetCopier(false, true, true))
	{
		return false;
	}
	return !(mpcDestructor && mpcDestructor->mpcDeclarator);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the class has a move constructor: one it declares (= default
// too), or the compiler's, which it has only if it declares no copy
// constructor, copy assignment, move assignment or destructor (= default
// counts).  Without one an rvalue is copied.  [class.copy] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasMoveConstructor(void)
{
	if (GetCopier(false, true, true))
	{
		return true;
	}
	if (GetCopier(false, false, true) || GetCopier(true, false, true) || mpcDefaultedAssignment || GetCopier(true, true, true) || mpcDefaultedMoveAssignment)
	{
		return false;
	}
	return !(mpcDestructor && mpcDestructor->mpcDeclarator);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the class declares a constructor that takes one of its objects, to
// copy or to move: making an object from another is then a choice among its
// constructors.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasCopyConstructor(void)
{
	return GetCopier(false, false) || GetCopier(false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The member the class declares that makes one of its objects from another (a
// constructor) or, with bAssignment, gives one the value of another
// (operator=): the one taking the other by T& or const T&, a copy, or with
// bMove by T&&, a move; a copy assignment may take it by value, T.  Any
// other parameters have defaults.  NULL if it declares none.  A template's instance is never one, whatever it takes
// (CCPPOverloads::InstanceCopies).  One declared = default is the compiler's
// (mbImplicit), and found only with bDefaulted: what the class declares, not
// what it says how to do.  [class.copy] 2 and 17
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPClass::GetCopier(bool bAssignment, bool bMove, bool bDefaulted)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psParameter;
	size			i;

	for (i = 0; i < mapcMembers.NumElements(); i++)
	{
		pcFunction = mapcMembers.GetPtr(i);
		if (bAssignment ? (pcFunction->mlliName != CPP_OPERATOR_NAME(CT_Assignment)) : (pcFunction->meKind != CPPFK_Constructor))
		{
			continue;
		}
		if ((pcFunction->mbImplicit && !(bDefaulted && pcFunction->mpcDeclarator)) || pcFunction->mpcTemplate || (pcFunction->mapsParameters.NumElements() == 0) || (pcFunction->RequiredParameters() != 1))
		{
			continue;
		}
		psParameter = pcFunction->mapsParameters.GetPtr(0);
		if (psParameter->IsReference() && (psParameter->bRvalue == bMove) && psParameter->psBase->IsClass() && (psParameter->psBase->pcClass == this))
		{
			return pcFunction;
		}
		if (bAssignment && !bMove && psParameter->IsClass() && (psParameter->pcClass == this))
		{
			return pcFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the class's objects can't be copied or assigned unless it says
// how: it declares a move constructor or a move assignment, which takes
// away the copies the compiler would have written.  [class.copy] 7, 18
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsCopyDeleted(void)
{
	return GetCopier(false, true) || GetCopier(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// True if assigning the class's objects copies their bytes: neither it nor
// its bases and fields have an operator= for their own objects.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsTriviallyAssignable(void)
{
	SCPP65Type*		psType;
	size			i;

	if (GetCopier(true, false) || GetCopier(true, true))
	{
		return false;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (!macBases.Get(i)->pcClass->IsTriviallyAssignable())
		{
			return false;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psType = macFields.Get(i)->psType;
		psType = psType->ElementType();
		if (psType->IsClass() && !psType->pcClass->IsTriviallyAssignable())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if copying the class's objects copies their bytes: neither it nor its bases
// and fields have copy constructors.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsTriviallyCopyable(void)
{
	SCPP65Type*		psType;
	size			i;

	if (HasCopyConstructor())
	{
		return false;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		if (!macBases.Get(i)->pcClass->IsTriviallyCopyable())
		{
			return false;
		}
	}
	for (i = 0; i < macFields.NumElements(); i++)
	{
		psType = macFields.Get(i)->psType;
		psType = psType->ElementType();
		if (psType->IsClass() && !psType->pcClass->IsTriviallyCopyable())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if objects of the class have a vtable pointer, its own or a base's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasVtable(void) const
{
	return mcVtable.HasVtable();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class is polymorphic: it declares or inherits a virtual
// function.  Not the same as having a vtable (HasVtable), which a class
// with a virtual base has too.  [class.virtual] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsPolymorphic(void)
{
	return mcVtable.HasFunctions();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function in the class's vtables (its final overriders) is pure
// virtual: no object of the class can be made.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsAbstract(void)
{
	return mcVtable.HasPure();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction overrides a virtual function of one of the class's bases.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::OverridesBase(CCPPFunction* pcFunction)
{
	return FindOverridden(pcFunction) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The virtual function of one of the class's bases (a final overrider in its
// vtables) that pcFunction overrides, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPClass::FindOverridden(CCPPFunction* pcFunction)
{
	CCPPFunction*	pcOverridden;
	size			i;

	for (i = 0; i < macBases.NumElements(); i++)
	{
		pcOverridden = macBases.Get(i)->pcClass->mcVtable.FindOverridden(pcFunction);
		if (pcOverridden)
		{
			return pcOverridden;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a vtable pointer is in an object of a polymorphic class: its own, else
// the first secondary one's.
//
//////////////////////////////////////////////////////////////////////////
//
// A field of psType declared by pcSymbol (NULL for one with no name: an
// unnamed bit-field, a closure's capture), a bit-field iBitWidth wide (-1
// for one that isn't), not yet placed, with no alignas, no initialiser and
// not mutable.
//
//////////////////////////////////////////////////////////////////////////
void SCPPField::Init(CCPPSymbol* pcSymbol, SCPP65Type* psFieldType, int iFieldBitWidth)
{
	this->pcSymbol = pcSymbol;
	lliName = pcSymbol ? pcSymbol->mlliName : -1;
	psType = psFieldType;
	iOffset = 0;
	iAlign = 0;
	pcInitialiser = NULL;
	bInitialiserChecked = false;
	bMutable = false;
	iBitWidth = iFieldBitWidth;
	iBitOffset = 0;
	iBitPadding = 0;
}


//////////////////////////////////////////////////////////////////////////
int CCPPClass::GetVtablePointerOffset(void)
{
	return mcVtable.GetPointerOffset();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class has a using-declaration of a base's member of the
// name (CCPPClasses::ClassUsing).  [namespace.udecl] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasUsing(int64 lliName)
{
	return FindUsingBase(lliName) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The member of the kind eKind named lliName of the class or of a base, and in ppcClass the class that declares it: a
// base, where the class only has a using-declaration of it ([namespace.udecl] 3).  A specialisation has its own members:
// its symbol is its primary template's, whose members they aren't.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPClass::FindMemberSymbol(int64 lliName, ECPPSymbolKind eKind, CCPPClass** ppcClass)
{
	CCPPScope*	pcMembers;
	CCPPSymbol*	pcSymbol;
	bool		bUsing;
	size		i;

	pcMembers = mpcSpecifier ? mpcSpecifier->mpcScope : (mpcSymbol ? mpcSymbol->mpcMembers : NULL);
	pcSymbol = pcMembers ? pcMembers->FindHere(lliName) : NULL;
	pcSymbol = SpecialisedMember(pcSymbol, lliName, eKind);
	if (pcSymbol && (pcSymbol->meKind == eKind))
	{
		*ppcClass = this;
		bUsing = pcSymbol->mpcScope && (pcSymbol->mpcScope != pcMembers) && (pcSymbol->mpcScope->meKind == CPPSC_Class);
		for (i = 0; bUsing && (i < macBases.NumElements()); i++)
		{
			if (macBases.Get(i)->pcClass->FindMemberSymbol(lliName, eKind, ppcClass) == pcSymbol)
			{
				return pcSymbol;
			}
			*ppcClass = this;
		}
		return pcSymbol;
	}
	for (i = 0; i < macBases.NumElements(); i++)
	{
		pcSymbol = macBases.Get(i)->pcClass->FindMemberSymbol(lliName, eKind, ppcClass);
		if (pcSymbol)
		{
			return pcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the instance has for pcSymbol, its class template's member lliName
// (NULL for none), where the instance's enumerations and nested classes may
// be explicit specialisations: the enumeration's or the class's symbol, or
// an enumerator, and NULL for an enumerator of the template's that the
// instance's hasn't.
// [temp.expl.spec] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPClass::SpecialisedMember(CCPPSymbol* pcSymbol, int64 lliName, ECPPSymbolKind eKind)
{
	CCPPSymbol*	pcEnum;
	CCPPSymbol*	pcEnumerator;
	size		i;

	if ((eKind == CPPSK_Enum) || (eKind == CPPSK_Class))
	{
		pcEnum = FindSpecialised(lliName);
		return pcEnum ? pcEnum : pcSymbol;
	}
	for (i = 0; (eKind == CPPSK_Enumerator) && (i < mapcSpecialised.NumElements()); i++)
	{
		pcEnum = mapcSpecialised.GetPtr(i);
		if (pcEnum->meKind != CPPSK_Enum)
		{
			continue;
		}
		pcEnumerator = ((CCPPSyntaxEnumSpecifier*)pcEnum->mpcDeclaration)->mbScoped ? NULL : pcEnum->mpcMembers->FindHere(lliName);
		if (pcEnumerator)
		{
			return pcEnumerator;
		}
		if (pcSymbol && (pcSymbol->meKind == CPPSK_Enumerator) && pcSymbol->mpcScope->mpcOwner && (pcSymbol->mpcScope->mpcOwner->mlliName == pcEnum->mlliName))
		{
			pcSymbol = NULL;
		}
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisation of the instance's member enumeration or nested
// class lliName, or NULL if it is as the class template has it.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPClass::FindSpecialised(int64 lliName)
{
	size	i;

	for (i = 0; i < mapcSpecialised.NumElements(); i++)
	{
		if (mapcSpecialised.GetPtr(i)->mlliName == lliName)
		{
			return mapcSpecialised.GetPtr(i);
		}
	}
	return NULL;
}


bool SCPPField::IsBitField(void) const { return iBitWidth >= 0; }
bool SCPPField::IsUnnamedBitField(void) const { return (iBitWidth >= 0) && (pcSymbol == NULL); }


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing gives the field a value where a constructor doesn't name
// it in its member initialisers: it has no default member initialiser, and
// it is a reference, or a const object (or an array of them) of a type with
// no constructor of its own, a number say.  [class.base.init] 8,
// [class.ctor] 4
//
//////////////////////////////////////////////////////////////////////////
bool SCPPField::NeedsValue(void) const
{
	SCPP65Type*	psElement;

	if (!pcSymbol || pcInitialiser)
	{
		return false;
	}
	psElement = psType->InnermostElement();
	return psElement->IsReference() || (psElement->bConst && !(psElement->IsClass() && psElement->pcClass->mbConstructors));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field needs a value that nothing but a constructor of the
// class can give it (SCPPField::NeedsValue): with none, its default
// constructor is deleted.  [class.ctor] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::HasFieldNeedingValue(void)
{
	size	i;

	for (i = 0; i < macFields.NumElements(); i++)
	{
		if (macFields.Get(i)->NeedsValue())
		{
			return true;
		}
	}
	return false;
}
bool CCPPClass::IsComplete(void) const { return meState == CPPCS_Complete; }
bool CCPPClass::IsBeingMade(void) const { return (meState == CPPCS_ResolvingBases) || IsLayingOut(); }
bool CCPPClass::IsLayingOut(void) const { return meState == CPPCS_LayingOut; }
bool CCPPClass::HasBases(void) const { return meState >= CPPCS_ResolvingBases; }
bool CCPPClass::HasVirtualBases(void) const { return macVirtualBases.NumElements() > 0; }
bool CCPPClass::IsUnnamed(void) const { return mlliName < 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the class is the unit's own, another unit's of the same name
// being another type, so that its vtable, its type info and its functions
// have labels local to the object: one without a name for linkage, a closure whose
// lambda isn't in a function every unit may write, one in a namespace
// without a name or in a class that is the unit's own, one local to a
// function that is, and a template's instance with an argument that is.
// [basic.link] 4, 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClass::IsUnitClass(void) const
{
	if (mpsLambda)
	{
		return mpsLambda->szName.Empty();
	}
	if (IsUnnamed())
	{
		return !mpcTypedef || mpcTypedef->mpcScope->IsInUnnamedNamespace();
	}
	if ((mpcSymbol && mpcSymbol->mpcScope && mpcSymbol->mpcScope->IsInUnnamedNamespace()))
	{
		return true;
	}
	if ((mpcLocalFunction && mpcLocalFunction->IsUnitFunction()) || (mpcEnclosing && mpcEnclosing->IsUnitClass()))
	{
		return true;
	}
	if (!mpcTemplate)
	{
		return false;
	}
	if (mpcTemplate->mpcPrimary->mpcClass && mpcTemplate->mpcPrimary->mpcClass->IsUnitClass())
	{
		return true;
	}
	return TemplateArguments() && TemplateArguments()->HasUnitArgument();
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments a class template's instance is made for, the primary
// template's: a specialisation's own bindings are of its parameters
// (A<int*>'s T is int where A<T*> is used).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPClass::TemplateArguments(void) const
{
	return mpcPrimaryBindings ? mpcPrimaryBindings : mpcBindings;
}
