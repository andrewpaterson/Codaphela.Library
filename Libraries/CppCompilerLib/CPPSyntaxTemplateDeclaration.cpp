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
#include "CPPSyntaxes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTemplateDeclaration::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntaxDeclaration::Init(pcTree, pcParent);
	mbExtern = false;
	mbInstantiation = false;
	macpParameters.Init(NodeArrayMallocator());
	mpcDeclaration = NULL;
	mpcScope = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTemplateDeclaration::Kill(void)
{
	macpParameters.Kill();
	CCPPSyntaxDeclaration::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTemplateDeclaration::PrettyPrint(CChars* pszDest, int iDepth)
{
	Indent(pszDest, iDepth);
	if (mbExtern)
	{
		pszDest->Append("extern ");
	}
	pszDest->Append("template");
	if (!mbInstantiation)
	{
		pszDest->Append('<');
		PrintList(pszDest, &macpParameters, ", ", iDepth);
		pszDest->Append('>');
	}
	pszDest->AppendNewLine();
	PrintNode(pszDest, mpcDeclaration, iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTemplateDeclaration::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Bool(&mbExtern);
	pcFields->Bool(&mbInstantiation);
	pcFields->Children(&macpParameters);
	pcFields->Child(&mpcDeclaration);
	pcFields->Scope(&mpcScope);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol of a template parameter: a type's (class T, a template for
// one) or a non-type's (int N).
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPSyntaxTemplateDeclaration::ParameterSymbol(size uiParameter)
{
	CCPPSyntax*	pcParameter;

	pcParameter = macpParameters.GetPtr(uiParameter);
	return (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcSymbol : ((CCPPSyntaxParameter*)pcParameter)->mpcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// A template parameter's default argument, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPSyntaxTemplateDeclaration::ParameterDefault(size uiParameter)
{
	CCPPSyntax*	pcParameter;

	pcParameter = macpParameters.GetPtr(uiParameter);
	return (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcDefault : ((CCPPSyntaxParameter*)pcParameter)->mpcDefault;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, or NULL if it was copied from another declaration of the
// template (SetDeclaredDefault), not written in this one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPSyntaxTemplateDeclaration::WrittenDefault(size uiParameter)
{
	CCPPSyntax*	pcParameter;
	bool		bDeclared;

	pcParameter = macpParameters.GetPtr(uiParameter);
	bDeclared = (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mbDeclaredDefault : ((CCPPSyntaxParameter*)pcParameter)->mbDeclaredDefault;
	return bDeclared ? NULL : ParameterDefault(uiParameter);
}


//////////////////////////////////////////////////////////////////////////
//
// Gives a parameter the default argument another declaration of the
// template has.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTemplateDeclaration::SetDeclaredDefault(size uiParameter, CCPPSyntax* pcDefault)
{
	CCPPSyntax*	pcParameter;

	pcParameter = macpParameters.GetPtr(uiParameter);
	if (pcParameter->GetKind() == CPPS_TypeParameter)
	{
		((CCPPSyntaxTypeParameter*)pcParameter)->mpcDefault = (CCPPSyntaxTypeId*)pcDefault;
		((CCPPSyntaxTypeParameter*)pcParameter)->mbDeclaredDefault = true;
		return;
	}
	((CCPPSyntaxParameter*)pcParameter)->mpcDefault = pcDefault;
	((CCPPSyntaxParameter*)pcParameter)->mbDeclaredDefault = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The template<...> written before this one, template<class T> of
// template<class T> template<class U> ..., or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPSyntaxTemplateDeclaration::OuterTemplate(void)
{
	return (mpcParent && (mpcParent->GetKind() == CPPS_TemplateDeclaration)) ? (CCPPSyntaxTemplateDeclaration*)mpcParent : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The template declaration a node is, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTemplateDeclaration* CCPPSyntaxTemplateDeclaration::Of(CCPPSyntax* pcNode)
{
	return (pcNode && (pcNode->GetKind() == CPPS_TemplateDeclaration)) ? (CCPPSyntaxTemplateDeclaration*)pcNode : NULL;
}
