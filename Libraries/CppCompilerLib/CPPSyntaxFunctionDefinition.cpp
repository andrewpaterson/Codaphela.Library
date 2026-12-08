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
void CCPPSyntaxFunctionDefinition::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntaxDeclaration::Init(pcTree, pcParent);
	mpcSpecifiers = NULL;
	mpcDeclarator = NULL;
	macpMemberInitializers.Init(NodeArrayMallocator());
	mpcBody = NULL;
	meBody = CPPFB_Body;
	miBodyStart = -1;
	miBodyEnd = -1;
	mpcScope = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxFunctionDefinition::Kill(void)
{
	macpMemberInitializers.Kill();
	CCPPSyntaxDeclaration::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxFunctionDefinition::PrettyPrint(CChars* pszDest, int iDepth)
{
	bool	bFunctionTry;

	Indent(pszDest, iDepth);
	if (mpcSpecifiers && (mpcSpecifiers->macpSpecifiers.NumElements() > 0))
	{
		mpcSpecifiers->PrettyPrint(pszDest, iDepth);
		pszDest->Append(' ');
	}
	PrintNode(pszDest, mpcDeclarator, iDepth);
	bFunctionTry = (meBody == CPPFB_Body) && mpcBody && (mpcBody->GetKind() == CPPS_TryStatement);
	if (bFunctionTry)
	{
		//A function-try-block's try comes before the member initializers.
		pszDest->AppendNewLine();
		Indent(pszDest, iDepth);
		pszDest->Append("try");
	}
	if (macpMemberInitializers.NumElements() > 0)
	{
		pszDest->Append(" : ");
		PrintList(pszDest, &macpMemberInitializers, ", ", iDepth);
	}

	if (meBody == CPPFB_Default)
	{
		pszDest->Append(" = default;\n");
	}
	else if (meBody == CPPFB_Delete)
	{
		pszDest->Append(" = delete;\n");
	}
	else if (meBody == CPPFB_Skipped)
	{
		pszDest->AppendNewLine();
		Indent(pszDest, iDepth);
		AppendTokens(pszDest, miBodyStart, miBodyEnd);
		pszDest->AppendNewLine();
	}
	else if (bFunctionTry)
	{
		pszDest->AppendNewLine();
		((CCPPSyntaxTryStatement*)mpcBody)->PrintBlocks(pszDest, iDepth);
	}
	else
	{
		pszDest->AppendNewLine();
		PrintNode(pszDest, mpcBody, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxFunctionDefinition::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Child(&mpcSpecifiers);
	pcFields->Child(&mpcDeclarator);
	pcFields->Children(&macpMemberInitializers);
	pcFields->Child(&mpcBody);
	pcFields->Enum(&meBody);
	pcFields->Token(&miBodyStart);
	pcFields->Token(&miBodyEnd);
	pcFields->UsedScope(&mpcScope);
}

