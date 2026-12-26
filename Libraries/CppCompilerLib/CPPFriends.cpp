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
#include "CPPUnit.h"
#include "CPPFriends.h"
#include "CPPSignature.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether it is a member of a class (or of what a template's parameter
// names) that is the friend.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPFriend::IsMember(void) const
{
	return pcDeclarator->GetName()->IsQualifiedByClass();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether template arguments are written after its name, F<int> or F<>.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPFriend::HasArguments(void) const
{
	return pcDeclarator->GetName()->GetLast()->mbTemplateArguments;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what it declares may be one instance of a function template: it
// has template arguments, or its name is qualified.  A name alone is of a
// function that isn't a template.  [temp.friend] 1
//
//////////////////////////////////////////////////////////////////////////
bool SCPPFriend::MayNameInstance(void) const
{
	return !pcHead && (HasArguments() || pcDeclarator->GetName()->IsQualified());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcContext = pcUnit->GetContext();
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpsCompared = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function that names something at pcNode is the one that
// pcClass's friend declaration (pcSpecifiers and pcDeclarator) names: the
// template whose arguments are being put into its declaration
// (psSubstitution), else the function pcNode is in the declaration of or,
// if bFunction, the one being written.  pcInstance is the class's
// instance; where it isn't known (NULL) any instance's friend will do.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsFriend(CCPPSyntaxClassSpecifier* pcClass, CCPPClass* pcInstance, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, SCPPSubstitution* psSubstitution, bool bFunction)
{
	SCPPFriend				sFriend;
	CCPPSyntaxDeclarator*	pcDeclared;
	CCPPFunction*			pcFunction;
	CArrayCPPClasses*		papcClasses;
	size					i;

	if (!InitFriend(&sFriend, pcClass, pcSpecifiers, pcDeclarator))
	{
		return false;
	}
	pcDeclared = psSubstitution ? NULL : DeclaredAround(pcNode);
	pcFunction = (psSubstitution || !bFunction) ? NULL : mpcUnit->GetClosures()->OuterFunction();
	if (!HasName(&sFriend, pcDeclared, pcFunction, psSubstitution))
	{
		return false;
	}
	sFriend.pcInstance = pcInstance;
	if (IsInstanceFriend(&sFriend, pcDeclared, pcFunction, psSubstitution))
	{
		return true;
	}
	papcClasses = mpcUnit->GetClasses()->GetClassList();
	for (i = 0; !pcInstance && (i < papcClasses->NumElements()); i++)
	{
		sFriend.pcInstance = papcClasses->GetPtr(i);
		if ((sFriend.pcInstance->mpcSpecifier == pcClass) && sFriend.pcInstance->mpcBindings && IsInstanceFriend(&sFriend, pcDeclared, pcFunction, psSubstitution))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a friend template defined in a class (CCPPTemplate::mpcFriendOf)
// is pcTemplate, which its namespace declares or another class defines.
// [temp.over.link] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsSameTemplate(CCPPTemplate* pcFriend, CCPPTemplate* pcTemplate)
{
	SCPPFriend	sFriend;
	bool		bSame;

	if ((pcFriend->mpcNamespace != pcTemplate->mpcNamespace) || !InitFriend(&sFriend, pcFriend->mpcFriendOf->mpcSpecifier, pcFriend->FunctionSpecifiers(), pcFriend->FunctionDeclarator()))
	{
		return false;
	}
	sFriend.pcInstance = pcFriend->mpcFriendOf->mpcBindings ? pcFriend->mpcFriendOf : NULL;
	sFriend.bDefined = true;
	mpcUnit->GetDiagnostics()->BeginSilent();
	bSame = NamesTemplate(&sFriend, pcTemplate, NULL);
	mpcUnit->GetDiagnostics()->EndSilent();
	return bSame;
}



//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is in one of two declarations being compared, outside any
// body: that it may be named there is what is being worked out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsCompared(CCPPSyntax* pcNode)
{
	SCPPComparedDeclarations*	psCompared;
	CCPPSyntax*					pcParent;

	for (pcParent = mpsCompared ? pcNode : NULL; pcParent && (pcParent->GetKind() != CPPS_CompoundStatement) && (pcParent->GetKind() != CPPS_MemberInitializer); pcParent = pcParent->mpcParent)
	{
		//noinspection ListByHand: a chain through the comparisons under way, each on the stack of the function making it: an array would allocate for each.
		for (psCompared = mpsCompared; psCompared; psCompared = psCompared->psPrevious)
		{
			if ((pcParent == psCompared->pcFriend) || (pcParent == psCompared->pcOther))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The friend a declaration in pcClass declares, but for which instance of
// the class it is in.  False if it declares no function.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::InitFriend(SCPPFriend* psFriend, CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxTemplateDeclaration*	pcInner;
	CCPPSyntax*						pcDeclaration;

	if (!pcDeclarator || !pcDeclarator->GetName())
	{
		return false;
	}
	pcDeclaration = DeclarationOf(pcDeclarator);
	pcInner = pcDeclaration ? CCPPSyntaxTemplateDeclaration::Of(pcDeclaration->mpcParent) : NULL;
	psFriend->pcSpecifiers = pcSpecifiers;
	psFriend->pcDeclarator = pcDeclarator;
	psFriend->lliName = mpcUnit->GetFunctionName(pcDeclarator->GetName()->GetLast());
	psFriend->pcHead = mpcUnit->GetTemplateDefinitions()->OwnHead(pcDeclarator);
	psFriend->pcClassHead = (pcInner && (pcInner == psFriend->pcHead)) ? pcInner->OuterTemplate() : pcInner;
	psFriend->pcClass = pcClass;
	psFriend->pcInstance = NULL;
	psFriend->bDefined = false;
	return psFriend->lliName != -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of the functions IsFriend asks of has the friend's name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::HasName(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared, CCPPFunction* pcFunction, SCPPSubstitution* psSubstitution)
{
	CCPPTemplate*	pcTemplate;

	if (psSubstitution)
	{
		pcTemplate = psSubstitution->pcTemplate;
		return pcTemplate && pcTemplate->IsFunction() && (mpcUnit->GetFunctionName(pcTemplate->FunctionDeclarator()->GetName()->GetLast()) == psFriend->lliName);
	}
	if (pcDeclared && (mpcUnit->GetFunctionName(pcDeclared->GetName()->GetLast()) == psFriend->lliName))
	{
		return true;
	}
	for (; pcFunction; pcFunction = FunctionAround(pcFunction))
	{
		if (pcFunction->mlliName == psFriend->lliName)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// IsFriend, of the friend one instance of the class declares.  A local
// class's members may name what the function it is in may.  [class.local] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsInstanceFriend(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared, CCPPFunction* pcFunction, SCPPSubstitution* psSubstitution)
{
	if (psSubstitution)
	{
		return psSubstitution->pcTemplate && NamesInstance(psFriend, psSubstitution->pcTemplate, psSubstitution->pszArguments, NULL);
	}
	if (pcDeclared && NamesDeclared(psFriend, pcDeclared))
	{
		return true;
	}
	for (; pcFunction; pcFunction = FunctionAround(pcFunction))
	{
		if (NamesFunction(psFriend, pcFunction))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The function that the class pcFunction is a member of is local to, or
// that a lambda is in whose operator() it is.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFriends::FunctionAround(CCPPFunction* pcFunction)
{
	CCPPClass*	pcClass;

	for (pcClass = pcFunction->mpcClass; pcClass; pcClass = pcClass->mpcEnclosing)
	{
		if (pcClass->mpsLambda)
		{
			return pcClass->mpsLambda->pcEnclosing;
		}
		if (pcClass->mpcLocalFunction)
		{
			return pcClass->mpcLocalFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration or definition pcDeclarator is in, NULL if it is in none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPFriends::DeclarationOf(CCPPSyntax* pcDeclarator)
{
	while (pcDeclarator && (pcDeclarator->GetKind() != CPPS_FunctionDefinition) && (pcDeclarator->GetKind() != CPPS_SimpleDeclaration))
	{
		pcDeclarator = pcDeclarator->mpcParent;
	}
	return pcDeclarator;
}


//////////////////////////////////////////////////////////////////////////
//
// The specifiers of the declaration pcDeclarator is in.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclSpecifiers* CCPPFriends::SpecifiersOf(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntax*	pcDeclaration;

	pcDeclaration = DeclarationOf(pcDeclarator);
	if (!pcDeclaration)
	{
		return NULL;
	}
	return (pcDeclaration->GetKind() == CPPS_FunctionDefinition) ? ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcSpecifiers : ((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSpecifiers;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarator of the function pcNode is in the declaration of, outside
// any function's body: in its return type or a parameter's type, A::I
// h(A::I p).  NULL if it is in none, and in a body or a constructor's
// member initialiser: the function whose body it is names what is there,
// and what a function declared there does.  [class.access] 6
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CCPPFriends::DeclaredAround(CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxDeclarator*	pcFunction;

	pcFunction = NULL;
	for (; pcNode; pcNode = pcNode->mpcParent)
	{
		if ((pcNode->GetKind() == CPPS_CompoundStatement) || (pcNode->GetKind() == CPPS_MemberInitializer))
		{
			return NULL;
		}
		pcDeclarator = NULL;
		if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcNode)->mpcDeclarator;
		}
		else if (pcNode->GetKind() == CPPS_FunctionDefinition)
		{
			pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcNode)->mpcDeclarator;
		}
		if (!pcFunction && pcDeclarator && pcDeclarator->GetName() && pcDeclarator->IsFunction())
		{
			pcFunction = pcDeclarator;
		}
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Begins comparing a friend with pcOther's declaration (NULL for a
// function, whose types are known): what the two name isn't checked for
// access, nothing is said, and what is being tried around it hasn't failed
// because a type here can't be made.  psCompared is the caller's, kept until
// EndComparing.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::BeginComparing(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcOther, SCPPComparedDeclarations* psCompared)
{
	psCompared->pcFriend = DeclarationOf(psFriend->pcDeclarator);
	psCompared->pcOther = DeclarationOf(pcOther);
	psCompared->psPrevious = mpsCompared;
	mpsCompared = psCompared;
	mpcDiagnostics->BeginSilentTrial();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::EndComparing(void)
{
	mpcDiagnostics->EndSilentTrial();
	mpsCompared = mpsCompared->psPrevious;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the friend is declared: its class's namespace, with the template
// arguments of the class's instance and, inside them, those of the class
// it is a member of (pcMemberOf) and its own (pcOwn), NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::EnterFriend(SCPPFriend* psFriend, CCPPTemplateArguments* pcOwn, CCPPClass* pcMemberOf)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPTemplateArguments*	pcMember;
	CCPPSymbol*				pcSymbol;

	pcBindings = psFriend->pcInstance ? psFriend->pcInstance->mpcBindings : NULL;
	if (psFriend->pcClassHead && pcMemberOf && pcMemberOf->mpcBindings)
	{
		pcMember = mpcUnit->GetInstantiator()->RenamedBindings(pcMemberOf->mpcBindings, psFriend->pcClassHead);
		pcMember->mpcOuter = pcBindings;
		pcBindings = pcMember;
	}
	if (pcOwn)
	{
		pcOwn->mpcOuter = pcBindings;
		pcBindings = pcOwn;
	}
	pcSymbol = psFriend->pcClass->mpcSymbol;
	mpcContext->EnterNamespace(pcSymbol ? pcSymbol->mpcScope->GetNamespace() : mpcContext->GetNamespace());
	mpcContext->EnterBindings(pcBindings);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::LeaveFriend(void)
{
	mpcContext->LeaveBindings();
	mpcContext->LeaveNamespace();
}


//////////////////////////////////////////////////////////////////////////
//
// The class that qualifies the name of what pcDeclarator declares, or that
// it is declared in.  NULL if it is no member.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPFriends::ClassSymbol(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntax*					pcParent;
	CCPPSymbol*					pcSymbol;

	if (pcDeclarator->GetName()->IsQualifiedByClass())
	{
		pcSymbol = pcDeclarator->GetName()->GetQualifier()->mpcSymbol;
		if (pcSymbol && (pcSymbol->meKind == CPPSK_Typedef))
		{
			//typedef A TA; int TA::f() { }: A's f.
			return pcSymbol->mpcMembers ? pcSymbol->mpcMembers->mpcOwner : NULL;
		}
		return pcSymbol;
	}
	pcSpecifiers = SpecifiersOf(pcDeclarator);
	if (pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_FRIEND))
	{
		return NULL;
	}
	pcParent = DeclarationOf(pcDeclarator);
	pcParent = pcParent ? pcParent->mpcParent : NULL;
	while (pcParent && (pcParent->GetKind() == CPPS_TemplateDeclaration))
	{
		pcParent = pcParent->mpcParent;
	}
	return (pcParent && (pcParent->GetKind() == CPPS_ClassSpecifier)) ? ((CCPPSyntaxClassSpecifier*)pcParent)->mpcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's declaration, whose types are still being read, is
// of the friend: it isn't declared yet, so their signatures are compared.
// A template's, a specialisation's and a class template's member's of the
// friend's name is taken to be: which it is, is asked where its arguments
// are put into it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesDeclared(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared)
{
	SCPPComparedDeclarations	sCompared;
	SCPPSignature				sFriend;
	SCPPSignature				sDeclared;
	CCPPSyntax*					pcDeclaration;
	CCPPSymbol*					pcSymbol;
	CCPPClass*					pcClass;
	bool						bTemplate;
	bool						bSame;

	if (mpcUnit->GetFunctionName(pcDeclared->GetName()->GetLast()) != psFriend->lliName)
	{
		return false;
	}
	pcSymbol = ClassSymbol(pcDeclared);
	if ((psFriend->IsMember() || pcSymbol) && !(psFriend->IsMember() && pcSymbol && (pcSymbol == ClassSymbol(psFriend->pcDeclarator))))
	{
		return false;
	}
	pcDeclaration = DeclarationOf(pcDeclared);
	bTemplate = pcDeclared->NamesSpecialisation() || (pcDeclaration && CCPPSyntaxTemplateDeclaration::Of(pcDeclaration->mpcParent));
	if (psFriend->pcHead || psFriend->HasArguments() || bTemplate)
	{
		return bTemplate && (psFriend->pcHead || psFriend->pcClassHead || psFriend->MayNameInstance());
	}
	pcClass = NULL;
	if (pcSymbol)
	{
		pcClass = pcDeclared->GetName()->IsQualifiedByClass() ? mpcUnit->GetNames()->GetComponentClass(pcDeclared->GetName()->GetQualifier(), NULL, pcDeclared) : NULL;
		if (!pcClass)
		{
			return true;
		}
	}

	sFriend.Init(psFriend->pcSpecifiers, psFriend->pcDeclarator, pcClass, CPPDA_Declaration);
	sDeclared.Init(SpecifiersOf(pcDeclared), pcDeclared, pcClass, CPPDA_Declaration);
	BeginComparing(psFriend, pcDeclared, &sCompared);
	EnterFriend(psFriend, NULL, NULL);
	bSame = mpcUnit->GetFunctionDeclarer()->ReadSignature(&sFriend);
	LeaveFriend();
	//A declaration that can't be read is an error of its own, and not for what it names.
	bSame = bSame && (!mpcUnit->GetFunctionDeclarer()->ReadSignature(&sDeclared) || sFriend.IsSame(&sDeclared));
	EndComparing();
	sDeclared.Kill();
	sFriend.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction is the friend, or an instance of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesFunction(SCPPFriend* psFriend, CCPPFunction* pcFunction)
{
	SCPPComparedDeclarations	sCompared;
	SCPPSignature				sSignature;
	bool						bSame;

	if (pcFunction->mlliName != psFriend->lliName)
	{
		return false;
	}
	if (pcFunction->mpcTemplate)
	{
		return NamesInstance(psFriend, pcFunction->mpcTemplate, &pcFunction->mszArguments, pcFunction);
	}
	if (psFriend->pcHead || psFriend->HasArguments() || (psFriend->IsMember() != (pcFunction->mpcClass != NULL)))
	{
		return false;
	}
	sSignature.Init(psFriend->pcSpecifiers, psFriend->pcDeclarator, pcFunction->mpcClass, CPPDA_Declaration);
	BeginComparing(psFriend, NULL, &sCompared);
	EnterFriend(psFriend, NULL, pcFunction->mpcClass);
	bSame = NamesMemberOf(psFriend, pcFunction->mpcClass) && mpcUnit->GetFunctionDeclarer()->ReadSignature(&sSignature) && pcFunction->IsDeclaredBy(&sSignature);
	LeaveFriend();
	EndComparing();
	sSignature.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function template's instance for pszArguments is the friend,
// or an instance of it.  pcFunction is the instance, NULL while it is being
// declared, and pszArguments NULL while they are being bound.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesInstance(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CChars* pszArguments, CCPPFunction* pcFunction)
{
	if (!pcTemplate->IsFunction() || (mpcUnit->GetFunctionName(pcTemplate->FunctionDeclarator()->GetName()->GetLast()) != psFriend->lliName) || (psFriend->IsMember() != (pcTemplate->mpcClass != NULL)) || !IsOfNamespace(psFriend, pcTemplate))
	{
		return false;
	}
	if (psFriend->pcHead)
	{
		return NamesTemplate(psFriend, pcTemplate, pcFunction);
	}
	return psFriend->MayNameInstance() && NamesOneInstance(psFriend, pcTemplate, pszArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// friend int F<int>(int);, or friend int N::F(int); where N has no function
// F(int) that isn't a template: the instance a call of that type is of, of
// the most specialised of the templates that have one.  [temp.friend] 1,
// [temp.deduct.decl] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesOneInstance(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CChars* pszArguments)
{
	SCPPComparedDeclarations	sCompared;
	SCPP65Type*					psType;
	CChars						szArguments;
	bool						bSame;

	szArguments.Init();
	BeginComparing(psFriend, pcTemplate->FunctionDeclarator(), &sCompared);
	EnterFriend(psFriend, NULL, pcTemplate->mpcClass);
	bSame = NamesMemberOf(psFriend, pcTemplate->mpcClass) && (psFriend->HasArguments() || !mpcUnit->GetFunctionDeclarer()->IsDeclared(psFriend->pcSpecifiers, psFriend->pcDeclarator, pcTemplate->mpcClass));
	if (bSame && pszArguments)
	{
		psType = mpcUnit->GetDeclarators()->GetDeclaredFunctionType(psFriend->pcSpecifiers, psFriend->pcDeclarator);
		bSame = psType && psType->IsFunction() &&
			(mpcUnit->GetBinder()->TemplateOfType(pcTemplate, psType, mpcUnit->GetInstantiator()->WrittenArguments(psFriend->pcDeclarator->GetName()->GetLast()), psFriend->pcDeclarator, &szArguments) == pcTemplate) &&
			szArguments.Equals(pszArguments);
	}
	LeaveFriend();
	EndComparing();
	szArguments.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a friend template's parameters and return type are written as
// another's, for two whose types only their arguments tell:
// auto F(T t) -> decltype(t->n).  [temp.over.link] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsWrittenAs(SCPPFriend* psFriend, CCPPTemplate* pcTemplate)
{
	CChars	szFriend;
	CChars	szOther;
	bool	bSame;

	szFriend.Init();
	szOther.Init();
	mpcUnit->GetInstantiator()->FunctionTemplateSignature(psFriend->pcHead, psFriend->pcDeclarator, &szFriend);
	mpcUnit->GetInstantiator()->FunctionTemplateSignature(pcTemplate->mpcDeclaration, pcTemplate->FunctionDeclarator(), &szOther);
	bSame = szFriend.Equals(&szOther);
	szOther.Kill();
	szFriend.Kill();
	return bSame;
}



//////////////////////////////////////////////////////////////////////////
//
// template<class T> friend int F(T);: whether pcTemplate is the template it
// declares, with the same template parameters and the same type.  The type
// is compared for the instance's arguments, or those being put into the
// template's declaration where there is no instance yet (pcFunction is
// NULL), and with each parameter standing for itself, which tells F(T, T)
// from F(T, int) in F<int>.  [temp.over.link] 5, 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesTemplate(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CCPPFunction* pcFunction)
{
	CCPPTemplateArguments*	pcArguments;
	CCPPTemplateArguments*	pcSelf;
	CChars					szSelf;

	if (!pcTemplate->mpcDeclaration || !mpcUnit->GetInstantiator()->SameHeadKinds(psFriend->pcHead, pcTemplate->mpcDeclaration))
	{
		return false;
	}
	pcArguments = pcFunction ? pcFunction->mpcBindings : SubstitutedArguments();
	if (pcArguments && !SameTemplateType(psFriend, pcTemplate, pcArguments, pcFunction ? pcFunction->mpcClass : pcTemplate->mpcClass))
	{
		return false;
	}
	szSelf.Init();
	pcSelf = mpcUnit->GetInstantiator()->BindAsItself(pcTemplate->mpcDeclaration, &szSelf, pcTemplate->FunctionDeclarator(), true, true);
	szSelf.Kill();
	return !pcSelf || SameTemplateType(psFriend, pcTemplate, pcSelf, pcTemplate->mpcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the friend template and pcTemplate, a member of pcClass if that
// isn't NULL, have the same type for pcArguments, or neither has one, and
// so have the values among their parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::SameTemplateType(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcArguments, CCPPClass* pcClass)
{
	SCPPComparedDeclarations	sCompared;
	CCPPInstantiator*			pcInstantiator;
	CCPPTemplateArguments*		pcOwn;
	CArrayCPP65Types			apsFriendValues;
	CArrayCPP65Types			apsValues;
	SCPP65Type*					psFriendType;
	SCPP65Type*					psType;
	bool						bSame;

	pcInstantiator = mpcUnit->GetInstantiator();
	apsFriendValues.Init();
	apsValues.Init();
	BeginComparing(psFriend, pcTemplate->FunctionDeclarator(), &sCompared);
	EnterFriend(psFriend, pcInstantiator->RenamedBindings(pcArguments, psFriend->pcHead), pcClass);
	bSame = NamesMemberOf(psFriend, pcClass);
	psFriendType = bSame ? mpcUnit->GetDeclarators()->GetDeclaredFunctionType(psFriend->pcSpecifiers, psFriend->pcDeclarator) : NULL;
	AddValueTypes(psFriend->pcHead, &apsFriendValues);
	LeaveFriend();
	if (bSame)
	{
		pcOwn = pcInstantiator->RenamedBindings(pcArguments, pcTemplate->mpcDeclaration);
		pcOwn->mpcOuter = pcTemplate->ClassAround() ? pcInstantiator->MemberTemplateClassBindings(pcTemplate) : NULL;
		mpcContext->EnterNamespace(pcTemplate->mpcNamespace);
		mpcContext->EnterBindings(pcOwn);
		psType = mpcUnit->GetDeclarators()->GetDeclaredFunctionType(pcTemplate->FunctionSpecifiers(), pcTemplate->FunctionDeclarator());
		AddValueTypes(pcTemplate->mpcDeclaration, &apsValues);
		mpcContext->LeaveBindings();
		mpcContext->LeaveNamespace();
		bSame = SameTypes(&apsFriendValues, &apsValues) && ((psFriendType && psType) ? psFriendType->Same(psType) : ((psFriendType == psType) && (!psFriend->bDefined || IsWrittenAs(psFriend, pcTemplate))));
	}
	EndComparing();
	apsValues.Kill();
	apsFriendValues.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments being put into a template's declaration, once all of them
// are known; NULL until then.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPFriends::SubstitutedArguments(void)
{
	CCPPSyntaxTemplateDeclaration*	pcHead;
	CCPPTemplateArguments*			pcArguments;
	CCPPSyntax*						pcParent;

	pcParent = mpcContext->GetSubstitution() ? mpcContext->GetSubstitution()->pcDeclaration : NULL;
	while (pcParent && (pcParent->GetKind() != CPPS_TemplateDeclaration))
	{
		pcParent = pcParent->mpcParent;
	}
	pcHead = (CCPPSyntaxTemplateDeclaration*)pcParent;
	if (!pcHead || (pcHead->macpParameters.NumElements() == 0))
	{
		return NULL;
	}
	for (pcArguments = mpcContext->GetBindings(); pcArguments; pcArguments = pcArguments->mpcOuter)
	{
		if ((pcArguments->macBindings.NumElements() == pcHead->macpParameters.NumElements()) && (pcArguments->macBindings.Get(0)->pcParameter == pcHead->ParameterSymbol(0)))
		{
			return pcArguments;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the types of a template's parameters that are values, and of those
// its parameters that are templates have, with the bindings in use: NULL
// for one that can't be made.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFriends::AddValueTypes(CCPPSyntaxTemplateDeclaration* pcHead, CArrayCPP65Types* papsTypes)
{
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	CCPPSyntaxParameter*			pcParameter;
	SCPP65Type*						psType;
	size							i;

	for (i = 0; i < pcHead->macpParameters.NumElements(); i++)
	{
		pcOwn = mpcUnit->GetInstantiator()->ParameterTemplate(pcHead->macpParameters.GetPtr(i));
		if (pcOwn)
		{
			AddValueTypes(pcOwn, papsTypes);
		}
		if (pcHead->macpParameters.GetPtr(i)->GetKind() == CPPS_Parameter)
		{
			pcParameter = (CCPPSyntaxParameter*)pcHead->macpParameters.GetPtr(i);
			psType = mpcUnit->GetDeclarators()->GetType(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, pcParameter);
			papsTypes->Add(psType ? mpcUnit->GetFunctionDeclarer()->ParameterType(psType) : NULL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the types are the same one by one, or neither is known.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::SameTypes(CArrayCPP65Types* papsFirst, CArrayCPP65Types* papsSecond)
{
	SCPP65Type*	psFirst;
	SCPP65Type*	psSecond;
	size		i;

	for (i = 0; i < papsFirst->NumElements(); i++)
	{
		psFirst = papsFirst->GetPtr(i);
		psSecond = papsSecond->GetPtr(i);
		if ((psFirst && psSecond) ? !psFirst->Same(psSecond) : (psFirst != psSecond))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the friend's name is qualified by pcClass, or is no member's
// where pcClass is NULL.  Asked where the friend is declared
// (EnterFriend): friend int T::Get(); is of the class T is.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::NamesMemberOf(SCPPFriend* psFriend, CCPPClass* pcClass)
{
	CCPPSyntaxName*	pcName;
	CCPPSymbol*		pcQualifier;

	if (!psFriend->IsMember() || !pcClass)
	{
		return !psFriend->IsMember() && !pcClass;
	}
	pcName = psFriend->pcDeclarator->GetName();
	pcQualifier = pcName->GetQualifier()->mpcSymbol;
	if (mpcUnit->GetInstantiator()->NamesMemberOf(pcName, pcClass))
	{
		return true;
	}
	return (!pcQualifier || (pcQualifier->meKind != CPPSK_Class)) && (mpcUnit->GetNames()->GetComponentClass(pcName->GetQualifier(), NULL, pcName) == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function template is of the namespace the friend's name is
// of, or is a member (NamesMemberOf asks of that).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFriends::IsOfNamespace(SCPPFriend* psFriend, CCPPTemplate* pcTemplate)
{
	CCPPSyntaxName*	pcName;
	CCPPScope*		pcNamespace;

	pcName = psFriend->pcDeclarator->GetName();
	if (pcTemplate->mpcClass || (!pcName->mpcSymbol && pcName->IsSimple() && psFriend->HasArguments()))
	{
		//friend bool operator==<T>(T, T);: the operator has no symbol to say which namespace's it is, so its type does.
		return true;
	}
	EnterFriend(psFriend, NULL, NULL);
	pcNamespace = mpcUnit->GetFunctionDeclarer()->NamespaceOf(pcName, true);
	LeaveFriend();
	return pcNamespace == (pcTemplate->mpcSymbol ? pcTemplate->mpcSymbol->mpcScope->GetNamespace() : pcTemplate->mpcNamespace);
}
