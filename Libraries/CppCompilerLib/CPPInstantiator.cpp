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
#include <ctype.h>
#include "BaseLib/Logger.h"
#include "CPPUnit.h"
#include "CPPSyntaxCopier.h"
#include "CPPSymbolKey.h"
#include "CPPInstantiator.h"
#include "CPPPacks.h"
#include "CPPArgumentBinder.h"
#include "CPPTypeWriter.h"
#include "CPPSyntaxEnums.h"
#include "CPPCompileOptions.h"
#include "CPPDeduction.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether what is declared is a function's definition.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPTemplateForm::IsDefinition(void) const
{
	return pcDefined->GetKind() == CPPS_FunctionDefinition;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarator of the function defined, or only declared.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* SCPPTemplateForm::FunctionDeclarator(void) const
{
	return IsDefinition() ? ((CCPPSyntaxFunctionDefinition*)pcDefined)->mpcDeclarator : ((CCPPSyntaxInitDeclarator*)((CCPPSyntaxSimpleDeclaration*)pcDefined)->macpDeclarators.GetPtr(0))->mpcDeclarator;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclSpecifiers* SCPPTemplateForm::FunctionSpecifiers(void) const
{
	return IsDefinition() ? ((CCPPSyntaxFunctionDefinition*)pcDefined)->mpcSpecifiers : ((CCPPSyntaxSimpleDeclaration*)pcDefined)->mpcSpecifiers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcArguments = pcUnit->GetArgumentBinder();
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcContext = pcUnit->GetContext();
	mpcMangler = pcUnit->GetMangler();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcTree = pcUnit->GetTree();
	mpcFolder = pcUnit->GetFolder();
	mpcTypes = pcUnit->GetTypes();
	masOutsideDefinitions.Init();
	mbInstanceMembers = false;
	mapcTemplates.Init();
	mapcPlaceholders.Init();
	mapcAllBindings.Init();
	mcExplicitInstances.Init();
	mapcVariableInstances.Init();
	mpsNeeding = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The instances made from now on are needed by psInstance (its class's
// definition is being worked on, or its function's body), until
// LeaveNeeding is given what this returns; with none, by what needs them
// now.  Code that isn't an instance's needs them itself: they are 1 deep.
// [temp.inst] 17
//
//////////////////////////////////////////////////////////////////////////
SCPPNeededBy* CCPPInstantiator::EnterNeeding(SCPPNeededBy* psInstance)
{
	SCPPNeededBy*	psPrevious;

	psPrevious = mpsNeeding;
	if (psInstance)
	{
		mpsNeeding = psInstance;
	}
	return psPrevious;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance a class's definition is part of: its own if it is an
// instance, else that of the class or function it is in (a member class of
// a class template's instance, a local class of a function template's), or
// NULL for none.
//
//////////////////////////////////////////////////////////////////////////
SCPPNeededBy* CCPPInstantiator::ClassNeeded(CCPPClass* pcClass)
{
	while (pcClass)
	{
		if (pcClass->msNeeded.uiDepth > 0)
		{
			return &pcClass->msNeeded;
		}
		if (pcClass->mpcLocalFunction)
		{
			if (pcClass->mpcLocalFunction->msNeeded.uiDepth > 0)
			{
				return &pcClass->mpcLocalFunction->msNeeded;
			}
			pcClass = pcClass->mpcLocalFunction->mpcClass;
		}
		else
		{
			pcClass = pcClass->mpcEnclosing;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// EnterNeeding for a function's body.  A member function of a class
// template's instance (or of a class in one) is as deep as that instance,
// which needed it.
//
//////////////////////////////////////////////////////////////////////////
SCPPNeededBy* CCPPInstantiator::EnterFunctionNeeding(CCPPFunction* pcFunction)
{
	SCPPNeededBy*	psClass;

	if ((pcFunction->msNeeded.uiDepth == 0) && pcFunction->mpcClass)
	{
		psClass = ClassNeeded(pcFunction->mpcClass);
		if (psClass)
		{
			pcFunction->msNeeded.psBy = psClass;
			pcFunction->msNeeded.uiDepth = psClass->uiDepth;
		}
	}
	return EnterNeeding((pcFunction->msNeeded.uiDepth > 0) ? &pcFunction->msNeeded : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::LeaveNeeding(SCPPNeededBy* psPrevious)
{
	mpsNeeding = psPrevious;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an instance of pcTemplate may be made where it is needed now: not
// if it would be deeper than CCPPCompileOptions::muiInstantiationDepth, an
// error that names the chain of instances that needed it.  It is said when
// the unit ends too (CCPPDiagnostics::Defer), if it hasn't been: a name
// looked up in a silent trial whose instance isn't made may be taken for
// another without an error.  An instantiation that never ends then stops.
// [temp.inst] 17
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::CanInstantiate(CCPPTemplate* pcTemplate, CCPPSyntax* pcNode)
{
	CCPPTypeWriter	cWriter;
	CChars			szError;
	SCPPNeededBy*	psBy;
	size			uiDepth;
	size			uiLimit;
	size			uiNamed;

	uiDepth = mpsNeeding ? (mpsNeeding->uiDepth + 1) : 1;
	uiLimit = mpcUnit->GetOptions()->muiInstantiationDepth;
	if (uiDepth <= uiLimit)
	{
		return true;
	}

	szError.Init("Template instances need one another more than ");
	szError.Append((uint64)uiLimit);
	szError.Append(" deep (the instantiation depth option): an instance of ");
	cWriter.Init(mpcUnit);
	cWriter.AppendIdentifier(pcTemplate->mpcSymbol->mlliName, &szError);
	uiNamed = 0;
	for (psBy = mpsNeeding; psBy; psBy = psBy->psBy)
	{
		if ((uiNamed < 8) || !psBy->psBy)
		{
			szError.Append(", needed by ");
			AppendNeededBy(&szError, psBy);
		}
		else if (uiNamed == 8)
		{
			szError.Append(", ...");
		}
		uiNamed++;
	}
	mpcDiagnostics->Error(pcNode, szError.Text());
	mpcDiagnostics->Defer(pcNode->miFirstToken, szError.Text());
	szError.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A new instance is needed by the instance being worked on, one deeper.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::Needed(SCPPNeededBy* psInstance)
{
	psInstance->psBy = mpsNeeding;
	psInstance->uiDepth = mpsNeeding ? (mpsNeeding->uiDepth + 1) : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The class or function that holds an instance's place in the chain, as
// it is written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::AppendNeededBy(CChars* psz, SCPPNeededBy* psInstance)
{
	CCPPTypeWriter	cWriter;

	cWriter.Init(mpcUnit);
	if (psInstance->pcClass)
	{
		cWriter.AppendClass(psInstance->pcClass, psz);
	}
	else
	{
		cWriter.AppendFunction(psInstance->pcFunction, psz);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::Kill(void)
{
	CCPPTemplateArguments*	pcBindings;
	size					i;

	mapcVariableInstances.Kill();
	mcExplicitInstances.Kill();
	for (i = 0; i < mapcAllBindings.NumElements(); i++)
	{
		pcBindings = mapcAllBindings.GetPtr(i);
		pcBindings->Kill();
		SafeFree(pcBindings);
	}
	mapcAllBindings.Kill();
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		mapcTemplates.GetPtr(i)->Kill();
		free(mapcTemplates.GetPtr(i));
	}
	mapcTemplates.Kill();
	for (i = 0; i < mapcPlaceholders.NumElements(); i++)
	{
		mapcPlaceholders.GetPtr(i)->Kill();
		free(mapcPlaceholders.GetPtr(i));
	}
	mapcPlaceholders.Kill();
	masOutsideDefinitions.Kill();
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every template of the unit: the primaries and their specialisations, in
// the order they were declared.
//
//////////////////////////////////////////////////////////////////////////
CArrayCPPTemplates* CCPPInstantiator::GetTemplates(void) { return &mapcTemplates; }


//////////////////////////////////////////////////////////////////////////
//
// True if the declaration, named through an instance, defines a static data
// member of a class template, or of a class or a class template in one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsStaticMemberDefinition(CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxName*				pcName;

	if ((pcSimple->macpDeclarators.NumElements() != 1) || (pcSimple->macpDeclarators.GetPtr(0)->GetKind() != CPPS_InitDeclarator))
	{
		return false;
	}
	pcInit = (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0);
	pcName = pcInit->mpcDeclarator ? pcInit->mpcDeclarator->GetName() : NULL;
	return pcName && !pcInit->mpcDeclarator->IsFunction() && pcName->IsQualifiedByClass();
}


//////////////////////////////////////////////////////////////////////////
//
// The data of templates' instances, defined when the unit's functions are
// written (as an initialiser that isn't a constant is a start up routine):
// class template instances' static members (DefineInstanceStatics) and
// variable templates' instances (DefineVariableInstances), until none is
// left, as one's may need more.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineInstanceData(void)
{
	bool	bResult;
	bool	bDefined;

	bResult = true;
	do
	{
		bDefined = DefineInstanceStatics(&bResult);
		bDefined |= DefineVariableInstances(&bResult);
		bDefined |= mpcUnit->GetGlobals()->DefineConstexprMembers(&bResult);
		if (bDefined)
		{
			mpcUnit->GenerateQueued();
		}
	} while (bDefined);
}


//////////////////////////////////////////////////////////////////////////
//
// Defines each class template instance's static data members that a
// template declaration outside the class defines and that aren't yet, as
// the instance's data (every unit that has the instance has it, and the
// link keeps one), with the template's parameters its arguments: those the
// unit's code uses (their labels asked for).  True if it defined one;
// *pbResult false after an error.  [temp.static], [temp.inst] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DefineInstanceStatics(bool* pbResult)
{
	CCPPSyntaxTemplateDeclaration*	pcDeclaration;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxName*					pcName;
	CCPPClass*						pcClass;
	CCPPVariable*					pcVariable;
	size							i;
	size							j;
	bool							bDefined;

	bDefined = false;
	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		if (masOutsideDefinitions.Get(i)->eKind != CPPOD_StaticMember)
		{
			continue;
		}
		pcDeclaration = masOutsideDefinitions.Get(i)->pcDeclaration;
		pcSimple = masOutsideDefinitions.Get(i)->pcSimple;
		pcName = masOutsideDefinitions.Get(i)->pcName;
		for (j = 0; j < mpcUnit->GetClasses()->GetClassList()->NumElements(); j++)
		{
			pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(j);
			if (!DefinesStaticOf(masOutsideDefinitions.Get(i), pcClass) || !pcClass->IsComplete() || pcClass->mbExternInstance || IsInstanceStaticDefined(pcClass, pcName))
			{
				continue;
			}
			pcVariable = OwnStatic(pcClass, pcName->mpcSymbol);
			if (!pcVariable->mbUsed)
			{
				//Only a member that is used is instantiated, its initialiser with it.  [temp.inst] 1, 2
				continue;
			}
			mpcContext->EnterBindings(RenameBindings(pcClass, pcDeclaration));
			*pbResult &= mpcUnit->GetGlobals()->GlobalDeclaration(pcSimple, pcVariable);
			mpcContext->LeaveBindings();
			pcVariable->mbDefined = true;
			bDefined = true;
		}
	}
	return bDefined;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a static data member's definition outside its class is of
// pcClass's: of its class template or partial specialisation, or as its
// name says of a class or a class template in one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DefinesStaticOf(SCPPOutsideDefinition* psDefinition, CCPPClass* pcClass)
{
	if (psDefinition->pcOwner && psDefinition->pcName->GetQualifier()->mbTemplateArguments)
	{
		return pcClass->mpcTemplate == psDefinition->pcOwner;
	}
	return NamesTemplateOf(psDefinition->pcName, psDefinition->pcName->macpComponents.NumElements() - 1, psDefinition->pcDeclaration, pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The initialiser a template declaration outside a class template gives
// the static data member of the symbol (template<class T> const int W<T>::k
// = 3;), for the instance pcClass, with the bindings it is worked out in
// (*ppcBindings: the declaration's parameters as the instance's
// arguments).  NULL if none does.  [temp.static]
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPInstantiator::InstanceStaticInitialiser(CCPPClass* pcClass, CCPPSymbol* pcSymbol, CCPPTemplateArguments** ppcBindings)
{
	SCPPOutsideDefinition*	psDefinition;
	CCPPVariable*			pcVariable;

	pcVariable = OwnStatic(pcClass, pcSymbol);
	if (pcVariable && pcVariable->mbSpecialised)
	{
		return NULL;
	}
	psDefinition = FindStaticDefinition(pcClass, pcSymbol);
	if (!psDefinition || !psDefinition->pcInit->mpcInitializer)
	{
		return NULL;
	}
	*ppcBindings = RenameBindings(pcClass, psDefinition->pcDeclaration);
	return psDefinition->pcInit->mpcInitializer;
}


//////////////////////////////////////////////////////////////////////////
//
// The definition outside its class template of the static data member of
// the symbol, for the instance pcClass, or NULL if none is seen yet.
// [temp.static] 1
//
//////////////////////////////////////////////////////////////////////////
SCPPOutsideDefinition* CCPPInstantiator::FindStaticDefinition(CCPPClass* pcClass, CCPPSymbol* pcSymbol)
{
	SCPPOutsideDefinition*	psDefinition;
	size					i;

	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		psDefinition = masOutsideDefinitions.Get(i);
		if ((psDefinition->eKind == CPPOD_StaticMember) && (psDefinition->pcName->mpcSymbol == pcSymbol) && DefinesStaticOf(psDefinition, pcClass))
		{
			return psDefinition;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's static data member that its class template declares an array
// of unknown bound (static const T a[];) is given the bound its definition
// has, so that sizeof and a range for know it: the definition itself is
// made at the end of the unit (DefineInstanceStatics).  Nothing if it has
// its bound, or no definition is seen yet.  [temp.inst] 9, [dcl.array] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::CompleteStaticArray(CCPPVariable* pcVariable)
{
	SCPPOutsideDefinition*	psDefinition;
	SCPP65Type*				psType;

	if (!pcVariable->mpsType || !pcVariable->mpsType->IsArray() || (pcVariable->mpsType->iCount != 0) || !pcVariable->mpcClass || pcVariable->mbSpecialised)
	{
		return;
	}
	psDefinition = FindStaticDefinition(pcVariable->mpcClass, pcVariable->mpcSymbol);
	if (!psDefinition)
	{
		return;
	}
	mpcDiagnostics->BeginQuiet();
	mpcContext->EnterBindings(RenameBindings(pcVariable->mpcClass, psDefinition->pcDeclaration));
	psType = mpcDeclarators->GetType(psDefinition->pcSimple->mpcSpecifiers, psDefinition->pcInit->mpcDeclarator, psDefinition->pcInit, psDefinition->pcInit->mpcInitializer);
	mpcContext->LeaveBindings();
	mpcDiagnostics->EndQuiet();
	if (psType)
	{
		//(What is wrong with one that has no type is said where it is defined.)
		pcVariable->mpsType = psType;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Defines each variable template instance that isn't yet, as its own data
// (every unit that has the instance has it, and the link keeps one), with
// its template's parameters its arguments, or as its explicit
// specialisation.  True if it defined one; *pbResult false after an error.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DefineVariableInstances(bool* pbResult)
{
	CCPPVariable*	pcVariable;
	size			i;
	bool			bDefined;

	bDefined = false;
	for (i = 0; i < mapcVariableInstances.NumElements(); i++)
	{
		pcVariable = mapcVariableInstances.GetPtr(i);
		if (pcVariable->mbDefined || (mpcUnit->GetSemanticPass() && !pcVariable->mbUsed))
		{
			//(A check makes the instances of code that nothing calls too, whose errors aren't the program's.)
			continue;
		}
		mpcContext->EnterBindings(pcVariable->mpcBindings);
		*pbResult &= mpcUnit->GetGlobals()->GlobalDeclaration((CCPPSyntaxSimpleDeclaration*)pcVariable->mpcTemplate->mpcDefinition, pcVariable);
		mpcContext->LeaveBindings();
		pcVariable->mbDefined = true;
		bDefined = true;
	}
	return bDefined;
}


//////////////////////////////////////////////////////////////////////////
//
// The name a variable template's declaration declares (pi in
// template<class T> T pi = T(3);, size<char> in an explicit
// specialisation), or NULL if the declaration isn't one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPInstantiator::VariableTemplateName(CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxName*				pcName;

	if ((pcSimple->macpDeclarators.NumElements() != 1) || (pcSimple->macpDeclarators.GetPtr(0)->GetKind() != CPPS_InitDeclarator))
	{
		return NULL;
	}
	pcInit = (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0);
	pcName = pcInit->mpcDeclarator ? pcInit->mpcDeclarator->GetName() : NULL;
	if (!pcName || pcInit->mpcDeclarator->IsFunction() || !pcName->mpcSymbol || (pcName->mpcSymbol->meKind != CPPSK_VariableTemplate) || pcName->IsQualifiedByClass())
	{
		return NULL;
	}
	return pcName;
}


//////////////////////////////////////////////////////////////////////////
//
// The name a declaration outside a class gives a variable template that is
// the class's static member, where it defines or specialises it with an
// initialiser (template<class T> const int S::size = sizeof(T);), or NULL if
// it doesn't.  [temp.static] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPInstantiator::MemberVariableTemplateName(CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxName*				pcName;

	if ((pcSimple->macpDeclarators.NumElements() != 1) || (pcSimple->macpDeclarators.GetPtr(0)->GetKind() != CPPS_InitDeclarator))
	{
		return NULL;
	}
	pcInit = (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0);
	pcName = pcInit->mpcDeclarator ? pcInit->mpcDeclarator->GetName() : NULL;
	if (!pcName || !pcInit->mpcInitializer || !pcName->IsQualifiedByClass() || !pcName->mpcSymbol || (pcName->mpcSymbol->meKind != CPPSK_VariableTemplate))
	{
		return NULL;
	}
	return pcName;
}


//////////////////////////////////////////////////////////////////////////
//
// The variable template of the symbol, or NULL.  One that is a class's
// static member is known once its class is laid out (MemberTemplate), and
// is the class's own, of the one symbol, where the class is a class
// template's instance: pcClass's (the class its name is qualified by), or
// the class's the bindings in use are of, or a base's of that class
// (ClassVariableTemplate).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::VariableTemplate(CCPPSymbol* pcSymbol, CCPPSyntax* pcNode, CCPPClass* pcClass)
{
	CCPPTemplate*	pcTemplate;
	CCPPClass*		pcDeclaring;

	pcClass = pcClass ? pcClass : mpcUnit->GetNames()->MemberScopeClass(pcSymbol);
	if (!pcClass)
	{
		return GetTemplate(pcSymbol);
	}
	if (!mpcUnit->GetClasses()->CompleteClass(pcClass, pcNode))
	{
		return NULL;
	}
	pcTemplate = OwnTemplate(pcSymbol, pcClass);
	if (!pcTemplate && pcClass->FindMemberSymbol(pcSymbol->mlliName, CPPSK_VariableTemplate, &pcDeclaring))
	{
		pcTemplate = OwnTemplate(pcSymbol, pcDeclaring);
	}
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template or variable template of the symbol that pcClass
// declares, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::OwnTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass)
{
	size	uiNext;

	uiNext = 0;
	return NextTemplate(pcSymbol, pcClass, &uiNext);
}


//////////////////////////////////////////////////////////////////////////
//
// The next class template or variable template of the symbol, not a
// specialisation, that pcClass declares, or any class if it is NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::NextTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass, size* puiNext)
{
	CCPPTemplate*	pcTemplate;

	while (*puiNext < mapcTemplates.NumElements())
	{
		pcTemplate = mapcTemplates.GetPtr(*puiNext);
		(*puiNext)++;
		if (!pcTemplate->mbMember && (pcTemplate->mpcPrimary == pcTemplate) && (pcTemplate->mpcSymbol == pcSymbol) && (pcClass ? (pcTemplate->mpcClass == pcClass) : (pcTemplate->mpcClass != NULL)))
		{
			return pcTemplate;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's member class template or variable template (pcTemplate, made
// from its declaration in the class) takes what is written outside the
// class: its definition (template<class C> template<class T> T W<C>::value =
// T(2);), which names the class's template parameters its own way
// (mpcClassDeclaration), or the one its class's instance has for its own
// (template<> template<class T> ...), and its specialisations.  A class
// template's partial specialisations aren't an instance's that has a
// template of its own.  Asked again when another definition is seen, for the
// classes laid out already.  [temp.static] 1, [temp.class.spec] 5,
// [temp.class.spec.mfunc] 2, [temp.expl.spec] 16
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::TakeOutsideDefinitions(CCPPTemplate* pcTemplate)
{
	SCPPOutsideDefinition*	psDefinition;
	size					i;

	psDefinition = FindOutsideDefinition(pcTemplate->mpcSymbol, pcTemplate->mpcClass);
	pcTemplate->mbInstances |= (psDefinition != NULL);
	psDefinition = pcTemplate->mbInstances ? psDefinition : FindOutsideDefinition(pcTemplate->mpcSymbol, NULL);
	if (psDefinition)
	{
		DefineTemplate(pcTemplate, psDefinition->pcMember, psDefinition->Defined(), psDefinition->ClassDeclaration());
		if (psDefinition->pcSpecifier)
		{
			SpecifyInstances(pcTemplate, psDefinition->pcSpecifier);
		}
	}
	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		psDefinition = masOutsideDefinitions.Get(i);
		if ((psDefinition->Symbol() == pcTemplate->mpcSymbol) && psDefinition->pcName->GetLast()->mbTemplateArguments &&
			(psDefinition->pcInstance ? NamesMemberOf(psDefinition->pcInstance, pcTemplate->mpcClass) : !pcTemplate->mbInstances))
		{
			SpecialiseMemberTemplate(pcTemplate, psDefinition->pcMember, psDefinition->ClassDeclaration(), psDefinition->Defined(), psDefinition->pcName->GetLast());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The definition outside its class template of the member class, class
// template or variable template of the symbol: the one for pcInstance alone,
// or if it is NULL the one for every instance.  NULL if none has been seen.
// [temp.mem.class] 1, [temp.mem] 1
//
//////////////////////////////////////////////////////////////////////////
SCPPOutsideDefinition* CCPPInstantiator::FindOutsideDefinition(CCPPSymbol* pcSymbol, CCPPClass* pcInstance)
{
	SCPPOutsideDefinition*	psDefinition;
	size					i;

	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		psDefinition = masOutsideDefinitions.Get(i);
		if ((psDefinition->Symbol() == pcSymbol) && !psDefinition->pcName->GetLast()->mbTemplateArguments && (pcInstance ? (psDefinition->pcInstance && NamesMemberOf(psDefinition->pcInstance, pcInstance)) : !psDefinition->pcInstance))
		{
			return psDefinition;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member template of the symbol was defined, or partially
// specialised, for pcClass alone: template<> template<class U> struct
// A<int>::P { ... };.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsDefinedForInstance(CCPPSymbol* pcSymbol, CCPPClass* pcClass)
{
	size	i;

	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		if ((masOutsideDefinitions.Get(i)->Symbol() == pcSymbol) && masOutsideDefinitions.Get(i)->pcInstance && NamesMemberOf(masOutsideDefinitions.Get(i)->pcInstance, pcClass))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A specialisation of a class's member class template or variable template,
// unless it has it.  Written outside the class it names the class's
// template parameters its own way, as a definition outside does
// (pcClassDeclaration, NULL in the class or for one instance).
// [temp.class.spec] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::SpecialiseMemberTemplate(CCPPTemplate* pcPrimary, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcClassDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern)
{
	CCPPTemplate*	pcTemplate;
	size			i;

	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		if ((mapcTemplates.GetPtr(i)->mpcPrimary == pcPrimary) && (mapcTemplates.GetPtr(i)->mpcDefinition == pcDefinition))
		{
			return;
		}
	}
	pcTemplate = NewSpecialisation(pcPrimary, pcDeclaration, pcDefinition, pcPattern);
	pcTemplate->mpcClass = pcPrimary->mpcClass;
	pcTemplate->mpcClassDeclaration = pcClassDeclaration;
}


//////////////////////////////////////////////////////////////////////////
//
// The init-declarator a variable is declared by: its definition's once
// that is read, else its symbol's (the first), or for a variable
// template's instance its template's (or explicit specialisation's), whose
// symbol all its instances share.  NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxInitDeclarator* CCPPInstantiator::VariableDeclarator(CCPPVariable* pcVariable)
{
	CCPPSyntax*	pcDeclaration;

	if (pcVariable->mpcTemplate)
	{
		return (CCPPSyntaxInitDeclarator*)((CCPPSyntaxSimpleDeclaration*)pcVariable->mpcTemplate->mpcDefinition)->macpDeclarators.GetPtr(0);
	}
	if (pcVariable->mpcDefinition)
	{
		return pcVariable->mpcDefinition;
	}
	pcDeclaration = pcVariable->mpcSymbol ? pcVariable->mpcSymbol->mpcDeclaration : NULL;
	return (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator)) ? (CCPPSyntaxInitDeclarator*)pcDeclaration : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The variable a variable template's name with its arguments (pi<int>)
// names: its instance for the arguments, made the first time it is named,
// of the specialisation that matches them best if one does (an explicit
// one, or a partial one with its own parameters deduced: FindSpecialisation).
// Defined with the unit's data (DefineVariableInstances).  NULL after an
// error.  A class's static member's is the class's the name is qualified
// by, and sees that class's template arguments (W<char>::size<long>).
// [temp.variable], [temp.class.spec]
//
//////////////////////////////////////////////////////////////////////////
CCPPVariable* CCPPInstantiator::VariableInstance(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	return ClassVariableInstance(pcName->mpcSymbol, pcName->GetLast(), pcName->IsQualifiedByClass() ? mpcUnit->GetNames()->NameQualifierClass(pcName, pcNode) : mpcUnit->GetNames()->BaseInstance(pcName->mpcSymbol, pcName), pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// VariableInstance for the variable template of the symbol, named by
// pcComponent with its arguments: pcClass's member (W<char>::size<long>,
// object.size<long>), or with no class the one the symbol is where it is
// named (VariableTemplate).
//
//////////////////////////////////////////////////////////////////////////
CCPPVariable* CCPPInstantiator::ClassVariableInstance(CCPPSymbol* pcSymbol, CCPPSyntaxNameComponent* pcComponent, CCPPClass* pcClass, CCPPSyntax* pcNode)
{
	CCPPTemplate*				pcTemplate;
	CCPPTemplate*				pcSource;
	CCPPTemplateArguments*		pcBindings;
	CCPPTemplateArguments*		pcSpecialised;
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPVariable*				pcVariable;
	SCPP65Type*					psType;
	CChars						szArguments;
	size						i;
	bool						bUnit;

	pcTemplate = VariableTemplate(pcSymbol, pcNode, pcClass);
	if (!pcTemplate || !pcComponent || !pcComponent->mbTemplateArguments)
	{
		mpcDiagnostics->Error(pcNode, "A variable template is named with its template arguments");
		return NULL;
	}
	szArguments.Init();
	pcBindings = mpcArguments->BindArguments(pcTemplate, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcNode);
	pcVariable = NULL;
	for (i = 0; pcBindings && !pcVariable && (i < mapcVariableInstances.NumElements()); i++)
	{
		if ((mapcVariableInstances.GetPtr(i)->mpcSymbol == pcSymbol) && (mapcVariableInstances.GetPtr(i)->mpcClass == pcTemplate->mpcClass) && mapcVariableInstances.GetPtr(i)->mszArguments.Equals(&szArguments))
		{
			pcVariable = mapcVariableInstances.GetPtr(i);
		}
	}
	if (!pcBindings || pcVariable)
	{
		szArguments.Kill();
		return pcVariable;
	}

	bUnit = pcBindings->HasUnitArgument() || (pcTemplate->mpcClass && pcTemplate->mpcClass->IsUnitClass());
	pcSource = FindSpecialisation(pcTemplate, pcBindings, &pcSpecialised, pcNode);
	pcBindings = pcSource ? pcSpecialised : pcBindings;
	pcSource = pcSource ? pcSource : pcTemplate;
	if (pcTemplate->mpcClass && pcTemplate->mpcClass->mpcBindings && !pcBindings->mpcOuter)
	{
		//(A specialisation outside the class names the class's parameters its own way.)
		pcBindings->mpcOuter = MemberTemplateClassBindings(pcSource->mpcClassDeclaration ? pcSource : pcTemplate);
	}
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcSource->mpcDefinition;
	pcInit = (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0);
	mpcContext->EnterBindings(pcBindings);
	psType = mpcDeclarators->GetType(pcSimple->mpcSpecifiers, pcInit->mpcDeclarator, pcInit, pcInit->mpcInitializer);
	mpcContext->LeaveBindings();
	if (psType)
	{
		pcVariable = mpcUnit->AddVariable(mpcUnit->GetGlobalVariables(), pcSymbol, psType, CPPVS_Global, 0);
		pcVariable->mpcClass = pcTemplate->mpcClass;
		pcVariable->mbInternal |= bUnit;
		pcVariable->mpcTemplate = pcSource;
		pcVariable->mpcBindings = pcBindings;
		pcVariable->mszArguments.Append(&szArguments);
		mapcVariableInstances.Add(pcVariable);
	}
	szArguments.Kill();
	return pcVariable;
}


//////////////////////////////////////////////////////////////////////////
//
// template<> int S<int>::count;, with no initialiser, says that the
// instance's static member is its own and is defined elsewhere, here
// further on or in another unit.  False if it has an initialiser, or names
// no member.  [temp.expl.spec] 13
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DeclaresStaticSpecialisation(CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPSyntaxInitDeclarator*	pcInit;
	CCPPSyntaxName*				pcName;
	CCPPClass*					pcClass;
	CCPPVariable*				pcVariable;

	pcInit = (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0);
	if (pcInit->mpcInitializer)
	{
		return false;
	}
	pcName = pcInit->mpcDeclarator->GetName();
	pcClass = mpcUnit->GetNames()->NameQualifierClass(pcName, pcInit);
	pcVariable = (pcClass && mpcUnit->GetClasses()->CompleteClass(pcClass, pcInit)) ? OwnStatic(pcClass, pcName->mpcSymbol) : NULL;
	if (!pcVariable)
	{
		return false;
	}
	pcVariable->mbSpecialised = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the instance's static member the name is of is defined, or it
// has none of the name (it can't be).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsInstanceStaticDefined(CCPPClass* pcClass, CCPPSyntaxName* pcName)
{
	CCPPVariable*	pcVariable;

	pcVariable = OwnStatic(pcClass, pcName->mpcSymbol);
	return !pcVariable || pcVariable->mbDefined || pcVariable->mbSpecialised;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's own static data member of the symbol (each instance of a
// class template has one, all of the symbol), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPVariable* CCPPInstantiator::OwnStatic(CCPPClass* pcClass, CCPPSymbol* pcSymbol)
{
	CCPPVariable*	pcVariable;
	size			i;

	for (i = 0; i < mpcUnit->GetGlobalVariables()->NumElements(); i++)
	{
		pcVariable = mpcUnit->GetGlobalVariables()->GetPtr(i);
		if ((pcVariable->mpcClass == pcClass) && (pcVariable->mpcSymbol == pcSymbol))
		{
			return pcVariable;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Records a template declaration: what it is (ClassifyTemplateDeclaration),
// then what that kind of declaration is given.  A class template, a
// function template, a variable template, a member of a class template
// defined outside it, a member template defined outside its class, or an
// explicit or partial specialisation of any of them (MemberSpecialisation
// for a class template's member function).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::TemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration)
{
	SCPPTemplateForm	sForm;

	if (!pcTemplateDeclaration->mpcDeclaration)
	{
		return true;
	}
	if (pcTemplateDeclaration->mbInstantiation)
	{
		return ExplicitInstantiation(pcTemplateDeclaration->mpcDeclaration, pcTemplateDeclaration->mbExtern);
	}
	if (mpcContext->IsCLinkage() && (pcTemplateDeclaration->macpParameters.NumElements() > 0))
	{
		//[temp] 4
		return mpcDiagnostics->Error(pcTemplateDeclaration, "A template has no C linkage: it is declared outside extern \"C\"");
	}
	switch (ClassifyTemplateDeclaration(pcTemplateDeclaration, &sForm))
	{
	case CPPTF_MemberTemplateSpecialisation:
		//Found when that instance's member template is instantiated.  [temp.expl.spec] 16
		AddOutsideDefinition(CPPOD_MemberTemplateSpecialisation, sForm.pcDeclaration, NULL, sForm.pcDefined);
		return MemberTemplateSpecialisation(&sForm);
	case CPPTF_OutsideMemberClassTemplate:
		//Each instance's member class template (MemberTemplate).
		AddOutsideDefinition(CPPOD_MemberClass, sForm.pcClassTemplate, sForm.pcDeclaration, sForm.pcDefined);
		GiveMemberTemplates();
		return true;
	case CPPTF_MemberVariableSpecialisation:
		//Partially specialises each instance's member variable template: those laid out already, and the others' as they
		//are (MemberTemplate).  [temp.class.spec] 5
		AddOutsideDefinition(CPPOD_MemberVariableSpecialisation, sForm.pcClassTemplate, sForm.pcDeclaration, sForm.pcDefined);
		GiveMemberTemplates();
		return true;
	case CPPTF_MemberVariableDefinition:
		//Defines each instance's member variable template: those of the instances laid out already, and the others' as
		//they are (MemberTemplate).
		AddOutsideDefinition(CPPOD_MemberVariableTemplate, sForm.pcClassTemplate, sForm.pcDeclaration, sForm.pcDefined);
		GiveMemberTemplates();
		return true;
	case CPPTF_ClassSpecialisation:
		Specialisation(sForm.pcSpecifier->mpcSymbol, sForm.pcDeclaration, sForm.pcSpecifier, sForm.pcSpecifier->mpcName->GetLast());
		return true;
	case CPPTF_OutsideMemberClass:
		//Each instance's member class (FindSpecifier).
		AddOutsideDefinition(CPPOD_MemberClass, sForm.pcDeclaration, NULL, sForm.pcDefined);
		return true;
	case CPPTF_MemberClassSpecialisation:
		return mpcUnit->GetClasses()->Specialise(sForm.pcSpecifier);
	case CPPTF_MemberEnumSpecialisation:
		return mpcUnit->GetEnums()->Specialise((CCPPSyntaxEnumSpecifier*)((CCPPSyntaxSimpleDeclaration*)sForm.pcDefined)->mpcSpecifiers->mpcType);
	case CPPTF_ClassTemplate:
		DefineClassTemplate(sForm.pcSpecifier->mpcSymbol, sForm.pcDeclaration, sForm.pcSpecifier);
		return true;
	case CPPTF_ClassTemplateDeclaration:
		//A template its specialisations can specialise.
		DeclareClassTemplate((CCPPSyntaxElaboratedTypeSpecifier*)((CCPPSyntaxSimpleDeclaration*)sForm.pcDefined)->mpcSpecifiers->mpcType, sForm.pcDeclaration);
		return true;
	case CPPTF_StaticMember:
		//Each instance's (DefineInstanceStatics).
		AddOutsideDefinition(CPPOD_StaticMember, sForm.pcDeclaration, NULL, sForm.pcDefined);
		return true;
	case CPPTF_StaticMemberSpecialisation:
		//Defines that instance's, which DefineInstanceStatics then leaves be; without an initialiser it only declares it.
		//[temp.expl.spec] 13
		return DeclaresStaticSpecialisation((CCPPSyntaxSimpleDeclaration*)sForm.pcDefined) || mpcUnit->GetGlobals()->GlobalDeclaration((CCPPSyntaxSimpleDeclaration*)sForm.pcDefined);
	case CPPTF_StaticMemberTemplate:
		StaticMemberTemplate(&sForm);
		return true;
	case CPPTF_VariableTemplate:
		if (sForm.bExplicit || sForm.pcName->GetLast()->mbTemplateArguments)
		{
			Specialisation(sForm.pcName->mpcSymbol, sForm.pcDeclaration, sForm.pcDefined, sForm.pcName->GetLast());
		}
		else
		{
			DefineVariableTemplate(sForm.pcName->mpcSymbol, sForm.pcDeclaration, (CCPPSyntaxSimpleDeclaration*)sForm.pcDefined);
		}
		return true;
	case CPPTF_FunctionTemplateDeclaration:
		DeclareFunctionTemplate(sForm.pcDeclaration, (CCPPSyntaxSimpleDeclaration*)sForm.pcDefined);
		return true;
	case CPPTF_OutsideMember:
		OutsideMember(&sForm);
		return true;
	case CPPTF_MemberSpecialisation:
		NoDefaultArguments(sForm.FunctionDeclarator(), "An explicit specialisation is given no default argument");
		MemberSpecialisation(&sForm);
		return true;
	case CPPTF_FunctionSpecialisation:
		FunctionSpecialisation(&sForm);
		return true;
	case CPPTF_FunctionTemplate:
		return FunctionTemplateDefinition(&sForm);
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a template declaration declares, from its syntax alone, and its
// pieces (SCPPTemplateForm): CPPTF_None for what records nothing.  A member
// template's (template<class M> template<class N> ...) is its inner
// declaration's, with its class template's beside it.
//
//////////////////////////////////////////////////////////////////////////
ECPPTemplateForm CCPPInstantiator::ClassifyTemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration, SCPPTemplateForm* psForm)
{
	CCPPSyntax*						pcDeclaration;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntax*						pcType;
	bool							bNested;

	if (!FindTemplateHeads(pcTemplateDeclaration, psForm))
	{
		return CPPTF_None;
	}
	pcDeclaration = psForm->pcDefined;
	bNested = psForm->pcDeclaration != pcTemplateDeclaration;
	if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		return ClassifyFunction(psForm, bNested);
	}
	if (pcDeclaration->GetKind() != CPPS_SimpleDeclaration)
	{
		return CPPTF_None;
	}

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
	pcType = pcSimple->mpcSpecifiers ? pcSimple->mpcSpecifiers->mpcType : NULL;
	if (pcType && (pcType->GetKind() == CPPS_ClassSpecifier))
	{
		psForm->pcSpecifier = (CCPPSyntaxClassSpecifier*)pcType;
		return ClassifyClass(psForm);
	}
	if (psForm->bExplicit && pcType && (pcType->GetKind() == CPPS_EnumSpecifier))
	{
		//template<> enum A<int>::E : int { ... };
		return CPPTF_MemberEnumSpecialisation;
	}
	if (psForm->bExplicit && psForm->pcName && (pcSimple->macpDeclarators.NumElements() == 1) && psForm->FunctionDeclarator()->IsFunction())
	{
		//template<> int Size<char>(char c);, defined later or in another unit.
		return ClassifyFunction(psForm, bNested);
	}
	if (!bNested && !psForm->bExplicit && pcType && (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier) && (pcSimple->macpDeclarators.NumElements() == 0))
	{
		//template<class... T> struct Tuple;
		return CPPTF_ClassTemplateDeclaration;
	}
	if (!psForm->bOwn && psForm->bInstance && IsStaticMemberDefinition(pcSimple))
	{
		//template<class T> int S<T>::count = 3; and template<> int S<int>::count = 5;
		return psForm->bExplicit ? CPPTF_StaticMemberSpecialisation : CPPTF_StaticMember;
	}
	psForm->pcName = MemberVariableTemplateName(pcSimple);
	if (psForm->pcName && psForm->bInstance)
	{
		//template<class C> template<class T> constexpr bool W<C>::same<T*> = true; and T W<C>::value = T(2);
		return psForm->pcName->GetLast()->mbTemplateArguments ? CPPTF_MemberVariableSpecialisation : CPPTF_MemberVariableDefinition;
	}
	if (bNested)
	{
		return CPPTF_None;
	}
	if (psForm->pcName)
	{
		//A class's static member that is a variable template, outside the class.
		return CPPTF_StaticMemberTemplate;
	}
	psForm->pcName = VariableTemplateName(pcSimple);
	if (psForm->pcName)
	{
		//template<class T> T pi = T(3);, template<> int size<char> = 9; and template<class T> int size<T*> = 2;
		return CPPTF_VariableTemplate;
	}
	//template<class T> T Twice(T v);
	return psForm->bExplicit ? CPPTF_None : CPPTF_FunctionTemplateDeclaration;
}


//////////////////////////////////////////////////////////////////////////
//
// The pieces of a template declaration that is a function's definition.
//
//////////////////////////////////////////////////////////////////////////
ECPPTemplateForm CCPPInstantiator::ClassifyFunction(SCPPTemplateForm* psForm, bool bNested)
{
	CCPPSyntaxName*	pcName;

	pcName = psForm->pcName;
	if (!pcName)
	{
		return CPPTF_None;
	}
	if (pcName->IsQualifiedByClass())
	{
		//template<class M> M* CArrayTemplate<M>::Get(size iIndex) { ... } and template<> int S<char>::f() { ... }
		if (!psForm->bExplicit)
		{
			return CPPTF_OutsideMember;
		}
		//template<> template<> int S<int>::f<char>(char) { ... }: a member template's explicit specialisation for one
		//instance of its class template, and template<> int C::f<char>(char) { ... } for a class's.
		return (psForm->bOwn || !psForm->bInstance) ? CPPTF_MemberTemplateSpecialisation : CPPTF_MemberSpecialisation;
	}
	if (bNested)
	{
		return CPPTF_None;
	}
	if (psForm->bExplicit)
	{
		//template<> int Size<char>(char c) { ... } and template<> int Size(short s) { ... }
		return CPPTF_FunctionSpecialisation;
	}
	//An operator template (and a literal operator template) has no symbol; it is found by its operator (FindFreeOperator).
	return (pcName->mpcSymbol || (pcName->GetLast()->meKind == CPPNC_Operator) || (pcName->GetLast()->meKind == CPPNC_Literal)) ? CPPTF_FunctionTemplate : CPPTF_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The pieces of a template declaration that is a class's definition:
// template<class T> struct SAlign<T*> { ... } and template<> struct
// SAlign<char> { ... } specialise SAlign.  One named through an instance
// is its member: template<class T> struct Outer<T>::Inner,
// template<class T> template<class U> struct Outer<T>::Pair and its
// Pair<U*>, and template<> before the instance's own.
//
//////////////////////////////////////////////////////////////////////////
ECPPTemplateForm CCPPInstantiator::ClassifyClass(SCPPTemplateForm* psForm)
{
	CCPPSyntaxClassSpecifier*	pcSpecifier;
	bool						bArguments;
	bool						bNested;

	pcSpecifier = psForm->pcSpecifier;
	bArguments = pcSpecifier->mpcName && pcSpecifier->mpcName->GetLast()->mbTemplateArguments;
	bNested = pcSpecifier->mpcName && pcSpecifier->mpcName->IsQualifiedByClass() && pcSpecifier->mpcSymbol && (pcSpecifier->mpcSymbol->meKind == CPPSK_Class);
	if (psForm->bInstance && pcSpecifier->mpcSymbol && (bArguments || pcSpecifier->mpcSymbol->IsTemplate()))
	{
		return CPPTF_OutsideMemberClassTemplate;
	}
	if (bArguments)
	{
		return CPPTF_ClassSpecialisation;
	}
	if (psForm->bExplicit)
	{
		return bNested ? CPPTF_MemberClassSpecialisation : CPPTF_None;
	}
	return bNested ? CPPTF_OutsideMemberClass : CPPTF_ClassTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the template<...> a declaration begins with are whose, by its
// name: outermost first, one with parameters for each class of its name
// that names template parameters, and a template<> for each that is an
// instance; what is left is the declared template's own (bOwn).  False for
// what declares nothing here.  [temp.mem] 1, [temp.expl.spec] 16
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::FindTemplateHeads(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration, SCPPTemplateForm* psForm)
{
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPSyntaxTemplateDeclaration*	pcClassHead;
	CCPPTemplateHeads*				pcHeads;
	size							i;

	pcHeads = mpcUnit->GetTemplateHeads();
	memset(psForm, 0, sizeof(SCPPTemplateForm));
	pcHead = pcTemplateDeclaration;
	while (pcHead->mpcDeclaration && (pcHead->mpcDeclaration->GetKind() == CPPS_TemplateDeclaration))
	{
		pcHead = (CCPPSyntaxTemplateDeclaration*)pcHead->mpcDeclaration;
	}
	psForm->pcDeclaration = pcHead;
	psForm->pcDefined = pcHead->mpcDeclaration;
	psForm->bExplicit = pcHead->macpParameters.NumElements() == 0;
	if (!pcHead->mpcDeclaration || pcHead->mbInstantiation)
	{
		return false;
	}
	psForm->pcName = DefinedName(pcHead->mpcDeclaration);

	for (i = 0; psForm->pcName && !psForm->bInstance && (i + 1 < psForm->pcName->macpComponents.NumElements()); i++)
	{
		psForm->bInstance = pcHeads->NeedsHead(psForm->pcName, i);
	}
	pcClassHead = NULL;
	pcHead = pcTemplateDeclaration;
	for (i = psForm->pcName ? pcHeads->FirstHeaded(psForm->pcName) : 0; psForm->pcName && pcHead && (i + 1 < psForm->pcName->macpComponents.NumElements()); i++)
	{
		if (pcHeads->NeedsHead(psForm->pcName, i) && (psForm->pcName->GetComponent(i)->NamesTemplateParameter() || (pcHead->macpParameters.NumElements() == 0)))
		{
			pcClassHead = pcHead;
			pcHead = (pcHead == psForm->pcDeclaration) ? NULL : (CCPPSyntaxTemplateDeclaration*)pcHead->mpcDeclaration;
		}
	}
	psForm->bOwn = (pcHead != NULL) || (psForm->pcName && psForm->pcName->GetLast() && psForm->pcName->GetLast()->mbTemplateArguments);
	psForm->pcClassTemplate = (pcClassHead != psForm->pcDeclaration) ? pcClassHead : NULL;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The name a function's, a class's or a single variable's declaration
// gives, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPInstantiator::DefinedName(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntax*						pcType;

	if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcDeclarator;
		return pcDeclarator ? pcDeclarator->GetName() : NULL;
	}
	if (pcDeclaration->GetKind() != CPPS_SimpleDeclaration)
	{
		return NULL;
	}
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
	pcType = pcSimple->mpcSpecifiers ? pcSimple->mpcSpecifiers->mpcType : NULL;
	if (pcType && (pcType->GetKind() == CPPS_ClassSpecifier))
	{
		return ((CCPPSyntaxClassSpecifier*)pcType)->mpcName;
	}
	if ((pcSimple->macpDeclarators.NumElements() != 1) || (pcSimple->macpDeclarators.GetPtr(0)->GetKind() != CPPS_InitDeclarator))
	{
		return NULL;
	}
	pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0))->mpcDeclarator;
	return pcDeclarator ? pcDeclarator->GetName() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the last definition written outside its class is of, a member class
// template or variable template, given to those made already.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::GiveMemberTemplates(void)
{
	CCPPTemplate*	pcTemplate;
	size			uiNext;

	uiNext = 0;
	do
	{
		pcTemplate = NextTemplate(masOutsideDefinitions.Tail()->Symbol(), NULL, &uiNext);
		if (pcTemplate)
		{
			TakeOutsideDefinitions(pcTemplate);
		}
	}
	while (pcTemplate);
}


//////////////////////////////////////////////////////////////////////////
//
// template<class T> T pi = T(3); declares a variable template, or defines
// one that template<class T> extern T pi; declared, or is that declared
// again.  [temp] 1, [basic.def] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineVariableTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPTemplate*	pcTemplate;
	CCPPVariable*	pcVariable;
	size			i;

	pcTemplate = NULL;
	for (i = 0; !pcTemplate && (i < mapcTemplates.NumElements()); i++)
	{
		//(Each declaration has a symbol of its own.)
		pcTemplate = mapcTemplates.GetPtr(i);
		pcTemplate = (!pcTemplate->mbMember && (pcTemplate->mpcPrimary == pcTemplate) && pcTemplate->mpcSymbol && (pcTemplate->mpcSymbol->meKind == CPPSK_VariableTemplate) && (pcTemplate->mpcSymbol->mlliName == pcSymbol->mlliName) && (pcTemplate->mpcSymbol->mpcScope == pcSymbol->mpcScope)) ? pcTemplate : NULL;
	}
	if (!pcTemplate)
	{
		NewTemplate(pcSymbol, pcDeclaration, pcSimple, false);
	}
	else if (pcSimple->IsExternVariable())
	{
		DeclaredTemplateDefaults(pcDeclaration, pcTemplate->mpcDeclaration);
	}
	else
	{
		DefineTemplate(pcTemplate, pcDeclaration, pcSimple, NULL);
		for (i = 0; i < mapcVariableInstances.NumElements(); i++)
		{
			//One named already is defined by this.
			pcVariable = mapcVariableInstances.GetPtr(i);
			if (pcVariable->mpcTemplate == pcTemplate)
			{
				pcVariable->mpcBindings = RenamedBindings(pcVariable->mpcBindings, pcDeclaration);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class's static member that is a variable template, outside the class:
// template<class T> int S::kind<T*> = 2; and template<> int S::kind<char>
// = 3; specialise it, and template<class T> const int S::size = sizeof(T);
// defines it (its instances are made from this).
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::StaticMemberTemplate(SCPPTemplateForm* psForm)
{
	CCPPTemplate*	pcTemplate;

	pcTemplate = VariableTemplate(psForm->pcName->mpcSymbol, (CCPPSyntaxSimpleDeclaration*)psForm->pcDefined, NULL);
	if (pcTemplate && (psForm->bExplicit || psForm->pcName->GetLast()->mbTemplateArguments))
	{
		Specialisation(psForm->pcName->mpcSymbol, psForm->pcDeclaration, psForm->pcDefined, psForm->pcName->GetLast());
	}
	else if (pcTemplate)
	{
		pcTemplate->Define(psForm->pcDeclaration, psForm->pcDefined, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A member of a class template, or a member template, defined outside its
// class: template<class M> M* CArrayTemplate<M>::Get(size iIndex) { ... },
// template<class M> template<class N> N SBox<M>::Mul(N n) { ... }, of each
// instance's member class (template<class T> int Outer<T>::Inner::Size() {
// ... }: IsOutsideMemberOf), or a class's member template
// (template<class T> int CValue::Size(T* p) { ... }).
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::OutsideMember(SCPPTemplateForm* psForm)
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxTemplateDeclaration*	pcOutermost;
	CCPPSyntaxNameComponent*		pcClassName;
	CCPPTemplate*					pcOwnerTemplate;
	CCPPTemplate*					pcTemplate;
	CCPPSymbol*						pcClassSymbol;
	CCPPClass*						pcClass;

	pcFunction = (CCPPSyntaxFunctionDefinition*)psForm->pcDefined;
	NoDefaultArguments(pcFunction->mpcDeclarator, "A template's member is given its default arguments in its class");
	if (psForm->pcName->macpComponents.NumElements() > 2)
	{
		//A member class named after a partial specialisation, A<T*>::In::G, is the specialisation's.
		for (pcOutermost = psForm->pcDeclaration; pcOutermost->OuterTemplate(); pcOutermost = pcOutermost->OuterTemplate())
		{
		}
		OutsideMemberNameOwner(psForm->pcName, pcOutermost, false);
	}
	pcClassName = psForm->pcName->GetQualifier();
	pcOwnerTemplate = GetComponentTemplate(pcClassName);
	pcClassSymbol = pcOwnerTemplate ? pcOwnerTemplate->mpcSymbol : pcClassName->mpcSymbol;
	if (pcClassSymbol && (pcClassSymbol->meKind == CPPSK_Typedef))
	{
		pcClass = mpcUnit->GetNames()->GetComponentClass(pcClassName, NULL, pcFunction);
		pcClassSymbol = pcClass ? pcClass->mpcSymbol : NULL;
	}
	if (!pcClassSymbol || !pcClassSymbol->IsClass())
	{
		return;
	}
	pcTemplate = NewTemplate(pcClassSymbol, psForm->pcDeclaration, pcFunction, true);
	pcTemplate->mpcMemberOf = IsInMemberTemplate(psForm->pcName) ? psForm->pcName : NULL;
	if (psForm->bOwn)
	{
		pcTemplate->mbMemberTemplate = true;
		pcTemplate->mlliName = mpcUnit->GetFunctionName(psForm->pcName->GetLast());
		pcTemplate->mpcClassDeclaration = psForm->pcClassTemplate;
		pcTemplate->mpcInstance = (psForm->bInstance && (!psForm->pcClassTemplate || (psForm->pcClassTemplate->macpParameters.NumElements() == 0))) ? psForm->pcName : NULL;
		mbInstanceMembers |= (pcTemplate->mpcInstance != NULL);
		return;
	}
	if (pcOwnerTemplate && !pcTemplate->mpcMemberOf)
	{
		pcTemplate->mpcOwner = OutsideMemberOwner(pcOwnerTemplate, pcClassName, psForm->pcDeclaration);
	}
	DefineOutsideMembers(pcTemplate);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name is of a member of a class's member class template,
// S<T>::P<U>::f: what is defined with it is found by it, in each instance's
// own P (NamesTemplateOf).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsInMemberTemplate(CCPPSyntaxName* pcName)
{
	CCPPSyntaxNameComponent*	pcComponent;
	size						i;

	for (i = 0; i + 1 < pcName->macpComponents.NumElements(); i++)
	{
		pcComponent = pcName->GetComponent(i);
		if (pcComponent->mbTemplateArguments && pcComponent->mpcSymbol && pcComponent->mpcSymbol->mpcScope && (pcComponent->mpcSymbol->mpcScope->meKind == CPPSC_Class))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is an instance of what the first uiComponents parts of a
// name defined after the heads (pcHead the innermost of theirs) name: of
// the class template or the specialisation of it that is written so, in a
// class that is.  A part that names no template parameter names one class
// (NamesClass).  [temp.mem] 1, [temp.class.spec.mfunc] 1, 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::NamesTemplateOf(CCPPSyntaxName* pcName, size uiComponents, CCPPSyntaxTemplateDeclaration* pcHead, CCPPClass* pcClass)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPTemplate*				pcPrimary;

	pcComponent = (uiComponents > 0) ? pcName->GetComponent(uiComponents - 1) : NULL;
	if (pcComponent && pcComponent->mpcSymbol && (pcComponent->mpcSymbol->meKind == CPPSK_Typedef))
	{
		return NamesClass(pcName, uiComponents, pcClass);
	}
	if (!pcComponent || !pcClass || (pcClass->mpcSymbol != pcComponent->mpcSymbol))
	{
		return false;
	}
	if (!pcComponent->mbTemplateArguments)
	{
		return !pcClass->mpcEnclosing || NamesTemplateOf(pcName, uiComponents - 1, pcHead, pcClass->mpcEnclosing);
	}
	if (!pcHead || !pcClass->mpcTemplate || !pcComponent->NamesTemplateParameter())
	{
		return NamesClass(pcName, uiComponents, pcClass);
	}
	pcPrimary = pcClass->mpcTemplate->mpcPrimary;
	if (OutsideMemberOwner(pcPrimary, pcComponent, pcHead) != pcClass->mpcTemplate)
	{
		return false;
	}
	if (!pcPrimary->mpcClass)
	{
		return true;
	}
	if (pcPrimary->mbInstances && pcHead->OuterTemplate() && (pcHead->OuterTemplate()->macpParameters.NumElements() > 0))
	{
		return false;
	}
	return NamesTemplateOf(pcName, uiComponents - 1, pcHead->OuterTemplate(), pcPrimary->mpcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// template<> int Size<char>(char c) { ... } or template<> int Size(short);:
// the template's explicit specialisation for these arguments, which must
// come before a use that makes the template's instance.
// [temp.expl.spec] 6, 13
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::FunctionSpecialisation(SCPPTemplateForm* psForm)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPTemplate*			pcPrimary;
	CCPPTemplate*			pcTemplate;
	CCPPTemplate*			pcOther;
	size					i;

	pcDeclarator = psForm->FunctionDeclarator();
	NoDefaultArguments(pcDeclarator, "An explicit specialisation is given no default argument");
	pcPrimary = SpecialisedFunctionTemplate(pcDeclarator);
	if (!pcPrimary && (psForm->pcName->GetLast()->meKind != CPPNC_Identifier))
	{
		//(An identifier that is no template's is the parser's error.)
		mpcDiagnostics->Error(pcDeclarator, "The explicit specialisation is of no function template declared before it");
		return;
	}
	if (!pcPrimary || (pcPrimary->DefinitionKind() != CPPS_FunctionDefinition))
	{
		return;
	}
	pcPrimary = mpcUnit->GetBinder()->DeclaredTemplate(pcPrimary, psForm->FunctionSpecifiers(), pcDeclarator, WrittenArguments(psForm->pcName->GetLast()));
	if (!pcPrimary)
	{
		mpcDiagnostics->Error(pcDeclarator, "The explicit specialisation is of no function template declared before it");
		return;
	}
	if (!IsSpecialisedHere(pcPrimary, psForm->pcDefined))
	{
		return;
	}
	pcTemplate = NewFunctionSpecialisation(pcPrimary, psForm->pcDeclaration, psForm->pcDefined, psForm->pcName->GetLast());
	SpecialisationArguments(pcTemplate, pcDeclarator);
	if (pcTemplate->mszArguments.Empty())
	{
		return;
	}
	pcOther = FindFunctionSpecialisation(pcPrimary, &pcTemplate->mszArguments, pcDeclarator);
	if ((pcOther != pcTemplate) && pcOther->mpcDefinition)
	{
		if (psForm->IsDefinition())
		{
			mpcDiagnostics->Error(pcDeclarator, "The function is defined twice");
		}
		return;
	}
	if (DefineDeclaredSpecialisation(pcTemplate))
	{
		return;
	}
	for (i = 0; (pcOther == pcTemplate) && (i < pcPrimary->mapcInstances.NumElements()); i++)
	{
		if (pcPrimary->mapcInstances.GetPtr(i)->mszArguments.Equals(&pcTemplate->mszArguments))
		{
			mpcDiagnostics->Error(pcDeclarator, "The explicit specialisation is declared after a use of it that made the template's instance");
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// friend int Size<char>(char c); in a class: the friend is the function
// template's instance for these arguments, or its explicit specialisation,
// whichever a call finds, so nothing is declared here.  An error for one
// that is of no template declared before, or that is defined, inline or
// given a default argument.  [temp.friend] 1, [class.friend] 6,
// [temp.expl.spec] 20, [temp.deduct.decl] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::CheckFriendSpecialisation(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, bool bDefinition)
{
	CCPPSyntaxNameComponent*	pcPattern;
	CCPPTemplate*				pcTemplate;

	if (bDefinition)
	{
		mpcDiagnostics->Defer(pcDeclarator->miFirstToken, "A friend that is a template's specialisation isn't defined in the class");
	}
	if (pcSpecifiers->muiFlags & CPPDS_INLINE)
	{
		mpcDiagnostics->Defer(pcDeclarator->miFirstToken, "A friend that is a template's specialisation isn't declared inline");
	}
	NoDefaultArguments(pcDeclarator, "A friend that is a template's specialisation is given no default argument");
	pcPattern = pcDeclarator->GetName()->GetLast();
	pcTemplate = SpecialisedFunctionTemplate(pcDeclarator);
	if (pcTemplate && (pcTemplate->DefinitionKind() == CPPS_FunctionDefinition) && !mpcUnit->GetBinder()->DeclaredTemplate(pcTemplate, pcSpecifiers, pcDeclarator, WrittenArguments(pcPattern)))
	{
		mpcDiagnostics->Defer(pcDeclarator->miFirstToken, "The friend is a specialisation of no function template declared before it");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's explicit specialisation that has been declared
// (template<> int f(int);) is defined by pcTemplate: the instance calls of
// it made is given the definition.  It is written, unless it is inline,
// whether this unit calls it or not, as another that only declares it may.
// False if it wasn't declared before.  [temp.expl.spec] 6, 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DefineDeclaredSpecialisation(CCPPTemplate* pcTemplate)
{
	CCPPTemplate*	pcOther;
	CCPPFunction*	pcFunction;
	size			i;
	bool			bDeclared;

	bDeclared = false;
	for (i = 0; !bDeclared && (i < mapcTemplates.NumElements()); i++)
	{
		pcOther = mapcTemplates.GetPtr(i);
		if ((pcOther != pcTemplate) && (pcOther->mpcPrimary == pcTemplate->mpcPrimary) && (pcOther != pcTemplate->mpcPrimary) && !pcOther->mpcDefinition)
		{
			SpecialisationArguments(pcOther, pcOther->FunctionDeclarator());
			bDeclared = pcOther->mszArguments.Equals(&pcTemplate->mszArguments);
		}
	}
	if (!bDeclared || !pcTemplate->mpcDefinition || !pcTemplate->mpcBindings)
	{
		return bDeclared;
	}
	pcFunction = MakeInstance(pcTemplate->mpcPrimary, pcTemplate->mpcBindings, &pcTemplate->mszArguments, pcTemplate->mpcDefinition);
	if (pcFunction && (pcFunction->mbCalled || IsWrittenUncalled(pcTemplate->FunctionSpecifiers())))
	{
		mpcUnit->RequireFunction(pcFunction);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declared specialisation's definition is written though nothing
// in the unit calls it: it isn't inline, so other units call this one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsWrittenUncalled(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	return !mpcUnit->GetSemanticPass() && !(pcSpecifiers && (pcSpecifiers->muiFlags & (CPPDS_INLINE | CPPDS_CONSTEXPR)));
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's definition: of the template a declaration before
// it declared, which is then defined once, or a template of its own.
// False after an error.  [temp.over.link] 6, [basic.def.odr] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::FunctionTemplateDefinition(SCPPTemplateForm* psForm)
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPTemplate*					pcTemplate;

	pcFunction = (CCPPSyntaxFunctionDefinition*)psForm->pcDefined;
	if (FindFriendTemplate(psForm->pcDeclaration, pcFunction->mpcSpecifiers, pcFunction->mpcDeclarator))
	{
		return mpcDiagnostics->Error(pcFunction->mpcDeclarator, "The function template is defined twice: a class defines it as its friend");
	}
	pcTemplate = FindFunctionTemplate(psForm->pcName->mpcSymbol, psForm->pcDeclaration, pcFunction->mpcDeclarator);
	if (pcTemplate && pcTemplate->mpcDefinition && (pcTemplate->mpcDefinition != pcFunction) && (pcTemplate->mpcDefinition->GetKind() == CPPS_FunctionDefinition) &&
		SameReturnWritten(((CCPPSyntaxFunctionDefinition*)pcTemplate->mpcDefinition)->mpcSpecifiers, pcFunction->mpcSpecifiers))
	{
		return mpcDiagnostics->Error(pcFunction->mpcDeclarator, "The function template is defined twice: one with an equivalent signature is defined already");
	}
	if (pcTemplate && !pcTemplate->mpcDefinition)
	{
		NoDefaultArguments(pcFunction->mpcDeclarator, "A function template is given its default arguments where it is first declared");
		mpcUnit->GetTemplateDefinitions()->CheckExceptions(pcTemplate->mpcDeclarator, pcFunction->mpcDeclarator);
		DefineFunctionTemplate(pcTemplate, psForm->pcDeclaration, pcFunction);
	}
	else
	{
		NewTemplate(psForm->pcName->mpcSymbol, psForm->pcDeclaration, pcFunction, false);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declaration defines a member template of a class (not a class
// template) outside it: template<class T> int CValue::Size(T* p) { ... }.
// Its unit records these first (CCPPUnit::Declarations).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsOutsideMemberTemplate(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxNameComponent*		pcClass;
	SCPPTemplateForm				sForm;

	if (pcDeclaration->GetKind() != CPPS_TemplateDeclaration)
	{
		return false;
	}
	pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcDeclaration;
	if (pcTemplate->mbInstantiation || !pcTemplate->mpcDeclaration || (ClassifyTemplateDeclaration(pcTemplate, &sForm) != CPPTF_OutsideMember) || sForm.pcClassTemplate)
	{
		return false;
	}
	pcClass = sForm.pcName->GetQualifier();
	return pcClass->mpcSymbol && (pcClass->mpcSymbol->meKind == CPPSK_Class) && !GetComponentTemplate(pcClass) && !sForm.bInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// template<class T> T Twice(T v); declares a function template: its
// instances are declarations (what sizeof, decltype and noexcept ask of a
// call needs no more) until it is defined.  Declared again, or after its
// definition, it is the same template, and is given no more default
// arguments: only a function that isn't a template is.  [temp.fct],
// [basic.def.odr] 4, [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DeclareFunctionTemplate(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxSimpleDeclaration* pcSimple)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxName*			pcName;
	CCPPTemplate*			pcTemplate;

	pcDeclarator = (pcSimple->macpDeclarators.NumElements() == 1) ? ((CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0))->mpcDeclarator : NULL;
	//(An operator template has no symbol: it is found by its operator, FindFreeOperator.)
	pcName = (pcDeclarator && pcDeclarator->GetFunctionSuffix()) ? pcDeclarator->GetName() : NULL;
	if (!pcName || (pcName->macpComponents.NumElements() != 1) || (pcSimple->mpcSpecifiers && (pcSimple->mpcSpecifiers->muiFlags & (CPPDS_FRIEND | CPPDS_TYPEDEF))))
	{
		return;
	}
	if (pcName->mpcSymbol ? (pcName->mpcSymbol->meKind != CPPSK_FunctionTemplate) : ((pcName->GetLast()->meKind != CPPNC_Operator) && (pcName->GetLast()->meKind != CPPNC_Literal)))
	{
		return;
	}
	pcTemplate = FindFriendTemplate(pcDeclaration, pcSimple->mpcSpecifiers, pcDeclarator);
	if (pcTemplate)
	{
		//Ordinary lookup finds a friend template defined in its class from here on.  [namespace.memdef] 3
		NoDefaultArguments(pcTemplate->FunctionDeclarator(), "A friend function given a default argument is declared nowhere else");
		if (pcTemplate->mbHidden)
		{
			pcTemplate->mbHidden = false;
			pcTemplate->mpcSymbol = pcName->mpcSymbol;
		}
	}
	else
	{
		pcTemplate = FindFunctionTemplate(pcName->mpcSymbol, pcDeclaration, pcDeclarator);
	}
	if (pcTemplate)
	{
		NoDefaultArguments(pcDeclarator, "A function template is given its default arguments where it is first declared");
		mpcUnit->GetTemplateDefinitions()->CheckExceptions(pcTemplate->FunctionDeclarator(), pcDeclarator);
		DeclaredTemplateDefaults(pcDeclaration, pcTemplate->mpcDeclaration);
		return;
	}
	pcTemplate = NewTemplate(pcName->mpcSymbol, pcDeclaration, NULL, false);
	pcTemplate->mpcDeclarator = pcDeclarator;
	pcTemplate->mpcSpecifiers = pcSimple->mpcSpecifiers;
}


//////////////////////////////////////////////////////////////////////////
//
// A function template declared before is defined: the template is the
// definition's from here on, whose parameters' names its body uses.  The
// instances made of its declaration were declarations only, which nothing
// that is evaluated could call: they are left behind, and the next use of
// one makes it from the definition.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineFunctionTemplate(CCPPTemplate* pcTemplate, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxFunctionDefinition* pcDefinition)
{
	CArrayCPPFunctions	apcDeclared;
	CCPPFunction*		pcDeclared;
	CCPPFunction*		pcFunction;
	size				i;

	DeclaredDefaultArguments(pcTemplate->mpcDeclaration, pcTemplate->mpcDeclarator, pcDeclaration, pcDefinition->mpcDeclarator);
	DeclaredTemplateDefaults(pcTemplate->mpcDeclaration, pcDeclaration);
	apcDeclared.Init();
	apcDeclared.Copy(&pcTemplate->mapcInstances);
	pcTemplate->Define(pcDeclaration, pcDefinition, NULL);
	pcTemplate->mpcDeclarator = NULL;
	pcTemplate->mpcSpecifiers = NULL;
	pcTemplate->mapcInstances.ReInit();

	//An instance that was called while the template was only declared is an instance of its definition: it is
	//written.  [temp.point] 8
	for (i = 0; i < apcDeclared.NumElements(); i++)
	{
		pcDeclared = apcDeclared.GetPtr(i);
		pcFunction = pcDeclared->mbCalled ? InstanceOfFunction(pcTemplate, RenamedBindings(pcDeclared->mpcBindings, pcDeclaration), &pcDeclared->mszArguments, pcDefinition) : NULL;
		if (pcFunction)
		{
			mpcUnit->RequireFunction(pcFunction);
		}
	}
	apcDeclared.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration that may give no default argument (a template's after its
// first, a template's member's outside its class, an explicit
// specialisation's): szError at each it gives.  One that was copied to it
// (DeclaredDefaultArguments) isn't its own: a unit generated again
// (CCPPUnitCompiler::Restart) has the syntax tree the first time left.
// [dcl.fct.default] 4 and 6, [temp.expl.spec] 21
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::NoDefaultArguments(CCPPSyntaxDeclarator* pcDeclarator, const char* szError)
{
	CCPPSyntaxParameter*	pcParameter;
	size					uiParameter;

	uiParameter = 0;
	for (pcParameter = pcDeclarator->NextDefaulted(&uiParameter); pcParameter; pcParameter = pcDeclarator->NextDefaulted(&uiParameter))
	{
		mpcDiagnostics->ReportOnce(pcParameter->mpcDefault, szError);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The default arguments a function template's declaration gave its
// parameters are its definition's too, where that gives none
// (template<class T> T Add(T a, T b = 4); template<class T> T Add(T a, T b)
// { ... }): each is copied to the definition's parameter, naming the
// definition's template parameters, and marked as the declaration's
// (CCPPSyntaxParameter::mbDeclaredDefault).  [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DeclaredDefaultArguments(CCPPSyntaxTemplateDeclaration* pcDeclared, CCPPSyntaxDeclarator* pcDeclaredDeclarator, CCPPSyntaxTemplateDeclaration* pcDefined, CCPPSyntaxDeclarator* pcDefinedDeclarator)
{
	CCPPSyntaxFunctionSuffix*	pcFrom;
	CCPPSyntaxFunctionSuffix*	pcTo;
	CCPPSyntaxParameter*		pcFromParameter;
	CCPPSyntaxParameter*		pcToParameter;
	CCPPSyntaxCopier			cCopier;
	size						i;
	size						j;

	pcFrom = pcDeclaredDeclarator ? pcDeclaredDeclarator->GetFunctionSuffix() : NULL;
	pcTo = pcDefinedDeclarator->GetFunctionSuffix();
	if (!pcFrom || !pcTo || (pcFrom->macpParameters.NumElements() != pcTo->macpParameters.NumElements()))
	{
		return;
	}
	for (i = 0; i < pcFrom->macpParameters.NumElements(); i++)
	{
		pcFromParameter = (CCPPSyntaxParameter*)pcFrom->macpParameters.GetPtr(i);
		pcToParameter = (CCPPSyntaxParameter*)pcTo->macpParameters.GetPtr(i);
		if ((pcFromParameter->GetKind() != CPPS_Parameter) || (pcToParameter->GetKind() != CPPS_Parameter) || !pcFromParameter->mpcDefault || pcToParameter->mpcDefault)
		{
			continue;
		}
		cCopier.Init(mpcTree->GetMemory());
		for (j = 0; (j < pcDeclared->macpParameters.NumElements()) && (j < pcDefined->macpParameters.NumElements()); j++)
		{
			cCopier.Substitute(pcDeclared->ParameterSymbol(j), pcDefined->ParameterSymbol(j));
		}
		pcToParameter->mpcDefault = cCopier.Copy(pcFromParameter->mpcDefault, pcToParameter);
		pcToParameter->mbDeclaredDefault = true;
		cCopier.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A template that is declared is defined by pcDeclaration, of what it
// declares (pcDefined): it has the declaration's default template arguments
// too.  [temp.param] 10
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineTemplate(CCPPTemplate* pcTemplate, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefined, CCPPSyntaxTemplateDeclaration* pcClassDeclaration)
{
	DeclaredTemplateDefaults(pcTemplate->mpcDeclaration, pcDeclaration);
	pcTemplate->Define(pcDeclaration, pcDefined, pcClassDeclaration);
}


//////////////////////////////////////////////////////////////////////////
//
// The default arguments one declaration of a template (pcFrom) gives its
// parameters are another's too (pcTo, the one the template keeps), where
// that gives none: template<class T, class U = int> struct P; and then
// template<class T, class U> struct P { ... };.  Each is copied, naming the
// other's parameters, and marked so.  [temp.param] 10
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DeclaredTemplateDefaults(CCPPSyntaxTemplateDeclaration* pcFrom, CCPPSyntaxTemplateDeclaration* pcTo)
{
	CCPPSyntax*			pcDefault;
	CCPPSyntaxCopier	cCopier;
	size				i;
	size				j;

	if ((pcFrom == pcTo) || (pcFrom->macpParameters.NumElements() != pcTo->macpParameters.NumElements()))
	{
		return;
	}
	for (i = 0; i < pcFrom->macpParameters.NumElements(); i++)
	{
		pcDefault = pcFrom->ParameterDefault(i);
		if (pcFrom->WrittenDefault(i) && pcTo->WrittenDefault(i))
		{
			//[temp.param] 12
			mpcDiagnostics->Error(pcTo->WrittenDefault(i), "A template parameter's default is given once, where the template is first declared to have it");
			return;
		}
		if (!pcDefault || pcTo->ParameterDefault(i) || (pcFrom->macpParameters.GetPtr(i)->GetKind() != pcTo->macpParameters.GetPtr(i)->GetKind()))
		{
			continue;
		}
		cCopier.Init(mpcTree->GetMemory());
		for (j = 0; j < i; j++)
		{
			cCopier.Substitute(pcFrom->ParameterSymbol(j), pcTo->ParameterSymbol(j));
		}
		pcTo->SetDeclaredDefault(i, cCopier.Copy(pcDefault, pcTo->macpParameters.GetPtr(i)));
		cCopier.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function template of the name pcSymbol is, in its scope, that has
// this signature (FunctionTemplateSignature) and these template parameters
// (SameTemplateHeads): the one a declaration declares again, or a
// definition defines.  NULL if there is none.  [temp.over.link] 6
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindFunctionTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPTemplate*	pcTemplate;
	CCPPTemplate*	pcFound;
	CChars			szSignature;
	CChars			szOther;
	int64			lliName;
	size			i;

	lliName = mpcUnit->GetFunctionName(pcDeclarator->GetName()->GetLast());
	szSignature.Init();
	FunctionTemplateSignature(pcDeclaration, pcDeclarator, &szSignature);
	pcFound = NULL;
	for (i = 0; !pcFound && (i < mapcTemplates.NumElements()); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if (pcTemplate->mbMember || pcTemplate->mbHidden || (pcTemplate->mpcPrimary != pcTemplate) || !pcTemplate->IsFunction() || ((pcTemplate->mpcSymbol != NULL) != (pcSymbol != NULL)))
		{
			continue;
		}
		if (pcSymbol ? ((pcTemplate->mpcSymbol->mlliName != pcSymbol->mlliName) || (pcTemplate->mpcSymbol->mpcScope != pcSymbol->mpcScope)) :
			((pcTemplate->mpcNamespace != mpcContext->GetNamespace()) || (mpcUnit->GetFunctionName(pcTemplate->FunctionDeclarator()->GetName()->GetLast()) != lliName)))
		{
			//An operator template, which has no symbol, is one of its operator in its namespace.
			continue;
		}
		szOther.Init();
		FunctionTemplateSignature(pcTemplate->mpcDeclaration, pcTemplate->FunctionDeclarator(), &szOther);
		pcFound = (szOther.Equals(&szSignature) && SameTemplateHeads(pcTemplate->mpcDeclaration, pcDeclaration)) ? pcTemplate : NULL;
		szOther.Kill();
	}
	szSignature.Kill();
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two templates' parameters are the same, whatever each is called:
// of the same kinds, and the values among them of the same types, as
// template<int* P> and template<int& P> aren't.  [temp.over.link] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameTemplateHeads(CCPPSyntaxTemplateDeclaration* pcFirst, CCPPSyntaxTemplateDeclaration* pcSecond)
{
	return SameHeadKinds(pcFirst, pcSecond) && SameHeadTypes(pcFirst, pcSecond, pcFirst, pcSecond);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two templates have as many parameters, each a type, a value or a
// template where the other's is, and a pack where it is; the same for the
// parameters of one that is a template.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameHeadKinds(CCPPSyntaxTemplateDeclaration* pcFirst, CCPPSyntaxTemplateDeclaration* pcSecond)
{
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	CCPPSyntaxTemplateDeclaration*	pcOther;
	size							i;

	if (pcFirst->macpParameters.NumElements() != pcSecond->macpParameters.NumElements())
	{
		return false;
	}
	for (i = 0; i < pcFirst->macpParameters.NumElements(); i++)
	{
		if ((pcFirst->macpParameters.GetPtr(i)->GetKind() != pcSecond->macpParameters.GetPtr(i)->GetKind()) || (mpcArguments->IsPackParameter(pcFirst, i) != mpcArguments->IsPackParameter(pcSecond, i)))
		{
			return false;
		}
		pcOwn = ParameterTemplate(pcFirst->macpParameters.GetPtr(i));
		pcOther = ParameterTemplate(pcSecond->macpParameters.GetPtr(i));
		if (((pcOwn != NULL) != (pcOther != NULL)) || (pcOwn && !SameHeadKinds(pcOwn, pcOther)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the values among two templates' parameters, which are of the same
// kinds, are of the same types: written the same with the parameters of the
// templates around them, up to pcFirstOuter's and pcSecondOuter's, named by
// place, or, where they name none of those, one type written two ways.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameHeadTypes(CCPPSyntaxTemplateDeclaration* pcFirst, CCPPSyntaxTemplateDeclaration* pcSecond, CCPPSyntaxTemplateDeclaration* pcFirstOuter, CCPPSyntaxTemplateDeclaration* pcSecondOuter)
{
	CCPPSyntax*	pcParameter;
	CCPPSyntax*	pcOther;
	CChars		szType;
	CChars		szOther;
	bool		bSame;
	size		i;

	bSame = true;
	for (i = 0; bSame && (i < pcFirst->macpParameters.NumElements()); i++)
	{
		pcParameter = pcFirst->macpParameters.GetPtr(i);
		pcOther = pcSecond->macpParameters.GetPtr(i);
		if (ParameterTemplate(pcParameter))
		{
			bSame = SameHeadTypes(ParameterTemplate(pcParameter), ParameterTemplate(pcOther), pcFirstOuter, pcSecondOuter);
		}
		if (pcParameter->GetKind() != CPPS_Parameter)
		{
			continue;
		}
		szType.Init();
		szOther.Init();
		ValueParameterText((CCPPSyntaxParameter*)pcParameter, pcFirstOuter, &szType);
		ValueParameterText((CCPPSyntaxParameter*)pcOther, pcSecondOuter, &szOther);
		bSame = szType.Equals(&szOther);
		if (!bSame && !strchr(szType.Text(), '$') && !strchr(szOther.Text(), '$'))
		{
			bSame = SameValueType((CCPPSyntaxParameter*)pcParameter, (CCPPSyntaxParameter*)pcOther);
		}
		szOther.Kill();
		szType.Kill();
	}
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two parameters that are values, whose types name no template's
// parameter, are of the same type: a function is its pointer, and const of
// its own isn't of the type.  Two whose types can't be made here are taken
// to be.  [temp.param] 5, 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameValueType(CCPPSyntaxParameter* pcFirst, CCPPSyntaxParameter* pcSecond)
{
	SCPP65Type*	psFirst;
	SCPP65Type*	psSecond;

	mpcDiagnostics->BeginSilentTrial();
	psFirst = mpcUnit->GetDeclarators()->GetParameterType(pcFirst);
	psSecond = mpcUnit->GetDeclarators()->GetParameterType(pcSecond);
	mpcDiagnostics->EndSilentTrial();
	return !psFirst || !psSecond || mpcUnit->GetFunctionDeclarer()->ParameterType(psFirst)->Same(mpcUnit->GetFunctionDeclarer()->ParameterType(psSecond));
}


//////////////////////////////////////////////////////////////////////////
//
// The type of a template's parameter that is a value as it is written, with
// the parameters of the templates around it, up to pcOuter's, named by
// place.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::ValueParameterText(CCPPSyntaxParameter* pcParameter, CCPPSyntaxTemplateDeclaration* pcOuter, CChars* pszDest)
{
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPSymbolKey					cKey;
	CCPPSyntax*						pcNode;

	cKey.Init(mpcTokeniser, mpcTree);
	cKey.AppendParameter(pcParameter, pszDest);
	cKey.Kill();
	pcHead = NULL;
	for (pcNode = pcParameter->mpcParent; pcNode && (pcHead != pcOuter); pcNode = pcNode->mpcParent)
	{
		pcHead = CCPPSyntaxTemplateDeclaration::Of(pcNode);
		if (pcHead)
		{
			NameOuterParametersByPlace(pcHead, pszDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template a template's parameter is, template<class> class T, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPInstantiator::ParameterTemplate(CCPPSyntax* pcParameter)
{
	return (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcTemplate : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's parameters as they are written, after the number of
// its template parameters and with each of those named by its place: what
// template<class T> T f(T) and template<class U> U f(U u) { ... } have the
// same, and another overload of f hasn't.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::FunctionTemplateSignature(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest)
{
	CCPPSymbolKey	cKey;
	CChars			szWritten;

	szWritten.Init();
	cKey.Init(mpcTokeniser, mpcTree);
	cKey.GetSignature(pcDeclarator->GetFunctionSuffix(), &szWritten);
	cKey.Kill();
	NameParametersByPlace(pcDeclaration, &szWritten, pszDest);
	szWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is written (pszWritten) after the number of the template
// declaration's parameters, with each word that is one of those parameters'
// names replaced by its place, $0 for the first: the same for two
// declarations that differ only in what they call their parameters.  A
// place named already, by a declaration inside this one, has another $.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::NameParametersByPlace(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszWritten, CChars* pszDest)
{
	CCPPSyntax*		pcParameter;
	CCPPSymbol*		pcSymbol;
	char*			szText;
	char*			szName;
	size			uiStart;
	size			uiEnd;
	size			i;
	int				iLength;
	bool			bNamed;

	pszDest->Append((int32)pcDeclaration->macpParameters.NumElements());
	szText = pszWritten->Text();
	for (uiStart = 0; uiStart < pszWritten->Length(); uiStart = uiEnd)
	{
		//A word, or one character that isn't of one.
		for (uiEnd = uiStart; (uiEnd < pszWritten->Length()) && (isalnum((unsigned char)szText[uiEnd]) || (szText[uiEnd] == '_')); uiEnd++)
		{
		}
		if (uiEnd == uiStart)
		{
			uiEnd++;
			if (szText[uiStart] == '$')
			{
				pszDest->Append('$');
			}
			pszDest->Append(szText[uiStart]);
			continue;
		}
		bNamed = false;
		for (i = 0; !bNamed && (i < pcDeclaration->macpParameters.NumElements()); i++)
		{
			pcParameter = pcDeclaration->macpParameters.GetPtr(i);
			pcSymbol = (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcSymbol : ((pcParameter->GetKind() == CPPS_Parameter) ? ((CCPPSyntaxParameter*)pcParameter)->mpcSymbol : NULL);
			szName = pcSymbol ? mpcTokeniser->GetIdentifier(pcSymbol->mlliName, &iLength) : NULL;
			if (szName && ((size)iLength == uiEnd - uiStart) && (memcmp(szName, &szText[uiStart], iLength) == 0))
			{
				pszDest->Append('$');
				pszDest->Append((int32)i);
				bNamed = true;
			}
		}
		if (!bNamed)
		{
			pszDest->Append(&szText[uiStart], uiEnd - uiStart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same for a template declaration around the one whose parameters are
// named by place in pszSignature already: one with none, template<>, names
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::NameOuterParametersByPlace(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszSignature)
{
	CChars	szWritten;

	if (pcDeclaration->macpParameters.NumElements() == 0)
	{
		return;
	}
	szWritten.Init(pszSignature);
	pszSignature->Set("");
	NameParametersByPlace(pcDeclaration, &szWritten, pszSignature);
	szWritten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// template<class... T> struct Tuple; declares a class template: one its
// specialisations can specialise before it is defined, or if it never is,
// as a variadic template is often written.  Declared again, it is the
// same template, with the default arguments both give.  [temp.param] 10
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DeclareClassTemplate(CCPPSyntaxElaboratedTypeSpecifier* pcSpecifier, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	CCPPTemplate*	pcTemplate;
	CCPPSymbol*		pcSymbol;

	pcSymbol = (pcSpecifier->mpcName && (pcSpecifier->mpcName->macpComponents.NumElements() == 1)) ? pcSpecifier->mpcName->mpcSymbol : NULL;
	pcTemplate = pcSymbol ? GetTemplate(pcSymbol) : NULL;
	if (pcTemplate)
	{
		DeclaredTemplateDefaults(pcDeclaration, pcTemplate->mpcDeclaration);
	}
	else if (pcSymbol)
	{
		NewTemplate(pcSymbol, pcDeclaration, pcSpecifier, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class template's definition: the template it declared before, if it
// was, now with the definition's parameters and body, or else a new one.
// Its instances made before (A<int>* p;) are of the definition, their
// arguments bound to its parameters.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineClassTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxClassSpecifier* pcSpecifier)
{
	CCPPTemplate*	pcTemplate;

	pcTemplate = pcSymbol ? GetTemplate(pcSymbol) : NULL;
	if (!pcTemplate || !pcTemplate->IsDeclaredClass())
	{
		NewTemplate(pcSymbol, pcDeclaration, pcSpecifier, false);
		return;
	}
	DefineTemplate(pcTemplate, pcDeclaration, pcSpecifier, NULL);
	SpecifyInstances(pcTemplate, pcSpecifier);
}


//////////////////////////////////////////////////////////////////////////
//
// The instances made while the class template was only declared have its
// definition from now on, whose parameters may have other names.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::SpecifyInstances(CCPPTemplate* pcTemplate, CCPPSyntaxClassSpecifier* pcSpecifier)
{
	CCPPClass*	pcClass;
	size		i;

	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if ((pcClass->mpcTemplate == pcTemplate) && !pcClass->mpcSpecifier)
		{
			pcClass->mpcSpecifier = pcSpecifier;
			pcClass->mpcBindings = RenameBindings(pcClass, pcTemplate->mpcDeclaration);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit or partial specialisation of a class or variable template
// (FunctionSpecialisation is a function template's).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::Specialisation(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern)
{
	CCPPTemplate*	pcPrimary;

	pcPrimary = SpecialisedTemplate(pcSymbol, pcDefinition->GetKind(), pcPattern);
	if (!pcPrimary || (pcPrimary->DefinitionKind() != pcDefinition->GetKind()) || !IsSpecialisedHere(pcPrimary, pcDefinition))
	{
		return NULL;
	}
	return NewSpecialisation(pcPrimary, pcDeclaration, pcDefinition, pcPattern);
}


//////////////////////////////////////////////////////////////////////////
//
// The template a specialisation names, NULL if it is none (or an operator
// template, which has no symbol).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::SpecialisedTemplate(CCPPSymbol* pcSymbol, ECPPSyntax eKind, CCPPSyntaxNameComponent* pcPattern)
{
	CCPPTemplate*	pcPrimary;
	int64			lliName;

	//template<> int Size(short s) names a new function; its template is found by name.
	pcPrimary = pcSymbol ? GetTemplate(pcSymbol) : NULL;
	lliName = pcPattern ? mpcUnit->GetComponentName(pcPattern) : -1;
	return (pcPrimary || (lliName == -1)) ? pcPrimary : GetTemplateByName(lliName, eKind, mpcUnit->GetNames()->ComponentLookup(pcPattern));
}


//////////////////////////////////////////////////////////////////////////
//
// A function template of the name a specialisation's declarator has: one
// of the operator, which has no symbol, for an operator's name.  Which
// overload is specialised is DeclaredTemplate's.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::SpecialisedFunctionTemplate(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxNameComponent*	pcPattern;
	CCPPTemplate*				pcPrimary;

	pcPattern = pcDeclarator->GetName()->GetLast();
	pcPrimary = SpecialisedTemplate(pcPattern->mpcSymbol, CPPS_FunctionDefinition, pcPattern);
	return (pcPrimary || (pcPattern->meKind == CPPNC_Identifier)) ? pcPrimary : mpcUnit->GetBinder()->OperatorTemplate(pcDeclarator);
}


//////////////////////////////////////////////////////////////////////////
//
// A template is specialised in its own namespace or one around it: an error
// (and false) elsewhere.  [temp.expl.spec] 2, [temp.class.spec] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsSpecialisedHere(CCPPTemplate* pcPrimary, CCPPSyntax* pcNode)
{
	if (mpcContext->GetNamespace() && !mpcContext->GetNamespace()->Encloses(pcPrimary->mpcNamespace))
	{
		return mpcDiagnostics->Error(pcNode, "A specialisation is declared in a namespace that encloses its template");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments the name's part is written with, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CArraySyntax* CCPPInstantiator::WrittenArguments(CCPPSyntaxNameComponent* pcComponent)
{
	return (pcComponent && pcComponent->mbTemplateArguments) ? &pcComponent->macpTemplateArguments : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name's part is the class template declared by pcPrimary and
// not a specialisation of it: its arguments are the declaration's
// parameters in order (CArrayTemplate<M>), as many as the primary has, a
// pack where it has one (Args<F, R...> isn't template<class... A> struct
// Args's).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::NamesPrimary(CCPPSyntaxNameComponent* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcPrimary)
{
	CCPPSyntax*			pcArgument;
	CCPPSyntax*			pcParameter;
	CCPPSyntaxTypeId*	pcTypeId;
	CCPPSymbol*			pcSymbol;
	size				i;
	bool				bPrimary;

	bPrimary = (pcClass->macpTemplateArguments.NumElements() == pcDeclaration->macpParameters.NumElements()) && (pcDeclaration->macpParameters.NumElements() == pcPrimary->macpParameters.NumElements());
	for (i = 0; bPrimary && (i < pcClass->macpTemplateArguments.NumElements()); i++)
	{
		if (mpcArguments->IsPackParameter(pcDeclaration, i) != mpcArguments->IsPackParameter(pcPrimary, i))
		{
			bPrimary = false;
			break;
		}
		pcArgument = pcClass->macpTemplateArguments.GetPtr(i);
		pcParameter = pcDeclaration->macpParameters.GetPtr(i);
		pcSymbol = NULL;
		if (pcArgument->GetKind() == CPPS_TypeId)
		{
			pcTypeId = (CCPPSyntaxTypeId*)pcArgument;
			if (pcTypeId->mpcSpecifiers && pcTypeId->mpcSpecifiers->GetTypeName() && !(pcTypeId->mpcSpecifiers->muiFlags & CPPDS_CONST) && (!pcTypeId->mpcDeclarator || ((pcTypeId->mpcDeclarator->NumPointers() == 0) && (pcTypeId->mpcDeclarator->macpSuffixes.NumElements() == 0))))
			{
				pcSymbol = pcTypeId->mpcSpecifiers->GetTypeName()->mpcSymbol;
			}
		}
		else if (pcArgument->GetKind() == CPPS_IdExpression)
		{
			pcSymbol = ((CCPPSyntaxIdExpression*)pcArgument)->mpcName->mpcSymbol;
		}
		bPrimary = pcSymbol && (pcSymbol == ((pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcSymbol : ((CCPPSyntaxParameter*)pcParameter)->mpcSymbol));
	}
	return bPrimary;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template a member function defined outside it belongs to: the
// primary if the name is its (NamesPrimary), else the partial specialisation
// with the same arguments written the same way (SAlign<T*>), whatever each
// calls its template parameters (NameParametersByPlace: template<class U> int
// SAlign<U*>::F() is a member of template<class T> struct SAlign<T*>).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::OutsideMemberOwner(CCPPTemplate* pcPrimary, CCPPSyntaxNameComponent* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	CCPPTemplate*	pcTemplate;
	CChars			szClass;
	CChars			szPattern;
	CChars			szWritten;
	size			i;

	if (!pcClass->mbTemplateArguments)
	{
		return pcPrimary;
	}
	if (NamesPrimary(pcClass, pcDeclaration, pcPrimary->mpcDeclaration))
	{
		return pcPrimary;
	}

	szWritten.Init();
	pcClass->PrettyPrint(&szWritten, 0);
	szClass.Init();
	NameParametersByPlace(pcDeclaration, &szWritten, &szClass);
	szWritten.Kill();
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if ((pcTemplate->mpcPrimary != pcPrimary) || (pcTemplate == pcPrimary) || !pcTemplate->mpcPattern)
		{
			continue;
		}
		szWritten.Init();
		pcTemplate->mpcPattern->PrettyPrint(&szWritten, 0);
		szPattern.Init();
		NameParametersByPlace(pcTemplate->mpcDeclaration, &szWritten, &szPattern);
		szWritten.Kill();
		if (szPattern.Equals(&szClass))
		{
			szPattern.Kill();
			szClass.Kill();
			return pcTemplate;
		}
		szPattern.Kill();
	}
	szClass.Kill();
	return pcPrimary;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template a member defined outside its class is of, from its
// name (A<T*>::n, A<T*>::In::G): the first class template the name is
// qualified by, or the partial specialisation written as that qualifier is
// (OutsideMemberOwner).  NULL if no class template qualifies it.
//
// The parser looks no specialisation up, so what follows one in the name
// it looked up in the primary template, where it may not be or be
// something else.  Each member class named after a partial specialisation
// is found here in the specialisation's class, and the member too if
// bMember (a static data member, which is defined by its symbol): their
// components, and the name for its last, get those symbols.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::OutsideMemberNameOwner(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcDeclaration, bool bMember)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPTemplate*				pcPrimary;
	CCPPTemplate*				pcOwner;
	CCPPScope*					pcScope;
	CCPPSymbol*					pcSymbol;
	int64						lliName;
	size						uiNumComponents;
	size						i;

	uiNumComponents = pcName->macpComponents.NumElements();
	pcComponent = NULL;
	pcPrimary = NULL;
	for (i = 0; !pcPrimary && (i + 1 < uiNumComponents); i++)
	{
		pcComponent = pcName->GetComponent(i);
		pcPrimary = pcComponent->mbTemplateArguments ? GetComponentTemplate(pcComponent) : NULL;
	}
	if (!pcPrimary)
	{
		return NULL;
	}
	pcOwner = OutsideMemberOwner(pcPrimary, pcComponent, pcDeclaration);
	if ((pcOwner == pcPrimary) || (pcOwner->DefinitionKind() != CPPS_ClassSpecifier))
	{
		return pcOwner;
	}

	pcScope = ((CCPPSyntaxClassSpecifier*)pcOwner->mpcDefinition)->mpcScope;
	for (; pcScope && (i < uiNumComponents) && (bMember || (i + 1 < uiNumComponents)); i++)
	{
		pcComponent = pcName->GetComponent(i);
		lliName = mpcUnit->GetComponentName(pcComponent);
		pcSymbol = (lliName != -1) ? pcScope->FindHere(lliName) : NULL;
		if (!pcSymbol)
		{
			break;
		}
		pcComponent->mpcSymbol = pcSymbol;
		if (i + 1 == uiNumComponents)
		{
			pcName->mpcSymbol = pcSymbol;
		}
		pcScope = pcSymbol->mpcMembers;
	}
	return pcOwner;
}


//////////////////////////////////////////////////////////////////////////
//
// The function template of a namespace that pcTemplate is another
// declaration of, where one of the two is a friend defined in its class, or
// NULL.  [temp.over.link] 6
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindSameTemplate(CCPPTemplate* pcTemplate)
{
	CCPPTemplate*	pcOther;
	int64			lliName;
	size			i;

	lliName = mpcUnit->GetFunctionName(pcTemplate->FunctionDeclarator()->GetName()->GetLast());
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcOther = mapcTemplates.GetPtr(i);
		if (pcOther->mbMember || pcOther->mpcClass || (pcOther->mpcPrimary != pcOther) || !pcOther->IsFunction() || (!pcTemplate->mpcFriendOf && !pcOther->mpcFriendOf))
		{
			continue;
		}
		if ((mpcUnit->GetFunctionName(pcOther->FunctionDeclarator()->GetName()->GetLast()) == lliName) &&
			(pcTemplate->mpcFriendOf ? mpcUnit->GetBinder()->IsSameTemplate(pcTemplate, pcOther) : mpcUnit->GetBinder()->IsSameTemplate(pcOther, pcTemplate)))
		{
			return pcOther;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// template<class T> friend int F(const C& c, T t) { ... } in a class is a
// template of the class's namespace: C<int>'s is another than C<char>'s,
// unless they are declared the same, when it is defined twice.  One the
// namespace declares is defined by it.  False after an error.
// [temp.friend] 1, 5, [basic.def.odr] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::FriendTemplate(CCPPClass* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxFunctionDefinition* pcDefinition, int64 lliName)
{
	CCPPTemplate	cFriend;
	CCPPTemplate*	pcTemplate;

	cFriend.Init(NULL, pcDeclaration, pcDefinition, false, mpcContext->GetNamespace());
	cFriend.mpcFriendOf = pcClass;
	pcTemplate = FindSameTemplate(&cFriend);
	cFriend.Kill();
	if (!pcTemplate)
	{
		pcTemplate = NewTemplate(NULL, pcDeclaration, pcDefinition, false);
		pcTemplate->mpcFriendOf = pcClass;
		pcTemplate->mbHidden = true;
		pcTemplate->mlliName = lliName;
		return true;
	}
	if (pcTemplate->mpcDefinition)
	{
		return mpcDiagnostics->Defer(pcDefinition->mpcDeclarator->miFirstToken, "The function template is defined twice: this friend is defined already");
	}
	NoDefaultArguments(pcDefinition->mpcDeclarator, "A friend function given a default argument is declared nowhere else");
	mpcUnit->GetTemplateDefinitions()->CheckExceptions(pcTemplate->mpcDeclarator, pcDefinition->mpcDeclarator);
	pcTemplate->mpcFriendOf = pcClass;
	DefineFunctionTemplate(pcTemplate, pcDeclaration, pcDefinition);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The friend template defined in a class that a declaration of a namespace
// declares again, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindFriendTemplate(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPTemplate	cTemplate;
	CCPPTemplate*	pcFriend;

	cTemplate.Init(NULL, pcDeclaration, NULL, false, mpcContext->GetNamespace());
	cTemplate.mpcDeclarator = pcDeclarator;
	cTemplate.mpcSpecifiers = pcSpecifiers;
	pcFriend = FindSameTemplate(&cTemplate);
	cTemplate.Kill();
	return pcFriend;
}



//////////////////////////////////////////////////////////////////////////
//
// A new template, kept until the unit is killed.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::NewTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, bool bMember)
{
	CCPPTemplate*	pcTemplate;

	pcTemplate = NewMalloc<CCPPTemplate>();
	pcTemplate->Init(pcSymbol, pcDeclaration, pcDefinition, bMember, mpcContext->GetNamespace());
	mapcTemplates.Add(pcTemplate);
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// A new specialisation of the template pcPrimary, for the arguments
// pcPattern gives.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::NewSpecialisation(CCPPTemplate* pcPrimary, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern)
{
	CCPPTemplate*	pcTemplate;

	pcTemplate = NewTemplate(pcPrimary->mpcSymbol, pcDeclaration, pcDefinition, false);
	pcTemplate->mpcPrimary = pcPrimary;
	pcTemplate->mpcPattern = pcPattern;
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// A function template's explicit specialisation, defined or only declared
// (mpcDefinition is then NULL).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::NewFunctionSpecialisation(CCPPTemplate* pcPrimary, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefined, CCPPSyntaxNameComponent* pcPattern)
{
	CCPPTemplate*					pcTemplate;
	CCPPSyntaxSimpleDeclaration*	pcSimple;

	pcSimple = CCPPSyntaxSimpleDeclaration::Of(pcDefined);
	pcTemplate = NewSpecialisation(pcPrimary, pcDeclaration, pcSimple ? NULL : pcDefined, pcPattern);
	if (pcSimple)
	{
		pcTemplate->mpcDeclarator = ((CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0))->mpcDeclarator;
		pcTemplate->mpcSpecifiers = pcSimple->mpcSpecifiers;
	}
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Two functions by where their definitions start.
//
//////////////////////////////////////////////////////////////////////////
static int CompareCPPFunctionDefinitions(const void* pvLeft, const void* pvRight)
{
	int32	iLeft;
	int32	iRight;

	iLeft = (*((CCPPFunction**)pvLeft))->mpcDefinition->miFirstToken;
	iRight = (*((CCPPFunction**)pvRight))->mpcDefinition->miFirstToken;
	return (iLeft < iRight) ? -1 : ((iLeft > iRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// template class Name<Arguments>; generates every member function of the instance
// that has a definition, and template int Max<int>(int, int); (or Max(int, int))
// the function template's instance.  extern template ... (bExtern) generates
// neither: the unit uses the instance another unit's explicit instantiation
// generates (IsInstantiatedElsewhere).  An explicit instantiation after an extern
// one in the same unit generates the instance.  [temp.explicit]  The functions
// are generated in the order they are defined, as a class's that isn't a
// template are, also those waiting already: what the inliner makes of them
// depends on it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::ExplicitInstantiation(CCPPSyntax* pcDeclaration, bool bExtern)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxTypeSpecifier*		pcType;
	CCPPSyntaxName*					pcName;
	CCPPClass*						pcClass;
	CCPPFunction*					pcFunction;
	CArrayCPPFunctions				apcDefined;
	size							i;

	pcType = NULL;
	pcSimple = NULL;
	if (pcDeclaration->GetKind() == CPPS_SimpleDeclaration)
	{
		pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
		pcType = pcSimple->mpcSpecifiers ? pcSimple->mpcSpecifiers->mpcType : NULL;
	}
	if (pcSimple && (pcSimple->macpDeclarators.NumElements() == 1))
	{
		return ExplicitFunctionInstantiation((CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0), bExtern);
	}
	if (!pcType || (pcSimple->macpDeclarators.NumElements() != 0) || ((pcType->GetKind() != CPPS_ElaboratedTypeSpecifier) && (pcType->GetKind() != CPPS_NamedTypeSpecifier)))
	{
		return mpcDiagnostics->Error(pcDeclaration, "Only explicit instantiations of class templates and function templates are supported by the compiler yet");
	}
	pcName = (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier) ? ((CCPPSyntaxElaboratedTypeSpecifier*)pcType)->mpcName : ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName;
	pcClass = mpcUnit->GetNames()->GetNameClass(pcName, pcDeclaration);
	if (!pcClass)
	{
		return false;
	}
	if (bExtern)
	{
		//Its members are declared when it is completed, wherever that is.
		pcClass->mbExternInstance = true;
		return true;
	}
	pcClass->mbExternInstance = false;
	if (!ExplicitlyInstantiatedOnce(pcClass, pcDeclaration) || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcDeclaration))
	{
		return false;
	}
	//The defined functions by where their definitions are (TimSort keeps the order of equals), then those the compiler
	//writes.
	apcDefined.Init();
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (pcFunction->mpcDefinition)
		{
			apcDefined.Add(pcFunction);
		}
	}
	apcDefined.TimSort(&CompareCPPFunctionDefinitions);
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (!pcFunction->mpcDefinition && pcFunction->mbImplicit)
		{
			apcDefined.Add(pcFunction);
		}
	}
	//One already waiting (called before its definition was seen) waits again in its place in that order.
	for (i = 0; i < apcDefined.NumElements(); i++)
	{
		pcFunction = apcDefined.GetPtr(i);
		if (pcFunction->mbQueued && !pcFunction->mbGenerated)
		{
			mpcUnit->Unqueue(pcFunction);
		}
		mpcUnit->RequireFunction(pcFunction);
	}
	apcDefined.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A specialisation (pvInstance, a class or a function) is explicitly
// instantiated once in a unit, not extern; an error (and false) the
// second time.  [temp.spec] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::ExplicitlyInstantiatedOnce(void* pvInstance, CCPPSyntax* pcNode)
{
	char	c;

	if (mcExplicitInstances.Get((int64)(size)pvInstance))
	{
		return mpcDiagnostics->Error(pcNode, "The specialisation is explicitly instantiated twice");
	}
	c = 1;
	mcExplicitInstances.Put((int64)(size)pvInstance, &c);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The member function of a class template's instance that template int
// B<int>::K(); names, the one of the declarator's type where it has several
// of the name.  NULL if there is none.  [temp.explicit] 1, 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::ExplicitMember(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPSyntaxName*		pcName;
	CCPPClass*			pcClass;
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcFound;
	SCPP65Type*			psType;
	int64				lliName;
	size				i;
	bool				bTemplate;

	pcName = pcInit->mpcDeclarator->GetName();
	pcClass = mpcUnit->GetNames()->GetComponentClass(pcName->GetQualifier(), NULL, pcInit);
	if (!pcClass || !pcClass->mpcTemplate || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcInit))
	{
		return NULL;
	}
	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	mpcContext->EnterBindings(pcClass->mpcBindings);
	mpcDiagnostics->BeginQuiet();
	psType = mpcDeclarators->GetType(NULL, pcInit->mpcDeclarator, pcInit);
	mpcDiagnostics->EndQuiet();
	mpcContext->LeaveBindings();
	bTemplate = ExplicitMemberTemplate(pcInit) != NULL;
	pcFound = NULL;
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if ((pcFunction->mlliName != lliName) || pcFunction->mpcTemplate)
		{
			continue;
		}
		if ((!pcFound && !bTemplate) || (psType && psType->IsFunction() && psType->papsParameters && (psType->papsParameters->NumElements() == pcFunction->mapsParameters.NumElements()) && mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction)->papsParameters && SameParameters(psType, mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction))))
		{
			pcFound = pcFunction;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function of a class template's instance is explicitly
// instantiated: it is generated unless bExtern.  [temp.explicit] 1, 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::ExplicitMemberInstantiation(CCPPFunction* pcFunction, bool bExtern)
{
	pcFunction->mbExternInstance = bExtern;
	if (!bExtern && pcFunction->mpcDefinition)
	{
		mpcUnit->RequireFunction(pcFunction);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member template of the name template int A::f<int>(int); gives, of the
// class it names itself: DeclaredTemplate chooses among them.  NULL if
// there is none.  [temp.explicit] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::ExplicitMemberTemplate(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPSyntaxName*		pcName;
	CCPPClass*			pcClass;
	CCPPTemplate*		pcTemplate;
	CCPPTemplate*		pcFound;
	int64				lliName;
	size				i;

	pcName = pcInit->mpcDeclarator->GetName();
	pcClass = mpcUnit->GetNames()->GetComponentClass(pcName->GetQualifier(), NULL, pcInit);
	if (!pcClass || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcInit))
	{
		return NULL;
	}
	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	pcFound = NULL;
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if (pcTemplate->mbMemberTemplate && (pcTemplate->mpcClass == pcClass) && (pcTemplate->mlliName == lliName) && pcTemplate->mpcDeclarator && pcTemplate->mpcDeclarator->GetFunctionSuffix())
		{
			DefineMemberTemplate(pcTemplate);
			pcFound = pcFound ? pcFound : pcTemplate;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two function types have the same parameter types.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameParameters(SCPP65Type* psFirst, SCPP65Type* psSecond)
{
	size	i;

	if (!psFirst->papsParameters || !psSecond->papsParameters || (psFirst->papsParameters->NumElements() != psSecond->papsParameters->NumElements()))
	{
		return false;
	}
	for (i = 0; i < psFirst->papsParameters->NumElements(); i++)
	{
		if (!psFirst->papsParameters->GetPtr(i)->Same(psSecond->papsParameters->GetPtr(i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// template int Max<int>(int a, int b); and template int Max(int, int); name the
// instance of the function template Max whose arguments are the explicit ones
// and those deduced from the parameters' types.  Generated unless bExtern.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::ExplicitFunctionInstantiation(CCPPSyntaxInitDeclarator* pcInit, bool bExtern)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPTemplate*				pcTemplate;
	CCPPTemplateArguments*		pcBindings;
	CCPPFunction*				pcFunction;
	SCPP65Type*					psType;
	CArrayCPP65Types			apsParameters;
	CCPPDeduction				cDeduction;
	CChars						szArguments;
	int64						lliName;
	size						i;

	pcName = pcInit->mpcDeclarator ? pcInit->mpcDeclarator->GetName() : NULL;
	pcSuffix = pcInit->mpcDeclarator ? pcInit->mpcDeclarator->GetFunctionSuffix() : NULL;
	if (pcName && !pcInit->mpcDeclarator->IsFunction())
	{
		return ExplicitVariableInstantiation(pcInit, bExtern);
	}
	if (!pcName || !pcSuffix)
	{
		return mpcDiagnostics->Error(pcInit, "Only explicit instantiations of class templates, their member functions and function templates are supported by the compiler yet");
	}
	pcComponent = pcName->GetLast();
	if (pcName->IsQualifiedByClass())
	{
		pcFunction = pcComponent->mbTemplateArguments ? NULL : ExplicitMember(pcInit);
		if (pcFunction)
		{
			return ExplicitMemberInstantiation(pcFunction, bExtern);
		}
		pcTemplate = ExplicitMemberTemplate(pcInit);
	}
	else
	{
		pcTemplate = pcName->mpcSymbol ? GetTemplate(pcName->mpcSymbol) : NULL;
	}
	if (!pcName->IsQualifiedByClass() && (!pcTemplate || !pcTemplate->IsFunction()))
	{
		lliName = mpcUnit->GetComponentName(pcComponent);
		pcTemplate = (lliName != -1) ? GetTemplateByName(lliName, CPPS_FunctionDefinition, mpcUnit->GetNames()->ComponentLookup(pcComponent)) : mpcUnit->GetBinder()->OperatorTemplate(pcInit->mpcDeclarator);
	}
	pcSimple = pcInit->GetDeclaration();
	if (pcTemplate && pcSimple)
	{
		pcTemplate = mpcUnit->GetBinder()->DeclaredTemplate(pcTemplate, pcSimple->mpcSpecifiers, pcInit->mpcDeclarator, WrittenArguments(pcComponent));
	}
	if (!pcTemplate)
	{
		return mpcDiagnostics->Error(pcInit, pcName->IsQualifiedByClass() ? "The explicit instantiation names no member function of the instance, or member template, of its type" : "The explicit instantiation names no function template");
	}

	//The parameters' types are the deduced arguments' (as FindFunctionSpecialisation deduces them).
	mpcContext->EnterBindings(pcTemplate->mpcClass ? pcTemplate->mpcClass->mpcBindings : NULL);
	apsParameters.Init();
	for (i = 0; i < pcSuffix->macpParameters.NumElements(); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		psType = mpcDeclarators->GetParameterType(pcParameter);
		apsParameters.Add(psType ? psType->WithoutReference() : NULL);
	}
	psType = pcSimple ? mpcDeclarators->GetDeclaredFunctionType(pcSimple->mpcSpecifiers, pcInit->mpcDeclarator) : NULL;
	cDeduction.Init(mpcUnit, pcTemplate);
	cDeduction.Deduce(&apsParameters, NULL);
	if (psType && psType->IsFunction())
	{
		cDeduction.DeduceReturned(psType);
	}
	szArguments.Init();
	pcBindings = mpcArguments->BindArguments(pcTemplate, WrittenArguments(pcComponent), cDeduction.GetTypes(), &szArguments, pcInit, cDeduction.GetValues(), cDeduction.GetPacks());
	cDeduction.Kill();
	apsParameters.Kill();
	mpcContext->LeaveBindings();

	pcFunction = pcBindings ? InstanceOfFunction(pcTemplate, pcBindings, &szArguments, pcInit) : NULL;
	szArguments.Kill();
	if (!pcFunction)
	{
		return false;
	}
	if (!bExtern && !ExplicitlyInstantiatedOnce(pcFunction, pcInit))
	{
		return false;
	}
	pcFunction->mbExternInstance = bExtern;
	if (!bExtern)
	{
		mpcUnit->RequireFunction(pcFunction);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// template int gtValue<int>; names a variable template's instance, and
// template int S<int>::siValue; a static data member of a class template's
// instance: either is defined in the unit, as one that is used is (each
// unit that defines it writes it in a COMDAT section, and the link keeps
// one).  Its type is the one the declaration gives.  extern template ...
// (bExtern) defines nothing; a unit that uses the variable still defines
// it, which the link makes one.  [temp.explicit] 1, 3, 10
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::ExplicitVariableInstantiation(CCPPSyntaxInitDeclarator* pcInit, bool bExtern)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxName*					pcName;
	CCPPClass*						pcClass;
	CCPPVariable*					pcVariable;
	SCPP65Type*						psType;

	pcName = pcInit->mpcDeclarator->GetName();
	if (pcInit->mpcInitializer)
	{
		return mpcDiagnostics->Error(pcInit, "An explicit instantiation has no initialiser");
	}
	if (pcName->mpcSymbol && (pcName->mpcSymbol->meKind == CPPSK_VariableTemplate))
	{
		pcVariable = VariableInstance(pcName, pcInit);
	}
	else
	{
		pcClass = pcName->IsQualifiedByClass() ? mpcUnit->GetNames()->NameQualifierClass(pcName, pcInit) : NULL;
		if (!pcClass || !pcClass->mpcTemplate || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcInit))
		{
			return mpcDiagnostics->Error(pcInit, "The explicit instantiation names no variable template or static data member of a class template's instance");
		}
		pcVariable = pcName->mpcSymbol ? OwnStatic(pcClass, pcName->mpcSymbol) : NULL;
		if (!pcVariable)
		{
			return mpcDiagnostics->Error(pcInit, "The class template's instance has no static data member of the name");
		}
	}
	if (!pcVariable)
	{
		return false;
	}

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	psType = mpcDeclarators->GetType(pcSimple->mpcSpecifiers, pcInit->mpcDeclarator, pcInit);
	if (!psType)
	{
		return false;
	}
	if (!psType->Same(pcVariable->mpsType))
	{
		return mpcDiagnostics->Error(pcInit, "The explicit instantiation's type isn't the variable's");
	}
	if (bExtern)
	{
		return true;
	}
	if (!ExplicitlyInstantiatedOnce(pcVariable, pcInit))
	{
		return false;
	}
	pcVariable->Refer();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function is generated by the unit with its explicit instantiation, not by
// this one: an instance extern template names (of a function template, or a member
// of a class template defined outside the class) that isn't inline, constexpr or
// written by the compiler.  [temp.explicit] 10: those still are generated where
// used.  The index's and the IDE's checks check it as ever.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsInstantiatedElsewhere(CCPPFunction* pcFunction)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxName*					pcName;

	pcDefinition = pcFunction->mpcDefinition;
	if (mpcUnit->GetSemanticPass() || !pcDefinition || pcFunction->mbImplicit)
	{
		return false;
	}
	if (pcDefinition->mpcSpecifiers && (pcDefinition->mpcSpecifiers->muiFlags & (CPPDS_INLINE | CPPDS_CONSTEXPR)))
	{
		return false;
	}
	if (pcFunction->mbExternInstance)
	{
		return true;
	}

	//A member template's instance isn't the class's to instantiate.  A member defined in the class is inline.
	if (!pcFunction->mpcClass || !pcFunction->mpcClass->mbExternInstance || pcFunction->mpcTemplate)
	{
		return false;
	}
	pcName = pcDefinition->mpcDeclarator ? pcDefinition->mpcDeclarator->GetName() : NULL;
	return pcName && pcName->IsQualifiedByClass();
}


//////////////////////////////////////////////////////////////////////////
//
// The member class template of the symbol that pcClass has, or if it is
// NULL the class it is named in (MemberScopeClass: for a class template's
// member, its instance in use), the class laid out first, as it keeps its
// member templates then (while it is, those declared so far).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::MemberClassTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass)
{
	pcClass = pcClass ? pcClass : mpcUnit->GetNames()->MemberScopeClass(pcSymbol);
	return (pcClass && mpcUnit->GetClasses()->MembersKnown(pcClass, NULL)) ? OwnTemplate(pcSymbol, pcClass) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The template pcSymbol declares.  A function template declared before it is
// defined has a symbol for each declaration (chained by mpcNext); the template is
// recorded under the definition's.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::GetTemplate(CCPPSymbol* pcSymbol)
{
	CCPPTemplate*	pcTemplate;
	CCPPSymbol*		pcDeclaration;
	size			i;

	//A member class template is its class's: the class in use where it is named.
	if (pcSymbol && (pcSymbol->meKind == CPPSK_ClassTemplate) && pcSymbol->mpcScope && (pcSymbol->mpcScope->meKind == CPPSC_Class))
	{
		return MemberClassTemplate(pcSymbol, NULL);
	}
	for (pcDeclaration = pcSymbol; pcDeclaration; pcDeclaration = pcDeclaration->mpcNext)
	{
		if ((pcDeclaration != pcSymbol) && (pcDeclaration->meKind != pcSymbol->meKind))
		{
			continue;
		}
		for (i = 0; i < mapcTemplates.NumElements(); i++)
		{
			pcTemplate = mapcTemplates.GetPtr(i);
			if (!pcTemplate->mbMember && (pcTemplate->mpcPrimary == pcTemplate) && (pcTemplate->mpcSymbol == pcDeclaration))
			{
				return pcTemplate;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A primary template by name, of a class or a function (eDefinition): one
// visible from pcLookup, else any.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::GetTemplateByName(int64 lliName, ECPPSyntax eDefinition, CCPPScope* pcLookup)
{
	CCPPTemplate*	pcTemplate;
	CCPPTemplate*	pcFound;
	size			i;

	pcFound = NULL;
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if (!pcTemplate->mbMember && (pcTemplate->mpcPrimary == pcTemplate) && pcTemplate->mpcSymbol && (pcTemplate->mpcSymbol->mlliName == lliName) && (pcTemplate->DefinitionKind() == eDefinition))
		{
			if (pcTemplate->mpcSymbol->mpcScope->Encloses(pcLookup))
			{
				return pcTemplate;
			}
			pcFound = pcFound ? pcFound : pcTemplate;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template a name's component names.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::GetComponentTemplate(CCPPSyntaxNameComponent* pcComponent)
{
	int64	lliName;

	lliName = mpcUnit->GetComponentName(pcComponent);
	return (lliName != -1) ? GetTemplateByName(lliName, CPPS_ClassSpecifier, mpcUnit->GetNames()->ComponentLookup(pcComponent)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two function declarations' return types are written the same
// (template<class T> int F(T) and long F(T) are two templates).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SameReturnWritten(CCPPSyntaxDeclSpecifiers* pcFirst, CCPPSyntaxDeclSpecifiers* pcSecond)
{
	CChars	szFirst;
	CChars	szSecond;
	bool	bSame;

	if (!pcFirst || !pcSecond)
	{
		return pcFirst == pcSecond;
	}
	szFirst.Init();
	szSecond.Init();
	pcFirst->PrettyPrint(&szFirst, 0);
	pcSecond->PrettyPrint(&szSecond, 0);
	bSame = szFirst.Equals(&szSecond);
	szSecond.Kill();
	szFirst.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a class template for the arguments, made if it is new.  It is
// laid out when it is first needed whole, from the most specialised definition
// that matches the arguments.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::InstantiateClass(CCPPTemplate* pcTemplate, CArraySyntax* papcArguments, CCPPSyntax* pcNode)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*				pcClass;
	CChars					szArguments;

	szArguments.Init();
	pcBindings = mpcArguments->BindArguments(pcTemplate, papcArguments, NULL, &szArguments, pcNode);
	pcClass = pcBindings ? InstanceOfClass(pcTemplate, pcBindings, &szArguments, pcNode) : NULL;
	szArguments.Kill();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a class template for arguments that have been bound
// (pszArguments is them mangled), made if it is new.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::InstanceOfClass(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, CChars* pszArguments, CCPPSyntax* pcNode)
{
	CCPPTemplateArguments*	pcSpecialised;
	CCPPTemplateArguments*	pcPrimary;
	CCPPTemplate*	pcSpecialisation;
	CCPPClass*		pcClass;
	size			i;

	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (pcClass->mpcTemplate && (pcClass->mpcTemplate->mpcPrimary == pcTemplate) && pcClass->mszArguments.Equals(pszArguments))
		{
			return pcClass;
		}
	}

	pcSpecialised = NULL;
	pcPrimary = NULL;
	pcSpecialisation = pcBindings->mbSelf ? NULL : FindSpecialisation(pcTemplate, pcBindings, &pcSpecialised, pcNode);
	if (pcSpecialisation)
	{
		pcTemplate = pcSpecialisation;
		pcPrimary = pcBindings;
		pcBindings = pcSpecialised;
	}
	if (pcTemplate->mpcPrimary->mpcClass && !pcBindings->mpcOuter)
	{
		//A member class template's instance sees the template arguments of the class it is in.
		pcBindings->mpcOuter = MemberTemplateClassBindings(pcTemplate->mpcClass ? pcTemplate : pcTemplate->mpcPrimary);
	}

	if (!CanInstantiate(pcTemplate, pcNode))
	{
		return NULL;
	}

	//An instance used before the template was defined (UndefinedInstance) becomes this instance.
	pcClass = NULL;
	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		if (mpcUnit->GetClasses()->GetClassList()->GetPtr(i)->IsInstanceNamed(pcTemplate->mpcSymbol) && mpcUnit->GetClasses()->GetClassList()->GetPtr(i)->mszArguments.Equals(pszArguments))
		{
			pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
			pcClass->mpcSymbol = pcTemplate->mpcSymbol;
			pcClass->mszArguments.Kill();
			pcClass->mszArguments.Init();
			break;
		}
	}
	if (!pcClass)
	{
		pcClass = mpcUnit->GetClasses()->NewClass(pcTemplate->mpcSymbol, pcTemplate->mpcSymbol->mlliName);
	}
	pcClass->mpcTemplate = pcTemplate;
	Needed(&pcClass->msNeeded);
	pcClass->mpcSpecifier = pcTemplate->IsDeclaredClass() ? NULL : (CCPPSyntaxClassSpecifier*)pcTemplate->mpcDefinition;
	pcClass->mpcBindings = pcBindings;
	pcClass->mpcPrimaryBindings = pcPrimary;
	pcBindings->mpcClass = pcClass;
	pcClass->mszArguments.Append(pszArguments);
	if (!pcTemplate->mpcDefinition)
	{
		//C<A>, C standing for itself (PlaceholderTemplate): a class with nothing in it, as A's is.
		pcClass->mbEmpty = true;
		pcClass->meState = CPPCS_Complete;
		mpcTypes->SetClassBytes(pcClass->mpsType, 1);
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that stands for a template's type parameter where the
// template is checked as itself: one for each parameter, complete, with
// nothing in it, and written as the parameter's name (CCPPTypeWriter).
// A value of it can be declared, copied, pointed to and passed; what is
// asked of it that only an argument would have (a member, an operator, a
// conversion) isn't there, so an expression that needs one has no type.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::PlaceholderClass(CCPPSymbol* pcParameter)
{
	CCPPClass*	pcClass;
	size		i;

	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (pcClass->mbPlaceholder && (pcClass->mpcSymbol == pcParameter))
		{
			return pcClass;
		}
	}
	pcClass = mpcUnit->GetClasses()->NewClass(pcParameter, pcParameter->mlliName);
	pcClass->mbPlaceholder = true;
	pcClass->mbEmpty = true;
	pcClass->meState = CPPCS_Complete;
	mpcTypes->SetClassBytes(pcClass->mpsType, 1);
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template that stands for a template template parameter where
// function templates are ordered (BindAsItself): one for each parameter,
// with the parameter's own parameters and no definition.  The parameter's
// PlaceholderClass is given as an instance of it, as a template is deduced
// from an instance (BindArguments).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::PlaceholderTemplate(CCPPSyntaxTypeParameter* pcParameter)
{
	CCPPTemplate*	pcTemplate;
	size			i;

	for (i = 0; i < mapcPlaceholders.NumElements(); i++)
	{
		pcTemplate = mapcPlaceholders.GetPtr(i);
		if (pcTemplate->mpcSymbol == pcParameter->mpcSymbol)
		{
			return pcTemplate;
		}
	}
	pcTemplate = NewMalloc<CCPPTemplate>();
	pcTemplate->Init(pcParameter->mpcSymbol, pcParameter->mpcTemplate, NULL, false, mpcContext->GetNamespace());
	mapcPlaceholders.Add(pcTemplate);
	PlaceholderClass(pcParameter->mpcSymbol)->mpcTemplate = pcTemplate;
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a template template parameter's PlaceholderTemplate that
// it is given as.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPInstantiator::PlaceholderInstance(CCPPSyntaxTypeParameter* pcParameter)
{
	PlaceholderTemplate(pcParameter);
	return PlaceholderClass(pcParameter->mpcSymbol)->mpsType;
}


//////////////////////////////////////////////////////////////////////////
//
// A template's parameters bound to themselves: each type parameter to
// its placeholder class, each value parameter to a value that isn't
// known (it is 1 where one is needed), a pack to nothing.  For a template
// whose types are compared but whose body isn't looked at, a template for a
// parameter is bound to its PlaceholderTemplate (bTemplates), and a pack of
// types to its placeholder alone (bPacks), so that what is made of its
// elements (A*...) is a type too (IsPackElement).  NULL if the template has a
// parameter that can't be.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::BindAsItself(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszArguments, CCPPSyntax* pcNode, bool bTemplates, bool bPacks)
{
	CCPPTemplateArguments*		pcBindings;
	CArrayCPP65Types			apsTypes;
	CArrayCPPTemplateValues		asValues;
	CArrayCPPDeducedPacks		asPacks;
	SCPPDeducedPack*			psPack;
	CCPPSyntax*					pcParameter;
	CCPPSyntaxTypeParameter*	pcType;
	size						i;
	bool						bBound;

	apsTypes.Init();
	asValues.Init();
	asPacks.Init();
	bBound = true;
	for (i = 0; bBound && (i < pcDeclaration->macpParameters.NumElements()); i++)
	{
		pcParameter = pcDeclaration->macpParameters.GetPtr(i);
		if (pcParameter->GetKind() == CPPS_TypeParameter)
		{
			pcType = (CCPPSyntaxTypeParameter*)pcParameter;
			if (pcType->mbPack)
			{
				//Nothing at its place: the parameters after it (a function template's) keep theirs.
				apsTypes.Add(NULL);
				asValues.Add()->Set(0);
				if (bPacks && pcType->mpcSymbol && !pcType->mpcTemplate)
				{
					psPack = asPacks.Add();
					psPack->uiParameter = i;
					psPack->papsTypes = mpcUnit->GetPacks()->NewPack();
					psPack->papsTypes->Add(PlaceholderClass(pcType->mpcSymbol)->mpsType);
					psPack->pasValues = NULL;
				}
				continue;
			}
			bBound = pcType->mpcSymbol && (!pcType->mpcTemplate || bTemplates);
			if (bBound)
			{
				apsTypes.Add(pcType->mpcTemplate ? PlaceholderInstance(pcType) : PlaceholderClass(pcType->mpcSymbol)->mpsType);
				asValues.Add()->Set(0);
			}
		}
		else if (pcParameter->GetKind() == CPPS_Parameter)
		{
			if (((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator && ((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator->IsPack())
			{
				apsTypes.Add(NULL);
				asValues.Add()->Set(0);
				continue;
			}
			apsTypes.Add(&mpcTypes->msInt);
			mpcUnit->GetTemplateEntities()->Itself(((CCPPSyntaxParameter*)pcParameter)->mpcSymbol, asValues.Add());
		}
		else
		{
			bBound = false;
		}
	}

	pcBindings = NULL;
	if (bBound)
	{
		mpcDiagnostics->BeginQuiet();
		pcBindings = mpcArguments->BindArguments(pcDeclaration, NULL, &apsTypes, pszArguments, pcNode, &asValues, &asPacks);
		mpcDiagnostics->EndQuiet();
	}
	if (pcBindings)
	{
		pcBindings->mbSelf = true;
		for (i = 0; i < pcBindings->macBindings.NumElements(); i++)
		{
			pcBindings->macBindings.Get(i)->bSelf = true;
		}
	}
	asPacks.Kill();
	asValues.Kill();
	apsTypes.Kill();
	return pcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// A class template as itself: its instance with its parameters standing
// for themselves, which CArray<M> written in the template is too.  NULL
// if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::InstantiateClassAsItself(CCPPTemplate* pcTemplate)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*				pcClass;
	CChars					szArguments;

	szArguments.Init();
	pcBindings = BindAsItself(pcTemplate->mpcDeclaration, &szArguments, pcTemplate->mpcDefinition);
	pcClass = pcBindings ? InstanceOfClass(pcTemplate, pcBindings, &szArguments, pcTemplate->mpcDefinition) : NULL;
	szArguments.Kill();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// A function template as itself, a member template of a class too: its
// instance with its parameters standing for themselves.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::InstantiateFunctionAsItself(CCPPTemplate* pcTemplate)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcFunction;
	CChars					szArguments;

	if (pcTemplate->mpcClass)
	{
		mpcDiagnostics->BeginQuiet();
		DefineMemberTemplate(pcTemplate);
		mpcDiagnostics->EndQuiet();
	}
	if (!pcTemplate->mpcDefinition || (pcTemplate->mpcDefinition->GetKind() != CPPS_FunctionDefinition))
	{
		return NULL;
	}
	szArguments.Init();
	pcBindings = BindAsItself(pcTemplate->mpcDeclaration, &szArguments, pcTemplate->mpcDefinition);
	pcFunction = pcBindings ? InstanceOfFunction(pcTemplate, pcBindings, &szArguments, pcTemplate->mpcDefinition) : NULL;
	szArguments.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of a class template that has only been declared: an incomplete class (it can be pointed to) with the
// instance's name.  It becomes the instance if the template is defined later (InstantiateClass).
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::UndefinedInstance(CCPPSymbol* pcSymbol, CArraySyntax* papcArguments, CCPPSyntax* pcNode)
{
	CCPPSyntax*		pcDeclaration;
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*		pcClass;
	CChars			szArguments;
	size			i;

	for (pcDeclaration = pcSymbol->mpcDeclaration; pcDeclaration && (pcDeclaration->GetKind() != CPPS_TemplateDeclaration); pcDeclaration = pcDeclaration->mpcParent)
	{
	}
	if (!pcDeclaration)
	{
		return NULL;
	}

	szArguments.Init();
	pcBindings = mpcArguments->BindArguments((CCPPSyntaxTemplateDeclaration*)pcDeclaration, papcArguments, NULL, &szArguments, pcNode);
	if (!pcBindings)
	{
		szArguments.Kill();
		return NULL;
	}
	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (pcClass->IsInstanceNamed(pcSymbol) && pcClass->mszArguments.Equals(&szArguments))
		{
			szArguments.Kill();
			return pcClass;
		}
	}
	pcClass = mpcUnit->GetClasses()->NewClass(pcSymbol, pcSymbol->mlliName);
	pcClass->mszArguments.Append(&szArguments);
	szArguments.Kill();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The most specialised specialisation of a class template or a variable
// template that matches the arguments (pcArguments), with its own parameters
// bound in *ppcBindings.  An explicit specialisation is chosen first; of the
// partial ones, the one whose arguments match more of the types' structure.
// NULL if none matches.  [temp.class.spec.match]
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindSpecialisation(CCPPTemplate* pcPrimary, CCPPTemplateArguments* pcArguments, CCPPTemplateArguments** ppcBindings, CCPPSyntax* pcNode)
{
	CCPPPatternMatch		cMatch;
	CCPPTemplate*			pcTemplate;
	CCPPTemplate*			pcBest;
	CCPPTemplateArguments*	pcDeduced;
	CCPPTemplateArguments*	pcBestDeduced;
	CArrayCPPTemplates		apcMatched;
	CArrayTemplatePtr<CCPPTemplateArguments>	apcDeduced;
	CArrayInt				aiScores;
	size					i;
	size					j;
	int						iScore;
	int						iBest;
	bool					bMatches;
	bool					bAmbiguous;
	bool					bLess;
	bool					bFirst;
	bool					bSecond;
	bool					bKnownFirst;
	bool					bKnownSecond;

	pcBest = NULL;
	pcBestDeduced = NULL;
	iBest = -1;
	bAmbiguous = false;
	apcMatched.Init();
	apcDeduced.Init();
	aiScores.Init();
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if ((pcTemplate->mpcPrimary != pcPrimary) || (pcTemplate == pcPrimary) || !pcTemplate->mpcPattern)
		{
			continue;
		}

		mpcContext->EnterBindings(PatternBindings(pcTemplate));
		cMatch.Init(mpcUnit, pcTemplate->mpcDeclaration);
		bMatches = cMatch.Match(&pcTemplate->mpcPattern->macpTemplateArguments, pcArguments);
		mpcContext->LeaveBindings();
		pcDeduced = cMatch.GetDeduced();
		iScore = cMatch.GetScore();
		cMatch.Kill();
		if (bMatches)
		{
			apcMatched.Add(pcTemplate);
			apcDeduced.Add(pcDeduced);
			aiScores.Add(iScore);
		}
	}

	//The one no other is more specialised than: one whose arguments, its parameters standing for themselves, the
	//other's pattern matches, and not the other way round (by the matches' scores where that can't be worked out).
	//[temp.class.order] 1
	for (i = 0; i < apcMatched.NumElements(); i++)
	{
		bLess = false;
		for (j = 0; !bLess && (j < apcMatched.NumElements()); j++)
		{
			if (j == i)
			{
				continue;
			}
			bFirst = SpecialisationAtLeastAs(apcMatched.GetPtr(j), apcMatched.GetPtr(i), pcPrimary, pcNode, &bKnownFirst);
			bSecond = SpecialisationAtLeastAs(apcMatched.GetPtr(i), apcMatched.GetPtr(j), pcPrimary, pcNode, &bKnownSecond);
			bLess = (bKnownFirst && bKnownSecond) ? (bFirst && !bSecond) : (aiScores.GetValue(j) > aiScores.GetValue(i));
		}
		if (bLess)
		{
			continue;
		}
		if (pcBest)
		{
			bAmbiguous = true;
			if (aiScores.GetValue(i) <= iBest)
			{
				continue;
			}
		}
		pcBest = apcMatched.GetPtr(i);
		pcBestDeduced = apcDeduced.GetPtr(i);
		iBest = aiScores.GetValue(i);
	}
	apcMatched.Kill();
	apcDeduced.Kill();
	aiScores.Kill();
	if (bAmbiguous)
	{
		//Kept (Defer): an instance is made once, and often where errors are dropped.
		mpcDiagnostics->Defer(pcNode ? pcNode->miFirstToken : -1, "More than one specialisation of the template matches, and none is more specialised than the others");
	}
	*ppcBindings = pcBestDeduced;
	return pcBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template argument list expands a pack: T..., T*... or N....
//
//////////////////////////////////////////////////////////////////////////
static bool ArgumentsExpandPack(CArraySyntax* papcArguments)
{
	CCPPSyntax*	pcArgument;
	size		i;

	for (i = 0; i < papcArguments->NumElements(); i++)
	{
		pcArgument = papcArguments->GetPtr(i);
		if ((pcArgument->GetKind() == CPPS_PackExpansionExpression) || ((pcArgument->GetKind() == CPPS_TypeId) && ((CCPPSyntaxTypeId*)pcArgument)->mbPack))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a type (or what it points to) is the element that stands for one
// of the declaration's packs of types (BindAsItself), which a parameter that
// isn't a pack can't be: H of <H, T...> isn't the first of <T...>.
// [temp.deduct.type] 10
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsPackElement(SCPP65Type* psType, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	size	i;

	while (psType && psType->IsPointer())
	{
		psType = psType->psBase;
	}
	for (i = 0; psType && psType->IsClass() && psType->pcClass->mbPlaceholder && (i < pcDeclaration->macpParameters.NumElements()); i++)
	{
		if (mpcArguments->IsPackParameter(pcDeclaration, i) && (psType->pcClass->mpcSymbol == pcDeclaration->ParameterSymbol(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the partial specialisation pcFirst is at least as specialised as
// pcSecond: pcSecond's pattern matches pcFirst's arguments with pcFirst's
// parameters standing for types and values of their own.  A pack standing
// for itself is no list of arguments a pattern without a pack matches, so
// <T, Args...> is not as specialised as <T>, nor <Args...> as <T, Args...>.  *pbKnown false if that couldn't be worked out.
// [temp.class.order] 1, [temp.deduct.type] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::SpecialisationAtLeastAs(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, CCPPTemplate* pcPrimary, CCPPSyntax* pcNode, bool* pbKnown)
{
	CCPPPatternMatch		cMatch;
	CCPPTemplateArguments*	pcSelf;
	CCPPTemplateArguments*	pcArguments;
	CChars					szArguments;
	size					i;
	bool					bMatches;

	if (ArgumentsExpandPack(&pcFirst->mpcPattern->macpTemplateArguments) && !ArgumentsExpandPack(&pcSecond->mpcPattern->macpTemplateArguments))
	{
		*pbKnown = true;
		return false;
	}

	bMatches = false;
	pcArguments = NULL;
	szArguments.Init();
	mpcDiagnostics->BeginTrial();
	pcSelf = BindAsItself(pcFirst->mpcDeclaration, &szArguments, pcNode, false, true);
	szArguments.Clear();
	if (pcSelf)
	{
		pcSelf->mpcOuter = PatternBindings(pcFirst);
		mpcContext->EnterBindings(pcSelf);
		pcArguments = mpcArguments->BindArguments(pcPrimary, &pcFirst->mpcPattern->macpTemplateArguments, NULL, &szArguments, pcNode);
		mpcContext->LeaveBindings();
		pcSelf->mpcOuter = NULL;
	}
	if (pcArguments)
	{
		mpcContext->EnterBindings(PatternBindings(pcSecond));
		cMatch.Init(mpcUnit, pcSecond->mpcDeclaration);
		bMatches = cMatch.Match(&pcSecond->mpcPattern->macpTemplateArguments, pcArguments);
		for (i = 0; bMatches && (i < cMatch.GetDeduced()->macBindings.NumElements()); i++)
		{
			bMatches = !IsPackElement(cMatch.GetDeduced()->macBindings.Get(i)->psType, pcFirst->mpcDeclaration);
		}
		mpcContext->LeaveBindings();
		cMatch.Kill();
	}
	*pbKnown = mpcDiagnostics->EndTrial() && (pcArguments != NULL);
	szArguments.Kill();
	return bMatches;
}


//////////////////////////////////////////////////////////////////////////
//
// New empty bindings, kept until the unit is killed.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::NewBindings(void)
{
	CCPPTemplateArguments*	pcBindings;

	pcBindings = NewMalloc<CCPPTemplateArguments>();
	pcBindings->Init();
	mapcAllBindings.Add(pcBindings);
	return pcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a function template for explicit arguments and the types of the
// call's arguments.  Template parameters without an explicit argument are deduced
// (DeduceArguments).  An explicit specialisation for the arguments is used instead
// of the template's definition.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::InstantiateFunction(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcFunction;
	CArrayCPP65Types		apsArguments;
	CCPPDeduction			cDeduction;
	CChars					szArguments;
	size					i;

	if (pcTemplate->mpcClass && !DefineMemberTemplate(pcTemplate))
	{
		return NULL;
	}

	apsArguments.Init();
	for (i = 0; papcArguments && (i < papcArguments->NumElements()); i++)
	{
		apsArguments.Add(mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i)));
	}
	cDeduction.Init(mpcUnit, pcTemplate);
	cDeduction.Deduce(&apsArguments, papcArguments);
	apsArguments.Kill();
	if (cDeduction.HasConflict() && !papcExplicit)
	{
		cDeduction.Kill();
		mpcDiagnostics->Error(pcNode, "The arguments deduce one template parameter as two types");
		return NULL;
	}

	szArguments.Init();
	pcBindings = mpcArguments->BindArguments(pcTemplate, papcExplicit, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
	cDeduction.Kill();
	pcFunction = pcBindings ? InstanceOfFunction(pcTemplate, pcBindings, &szArguments, pcNode) : NULL;
	szArguments.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a function template whose template arguments are
// papcExplicit (NULL if none are written) and, those not written, deduced
// from psFunction, the type of the function wanted (a pointer to one is
// being initialised), or NULL, quietly, if they can't be or the instance
// isn't of that type.  With no type wanted, the one papcExplicit gives.
// [temp.deduct.funcaddr], [over.over] 2, 3
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::InstantiateFunctionFor(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, SCPP65Type* psFunction, CCPPSyntax* pcNode)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcFunction;
	CArrayCPP65Types		apsArguments;
	CCPPDeduction			cDeduction;
	CChars					szArguments;
	size					i;

	if ((psFunction && !psFunction->IsFunction()) || (pcTemplate->mpcClass && !DefineMemberTemplate(pcTemplate)))
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	if (!psFunction)
	{
		pcFunction = InstantiateFunction(pcTemplate, papcExplicit, NULL, pcNode);
		mpcDiagnostics->EndSilent();
		return pcFunction;
	}
	apsArguments.Init();
	for (i = 0; psFunction->papsParameters && (i < psFunction->papsParameters->NumElements()); i++)
	{
		apsArguments.Add(psFunction->papsParameters->GetPtr(i)->WithoutReference());
	}
	cDeduction.Init(mpcUnit, pcTemplate);
	cDeduction.Deduce(&apsArguments, NULL);
	cDeduction.DeduceReturned(psFunction);
	apsArguments.Kill();
	szArguments.Init();
	pcBindings = mpcArguments->BindArguments(pcTemplate, papcExplicit, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
	cDeduction.Kill();
	pcFunction = pcBindings ? InstanceOfFunction(pcTemplate, pcBindings, &szArguments, pcNode) : NULL;
	szArguments.Kill();
	mpcDiagnostics->EndSilent();
	if (pcFunction && !psFunction->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction)))
	{
		return NULL;
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a function template for arguments that have been bound
// (pszArguments is them mangled), declared if it is new.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::InstanceOfFunction(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, CChars* pszArguments, CCPPSyntax* pcNode)
{
	CCPPFunction*	pcFunction;
	size			i;

	for (i = 0; i < pcTemplate->mapcInstances.NumElements(); i++)
	{
		pcFunction = pcTemplate->mapcInstances.GetPtr(i);
		if (pcFunction->mszArguments.Equals(pszArguments))
		{
			return pcFunction;
		}
	}
	return MakeInstance(pcTemplate, pcBindings, pszArguments, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance is made: declared, with its definition if the template, or
// its explicit specialisation for the arguments, has one.  One declared
// before is given the definition.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPInstantiator::MakeInstance(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, CChars* pszArguments, CCPPSyntax* pcNode)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxDeclarator*			pcDeclared;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPTemplate*					pcSpecialisation;
	CCPPTemplate*					pcMade;
	CCPPFunction*					pcFunction;
	CCPPSyntaxFunctionSuffix*		pcInClass;
	CCPPSyntaxParameter*			pcParameter;
	SCPPSubstitution				sSubstitution;
	size							i;

	if (!CanInstantiate(pcTemplate, pcNode))
	{
		return NULL;
	}
	pcSpecialisation = pcBindings->mbSelf ? NULL : FindFunctionSpecialisation(pcTemplate, pszArguments, pcNode);
	pcMade = pcSpecialisation ? pcSpecialisation : pcTemplate;
	pcDefinition = (CCPPSyntaxFunctionDefinition*)pcMade->mpcDefinition;

	//A member template's instance also sees its class's template arguments, as a friend template's does its class's.
	if (pcTemplate->ClassAround())
	{
		pcBindings->mpcOuter = MemberTemplateClassBindings(pcTemplate);
	}
	else
	{
		pcBindings->mpcOuter = mpcContext->GetBindings();
	}
	//A member template (or a specialisation) only declared has instances only declared.
	pcDeclarator = pcMade->FunctionDeclarator();
	pcSpecifiers = pcMade->FunctionSpecifiers();
	sSubstitution = { pcTemplate, pcDeclarator->mpcParent, pszArguments };
	mpcContext->EnterBindings(pcBindings);
	mpcContext->EnterNamespace(pcTemplate->mpcNamespace);
	mpcContext->EnterSubstitution(&sSubstitution);
	pcFunction = mpcUnit->GetFunctionDeclarer()->DeclareInstance(pcSpecifiers, pcDeclarator, pcTemplate, pszArguments, pcDefinition ? CPPDA_Definition : CPPDA_Declaration);
	mpcContext->LeaveSubstitution();
	mpcContext->LeaveNamespace();
	mpcContext->LeaveBindings();
	if (!pcTemplate->ClassAround())
	{
		pcBindings->mpcOuter = NULL;
	}
	if (pcFunction)
	{
		//template<class T> int Exact(T) = delete;: each instance is deleted.  [dcl.fct.def.delete]
		pcFunction->mbDeleted = pcDefinition && (pcDefinition->meBody == CPPFB_Delete);
		pcFunction->mpcDefinition = pcFunction->mbDeleted ? NULL : pcDefinition;
		pcFunction->mbSpecialised = (pcSpecialisation != NULL);
		pcFunction->mpcBindings = pcBindings;
		pcFunction->mbInline = true;
		pcFunction->mbStatic |= pcTemplate->mbStatic;
		Needed(&pcFunction->msNeeded);

		//A member template defined outside its class has its default arguments in the class, and an explicit
		//specialisation has its template's.  [dcl.fct.default] 6, [temp.expl.spec] 21
		pcDeclared = (pcSpecialisation && !pcTemplate->mpcDeclarator) ? pcTemplate->FunctionDeclarator() : pcTemplate->mpcDeclarator;
		pcInClass = (pcDeclared && (pcDeclared != pcDeclarator)) ? pcDeclared->GetFunctionSuffix() : NULL;
		if (pcInClass && (pcInClass->macpParameters.NumElements() == pcFunction->mapcDefaults.NumElements()))
		{
			for (i = 0; i < pcInClass->macpParameters.NumElements(); i++)
			{
				pcParameter = (CCPPSyntaxParameter*)pcInClass->macpParameters.GetPtr(i);
				if (!pcFunction->mapcDefaults.GetPtr(i) && pcParameter->mpcDefault)
				{
					pcFunction->mapcDefaults.SetPtr(i, pcParameter->mpcDefault);
				}
			}
		}
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class of a member template's explicit specialisation, which is
// made if it is an instance, has a template it is of.  An error if not.
// [temp.expl.spec] 1, [temp.deduct.decl] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::MemberTemplateSpecialisation(SCPPTemplateForm* psForm)
{
	CCPPTemplate*	pcTemplate;
	CCPPSyntaxName*	pcName;
	CCPPClass*		pcClass;
	int64			lliName;
	size			i;

	pcName = psForm->FunctionDeclarator()->GetName();
	pcClass = mpcUnit->GetNames()->NameQualifierClass(pcName, pcName);
	if (!pcClass || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcName))
	{
		return false;
	}
	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if (pcTemplate->mbMemberTemplate && (pcTemplate->mpcClass == pcClass) && (pcTemplate->mlliName == lliName))
		{
			pcTemplate = mpcUnit->GetBinder()->DeclaredTemplate(pcTemplate, psForm->FunctionSpecifiers(), psForm->FunctionDeclarator(), WrittenArguments(pcName->GetLast()));
			if (!pcTemplate)
			{
				return mpcDiagnostics->Error(pcName, "The explicit specialisation is of no function template declared before it");
			}
			AddMemberTemplateSpecialisations(pcTemplate);
			pcTemplate = psForm->IsDefinition() ? *mapcTemplates.Tail() : NULL;
			if (pcTemplate && (pcTemplate->mpcDefinition == psForm->pcDefined))
			{
				SpecialisationArguments(pcTemplate, pcName);
				DefineDeclaredSpecialisation(pcTemplate);
			}
			return true;
		}
	}
	return mpcDiagnostics->Error(pcName, "The explicit specialisation is of no function template declared before it");
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisations template<> template<> R S<A>::f<T>(...)
// written for a class template instance's member template (pcPrimary, of
// the instance), made its specialisations once.  [temp.expl.spec] 16
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::AddMemberTemplateSpecialisations(CCPPTemplate* pcPrimary)
{
	CCPPSyntaxTemplateDeclaration*	pcInner;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxName*					pcName;
	CCPPTemplate*					pcTemplate;
	size							i;
	size							j;
	bool							bMade;

	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		if (masOutsideDefinitions.Get(i)->eKind != CPPOD_MemberTemplateSpecialisation)
		{
			continue;
		}
		pcInner = masOutsideDefinitions.Get(i)->pcDeclaration;
		pcDeclarator = masOutsideDefinitions.Get(i)->FunctionDeclarator();
		pcName = masOutsideDefinitions.Get(i)->pcName;
		if (!pcName || (mpcUnit->GetFunctionName(pcName->GetLast()) != pcPrimary->mlliName))
		{
			continue;
		}
		bMade = false;
		for (j = 0; !bMade && (j < mapcTemplates.NumElements()); j++)
		{
			pcTemplate = mapcTemplates.GetPtr(j);
			bMade = (pcTemplate->mpcPrimary == pcPrimary) && (pcTemplate->FunctionDeclarator() == pcDeclarator);
		}
		if (bMade || !NamesMemberOf(pcName, pcPrimary->mpcClass) || (mpcUnit->GetBinder()->DeclaredTemplate(pcPrimary, masOutsideDefinitions.Get(i)->FunctionSpecifiers(), pcDeclarator, WrittenArguments(pcName->GetLast())) != pcPrimary))
		{
			continue;
		}
		NewFunctionSpecialisation(pcPrimary, pcInner, masOutsideDefinitions.Get(i)->Defined(), pcName->GetLast());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments a function template's explicit specialisation is for,
// mangled (mszArguments, empty if they can't be worked out).
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::SpecialisationArguments(CCPPTemplate* pcTemplate, CCPPSyntax* pcNode)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	SCPP65Type*					psType;
	CArrayCPP65Types			apsParameters;
	CCPPDeduction				cDeduction;
	size						i;

	if (pcTemplate->mbArguments)
	{
		return;
	}
	pcTemplate->mbArguments = true;
	mpcContext->EnterBindings(NULL);
	mpcDiagnostics->BeginQuiet();
	apsParameters.Init();
	pcSuffix = pcTemplate->FunctionDeclarator()->GetFunctionSuffix();
	for (i = 0; pcSuffix && (i < pcSuffix->macpParameters.NumElements()); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		psType = mpcDeclarators->GetParameterType(pcParameter);
		apsParameters.Add(psType ? psType->WithoutReference() : NULL);
	}
	psType = mpcDeclarators->GetDeclaredFunctionType(pcTemplate->FunctionSpecifiers(), pcTemplate->FunctionDeclarator());
	cDeduction.Init(mpcUnit, pcTemplate->mpcPrimary);
	cDeduction.Deduce(&apsParameters, NULL);
	if (psType && psType->IsFunction())
	{
		cDeduction.DeduceReturned(psType);
	}
	pcTemplate->mpcBindings = mpcArguments->BindArguments(pcTemplate->mpcPrimary, WrittenArguments(pcTemplate->mpcPattern), cDeduction.GetTypes(), &pcTemplate->mszArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
	if (!pcTemplate->mpcBindings)
	{
		pcTemplate->mszArguments.Clear();
	}
	cDeduction.Kill();
	apsParameters.Kill();
	mpcDiagnostics->EndQuiet();
	mpcUnit->GetTemplateDefinitions()->CheckSpecialisedExceptions(pcTemplate);
	mpcContext->LeaveBindings();
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisation of a function template for the mangled arguments,
// or NULL.  A specialisation's arguments are its explicit ones (Size<char>) and
// those deduced from its parameters' types (Size(short)), worked out once.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindFunctionSpecialisation(CCPPTemplate* pcPrimary, CChars* pszArguments, CCPPSyntax* pcNode)
{
	CCPPTemplate*	pcTemplate;
	CCPPTemplate*	pcDeclared;
	size			i;

	if (pcPrimary->mbMemberTemplate && pcPrimary->mpcClass)
	{
		AddMemberTemplateSpecialisations(pcPrimary);
	}
	pcDeclared = NULL;
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcTemplate = mapcTemplates.GetPtr(i);
		if ((pcTemplate->mpcPrimary != pcPrimary) || (pcTemplate == pcPrimary) || !pcTemplate->IsFunction())
		{
			continue;
		}
		SpecialisationArguments(pcTemplate, pcNode);
		if (!pcTemplate->mszArguments.Empty() && pcTemplate->mszArguments.Equals(pszArguments))
		{
			if (pcTemplate->mpcDefinition)
			{
				return pcTemplate;
			}
			pcDeclared = pcDeclared ? pcDeclared : pcTemplate;
		}
	}
	return pcDeclared;
}


//////////////////////////////////////////////////////////////////////////
//
// A class template instance's bindings under the parameter names of a
// declaration outside the class (template<class N> ... CArrayTemplate<N>::),
// and those of the classes it is in where the declaration names their
// parameters too (template<class T> template<class U> ... S<T>::P<U>::).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::RenameBindings(CCPPClass* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	CCPPTemplateArguments*			pcBindings;
	CCPPTemplateArguments*			pcLast;
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPClass*						pcEnclosing;

	pcBindings = RenamedBindings(pcClass->mpcBindings, pcDeclaration);
	pcBindings->mpcClass = pcClass;
	pcBindings->mbSelf = pcClass->mpcBindings->mbSelf;
	pcLast = pcBindings;
	pcEnclosing = TemplateClass(pcClass);
	for (pcHead = pcDeclaration->OuterTemplate(); pcHead && (pcHead->macpParameters.NumElements() > 0); pcHead = pcHead->OuterTemplate())
	{
		pcEnclosing = pcEnclosing ? TemplateClass(pcEnclosing->mpcTemplate->mpcPrimary->mpcClass) : NULL;
		if (!pcEnclosing)
		{
			break;
		}
		pcLast->mpcOuter = RenamedBindings(pcEnclosing->mpcBindings, pcHead);
		pcLast = pcLast->mpcOuter;
	}
	pcLast->mpcOuter = pcClass->mpcBindings;
	return pcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a class template pcClass is or is in, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPInstantiator::TemplateClass(CCPPClass* pcClass)
{
	while (pcClass && !pcClass->mpcTemplate)
	{
		pcClass = pcClass->mpcEnclosing;
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// Template arguments as another declaration of their template names its
// parameters: each parameter of pcDeclaration bound to what the one in its
// place is bound to.  (Each declaration of a template has parameters of its
// own: template<class T> T Twice(T); and template<class U> U Twice(U u) { }.)
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::RenamedBindings(CCPPTemplateArguments* pcFrom, CCPPSyntaxTemplateDeclaration* pcDeclaration)
{
	CCPPTemplateArguments*	pcBindings;
	size					i;

	pcBindings = NewBindings();
	for (i = 0; (i < pcDeclaration->macpParameters.NumElements()) && (i < pcFrom->macBindings.NumElements()); i++)
	{
		*pcBindings->macBindings.Add() = *pcFrom->macBindings.Get(i);
		pcBindings->macBindings.Tail()->pcParameter = pcDeclaration->ParameterSymbol(i);
	}
	return pcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a class template's declaration, or a specialisation's, defines,
// or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxClassSpecifier* CCPPInstantiator::ClassDefinition(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxClassSpecifier*		pcSpecifier;

	if (pcDeclaration->GetKind() != CPPS_SimpleDeclaration)
	{
		return NULL;
	}
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
	if (!pcSimple->mpcSpecifiers || !pcSimple->mpcSpecifiers->mpcType || (pcSimple->mpcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier))
	{
		return NULL;
	}
	pcSpecifier = (CCPPSyntaxClassSpecifier*)pcSimple->mpcSpecifiers->mpcType;
	return (pcSpecifier->mpcSymbol && pcSpecifier->mpcName) ? pcSpecifier : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A class template's member class defined in the template isn't defined
// outside it too.  [basic.def.odr] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::CheckMemberClassDefinition(CCPPSyntaxClassSpecifier* pcSpecifier)
{
	CCPPSymbol*	pcSymbol;

	pcSymbol = pcSpecifier->mpcSymbol;
	if (!pcSymbol || pcSpecifier->mpcName->GetLast()->mbTemplateArguments)
	{
		return;
	}
	if (pcSymbol->mpcDeclaration && (pcSymbol->mpcDeclaration != pcSpecifier) && (pcSymbol->mpcDeclaration->GetKind() == CPPS_ClassSpecifier))
	{
		mpcDiagnostics->Error(pcSpecifier, "The class is defined twice");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments of the class a member template is in, which the
// template's instances see: under the names the template's definition
// outside the class gives the class's parameters, if it is defined there
// (mpcClassDeclaration).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::MemberTemplateClassBindings(CCPPTemplate* pcTemplate)
{
	return pcTemplate->mpcClassDeclaration ? RenameBindings(pcTemplate->mpcClass, pcTemplate->mpcClassDeclaration) : pcTemplate->ClassAround()->mpcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// The bindings a specialisation's pattern is read with: a member
// template's may name the template parameters of the class it is in,
// template<class V> struct P<T, V>.  Any other's are those in use.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPInstantiator::PatternBindings(CCPPTemplate* pcTemplate)
{
	return (pcTemplate->mpcClass && pcTemplate->mpcClass->mpcBindings) ? MemberTemplateClassBindings(pcTemplate) : mpcContext->GetBindings();
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps a member template of a class being laid out.  A member function
// template's instances are made when it is called (InstantiateFunction), a
// member class template's when it is named (GetTemplate finds the class's).
// A friend function template defined in the class is one of the class's
// namespace.  A friend class template is left out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::MemberTemplate(CCPPClass* pcClass, CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration)
{
	CCPPSyntax*						pcDeclaration;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxName*					pcName;
	CCPPTemplate*					pcTemplate;
	CCPPSymbol*						pcSymbol;
	CCPPSyntaxClassSpecifier*		pcSpecifier;
	CCPPSyntaxElaboratedTypeSpecifier*	pcElaborated;
	int64							lliName;

	pcDeclaration = pcTemplateDeclaration->mpcDeclaration;
	if (pcTemplateDeclaration->mbInstantiation || (pcTemplateDeclaration->macpParameters.NumElements() == 0) || !pcDeclaration)
	{
		return true;
	}

	pcSpecifier = ClassDefinition(pcDeclaration);
	if (pcSpecifier && pcSpecifier->mpcName->GetLast()->mbTemplateArguments)
	{
		//template<class T> struct I<T*> { ... }; in a class.
		pcTemplate = OwnTemplate(pcSpecifier->mpcSymbol, pcClass);
		if (pcTemplate && !pcTemplate->mbInstances)
		{
			SpecialiseMemberTemplate(pcTemplate, pcTemplateDeclaration, NULL, pcSpecifier, pcSpecifier->mpcName->GetLast());
		}
		return true;
	}
	pcSimple = CCPPSyntaxSimpleDeclaration::Of(pcDeclaration);
	pcElaborated = NULL;
	if (pcSimple && pcSimple->mpcSpecifiers && pcSimple->mpcSpecifiers->mpcType && (pcSimple->mpcSpecifiers->mpcType->GetKind() == CPPS_ElaboratedTypeSpecifier) && (pcSimple->macpDeclarators.NumElements() == 0))
	{
		pcElaborated = (CCPPSyntaxElaboratedTypeSpecifier*)pcSimple->mpcSpecifiers->mpcType;
	}
	if (pcSpecifier || pcElaborated)
	{
		//template<class T> struct I { ... }; in a class: its own for each class it is in.  template<class U> struct
		//Pair; is defined later in the class or outside it (TakeOutsideDefinitions).
		if (pcElaborated && ((pcSimple->mpcSpecifiers->muiFlags & CPPDS_FRIEND) || !pcElaborated->mpcName->mpcSymbol || pcElaborated->mpcName->GetLast()->mbTemplateArguments))
		{
			return true;
		}
		pcSymbol = pcSpecifier ? pcSpecifier->mpcSymbol : pcElaborated->mpcName->mpcSymbol;
		pcTemplate = OwnTemplate(pcSymbol, pcClass);
		if (!pcTemplate)
		{
			pcTemplate = NewTemplate(pcSymbol, pcTemplateDeclaration, pcSpecifier ? (CCPPSyntax*)pcSpecifier : pcElaborated, false);
			pcTemplate->mpcClass = pcClass;
			TakeOutsideDefinitions(pcTemplate);
		}
		else if (pcSpecifier && pcTemplate->IsDeclaredClass())
		{
			DefineTemplate(pcTemplate, pcTemplateDeclaration, pcSpecifier, NULL);
			SpecifyInstances(pcTemplate, pcSpecifier);
		}
		return true;
	}

	pcSpecifiers = NULL;
	pcDeclarator = NULL;
	if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcSpecifiers;
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcDeclarator;
	}
	else if (pcDeclaration->GetKind() == CPPS_SimpleDeclaration)
	{
		pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
		pcInit = (pcSimple->macpDeclarators.NumElements() == 1) ? (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0) : NULL;
		pcSpecifiers = pcSimple->mpcSpecifiers;
		pcDeclarator = (pcInit && pcInit->mpcDeclarator && pcInit->mpcDeclarator->IsFunction()) ? pcInit->mpcDeclarator : NULL;
	}
	if ((pcDeclaration->GetKind() == CPPS_SimpleDeclaration) && VariableTemplateName((CCPPSyntaxSimpleDeclaration*)pcDeclaration))
	{
		if (VariableTemplateName((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->GetLast()->mbTemplateArguments)
		{
			//A member variable template is specialised outside its class, as g++ has it.  [temp.class.spec] 5
			return mpcDiagnostics->Defer(pcDeclaration->miFirstToken, "A member variable template is specialised outside its class");
		}
		//template<class T> static const int size = sizeof(T); in a class: a variable template that is its static member.
		pcTemplate = NewTemplate(VariableTemplateName((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSymbol, pcTemplateDeclaration, pcDeclaration, false);
		pcTemplate->mpcClass = pcClass;
		TakeOutsideDefinitions(pcTemplate);
		return true;
	}
	pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
	lliName = pcName ? mpcUnit->GetFunctionName(pcName->GetLast()) : -1;
	if ((lliName == -1) || (pcName->GetLast()->meKind == CPPNC_Destructor))
	{
		return true;
	}
	if (pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_FRIEND))
	{
		if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
		{
			return FriendTemplate(pcClass, pcTemplateDeclaration, (CCPPSyntaxFunctionDefinition*)pcDeclaration, lliName);
		}
		return true;
	}

	//A constructor template is a constructor the class declares: it is no aggregate, and is given no default constructor.
	//[class.ctor] 4, [dcl.init.aggr] 1
	pcClass->mbConstructors |= (lliName == pcClass->mlliName);

	pcTemplate = NewTemplate(pcName->mpcSymbol, pcTemplateDeclaration, (pcDeclaration->GetKind() == CPPS_FunctionDefinition) ? pcDeclaration : NULL, true);
	pcTemplate->mbMemberTemplate = true;
	pcTemplate->mpcClass = pcClass;
	pcTemplate->mlliName = lliName;
	pcTemplate->mpcDeclarator = pcDeclarator;
	pcTemplate->mpcSpecifiers = pcSpecifiers;
	pcTemplate->mbStatic = pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_STATIC);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The & or && after a member function's parameters.
//
//////////////////////////////////////////////////////////////////////////
ECPPRefQualifier CCPPInstantiator::RefQualifier(CCPPSyntaxFunctionSuffix* pcSuffix)
{
	if (CPPHasKeyword(&pcSuffix->macpQualifiers, CT_LogicalAnd))
	{
		return CPPRQ_Rvalue;
	}
	return CPPHasKeyword(&pcSuffix->macpQualifiers, CT_BitwiseAnd) ? CPPRQ_Lvalue : CPPRQ_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function template takes its definition outside its class
// (FindOutsideMemberTemplate): the one its class, an instance, has for its
// own (template<> template<class U> int S<int>::f(U u) { ... }) whatever the
// class template says ([temp.expl.spec] 16), or if it is only declared in
// its class the class template's.  The template parameters are the
// definition's, which it uses, and the default arguments the declaration's
// (DeclaredDefaultArguments).  One with no definition stays only declared
// (its declarator and specifiers in the class:
// CCPPTemplate::FunctionDeclarator), as SFINAE's test functions are.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::DefineMemberTemplate(CCPPTemplate* pcTemplate)
{
	CCPPTemplate*	pcFound;

	pcFound = (mbInstanceMembers && !pcTemplate->mbInstances) ? FindOutsideMemberTemplate(pcTemplate, true) : NULL;
	if (pcFound)
	{
		pcTemplate->mbInstances = true;
	}
	else if (!pcTemplate->mpcDefinition)
	{
		pcFound = FindOutsideMemberTemplate(pcTemplate, false);
	}
	if (!pcFound)
	{
		//Only declared: its instances are declarations, which only a call needs defined (CCPP65TypeChecker::Call).
		return true;
	}
	mpcUnit->GetTemplateDefinitions()->CheckExceptions(pcTemplate->mpcDeclarator, ((CCPPSyntaxFunctionDefinition*)pcFound->mpcDefinition)->mpcDeclarator);
	DeclaredDefaultArguments(pcTemplate->mpcDeclaration, pcTemplate->mpcDeclarator, pcFound->mpcDeclaration, ((CCPPSyntaxFunctionDefinition*)pcFound->mpcDefinition)->mpcDeclarator);
	DefineTemplate(pcTemplate, pcFound->mpcDeclaration, pcFound->mpcDefinition, pcFound->mpcInstance ? NULL : pcFound->mpcClassDeclaration);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The definition outside its class of a member function template, for its
// class alone, an instance (bInstance), or for its class template: the one
// with its name whose parameters are written the same, whatever each calls
// the template parameters (NameParametersByPlace), and of more than one the
// one with its own template parameters and returned type
// (CCPPTemplateDefinitions::IsDefinitionOf); or else the first with as many (for an instance, whose definition writes the arguments for the class's
// parameters, only if no other member template has).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPInstantiator::FindOutsideMemberTemplate(CCPPTemplate* pcTemplate, bool bInstance)
{
	CCPPTemplate*				pcOutside;
	CCPPTemplate*				pcFound;
	CCPPSymbol*					pcClassSymbol;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxFunctionSuffix*	pcOutsideSuffix;
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPClass*					pcClass;
	CChars						szSignature;
	CChars						szOutside;
	size						i;
	bool						bSame;
	bool						bWritten;

	pcClassSymbol = pcTemplate->mpcClass->mpcTemplate ? pcTemplate->mpcClass->mpcTemplate->mpcSymbol : pcTemplate->mpcClass->mpcSymbol;
	pcSuffix = pcTemplate->mpcDeclarator->GetFunctionSuffix();
	szSignature.Init();
	if (pcSuffix)
	{
		FunctionTemplateSignature(pcTemplate->mpcDeclaration, pcTemplate->mpcDeclarator, &szSignature);
		for (pcClass = bInstance ? NULL : TemplateClass(pcTemplate->mpcClass); pcClass; pcClass = pcClass->mpcTemplate->mpcPrimary->mbInstances ? NULL : TemplateClass(pcClass->mpcTemplate->mpcPrimary->mpcClass))
		{
			NameOuterParametersByPlace(pcClass->mpcTemplate->mpcDeclaration, &szSignature);
		}
	}
	pcFound = NULL;
	bWritten = false;
	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcOutside = mapcTemplates.GetPtr(i);
		if (!pcOutside->mbMemberTemplate || pcOutside->mpcClass || (pcOutside->mlliName != pcTemplate->mlliName) || (bInstance ? !(pcOutside->mpcInstance && NamesMemberOf(pcOutside->mpcInstance, pcTemplate->mpcClass)) : (pcOutside->mpcInstance || (pcOutside->mpcSymbol != pcClassSymbol) || (pcOutside->mpcMemberOf && !NamesTemplateOf(pcOutside->mpcMemberOf, pcOutside->mpcMemberOf->macpComponents.NumElements() - 1, pcOutside->mpcClassDeclaration, pcTemplate->mpcClass)))))
		{
			continue;
		}
		pcOutsideSuffix = ((CCPPSyntaxFunctionDefinition*)pcOutside->mpcDefinition)->mpcDeclarator->GetFunctionSuffix();
		if ((pcOutsideSuffix ? pcOutsideSuffix->NumParameters() : 0) != (pcSuffix ? pcSuffix->NumParameters() : 0))
		{
			continue;
		}
		pcFound = (pcFound || (bInstance && IsOverloadedMemberTemplate(pcTemplate))) ? pcFound : pcOutside;
		szOutside.Init();
		if (pcSuffix && pcOutsideSuffix)
		{
			FunctionTemplateSignature(pcOutside->mpcDeclaration, ((CCPPSyntaxFunctionDefinition*)pcOutside->mpcDefinition)->mpcDeclarator, &szOutside);
			for (pcHead = pcOutside->mpcDeclaration->OuterTemplate(); pcHead; pcHead = pcHead->OuterTemplate())
			{
				NameOuterParametersByPlace(pcHead, &szOutside);
			}
		}
		bSame = pcSuffix && pcOutsideSuffix && szOutside.Equals(&szSignature);
		szOutside.Kill();
		if (bSame && (!bWritten || mpcUnit->GetTemplateDefinitions()->IsDefinitionOf(pcTemplate, (CCPPSyntaxFunctionDefinition*)pcOutside->mpcDefinition)))
		{
			pcFound = pcOutside;
			bWritten = true;
		}
	}
	szSignature.Kill();
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its class has another member function template of its name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsOverloadedMemberTemplate(CCPPTemplate* pcTemplate)
{
	CCPPTemplate*	pcOther;
	size			i;

	for (i = 0; i < mapcTemplates.NumElements(); i++)
	{
		pcOther = mapcTemplates.GetPtr(i);
		if ((pcOther != pcTemplate) && pcOther->mbMemberTemplate && (pcOther->mpcClass == pcTemplate->mpcClass) && (pcOther->mlliName == pcTemplate->mlliName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's definition (mpcSpecifier), if it has been seen: its symbol's,
// or for a member class of a class template that is defined outside it
// (template<class T> struct Outer<T>::Inner { ... };) that definition, whose
// template parameters are bound to the arguments of the instance the class
// is a member of.  [temp.mem.class] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::FindSpecifier(CCPPClass* pcClass)
{
	SCPPOutsideDefinition*	psDefinition;

	if (pcClass->mpcSpecifier)
	{
		return true;
	}
	if (pcClass->mpcSymbol && pcClass->mpcSymbol->mpcDeclaration && (pcClass->mpcSymbol->mpcDeclaration->GetKind() == CPPS_ClassSpecifier))
	{
		pcClass->mpcSpecifier = (CCPPSyntaxClassSpecifier*)pcClass->mpcSymbol->mpcDeclaration;
		return true;
	}
	psDefinition = (pcClass->mpcEnclosing && pcClass->mpcSymbol) ? FindOutsideDefinition(pcClass->mpcSymbol, NULL) : NULL;
	if (!psDefinition)
	{
		return false;
	}
	pcClass->mpcSpecifier = psDefinition->pcSpecifier;
	pcClass->mpcBindings = RenameBindings(pcClass->mpcEnclosing, psDefinition->pcDeclaration);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps a definition written outside its class template (masOutsideDefinitions)
// with the pieces of it its readers want: pcDefined is the function
// definition or the simple declaration it is, pcDeclaration the template
// declaration whose parameters name the class template's, and pcMember a
// member template's own, in it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::AddOutsideDefinition(ECPPOutsideDefinition eKind, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcMember, CCPPSyntax* pcDefined)
{
	SCPPOutsideDefinition*	psDefinition;
	bool					bInstance;

	bInstance = pcMember && (!pcDeclaration || (pcDeclaration->macpParameters.NumElements() == 0));
	if ((eKind == CPPOD_MemberClass) && !bInstance)
	{
		CheckMemberClassDefinition((CCPPSyntaxClassSpecifier*)((CCPPSyntaxSimpleDeclaration*)pcDefined)->mpcSpecifiers->mpcType);
	}
	psDefinition = masOutsideDefinitions.Add();
	if (psDefinition == NULL)
	{
		gcLogger.Error2(__METHOD__, " Cannot keep a template's definition outside its class.", NULL);
		return;
	}
	memset(psDefinition, 0, sizeof(SCPPOutsideDefinition));
	psDefinition->eKind = eKind;
	psDefinition->pcDeclaration = pcDeclaration;
	psDefinition->pcMember = pcMember;
	if (pcDefined->GetKind() == CPPS_FunctionDefinition)
	{
		psDefinition->pcFunction = (CCPPSyntaxFunctionDefinition*)pcDefined;
		psDefinition->pcName = psDefinition->pcFunction->mpcDeclarator->GetName();
		return;
	}
	psDefinition->pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDefined;
	switch (eKind)
	{
	case CPPOD_MemberSpecialisation:
	case CPPOD_MemberTemplateSpecialisation:
		psDefinition->pcInit = (CCPPSyntaxInitDeclarator*)psDefinition->pcSimple->macpDeclarators.GetPtr(0);
		psDefinition->pcName = psDefinition->pcInit->mpcDeclarator->GetName();
		break;
	case CPPOD_MemberClass:
		psDefinition->pcSpecifier = (CCPPSyntaxClassSpecifier*)psDefinition->pcSimple->mpcSpecifiers->mpcType;
		psDefinition->pcName = psDefinition->pcSpecifier->mpcName;
		break;
	case CPPOD_StaticMember:
		psDefinition->pcInit = (CCPPSyntaxInitDeclarator*)psDefinition->pcSimple->macpDeclarators.GetPtr(0);
		psDefinition->pcName = psDefinition->pcInit->mpcDeclarator->GetName();
		psDefinition->pcOwner = IsInMemberTemplate(psDefinition->pcName) ? NULL : OutsideMemberNameOwner(psDefinition->pcName, pcDeclaration, true);
		if (psDefinition->pcOwner && psDefinition->pcOwner->mpcPrimary && psDefinition->pcName->mpcSymbol)
		{
			//A partial specialisation's member: the declarator's symbol is the name's, found in the specialisation.
			psDefinition->pcInit->mpcSymbol = psDefinition->pcName->mpcSymbol;
		}
		break;
	default:
		psDefinition->pcName = MemberVariableTemplateName(psDefinition->pcSimple);
		break;
	}
	psDefinition->pcInstance = bInstance ? psDefinition->pcName : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class or the declaration that defines it, as CCPPTemplate keeps it.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* SCPPOutsideDefinition::Defined(void) const
{
	if (pcFunction)
	{
		return pcFunction;
	}
	return pcSpecifier ? (CCPPSyntax*)pcSpecifier : pcSimple;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarator of the function defined, or only declared.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* SCPPOutsideDefinition::FunctionDeclarator(void) const
{
	return pcFunction ? pcFunction->mpcDeclarator : pcInit->mpcDeclarator;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclSpecifiers* SCPPOutsideDefinition::FunctionSpecifiers(void) const
{
	return pcFunction ? pcFunction->mpcSpecifiers : pcSimple->mpcSpecifiers;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template's parameters the definition names, or NULL if it is
// one instance's.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* SCPPOutsideDefinition::ClassDeclaration(void) const { return pcInstance ? NULL : pcDeclaration; }


//////////////////////////////////////////////////////////////////////////
//
// What it defines, or specialises, or NULL if that has no symbol.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* SCPPOutsideDefinition::Symbol(void) const
{
	if (pcSpecifier)
	{
		return pcSpecifier->mpcSymbol;
	}
	return pcName ? pcName->mpcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// template<> int S<char>::f() { ... }: S<char>'s f is this, not the one
// its class template has.  Kept, and given to the instance it is of when
// it is laid out, or now if it has been.  [temp.expl.spec] 16
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::MemberSpecialisation(SCPPTemplateForm* psForm)
{
	SCPPOutsideDefinition*	psDefinition;
	CCPPClass*				pcClass;
	size					uiAdded;
	size					i;

	uiAdded = masOutsideDefinitions.NumElements();
	AddOutsideDefinition(CPPOD_MemberSpecialisation, NULL, NULL, psForm->pcDefined);
	for (i = 0; psForm->IsDefinition() && (i < uiAdded); i++)
	{
		psDefinition = masOutsideDefinitions.Get(i);
		if ((psDefinition->eKind != CPPOD_MemberSpecialisation) || psDefinition->pcFunction || (mpcUnit->GetFunctionName(psDefinition->pcName->GetLast()) != mpcUnit->GetFunctionName(psForm->pcName->GetLast())))
		{
			continue;
		}
		//One declared before is written for the units that only declare it, so its class is made though nothing here
		//uses it.
		pcClass = mpcUnit->GetNames()->NameQualifierClass(psForm->pcName, psForm->pcName);
		if (pcClass && NamesMemberOf(psDefinition->pcName, pcClass) && !pcClass->IsComplete())
		{
			mpcUnit->GetClasses()->CompleteClass(pcClass, psForm->pcName);
			return;
		}
	}
	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if ((pcClass->mpcTemplate || pcClass->mpcEnclosing) && pcClass->IsComplete())
		{
			SpecialiseMember(pcClass, masOutsideDefinitions.Get(uiAdded));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisations of members that are of the instance.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::SpecialiseMembers(CCPPClass* pcClass)
{
	size	i;

	for (i = 0; i < masOutsideDefinitions.NumElements(); i++)
	{
		if (masOutsideDefinitions.Get(i)->eKind == CPPOD_MemberSpecialisation)
		{
			SpecialiseMember(pcClass, masOutsideDefinitions.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name is of a member of pcClass, an instance of a class
// template or a class in one: S<char>::f, S<char>::In::f, S<char>::P<int>::f.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::NamesMemberOf(CCPPSyntaxName* pcName, CCPPClass* pcClass)
{
	return NamesClass(pcName, pcName->macpComponents.NumElements() - 1, pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name's first uiComponents parts name pcClass.  No instance is
// made of what they name: its class template, with arguments that make the
// same instance, in a class that is the same.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::NamesClass(CCPPSyntaxName* pcName, size uiComponents, CCPPClass* pcClass)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPTemplate*				pcOwner;
	CChars						szArguments;
	bool						bSame;

	pcComponent = (uiComponents > 0) ? pcName->GetComponent(uiComponents - 1) : NULL;
	if (!pcComponent || !pcComponent->mpcSymbol || !pcClass)
	{
		return false;
	}
	if (pcComponent->mpcSymbol->meKind == CPPSK_Typedef)
	{
		mpcDiagnostics->BeginSilent();
		bSame = mpcUnit->GetNames()->GetComponentClass(pcComponent, NULL, pcName) == pcClass;
		mpcDiagnostics->EndSilent();
		return bSame;
	}
	if (!pcComponent->mbTemplateArguments)
	{
		if (!pcClass->mpcEnclosing)
		{
			return pcClass->mpcSymbol == pcComponent->mpcSymbol;
		}
		return !pcClass->mpcTemplate && (pcClass->mpcSymbol->mlliName == pcComponent->mpcSymbol->mlliName) && NamesClass(pcName, uiComponents - 1, pcClass->mpcEnclosing);
	}

	pcOwner = pcClass->mpcTemplate ? pcClass->mpcTemplate->mpcPrimary : NULL;
	if (!pcOwner || (pcOwner->mpcSymbol != pcComponent->mpcSymbol) || (pcOwner->mpcClass && !NamesClass(pcName, uiComponents - 1, pcOwner->mpcClass)))
	{
		return false;
	}
	szArguments.Init();
	mpcDiagnostics->BeginQuiet();
	bSame = mpcArguments->BindArguments(pcOwner, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcName, NULL) && szArguments.Equals(&pcClass->mszArguments);
	mpcDiagnostics->EndQuiet();
	szArguments.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// If the explicit specialisation is of a member of the instance (its
// class template, and arguments that make the same instance), the member
// is defined by it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::SpecialiseMember(CCPPClass* pcClass, SCPPOutsideDefinition* psDefinition)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPFunction*					pcFunction;
	bool							bDeclared;

	if (!NamesMemberOf(psDefinition->pcName, pcClass))
	{
		return;
	}

	pcDefinition = psDefinition->pcFunction;
	mpcContext->EnterBindings(pcClass->mpcBindings);
	mpcDiagnostics->BeginQuiet();
	pcFunction = mpcUnit->GetFunctionDeclarer()->Declare(psDefinition->FunctionSpecifiers(), psDefinition->FunctionDeclarator(), pcClass, pcDefinition ? CPPDA_Definition : CPPDA_Declaration);
	mpcDiagnostics->EndQuiet();
	mpcContext->LeaveBindings();
	if (!pcFunction)
	{
		return;
	}
	bDeclared = pcFunction->mbSpecialised;
	pcFunction->mbSpecialised = true;
	if (!pcDefinition && !bDeclared)
	{
		//Only declared: the template's definition isn't its.
		pcFunction->mpcDefinition = NULL;
	}
	if (pcDefinition && (pcDefinition->meBody == CPPFB_Body))
	{
		pcFunction->mpcDefinition = pcDefinition;
		pcFunction->mpcBindings = pcClass->mpcBindings;
		pcFunction->mbInline = true;
		if (pcFunction->mbCalled || (bDeclared && IsWrittenUncalled(pcDefinition->mpcSpecifiers)))
		{
			mpcUnit->RequireFunction(pcFunction);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of a class template gets its function defined outside the template
// (pcMember).  Its template parameters are new names for the class's.  A function
// called before its definition was seen is generated now, as C++ instantiates it
// wherever in the unit its definition is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineOutsideMember(CCPPClass* pcClass, CCPPTemplate* pcMember)
{
	CCPPTemplateArguments*			pcMemberBindings;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPFunction*					pcFunction;

	pcMemberBindings = RenameBindings(pcClass, pcMember->mpcDeclaration);
	pcDefinition = (CCPPSyntaxFunctionDefinition*)pcMember->mpcDefinition;
	mpcContext->EnterBindings(pcMemberBindings);
	mpcDiagnostics->BeginQuiet();
	pcFunction = mpcUnit->GetFunctionDeclarer()->Declare(pcDefinition->mpcSpecifiers, pcDefinition->mpcDeclarator, pcClass, CPPDA_Definition);
	mpcDiagnostics->EndQuiet();
	mpcContext->LeaveBindings();
	if (pcFunction && (pcDefinition->meBody == CPPFB_Body) && !pcFunction->mpcDefinition && !pcFunction->mbSpecialised)
	{
		pcFunction->mpcDefinition = pcDefinition;
		pcFunction->mpcBindings = pcMemberBindings;
		pcFunction->mbInline = true;
		if (pcFunction->mbCalled)
		{
			mpcUnit->RequireFunction(pcFunction);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcMember, a function defined outside a class template, is the
// class's: of the template (or the partial specialisation) the class is an
// instance of, or of the member class of a class template (template<class
// T> int Outer<T>::Inner::Size() { ... }, which has no owner: its symbol is
// the member class's) that the class is, in one instance.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPInstantiator::IsOutsideMemberOf(CCPPTemplate* pcMember, CCPPClass* pcClass)
{
	if (!pcMember->mbMember || pcMember->mbMemberTemplate)
	{
		return false;
	}
	if (pcMember->mpcMemberOf)
	{
		return NamesTemplateOf(pcMember->mpcMemberOf, pcMember->mpcMemberOf->macpComponents.NumElements() - 1, pcMember->mpcDeclaration, pcClass);
	}
	if (pcClass->mpcTemplate)
	{
		return pcMember->mpcOwner == pcClass->mpcTemplate;
	}
	return pcClass->mpcEnclosing && !pcMember->mpcOwner && (pcMember->mpcSymbol == pcClass->mpcSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// A function of a class template defined outside it (pcMember) after some of its
// instances were laid out (a CChars used whole by a header Chars.cpp includes
// before CCharsBase's functions): they get it too.
//
//////////////////////////////////////////////////////////////////////////
void CCPPInstantiator::DefineOutsideMembers(CCPPTemplate* pcMember)
{
	CCPPClass*	pcClass;
	size		i;

	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (IsOutsideMemberOf(pcMember, pcClass) && pcClass->IsComplete())
		{
			mpcContext->EnterBindings(pcClass->mpcBindings);
			DefineOutsideMember(pcClass, pcMember);
			mpcContext->LeaveBindings();
		}
	}
}
