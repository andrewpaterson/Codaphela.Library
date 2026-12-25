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
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxNameComponent::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntax::Init(pcTree, pcParent);
	meKind = CPPNC_Identifier;
	mbTemplateKeyword = false;
	miName = -1;
	mbTemplateArguments = false;
	macpTemplateArguments.Init(NodeArrayMallocator());
	mpcType = NULL;
	mpcSymbol = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxNameComponent::Kill(void)
{
	macpTemplateArguments.Kill();
	CCPPSyntax::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxNameComponent::PrettyPrint(CChars* pszDest, int iDepth)
{
	if (mbTemplateKeyword)
	{
		pszDest->Append("template ");
	}
	if (meKind == CPPNC_Destructor)
	{
		pszDest->Append('~');
	}

	if (meKind == CPPNC_Operator)
	{
		pszDest->Append("operator ");
		AppendTokens(pszDest, miName, GetOperatorEnd());
		PrintArguments(pszDest, iDepth);
		return;
	}
	if (meKind == CPPNC_Literal)
	{
		pszDest->Append("operator ");
		AppendTokens(pszDest, miFirstToken + 1, GetOperatorEnd());
		PrintArguments(pszDest, iDepth);
		return;
	}
	if (meKind == CPPNC_Conversion)
	{
		pszDest->Append("operator ");
		PrintNode(pszDest, mpcType, iDepth);
		return;
	}
	if (meKind == CPPNC_Decltype)
	{
		PrintNode(pszDest, mpcType, iDepth);
		return;
	}

	AppendToken(pszDest, miName);
	PrintArguments(pszDest, iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments it is written with, if it is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxNameComponent::PrintArguments(CChars* pszDest, int iDepth)
{
	if (mbTemplateArguments)
	{
		pszDest->Append('<');
		PrintList(pszDest, &macpTemplateArguments, ", ", iDepth);
		pszDest->Append('>');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last token of an operator's or a literal operator's name, before any
// template arguments: the ) of operator(), the ] of operator new[].
//
//////////////////////////////////////////////////////////////////////////
int CCPPSyntaxNameComponent::GetOperatorEnd(void)
{
	CCPPTokeniser*	pcTokeniser;
	int				iEnd;

	if (!mbTemplateArguments)
	{
		return miLastToken;
	}
	pcTokeniser = mpcTree->GetTokeniser();
	//The '<' is the first token after the name that is one: operator< <int> is the only name with one of its own.
	for (iEnd = miName; (iEnd < miLastToken) && !pcTokeniser->Get(iEnd + 1)->Is(CT_LessThan); iEnd++)
	{
	}
	return iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxNameComponent::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Enum(&meKind);
	pcFields->Bool(&mbTemplateKeyword);
	pcFields->Token(&miName);
	pcFields->Bool(&mbTemplateArguments);
	pcFields->Children(&macpTemplateArguments);
	pcFields->Child(&mpcType);
	pcFields->Symbol(&mpcSymbol);
}

