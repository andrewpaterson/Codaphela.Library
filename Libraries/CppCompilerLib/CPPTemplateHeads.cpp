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
#include "CPPTemplateHeads.h"
#include "CPPUnit.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateHeads::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
}


//////////////////////////////////////////////////////////////////////////
//
// Each name a function's or a class's definition, or a declaration, gives.
// An explicit instantiation has no heads, and an enumeration's are the
// parser's to check.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::Check(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxTemplateDeclaration*	pcFirst;
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntax*						pcType;
	size							i;
	bool							bResult;

	pcFirst = Head(pcDeclaration);
	for (pcHead = pcFirst; pcHead; pcHead = Head(pcDeclaration))
	{
		if (pcHead->mbInstantiation || !pcHead->mpcDeclaration)
		{
			return true;
		}
		pcDeclaration = pcHead->mpcDeclaration;
	}
	if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcDeclarator;
		return CheckName(pcDeclarator ? pcDeclarator->GetName() : NULL, pcFirst);
	}
	if (pcDeclaration->GetKind() != CPPS_SimpleDeclaration)
	{
		return true;
	}

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
	pcType = pcSimple->mpcSpecifiers ? pcSimple->mpcSpecifiers->mpcType : NULL;
	if (pcType && (pcType->GetKind() == CPPS_ClassSpecifier))
	{
		return CheckName(((CCPPSyntaxClassSpecifier*)pcType)->mpcName, pcFirst);
	}
	bResult = true;
	for (i = 0; i < pcSimple->macpDeclarators.NumElements(); i++)
	{
		if (pcSimple->macpDeclarators.GetPtr(i)->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(i))->mpcDeclarator;
			bResult &= CheckName(pcDeclarator ? pcDeclarator->GetName() : NULL, pcFirst);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The template declaration a declaration is, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPTemplateHeads::Head(CCPPSyntax* pcDeclaration)
{
	return (pcDeclaration && (pcDeclaration->GetKind() == CPPS_TemplateDeclaration)) ? (CCPPSyntaxTemplateDeclaration*)pcDeclaration : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The heads, outermost first, against the parts of the name that have
// template arguments, from the first that follows the last explicit
// specialisation the name is a member of.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::CheckName(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcHead)
{
	CCPPSymbol*	pcSpecialised;
	size		uiComponents;
	size		uiFirst;
	size		i;
	bool		bDependent;
	bool		bInstance;
	bool		bParameters;

	uiComponents = pcName ? pcName->macpComponents.NumElements() : 0;
	if ((uiComponents == 0) || (!pcHead && pcName->IsSimple()))
	{
		return true;
	}
	uiFirst = FirstHeaded(pcName);
	pcSpecialised = (uiFirst > 0) ? pcName->GetComponent(uiFirst - 1)->mpcSymbol : NULL;
	bDependent = false;
	bInstance = false;
	for (i = uiFirst; i < uiComponents; i++)
	{
		if (!NeedsHead(pcName, i))
		{
			continue;
		}
		bParameters = pcName->GetComponent(i)->NamesTemplateParameter();
		if (pcHead && bDependent && (pcHead->macpParameters.NumElements() == 0))
		{
			return mpcDiagnostics->Error(pcName, "A member template is explicitly specialised for an instance of its class template, not for the class template");
		}
		if (pcHead && bParameters && bInstance && (i + 1 < uiComponents) && !IsDefinedForInstance(pcName, i))
		{
			return mpcDiagnostics->Error(pcName, "A member of an instance's member template is defined once that template is specialised for the instance");
		}
		bDependent |= bParameters;
		bInstance |= !bParameters;
		if (pcHead && bDependent && (i + 1 < uiComponents) && !CheckNoDefaults(pcHead))
		{
			return false;
		}
		if (!pcHead || (!bParameters && (pcHead->macpParameters.NumElements() > 0)))
		{
			return mpcDiagnostics->Error(pcName, "An explicit specialisation of a template, or of a class template's member, begins with template<>");
		}
		pcHead = Head(pcHead->mpcDeclaration);
	}
	return CheckLast(pcName, pcHead, pcSpecialised);
}


//////////////////////////////////////////////////////////////////////////
//
// The first part of the name that may need a head: the one after the last
// explicit specialisation the name is a member of, whose members are
// defined as any class's.  [temp.expl.spec] 5
//
//////////////////////////////////////////////////////////////////////////
size CCPPTemplateHeads::FirstHeaded(CCPPSyntaxName* pcName)
{
	size	uiFirst;
	size	i;
	bool	bInstance;
	bool	bNeedsHead;

	uiFirst = 0;
	bInstance = false;
	for (i = 0; (i + 1 < pcName->macpComponents.NumElements()) && !pcName->GetComponent(i)->NamesTemplateParameter(); i++)
	{
		bNeedsHead = NeedsHead(pcName, i);
		bInstance |= bNeedsHead;
		if (bNeedsHead ? IsExplicitlySpecialised(pcName, i) : (bInstance && IsSpecialisedMember(pcName, i)))
		{
			uiFirst = i + 1;
		}
	}
	return uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// What is left once the classes the name is in have theirs: one more head
// for a template (or an explicit specialisation whose arguments aren't
// written), none for anything else.  pcSpecialised is the class template
// of the explicit specialisation the name is a member of, or NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::CheckLast(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcHead, CCPPSymbol* pcSpecialised)
{
	CCPPSymbol*	pcSymbol;

	if (pcHead && Head(pcHead->mpcDeclaration))
	{
		return mpcDiagnostics->Error(pcName, "The declaration begins with more template<...> than there are templates in its name");
	}
	pcSymbol = pcName->mpcSymbol;
	if (!pcSymbol || !pcName->IsQualifiedByClass() || pcName->GetLast()->mbTemplateArguments || (pcName->GetLast()->meKind != CPPNC_Identifier))
	{
		return true;
	}
	if (pcSpecialised && (pcSymbol->mpcScope == pcSpecialised->mpcMembers))
	{
		//The specialisation is written with other tokens than it was declared with: the name is the template's.
		return true;
	}
	if (pcHead && !pcSymbol->HasTemplate())
	{
		return mpcDiagnostics->Error(pcName, "The declaration begins with more template<...> than there are templates in its name");
	}
	if (!pcHead && pcSymbol->IsTemplate() && (pcSymbol->meKind != CPPSK_ClassTemplate) && !pcSymbol->mpcNext)
	{
		return mpcDiagnostics->Error(pcName, "A member template defined outside its class begins with its own template<...> too");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the part of the name is an instance's: written with template
// arguments, or a typedef of one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::NeedsHead(CCPPSyntaxName* pcName, size uiComponent)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPClass*					pcClass;

	pcComponent = pcName->GetComponent(uiComponent);
	if (pcComponent->mbTemplateArguments)
	{
		return pcComponent->meKind != CPPNC_Decltype;
	}
	if ((uiComponent + 1 == pcName->macpComponents.NumElements()) || !pcComponent->mpcSymbol || (pcComponent->mpcSymbol->meKind != CPPSK_Typedef))
	{
		return false;
	}
	mpcDiagnostics->BeginSilent();
	pcClass = mpcUnit->GetNames()->GetComponentClass(pcComponent, NULL, pcName);
	mpcDiagnostics->EndSilent();
	return pcClass && pcClass->mpcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the instance the name's part names is an explicit
// specialisation, found from its arguments: the instance itself isn't
// made here.  A member class template's is its class's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::IsExplicitlySpecialised(CCPPSyntaxName* pcName, size uiComponent)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPTemplateArguments*		pcBindings;
	CCPPTemplateArguments*		pcSpecialised;
	CCPPInstantiator*			pcInstantiator;
	CCPPTemplate*				pcTemplate;
	CCPPClass*					pcClass;
	CCPPSymbol*					pcSymbol;
	CChars						szArguments;

	pcInstantiator = mpcUnit->GetInstantiator();
	pcComponent = pcName->GetComponent(uiComponent);
	pcSymbol = pcComponent->mpcSymbol;
	mpcDiagnostics->BeginSilent();
	if (pcComponent->mbTemplateArguments && pcSymbol && pcSymbol->mpcScope && (pcSymbol->mpcScope->meKind != CPPSC_Class))
	{
		pcTemplate = pcInstantiator->GetComponentTemplate(pcComponent);
		szArguments.Init();
		pcBindings = pcTemplate ? mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcName) : NULL;
		szArguments.Kill();
		pcSpecialised = NULL;
		pcTemplate = pcBindings ? pcInstantiator->FindSpecialisation(pcTemplate, pcBindings, &pcSpecialised, pcName) : NULL;
	}
	else
	{
		pcClass = mpcUnit->GetNames()->ComponentsClass(pcName, uiComponent + 1, pcName);
		pcTemplate = pcClass ? pcClass->mpcTemplate : NULL;
	}
	mpcDiagnostics->EndSilent();
	return pcTemplate && pcTemplate->IsExplicitSpecialisation();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name's part, a class with no template arguments, is one its
// class, an instance, has for its own: template<> struct A<int>::X { ... };.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::IsSpecialisedMember(CCPPSyntaxName* pcName, size uiComponent)
{
	CCPPClass*	pcClass;
	CCPPSymbol*	pcSymbol;

	pcSymbol = pcName->GetComponent(uiComponent)->mpcSymbol;
	if ((uiComponent == 0) || !pcSymbol || (pcSymbol->meKind != CPPSK_Class))
	{
		return false;
	}
	mpcDiagnostics->BeginSilent();
	pcClass = mpcUnit->GetNames()->ComponentsClass(pcName, uiComponent, pcName);
	mpcDiagnostics->EndSilent();
	return pcClass && pcClass->FindSpecialised(pcSymbol->mlliName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name's part, a member class template, is defined for the
// instance the parts before it name: only then has it members that are the
// instance's own to define.  [temp.expl.spec] 16
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::IsDefinedForInstance(CCPPSyntaxName* pcName, size uiComponent)
{
	CCPPClass*	pcClass;

	mpcDiagnostics->BeginSilent();
	pcClass = mpcUnit->GetNames()->ComponentsClass(pcName, uiComponent, pcName);
	mpcDiagnostics->EndSilent();
	return !pcClass || mpcUnit->GetInstantiator()->IsDefinedForInstance(pcName->GetComponent(uiComponent)->mpcSymbol, pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// A class template's member defined outside it is given no default
// template arguments, in any of its lists: those are its class's to give.
// [temp.param] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateHeads::CheckNoDefaults(CCPPSyntaxTemplateDeclaration* pcHead)
{
	size	i;

	for (; pcHead; pcHead = Head(pcHead->mpcDeclaration))
	{
		for (i = 0; i < pcHead->macpParameters.NumElements(); i++)
		{
			if (pcHead->WrittenDefault(i))
			{
				return mpcDiagnostics->Error(pcHead->WrittenDefault(i), "A class template's member is given its default template arguments in the class");
			}
		}
	}
	return true;
}

