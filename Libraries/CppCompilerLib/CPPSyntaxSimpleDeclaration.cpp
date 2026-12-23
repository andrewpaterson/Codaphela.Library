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
void CCPPSyntaxSimpleDeclaration::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntaxDeclaration::Init(pcTree, pcParent);
	mpcSpecifiers = NULL;
	macpDeclarators.Init(NodeArrayMallocator());
	mbNoSemicolon = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxSimpleDeclaration::Kill(void)
{
	macpDeclarators.Kill();
	CCPPSyntaxDeclaration::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxSimpleDeclaration::PrettyPrint(CChars* pszDest, int iDepth)
{
	Indent(pszDest, iDepth);
	PrintNode(pszDest, mpcSpecifiers, iDepth);
	if (mpcSpecifiers && (mpcSpecifiers->macpSpecifiers.NumElements() > 0) && (macpDeclarators.NumElements() > 0))
	{
		pszDest->Append(' ');
	}
	PrintList(pszDest, &macpDeclarators, ", ", iDepth);
	if (!mbNoSemicolon)
	{
		pszDest->Append(";\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxSimpleDeclaration::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Child(&mpcSpecifiers);
	pcFields->Children(&macpDeclarators);
	pcFields->Bool(&mbNoSemicolon);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is of a variable that it doesn't define: extern int x;, but
// not extern int x = 1;.  [basic.def] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxSimpleDeclaration::IsExternVariable(void)
{
	CCPPSyntax*	pcInit;

	pcInit = (macpDeclarators.NumElements() > 0) ? macpDeclarators.GetPtr(0) : NULL;
	return mpcSpecifiers && (mpcSpecifiers->muiFlags & CPPDS_EXTERN) && pcInit && (pcInit->GetKind() == CPPS_InitDeclarator) && !((CCPPSyntaxInitDeclarator*)pcInit)->mpcInitializer;
}


//////////////////////////////////////////////////////////////////////////
//
// The simple declaration a node is, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxSimpleDeclaration* CCPPSyntaxSimpleDeclaration::Of(CCPPSyntax* pcNode)
{
	return (pcNode && (pcNode->GetKind() == CPPS_SimpleDeclaration)) ? (CCPPSyntaxSimpleDeclaration*)pcNode : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The typedef that gives pcType, a class or an enum without a name, one: the
// first declared with it whose type is pcType itself (typedef struct { ... }
// Name, *Pointer;).  NULL if there is none.  [dcl.typedef] 9
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPSyntaxSimpleDeclaration::NamingTypedef(CCPPSyntaxTypeSpecifier* pcType)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxDeclarator*			pcDeclarator;
	size							i;

	pcDeclaration = pcType->mpcParent ? Of(pcType->mpcParent->mpcParent) : NULL;
	if (!pcDeclaration || !pcDeclaration->mpcSpecifiers || !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_TYPEDEF))
	{
		return NULL;
	}
	for (i = 0; i < pcDeclaration->macpDeclarators.NumElements(); i++)
	{
		pcInit = (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(i);
		pcDeclarator = pcInit->mpcDeclarator;
		if (pcInit->mpcSymbol && pcDeclarator && (pcDeclarator->NumPointers() == 0) && !pcDeclarator->mpcNested && (pcDeclarator->macpSuffixes.NumElements() == 0))
		{
			return pcInit->mpcSymbol;
		}
	}
	return NULL;
}
