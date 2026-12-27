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
#include "CPP65Type.h"
#include "CPPClass.h"
#include "CPPVariable.h"
#include "CPPTemplate.h"


//Templates and the arguments they are instantiated with.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateArguments::Init(void)
{
	macBindings.Init();
	mpcOuter = NULL;
	mpcClass = NULL;
	mbSelf = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every parameter stands for itself, here and in what these are
// in: the template as it is written.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateArguments::IsSelf(void)
{
	CCPPTemplateArguments*	pcArguments;

	for (pcArguments = this; pcArguments; pcArguments = pcArguments->mpcOuter)
	{
		if (!pcArguments->mbSelf)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateArguments::Kill(void)
{
	macBindings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an argument is the unit's own, so that the instance is too: its
// name is another instance's in another unit.  [basic.link] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateArguments::HasUnitArgument(void)
{
	size	i;

	for (i = 0; i < macBindings.NumElements(); i++)
	{
		if (macBindings.Get(i)->IsUnit())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the parameter is bound to is the unit's own: a type
// (SCPP65Type::IsUnitType), what is named by address, one of a pack's, or
// a template in a namespace without a name.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPBinding::IsUnit(void) const
{
	size	i;

	if (sValue.IsUnit() || (psType && psType->IsUnitType()))
	{
		return true;
	}
	for (i = 0; papsPack && (i < papsPack->NumElements()); i++)
	{
		if (papsPack->GetPtr(i)->IsUnitType())
		{
			return true;
		}
	}
	for (i = 0; pasPack && (i < pasPack->NumElements()); i++)
	{
		if (pasPack->Get(i)->IsUnit())
		{
			return true;
		}
	}
	return (pcTemplate && pcTemplate->mpcSymbol->mpcScope->IsInUnnamedNamespace()) || (pcAlias && pcAlias->mpcScope->IsInUnnamedNamespace());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is a template: a class template or an alias template.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPBinding::IsTemplate(void) const
{
	return pcTemplate || pcAlias;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two are one template: a member's is each instance's own, so
// O<int>::A isn't O<long>::A.  [temp.type] 1
//
//////////////////////////////////////////////////////////////////////////
bool SCPPBinding::SameTemplate(const SCPPBinding* psOther) const
{
	return (pcTemplate == psOther->pcTemplate) && (pcAlias == psOther->pcAlias) && (pcAliasClass == psOther->pcAliasClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Makes it the template another is, or with NULL none.
//
//////////////////////////////////////////////////////////////////////////
void SCPPBinding::SetTemplate(const SCPPBinding* psOther)
{
	pcTemplate = psOther ? psOther->pcTemplate : NULL;
	pcAlias = psOther ? psOther->pcAlias : NULL;
	pcAliasClass = psOther ? psOther->pcAliasClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes it an element of a pack that isn't of types: a value or a template.
//
//////////////////////////////////////////////////////////////////////////
void SCPPBinding::SetElement(const SCPPTemplateValue* psElement)
{
	sValue = *psElement;
	pcTemplate = psElement->IsTemplate() ? psElement->psEntity->pcTemplate : NULL;
	pcAlias = psElement->IsTemplate() ? psElement->psEntity->pcAlias : NULL;
	pcAliasClass = psElement->IsTemplate() ? psElement->psEntity->pcAliasClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments the alias template sees beside its own: those of
// the instance it is a member of.  NULL if there are none.  [temp.mem] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* SCPPBinding::AliasBindings(void) const
{
	return pcAliasClass ? pcAliasClass->mpcBindings : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is named is the unit's own: another unit's of its name is
// another.  [basic.link] 8
//
//////////////////////////////////////////////////////////////////////////
bool SCPPTemplateEntity::IsUnit(void) const
{
	switch (eKind)
	{
	case CPPTE_Variable:
		return pcVariable->mbInternal;
	case CPPTE_Function:
		return pcFunction->IsUnitFunction();
	case CPPTE_Field:
		return psType->pcClass->IsUnitClass();
	case CPPTE_Template:
		return (pcTemplate ? pcTemplate->mpcSymbol : pcAlias)->mpcScope->IsInUnnamedNamespace();
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The value is a number.
//
//////////////////////////////////////////////////////////////////////////
void SCPPTemplateValue::Set(int64 lliNumber)
{
	lliValue = lliNumber;
	psEntity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two values, of parameters of one type, are the same argument.
// [temp.type] 1
//
//////////////////////////////////////////////////////////////////////////
bool SCPPTemplateValue::Same(const SCPPTemplateValue* psOther) const
{
	return (lliValue == psOther->lliValue) && (psEntity == psOther->psEntity);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is an address, a reference or a pointer to a member: no
// number, nor a parameter that stands for itself, nor a template.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPTemplateValue::IsAddress(void) const
{
	return psEntity && (psEntity->eKind != CPPTE_Parameter) && (psEntity->eKind != CPPTE_Template);
}


bool SCPPTemplateValue::IsTemplate(void) const { return psEntity && (psEntity->eKind == CPPTE_Template); }
bool SCPPTemplateValue::IsUnit(void) const { return psEntity && psEntity->IsUnit(); }


//////////////////////////////////////////////////////////////////////////
//
// A template parameter's binding in these arguments or, if it isn't theirs, in those of the class instance they
// are in, and so on outwards.  NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
SCPPBinding* CCPPTemplateArguments::Find(CCPPSymbol* pcParameter)
{
	CCPPTemplateArguments*	pcArguments;
	SCPPBinding*			psBinding;
	size					i;

	for (pcArguments = this; pcArguments; pcArguments = pcArguments->mpcOuter)
	{
		for (i = 0; i < pcArguments->macBindings.NumElements(); i++)
		{
			psBinding = pcArguments->macBindings.Get(i);
			if (psBinding->pcParameter == pcParameter)
			{
				return psBinding;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The binding of one of a specialisation's parameters, or NULL if pcParameter is
// not one.
//
//////////////////////////////////////////////////////////////////////////
SCPPBinding* CCPPTemplateArguments::FindOwn(CCPPSymbol* pcParameter)
{
	SCPPBinding*	psBinding;
	size			i;

	if (!pcParameter)
	{
		return NULL;
	}
	for (i = 0; i < macBindings.NumElements(); i++)
	{
		psBinding = macBindings.Get(i);
		if (psBinding->pcParameter == pcParameter)
		{
			return psBinding;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplate::Init(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, bool bMember, CCPPScope* pcNamespace)
{
	mpcSymbol = pcSymbol;
	mpcDeclaration = pcDeclaration;
	mpcDefinition = pcDefinition;
	mbMember = bMember;
	mbMemberTemplate = false;
	mpcClass = NULL;
	mpcFriendOf = NULL;
	mbHidden = false;
	mlliName = -1;
	mpcClassDeclaration = NULL;
	mpcDeclarator = NULL;
	mpcSpecifiers = NULL;
	mbStatic = false;
	mpcPrimary = this;
	mpcPattern = NULL;
	mpcOwner = NULL;
	mpcMemberOf = NULL;
	mpcInstance = NULL;
	mbInstances = false;
	mbArguments = false;
	mpcBindings = NULL;
	mszArguments.Init();
	mapcInstances.Init();
	mbAsItself = false;
	mpcNamespace = pcNamespace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplate::Kill(void)
{
	mapcInstances.Kill();
	mszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction is an instance of the function template, once.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplate::AddInstance(CCPPFunction* pcFunction)
{
	if (mapcInstances.Find(pcFunction) == ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcInstances.Add(pcFunction);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction is no instance of the template after all: what it returns
// can't be made with its arguments.  [temp.deduct] 8
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplate::RemoveInstance(CCPPFunction* pcFunction)
{
	size	uiIndex;

	uiIndex = mapcInstances.Find(pcFunction);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcInstances.RemoveAt(uiIndex, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template has this definition from now on, whose parameters it uses:
// pcClassDeclaration is its class template's, as a definition outside the
// class names them, or NULL.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplate::Define(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxTemplateDeclaration* pcClassDeclaration)
{
	mpcDeclaration = pcDeclaration;
	mpcDefinition = pcDefinition;
	mpcClassDeclaration = pcClassDeclaration;
}


//////////////////////////////////////////////////////////////////////////
//
// What kind of template it is, by its definition: CPPS_ClassSpecifier for
// a class template, defined or only declared, CPPS_FunctionDefinition for
// a function template.
//
//////////////////////////////////////////////////////////////////////////
ECPPSyntax CCPPTemplate::DefinitionKind(void)
{
	if (IsDeclaredClass())
	{
		return CPPS_ClassSpecifier;
	}
	return IsFunction() ? CPPS_FunctionDefinition : mpcDefinition->GetKind();
}


//////////////////////////////////////////////////////////////////////////
//
// True if it is a function template: defined, or only declared.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplate::IsFunction(void) const
{
	return mpcDefinition ? (mpcDefinition->GetKind() == CPPS_FunctionDefinition) : (mpcDeclarator != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The class whose template arguments the template's declaration sees: a
// member template's, and the one a friend template is defined in.  NULL if
// there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPTemplate::ClassAround(void) const
{
	return mpcClass ? mpcClass : mpcFriendOf;
}



//////////////////////////////////////////////////////////////////////////
//
// Whether it is an operator's template declared in a namespace, a primary
// one: it has no symbol.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplate::IsOperatorOfNamespace(void) const
{
	return !mpcClass && !mbHidden && !mpcSymbol && !mbMember && (mpcPrimary == this) && IsFunction();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function template has the name of pcOther, another, in one
// class, or in one scope.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplate::IsNamedAs(CCPPTemplate* pcOther) const
{
	if (pcOther->mpcClass)
	{
		return mbMemberTemplate && (mpcClass == pcOther->mpcClass) && (mlliName == pcOther->mlliName);
	}
	if (mbMember || (mpcPrimary != this) || !IsFunction() || !mpcSymbol || !pcOther->mpcSymbol)
	{
		return false;
	}
	return (mpcSymbol->mlliName == pcOther->mpcSymbol->mlliName) && (mpcSymbol->mpcScope == pcOther->mpcSymbol->mpcScope);
}


//////////////////////////////////////////////////////////////////////////
//
// True if it is a class template declared but not (yet) defined.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplate::IsDeclaredClass(void) const
{
	return mpcDefinition && (mpcDefinition->GetKind() == CPPS_ElaboratedTypeSpecifier);
}


//////////////////////////////////////////////////////////////////////////
//
// True if it is an explicit specialisation, template<> struct B<long>, which
// has no parameters: it is of one instance.  [temp.expl.spec] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplate::IsExplicitSpecialisation(void) const
{
	return (mpcPrimary != this) && mpcPattern && mpcDefinition && mpcDeclaration && (mpcDeclaration->macpParameters.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's declarator: its definition's, or for one only
// declared (template<class T> T Twice(T v); and in a class template<class U>
// static char t(int U::*);), its declaration's.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CCPPTemplate::FunctionDeclarator(void)
{
	if (mpcDefinition && (mpcDefinition->GetKind() == CPPS_FunctionDefinition))
	{
		return ((CCPPSyntaxFunctionDefinition*)mpcDefinition)->mpcDeclarator;
	}
	return mpcDeclarator;
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's specifiers, as FunctionDeclarator.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclSpecifiers* CCPPTemplate::FunctionSpecifiers(void)
{
	if (mpcDefinition && (mpcDefinition->GetKind() == CPPS_FunctionDefinition))
	{
		return ((CCPPSyntaxFunctionDefinition*)mpcDefinition)->mpcSpecifiers;
	}
	return mpcSpecifiers;
}


bool SCPPBinding::IsPack(void) const { return (papsPack != NULL) || (pasPack != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// The packs' elements are entered from here, what each binding has now
// being what Kill puts back.
//
//////////////////////////////////////////////////////////////////////////
void CCPPPackElements::Init(CArrayCPPBindingPtrs* papsPacks)
{
	SCPPPackWas*	psWas;
	size			i;

	mpapsPacks = papsPacks;
	masWas.Init();
	for (i = 0; i < papsPacks->NumElements(); i++)
	{
		psWas = masWas.Add();
		psWas->psType = papsPacks->GetPtr(i)->psType;
		psWas->sValue = papsPacks->GetPtr(i)->sValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPPackElements::Kill(void)
{
	size	i;

	for (i = 0; i < masWas.NumElements(); i++)
	{
		mpapsPacks->GetPtr(i)->psType = masWas.Get(i)->psType;
		mpapsPacks->GetPtr(i)->SetElement(&masWas.Get(i)->sValue);
	}
	masWas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Element uiElement of each pack is what its parameter names.
//
//////////////////////////////////////////////////////////////////////////
void CCPPPackElements::Enter(size uiElement)
{
	SCPPBinding*	psPack;
	size			i;

	for (i = 0; i < mpapsPacks->NumElements(); i++)
	{
		psPack = mpapsPacks->GetPtr(i);
		if (psPack->papsPack)
		{
			psPack->psType = psPack->papsPack->GetPtr(uiElement);
		}
		else
		{
			psPack->SetElement(psPack->pasPack->Get(uiElement));
		}
	}
}
size SCPPBinding::PackSize(void) const { return papsPack ? papsPack->NumElements() : (pasPack ? pasPack->NumElements() : 0); }
