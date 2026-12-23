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
void CCPPSyntaxName::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	CCPPSyntax::Init(pcTree, pcParent);
	mbGlobal = false;
	macpComponents.Init(NodeArrayMallocator());
	mpcSymbol = NULL;
	mpcLookup = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxName::Kill(void)
{
	macpComponents.Kill();
	CCPPSyntax::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxName::PrettyPrint(CChars* pszDest, int iDepth)
{
	size			i;

	if (mbGlobal)
	{
		pszDest->Append("::");
	}
	for (i = 0; i < macpComponents.NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append("::");
		}
		macpComponents.GetPtr(i)->PrettyPrint(pszDest, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name's component at uiIndex: A<T>::B::f's A<T> is 0.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPSyntaxName::GetComponent(size uiIndex)
{
	return (CCPPSyntaxNameComponent*)macpComponents.GetPtr(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPSyntaxName::GetLast(void)
{
	size	uiNumElements;

	uiNumElements = macpComponents.NumElements();
	if (uiNumElements == 0)
	{
		return NULL;
	}
	return (CCPPSyntaxNameComponent*)macpComponents.GetPtr(uiNumElements - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What the last component is looked up in (N in M::N::f), or NULL if the
// name has no qualifier.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPSyntaxName::GetQualifier(void)
{
	size	uiNumElements;

	uiNumElements = macpComponents.NumElements();
	if (uiNumElements < 2)
	{
		return NULL;
	}
	return (CCPPSyntaxNameComponent*)macpComponents.GetPtr(uiNumElements - 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything qualifies the name, :: alone too.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxName::IsQualified(void)
{
	return mbGlobal || (macpComponents.NumElements() > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name is qualified by anything but a namespace: a class, or
// what the parser couldn't resolve in a template.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxName::IsQualifiedByClass(void)
{
	CCPPSyntaxNameComponent*	pcQualifier;

	pcQualifier = GetQualifier();
	return pcQualifier && !(pcQualifier->mpcSymbol && pcQualifier->mpcSymbol->IsNamespace());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name begins decltype(e)::, the type of e its first qualifier.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxName::IsQualifiedByDecltype(void)
{
	return (macpComponents.NumElements() > 1) && (((CCPPSyntaxNameComponent*)macpComponents.GetPtr(0))->meKind == CPPNC_Decltype);
}


//////////////////////////////////////////////////////////////////////////
//
// True if a qualifier has template arguments: P<char>::Inner.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxName::IsQualifiedByInstance(void)
{
	size	i;

	for (i = 0; i + 1 < macpComponents.NumElements(); i++)
	{
		if (((CCPPSyntaxNameComponent*)macpComponents.GetPtr(i))->mbTemplateArguments)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntaxName::IsSimple(void)
{
	CCPPSyntaxNameComponent*	pcComponent;

	//An unqualified identifier.
	if (mbGlobal || (macpComponents.NumElements() != 1))
	{
		return false;
	}
	pcComponent = GetLast();
	return (pcComponent->meKind == CPPNC_Identifier) && !pcComponent->mbTemplateArguments;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxName::VisitFields(CCPPSyntaxFields* pcFields)
{
	pcFields->Bool(&mbGlobal);
	pcFields->Children(&macpComponents);
	pcFields->Symbol(&mpcSymbol);
	pcFields->UsedScope(&mpcLookup);
}

