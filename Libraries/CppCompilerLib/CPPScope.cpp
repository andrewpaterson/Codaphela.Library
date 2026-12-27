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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::Init(ECPPScopeKind eKind, CCPPScope* pcParent, CCPPSymbol* pcOwner, CMallocator* pcMalloc)
{
	meKind = eKind;
	mpcParent = pcParent;
	mpcOwner = pcOwner;
	if (pcMalloc)
	{
		mcSymbols.Init(pcMalloc, true);
		mapcBases.Init(pcMalloc);
		mapcUsings.Init(pcMalloc);
		masUsedFunctions.Init(pcMalloc);
	}
	else
	{
		mcSymbols.Init(true);
		mapcBases.Init();
		mapcUsings.Init();
		masUsedFunctions.Init();
	}
	mpcQualifier = NULL;
	mbDependent = false;
	mbControl = false;
	mbInline = false;
	muiDependentBases = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::Kill(void)
{
	mapcUsings.Kill();
	masUsedFunctions.Kill();
	mapcBases.Kill();
	mcSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::Add(CCPPSymbol* pcSymbol)
{
	CCPPSymbol**			ppcExisting;
	SCPPScopeUsedFunction*	psUsed;

	//Later declarations of a name chain after the first, so lookup finds the first.  A header's lazy declarations of
	//the name are parsed first, so they stay before this one.
	ppcExisting = mcSymbols.Get(pcSymbol->mlliName);
	if (ppcExisting && *ppcExisting && !pcSymbol->mpcLazy)
	{
		LoadLazy(pcSymbol->mlliName);
		ppcExisting = mcSymbols.Get(pcSymbol->mlliName);
	}
	if (ppcExisting && *ppcExisting && ((*ppcExisting)->mpcScope != this) && (*ppcExisting)->IsFunction() && pcSymbol->IsFunction() && ((*ppcExisting)->mpcScope->meKind == CPPSC_Namespace))
	{
		//A function declared after using N::F; of its name.  The symbol found so far is N's, whose chain isn't this scope's.
		//The using-declaration's own entry (AddAlias) says which of N's functions are overloads here; one is made only
		//where there is none, for all of them.
		if (!FindUsedFunctions(pcSymbol->mlliName, (*ppcExisting)->mpcScope))
		{
			psUsed = masUsedFunctions.Add();
			psUsed->lliName = pcSymbol->mlliName;
			psUsed->pcNamespace = (*ppcExisting)->mpcScope;
			psUsed->iBefore = -1;
		}
		mcSymbols.Put(pcSymbol->mlliName, &pcSymbol);
	}
	else if (ppcExisting && *ppcExisting)
	{
		pcSymbol->mpcNext = (*ppcExisting)->mpcNext;
		(*ppcExisting)->mpcNext = pcSymbol;
	}
	else
	{
		mcSymbols.Put(pcSymbol->mlliName, &pcSymbol);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The entry that makes the namespace's functions of the name overloads of
// this scope's (a using-declaration's), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPScopeUsedFunction* CCPPScope::FindUsedFunctions(int64 lliName, CCPPScope* pcNamespace)
{
	size	i;

	for (i = 0; i < masUsedFunctions.NumElements(); i++)
	{
		if ((masUsedFunctions.Get(i)->lliName == lliName) && (masUsedFunctions.Get(i)->pcNamespace == pcNamespace))
		{
			return masUsedFunctions.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::AddAlias(int64 lliName, CCPPSymbol* pcSymbol, int iBefore)
{
	//The name finds a symbol declared somewhere else, as a using-declaration does (its first token is iBefore, -1 for
	//none).  The symbol is not changed.  A header's lazy declarations of the name are parsed first.
	CCPPSymbol**			ppcExisting;
	SCPPScopeUsedFunction*	psUsed;

	LoadLazy(lliName);
	ppcExisting = mcSymbols.Get(lliName);
	if (!ppcExisting || !*ppcExisting)
	{
		mcSymbols.Put(lliName, &pcSymbol);
	}
	if (pcSymbol->IsFunction() && pcSymbol->mpcScope && (pcSymbol->mpcScope->meKind == CPPSC_Namespace) && (pcSymbol->mpcScope != this))
	{
		//The namespace's functions declared so far are overloads of those the name has here.  [namespace.udecl] 11
		psUsed = masUsedFunctions.Add();
		psUsed->lliName = lliName;
		psUsed->pcNamespace = pcSymbol->mpcScope;
		psUsed->iBefore = iBefore;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Parses the header declarations of the name that haven't been parsed yet
// (lazy symbols, CCPPParser::LoadLazy).  False if there were none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::LoadLazy(int64 lliName)
{
	CCPPSymbol**	ppcSymbol;
	CCPPSymbol*		pcSymbol;

	ppcSymbol = mcSymbols.Get(lliName);
	if (!ppcSymbol)
	{
		return false;
	}
	for (pcSymbol = *ppcSymbol; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if (pcSymbol->mpcLazy)
		{
			pcSymbol->mpcLoader->LoadLazy(this, lliName);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindHere(int64 lliName)
{
	CCPPSymbol**	ppcSymbol;

	LoadLazy(lliName);
	ppcSymbol = mcSymbols.Get(lliName);
	if (ppcSymbol)
	{
		return *ppcSymbol;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The name's first declaration here (FindHere) without parsing a header's
// lazy declarations of it: what a check made while a declaration is being
// parsed may look at.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindParsed(int64 lliName)
{
	CCPPSymbol**	ppcSymbol;

	ppcSymbol = mcSymbols.Get(lliName);
	return ppcSymbol ? *ppcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindMember(int64 lliName, ECPPLookup eLookup)
{
	return FindMember(lliName, 0, eLookup);
}


//////////////////////////////////////////////////////////////////////////
//
// What a lookup of eLookup's kind sees of the declarations of a name in
// this scope, the first of them pcFirst: NULL if none is of the kind.  A
// class or enum is hidden by a variable, function or enumerator of the name
// declared in the scope too, before or after it.  pcFirst may be what the
// name finds here though declared elsewhere (a using-declaration's, a class's
// injected name, an unscoped enumerator in the scope its enum is in): the
// declarations after it are its scope's, which aren't this one's.
// [basic.scope.hiding] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::Pick(CCPPSymbol* pcFirst, ECPPLookup eLookup)
{
	CCPPSymbol*	pcSymbol;

	if (!pcFirst)
	{
		return NULL;
	}
	if (eLookup == CPPL_Ordinary)
	{
		if ((pcFirst->mpcScope != this) || ((pcFirst->meKind != CPPSK_Class) && (pcFirst->meKind != CPPSK_Enum)))
		{
			return pcFirst;
		}
		for (pcSymbol = pcFirst->mpcNext; pcSymbol; pcSymbol = pcSymbol->mpcNext)
		{
			if ((pcSymbol->mpcScope == this) && (pcSymbol->IsFunction() || (pcSymbol->meKind == CPPSK_Variable) || (pcSymbol->meKind == CPPSK_Field) || (pcSymbol->meKind == CPPSK_Enumerator) || (pcSymbol->meKind == CPPSK_VariableTemplate)))
			{
				return pcSymbol;
			}
		}
		return pcFirst;
	}

	for (pcSymbol = pcFirst; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if ((pcSymbol != pcFirst) && (pcSymbol->mpcScope != this))
		{
			continue;
		}
		if ((eLookup == CPPL_Namespace) ? pcSymbol->IsNamespace() : (pcSymbol->IsType() || pcSymbol->IsNamespace()))
		{
			return pcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindMember(int64 lliName, int iDepth, ECPPLookup eLookup)
{
	CCPPSymbol*	pcSymbol;
	size		i;

	//The scope, then the base classes of a class or the namespaces nominated by using directives.  [class.member.lookup] [namespace.udir]
	if (iDepth > MAX_LOOKUP_DEPTH)
	{
		return NULL;
	}

	pcSymbol = Pick(FindHere(lliName), eLookup);
	if (pcSymbol)
	{
		return pcSymbol;
	}

	for (i = 0; i < mapcBases.NumElements(); i++)
	{
		if (IsDependentBase(i))
		{
			continue;
		}
		pcSymbol = mapcBases.GetPtr(i)->FindMember(lliName, iDepth + 1, eLookup);
		if (pcSymbol)
		{
			return pcSymbol;
		}
	}

	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		pcSymbol = mapcUsings.GetPtr(i)->FindMember(lliName, iDepth + 1, eLookup);
		if (pcSymbol)
		{
			return pcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Unqualified name lookup: this scope and then the enclosing ones, each's
// own names (FindDeclared), and at each namespace the names of what
// using-directives nominate there (FindNominated): a using-directive's
// names count as declared in the nearest namespace that encloses both it
// and the namespace it nominates, so in B::g() { using namespace A; ... }
// B's names hide A's.  [basic.lookup.unqual] [namespace.udir] 2
//
// A member defined outside its class (mpcQualifier) is in three scopes: its
// class's and the classes that is in (FindInClasses), then the definition's
// own template parameters, then the namespaces its class is in, and last
// those the definition is in.  So in template<class C> void N::B<C>::f(C)
// { ... } a member C of B hides the template parameter, which hides N::C.
// [temp.local] 7 and 8
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::Find(int64 lliName, ECPPLookup eLookup)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcNamespace;
	CCPPSymbol*	pcSymbol;

	pcNamespace = NULL;
	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		if (pcNamespace && (pcScope->meKind != CPPSC_Template))
		{
			//The definition's template parameters have been searched: its class's namespaces are next.
			pcSymbol = pcNamespace->Find(lliName, eLookup);
			if (pcSymbol)
			{
				return pcSymbol;
			}
			pcNamespace = NULL;
		}
		pcSymbol = pcScope->FindDeclared(lliName, 0, eLookup);
		if (!pcSymbol && (pcScope->meKind == CPPSC_Namespace))
		{
			pcSymbol = FindNominated(lliName, pcScope, NULL, eLookup);
		}
		if (pcSymbol)
		{
			return pcSymbol;
		}
		if (pcScope->mpcQualifier)
		{
			pcSymbol = pcScope->mpcQualifier->FindInClasses(lliName, eLookup, &pcNamespace);
			if (pcSymbol)
			{
				return pcSymbol;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Unqualified lookup from the class a definition outside it is qualified
// by: the class's own names and those of the classes it is in, each's
// qualifier as well (a member class defined outside its class).  Not the
// template parameters of the templates they are: the definition names its
// own, and the class's names for them mean nothing in it.  *ppcNamespace is
// the namespace the classes are in (the qualifier itself, if it is one),
// which isn't searched.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindInClasses(int64 lliName, ECPPLookup eLookup, CCPPScope** ppcNamespace)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcNamespace;
	CCPPSymbol*	pcSymbol;

	pcNamespace = NULL;
	for (pcScope = this; pcScope && (pcScope->meKind != CPPSC_Namespace); pcScope = pcScope->mpcParent)
	{
		if (pcScope->meKind == CPPSC_Template)
		{
			continue;
		}
		pcSymbol = pcScope->FindDeclared(lliName, 0, eLookup);
		if (pcSymbol)
		{
			return pcSymbol;
		}
		if (pcScope->mpcQualifier && !pcNamespace)
		{
			pcSymbol = pcScope->mpcQualifier->FindInClasses(lliName, eLookup, &pcNamespace);
			if (pcSymbol)
			{
				return pcSymbol;
			}
		}
	}
	//The namespace of the class a member class is defined outside of is inside the one that definition is in.
	*ppcNamespace = pcNamespace ? pcNamespace : pcScope;
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope's own names: declared here, in its base classes, or in the
// anonymous unions in it (whose members are its own).  Not what
// using-directives nominate.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindDeclared(int64 lliName, int iDepth, ECPPLookup eLookup)
{
	CCPPSymbol*	pcSymbol;
	CCPPScope*	pcUsing;
	size		i;

	if (iDepth > MAX_LOOKUP_DEPTH)
	{
		return NULL;
	}
	pcSymbol = Pick(FindHere(lliName), eLookup);
	for (i = 0; !pcSymbol && (i < mapcBases.NumElements()); i++)
	{
		if (!IsDependentBase(i))
		{
			pcSymbol = mapcBases.GetPtr(i)->FindMember(lliName, iDepth + 1, eLookup);
		}
	}
	for (i = 0; !pcSymbol && (i < mapcUsings.NumElements()); i++)
	{
		pcUsing = mapcUsings.GetPtr(i);
		if (pcUsing->meKind != CPPSC_Namespace)
		{
			pcSymbol = pcUsing->FindDeclared(lliName, iDepth + 1, eLookup);
		}
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The name in a namespace nominated where pcLevel is the nearest namespace
// enclosing the using-directive and what it nominates: by a directive (or
// as an unnamed or inline namespace) of this scope or of one it is in, up
// to pcLevel.  The first found, or with papcFound all of them, gathered
// there.  [namespace.udir] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPScope::FindNominated(int64 lliName, CCPPScope* pcLevel, CArrayCPPSymbols* papcFound, ECPPLookup eLookup)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcUsing;
	CCPPSymbol*	pcSymbol;
	size		i;

	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		for (i = 0; i < pcScope->mapcUsings.NumElements(); i++)
		{
			pcUsing = pcScope->mapcUsings.GetPtr(i);
			if ((pcUsing->meKind == CPPSC_Namespace) && (pcScope->NominationLevel(pcUsing) == pcLevel))
			{
				pcSymbol = pcUsing->FindMember(lliName, eLookup);
				if (pcSymbol && !papcFound)
				{
					return pcSymbol;
				}
				if (pcSymbol)
				{
					papcFound->Add(pcSymbol);
				}
			}
		}
		if (pcScope == pcLevel)
		{
			break;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether unqualified lookup of the name from here, at the scope it finds
// it in, finds two things that aren't the same: two using-directives' x, or
// an unnamed namespace's x beside the x of the namespace it is in.  A
// function's overloads are one name.  [namespace.udir] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsAmbiguous(int64 lliName)
{
	CArrayCPPSymbols	apcFound;
	CCPPScope*			pcScope;
	CCPPSymbol*			pcDeclared;
	bool				bAmbiguous;

	apcFound.Init();
	bAmbiguous = false;
	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		pcDeclared = pcScope->FindDeclared(lliName, 0);
		if (pcDeclared)
		{
			apcFound.Add(pcDeclared);
		}
		if (pcScope->meKind == CPPSC_Namespace)
		{
			FindNominated(lliName, pcScope, &apcFound);
		}
		if ((apcFound.NumElements() > 0) || pcScope->mpcQualifier)
		{
			break;
		}
	}
	bAmbiguous = AreDifferent(&apcFound);
	apcFound.Kill();
	return bAmbiguous;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether qualified lookup of the name in this namespace finds two things
// that aren't the same: none of its own, and different ones in what its
// using-directives nominate.  [namespace.qual] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsAmbiguousMember(int64 lliName)
{
	CArrayCPPSymbols	apcFound;
	CCPPSymbol*			pcSymbol;
	size				i;
	bool				bAmbiguous;

	if ((meKind != CPPSC_Namespace) || FindHere(lliName))
	{
		return false;
	}
	apcFound.Init();
	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		pcSymbol = mapcUsings.GetPtr(i)->FindMember(lliName);
		if (pcSymbol)
		{
			apcFound.Add(pcSymbol);
		}
	}
	bAmbiguous = AreDifferent(&apcFound);
	apcFound.Kill();
	return bAmbiguous;
}


//////////////////////////////////////////////////////////////////////////
//
// True if what a lookup found is more than one thing: different symbols,
// not all functions.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::AreDifferent(CArrayCPPSymbols* papcFound)
{
	CCPPSymbol*	pcFirst;
	CCPPSymbol*	pcOther;
	size		i;

	if (papcFound->NumElements() < 2)
	{
		return false;
	}
	pcFirst = papcFound->GetPtr(0);
	for (i = 1; i < papcFound->NumElements(); i++)
	{
		pcOther = papcFound->GetPtr(i);
		if ((pcOther != pcFirst) && !(pcOther->IsFunction() && pcFirst->IsFunction()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest namespace that encloses both this scope and pcNominated.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::NominationLevel(CCPPScope* pcNominated)
{
	CCPPScope*	pcScope;

	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		if ((pcScope->meKind == CPPSC_Namespace) && pcScope->Encloses(pcNominated))
		{
			return pcScope;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope of the class a member function is of, from the function's own
// scope: the class its name is qualified by where it is defined outside
// it, or the class it is defined in.  NULL for a function of no class.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::GetMemberFunctionClass(void)
{
	CCPPScope*	pcEnclosing;

	if (mpcQualifier)
	{
		return mpcQualifier;
	}
	pcEnclosing = mpcParent ? mpcParent->GetDeclarationScope() : NULL;
	return (pcEnclosing && (pcEnclosing->meKind == CPPSC_Class)) ? pcEnclosing : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::GetDeclarationScope(void)
{
	CCPPScope*	pcScope;

	//Names declared by a template declaration go in the scope enclosing the template parameters.
	for (pcScope = this; pcScope && (pcScope->meKind == CPPSC_Template); pcScope = pcScope->mpcParent)
	{
	}
	return pcScope;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::GetEnclosingNamespace(void)
{
	CCPPScope*	pcScope;

	for (pcScope = this; pcScope && (pcScope->meKind != CPPSC_Namespace); pcScope = pcScope->mpcParent)
	{
	}
	return pcScope;
}


//////////////////////////////////////////////////////////////////////////
//
// A namespace without a name.  The global scope has no owner either, but
// has no parent.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsUnnamedNamespace(void) const
{
	return (meKind == CPPSC_Namespace) && mpcParent && !mpcOwner;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNamespace, one of this namespace's usings, is an inline or the
// unnamed namespace directly in it, whose members are looked for as its own
// are; a using-directive's, wherever it is, only if there are none of those.
// [namespace.qual] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsInlineSet(CCPPScope* pcNamespace)
{
	return (pcNamespace->mpcParent == this) && (pcNamespace->mbInline || pcNamespace->IsUnnamedNamespace());
}


//////////////////////////////////////////////////////////////////////////
//
// The namespace without a name directly in this one, or NULL.  It is always
// among the usings, as its members are visible here.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::FindUnnamedNamespace(void)
{
	CCPPScope*	pcUsing;
	size		i;

	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		pcUsing = mapcUsings.GetPtr(i);
		if (pcUsing->IsUnnamedNamespace() && (pcUsing->mpcParent == this))
		{
			return pcUsing;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is declared here is the unit's own, as it is in any scope
// inside a namespace without a name.  [basic.link] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsInUnnamedNamespace(void)
{
	CCPPScope*	pcScope;

	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		if (pcScope->IsUnnamedNamespace())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcScope is this scope or inside it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::Encloses(CCPPScope* pcScope)
{
	for (; pcScope; pcScope = pcScope->mpcParent)
	{
		if (pcScope == this)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// If the name is a function declared in this scope, or named here by a using
// declaration, adds the namespace its overloads are in: the scope's own, and
// those of using-declarations limited to what they named (AddAlias).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::AddOverloadScope(int64 lliName, CCPPOverloadScopes* pcNamespaces)
{
	CCPPSymbol*				pcSymbol;
	SCPPScopeUsedFunction*	psUsed;
	size					ui;

	for (pcSymbol = FindHere(lliName); pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if (pcSymbol->IsFunction())
		{
			if ((pcSymbol->mpcScope == this) || (pcSymbol->mpcScope->meKind != CPPSC_Namespace))
			{
				pcNamespaces->Add(pcSymbol->mpcScope->GetEnclosingNamespace());
			}
			for (ui = 0; ui < masUsedFunctions.NumElements(); ui++)
			{
				psUsed = masUsedFunctions.Get(ui);
				if (psUsed->lliName == lliName)
				{
					pcNamespaces->AddBefore(psUsed->pcNamespace, psUsed->iBefore);
				}
			}
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the namespaces this scope's using directives nominate, and those
// they nominate.
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::AddNominated(CArrayScopes* papcNominated)
{
	size	i;

	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		mapcUsings.GetPtr(i)->AddNamespace(papcNominated);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This namespace, which a using directive nominates, and what its own do.
// [namespace.udir] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::AddNamespace(CArrayScopes* papcNominated)
{
	if (papcNominated->Find(this) == ARRAY_ELEMENT_NOT_FOUND)
	{
		papcNominated->Add(this);
		AddNominated(papcNominated);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unqualified lookup of a function: outwards, stopping at the first scope
// that has the name, which hides the others.  What a using directive nominates
// counts as declared in the nearest namespace enclosing both, so it can be
// hidden by a name in the namespace that has the directive.  [namespace.udir] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::GatherUnqualified(int64 lliName, CArrayScopes* papcNominated, CCPPOverloadScopes* pcNamespaces)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcNominated;
	size		i;
	bool		bFound;

	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		pcScope->AddNominated(papcNominated);
		bFound = pcScope->AddOverloadScope(lliName, pcNamespaces);
		if (pcScope->meKind == CPPSC_Namespace)
		{
			for (i = 0; i < papcNominated->NumElements(); i++)
			{
				pcNominated = papcNominated->GetPtr(i);
				if (pcScope->Encloses(pcNominated))
				{
					bFound |= pcNominated->AddOverloadScope(lliName, pcNamespaces);
				}
			}
		}
		if (bFound)
		{
			return true;
		}
		if (pcScope->mpcQualifier && pcScope->mpcQualifier->GatherUnqualified(lliName, papcNominated, pcNamespaces))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Qualified lookup of a function in a namespace: its own, with those of the
// inline and unnamed namespaces directly in it, and only if it has none those
// of what its using directives nominate.  [namespace.qual] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::GatherQualified(int64 lliName, CCPPOverloadScopes* pcNamespaces, int iDepth)
{
	CCPPScope*	pcUsing;
	size		i;
	bool		bFound;

	if (iDepth > MAX_LOOKUP_DEPTH)
	{
		return false;
	}
	bFound = AddOverloadScope(lliName, pcNamespaces);
	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		pcUsing = mapcUsings.GetPtr(i);
		if (IsInlineSet(pcUsing))
		{
			bFound |= pcUsing->GatherQualified(lliName, pcNamespaces, iDepth + 1);
		}
	}
	if (bFound)
	{
		return true;
	}
	for (i = 0; i < mapcUsings.NumElements(); i++)
	{
		bFound |= mapcUsings.GetPtr(i)->GatherQualified(lliName, pcNamespaces, iDepth + 1);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces whose functions of the name a call looked up from this
// scope can choose between.
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::GatherOverloadScopes(int64 lliName, bool bQualified, CCPPOverloadScopes* pcNamespaces)
{
	CArrayScopes	apcNominated;

	if (bQualified)
	{
		GatherQualified(lliName, pcNamespaces, 0);
		return;
	}
	apcNominated.Init();
	GatherUnqualified(lliName, &apcNominated, pcNamespaces);
	apcNominated.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The base mapcBases has at uiBase depends on a template parameter.
//
//////////////////////////////////////////////////////////////////////////
void CCPPScope::SetDependentBase(size uiBase)
{
	if (uiBase < 32)
	{
		muiDependentBases |= (uint32)1 << uiBase;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsDependentBase(size uiBase) const
{
	return (uiBase < 32) && ((muiDependentBases >> uiBase) & 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class is a member of a class template, or of a class in one,
// and so is a different class in each instance of it.  (template<> begins no
// template.)  [temp.dep.type] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsInClassTemplate(void)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcTemplate;

	pcScope = (mpcParent && (mpcParent->meKind == CPPSC_Template)) ? mpcParent->mpcParent : mpcParent;
	while (pcScope && (pcScope->meKind == CPPSC_Class))
	{
		pcTemplate = pcScope->mpcParent;
		if (pcTemplate && (pcTemplate->meKind == CPPSC_Template))
		{
			if (pcTemplate->mcSymbols.NumElements() > 0)
			{
				return true;
			}
			pcTemplate = pcTemplate->mpcParent;
		}
		pcScope = pcTemplate;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPScope::IsDependent(void)
{
	CCPPScope*	pcScope;

	for (pcScope = this; pcScope; pcScope = pcScope->mpcParent)
	{
		if (pcScope->mbDependent || (pcScope->meKind == CPPSC_Template))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The namespace the scope is in (or is), and NULL for the global one.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPScope::GetNamespace(void)
{
	CCPPScope*	pcNamespace;

	pcNamespace = GetEnclosingNamespace();
	return (pcNamespace && pcNamespace->mpcParent) ? pcNamespace : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::Init(void)
{
	mapcScopes.Init();
	mapcClasses.Init();
	maiBefore.Init();
	miClassFirst = -1;
	miClassLast = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::Kill(void)
{
	maiBefore.Kill();
	mapcClasses.Kill();
	mapcScopes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All of the scope's functions of the name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::Add(CCPPScope* pcScope)
{
	size	i;

	for (i = 0; i < mapcScopes.NumElements(); i++)
	{
		if (mapcScopes.GetPtr(i) == pcScope)
		{
			maiBefore.SetValue(i, -1);
			return;
		}
	}
	mapcScopes.Add(pcScope);
	maiBefore.Add(-1);
}


//////////////////////////////////////////////////////////////////////////
//
// The scope's functions of the name declared before the token iBefore
// (all of them for -1), unless more of them are already.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::AddBefore(CCPPScope* pcScope, int iBefore)
{
	size	i;
	int		iHas;

	if (iBefore == -1)
	{
		Add(pcScope);
		return;
	}
	for (i = 0; i < mapcScopes.NumElements(); i++)
	{
		if (mapcScopes.GetPtr(i) == pcScope)
		{
			iHas = maiBefore.GetValue(i);
			if ((iHas != -1) && (iHas < iBefore))
			{
				maiBefore.SetValue(i, iBefore);
			}
			return;
		}
	}
	mapcScopes.Add(pcScope);
	maiBefore.Add(iBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// Each scope's functions of the name only as far as those declared before
// the token iBefore.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::LimitTo(int iBefore, int iClassFirst, int iClassLast)
{
	size	i;
	int		iHas;

	miClassFirst = iClassFirst;
	miClassLast = iClassLast;
	for (i = 0; i < mapcScopes.NumElements(); i++)
	{
		iHas = maiBefore.GetValue(i);
		if ((iHas == -1) || (iHas > iBefore))
		{
			maiBefore.SetValue(i, iBefore);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class one of the call's arguments is associated with.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::AddClass(CCPPClass* pcClass)
{
	if (!HasClass(pcClass))
	{
		mapcClasses.Add(pcClass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::AddClassesOf(CCPPOverloadScopes* pcOther)
{
	size	i;

	for (i = 0; i < pcOther->mapcClasses.NumElements(); i++)
	{
		AddClass(pcOther->mapcClasses.GetPtr(i));
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloadScopes::HasClass(CCPPClass* pcClass)
{
	return mapcClasses.Find(pcClass) != ARRAY_ELEMENT_NOT_FOUND;
}



//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPOverloadScopes::NumElements(void) const
{
	return mapcScopes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPOverloadScopes::GetPtr(size i)
{
	return mapcScopes.GetPtr(i);
}


//////////////////////////////////////////////////////////////////////////
//
// The scope as another (its namespace, as functions have them), keeping
// its limit.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloadScopes::SetPtr(size i, CCPPScope* pcScope)
{
	mapcScopes.SetPtr(i, pcScope);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloadScopes::Has(CCPPScope* pcScope)
{
	return mapcScopes.Find(pcScope) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function of the name in pcNamespace, declared at the token
// iToken (-1 if that isn't known), can be chosen.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloadScopes::Takes(CCPPScope* pcNamespace, int iToken)
{
	size	i;

	for (i = 0; i < mapcScopes.NumElements(); i++)
	{
		if ((mapcScopes.GetPtr(i) == pcNamespace) && TakesAt(i, iToken))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the scope at i takes a function declared at the token iToken: one
// before its limit, or a friend in the class the use is in, which is
// complete there.  [class.mem] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloadScopes::TakesAt(size i, int iToken)
{
	int	iBefore;

	iBefore = maiBefore.GetValue(i);
	return (iBefore == -1) || (iToken == -1) || (iToken < iBefore) || ((iToken >= miClassFirst) && (iToken <= miClassLast));
}
