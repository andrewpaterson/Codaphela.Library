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
#include "CPPUnit.h"
#include "CPPPacks.h"
#include "CPPArgumentBinder.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcPacks = pcUnit->GetPacks();
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcContext = pcUnit->GetContext();
	mpcMangler = pcUnit->GetMangler();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcFolder = pcUnit->GetFolder();
	muiRefusedArguments = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::Kill(void)
{
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type deduced for the parameter, or NULL.  A non-type parameter whose
// value was deduced has one too.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* SCPPArgumentSources::Deduced(size uiParameter) const
{
	return (papsDeduced && (uiParameter < papsDeduced->NumElements())) ? papsDeduced->GetPtr(uiParameter) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many template arguments have been refused for a value that isn't of
// their parameter's type (ValueArgumentFits): what a caller compares before
// and after a name to know whether naming it refused one.
//
//////////////////////////////////////////////////////////////////////////
size CCPPArgumentBinder::NumRefusedArguments(void) const { return muiRefusedArguments; }


//////////////////////////////////////////////////////////////////////////
//
// Binds a template's parameters to its arguments, worked out with the current
// bindings.  Parameters without an argument take what was deduced (a type in
// papsDeduced, or for a non-type parameter its value in pasDeduced where
// papsDeduced has an entry) or else their defaults.  A pack takes the rest
// of the explicit arguments, so the parameters after one (a function
// template's: template<class... T, class U> int F(U)) have none: each is
// deduced or has a default.  The arguments are mangled into pszArguments.
// Returns NULL after an error.  [temp.param] 11, [temp.arg.explicit] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPArgumentBinder::BindArguments(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayCPPTemplateValues* pasDeduced, CArrayCPPDeducedPacks* pasPacks)
{
	SCPPArgumentSources	sSources;

	sSources = { NULL, papsDeduced, pasDeduced, pasPacks, pszArguments, pcNode };
	return BindParameters(pcTemplate, papcArguments, &sSources);
}


//////////////////////////////////////////////////////////////////////////
//
// The same for a template's parameters: a class's member template's
// default arguments may name its class template's too.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPArgumentBinder::BindArguments(CCPPTemplate* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayCPPTemplateValues* pasDeduced, CArrayCPPDeducedPacks* pasPacks)
{
	SCPPArgumentSources		sSources;
	SCPPSubstitution		sSubstitution;
	CCPPTemplateArguments*	pcBindings;

	sSources = { pcTemplate, papsDeduced, pasDeduced, pasPacks, pszArguments, pcNode };
	if (!pcTemplate->IsFunction())
	{
		return BindParameters(pcTemplate->mpcDeclaration, papcArguments, &sSources);
	}
	//A default argument of a function template's parameter is named by the template.
	sSubstitution = { pcTemplate, pcTemplate->mpcDeclaration, NULL };
	mpcContext->EnterSubstitution(&sSubstitution);
	pcBindings = BindParameters(pcTemplate->mpcDeclaration, papcArguments, &sSources);
	mpcContext->LeaveSubstitution();
	return pcBindings;
}


//////////////////////////////////////////////////////////////////////////
//
// BindArguments, with what else the arguments may come from.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPArgumentBinder::BindParameters(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, SCPPArgumentSources* psSources)
{
	CArrayCPPExpandedArguments	asArguments;
	CCPPTemplateArguments*		pcBindings;
	SCPPBinding*				psBinding;
	size						i;
	size						uiParameters;
	size						uiExplicit;
	bool						bResult;
	bool						bPack;

	asArguments.Init();
	bResult = !papcArguments || mpcPacks->ExpandTemplateArguments(papcArguments, &asArguments);
	uiParameters = pcTemplate->macpParameters.NumElements();
	uiExplicit = asArguments.NumElements();
	bPack = false;
	for (i = 0; i < uiParameters; i++)
	{
		bPack |= IsPackParameter(pcTemplate, i);
	}
	if (bResult && (uiExplicit > uiParameters) && !bPack)
	{
		//[temp.arg] 1, [temp.deduct] 2
		bResult = mpcDiagnostics->Error(psSources->pcNode, "More template arguments than the template has parameters");
	}
	pcBindings = mpcUnit->GetInstantiator()->NewBindings();
	for (i = 0; bResult && (i < uiParameters); i++)
	{
		psBinding = pcBindings->macBindings.Add();
		memset(psBinding, 0, sizeof(SCPPBinding));
		if (IsPackParameter(pcTemplate, i))
		{
			bResult = BindPack(pcTemplate, i, pcBindings, &asArguments, &uiExplicit, psSources);
		}
		else
		{
			bResult = BindParameter(pcTemplate->macpParameters.GetPtr(i), i, pcBindings, (i < uiExplicit) ? asArguments.Get(i) : NULL, psSources);
		}
	}
	asArguments.Kill();
	muiRefusedArguments += bResult ? 0 : 1;
	return bResult ? pcBindings : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pack takes the rest of the explicit arguments, so those after it have
// none (*puiExplicit), and has what was deduced for it past them
// (CCPPDeduction::GetPacks).  Any other is empty.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindPack(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiParameter, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size* puiExplicit, SCPPArgumentSources* psSources)
{
	SCPPBinding*		psBinding;
	SCPPDeducedPack*	psDeduced;
	CCPPSyntax*			pcParameter;
	size				uiFirst;

	pcParameter = pcTemplate->macpParameters.GetPtr(uiParameter);
	psBinding = pcBindings->macBindings.Tail();
	psBinding->pcParameter = pcTemplate->ParameterSymbol(uiParameter);
	psDeduced = DeducedPack(psSources->pasPacks, uiParameter);
	uiFirst = (uiParameter < *puiExplicit) ? uiParameter : pasArguments->NumElements();
	*puiExplicit = 0;
	if (pcParameter->GetKind() != CPPS_TypeParameter)
	{
		return BindValuePack((CCPPSyntaxParameter*)pcParameter, pcBindings, pasArguments, uiFirst, psDeduced, psSources);
	}
	if (((CCPPSyntaxTypeParameter*)pcParameter)->mpcTemplate)
	{
		return BindTemplatePack((CCPPSyntaxTypeParameter*)pcParameter, pcBindings, pasArguments, uiFirst, psDeduced, psSources);
	}
	return BindTypePack(psBinding, pasArguments, uiFirst, psDeduced, psSources);
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter that is no pack, bound last in pcBindings: to psArgument, given
// for it, or else to what was deduced or its default.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindParameter(CCPPSyntax* pcParameter, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources)
{
	SCPPBinding*				psBinding;
	CCPPSyntaxTypeParameter*	pcType;

	psBinding = pcBindings->macBindings.Tail();
	if (pcParameter->GetKind() == CPPS_Parameter)
	{
		psBinding->pcParameter = ((CCPPSyntaxParameter*)pcParameter)->mpcSymbol;
		return BindValueParameter((CCPPSyntaxParameter*)pcParameter, uiParameter, pcBindings, psArgument, psSources);
	}
	if (pcParameter->GetKind() != CPPS_TypeParameter)
	{
		return mpcDiagnostics->Error(pcParameter, "This template parameter is not supported by the compiler yet");
	}
	pcType = (CCPPSyntaxTypeParameter*)pcParameter;
	psBinding->pcParameter = pcType->mpcSymbol;
	if (pcType->mpcTemplate)
	{
		return BindTemplateParameter(pcType, uiParameter, pcBindings, psArgument, psSources);
	}
	return BindTypeParameter(pcType, uiParameter, pcBindings, psArgument, psSources);
}


//////////////////////////////////////////////////////////////////////////
//
// A template template parameter: its argument, or else the template deduced
// (CCPPDeduction), or the one that stands for it, whose instance the type
// deduced is (CCPPInstantiator::PlaceholderInstance), or its default.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTemplateParameter(CCPPSyntaxTypeParameter* pcType, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources)
{
	SCPPBinding		sDeduced;
	SCPP65Type*		psDeduced;

	psDeduced = psArgument ? NULL : psSources->Deduced(uiParameter);
	sDeduced.SetTemplate(NULL);
	if (psDeduced && psSources->pasDeduced && psSources->pasDeduced->Get(uiParameter)->IsTemplate())
	{
		sDeduced.SetElement(psSources->pasDeduced->Get(uiParameter));
	}
	else if (psDeduced)
	{
		sDeduced.pcTemplate = psDeduced->pcClass->mpcTemplate->mpcPrimary;
	}
	return BindTemplateArgument(pcType, pcBindings, pcBindings->macBindings.Tail(), psArgument, psDeduced ? &sDeduced : NULL, psSources);
}


//////////////////////////////////////////////////////////////////////////
//
// Binds psBinding, a template template parameter or an element of a pack
// of them, to the template its argument names, the one an expansion gave,
// or psKnown, with no argument, if there is one, or the default.  In C++14
// its parameters must be the parameter's, kind for kind: one with a
// defaulted parameter more isn't a template<class> class.
// [temp.arg.template] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTemplateArgument(CCPPSyntaxTypeParameter* pcType, CCPPTemplateArguments* pcBindings, SCPPBinding* psBinding, SCPPExpandedArgument* psArgument, const SCPPBinding* psKnown, SCPPArgumentSources* psSources)
{
	SCPPBinding	sElement;
	bool		bBound;

	if (psArgument && psArgument->bExpanded)
	{
		sElement.SetElement(&psArgument->sTemplate);
		psKnown = &sElement;
	}
	if (psArgument || psKnown || !pcType->mpcDefault)
	{
		bBound = BindTemplate(psBinding, psArgument ? psArgument->pcArgument : NULL, psKnown, psSources->pcNode, psSources->pszArguments);
	}
	else
	{
		EnterDefault(pcBindings, psSources->pcTemplate);
		bBound = BindTemplate(psBinding, pcType->mpcDefault, NULL, psSources->pcNode, psSources->pszArguments);
		LeaveDefault(pcBindings);
	}
	if (!bBound)
	{
		return false;
	}
	return TakesTemplate(pcType, psBinding, pcBindings, psSources->pcTemplate) || mpcDiagnostics->Error(psArgument ? psArgument->pcArgument : psSources->pcNode, "The template argument's parameters aren't the template template parameter's");
}


//////////////////////////////////////////////////////////////////////////
//
// A type parameter.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTypeParameter(CCPPSyntaxTypeParameter* pcType, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources)
{
	SCPPBinding*	psBinding;

	psBinding = pcBindings->macBindings.Tail();
	if (psArgument)
	{
		//const int is a different argument to int (its type is const).
		psBinding->psType = mpcPacks->ExpandedArgumentType(psArgument);
	}
	else if (psSources->Deduced(uiParameter))
	{
		psBinding->psType = psSources->Deduced(uiParameter);
	}
	else if (pcType->mpcDefault)
	{
		EnterDefault(pcBindings, psSources->pcTemplate);
		psBinding->psType = mpcDeclarators->GetTypeIdType((CCPPSyntaxTypeId*)pcType->mpcDefault);
		LeaveDefault(pcBindings);
	}
	if (!psBinding->psType)
	{
		return mpcDiagnostics->Error(psArgument ? psArgument->pcArgument : psSources->pcNode, "The template argument is not a type the compiler supports");
	}
	psSources->pszArguments->Append('_');
	mpcMangler->AppendType(psSources->pszArguments, psBinding->psType);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A non-type parameter.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindValueParameter(CCPPSyntaxParameter* pcValue, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources)
{
	SCPPBinding*	psBinding;
	SCPP65Type*		psWanted;
	bool			bEntity;
	bool			bResult;

	psBinding = pcBindings->macBindings.Tail();
	bEntity = IsEntityParameter(pcValue, pcBindings, psSources->pcTemplate);
	psWanted = bEntity ? BoundParameterType(pcValue, pcBindings, psSources->pcTemplate) : NULL;
	bResult = true;
	if (psArgument && bEntity)
	{
		bResult = BindEntity(&psBinding->sValue, psArgument, psWanted);
	}
	else if (psArgument)
	{
		bResult = mpcPacks->ExpandedArgumentValue(psArgument, &psBinding->sValue) && ValueArgumentFits(pcValue, psArgument, psBinding->sValue.lliValue, pcBindings);
	}
	else if (psSources->pasDeduced && psSources->Deduced(uiParameter))
	{
		bResult = BindDeduced(&psBinding->sValue, psSources->pasDeduced->Get(uiParameter), psWanted, psSources->pcNode);
	}
	else if (!pcValue->mpcDefault)
	{
		bResult = mpcDiagnostics->Error(psSources->pcNode, "The template argument must be a constant");
	}
	else if (bEntity)
	{
		EnterDefault(pcBindings, psSources->pcTemplate);
		bResult = mpcUnit->GetTemplateEntities()->Value(pcValue->mpcDefault, psWanted, &psBinding->sValue);
		LeaveDefault(pcBindings);
	}
	else
	{
		EnterDefault(pcBindings, psSources->pcTemplate);
		bResult = mpcUnit->GetTemplateEntities()->ItselfOf(pcValue->mpcDefault, &psBinding->sValue) || mpcFolder->Constant(pcValue->mpcDefault, &psBinding->sValue.lliValue);
		LeaveDefault(pcBindings);
		if (!bResult)
		{
			mpcFolder->ConstantError(psSources->pcNode, "The template argument must be a constant");
		}
	}
	if (bResult)
	{
		psSources->pszArguments->Append('_');
		AppendMangledValue(psSources->pszArguments, &psBinding->sValue, false);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A default argument can use the parameters before it (int N = sizeof(T)),
// and those of the class template that pcTemplate, if any, is a member of.
// [basic.scope.temp] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::EnterDefault(CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate)
{
	pcBindings->mpcOuter = pcTemplate ? mpcUnit->GetInstantiator()->PatternBindings(pcTemplate) : mpcContext->GetBindings();
	mpcContext->EnterBindings(pcBindings);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::LeaveDefault(CCPPTemplateArguments* pcBindings)
{
	mpcContext->LeaveBindings();
	pcBindings->mpcOuter = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template argument written for a parameter of an integer type
// is a value of that type, as a converted constant expression must be:
// Byte<300> for an unsigned char isn't, nor Count<-1> for an unsigned int.
// An error (and false) if not.  The parameter's type is worked out with the
// arguments before it (pcBindings); one that can't be yet isn't checked.
// [temp.arg.nontype] 1, [expr.const] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::ValueArgumentFits(CCPPSyntaxParameter* pcParameter, SCPPExpandedArgument* psArgument, int64 lliValue, CCPPTemplateArguments* pcBindings)
{
	SCPP65Type*	psType;

	if (psArgument->bExpanded)
	{
		return true;
	}
	mpcContext->EnterBindings(pcBindings);
	mpcDiagnostics->BeginSilent();
	psType = mpcDeclarators->GetParameterType(pcParameter);
	mpcDiagnostics->EndSilent();
	mpcContext->LeaveBindings();
	if (!psType || ConstantFits(psType, lliValue))
	{
		return true;
	}
	//Said again where the instance is named for good (CCPP65TypeChecker::ConstantValue): this may only be a try.
	return mpcDiagnostics->ReportOnce(psArgument->pcArgument, "The constant's value isn't one of the type it is converted to");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constant's value is one of an integer type's (any is a bool's,
// and an enum's isn't asked).  [expr.const] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::ConstantFits(SCPP65Type* psType, int64 lliValue)
{
	return !psType->IsInteger() || psType->pcEnum || (psType->eKind == CPP65TK_Bool) || (mpcFolder->ConstantOfType(psType, lliValue) == lliValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The type a non-type template parameter (its symbol) is declared with,
// with the bindings there are; psOtherwise if it can't be worked out.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPArgumentBinder::ValueParameterType(CCPPSymbol* pcParameter, SCPP65Type* psOtherwise)
{
	CCPPSyntaxParameter*	pcDeclaration;
	SCPP65Type*				psType;

	pcDeclaration = pcParameter ? (CCPPSyntaxParameter*)pcParameter->mpcDeclaration : NULL;
	if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_Parameter))
	{
		return psOtherwise;
	}
	psType = mpcDeclarators->GetType(pcDeclaration->mpcSpecifiers, pcDeclaration->mpcDeclarator, pcDeclaration);
	return psType ? psType : psOtherwise;
}


//////////////////////////////////////////////////////////////////////////
//
// True if a non-type template parameter is a pointer or a reference
// (template<int* P>, template<int (*F)(int)>, template<int& R>, a typedef
// of one, or P of template<class T, T P> where T is one): its argument
// names an object, a function or a member, not a value.  The parameters
// before it are bound in pcBindings.  [temp.arg.nontype] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::IsEntityParameter(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate)
{
	CCPPSyntaxTypeSpecifier*	pcSpecifier;
	SCPP65Type*					psType;

	if (pcParameter->mpcDeclarator && ((pcParameter->mpcDeclarator->NumPointers() > 0) || pcParameter->mpcDeclarator->mpcNested))
	{
		return true;
	}

	//A typedef of one, template<PF F> with typedef int (*PF)();, is one too.  [dcl.typedef] 1
	pcSpecifier = pcParameter->mpcSpecifiers ? pcParameter->mpcSpecifiers->mpcType : NULL;
	if (!pcSpecifier || (pcSpecifier->GetKind() != CPPS_NamedTypeSpecifier))
	{
		return false;
	}
	psType = BoundParameterType(pcParameter, pcBindings, pcTemplate);
	return psType && (psType->IsPointer() || psType->IsReference() || psType->IsMemberPointer());
}


//////////////////////////////////////////////////////////////////////////
//
// The type of a non-type parameter: the parameters before it are bound in
// pcBindings, and those of the class template that pcTemplate, if any, is
// a member of by its instance.  NULL if it can't be worked out.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPArgumentBinder::BoundParameterType(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate)
{
	SCPP65Type*	psType;

	EnterDefault(pcBindings, pcTemplate);
	mpcDiagnostics->BeginQuiet();
	psType = mpcDeclarators->GetParameterType(pcParameter);
	mpcDiagnostics->EndQuiet();
	LeaveDefault(pcBindings);
	return psType;
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer, a reference or a pointer to a member parameter of psWanted
// (NULL if that isn't known) takes what its argument names: &g or f (a
// global's address, a function), or g (a reference).  [temp.arg.nontype]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindEntity(SCPPTemplateValue* psValue, SCPPExpandedArgument* psArgument, SCPP65Type* psWanted)
{
	if (!psArgument->bExpanded)
	{
		return mpcUnit->GetTemplateEntities()->Value(psArgument->pcArgument, psWanted, psValue);
	}
	if (!psArgument->bNamed)
	{
		return mpcDiagnostics->Error(psArgument->pcArgument, "The template argument must name a global or a function");
	}
	return mpcUnit->GetTemplateEntities()->Convert(&psArgument->sNamed, psWanted, psValue, psArgument->pcArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter of psWanted (NULL for a number's, or if it isn't known) takes
// the value deduced for it, which is of the type the parameter it was given
// to has: another type is no deduction.  [temp.deduct.type] 17
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindDeduced(SCPPTemplateValue* psValue, SCPPTemplateValue* psDeduced, SCPP65Type* psWanted, CCPPSyntax* pcNode)
{
	*psValue = *psDeduced;
	if (!psWanted || !psDeduced->IsAddress() || psDeduced->psEntity->psType->Same(psWanted->Unqualified()))
	{
		return true;
	}
	return mpcDiagnostics->Error(pcNode, "The template argument deduced is of another type than the parameter's");
}


//////////////////////////////////////////////////////////////////////////
//
// The member class template or member alias template a name is: O<int>::A or
// O<T>::template A is the A of the instance, or of its base that declares
// it, and A alone, in a class, the class's or a base's.  Nothing is set if
// it is neither.  [temp.mem] 1, [temp.arg.template] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::MemberTemplate(SCPPBinding* psBinding, CCPPSyntaxName* pcName)
{
	CCPPClass*				pcClass;
	CCPPClass*				pcDeclaring;
	CCPPSymbol*				pcMember;
	CCPPTemplateArguments*	pcOuter;
	int64					lliName;

	pcClass = mpcUnit->GetNames()->QualifyingClass(pcName, pcName);
	if (!pcClass)
	{
		//Of the instance in use, or of a class that is no template's.
		if (pcName->mpcSymbol && (pcName->mpcSymbol->meKind == CPPSK_ClassTemplate))
		{
			psBinding->pcTemplate = mpcUnit->GetInstantiator()->GetTemplate(pcName->mpcSymbol);
		}
		else if (pcName->mpcSymbol && (pcName->mpcSymbol->meKind == CPPSK_AliasTemplate))
		{
			pcOuter = mpcUnit->GetNames()->MemberBindings(pcName->mpcSymbol, pcName);
			psBinding->pcAlias = pcName->mpcSymbol;
			psBinding->pcAliasClass = pcOuter ? pcOuter->mpcClass : NULL;
		}
		return;
	}
	lliName = mpcUnit->GetComponentName(pcName->GetLast());
	pcDeclaring = NULL;
	pcMember = mpcUnit->GetClasses()->MembersKnown(pcClass, pcName) ? pcClass->FindMemberSymbol(lliName, CPPSK_ClassTemplate, &pcDeclaring) : NULL;
	if (pcMember)
	{
		psBinding->pcTemplate = mpcUnit->GetInstantiator()->MemberClassTemplate(pcMember, pcDeclaring);
		return;
	}
	pcMember = pcClass->FindMemberSymbol(lliName, CPPSK_AliasTemplate, &pcDeclaring);
	psBinding->pcAlias = pcMember;
	psBinding->pcAliasClass = pcMember ? pcDeclaring : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template or alias template a name without arguments is, set in
// psBinding.  Returns whether it is one.  [temp.arg.template] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::NamedTemplate(SCPPBinding* psBinding, CCPPSyntaxName* pcName)
{
	CCPPSymbol*	pcSymbol;

	psBinding->SetTemplate(NULL);
	pcSymbol = pcName->mpcSymbol;
	if (pcName->GetLast()->mbTemplateArguments)
	{
		return false;
	}
	if (pcSymbol && (pcSymbol->meKind == CPPSK_TemplateTemplateParameter))
	{
		//A template template parameter passed on: what it is bound to.
		psBinding->SetTemplate(mpcContext->FindBinding(pcSymbol));
	}
	else if (!pcSymbol || (pcSymbol->mpcScope && (pcSymbol->mpcScope->meKind == CPPSC_Class)))
	{
		MemberTemplate(psBinding, pcName);
	}
	else if (pcSymbol->meKind == CPPSK_ClassTemplate)
	{
		psBinding->pcTemplate = mpcUnit->GetInstantiator()->GetTemplate(pcSymbol);
	}
	else if (pcSymbol->meKind == CPPSK_AliasTemplate)
	{
		//template<class T> using Ptr = T*; is an argument too: TT<char> is then Ptr<char>.
		psBinding->pcAlias = pcSymbol;
	}
	return psBinding->IsTemplate();
}


//////////////////////////////////////////////////////////////////////////
//
// The name a template argument that may be a template is: a type-id that is
// no more than one, or O<T>::template A, which the parser can't say is a
// template.  NULL if it is anything else.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPArgumentBinder::ArgumentName(CCPPSyntax* pcArgument)
{
	CCPPSyntaxTypeId*			pcTypeId;
	CCPPSyntaxTypeSpecifier*	pcType;

	if (pcArgument->GetKind() == CPPS_IdExpression)
	{
		return ((CCPPSyntaxIdExpression*)pcArgument)->mpcName;
	}
	pcTypeId = (pcArgument->GetKind() == CPPS_TypeId) ? (CCPPSyntaxTypeId*)pcArgument : NULL;
	pcType = (pcTypeId && pcTypeId->mpcSpecifiers) ? pcTypeId->mpcSpecifiers->mpcType : NULL;
	if (!pcType || (pcType->GetKind() != CPPS_NamedTypeSpecifier) || (pcTypeId->mpcDeclarator && !pcTypeId->mpcDeclarator->IsEmpty()))
	{
		return NULL;
	}
	return ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template argument names a class template or an alias template,
// which is set in psBinding.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::ArgumentTemplate(CCPPSyntax* pcArgument, SCPPBinding* psBinding)
{
	CCPPSyntaxName*	pcName;

	pcName = ArgumentName(pcArgument);
	return pcName && NamedTemplate(psBinding, pcName);
}


//////////////////////////////////////////////////////////////////////////
//
// A template template parameter takes the class template its argument (or
// default) names: Use<Box, long>'s C is Box; or the one that is known
// already (psKnown, NULL if none is): deduced, or a pack's element.  Mangled
// as _Y, the class whose member the template is or its scopes, its name, E.
// [temp.arg.template]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTemplate(SCPPBinding* psBinding, CCPPSyntax* pcArgument, const SCPPBinding* psKnown, CCPPSyntax* pcNode, CChars* pszArguments)
{
	CCPPSymbol*	pcSymbol;
	CCPPClass*	pcClass;

	if (psKnown)
	{
		psBinding->SetTemplate(psKnown);
	}
	if (psKnown ? !psBinding->IsTemplate() : (!pcArgument || !ArgumentTemplate(pcArgument, psBinding)))
	{
		return mpcDiagnostics->Error(pcArgument ? pcArgument : pcNode, "The template argument must be a class template or an alias template");
	}
	pcSymbol = psBinding->pcTemplate ? psBinding->pcTemplate->mpcSymbol : psBinding->pcAlias;
	if (!psKnown && !mpcUnit->GetBinder()->CheckTypeName(pcSymbol, ArgumentName(pcArgument)))
	{
		return false;
	}
	pszArguments->Append("_Y");
	pcClass = psBinding->pcTemplate ? psBinding->pcTemplate->mpcClass : psBinding->pcAliasClass;
	if (pcClass)
	{
		//O<int>'s A isn't O<long>'s.  [temp.type] 1
		mpcMangler->AppendClassName(pszArguments, pcClass);
		pszArguments->Append("__");
	}
	else
	{
		mpcMangler->AppendScopeNames(pszArguments, pcSymbol->mpcScope);
	}
	mpcMangler->AppendIdentifier(pszArguments, pcSymbol->mlliName);
	pszArguments->Append('E');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A type parameter pack takes the expanded arguments from uiFirst on, all
// types, and then what psDeduced (NULL if the pack wasn't deduced) has more
// of.  Mangled as _J, its types, E.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTypePack(SCPPBinding* psBinding, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources)
{
	SCPP65Type*	psType;
	size		j;

	psBinding->papsPack = mpcPacks->NewPack();
	for (j = uiFirst; j < pasArguments->NumElements(); j++)
	{
		psType = mpcPacks->ExpandedArgumentType(pasArguments->Get(j));
		if (!psType)
		{
			return mpcDiagnostics->Error(pasArguments->Get(j)->pcArgument, "The template argument is not a type the compiler supports");
		}
		psBinding->papsPack->Add(psType);
	}
	for (j = psBinding->papsPack->NumElements(); psDeduced && psDeduced->papsTypes && (j < psDeduced->papsTypes->NumElements()); j++)
	{
		//Those not written are deduced.  [temp.arg.explicit] 9
		if (!psDeduced->papsTypes->GetPtr(j))
		{
			return mpcDiagnostics->Error(psSources->pcNode, "A type of a template parameter pack can't be deduced from the call's arguments");
		}
		psBinding->papsPack->Add(psDeduced->papsTypes->GetPtr(j));
	}
	psSources->pszArguments->Append("_J");
	for (j = 0; j < psBinding->papsPack->NumElements(); j++)
	{
		mpcMangler->AppendType(psSources->pszArguments, psBinding->papsPack->GetPtr(j));
	}
	psSources->pszArguments->Append('E');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A template template parameter pack takes the expanded arguments from
// uiFirst on, all templates the parameter takes, and then what psDeduced
// (NULL if the pack wasn't deduced) has more of.  Mangled as _J, its
// templates, E.  [temp.variadic] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindTemplatePack(CCPPSyntaxTypeParameter* pcType, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources)
{
	CArrayCPPTemplateValues*	pasPack;
	SCPPBinding					sElement;
	SCPPBinding					sDeduced;
	size						uiDeduced;
	size						j;

	pasPack = mpcPacks->NewValuePack();
	pcBindings->macBindings.Tail()->pasPack = pasPack;
	psSources->pszArguments->Append("_J");
	for (j = uiFirst; j < pasArguments->NumElements(); j++)
	{
		if (!BindTemplateArgument(pcType, pcBindings, &sElement, pasArguments->Get(j), NULL, psSources))
		{
			return false;
		}
		mpcUnit->GetTemplateEntities()->Template(&sElement, pasPack->Add());
	}
	uiDeduced = (psDeduced && psDeduced->pasValues) ? psDeduced->pasValues->NumElements() : 0;
	for (j = pasPack->NumElements(); j < uiDeduced; j++)
	{
		sDeduced.SetElement(psDeduced->pasValues->Get(j));
		if (!BindTemplateArgument(pcType, pcBindings, &sElement, NULL, &sDeduced, psSources))
		{
			return false;
		}
		mpcUnit->GetTemplateEntities()->Template(&sElement, pasPack->Add());
	}
	psSources->pszArguments->Append('E');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template template parameter takes the class template or alias
// template psArgument has: one whose parameters match its own.  Those a
// type of its own names are bound in pcBindings, NULL while they aren't
// known, and in the class that pcTemplate, if any, is a member of.
// [temp.arg.template] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::TakesTemplate(CCPPSyntaxTypeParameter* pcParameter, SCPPBinding* psArgument, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate)
{
	CCPPSyntaxTemplateDeclaration*	pcArgument;
	CCPPTemplateArguments*			pcArgumentBindings;
	bool							bResult;

	pcArgument = psArgument->pcTemplate ? psArgument->pcTemplate->mpcDeclaration : NULL;
	pcArgumentBindings = (pcBindings && psArgument->pcTemplate) ? mpcUnit->GetInstantiator()->PatternBindings(psArgument->pcTemplate) : NULL;
	if (psArgument->pcAlias && psArgument->pcAlias->mpcDeclaration)
	{
		pcArgument = CCPPSyntaxTemplateDeclaration::Of(psArgument->pcAlias->mpcDeclaration->mpcParent);
	}
	if (!pcParameter->mpcTemplate || !pcArgument)
	{
		return true;
	}
	if (!pcBindings)
	{
		return ParametersMatch(pcParameter->mpcTemplate, pcArgument, NULL, NULL);
	}
	EnterDefault(pcBindings, pcTemplate);
	bResult = ParametersMatch(pcParameter->mpcTemplate, pcArgument, pcBindings, pcArgumentBindings);
	LeaveDefault(pcBindings);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template template parameter's parameters (pcParameter) take
// the template argument's (pcArgument) as they are: as many, each of the
// same kind and, a value's, type, unless the parameter's last is a pack,
// which takes any number like it, a pack too.  Nothing else takes a pack.
// [temp.arg.template] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::ParametersMatch(CCPPSyntaxTemplateDeclaration* pcParameter, CCPPSyntaxTemplateDeclaration* pcArgument, CCPPTemplateArguments* pcBindings, CCPPTemplateArguments* pcArgumentBindings)
{
	size	uiParameters;
	size	uiArguments;
	size	uiAlone;
	size	i;

	uiParameters = pcParameter->macpParameters.NumElements();
	uiArguments = pcArgument->macpParameters.NumElements();
	uiAlone = IsPackParameter(pcParameter, uiParameters - 1) ? (uiParameters - 1) : uiParameters;
	if ((uiArguments < uiAlone) || ((uiAlone == uiParameters) && (uiArguments != uiParameters)))
	{
		return false;
	}
	for (i = 0; i < uiArguments; i++)
	{
		if ((i < uiAlone) && IsPackParameter(pcArgument, i))
		{
			return false;
		}
		if (!ParameterMatches(pcParameter->macpParameters.GetPtr((i < uiParameters) ? i : (uiParameters - 1)), pcArgument->macpParameters.GetPtr(i), pcBindings, pcArgumentBindings))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one parameter of a template template parameter's matches one of
// its argument's: a type a type, a value a value of the same type, and a
// template one whose own match.  A type that names a parameter that isn't
// known, as T is in template<class T, T V> class X, matches any.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::ParameterMatches(CCPPSyntax* pcParameter, CCPPSyntax* pcArgument, CCPPTemplateArguments* pcBindings, CCPPTemplateArguments* pcArgumentBindings)
{
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	CCPPSyntaxTemplateDeclaration*	pcOther;
	SCPP65Type*						psType;
	SCPP65Type*						psOther;

	if (pcParameter->GetKind() != pcArgument->GetKind())
	{
		return false;
	}
	if (pcParameter->GetKind() != CPPS_Parameter)
	{
		pcOwn = mpcUnit->GetInstantiator()->ParameterTemplate(pcParameter);
		pcOther = mpcUnit->GetInstantiator()->ParameterTemplate(pcArgument);
		return ((pcOwn != NULL) == (pcOther != NULL)) && (!pcOwn || ParametersMatch(pcOwn, pcOther, pcBindings, pcArgumentBindings));
	}
	psType = TypeInBindings((CCPPSyntaxParameter*)pcParameter, pcBindings);
	psOther = TypeInBindings((CCPPSyntaxParameter*)pcArgument, pcArgumentBindings);
	return !psType || !psOther || psType->Same(psOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The type of a template's parameter that is a value, a function as its
// pointer and const of its own not of it, with the template parameters it
// names bound in pcBindings.  NULL if one isn't, or stands for itself.
// [temp.param] 5, 8
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPArgumentBinder::TypeInBindings(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings)
{
	SCPP65Type*	psType;
	SCPP65Type*	psNamed;

	mpcContext->EnterBindings(pcBindings);
	mpcDiagnostics->BeginSilentTrial();
	psType = mpcDeclarators->GetParameterType(pcParameter);
	mpcDiagnostics->EndSilentTrial();
	mpcContext->LeaveBindings();
	for (psNamed = psType; psNamed && psNamed->psBase; psNamed = psNamed->psBase)
	{
	}
	return (psNamed && !(psNamed->IsClass() && psNamed->pcClass->mbPlaceholder)) ? mpcUnit->GetFunctionDeclarer()->ParameterType(psType) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template's parameter uiIndex (-1 for none) is a pack.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::IsPackParameter(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiIndex)
{
	CCPPSyntax*	pcParameter;

	if (uiIndex >= pcTemplate->macpParameters.NumElements())
	{
		return false;
	}
	pcParameter = pcTemplate->macpParameters.GetPtr(uiIndex);
	if (pcParameter->GetKind() == CPPS_TypeParameter)
	{
		return ((CCPPSyntaxTypeParameter*)pcParameter)->mbPack;
	}
	return (pcParameter->GetKind() == CPPS_Parameter) && ((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator && ((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator->IsPack();
}


//////////////////////////////////////////////////////////////////////////
//
// What the parameter uiParameter, a pack, was deduced as, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPDeducedPack* CCPPArgumentBinder::DeducedPack(CArrayCPPDeducedPacks* pasPacks, size uiParameter)
{
	size	i;

	for (i = 0; pasPacks && (i < pasPacks->NumElements()); i++)
	{
		if (pasPacks->Get(i)->uiParameter == uiParameter)
		{
			return pasPacks->Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A non-type parameter pack takes the expanded arguments from uiFirst on,
// all constants or, for a pack of pointers or references, what they name.
// Mangled as _J, each value (a number's with E after it), E.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPArgumentBinder::BindValuePack(CCPPSyntaxParameter* pcValue, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources)
{
	CArrayCPPTemplateValues*	pasPack;
	SCPPTemplateValue			sValue;
	SCPP65Type*					psWanted;
	size						j;
	bool						bEntity;

	bEntity = IsEntityParameter(pcValue, pcBindings, psSources->pcTemplate);
	psWanted = bEntity ? BoundParameterType(pcValue, pcBindings, psSources->pcTemplate) : NULL;
	pasPack = mpcPacks->NewValuePack();
	pcBindings->macBindings.Tail()->pasPack = pasPack;
	for (j = uiFirst; j < pasArguments->NumElements(); j++)
	{
		if (!(bEntity ? BindEntity(&sValue, pasArguments->Get(j), psWanted) : (mpcPacks->ExpandedArgumentValue(pasArguments->Get(j), &sValue) && ValueArgumentFits(pcValue, pasArguments->Get(j), sValue.lliValue, pcBindings))))
		{
			return false;
		}
		*pasPack->Add() = sValue;
	}
	for (j = pasPack->NumElements(); psDeduced && psDeduced->pasValues && (j < psDeduced->pasValues->NumElements()); j++)
	{
		if (!BindDeduced(&sValue, psDeduced->pasValues->Get(j), psWanted, psSources->pcNode))
		{
			return false;
		}
		*pasPack->Add() = sValue;
	}
	psSources->pszArguments->Append("_J");
	for (j = 0; j < pasPack->NumElements(); j++)
	{
		AppendMangledValue(psSources->pszArguments, pasPack->Get(j), true);
		psSources->pszArguments->Append(pasPack->Get(j)->IsAddress() ? "" : "E");
	}
	psSources->pszArguments->Append('E');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A template argument's value, or an element's of a pack (bElement), as it
// is mangled: L and a number, with n before a negative one, or X and what it
// names (CCPPTemplateEntities::AppendMangled).
//
//////////////////////////////////////////////////////////////////////////
void CCPPArgumentBinder::AppendMangledValue(CChars* pszArguments, SCPPTemplateValue* psValue, bool bElement)
{
	if (psValue->IsAddress())
	{
		mpcUnit->GetTemplateEntities()->AppendMangled(pszArguments, psValue->psEntity, bElement);
		return;
	}
	pszArguments->Append('L');
	//A negative value is n and its magnitude, worked out unsigned: the smallest long long has no positive int64.
	if (psValue->lliValue < 0)
	{
		pszArguments->Append("n");
		pszArguments->Append((uint64)0 - (uint64)psValue->lliValue);
	}
	else
	{
		pszArguments->Append(psValue->lliValue);
	}
}

