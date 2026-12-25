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
#include <string.h>
#include "CPPUnit.h"
#include "CPPAccess.h"
#include "CPPSyntaxEnums.h"


//A member's access as a member of a class: the declared ones (ECPPAccess), and what a private member of a base is in
//the classes derived from it.  CPPA_None is not a member of the class at all.  They are in order: a smaller one lets
//more name the member.
#define CPPA_INACCESSIBLE	(CPPA_Private + 1)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPAccess::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mbClassAlone = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A function chosen for a call, an operator or a construction: an error
// (and false) if it is a member that may not be named at pcNode.  A
// function the compiler wrote, or inherited, has no declaration and is
// public.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::CheckFunction(CCPPFunction* pcFunction, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	return !pcFunction || !pcFunction->mpcClass || Check(pcFunction->mpcDeclarator, pcNaming, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function the compiler writes for pcFrom (its copy constructor,
// say) may call pcFunction, a member of the class of one of pcFrom's
// parts, for that part: it is public, or pcFrom is in its class or is a
// friend of it, or it is protected and the part is a base (bBase): a
// protected member of a base is reached for the base part of an object of
// the class, not for a field that is an object of the base.  Says nothing,
// and is asked of pcFrom alone, whatever function is being written.
// [class.access] 4, [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::ClassReaches(CCPPFunction* pcFunction, CCPPClass* pcFrom, bool bBase)
{
	CCPPSyntaxClassSpecifier*	pcDeclaring;
	int							iDeclared;
	bool						bReaches;

	if (!pcFunction->mpcDeclarator || !pcFrom->mpcSpecifier)
	{
		return true;
	}
	iDeclared = DeclaredAccess(pcFunction->mpcDeclarator, &pcDeclaring);
	if ((iDeclared == CPPA_None) || (iDeclared == CPPA_Public) || !pcDeclaring || (bBase && (iDeclared == CPPA_Protected)))
	{
		return true;
	}
	mbClassAlone = true;
	bReaches = IsInClass(pcDeclaring, pcFunction->mpcClass, pcFrom->mpcSpecifier);
	mbClassAlone = false;
	return bReaches;
}


//////////////////////////////////////////////////////////////////////////
//
// A field, a static member, an enumerator or a type, by its symbol.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::CheckSymbol(CCPPSymbol* pcSymbol, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	CCPPScope*	pcScope;

	//Most names are no class's: their scopes say so at once.  An enumerator's class is the one its enum is in.
	pcScope = pcSymbol ? pcSymbol->mpcScope : NULL;
	if (pcScope && (pcScope->meKind == CPPSC_Enum))
	{
		pcScope = pcScope->mpcParent;
	}
	return !pcScope || (pcScope->meKind != CPPSC_Class) || Check(pcSymbol->mpcDeclaration, pcNaming, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// What pcDeclaration declares, named at pcNode as a member of pcNaming:
// an error (and false) if it may not be.  What isn't a member of a class
// may always be named.  With no naming class, or one the member isn't
// reached from, it is named as a member of the class that declares it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::Check(CCPPSyntax* pcDeclaration, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	CCPPSyntaxClassSpecifier*		pcDeclaring;
	CCPPSyntaxSimpleDeclaration*	pcSpecifiers;
	CCPPSyntax*						pcUsing;
	int								iDeclared;
	bool							bAccessible;
	size							i;

	iDeclared = DeclaredAccess(pcDeclaration, &pcDeclaring);
	if (iDeclared == CPPA_None)
	{
		return true;
	}

	//A using-declaration of the member in the class it is named in (or a class between) gives it its own access.
	pcUsing = pcNaming ? FindUsingDeclaration(pcNaming, pcDeclaration, pcDeclaring) : NULL;
	if (pcUsing)
	{
		iDeclared = DeclaredAccess(pcUsing, &pcDeclaring);
	}

	//A::I A::x, y; names A's I for each of what it declares, and y may not.  [class.access] 6
	pcSpecifiers = SpecifiersDeclaration(pcNode);
	if (pcSpecifiers && (pcSpecifiers->macpDeclarators.NumElements() > 0))
	{
		bAccessible = true;
		for (i = 0; bAccessible && (i < pcSpecifiers->macpDeclarators.NumElements()); i++)
		{
			bAccessible = IsNamedAccessible(pcNaming, pcDeclaring, iDeclared, pcSpecifiers->macpDeclarators.GetPtr(i));
		}
	}
	else
	{
		bAccessible = IsNamedAccessible(pcNaming, pcDeclaring, iDeclared, pcNode);
	}
	if (bAccessible)
	{
		return true;
	}
	if (iDeclared == CPPA_Public)
	{
		return Refused(pcNode, "The member is in a base class that can't be reached from here");
	}
	return Refused(pcNode, (iDeclared == CPPA_Private) ? "The member is private" : "The member is protected");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member that pcDeclaring declares with iDeclared's access may
// be named at pcNode as a member of pcNaming, or as pcDeclaring's where
// there is no naming class or the member isn't reached from it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsNamedAccessible(CCPPClass* pcNaming, CCPPSyntaxClassSpecifier* pcDeclaring, int iDeclared, CCPPSyntax* pcNode)
{
	if (pcNaming && pcNaming->mpcSpecifier && (AccessAs(pcNaming, pcDeclaring, iDeclared) != CPPA_None))
	{
		return IsAccessible(pcNaming, pcDeclaring, iDeclared, pcNode);
	}
	return IsAllowed(iDeclared, pcDeclaring, InstanceOf(pcNaming, pcDeclaring), pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration whose specifiers pcNode is in (the A::I of A::I A::x,
// y;), NULL if it is in none: in a declarator, a function's definition, a
// statement, or a class the specifiers define.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxSimpleDeclaration* CCPPAccess::SpecifiersDeclaration(CCPPSyntax* pcNode)
{
	CCPPSyntax*	pcParent;

	for (pcParent = pcNode; pcParent; pcParent = pcParent->mpcParent)
	{
		switch (pcParent->GetKind())
		{
		case CPPS_SimpleDeclaration:
			return (CCPPSyntaxSimpleDeclaration*)pcParent;
		case CPPS_InitDeclarator:
		case CPPS_FunctionDefinition:
		case CPPS_CompoundStatement:
		case CPPS_ClassSpecifier:
			return NULL;
		default:
			break;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarator of a function's definition, or of one of the declarators
// of a declaration.  NULL for any other syntax.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CCPPAccess::DeclaratorOf(CCPPSyntax* pcDeclaration)
{
	if (pcDeclaration->GetKind() == CPPS_InitDeclarator)
	{
		return ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
	}
	if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		return ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcDeclarator;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every field of the class is public: one of what makes it an
// aggregate, which a list in braces fills field by field.  [dcl.init.aggr] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::HasOnlyPublicFields(CCPPClass* pcClass)
{
	CCPPSyntaxClassSpecifier*	pcDeclaring;
	SCPPField*					psField;
	size						i;

	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		if (psField->pcSymbol && psField->pcSymbol->mpcDeclaration && (DeclaredAccess(psField->pcSymbol->mpcDeclaration, &pcDeclaring) > CPPA_Public))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pcClass may be used as its base pcBase at pcNode (a pointer or
// a reference to the one made one to the other): an error (and false) if
// not.  The base is reached where a public member of it could be named as
// a member of the class.  [class.access.base] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::CheckBase(CCPPClass* pcClass, CCPPClass* pcBase, CCPPSyntax* pcNode)
{
	if ((pcClass == pcBase) || !pcClass->mpcSpecifier || !pcBase->mpcSpecifier)
	{
		return true;
	}
	return IsAccessible(pcClass, pcBase->mpcSpecifier, CPPA_Public, pcNode) || Refused(pcNode, "The base class is private or protected: it can't be reached from here");
}


//////////////////////////////////////////////////////////////////////////
//
// The access a declaration gives what it declares, and the class it is a
// member of (*ppcClass): CPPA_None if it isn't a class's member.  The
// member is the declaration, or what it is in, among the class's members;
// its access is the last access specifier before it, or the class's own.
// What is declared in a function's body or parameters is no member.
//
//////////////////////////////////////////////////////////////////////////
int CCPPAccess::DeclaredAccess(CCPPSyntax* pcDeclaration, CCPPSyntaxClassSpecifier** ppcClass)
{
	CCPPSyntax*					pcMember;
	CCPPSyntax*					pcOther;
	CCPPSyntaxClassSpecifier*	pcClass;
	int							iAccess;
	size						i;

	*ppcClass = NULL;
	for (pcMember = pcDeclaration; pcMember && pcMember->mpcParent && (pcMember->mpcParent->GetKind() != CPPS_ClassSpecifier); pcMember = pcMember->mpcParent)
	{
		if ((pcMember->GetKind() == CPPS_CompoundStatement) || (pcMember->GetKind() == CPPS_Parameter))
		{
			return CPPA_None;
		}
	}
	if (!pcMember || !pcMember->mpcParent)
	{
		return CPPA_None;
	}

	pcClass = (CCPPSyntaxClassSpecifier*)pcMember->mpcParent;
	iAccess = (pcClass->meKey == CT_class) ? CPPA_Private : CPPA_Public;
	for (i = 0; i < pcClass->macpMembers.NumElements(); i++)
	{
		pcOther = pcClass->macpMembers.GetPtr(i);
		if (pcOther == pcMember)
		{
			*ppcClass = pcClass;
			return iAccess;
		}
		if (pcOther->GetKind() == CPPS_AccessSpecifier)
		{
			iAccess = ((CCPPSyntaxAccessSpecifier*)pcOther)->meAccess;
		}
	}

	//A base of the class, or an attribute: not one of its members.
	return CPPA_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of the member pcDeclaration declares: a function or a variable
// by its declarator, or a class, an enum, an enumerator or an alias.  -1 if
// it has none.
//
//////////////////////////////////////////////////////////////////////////
int64 CCPPAccess::MemberName(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxName*			pcName;
	CCPPSymbol*				pcSymbol;

	pcDeclarator = NULL;
	pcName = NULL;
	pcSymbol = NULL;
	switch (pcDeclaration->GetKind())
	{
	case CPPS_Declarator:
		pcDeclarator = (CCPPSyntaxDeclarator*)pcDeclaration;
		break;
	case CPPS_InitDeclarator:
		pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
		break;
	case CPPS_ClassSpecifier:
		pcSymbol = ((CCPPSyntaxClassSpecifier*)pcDeclaration)->mpcSymbol;
		break;
	case CPPS_ElaboratedTypeSpecifier:
		pcName = ((CCPPSyntaxElaboratedTypeSpecifier*)pcDeclaration)->mpcName;
		break;
	case CPPS_EnumSpecifier:
		pcSymbol = ((CCPPSyntaxEnumSpecifier*)pcDeclaration)->mpcSymbol;
		break;
	case CPPS_Enumerator:
		pcSymbol = ((CCPPSyntaxEnumerator*)pcDeclaration)->mpcSymbol;
		break;
	case CPPS_AliasDeclaration:
		pcSymbol = ((CCPPSyntaxAliasDeclaration*)pcDeclaration)->mpcSymbol;
		break;
	default:
		break;
	}
	if (pcSymbol)
	{
		return pcSymbol->mlliName;
	}
	pcName = pcDeclarator ? pcDeclarator->GetName() : pcName;
	return (pcName && pcName->GetLast()) ? mpcUnit->GetComponentName(pcName->GetLast()) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The using-declaration of the member pcDeclaration declares, in pcClass or
// in a base of it on the way to pcDeclaring (the member's class), nearest
// first, or NULL: struct D : B { public: using B::p; } makes B's protected p
// public in D.  [namespace.udecl] 19
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPAccess::FindUsingDeclaration(CCPPClass* pcClass, CCPPSyntax* pcDeclaration, CCPPSyntaxClassSpecifier* pcDeclaring)
{
	CCPPSyntaxName*		pcName;
	CCPPSyntax*			pcMember;
	CCPPSyntax*			pcFound;
	int64				lliName;
	size				i;

	if (!pcClass->mpcSpecifier || (pcClass->mpcSpecifier == pcDeclaring))
	{
		return NULL;
	}
	lliName = MemberName(pcDeclaration);
	if (lliName == -1)
	{
		return NULL;
	}
	for (i = 0; i < pcClass->mpcSpecifier->macpMembers.NumElements(); i++)
	{
		pcMember = pcClass->mpcSpecifier->macpMembers.GetPtr(i);
		pcName = (pcMember->GetKind() == CPPS_UsingDeclaration) ? ((CCPPSyntaxUsingDeclaration*)pcMember)->mpcName : NULL;
		if (pcName && pcName->GetLast() && (mpcUnit->GetComponentName(pcName->GetLast()) == lliName))
		{
			return pcMember;
		}
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		pcFound = FindUsingDeclaration(pcClass->macBases.Get(i)->pcClass, pcDeclaration, pcDeclaring);
		if (pcFound)
		{
			return pcFound;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a member of pcDeclaring, declared iDeclared, is as a member of
// pcClass: itself in the class that declares it; through a base, what it
// is in the base made no more open than the base (a public member through
// a private base is private), and a base's private member is inaccessible.
// The most open of the ways there.  CPPA_None if pcDeclaring is neither
// the class nor a base of it.  [class.access.base] 1
//
//////////////////////////////////////////////////////////////////////////
int CCPPAccess::AccessAs(CCPPClass* pcClass, CCPPSyntaxClassSpecifier* pcDeclaring, int iDeclared)
{
	SCPPBase*	psBase;
	int			iAccess;
	int			iBest;
	size		i;

	if (pcClass->mpcSpecifier == pcDeclaring)
	{
		return iDeclared;
	}
	iBest = CPPA_None;
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		iAccess = AccessAs(psBase->pcClass, pcDeclaring, iDeclared);
		if (iAccess == CPPA_None)
		{
			continue;
		}
		if (iAccess >= CPPA_Private)
		{
			iAccess = CPPA_INACCESSIBLE;
		}
		else if (psBase->eAccess > iAccess)
		{
			iAccess = psBase->eAccess;
		}
		if ((iBest == CPPA_None) || (iAccess < iBest))
		{
			iBest = iAccess;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member may be named at pcNode as a member of pcClass: by
// what it is as a member of the class, or as a member of a base of the
// class that the use may reach (a public base; any base for the class's
// own members and friends; a protected one for those of classes derived
// from it).  [class.access.base] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsAccessible(CCPPClass* pcClass, CCPPSyntaxClassSpecifier* pcDeclaring, int iDeclared, CCPPSyntax* pcNode)
{
	SCPPBase*	psBase;
	int			iAccess;
	bool		bReached;
	size		i;

	iAccess = AccessAs(pcClass, pcDeclaring, iDeclared);
	if (iAccess == CPPA_None)
	{
		return false;
	}
	if ((iAccess != CPPA_INACCESSIBLE) && IsAllowed(iAccess, pcClass->mpcSpecifier, pcClass, pcNode))
	{
		return true;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		bReached = (psBase->eAccess == CPPA_Public) || IsInClass(pcClass->mpcSpecifier, pcClass, pcNode) || ((psBase->eAccess == CPPA_Protected) && IsInDerivedFrom(pcClass->mpcSpecifier, pcNode));
		if (bReached && IsAccessible(psBase->pcClass, pcDeclaring, iDeclared, pcNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member that is iAccess as a member of pcClass (pcInstance's
// definition, where the instance is known) may be named at pcNode.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsAllowed(int iAccess, CCPPSyntaxClassSpecifier* pcClass, CCPPClass* pcInstance, CCPPSyntax* pcNode)
{
	switch (iAccess)
	{
	case CPPA_Public:
		return true;
	case CPPA_Protected:
		return IsInClass(pcClass, pcInstance, pcNode) || IsInDerivedFrom(pcClass, pcNode);
	case CPPA_Private:
		return IsInClass(pcClass, pcInstance, pcNode);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in a member or a friend of the class: the one pcClass
// defines, or its instance pcInstance, NULL where it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsInClass(CCPPSyntaxClassSpecifier* pcClass, CCPPClass* pcInstance, CCPPSyntax* pcNode)
{
	return !pcClass || IsInMemberOf(pcClass->mpcSymbol, pcNode) || IsInFriendOf(pcClass, pcInstance, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in a member of the class whose symbol is pcClass: it
// is written in the class's definition (a member's body or initialiser,
// or a class nested in it, whose members are the class's too), or in the
// definition outside it of a member of the class or of a class in it (its
// type and parameters as well as its body or initialiser), or the function
// being written is such a member.  [class.access] 6, [class.access.nest]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsInMemberOf(CCPPSymbol* pcClass, CCPPSyntax* pcNode)
{
	CCPPSyntax*	pcParent;
	CCPPClass*	pcFunctionClass;

	if (!pcClass)
	{
		return false;
	}
	for (pcParent = pcNode; pcParent; pcParent = pcParent->mpcParent)
	{
		if ((pcParent->GetKind() == CPPS_ClassSpecifier) && IsNestedIn(((CCPPSyntaxClassSpecifier*)pcParent)->mpcSymbol, pcClass))
		{
			return true;
		}
		//int C::s = Seed(); a static member's definition is in its class's scope, its initialiser too.  [class.access] 7
		if (IsNestedIn(QualifyingClass(DeclaratorOf(pcParent)), pcClass))
		{
			return true;
		}
	}
	pcFunctionClass = mbClassAlone ? NULL : FunctionClass(pcNode);
	for (pcParent = pcFunctionClass ? pcFunctionClass->mpcSpecifier : NULL; pcParent; pcParent = pcParent->mpcParent)
	{
		if ((pcParent->GetKind() == CPPS_ClassSpecifier) && (((CCPPSyntaxClassSpecifier*)pcParent)->mpcSymbol == pcClass))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol of the class that qualifies the name pcDeclarator declares:
// C's for int C::f().  NULL if no class does.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPAccess::QualifyingClass(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxName*	pcName;
	CCPPSymbol*		pcSymbol;

	pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
	pcSymbol = (pcName && pcName->IsQualifiedByClass()) ? pcName->GetQualifier()->mpcSymbol : NULL;
	if (pcSymbol && (pcSymbol->meKind == CPPSK_Typedef))
	{
		//typedef A TA; int TA::f() { }: A's f.
		return pcSymbol->mpcMembers ? pcSymbol->mpcMembers->mpcOwner : NULL;
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class whose symbol is pcNested is pcClass, or is a member of
// it however deep, wherever it is defined (class A::B { };).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsNestedIn(CCPPSymbol* pcNested, CCPPSymbol* pcClass)
{
	CCPPScope*	pcScope;

	while (pcNested && (pcNested != pcClass))
	{
		pcScope = pcNested->mpcScope ? pcNested->mpcScope->GetDeclarationScope() : NULL;
		pcNested = (pcScope && (pcScope->meKind == CPPSC_Class)) ? pcScope->mpcOwner : NULL;
	}
	return pcNested != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in a friend of the class: the function being written,
// or the one pcNode is in the declaration of, is one a friend declaration
// among the class's members names, or pcNode is in a member of a class one
// names.  A friend function is known by its name alone, so every function
// of the name is the class's friend: more than the language allows.
// [class.friend]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsInFriendOf(CCPPSyntaxClassSpecifier* pcClass, CCPPClass* pcInstance, CCPPSyntax* pcNode)
{
	CCPPSyntax*						pcMember;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxTypeSpecifier*		pcType;
	CCPPSyntaxName*					pcName;
	size							i;
	size							j;

	for (i = 0; i < pcClass->macpMembers.NumElements(); i++)
	{
		pcMember = pcClass->macpMembers.GetPtr(i);
		while (pcMember && (pcMember->GetKind() == CPPS_TemplateDeclaration))
		{
			pcMember = ((CCPPSyntaxTemplateDeclaration*)pcMember)->mpcDeclaration;
		}
		if (pcMember && (pcMember->GetKind() == CPPS_FunctionDefinition))
		{
			pcDefinition = (CCPPSyntaxFunctionDefinition*)pcMember;
			if (pcDefinition->mpcSpecifiers && (pcDefinition->mpcSpecifiers->muiFlags & CPPDS_FRIEND) && IsFriendFunction(pcDefinition->mpcDeclarator, pcInstance, pcNode))
			{
				return true;
			}
		}
		if (!pcMember || (pcMember->GetKind() != CPPS_SimpleDeclaration))
		{
			continue;
		}
		pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcMember;
		if (!pcDeclaration->mpcSpecifiers || !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_FRIEND))
		{
			continue;
		}
		for (j = 0; j < pcDeclaration->macpDeclarators.NumElements(); j++)
		{
			if ((pcDeclaration->macpDeclarators.GetPtr(j)->GetKind() == CPPS_InitDeclarator) && IsFriendFunction(((CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(j))->mpcDeclarator, pcInstance, pcNode))
			{
				return true;
			}
		}

		//friend class X; and friend X;
		pcType = pcDeclaration->mpcSpecifiers->mpcType;
		pcName = NULL;
		if (pcType && (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier))
		{
			pcName = ((CCPPSyntaxElaboratedTypeSpecifier*)pcType)->mpcName;
		}
		else if (pcType && (pcType->GetKind() == CPPS_NamedTypeSpecifier))
		{
			pcName = ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName;
		}
		if (pcName && IsInMemberOf(pcName->mpcSymbol, pcNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in the declaration, outside any function's body, of a
// function that has the name pcFriend, a friend declaration's declarator,
// declares: its return type or a parameter's type, A::I h(A::I p).  A
// function declared in a body names them as the function whose body it is.
// [class.access] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsFriendDeclaration(CCPPSyntaxDeclarator* pcFriend, CCPPSyntax* pcNode)
{
	CCPPSyntax*				pcParent;
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxDeclarator*	pcFunction;

	pcFunction = NULL;
	for (pcParent = pcNode; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_CompoundStatement)
		{
			return false;
		}
		pcDeclarator = DeclaratorOf(pcParent);
		if (!pcFunction && pcDeclarator && pcDeclarator->GetName() && pcDeclarator->IsFunction())
		{
			pcFunction = pcDeclarator;
		}
	}
	return pcFunction && (mpcUnit->GetFunctionName(pcFunction->GetName()->GetLast()) == mpcUnit->GetFunctionName(pcFriend->GetName()->GetLast()));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function being written has the name a friend declaration's
// declarator declares.  friend int Only<int>(int) is one specialisation of
// the template: the function must be the instance for those arguments, which
// in a class template, friend int F<T>(T), are those of the class's instance
// pcInstance: where that isn't known, no function is.  [temp.friend] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsFriendFunction(CCPPSyntaxDeclarator* pcDeclarator, CCPPClass* pcInstance, CCPPSyntax* pcNode)
{
	CCPPFunction*				pcFunction;
	CCPPTemplate*				pcTemplate;
	SCPPSubstitution*			psSubstitution;
	CCPPSyntaxNameComponent*	pcComponent;
	CChars*						pszFunction;
	CChars						szArguments;
	int64						lliName;
	int64						lliFunction;
	bool						bSame;

	psSubstitution = Substitution(pcNode);
	pcFunction = (mbClassAlone || psSubstitution) ? NULL : mpcUnit->GetClosures()->OuterFunction();
	pcTemplate = psSubstitution ? psSubstitution->pcTemplate : (pcFunction ? pcFunction->mpcTemplate : NULL);
	if (!pcDeclarator || !pcDeclarator->GetName())
	{
		return false;
	}
	if (!psSubstitution && IsFriendDeclaration(pcDeclarator, pcNode))
	{
		return true;
	}
	if (!pcFunction && !pcTemplate)
	{
		return false;
	}
	pcComponent = pcDeclarator->GetName()->GetLast();
	lliName = mpcUnit->GetFunctionName(pcComponent);
	lliFunction = pcFunction ? pcFunction->mlliName : ((pcTemplate->mpcSymbol && !pcTemplate->mbMemberTemplate) ? pcTemplate->mpcSymbol->mlliName : pcTemplate->mlliName);
	if ((lliName == -1) || (lliName != lliFunction))
	{
		return false;
	}
	if (!pcComponent->mbTemplateArguments || (pcComponent->macpTemplateArguments.NumElements() == 0) || !pcTemplate || !pcTemplate->mpcDeclaration)
	{
		return true;
	}
	pszFunction = pcFunction ? &pcFunction->mszArguments : psSubstitution->pszArguments;
	if (!pszFunction)
	{
		return true;
	}
	szArguments.Init();
	mpcUnit->GetContext()->EnterBindings(pcInstance ? pcInstance->mpcBindings : NULL);
	mpcDiagnostics->BeginQuiet();
	bSame = mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, &pcComponent->macpTemplateArguments, NULL, &szArguments, pcDeclarator, NULL) && szArguments.Equals(pszFunction);
	mpcDiagnostics->EndQuiet();
	mpcUnit->GetContext()->LeaveBindings();
	szArguments.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// A using-declaration in a class (pcUsing) naming a member of a base
// (pcSymbol): the member isn't private there, but where the class is that
// base's friend.  An error (and false) if it is.  [namespace.udecl] 17
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::CheckUsing(CCPPSymbol* pcSymbol, CCPPSyntax* pcUsing)
{
	CCPPSyntaxClassSpecifier*	pcDeclaring;

	if (!pcSymbol || (DeclaredAccess(pcSymbol->mpcDeclaration, &pcDeclaring) != CPPA_Private) || IsInClass(pcDeclaring, NULL, pcUsing))
	{
		return true;
	}
	return mpcDiagnostics->ReportOnce(pcUsing, "The using-declaration names a base's private member, which the class can't reach");
}


//////////////////////////////////////////////////////////////////////////
//
// A member reached through an object of pcObjectClass (o.m, p->m), or
// named for a pointer to member (&C::m, C being pcObjectClass), which
// CheckSymbol allowed: if it is a base's protected member that isn't
// static, the object is of the class whose member or friend pcNode is in,
// or of one derived from it (IsThroughDerived).  An error (and false) if
// not.  [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::CheckProtectedObject(CCPPSyntax* pcDeclaration, CCPPClass* pcObjectClass, CCPPSyntax* pcNode)
{
	CCPPSyntaxClassSpecifier*	pcDeclaring;
	CCPPSyntax*					pcUsing;

	if (!pcDeclaration || !pcObjectClass || (DeclaredAccess(pcDeclaration, &pcDeclaring) != CPPA_Protected))
	{
		return true;
	}
	pcUsing = FindUsingDeclaration(pcObjectClass, pcDeclaration, pcDeclaring);
	if ((pcUsing && (DeclaredAccess(pcUsing, &pcDeclaring) == CPPA_Public)) || IsThroughDerived(pcDeclaration, pcDeclaring, pcObjectClass, pcNode))
	{
		return true;
	}
	return Refused(pcNode, "The member is protected: a class derived from its class reaches it only through an object of its own class (or one derived from it)");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a protected member that isn't static, of pcDeclaring, may be
// reached through an object of pcNaming at pcNode: in pcDeclaring's own
// members and friends it may, and in pcNaming's (the object is of their
// class); in a member or friend of another class derived from pcDeclaring,
// only through that class or one derived from it.  A constructor or
// destructor, a static member, a type and an enumerator may be reached
// through any.  [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsThroughDerived(CCPPSyntax* pcDeclaration, CCPPSyntaxClassSpecifier* pcDeclaring, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntax*					pcParent;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CArrayCPPClasses*			papcClasses;
	CCPPClass*					pcDerived;
	CCPPClass*					pcIn;
	size						i;
	bool						bFriend;

	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator))
	{
		pcDeclaration = ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
	}
	if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_Declarator) || IsInClass(pcDeclaring, InstanceOf(pcNaming, pcDeclaring), pcNode) || (pcNaming->mpcSpecifier && IsInClass(pcNaming->mpcSpecifier, pcNaming, pcNode)))
	{
		return true;
	}
	pcDeclarator = (CCPPSyntaxDeclarator*)pcDeclaration;
	pcName = pcDeclarator->GetName();
	pcComponent = pcName ? pcName->GetLast() : NULL;
	if (!pcComponent || (pcComponent->meKind == CPPNC_Destructor) || (pcDeclaring->mpcSymbol && (pcComponent->meKind == CPPNC_Identifier) && (mpcUnit->GetComponentName(pcComponent) == pcDeclaring->mpcSymbol->mlliName)))
	{
		return true;
	}
	pcParent = pcDeclarator->mpcParent;
	if (pcParent && (pcParent->GetKind() == CPPS_InitDeclarator))
	{
		pcParent = pcParent->mpcParent;
	}
	pcSpecifiers = NULL;
	if (pcParent && (pcParent->GetKind() == CPPS_SimpleDeclaration))
	{
		pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcParent)->mpcSpecifiers;
	}
	else if (pcParent && (pcParent->GetKind() == CPPS_FunctionDefinition))
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcParent)->mpcSpecifiers;
	}
	if (pcSpecifiers && (pcSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_TYPEDEF | CPPDS_FRIEND)))
	{
		return true;
	}
	pcIn = FunctionClass(pcNode);
	pcIn = (pcIn && pcIn->mpcSpecifier) ? pcIn : NULL;
	if (pcIn && ((pcNaming == pcIn) || HasBase(pcNaming, pcIn->mpcSpecifier)))
	{
		return true;
	}

	//In a friend of a class derived from pcDeclaring, through that class or one derived from it.
	bFriend = false;
	papcClasses = mpcUnit->GetClasses()->GetClassList();
	for (i = 0; i < papcClasses->NumElements(); i++)
	{
		pcDerived = papcClasses->GetPtr(i);
		if ((pcDerived != pcIn) && pcDerived->mpcSpecifier && HasBase(pcDerived, pcDeclaring) && IsInFriendOf(pcDerived->mpcSpecifier, pcDerived, pcNode))
		{
			if ((pcNaming == pcDerived) || HasBase(pcNaming, pcDerived->mpcSpecifier))
			{
				return true;
			}
			bFriend = true;
		}
	}
	return !pcIn && !bFriend;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in a member or a friend of a class derived from the
// class: they may name the class's protected members.  The function being
// written is most often such a class's member; if not, each class of the
// unit derived from the class is asked whether pcNode is in a member or a
// friend of it.  [class.access.base] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsInDerivedFrom(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntax* pcNode)
{
	CCPPClass*			pcFunctionClass;
	CArrayCPPClasses*	papcClasses;
	CCPPClass*			pcDerived;
	size				i;

	pcFunctionClass = FunctionClass(pcNode);
	if (pcFunctionClass && HasBase(pcFunctionClass, pcClass))
	{
		return true;
	}
	papcClasses = mpcUnit->GetClasses()->GetClassList();
	for (i = 0; i < papcClasses->NumElements(); i++)
	{
		pcDerived = papcClasses->GetPtr(i);
		if (pcDerived->mpcSpecifier && HasBase(pcDerived, pcClass) && IsInClass(pcDerived->mpcSpecifier, pcDerived, pcNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcBase is the definition of a base of pcClass, however far up.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::HasBase(CCPPClass* pcClass, CCPPSyntaxClassSpecifier* pcBase)
{
	size	i;

	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if ((pcClass->macBases.Get(i)->pcClass->mpcSpecifier == pcBase) || HasBase(pcClass->macBases.Get(i)->pcClass, pcBase))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pcClass, or the base of it however far up, that pcDefinition defines: which
// instance of a class template it is.  NULL if it is neither.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPAccess::InstanceOf(CCPPClass* pcClass, CCPPSyntaxClassSpecifier* pcDefinition)
{
	CCPPClass*	pcInstance;
	size		i;

	if (!pcClass || (pcClass->mpcSpecifier == pcDefinition))
	{
		return pcClass;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		pcInstance = InstanceOf(pcClass->macBases.Get(i)->pcClass, pcDefinition);
		if (pcInstance)
		{
			return pcInstance;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class of the function that names something at pcNode, NULL if it is
// no member: of the function being written, or of the template whose
// arguments are being put into its declaration, whatever calls it.
// [class.access] 6, [temp.deduct] 8
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPAccess::FunctionClass(CCPPSyntax* pcNode)
{
	SCPPSubstitution*	psSubstitution;
	CCPPFunction*		pcFunction;

	psSubstitution = Substitution(pcNode);
	if (psSubstitution)
	{
		return psSubstitution->pcTemplate ? psSubstitution->pcTemplate->mpcClass : NULL;
	}
	pcFunction = mpcUnit->GetClosures()->OuterFunction();
	return pcFunction ? pcFunction->mpcClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The template whose arguments are being put into the declaration pcNode is
// in, or into one that names the alias template pcNode is in; else NULL, as
// it is in a function's body.
//
//////////////////////////////////////////////////////////////////////////
SCPPSubstitution* CCPPAccess::Substitution(CCPPSyntax* pcNode)
{
	SCPPSubstitution*	psSubstitution;
	CCPPSyntax*			pcParent;

	psSubstitution = mpcUnit->GetContext()->GetSubstitution();
	for (pcParent = psSubstitution ? pcNode : NULL; pcParent && (pcParent->GetKind() != CPPS_CompoundStatement); pcParent = pcParent->mpcParent)
	{
		if ((pcParent == psSubstitution->pcDeclaration) || (pcParent->GetKind() == CPPS_AliasDeclaration))
		{
			return psSubstitution;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in a template's declaration whose arguments are being
// put into it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::IsSubstituted(CCPPSyntax* pcNode)
{
	return Substitution(pcNode) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What is named at pcNode may not be named there.  In a template's
// declaration its arguments are being put into, the template can't take
// them; elsewhere it is an error whatever is being tried.  Always false.
// [temp.deduct] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPAccess::Refused(CCPPSyntax* pcNode, const char* szMessage)
{
	return Substitution(pcNode) ? mpcDiagnostics->Error(pcNode, szMessage) : mpcDiagnostics->ReportOnce(pcNode, szMessage);
}

