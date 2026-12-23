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
#include "CPPTemplateDefinitions.h"
#include "CPPUnit.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcInstantiator = pcUnit->GetInstantiator();
	mcKeys.Init(pcUnit->GetTokeniser(), pcUnit->GetTree());
	mcDefined.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::Kill(void)
{
	mcDefined.Kill();
	mcKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// That a template declaration (any other declaration is fine) isn't a
// second definition of what it defines.  The parser says so of a class
// template and an enumeration, and CCPPInstantiator of a function template.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::Check(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxName*					pcName;
	SCPPTemplateForm				sForm;
	CChars							szKey;
	bool							bResult;

	if (!CheckMembers(pcDeclaration))
	{
		return false;
	}
	pcTemplate = Head(pcDeclaration);
	if (!pcTemplate || pcTemplate->mbInstantiation || !pcTemplate->mpcDeclaration)
	{
		return true;
	}
	switch (mpcInstantiator->ClassifyTemplateDeclaration(pcTemplate, &sForm))
	{
	case CPPTF_OutsideMember:
	case CPPTF_MemberSpecialisation:
	case CPPTF_MemberTemplateSpecialisation:
		return !sForm.IsDefinition() || CheckFunction((CCPPSyntaxFunctionDefinition*)sForm.pcDefined);
	case CPPTF_ClassSpecialisation:
	case CPPTF_OutsideMemberClass:
	case CPPTF_OutsideMemberClassTemplate:
	case CPPTF_StaticMember:
	case CPPTF_StaticMemberTemplate:
	case CPPTF_VariableTemplate:
	case CPPTF_MemberVariableDefinition:
	case CPPTF_MemberVariableSpecialisation:
		break;
	default:
		return true;
	}
	pcName = mpcInstantiator->DefinedName(sForm.pcDefined);
	pcSimple = (CCPPSyntaxSimpleDeclaration*)sForm.pcDefined;
	if (!pcName || (!sForm.pcSpecifier && pcSimple->IsExternVariable()))
	{
		return true;
	}
	szKey.Init();
	AppendKey(pcName, &szKey);
	bResult = CheckOnce(pcName, &szKey, sForm.pcSpecifier ? "The class is defined twice" : "The variable is defined twice");
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The partial specialisations a class defines of its member templates, and
// those its member classes do.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::CheckMembers(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxClassSpecifier*	pcSpecifier;
	CCPPSyntax*					pcMember;
	CCPPSyntaxName*				pcName;
	CChars						szKey;
	size						i;
	bool						bResult;

	while (Head(pcDeclaration))
	{
		pcDeclaration = Head(pcDeclaration)->mpcDeclaration;
	}
	pcSpecifiers = (pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration)) ? ((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSpecifiers : NULL;
	if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier))
	{
		return true;
	}
	pcSpecifier = (CCPPSyntaxClassSpecifier*)pcSpecifiers->mpcType;
	bResult = true;
	for (i = 0; bResult && (i < pcSpecifier->macpMembers.NumElements()); i++)
	{
		pcMember = pcSpecifier->macpMembers.GetPtr(i);
		pcName = Head(pcMember) ? mpcInstantiator->DefinedName(Head(pcMember)->mpcDeclaration) : NULL;
		if (pcName && !pcName->IsQualified() && pcName->GetLast()->mbTemplateArguments)
		{
			szKey.Init();
			szKey.Append(pcSpecifier->miFirstToken);
			AppendKey(pcName, &szKey);
			bResult = CheckOnce(pcName, &szKey, "The member template is specialised twice for the same arguments");
			szKey.Kill();
		}
		bResult = bResult && CheckMembers(pcMember);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A member of a class template, or a member template, which its class may
// define too.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxName*	pcName;
	CChars			szKey;
	CChars			szMember;
	bool			bResult;

	pcName = pcFunction->mpcDeclarator->GetName();
	szMember.Init();
	AppendMember(pcFunction->mpcSpecifiers, pcFunction->mpcDeclarator, &szMember);
	if (IsDefinedInClass(pcFunction, &szMember))
	{
		szMember.Kill();
		return mpcDiagnostics->Error(pcName, "The function is defined twice");
	}
	szKey.Init();
	AppendKey(pcName, &szKey);
	szKey.Append(' ');
	szKey.Append(szMember);
	bResult = CheckOnce(pcName, &szKey, "The function is defined twice");
	szKey.Kill();
	szMember.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szError if another definition has the key.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::CheckOnce(CCPPSyntaxName* pcName, CChars* pszKey, const char* szError)
{
	CCPPSyntax**	ppcDefined;

	ppcDefined = mcDefined.FindOrAdd(pszKey->Text(), pszKey->Length());
	if (*ppcDefined && (*ppcDefined != pcName))
	{
		return mpcDiagnostics->Error(pcName, szError);
	}
	*ppcDefined = pcName;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of what is defined, the same for each way it may be written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::AppendKey(CCPPSyntaxName* pcName, CChars* pszDest)
{
	size	i;

	for (i = 0; i < pcName->macpComponents.NumElements(); i++)
	{
		AppendComponent(pcName, i, pszDest);
	}
	NameParametersByPlace(pcName, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A part of the name: nothing for a namespace, which the first part after it
// is written with.  A class template's first arguments that name no template
// parameter are the instance's, whatever they are written with, and a
// typedef of an instance is that instance.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::AppendComponent(CCPPSyntaxName* pcName, size uiComponent, CChars* pszDest)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPTemplate*				pcTemplate;
	CCPPSymbol*					pcSymbol;
	CCPPClass*					pcClass;
	bool						bFirst;
	bool						bLast;
	size						i;

	pcComponent = pcName->GetComponent(uiComponent);
	pcSymbol = pcComponent->mpcSymbol;
	if (pcSymbol && pcSymbol->IsNamespace())
	{
		return;
	}
	bFirst = pszDest->Empty();
	bLast = uiComponent + 1 == pcName->macpComponents.NumElements();
	if (!bLast && pcSymbol && (pcSymbol->meKind == CPPSK_Typedef))
	{
		mpcDiagnostics->BeginSilent();
		pcClass = mpcUnit->GetNames()->GetComponentClass(pcComponent, NULL, pcName);
		mpcDiagnostics->EndSilent();
		if (pcClass && pcClass->mpcTemplate)
		{
			mcKeys.GetQualifiedName(pcClass->mpcSymbol, pszDest);
			pszDest->Append('<');
			pszDest->Append(pcClass->mszArguments);
			pszDest->Append('>');
			return;
		}
	}
	if (bFirst && pcSymbol)
	{
		mcKeys.GetQualifiedName(pcSymbol, pszDest);
	}
	else
	{
		pszDest->Append("::");
		mcKeys.GetNameText(pcComponent, pszDest);
	}
	if (!pcComponent->mbTemplateArguments)
	{
		return;
	}
	pszDest->Append('<');
	pcTemplate = NULL;
	if (bFirst && !pcComponent->NamesTemplateParameter())
	{
		pcTemplate = (pcSymbol && (pcSymbol->meKind == CPPSK_VariableTemplate)) ? mpcInstantiator->GetTemplate(pcSymbol) : mpcInstantiator->GetComponentTemplate(pcComponent);
	}
	if (!pcTemplate || !AppendInstance(pcComponent, pcTemplate, pszDest))
	{
		for (i = 0; i < pcComponent->macpTemplateArguments.NumElements(); i++)
		{
			mcKeys.GetTypeText(pcComponent->macpTemplateArguments.GetPtr(i), pszDest);
			pszDest->Append(',');
		}
	}
	pszDest->Append('>');
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of the template's instance the part names, mangled.  False
// if they aren't the template's.  The instance isn't made.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::AppendInstance(CCPPSyntaxNameComponent* pcComponent, CCPPTemplate* pcTemplate, CChars* pszDest)
{
	CChars	szArguments;
	bool	bBound;

	szArguments.Init();
	mpcDiagnostics->BeginSilent();
	bBound = mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcComponent) != NULL;
	mpcDiagnostics->EndSilent();
	if (bBound)
	{
		pszDest->Append(szArguments);
	}
	szArguments.Kill();
	return bBound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member template's declaration and a definition outside its
// class are of one: by their parameters, their own template parameters and
// the type they return.  [temp.over.link] 5, 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::IsDefinitionOf(CCPPTemplate* pcDeclared, CCPPSyntaxFunctionDefinition* pcFunction)
{
	CChars	szDeclared;
	CChars	szDefined;
	bool	bSame;

	szDeclared.Init();
	szDefined.Init();
	AppendMember(pcDeclared->FunctionSpecifiers(), pcDeclared->mpcDeclarator, &szDeclared);
	AppendMember(pcFunction->mpcSpecifiers, pcFunction->mpcDeclarator, &szDefined);
	bSame = szDeclared.Equals(&szDefined);
	szDefined.Kill();
	szDeclared.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// What tells a member function from its class's others: its name, its
// parameters, and a member template's own template parameters and the type it
// returns.  [temp.over.link] 5, 6
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::AppendMember(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest)
{
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	CCPPSyntaxFunctionSuffix*		pcSuffix;
	size							i;

	pcSuffix = pcDeclarator->GetFunctionSuffix();
	pcOwn = OwnHead(pcDeclarator);
	if (pcOwn)
	{
		AppendParameters(pcOwn, pszDest);
		if (pcSpecifiers && pcSpecifiers->mpcType)
		{
			pszDest->Append((pcSpecifiers->muiFlags & CPPDS_CONST) ? "const " : "");
			mcKeys.GetTypeText(pcSpecifiers->mpcType, pszDest);
		}
		for (i = 0; i < pcDeclarator->macpPrefix.NumElements(); i++)
		{
			pcDeclarator->macpPrefix.GetPtr(i)->PrettyPrint(pszDest, 0);
		}
		if (pcSuffix && pcSuffix->mpcTrailingReturn)
		{
			mcKeys.GetTypeText(pcSuffix->mpcTrailingReturn, pszDest);
		}
		pszDest->Append(' ');
	}
	mcKeys.GetNameText(pcDeclarator->GetName()->GetLast(), pszDest);
	if (pcSuffix)
	{
		mcKeys.GetSignature(pcSuffix, pszDest);
	}
	NameParametersByPlace(pcDeclarator, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A function template, a member of a class template or an explicit
// specialisation declared again: its exception specification must be
// compatible with the first's; one that depends on a template parameter,
// equivalent to it.  [except.spec] 3, 4, [temp.over.link] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::CheckExceptions(CCPPSyntaxDeclarator* pcDeclared, CCPPSyntaxDeclarator* pcAgain)
{
	CCPPExceptionSpec	cDeclared;
	CCPPExceptionSpec	cAgain;
	CChars				szDeclared;
	CChars				szAgain;
	bool				bDependent;
	bool				bSame;

	if (!pcDeclared || !pcAgain || (pcDeclared == pcAgain) || (pcDeclared->GetName() && (pcDeclared->GetName()->GetLast()->meKind == CPPNC_Destructor)))
	{
		//(A destructor's, written or not, is checked in each instance.)
		return true;
	}
	szDeclared.Init();
	szAgain.Init();
	bDependent = AppendExceptions(pcDeclared, &szDeclared);
	bDependent |= AppendExceptions(pcAgain, &szAgain);
	bSame = szDeclared.Equals(&szAgain);
	szAgain.Kill();
	szDeclared.Kill();
	if (!bSame && !bDependent)
	{
		cDeclared.Init();
		cAgain.Init();
		mpcUnit->GetExceptions()->SuffixExceptions(pcDeclared->GetFunctionSuffix(), &cDeclared);
		mpcUnit->GetExceptions()->SuffixExceptions(pcAgain->GetFunctionSuffix(), &cAgain);
		bSame = cAgain.IsCompatible(&cDeclared);
		cAgain.Kill();
		cDeclared.Kill();
	}
	//(A member template's is compared once, while a call of it may only be being tried.)
	return bSame || !mpcDiagnostics->Defer(pcAgain->miFirstToken, "The function template is declared again with a different exception specification");
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit specialisation of a function template, defined or declared:
// its exception specification must be compatible with the template's for
// its arguments.  [except.spec] 3, 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::CheckSpecialisedExceptions(CCPPTemplate* pcSpecialisation)
{
	CCPPExceptionSpec	cTemplate;
	CCPPExceptionSpec	cSpecialisation;
	CCPPTemplate*		pcPrimary;
	bool				bCompatible;

	pcPrimary = pcSpecialisation->mpcPrimary;
	if (!pcSpecialisation->mpcBindings || !pcPrimary->FunctionDeclarator())
	{
		return true;
	}
	cTemplate.Init();
	cSpecialisation.Init();
	pcSpecialisation->mpcBindings->mpcOuter = pcPrimary->mpcClass ? mpcInstantiator->MemberTemplateClassBindings(pcPrimary) : NULL;
	mpcUnit->GetContext()->EnterBindings(pcSpecialisation->mpcBindings);
	mpcUnit->GetExceptions()->SuffixExceptions(pcPrimary->FunctionDeclarator()->GetFunctionSuffix(), &cTemplate);
	mpcUnit->GetContext()->LeaveBindings();
	mpcUnit->GetExceptions()->SuffixExceptions(pcSpecialisation->FunctionDeclarator()->GetFunctionSuffix(), &cSpecialisation);
	bCompatible = cSpecialisation.IsCompatible(&cTemplate);
	cSpecialisation.Kill();
	cTemplate.Kill();
	return bCompatible || !mpcDiagnostics->Defer(pcSpecialisation->FunctionDeclarator()->miFirstToken, "The explicit specialisation's exception specification differs from its template's");
}


//////////////////////////////////////////////////////////////////////////
//
// A declarator's exception specification as it is written, with each
// template parameter named by its place.  True if it names one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::AppendExceptions(CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;

	pcSuffix = pcDeclarator->GetFunctionSuffix();
	if (!pcSuffix || !pcSuffix->mpcExceptionSpecification)
	{
		return false;
	}
	mcKeys.AppendTokens(pcSuffix->mpcExceptionSpecification->miFirstToken, pcSuffix->mpcExceptionSpecification->miLastToken, pszDest);
	NameParametersByPlace(pcDeclarator, pszDest);
	return pszDest->Contains("$");
}


//////////////////////////////////////////////////////////////////////////
//
// What a template's parameters are, not what they are called.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::AppendParameters(CCPPSyntaxTemplateDeclaration* pcTemplate, CChars* pszDest)
{
	CCPPSyntax*						pcParameter;
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	size							i;

	pszDest->Append('<');
	for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
	{
		pcParameter = pcTemplate->macpParameters.GetPtr(i);
		if (pcParameter->GetKind() == CPPS_Parameter)
		{
			mcKeys.AppendParameter((CCPPSyntaxParameter*)pcParameter, pszDest);
		}
		else if (pcParameter->GetKind() == CPPS_TypeParameter)
		{
			pcOwn = ((CCPPSyntaxTypeParameter*)pcParameter)->mpcTemplate;
			if (pcOwn)
			{
				AppendParameters(pcOwn, pszDest);
			}
			pszDest->Append("class");
		}
		pszDest->Append(mpcUnit->GetArgumentBinder()->IsPackParameter(pcTemplate, i) ? "...," : ",");
	}
	pszDest->Append('>');
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters of the template declarations around the node, each named by
// its place.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateDefinitions::NameParametersByPlace(CCPPSyntax* pcNode, CChars* pszDest)
{
	CCPPSyntaxTemplateDeclaration*	pcHead;

	for (; pcNode; pcNode = pcNode->mpcParent)
	{
		pcHead = Head(pcNode);
		if (pcHead)
		{
			mpcInstantiator->NameOuterParametersByPlace(pcHead, pszDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class of a function defined outside it (pszMember, as
// AppendMember writes it) defines that function.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::IsDefinedInClass(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszMember)
{
	CCPPSyntaxFunctionDefinition*	pcOther;
	CCPPSyntaxClassSpecifier*		pcSpecifier;
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPSyntax*						pcMember;
	CChars							szOther;
	size							i;
	bool							bSame;

	pcSpecifier = OwnerSpecifier(pcFunction);
	bSame = false;
	for (i = 0; !bSame && pcSpecifier && (i < pcSpecifier->macpMembers.NumElements()); i++)
	{
		pcMember = pcSpecifier->macpMembers.GetPtr(i);
		pcHead = Head(pcMember);
		pcMember = pcHead ? pcHead->mpcDeclaration : pcMember;
		if (!pcMember || (pcMember->GetKind() != CPPS_FunctionDefinition))
		{
			continue;
		}
		pcOther = (CCPPSyntaxFunctionDefinition*)pcMember;
		if ((pcOther->mpcSpecifiers && (pcOther->mpcSpecifiers->muiFlags & CPPDS_FRIEND)) || !pcOther->mpcDeclarator || !pcOther->mpcDeclarator->GetName())
		{
			continue;
		}
		szOther.Init();
		AppendMember(pcOther->mpcSpecifiers, pcOther->mpcDeclarator, &szOther);
		bSame = szOther.Equals(pszMember);
		szOther.Kill();
	}
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that defines what a function outside it (pcFunction) is a member
// of: a class template or a partial specialisation of one, a class in it, or
// a class with a member template.  NULL for an instance, whose member is its
// own and not its class template's, and for a partial specialisation of a
// member class template, which each instance finds.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxClassSpecifier* CCPPTemplateDefinitions::OwnerSpecifier(CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxNameComponent*		pcComponent;
	CCPPSyntaxTemplateDeclaration*	pcOutermost;
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPSyntaxName*					pcName;
	CCPPSyntax*						pcDefinition;
	CCPPTemplate*					pcTemplate;
	size							i;

	pcName = pcFunction->mpcDeclarator->GetName();
	pcHead = OwnHead(pcFunction->mpcDeclarator);
	pcHead = pcHead ? pcHead->OuterTemplate() : Head(pcFunction->mpcParent);
	for (pcOutermost = pcHead; pcOutermost && pcOutermost->OuterTemplate(); pcOutermost = pcOutermost->OuterTemplate())
	{
	}
	pcTemplate = pcOutermost ? mpcInstantiator->OutsideMemberNameOwner(pcName, pcOutermost, false) : NULL;
	pcDefinition = NULL;
	for (i = pcName->macpComponents.NumElements() - 1; i > 0; i--)
	{
		pcComponent = pcName->GetComponent(i - 1);
		pcDefinition = pcDefinition ? pcDefinition : Definition(pcComponent, pcTemplate);
		if (!pcComponent->mbTemplateArguments)
		{
			continue;
		}
		if (!pcHead || !pcComponent->NamesTemplateParameter() || ((pcHead != pcOutermost) && !NamesPrimary(pcComponent, pcHead)))
		{
			return NULL;
		}
		pcHead = pcHead->OuterTemplate();
	}
	return (pcDefinition && (pcDefinition->GetKind() == CPPS_ClassSpecifier)) ? (CCPPSyntaxClassSpecifier*)pcDefinition : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The definition of the class the name's part is: pcTemplate's, for the part
// that names the class template it is of.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPTemplateDefinitions::Definition(CCPPSyntaxNameComponent* pcComponent, CCPPTemplate* pcTemplate)
{
	if (pcTemplate && pcComponent->mbTemplateArguments && (pcTemplate->mpcPrimary->mpcSymbol == pcComponent->mpcSymbol))
	{
		return pcTemplate->mpcDefinition;
	}
	return (pcComponent->mpcSymbol && pcComponent->mpcSymbol->IsClass()) ? pcComponent->mpcSymbol->mpcDeclaration : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the part of a name defined after pcHead is a member class template
// itself, not a partial specialisation of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateDefinitions::NamesPrimary(CCPPSyntaxNameComponent* pcComponent, CCPPSyntaxTemplateDeclaration* pcHead)
{
	CCPPSyntax*	pcNode;

	pcNode = pcComponent->mpcSymbol ? pcComponent->mpcSymbol->mpcDeclaration : NULL;
	while (pcNode && !Head(pcNode))
	{
		pcNode = pcNode->mpcParent;
	}
	return pcNode && mpcInstantiator->NamesPrimary(pcComponent, pcHead, Head(pcNode));
}


//////////////////////////////////////////////////////////////////////////
//
// The template declaration a node is, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPTemplateDefinitions::Head(CCPPSyntax* pcNode)
{
	return (pcNode && (pcNode->GetKind() == CPPS_TemplateDeclaration)) ? (CCPPSyntaxTemplateDeclaration*)pcNode : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A member template's own template declaration, or NULL: outside its class,
// the one more than the class templates its name has.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPTemplateDefinitions::OwnHead(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxTemplateDeclaration*	pcInner;
	CCPPSyntaxTemplateDeclaration*	pcOutermost;
	CCPPSyntax*						pcNode;
	SCPPTemplateForm				sForm;

	for (pcNode = pcDeclarator; pcNode && (pcNode->GetKind() != CPPS_FunctionDefinition) && (pcNode->GetKind() != CPPS_SimpleDeclaration); pcNode = pcNode->mpcParent)
	{
	}
	pcInner = pcNode ? Head(pcNode->mpcParent) : NULL;
	if (!pcInner || !pcDeclarator->GetName()->IsQualifiedByClass())
	{
		return pcInner;
	}
	for (pcOutermost = pcInner; pcOutermost->OuterTemplate(); pcOutermost = pcOutermost->OuterTemplate())
	{
	}
	mpcInstantiator->ClassifyTemplateDeclaration(pcOutermost, &sForm);
	return sForm.bOwn ? sForm.pcDeclaration : NULL;
}

