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
#include "CPPNames.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// The unit's diagnostics, declarators and context, asked for once.
//
//////////////////////////////////////////////////////////////////////////
void CCPPNames::Init(CCPPUnit* pcUnit, CCPPBinder* pcBinder)
{
	mpcUnit = pcUnit;
	mpcBinder = pcBinder;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcContext = pcUnit->GetContext();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPNames::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The class a type is, NULL if it isn't one or there is no type.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::TypeClass(SCPP65Type* psType)
{
	return (psType && psType->IsClass()) ? psType->pcClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a (possibly qualified) name's last component names.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::GetNameClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSymbol*		pcSymbol;
	CCPPSymbol*		pcMember;
	CCPPClass*		pcClass;
	CCPPClass*		pcMemberClass;
	SCPP65Type*		psType;

	pcSymbol = pcName->mpcSymbol;
	if (pcSymbol && (pcSymbol->meKind == CPPSK_AliasTemplate) && pcName->GetLast()->mbTemplateArguments)
	{
		//Al<int>, with template<class T> using Al = W<T>;, is W<int>.  [temp.alias] 2
		return TypeClass(mpcDeclarators->AliasTemplateType(pcName, pcNode));
	}

	//P<char>::Q<long>: P<char>'s member class template's instance.
	if (pcName->GetQualifier() && pcSymbol && (pcSymbol->meKind == CPPSK_ClassTemplate) && pcSymbol->mpcScope && (pcSymbol->mpcScope->meKind == CPPSC_Class))
	{
		return QualifiedClass(pcName, pcNode);
	}
	if (pcName->GetQualifier() && (!pcSymbol || (pcSymbol->meKind == CPPSK_Typedef)))
	{
		//conditional<B, T, F>::type and I<T>::type: the typedef of that instance, worked out with its bindings (the
		//parser found the template's, or none).  [temp.dep.type]
		mpcDiagnostics->BeginSilent();
		pcMember = QualifiedMember(pcName, CPPSK_Typedef, pcNode, &pcMemberClass);
		mpcDiagnostics->EndSilent();
		if (pcMember)
		{
			mpcContext->EnterBindings(pcMemberClass->mpcBindings);
			psType = mpcDeclarators->GetSymbolType(pcMember, pcNode);
			mpcContext->LeaveBindings();
			return TypeClass(psType);
		}
	}
	if (pcSymbol && (pcSymbol->meKind == CPPSK_Class) && pcName->IsQualifiedByClass())
	{
		//P<char>::Inner: that instance's member class.  [temp.mem.class]
		mpcDiagnostics->BeginSilent();
		pcClass = QualifiedClass(pcName, pcNode);
		mpcDiagnostics->EndSilent();
		if (pcClass)
		{
			return pcClass;
		}
	}
	return GetComponentClass(pcName->GetLast(), pcSymbol, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The class a qualified name's qualifiers name.  Of a name of two
// components, it is the class the parser found its qualifier to be, if it
// found one (GetComponentClass).  Of three or more, the qualifiers are
// walked from the first, each found in the class before it
// (QualifiersClass): in W<int>::Type::N the parser found W's Type,
// whatever W's T is, where W<int>'s is meant, and a member class named
// through an instance is that instance's own (Outer<char>::Inner::Count()).
// A qualifier the parser couldn't resolve is walked to as well
// (TEXT::SizePolicy::Copy(...)).  [class.qual] 1, [temp.mem.class]
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::NameQualifierClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSyntaxNameComponent*	pcQualifier;

	pcQualifier = pcName->GetQualifier();
	if (pcQualifier->mpcSymbol && (pcName->macpComponents.NumElements() == 2))
	{
		return GetComponentClass(pcQualifier, NULL, pcNode);
	}
	return QualifiersClass(pcName, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The member of its class template that a nested class or an enumeration
// (eKind) of an instance is an explicit specialisation of, by the name it
// is defined with, A<int>::X, and the instance.  NULL after an error: it is
// specialised once, and declared in the class template.
// [temp.expl.spec] 1, 5
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::MemberToSpecialise(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, ECPPSymbolKind eKind, CCPPClass** ppcClass)
{
	CCPPClass*	pcDeclaring;
	CCPPSymbol*	pcMember;
	int64		lliName;

	lliName = pcName->mpcSymbol->mlliName;
	*ppcClass = NameQualifierClass(pcName, pcNode);
	if (!*ppcClass || !(*ppcClass)->mpcBindings)
	{
		mpcDiagnostics->Error(pcNode, "A member that is explicitly specialised is an instance of a class template's");
		return NULL;
	}
	if ((*ppcClass)->FindSpecialised(lliName))
	{
		mpcDiagnostics->Error(pcNode, "The member is explicitly specialised already for this instance");
		return NULL;
	}
	pcMember = mpcUnit->GetInstantiator()->FindSpecifier(*ppcClass) ? (*ppcClass)->FindMemberSymbol(lliName, eKind, &pcDeclaring) : NULL;
	if (!pcMember || (pcDeclaring != *ppcClass))
	{
		mpcDiagnostics->Error(pcNode, "The qualified name is of nothing its namespace or class declares");
		return NULL;
	}
	return pcMember;
}


//////////////////////////////////////////////////////////////////////////
//
// The class pcName's qualifiers (its components before the last) name.  A component after a class is the member
// typedef, class or class template instance of that name of the class (MemberClass): in
// TEMPLATE::SizePolicy, SizePolicy is a typedef of the class TEMPLATE is bound to, or of one of its bases (the parser
// leaves it unresolved), and in W<int>::Type, Type is W<int>'s typedef, whatever W's T is (the parser found W's).
// NULL if one isn't a class.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::QualifiersClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	return ComponentsClass(pcName, pcName->macpComponents.NumElements() - 1, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The class pcName's first uiComponents components name, as QualifiersClass
// walks them.  NULL if one isn't a class.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::ComponentsClass(CCPPSyntaxName* pcName, size uiComponents, CCPPSyntax* pcNode)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPClass*					pcClass;
	size						i;

	pcClass = NULL;
	for (i = 0; i < uiComponents; i++)
	{
		pcComponent = pcName->GetComponent(i);
		if (pcComponent->mpcSymbol && (pcComponent->mpcSymbol->meKind == CPPSK_Namespace))
		{
			pcClass = NULL;
			continue;
		}
		pcClass = pcClass ? MemberClass(pcClass, pcComponent, pcNode) : GetComponentClass(pcComponent, NULL, pcNode);
		if (!pcClass)
		{
			return NULL;
		}
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a qualified name the parser couldn't resolve names: typename
// C::In or typename C::template In<long>, with C bound to a class, is that
// class's member (MemberClass).  NULL if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::QualifiedClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPClass*	pcClass;

	pcClass = (pcName->macpComponents.NumElements() > 1) ? QualifiersClass(pcName, pcNode) : NULL;
	return pcClass ? MemberClass(pcClass, pcName->GetLast(), pcNode) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The member typedef or class of pcClass a name component names, worked out
// with the bindings of the class that declares it, or the instance of its
// member class template (In<long>, its arguments as they are where the name
// is) or of its member alias template, or the base of pcClass it names.
// NULL if it is none of them.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::MemberClass(CCPPClass* pcClass, CCPPSyntaxNameComponent* pcComponent, CCPPSyntax* pcNode)
{
	CCPPClass*		pcDeclaring;
	CCPPClass*		pcBase;
	CCPPSymbol*		pcMember;
	CCPPSymbol*		pcAlias;
	CCPPTemplate*	pcTemplate;
	int64			lliName;

	if (!mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode))
	{
		return NULL;
	}
	lliName = mpcUnit->GetComponentName(pcComponent);
	pcDeclaring = NULL;
	pcMember = KnownMember(pcClass, lliName, CPPSK_ClassTemplate, &pcDeclaring);
	pcTemplate = (pcMember && pcComponent->mbTemplateArguments) ? mpcUnit->GetInstantiator()->MemberClassTemplate(pcMember, pcDeclaring) : NULL;
	if (pcTemplate)
	{
		return mpcUnit->GetInstantiator()->InstantiateClass(pcTemplate, &pcComponent->macpTemplateArguments, pcNode);
	}
	pcAlias = pcMember ? NULL : KnownMember(pcClass, lliName, CPPSK_AliasTemplate, &pcDeclaring);
	if (pcAlias && pcComponent->mbTemplateArguments)
	{
		return TypeClass(mpcDeclarators->AliasArgumentsType(pcComponent, pcAlias, pcDeclaring->mpcBindings, pcNode));
	}
	pcMember = pcMember ? NULL : KnownMember(pcClass, lliName, CPPSK_Typedef, &pcDeclaring);
	if (!pcMember)
	{
		pcMember = KnownMember(pcClass, lliName, CPPSK_Class, &pcDeclaring);
	}
	if (!pcMember || (pcMember == pcDeclaring->mpcSymbol))
	{
		//C::X<char>::Type, where X<char> is C's base: a base's name is found in the class (its injected class name).
		//[class.qual] 1, [temp.local] 1
		pcMember = pcComponent->mpcSymbol;
		pcBase = (pcMember && ((pcMember->meKind == CPPSK_Class) || (pcMember->meKind == CPPSK_ClassTemplate))) ? GetComponentClass(pcComponent, NULL, pcNode) : NULL;
		return (pcBase && mpcUnit->GetClasses()->IsDerived(pcClass, pcBase, NULL)) ? pcBase : NULL;
	}
	mpcContext->EnterBindings(pcDeclaring->mpcBindings);
	if (pcMember->meKind == CPPSK_Typedef)
	{
		pcClass = TypeClass(mpcDeclarators->GetSymbolType(pcMember, pcNode));
	}
	else
	{
		pcClass = GetComponentClass(pcComponent, pcMember, pcNode);
	}
	mpcContext->LeaveBindings();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a name component names: a class, a typedef of one, an instance of a
// class template or an alias template (Name<Arguments>), a class template's own name inside it, or the
// type of decltype(e)::'s e.  A base template's name without arguments is psContext's
// (or else the current member function's class's) base instance of it.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::GetComponentClass(CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcSymbol, CCPPSyntax* pcNode, CCPPClass* pcContext)
{
	CCPPTemplate*	pcTemplate;
	CCPPTemplateArguments*	pcBindings;
	SCPPBinding*	psBinding;
	CCPPClass*		pcClass;
	CCPPSymbol*		pcAlias;
	CCPPScope*		pcScope;
	int64			lliName;

	if (!pcSymbol && pcComponent)
	{
		pcSymbol = pcComponent->mpcSymbol;
	}
	if (pcComponent && (pcComponent->meKind == CPPNC_Decltype))
	{
		//[dcl.type.simple] 4: a class as it is, not a reference to one.
		return TypeClass(mpcDeclarators->GetTypeIdType(pcComponent->mpcType));
	}
	if (!pcSymbol && pcComponent)
	{
		//Names in templates are not always resolved by the parser.
		lliName = mpcUnit->GetComponentName(pcComponent);
		pcTemplate = mpcUnit->GetInstantiator()->GetComponentTemplate(pcComponent);
		pcScope = ComponentLookup(pcComponent);
		pcAlias = (!pcTemplate && pcScope && pcComponent->mbTemplateArguments) ? pcScope->Find(lliName, CPPL_Type) : NULL;
		if (pcTemplate)
		{
			pcSymbol = pcTemplate->mpcSymbol;
		}
		else if (pcAlias && (pcAlias->meKind == CPPSK_AliasTemplate))
		{
			pcSymbol = pcAlias;
		}
		else if (lliName != -1)
		{
			return mpcUnit->GetClasses()->FindClass(lliName, pcScope);
		}
	}
	if (!pcSymbol)
	{
		return NULL;
	}

	if (pcSymbol->meKind == CPPSK_Class)
	{
		return mpcUnit->GetClasses()->GetClass(pcSymbol, pcNode, pcComponent ? BaseInstance(pcSymbol, pcComponent) : NULL);
	}
	if (pcSymbol->meKind == CPPSK_Typedef)
	{
		return TypeClass(mpcDeclarators->GetSymbolType(pcSymbol, pcNode));
	}
	if ((pcSymbol->meKind == CPPSK_AliasTemplate) && pcComponent && pcComponent->mbTemplateArguments)
	{
		//Al<int>::X, and a member alias template's arguments with its class's instance's.  [temp.alias] 2
		return TypeClass(mpcDeclarators->AliasArgumentsType(pcComponent, pcSymbol, MemberBindings(pcSymbol, pcComponent), pcNode));
	}
	if (pcSymbol->meKind == CPPSK_TypeParameter)
	{
		psBinding = mpcUnit->GetContext()->FindBinding(pcSymbol);
		return psBinding ? TypeClass(psBinding->psType) : NULL;
	}
	if (pcSymbol->meKind == CPPSK_TemplateTemplateParameter)
	{
		//C<T>, C bound to a class template: its instance.
		psBinding = mpcUnit->GetContext()->FindBinding(pcSymbol);
		if (psBinding && psBinding->pcAlias && pcComponent && pcComponent->mbTemplateArguments)
		{
			return TypeClass(mpcDeclarators->AliasArgumentsType(pcComponent, psBinding->pcAlias, psBinding->AliasBindings(), pcNode));
		}
		if (!psBinding || !psBinding->pcTemplate || !pcComponent || !pcComponent->mbTemplateArguments)
		{
			mpcDiagnostics->Error(pcNode, "A template template parameter used outside an instantiation");
			return NULL;
		}
		return mpcUnit->GetInstantiator()->InstantiateClass(psBinding->pcTemplate, &pcComponent->macpTemplateArguments, pcNode);
	}
	if (pcSymbol->meKind == CPPSK_ClassTemplate)
	{
		pcClass = pcComponent ? BaseInstance(pcSymbol, pcComponent) : NULL;
		pcTemplate = pcClass ? mpcUnit->GetInstantiator()->MemberClassTemplate(pcSymbol, pcClass) : mpcUnit->GetInstantiator()->GetTemplate(pcSymbol);
		if (!pcTemplate)
		{
			//A pointer to an instance of a template that is only declared needs no definition.
			pcClass = (pcComponent && pcComponent->mbTemplateArguments) ? mpcUnit->GetInstantiator()->UndefinedInstance(pcSymbol, &pcComponent->macpTemplateArguments, pcNode) : NULL;
			if (!pcClass)
			{
				mpcDiagnostics->Error(pcNode, "The class template has not been defined");
			}
			return pcClass;
		}
		if (pcComponent && pcComponent->mbTemplateArguments)
		{
			return mpcUnit->GetInstantiator()->InstantiateClass(pcTemplate, &pcComponent->macpTemplateArguments, pcNode);
		}

		//The template's own name inside it is the instance being made, and a base's name
		//in a class derived from an instance is that instance.
		for (pcBindings = mpcContext->GetBindings(); pcBindings; pcBindings = pcBindings->mpcOuter)
		{
			if (pcBindings->mpcClass && pcBindings->mpcClass->mpcTemplate && (pcBindings->mpcClass->mpcTemplate->mpcPrimary == pcTemplate))
			{
				return pcBindings->mpcClass;
			}
		}
		if (!pcContext && mpcUnit->GetClosures()->OuterFunction())
		{
			pcContext = mpcUnit->GetClosures()->OuterFunction()->mpcClass;
		}
		pcClass = pcContext ? FindBase(pcContext, pcTemplate->mpcSymbol, NULL) : NULL;
		if (pcClass)
		{
			return pcClass;
		}
		mpcDiagnostics->Error(pcNode, "A class template needs template arguments");
		return NULL;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a name's component is declared if the parser resolved it, else where
// the name was looked up: what to choose between things of its name with.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPNames::ComponentLookup(CCPPSyntaxNameComponent* pcComponent)
{
	if (pcComponent->mpcSymbol)
	{
		return pcComponent->mpcSymbol->mpcScope;
	}
	return (pcComponent->mpcParent && (pcComponent->mpcParent->GetKind() == CPPS_Name)) ? ((CCPPSyntaxName*)pcComponent->mpcParent)->mpcLookup : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pcClass or the first base of it that is an instance of the class template
// of the symbol, or with none given, whose members the scope holds.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::FindBase(CCPPClass* pcClass, CCPPSymbol* pcTemplate, CCPPScope* pcScope)
{
	CCPPClass*		pcBase;
	size			i;

	mpcUnit->GetStatistics()->Count(CPPCC_BaseWalks);
	if (pcTemplate ? (pcClass->mpcTemplate && (pcClass->mpcTemplate->mpcPrimary->mpcSymbol == pcTemplate)) : HoldsMembers(pcClass, pcScope))
	{
		return pcClass;
	}
	mpcDiagnostics->BeginQuiet();
	mpcUnit->GetClasses()->ResolveBases(pcClass, NULL);
	mpcDiagnostics->EndQuiet();
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		pcBase = FindBase(pcClass->macBases.Get(i)->pcClass, pcTemplate, pcScope);
		if (pcBase)
		{
			return pcBase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template's instance, the member class of one, the local class or
// the class without a name (UnnamedScopeClass) that a symbol is a member of
// with the bindings in use, or NULL if it is a member of none.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::EnclosingInstance(CCPPSymbol* pcSymbol)
{
	CCPPClass*	pcClass;

	pcClass = MemberScopeClass(pcSymbol);
	if (!pcClass)
	{
		return UnnamedScopeClass(pcSymbol);
	}
	return (pcClass->mpcTemplate || pcClass->mpcEnclosing || pcClass->mpcBindings || CCPPClosures::IsLocal(pcClass->mpcSymbol)) ? pcClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class without a name a class or an enum is declared in: it is found
// by its definition, as it has no symbol.  NULL if it is in none, or in an
// anonymous union, whose members are the class's around it.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::UnnamedScopeClass(CCPPSymbol* pcSymbol)
{
	CCPPSyntax*	pcParent;
	CCPPSyntax*	pcDeclaration;

	if (!pcSymbol || !pcSymbol->mpcScope || (pcSymbol->mpcScope->meKind != CPPSC_Class) || pcSymbol->mpcScope->mpcOwner)
	{
		return NULL;
	}
	for (pcParent = pcSymbol->mpcDeclaration; pcParent; pcParent = pcParent->mpcParent)
	{
		if ((pcParent->GetKind() == CPPS_ClassSpecifier) && (((CCPPSyntaxClassSpecifier*)pcParent)->mpcScope == pcSymbol->mpcScope))
		{
			break;
		}
	}
	if (!pcParent || ((CCPPSyntaxClassSpecifier*)pcParent)->mpcSymbol)
	{
		return NULL;
	}
	pcDeclaration = pcParent->mpcParent ? pcParent->mpcParent->mpcParent : NULL;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration) && (((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->macpDeclarators.NumElements() == 0))
	{
		return NULL;
	}
	return mpcUnit->GetClasses()->GetUnnamedClass((CCPPSyntaxClassSpecifier*)pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
// The class a member's symbol is declared in, where the member is named in
// its class but not in a member function (sizeof(t(0)) in an enumerator):
// for a class template, its instance in the bindings in use, or the explicit
// specialisation it is a member of.  NULL if the symbol isn't a member, or
// its class template's instance isn't in use.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::MemberScopeClass(CCPPSymbol* pcSymbol)
{
	return pcSymbol ? ScopeClass(pcSymbol->mpcScope) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class whose members the scope holds (MemberScopeClass), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::ScopeClass(CCPPScope* pcScope)
{
	CCPPTemplateArguments*	pcBindings;

	if (!pcScope || (pcScope->meKind != CPPSC_Class) || !pcScope->mpcOwner)
	{
		return NULL;
	}
	for (pcBindings = mpcContext->GetBindings(); pcBindings; pcBindings = pcBindings->mpcOuter)
	{
		if (pcBindings->mpcClass && (pcBindings->mpcClass->mpcSymbol == pcScope->mpcOwner))
		{
			return pcBindings->mpcClass;
		}
	}
	return mpcUnit->GetInstantiator()->GetTemplate(pcScope->mpcOwner) ? ExplicitSpecialisationClass(pcScope) : mpcUnit->GetClasses()->GetClass(pcScope->mpcOwner, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisation of a class template whose members the scope
// holds, which is one class whatever bindings are in use: made here if its
// member's definition is the first to need it, int B<long>::X::G() { ... }.
// NULL if the scope is a template's, whose instances share it.
// [temp.expl.spec] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::ExplicitSpecialisationClass(CCPPScope* pcScope)
{
	CArrayCPPTemplates*	papcTemplates;
	CCPPTemplate*		pcTemplate;
	size				i;

	papcTemplates = mpcUnit->GetInstantiator()->GetTemplates();
	for (i = 0; i < papcTemplates->NumElements(); i++)
	{
		pcTemplate = papcTemplates->GetPtr(i);
		if (pcTemplate->IsExplicitSpecialisation() && (pcTemplate->mpcDefinition->GetKind() == CPPS_ClassSpecifier) && (((CCPPSyntaxClassSpecifier*)pcTemplate->mpcDefinition)->mpcScope == pcScope))
		{
			return GetComponentClass(pcTemplate->mpcPattern, NULL, pcTemplate->mpcDefinition);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a qualified member name (object.Qualifier::f) names: pcClass or one of its bases.  A class
// template's name without arguments is pcClass's base instance of it.  A qualifier the context doesn't
// find is looked up in the object's class: p->Base::v, Base a member typedef.  [basic.lookup.classref] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::QualifierClass(CCPPClass* pcClass, CCPPSyntaxNameComponent* pcComponent, CCPPSyntax* pcNode)
{
	CCPPClass*	pcQualifier;
	CCPPSymbol*	pcSymbol;
	int64		lliName;

	pcSymbol = NULL;
	if (pcComponent && !pcComponent->mpcSymbol && (pcComponent->meKind == CPPNC_Identifier) && pcClass->mpcSymbol && pcClass->mpcSymbol->mpcMembers)
	{
		lliName = mpcUnit->GetComponentName(pcComponent);
		pcSymbol = (lliName != -1) ? pcClass->mpcSymbol->mpcMembers->FindMember(lliName, CPPL_Type) : NULL;
	}
	pcQualifier = GetComponentClass(pcComponent, pcSymbol, pcNode, pcClass);
	if (!pcQualifier || !mpcUnit->GetClasses()->IsDerived(pcClass, pcQualifier, NULL))
	{
		mpcDiagnostics->Error(pcNode, "The qualifier is not the object's class or one of its bases");
		return NULL;
	}
	return pcQualifier;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that qualifies a name's last component, Class in Class::Name
// (NameQualifierClass), found without a word: NULL for a name nothing
// qualifies, or one that a namespace or anything else that is no class
// does.  A qualifier the parser bound to nothing is looked at only where
// it is itself qualified or is a decltype.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::QualifyingClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSyntaxNameComponent*	pcQualifier;
	CCPPClass*					pcClass;

	if (pcName->macpComponents.NumElements() < 2)
	{
		return pcName->mbGlobal ? NULL : BaseInstance(pcName->mpcSymbol, pcName);
	}
	pcQualifier = pcName->GetQualifier();
	if (!pcQualifier)
	{
		return NULL;
	}
	if (pcQualifier->mpcSymbol)
	{
		switch (pcQualifier->mpcSymbol->meKind)
		{
		case CPPSK_Class:
		case CPPSK_ClassTemplate:
		case CPPSK_Typedef:
		case CPPSK_AliasTemplate:
		case CPPSK_TypeParameter:
		case CPPSK_TemplateTemplateParameter:
			break;
		default:
			return NULL;
		}
	}
	else if ((pcName->macpComponents.NumElements() < 3) && (pcQualifier->meKind != CPPNC_Decltype))
	{
		return NULL;
	}

	mpcDiagnostics->BeginSilent();
	pcClass = NameQualifierClass(pcName, pcNode);
	mpcDiagnostics->EndSilent();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's or a base's member of the name and kind, and in ppcClass the
// class that declares it: of a class that is being laid out one declared so
// far (CCPPClass::IsDeclaredSoFar).  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::KnownMember(CCPPClass* pcClass, int64 lliName, ECPPSymbolKind eKind, CCPPClass** ppcClass)
{
	CCPPSymbol*	pcSymbol;

	pcSymbol = pcClass->FindMemberSymbol(lliName, eKind, ppcClass);
	return (pcSymbol && (*ppcClass)->IsDeclaredSoFar(pcSymbol)) ? pcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The member of the kind eKind Class::Name names, where Class is a class, an instance of a class template, a typedef of
// one or a template parameter, and in ppsClass the class that declares it: a member of an instance can depend on its
// template arguments, so it is worked out with that class's bindings.  NULL if it isn't one.  The class is the
// qualifiers' (NameQualifierClass): TEMPLATE::SizePolicy::NotFound and W<int>::Type::N.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::QualifiedMember(CCPPSyntaxName* pcName, ECPPSymbolKind eKind, CCPPSyntax* pcNode, CCPPClass** ppcClass)
{
	CCPPClass*	pcClass;
	CCPPSymbol*	pcSymbol;
	bool		bAmbiguous;

	pcClass = QualifyingClass(pcName, pcNode);
	if (!pcClass)
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	pcSymbol = mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode) ? KnownMember(pcClass, mpcUnit->GetComponentName(pcName->GetLast()), eKind, ppcClass) : NULL;
	bAmbiguous = pcSymbol && (pcClass->macBases.NumElements() > 1) && IsAmbiguousInBases(pcClass, mpcUnit->GetComponentName(pcName->GetLast()));
	mpcDiagnostics->EndSilent();
	if (bAmbiguous)
	{
		//C::T, where two of C's bases each have a T.  [class.member.lookup] 6
		mpcDiagnostics->ReportOnce(pcNode, "The name is a member of more than one of the class's bases");
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The class, class template, enum or alias template a name the parser bound
// to nothing means as a member of what qualifies it: typename T::P,
// typename T::template P<int>.  NULL for none, or a name with a symbol.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::QualifiedType(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	static const ECPPSymbolKind	aeKinds[] = { CPPSK_Class, CPPSK_Enum, CPPSK_ClassTemplate, CPPSK_AliasTemplate };
	CCPPSymbol*					pcSymbol;
	CCPPClass*					pcDeclaring;
	size						i;

	pcSymbol = NULL;
	for (i = 0; !pcName->mpcSymbol && !pcSymbol && (pcName->macpComponents.NumElements() >= 2) && (i < sizeof(aeKinds) / sizeof(aeKinds[0])); i++)
	{
		pcSymbol = QualifiedMember(pcName, aeKinds[i], pcNode, &pcDeclaring);
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The enumerator Class::Name names.  See QualifiedMember.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::QualifiedEnumerator(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, CCPPClass** ppcClass)
{
	CCPPSymbol*	pcSymbol;

	pcSymbol = QualifiedMember(pcName, CPPSK_Enumerator, pcNode, ppcClass);
	if (!pcSymbol)
	{
		*ppcClass = NULL;
		pcSymbol = EnumQualifiedEnumerator(pcName, pcNode, ppcClass);
	}
	if (!pcSymbol)
	{
		pcSymbol = DecltypeEnumerator(pcName, ppcClass);
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The enumerator a name means: the one Class::Name names
// (QualifiedEnumerator), else the parser's, or for an instance whose
// enumeration is an explicit specialisation the specialisation's, NULL if it
// has none of the name.  In ppcClass the class that declares it, if it is an
// instance's.  NULL if it is none.  [temp.expl.spec] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::NamedEnumerator(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, CCPPClass** ppcClass)
{
	CCPPSymbol*		pcSymbol;
	CCPPSymbol*		pcEnum;
	CCPPSymbol*		pcFound;
	CCPPClass*		pcClass;

	pcSymbol = QualifiedEnumerator(pcName, pcNode, ppcClass);
	if (pcSymbol)
	{
		return pcSymbol;
	}
	pcSymbol = pcName->mpcSymbol;
	if (!pcSymbol)
	{
		return pcName->IsSimple() ? BaseEnumerator(pcName, ppcClass) : NULL;
	}
	if ((pcSymbol->meKind != CPPSK_Enumerator) || CCPPEnums::IsOutsideTemplates(pcSymbol->mpcDeclaration))
	{
		return (pcSymbol->meKind == CPPSK_Enumerator) ? pcSymbol : NULL;
	}

	pcEnum = pcSymbol->mpcScope ? pcSymbol->mpcScope->mpcOwner : NULL;
	pcClass = pcEnum ? QualifyingClass(pcName, pcNode) : NULL;
	pcClass = (pcClass || !pcEnum || pcName->IsQualified()) ? pcClass : EnclosingInstance(pcEnum);
	pcFound = pcClass ? pcClass->FindMemberSymbol(pcEnum->mlliName, CPPSK_Enum, &pcClass) : NULL;
	if (!pcFound || (pcFound == pcEnum) || (pcFound->meKind != CPPSK_Enum) || !pcClass->FindSpecialised(pcEnum->mlliName))
	{
		return pcSymbol;
	}
	*ppcClass = pcClass;
	return pcFound->mpcMembers->FindHere(pcSymbol->mlliName);
}


//////////////////////////////////////////////////////////////////////////
//
// Gives each name alone in the declaration, which is next to be worked on,
// that may be a member of its class's base (SCPPBaseMemberName) what it is:
// the base instance's member of the name, or what it finds outside the class.
// A name a member of the class's own declaration declares, void Add(int); in
// a class whose base has an Add too, is that member's already.
//
//////////////////////////////////////////////////////////////////////////
void CCPPNames::BindBaseMembers(CCPPSyntax* pcDeclaration)
{
	CArrayBaseMemberNames*	pasNames;
	SCPPBaseMemberName*		psName;
	CCPPSyntaxName*			pcBound;
	CCPPSymbol*				pcSymbol;
	SCPPTokenSymbol*		psToken;
	size					i;

	pcBound = NULL;
	pasNames = mpcUnit->GetTree()->GetBaseMemberNames();
	for (i = 0; i < pasNames->NumElements(); i++)
	{
		psName = pasNames->Get(i);
		if (psName->bBound || (psName->pcName->miFirstToken < pcDeclaration->miFirstToken) || (psName->pcName->miLastToken > pcDeclaration->miLastToken))
		{
			continue;
		}
		psName->bBound = true;
		psToken = mpcUnit->GetTree()->GetTokenSymbol(psName->pcName->GetComponent(0)->miName);
		if (psToken && psToken->pcSymbol && (psToken->uiRole == CPPTR_Declaration))
		{
			continue;
		}
		if (psName->pcName == pcBound)
		{
			//A class further in has it.
			continue;
		}
		pcSymbol = FindInBases(psName->pcClass, mpcUnit->GetComponentName(psName->pcName->GetComponent(0)), psName->pcName);
		pcBound = pcSymbol ? psName->pcName : pcBound;
		pcSymbol = pcSymbol ? pcSymbol : psName->pcOutside;
		psName->pcName->GetComponent(0)->mpcSymbol = pcSymbol;
		if (psName->pcName->IsSimple())
		{
			psName->pcName->mpcSymbol = pcSymbol;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The member of the name that a base of the class, which isn't made yet, has:
// the instance's own, whichever specialisation it is of.  An error if two of
// the bases each have one.  NULL if none has, or the base isn't known.
// [class.member.lookup] 5, 6
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::FindInBases(CCPPSyntaxClassSpecifier* pcClass, int64 lliName, CCPPSyntaxName* pcName)
{
	CCPPSyntaxBaseSpecifier*	pcBase;
	CCPPClass*					pcBaseClass;
	CCPPSymbol*					pcFound;
	CCPPSymbol*					pcMember;
	size						i;

	pcFound = NULL;
	for (i = 0; i < pcClass->macpBases.NumElements(); i++)
	{
		pcBase = (CCPPSyntaxBaseSpecifier*)pcClass->macpBases.GetPtr(i);
		if (pcBase->mbPack || pcBase->mpcName->NamesTemplateParameter())
		{
			continue;
		}
		mpcDiagnostics->BeginSilent();
		pcBaseClass = GetNameClass(pcBase->mpcName, pcBase);
		pcMember = (pcBaseClass && mpcUnit->GetClasses()->CompleteClass(pcBaseClass, pcBase)) ? FindDeclaredMember(pcBaseClass, lliName) : NULL;
		mpcDiagnostics->EndSilent();
		if (pcFound && pcMember && (pcMember != pcFound))
		{
			mpcDiagnostics->ReportOnce(pcName, "The name is a member of more than one of the class's bases");
			return pcFound;
		}
		pcFound = pcFound ? pcFound : pcMember;
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// What the class's own definition declares of the name, whatever kind it is,
// or else the first of its bases' that does; or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::FindDeclaredMember(CCPPClass* pcClass, int64 lliName)
{
	CCPPScope*	pcMembers;
	CCPPSymbol*	pcSymbol;
	size		i;

	pcMembers = pcClass->mpcSpecifier ? pcClass->mpcSpecifier->mpcScope : (pcClass->mpcSymbol ? pcClass->mpcSymbol->mpcMembers : NULL);
	pcSymbol = pcMembers ? pcMembers->FindHere(lliName) : NULL;
	for (i = 0; !pcSymbol && (i < pcClass->macBases.NumElements()); i++)
	{
		pcSymbol = FindDeclaredMember(pcClass->macBases.Get(i)->pcClass, lliName);
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The enumerator of an explicit specialisation of a member enumeration that
// a name alone finds, which the parser doesn't: one of a base of the class it
// is written in (SurroundingClass), and in ppcClass the base.  NULL if there is
// none.  [class.member.lookup] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::BaseEnumerator(CCPPSyntaxName* pcName, CCPPClass** ppcClass)
{
	CCPPSyntax*		pcNode;
	CCPPClass*		pcClass;
	CCPPSymbol*		pcSymbol;

	pcNode = pcName;
	for (pcClass = SurroundingClass(&pcNode); pcClass; pcClass = SurroundingClass(&pcNode))
	{
		pcSymbol = pcClass->mpcTemplate ? NULL : pcClass->FindMemberSymbol(mpcUnit->GetComponentName(pcName->GetLast()), CPPSK_Enumerator, ppcClass);
		if (pcSymbol && pcSymbol->mpcScope->mpcOwner && ((*ppcClass)->FindSpecialised(pcSymbol->mpcScope->mpcOwner->mlliName) == pcSymbol->mpcScope->mpcOwner))
		{
			return pcSymbol;
		}
	}
	*ppcClass = NULL;
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The next class whose members a name alone at *ppcNode finds, outwards: one
// whose definition the node is in, or whose member the function or variable
// is that it is in the definition of, and last the class of the function
// being written.  NULL when there are no more.  [basic.lookup.unqual] 7, 8
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::SurroundingClass(CCPPSyntax** ppcNode)
{
	CCPPSyntax*				pcNode;
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxName*			pcName;
	CCPPScope*				pcScope;
	CCPPClass*				pcClass;
	CCPPFunction*			pcFunction;

	while (*ppcNode)
	{
		pcNode = *ppcNode;
		*ppcNode = pcNode->mpcParent;
		pcScope = NULL;
		pcDeclarator = NULL;
		if (pcNode->GetKind() == CPPS_ClassSpecifier)
		{
			pcScope = ((CCPPSyntaxClassSpecifier*)pcNode)->mpcScope;
		}
		else if (pcNode->GetKind() == CPPS_FunctionDefinition)
		{
			pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcNode)->mpcDeclarator;
		}
		else if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcNode)->mpcDeclarator;
		}
		pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
		pcScope = (pcName && pcName->IsQualified()) ? pcName->mpcLookup : pcScope;
		pcClass = (pcScope && (pcScope->meKind == CPPSC_Class)) ? ScopeClass(pcScope) : NULL;
		if (pcClass)
		{
			if (pcDeclarator && pcClass->mpcSpecifier)
			{
				//Outwards of a member defined outside its class are the classes that is in.
				*ppcNode = pcClass->mpcSpecifier->mpcParent;
			}
			return pcClass;
		}
		if (!*ppcNode)
		{
			pcFunction = mpcUnit->GetClosures()->OuterFunction();
			return pcFunction ? pcFunction->mpcClass : NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The base, an instance of a class template or a member class of one, whose
// member pcSymbol is where a name alone, pcName, finds it: struct D : A<char>
// names A<char>'s X, whose type is worked out with that instance's bindings.
// NULL if pcSymbol is no such member, or is one of the instance in use.
// [class.member.lookup] 5, [temp.inst] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPNames::BaseInstance(CCPPSymbol* pcSymbol, CCPPSyntax* pcName)
{
	CCPPSyntax*				pcNode;
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*				pcClass;
	CCPPClass*				pcBase;
	CCPPScope*				pcScope;

	pcScope = pcSymbol ? pcSymbol->mpcScope : NULL;
	if (pcScope && (pcScope->meKind == CPPSC_Enum))
	{
		//An unscoped enumeration's enumerator is the class's.
		pcScope = pcScope->mpcOwner ? pcScope->mpcOwner->mpcScope : pcScope->mpcParent;
	}
	if (!pcScope || (pcScope->meKind != CPPSC_Class) || !pcScope->mpcOwner || CCPPEnums::IsOutsideTemplates(pcScope->mpcOwner->mpcDeclaration))
	{
		return NULL;
	}
	for (pcBindings = mpcContext->GetBindings(); pcBindings; pcBindings = pcBindings->mpcOuter)
	{
		if (pcBindings->mpcClass && HoldsMembers(pcBindings->mpcClass, pcScope))
		{
			return NULL;
		}
	}
	pcNode = pcName;
	for (pcClass = SurroundingClass(&pcNode); pcClass; pcClass = SurroundingClass(&pcNode))
	{
		pcBase = FindBase(pcClass, NULL, pcScope);
		if (pcBase == pcClass)
		{
			return NULL;
		}
		if (pcBase)
		{
			if ((pcClass->macBases.NumElements() > 1) && IsAmbiguousInBases(pcClass, pcSymbol->mlliName))
			{
				//struct G : A<char>, A<short> names X.  [class.member.lookup] 6
				mpcDiagnostics->ReportOnce(pcName, "The name is a member of more than one of the class's bases");
			}
			return pcBase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The template arguments that a member pcSymbol named alone, pcName, sees:
// those of the instance in use whose member it is, or of the base it is a
// member of (BaseInstance).  NULL if it is no class instance's member.
// [temp.mem] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplateArguments* CCPPNames::MemberBindings(CCPPSymbol* pcSymbol, CCPPSyntax* pcName)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPClass*				pcClass;

	if (!pcSymbol->mpcScope || (pcSymbol->mpcScope->meKind != CPPSC_Class))
	{
		return NULL;
	}
	for (pcBindings = mpcContext->GetBindings(); pcBindings; pcBindings = pcBindings->mpcOuter)
	{
		if (pcBindings->mpcClass && HoldsMembers(pcBindings->mpcClass, pcSymbol->mpcScope))
		{
			return pcBindings;
		}
	}
	pcClass = BaseInstance(pcSymbol, pcName);
	return pcClass ? pcClass->mpcBindings : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the scope is of the class's definition, or its class template's:
// the parser finds the template's members where the instance is of a partial
// specialisation, which it can't tell.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::HoldsMembers(CCPPClass* pcClass, CCPPScope* pcScope)
{
	return pcClass->mpcSymbol && (pcClass->mpcSymbol == pcScope->mpcOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// Class::E::A, the enumerator of a member enum named through its class (a
// scoped enum's are named so) or E::A in its class or one derived from it,
// and in ppcClass the class that declares the enum: S<long>::E::A is
// S<long>'s.  NULL if the name isn't one.
// [dcl.enum] 11, [temp.inst] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::EnumQualifiedEnumerator(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, CCPPClass** ppcClass)
{
	CCPPSyntaxNameComponent*	pcEnum;
	CCPPSymbol*					pcSymbol;
	CCPPSymbol*					pcFound;
	CCPPClass*					pcClass;
	size						uiComponents;

	uiComponents = pcName->macpComponents.NumElements();
	pcEnum = pcName->GetQualifier();
	pcSymbol = pcName->mpcSymbol;
	if (!pcEnum || !pcEnum->mpcSymbol || (pcEnum->mpcSymbol->meKind != CPPSK_Enum) || (pcSymbol && (pcSymbol->meKind != CPPSK_Enumerator)))
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	if (uiComponents >= 3)
	{
		pcClass = ComponentsClass(pcName, uiComponents - 2, pcNode);
	}
	else
	{
		//E::A, E the member of a base or of the instance in use.
		pcClass = BaseInstance(pcEnum->mpcSymbol, pcName);
		pcClass = (pcClass || CCPPEnums::IsOutsideTemplates(pcEnum->mpcSymbol->mpcDeclaration)) ? pcClass : EnclosingInstance(pcEnum->mpcSymbol);
	}
	pcFound = (pcClass && mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode)) ? KnownMember(pcClass, mpcUnit->GetComponentName(pcEnum), CPPSK_Enum, ppcClass) : NULL;
	mpcDiagnostics->EndSilent();
	if (!pcFound)
	{
		*ppcClass = NULL;
		return NULL;
	}
	if (pcSymbol && (pcFound == pcEnum->mpcSymbol))
	{
		return pcSymbol;
	}

	//One defined after the template that names it, or an explicit specialisation's.
	return pcFound->mpcMembers ? pcFound->mpcMembers->FindHere(mpcUnit->GetComponentName(pcName->GetLast())) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// decltype(e)::name where e is of an enumeration: the enumeration's
// enumerator of the name, or NULL; in ppcClass (if given) the class
// instance the enumeration is a member of, whose own it is.
// [dcl.type.simple] 4, [dcl.enum] 11
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPNames::DecltypeEnumerator(CCPPSyntaxName* pcName, CCPPClass** ppcClass)
{
	SCPP65Type*	psEnum;
	SCPP65Type*	psType;
	CCPPSymbol*	pcEnum;
	CCPPSymbol*	pcDefinition;
	CCPPSymbol*	pcSymbol;

	if (!pcName->IsQualifiedByDecltype() || (pcName->macpComponents.NumElements() != 2))
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	psType = mpcDeclarators->GetTypeIdType(((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(0))->mpcType);
	mpcDiagnostics->EndSilent();
	psEnum = psType ? psType->WithoutReference()->Unqualified() : NULL;
	pcEnum = psEnum ? psEnum->pcEnum : NULL;
	if (!pcEnum)
	{
		return NULL;
	}

	//A scoped enumeration's enumerators are its members; one that isn't scoped has them in the scope it is in too.
	pcDefinition = mpcUnit->GetEnums()->Definition(psEnum);
	pcSymbol = pcDefinition->mpcMembers ? pcDefinition->mpcMembers->FindHere(mpcUnit->GetComponentName(pcName->GetLast())) : NULL;
	pcSymbol = pcSymbol ? pcSymbol : ((pcEnum->mpcScope && (pcDefinition == pcEnum)) ? pcEnum->mpcScope->FindHere(mpcUnit->GetComponentName(pcName->GetLast())) : NULL);
	psType = (pcSymbol && (pcSymbol->meKind == CPPSK_Enumerator)) ? mpcUnit->GetEnums()->EnumeratorType(pcSymbol, psEnum->pcEnumClass) : NULL;
	if (!psType || (psType->pcEnum != pcEnum))
	{
		return NULL;
	}
	if (ppcClass)
	{
		*ppcClass = psEnum->pcEnumClass;
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name that isn't a function's is ambiguous: lookup finds two
// different things where it finds it (CCPPScope::IsAmbiguous, or for a
// name qualified by a namespace IsAmbiguousMember).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::IsAmbiguousName(CCPPSyntaxName* pcName)
{
	CCPPSyntaxNameComponent*	pcQualifier;
	int64						lliName;

	if (!pcName->mpcSymbol || pcName->mpcSymbol->IsFunction() || (pcName->GetLast()->meKind != CPPNC_Identifier))
	{
		return false;
	}
	lliName = pcName->mpcSymbol->mlliName;
	pcQualifier = pcName->GetQualifier();
	if (pcQualifier)
	{
		return pcQualifier->mpcSymbol && (pcQualifier->mpcSymbol->meKind == CPPSK_Namespace) && pcQualifier->mpcSymbol->mpcMembers && pcQualifier->mpcSymbol->mpcMembers->IsAmbiguousMember(lliName);
	}
	return !pcName->mbGlobal && pcName->mpcLookup && pcName->mpcLookup->IsAmbiguous(lliName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class or a base has a member function of the name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::HasMember(CCPPClass* pcClass, int64 lliName)
{
	CCPPFunction*	pcFunction;
	size			i;

	if (!mpcUnit->GetClasses()->MembersKnown(pcClass, NULL))
	{
		return false;
	}
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if ((pcFunction->mpcClass == pcClass) && (pcFunction->meKind == CPPFK_Function))
		{
			return true;
		}
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if (HasMember(pcClass->macBases.Get(i)->pcClass, lliName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass (or a base) has an operator function named lliName: a member function, or a member template taking
// uiArguments.  The class is laid out to find out, if it hasn't been: its members and its using-declarations are
// known only then.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::HasOperator(CCPPClass* pcClass, int64 lliName, size uiArguments)
{
	size	i;

	if (lliName == mpcUnit->GetOperatorName(CT_Assignment, false))
	{
		//A base's operator= is hidden by the copy assignment operator every class declares: only the class's own
		//are, and those a using-declaration in it names (using Base::operator=;).  [over.ass] 1, [namespace.udecl] 4
		if (!mpcUnit->GetClasses()->CompleteClass(pcClass, NULL))
		{
			return false;
		}
		for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
		{
			if (pcClass->mapcMembers.GetPtr(i)->mlliName == lliName)
			{
				return true;
			}
		}
		return pcClass->HasUsing(lliName) || mpcBinder->HasOwnMemberTemplate(pcClass, lliName, uiArguments);
	}
	return HasMember(pcClass, lliName) || mpcBinder->HasMemberTemplate(pcClass, lliName, uiArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name looked up in a class is found as different things in
// its bases, neither hidden by one of the class's own (or of a class
// nearer than both): struct C : A, B { } where A and B each have a T, or
// are two instances of the template that has it.  The same class's member
// reached through two bases is one thing, and one in a virtual base of
// another class that has the name is hidden by that class's (there is one
// of the base).  An operator= never is: every class has its own, which
// hides its bases'.  [class.member.lookup] 3 - 6, [over.ass] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::IsAmbiguousInBases(CCPPClass* pcClass, int64 lliName)
{
	CArrayCPPClasses	apcFound;
	CCPPClass*			pcFound;
	size				uiMeanings;
	size				i;
	size				j;
	bool				bHidden;

	mpcUnit->GetStatistics()->Count(CPPCC_BaseWalks);
	if ((pcClass->macBases.NumElements() == 0) || (lliName == CPP_OPERATOR_NAME(CT_Assignment)))
	{
		return false;
	}
	apcFound.Init();
	FindInBases(pcClass, lliName, &apcFound);
	uiMeanings = 0;
	for (i = 0; i < apcFound.NumElements(); i++)
	{
		pcFound = apcFound.GetPtr(i);
		bHidden = false;
		for (j = 0; !bHidden && (j < apcFound.NumElements()); j++)
		{
			bHidden = (j != i) && apcFound.GetPtr(j)->GetVirtualBase(pcFound);
		}
		uiMeanings += bHidden ? 0 : 1;
	}
	apcFound.Kill();
	return uiMeanings > 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The classes whose declaration of a name lookup in a class finds: the
// class itself, whose own hides its bases', as a using-declaration in it
// does (of a base that is a template's parameter, whose member no name of
// the class's stands for), or else each base's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPNames::FindInBases(CCPPClass* pcClass, int64 lliName, CArrayCPPClasses* papcFound)
{
	CCPPScope*	pcScope;
	size		i;

	mpcUnit->GetStatistics()->Count(CPPCC_BaseWalks);
	pcScope = pcClass->mpcSpecifier ? pcClass->mpcSpecifier->mpcScope : ((pcClass->mpcSymbol) ? pcClass->mpcSymbol->mpcMembers : NULL);
	if ((pcScope && pcScope->FindHere(lliName)) || pcClass->HasUsing(lliName))
	{
		if (papcFound->Find(pcClass) == ARRAY_ELEMENT_NOT_FOUND)
		{
			papcFound->Add(pcClass);
		}
		return;
	}
	if (!mpcUnit->GetClasses()->ResolveBases(pcClass, NULL))
	{
		return;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		FindInBases(pcClass->macBases.Get(i)->pcClass, lliName, papcFound);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A name not qualified, in a member function, that the parser found as a
// member of a base of the function's class (a type, a static member, an
// enumerator): an error if more than one of the class's bases has it, as
// lookup in the class then finds more than one.  Fields and functions are
// checked where they are bound (CCPPBinder::HasOneMeaning).
// [class.member.lookup] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::CheckBaseMemberName(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSymbol*		pcSymbol;
	CCPPScope*		pcScope;
	CCPPFunction*	pcFunction;
	CCPPClass*		pcClass;

	pcSymbol = pcName->mpcSymbol;
	pcFunction = mpcContext->GetFunction();
	pcClass = pcFunction ? pcFunction->mpcClass : NULL;
	if (!pcSymbol || !pcClass || (pcName->macpComponents.NumElements() != 1) || !pcSymbol->mpcScope || (pcClass->macBases.NumElements() < 2))
	{
		return true;
	}
	pcScope = pcSymbol->mpcScope;
	if ((pcScope->meKind == CPPSC_Enum) && pcScope->mpcParent)
	{
		//An unscoped enum's enumerator is its class's member.
		pcScope = pcScope->mpcParent;
	}
	if ((pcScope->meKind != CPPSC_Class) || !pcScope->mpcOwner || (pcScope->mpcOwner->meKind != CPPSK_Class) || (pcClass->mpcSymbol == pcScope->mpcOwner))
	{
		return true;
	}
	return !IsAmbiguousInBases(pcClass, pcSymbol->mlliName) || mpcDiagnostics->Error(pcNode, "The name is a member of more than one of the class's bases");
}


//////////////////////////////////////////////////////////////////////////
//
// A<int>::In, where the parser found In in the class template A or in a
// partial or explicit specialisation of it (CCPPParser::SpecialisationType):
// it didn't know which of them the arguments choose, so the class the
// qualifiers name may have no such type.  An error (and false) if it is
// known and hasn't: the name is then no type at all.
// [temp.class.spec.mfunc] 1, [temp.expl.spec] 4, [class.qual] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPNames::CheckSpecialisationMember(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSymbol*	pcSymbol;
	CCPPScope*	pcScope;
	CCPPClass*	pcClass;
	CCPPClass*	pcDeclaring;
	int64		lliName;

	pcSymbol = pcName->mpcSymbol;
	pcScope = (pcSymbol && pcName->GetQualifier()) ? pcSymbol->mpcScope : NULL;
	if (!pcScope || (pcScope->meKind != CPPSC_Class) || !pcScope->mpcOwner || !pcScope->mpcOwner->IsTemplate())
	{
		return true;
	}
	if (pcSymbol->IsTemplate() || pcName->GetLast()->mbTemplateArguments)
	{
		//A member class template, Outer<char>::Pair<long>: its instance is found by its own arguments.
		return true;
	}
	pcClass = QualifyingClass(pcName, pcNode);
	if (!pcClass || !mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode))
	{
		return true;
	}
	lliName = mpcUnit->GetComponentName(pcName->GetLast());
	if (KnownMember(pcClass, lliName, CPPSK_Class, &pcDeclaring) || KnownMember(pcClass, lliName, CPPSK_Typedef, &pcDeclaring) || KnownMember(pcClass, lliName, CPPSK_Enum, &pcDeclaring))
	{
		return true;
	}
	return mpcDiagnostics->Error(pcNode, "The class has no member type of that name");
}

