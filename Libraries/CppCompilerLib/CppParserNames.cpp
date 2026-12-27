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
#include "CTIdentifier.h"
#include "CTString.h"
#include "CTUserLiteral.h"
#include "CppParser.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsNameStart(void)
{
	return IsIdentifier() || Is(CT_ScopeResolution) || Is(CT_operator) || (Is(CT_BitwiseNot) && IsIdentifierAhead(1)) || IsDecltypeQualifier();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether decltype(e):: is next: the type of e as a name's first qualifier,
// decltype(d)::s.  [expr.prim.general] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsDecltypeQualifier(void)
{
	SCPPTentative	sTentative;
	bool			bQualifier;

	if (!Is(CT_decltype) || !IsAhead(1, CT_OpenRoundBracket))
	{
		return false;
	}
	BeginTentative(&sTentative);
	Next();
	bQualifier = SkipBalanced() && Is(CT_ScopeResolution);
	return EndTentative(&sTentative, bQualifier);
}


//////////////////////////////////////////////////////////////////////////
//
// The qualifier decltype(e):: of a name, as its first component.  What
// follows is found in a type the parser doesn't know, as a template
// parameter's members are.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPParser::ParseDecltypeQualifier(CCPPSyntaxName* pcName)
{
	CCPPSyntaxNameComponent*		pcComponent;
	CCPPSyntaxDecltypeSpecifier*	pcDecltype;

	pcComponent = mpcMemory->Create<CCPPSyntaxNameComponent>(pcName);
	pcComponent->miFirstToken = CurrentToken();
	pcComponent->meKind = CPPNC_Decltype;
	pcDecltype = ParseDecltypeSpecifier(pcComponent, CT_decltype, false);
	if (!pcDecltype || !Expect(CT_ScopeResolution))
	{
		return NULL;
	}
	pcComponent->mpcType = WrapTypeSpecifier(pcComponent, pcDecltype);
	pcComponent->miLastToken = pcDecltype->miLastToken;
	pcName->macpComponents.Add(pcComponent);
	return pcComponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPParser::ParseName(CCPPSyntax* pcParent, bool bDeclaration, CCPPScope** ppcQualifier)
{
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPScope*					pcScope;
	CCPPSymbol*					pcSymbol;
	bool						bQualified;
	bool						bDependent;
	bool						bTemplateKeyword;
	bool						bTemplate;
	int64						lliName;
	SCPPTentative				sTentative;
	bool						bArguments;
	bool						bMember;
	ECPPLookup					eLast;
	ECPPLookup					eLookup;
	bool						bTypeOnly;

	//id-expression: [::] nested-name-specifier unqualified-id, looked up as it is read.  [basic.lookup.qual]
	bMember = mbMemberName;
	mbMemberName = false;
	eLast = meNameLookup;
	meNameLookup = CPPL_Ordinary;
	bTypeOnly = IsAhead(-1, CT_typename) || IsAhead(-1, CT_new);
	pcName = mpcMemory->Create<CCPPSyntaxName>(pcParent);
	pcName->miFirstToken = CurrentToken();
	pcScope = NULL;
	bQualified = false;
	bDependent = false;
	if (Accept(CT_ScopeResolution))
	{
		pcName->mbGlobal = true;
		pcScope = mpcSymbols->GetGlobalScope();
		bQualified = true;
	}
	else if (IsDecltypeQualifier())
	{
		if (!ParseDecltypeQualifier(pcName))
		{
			return NULL;
		}
		bQualified = true;
		bDependent = true;
	}

	for (;;)
	{
		//X::template Y<...>, and p->template Y<...> after . or ->.  [temp.names] 4
		bTemplateKeyword = false;
		if ((bQualified || (bMember && (pcName->macpComponents.NumElements() == 0))) && Accept(CT_template))
		{
			bTemplateKeyword = true;
		}

		if (IsIdentifier())
		{
			pcComponent = mpcMemory->Create<CCPPSyntaxNameComponent>(pcName);
			pcComponent->miFirstToken = CurrentToken();
			pcComponent->meKind = CPPNC_Identifier;
			pcComponent->mbTemplateKeyword = bTemplateKeyword;
			pcComponent->miName = CurrentToken();
			lliName = GetIdentifier();

			//A name before :: is a namespace's or a type's: a variable of the name doesn't hide it.  [basic.lookup.qual] 1
			eLookup = IsAhead(1, CT_ScopeResolution) ? CPPL_Type : eLast;
			if (bDependent || (bMember && !bQualified && !IsAhead(1, CT_ScopeResolution)))
			{
				//A member name after . or -> is a member of a type the parser doesn't know, unless it qualifies a name,
				//as in p->CBase::f().
				pcSymbol = NULL;
			}
			else if (pcScope)
			{
				pcSymbol = pcScope->FindMember(lliName, eLookup);
				if (pcName->macpComponents.NumElements() > 0)
				{
					pcSymbol = SpecialisationMember((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(pcName->macpComponents.NumElements() - 1), lliName, eLookup, pcSymbol, bDeclaration, bTypeOnly || IsIdentifierAhead(1));
				}
			}
			else
			{
				pcSymbol = BaseMember(pcName, lliName, eLookup, mpcScope->Find(lliName, eLookup));
			}
			pcComponent->mpcSymbol = pcSymbol;
			Resolve(CurrentToken(), pcSymbol, pcSymbol ? CPPTR_Reference : CPPTR_Unresolved);
			Next();

			if (Is(CT_LessThan))
			{
				bTemplate = bTemplateKeyword || (pcSymbol && pcSymbol->HasTemplate());
				if (!bTemplate && !pcSymbol && !bDeclaration)
				{
					//An unknown name, as a member of a dependent or unknown type, is a template if what follows the
					//'<' is a template argument list followed by a call's arguments or by '::'.  s.a < b && (void*)p > q
					//is not one: (void*) is no argument.  Nor is anything compared with a type: s.size<char> is a member
					//variable template's instance.
					BeginTentative(&sTentative);
					bArguments = ParseTemplateArguments(pcComponent);
					bArguments = bArguments && (HasTypeArgument(pcComponent) || Is(CT_ScopeResolution) || SkipCallArguments(pcComponent));
					bTemplate = EndTentative(&sTentative, bArguments);
					pcComponent->macpTemplateArguments.ReInit();
					pcComponent->mbTemplateArguments = false;
				}

				if (bTemplate)
				{
					if (!ParseTemplateArguments(pcComponent))
					{
						return NULL;
					}
				}
			}
		}
		else if (Is(CT_BitwiseNot) && IsIdentifierAhead(1))
		{
			//A destructor: ~X.
			pcComponent = mpcMemory->Create<CCPPSyntaxNameComponent>(pcName);
			pcComponent->miFirstToken = CurrentToken();
			pcComponent->meKind = CPPNC_Destructor;
			Next();
			pcComponent->miName = CurrentToken();
			lliName = GetIdentifier();
			pcSymbol = bDependent ? NULL : (pcScope ? pcScope->FindMember(lliName) : mpcScope->Find(lliName));
			pcComponent->mpcSymbol = pcSymbol;
			Resolve(CurrentToken(), pcSymbol, pcSymbol ? CPPTR_Reference : CPPTR_Unresolved);
			Next();
			if (Is(CT_LessThan) && pcSymbol && pcSymbol->HasTemplate())
			{
				if (!ParseTemplateArguments(pcComponent))
				{
					return NULL;
				}
			}
		}
		else if (Is(CT_operator))
		{
			pcComponent = ParseOperatorName(pcName, QualifyingScope(pcName->GetLast(), pcScope));
			if (!pcComponent)
			{
				return NULL;
			}
			pcComponent->mbTemplateKeyword = bTemplateKeyword;
			pcSymbol = NULL;
		}
		else
		{
			Error("Expected a name.");
			return NULL;
		}

		pcComponent->miLastToken = PreviousToken();
		pcName->macpComponents.Add(pcComponent);

		//X::* is a pointer to member, not part of the name.
		if ((pcComponent->meKind == CPPNC_Identifier) && Is(CT_ScopeResolution) && !IsAhead(1, CT_Multiply))
		{
			Next();
			bQualified = true;
			if (bDependent || !pcSymbol || !pcSymbol->mpcMembers)
			{
				//A template parameter, an unknown name or an incomplete class: what follows can't be looked up.
				bDependent = true;
				pcScope = NULL;
			}
			else
			{
				pcScope = pcSymbol->mpcMembers;
			}
			continue;
		}
		break;
	}

	pcName->mpcSymbol = pcComponent->mpcSymbol;
	pcName->mpcLookup = pcScope ? pcScope : mpcScope;
	if (ppcQualifier)
	{
		*ppcQualifier = bQualified ? QualifyingScope(pcName->GetQualifier(), pcScope) : NULL;
	}
	pcName->miLastToken = PreviousToken();
	return pcName;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token on its own names an operator function [over.oper].  () and
// [] are two tokens, and new and delete are words: ParseOperatorName takes
// those itself.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOverloadableOperator(CCPPToken* pcToken)
{
	ECppTokens	eToken;

	if (!pcToken->IsReservedWord())
	{
		return false;
	}
	eToken = ((CCTReservedWord*)pcToken)->GetToken();
	switch (eToken)
	{
	case CT_OpenRoundBracket:
	case CT_CloseRoundBracket:
	case CT_OpenCurlyBracket:
	case CT_CloseCurlyBracket:
	case CT_OpenSquareBracket:
	case CT_CloseSquareBracket:
	case CT_ScopeResolution:
	case CT_QuestionMark:
	case CT_Colon:
	case CT_SemiColon:
	case CT_Member:
	case CT_MemberFunctionPointerIndirection:
	case CT_Elipsis:
		return false;
	default:
		return eToken < CT_Hash;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token is "", the string a literal operator's name is made of.
//
//////////////////////////////////////////////////////////////////////////
static bool IsEmptyString(CCPPToken* pcToken)
{
	return pcToken && pcToken->IsString() && (((CCTString*)pcToken)->mszEnd - ((CCTString*)pcToken)->mszStart == 1) && (*((CCTString*)pcToken)->mszStart == '"');
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the template arguments just parsed for the component is a
// type: no expression is, so the '<' before them wasn't less than.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::HasTypeArgument(CCPPSyntaxNameComponent* pcComponent)
{
	size	i;

	for (i = 0; i < pcComponent->macpTemplateArguments.NumElements(); i++)
	{
		if (pcComponent->macpTemplateArguments.GetPtr(i)->GetKind() == CPPS_TypeId)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves past a call's arguments, from the '(' to after the ')'; false if
// what is there isn't that.  For looking ahead in a tentative parse, which
// takes back what it made.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::SkipCallArguments(CCPPSyntax* pcParent)
{
	CArraySyntax	apcArguments;
	bool			bNoGreater;
	bool			bArguments;

	if (!Accept(CT_OpenRoundBracket))
	{
		return false;
	}
	bNoGreater = mbNoGreater;
	mbNoGreater = false;
	apcArguments.Init();
	bArguments = ParseExpressionList(&apcArguments, pcParent, CT_CloseRoundBracket) && Accept(CT_CloseRoundBracket);
	apcArguments.Kill();
	mbNoGreater = bNoGreater;
	return bArguments;
}


//////////////////////////////////////////////////////////////////////////
//
// The operator or conversion function a name ends with, a member of
// pcQualifierScope (the A of A::operator I()) or NULL for an unqualified
// name.
//
//////////////////////////////////////////////////////////////////////////
//noinspection FeatureEnvy: it makes the component from the parser's tokens, which a CCPPSyntaxNameComponent knows nothing of.
CCPPSyntaxNameComponent* CCPPParser::ParseOperatorName(CCPPSyntax* pcParent, CCPPScope* pcQualifierScope)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPToken*					pcToken;

	//operator+, operator(), operator new[] and conversion functions, operator const char*.  [over.oper] [class.conv.fct]
	pcComponent = mpcMemory->Create<CCPPSyntaxNameComponent>(pcParent);
	pcComponent->miFirstToken = CurrentToken();
	Expect(CT_operator);

	pcToken = Peek(0);
	if (!pcToken)
	{
		Error("Expected an operator.");
		return NULL;
	}

	if (pcToken->Is(CT_new) || pcToken->Is(CT_delete))
	{
		pcComponent->meKind = CPPNC_Operator;
		pcComponent->miName = CurrentToken();
		Next();
		if (Is(CT_OpenSquareBracket) && IsAhead(1, CT_CloseSquareBracket))
		{
			Next();
			Next();
		}
	}
	else if ((pcToken->Is(CT_OpenRoundBracket) && IsAhead(1, CT_CloseRoundBracket)) || (pcToken->Is(CT_OpenSquareBracket) && IsAhead(1, CT_CloseSquareBracket)))
	{
		pcComponent->meKind = CPPNC_Operator;
		pcComponent->miName = CurrentToken();
		Next();
		Next();
	}
	else if (IsOverloadableOperator(pcToken))
	{
		pcComponent->meKind = CPPNC_Operator;
		pcComponent->miName = CurrentToken();
		Next();
	}
	else if ((IsEmptyString(pcToken) && Peek(1) && Peek(1)->IsIdentifier()) || (pcToken->IsUserString() && IsEmptyString(((CCTUserLiteral*)pcToken)->mpcLiteral)))
	{
		//operator "" _k and operator ""_k: a literal operator, named by its suffix.  [over.literal] 1
		pcComponent->meKind = CPPNC_Literal;
		if (pcToken->IsString())
		{
			Next();
		}
		pcComponent->miName = CurrentToken();
		Next();
	}
	else
	{
		pcComponent->meKind = CPPNC_Conversion;
		pcComponent->mpcType = ParseConversionTypeId(pcComponent, pcQualifierScope);
		if (!pcComponent->mpcType)
		{
			return NULL;
		}
	}
	if ((pcComponent->meKind != CPPNC_Conversion) && Is(CT_LessThan) && !ParseTemplateArguments(pcComponent))
	{
		//operator+<int>: nothing but its template arguments can follow the name with a '<'.  [temp.names] 1
		return NULL;
	}
	pcComponent->miLastToken = PreviousToken();
	return pcComponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ParseTemplateArguments(CCPPSyntaxNameComponent* pcComponent)
{
	CCPPSyntax*							pcArgument;
	CCPPSyntaxPackExpansionExpression*	pcPack;
	bool								bNoGreater;

	//< template-argument-list >  The first '>' that isn't nested ends the list.  [temp.names]
	if (!Expect(CT_LessThan))
	{
		return false;
	}
	pcComponent->mbTemplateArguments = true;
	bNoGreater = mbNoGreater;
	mbNoGreater = true;

	while (!IsCloseAngle())
	{
		pcArgument = ParseTemplateArgument(pcComponent);
		if (!pcArgument)
		{
			mbNoGreater = bNoGreater;
			return false;
		}

		//T... and T*...: the abstract declarator took the ellipsis, which expands the whole argument.  [temp.variadic] 5
		if ((pcArgument->GetKind() == CPPS_TypeId) && ((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator && ((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator->mbPack)
		{
			((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator->mbPack = false;
			((CCPPSyntaxTypeId*)pcArgument)->mbPack = true;
		}
		if (Is(CT_Elipsis))
		{
			if (pcArgument->GetKind() == CPPS_TypeId)
			{
				((CCPPSyntaxTypeId*)pcArgument)->mbPack = true;
			}
			else
			{
				pcPack = mpcMemory->Create<CCPPSyntaxPackExpansionExpression>(pcComponent);
				pcPack->mpcPattern = pcArgument;
				pcArgument->mpcParent = pcPack;
				pcPack->SetTokens(pcArgument->miFirstToken, CurrentToken());
				pcArgument = pcPack;
			}
			Next();
		}
		pcComponent->macpTemplateArguments.Add(pcArgument);

		if (!Accept(CT_Comma))
		{
			break;
		}
	}

	mbNoGreater = bNoGreater;
	if (!AcceptCloseAngle())
	{
		return Error("Expected '>'.");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::ParseTemplateArgument(CCPPSyntax* pcParent)
{
	CCPPSyntax*	pcArgument;

	//The arguments nested in this one are decided once (when this one is decided), not again when it is parsed.
	miTemplateArguments++;
	pcArgument = IsTypeIdArgument() ? (CCPPSyntax*)ParseTypeId(pcParent) : ParseConditionalExpression(pcParent);
	miTemplateArguments--;
	if (miTemplateArguments == 0)
	{
		mcTypeIdArguments.Kill();
		mcTypeIdArguments.Init();
	}
	return pcArgument;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the template argument next is a type-id: one that could be is.
// [temp.arg] 2  The decision is kept for the argument's first token while
// template arguments are being parsed (ParseTemplateArgument).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsTypeIdArgument(void)
{
	SCPPTentative		sTentative;
	CCPPSyntaxTypeId*	pcType;
	int64				lliToken;
	bool*				pbKept;
	bool				bType;

	//Kept before IsTypeIdStart, which looks the name up by parsing it (and the arguments nested in it).
	lliToken = CurrentToken();
	pbKept = mcTypeIdArguments.Get(lliToken);
	if (pbKept)
	{
		return *pbKept;
	}
	bType = false;
	if (IsTypeIdStart())
	{
		BeginTentative(&sTentative);
		pcType = ParseTypeId(NULL);
		bType = EndTentative(&sTentative, pcType && (Is(CT_Comma) || IsCloseAngle() || Is(CT_Elipsis)));
	}
	mcTypeIdArguments.Put(lliToken, &bType);
	return bType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::LookupNameAhead(int* piLength)
{
	SCPPTentative		sTentative;
	CCPPSyntaxName*		pcName;
	CCPPSymbol*			pcSymbol;

	//The symbol the name that is next refers to.  Nothing is consumed.
	BeginTentative(&sTentative);
	pcName = ParseName(NULL, false, NULL);
	pcSymbol = pcName ? pcName->mpcSymbol : NULL;
	if (piLength)
	{
		*piLength = CurrentToken() - sTentative.sPosition.iToken;
	}
	EndTentative(&sTentative, true);
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// What Qualifier::Name is where the class template Qualifier names declares
// pcSymbol of the name (NULL for none).  A<long> written as an explicit
// specialisation's name is that specialisation, whose member is a type or
// isn't whatever the template's is.  Of any other instance a specialisation
// may be chosen that the parser can't tell (SpecialisationType): its type is
// what is meant where the template has nothing of the name, or something
// that is no type where only a type can be (bTypeOnly): after typename or
// new, or before a declarator's name.  Not where the name is being declared
// (bDeclaration), which is a member of the class its qualifier writes.  (One
// a specialisation declares otherwise is UnbindSpecialisedMembers'.)
// [temp.expl.spec] 4, 5, [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::SpecialisationMember(CCPPSyntaxNameComponent* pcQualifier, int64 lliName, ECPPLookup eLookup, CCPPSymbol* pcSymbol, bool bDeclaration, bool bTypeOnly)
{
	CCPPScope*		pcScope;
	CCPPSymbol*		pcMember;

	pcScope = WrittenSpecialisationScope(pcQualifier, bDeclaration);
	if (pcScope)
	{
		pcMember = pcScope->FindMember(lliName, eLookup);
		return (pcMember || bDeclaration) ? pcMember : pcSymbol;
	}
	if (bDeclaration || (pcSymbol && (pcSymbol->IsType() || pcSymbol->IsTemplate() || !bTypeOnly)))
	{
		return pcSymbol;
	}
	pcMember = SpecialisationType(pcQualifier, lliName);
	if (!pcMember && pcQualifier->mpcSymbol && pcQualifier->mpcSymbol->mpcMembers)
	{
		//D::Y, of a class derived from an instance.
		pcMember = FindSpecialisedBaseMember(pcQualifier->mpcSymbol->mpcMembers, lliName, 0);
		pcMember = (pcMember && (pcMember->IsType() || pcMember->IsTemplate())) ? pcMember : NULL;
	}
	pcMember = pcMember ? pcMember : InstanceBaseType(pcQualifier, lliName, bTypeOnly);
	return pcMember ? pcMember : pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// D<int>::type, where D's base depends on its parameters (S<T>, or T
// itself): the type of the name that the base declares, or NULL.  What is
// written is an instance, which has the base's members, and says so with no
// typename; D<T>::type in a template of T isn't one, nor is D::type in D.
// Through a typedef of the instance it is the same.  [temp.res] 2, 3,
// [temp.dep.type] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::InstanceBaseType(CCPPSyntaxNameComponent* pcInstance, int64 lliName, bool bTypeOnly)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPScope*					pcMembers;
	int							i;

	for (i = 0; pcInstance && !pcInstance->mbTemplateArguments && (i < MAX_LOOKUP_DEPTH); i++)
	{
		pcSpecifiers = (pcInstance->mpcSymbol && (pcInstance->mpcSymbol->meKind == CPPSK_Typedef)) ? pcInstance->mpcSymbol->DeclSpecifiers() : NULL;
		pcInstance = pcSpecifiers ? SpecifiersComponent(pcSpecifiers) : NULL;
	}
	pcMembers = (pcInstance && pcInstance->mbTemplateArguments && pcInstance->mpcSymbol) ? pcInstance->mpcSymbol->mpcMembers : NULL;
	if (!pcMembers || pcInstance->NamesTemplateParameter())
	{
		return NULL;
	}
	return DependentBaseType(pcMembers, pcInstance, lliName, bTypeOnly, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the name that a base of the class that depends on a template
// parameter declares, or NULL.  pcInstance is the instance of the class, or
// NULL for a base's own, whose arguments aren't known here.  Which
// definition the base's arguments choose isn't either: where one of the
// base's template declares the name as no type, it is a type only where
// nothing else can be (bTypeOnly).
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::DependentBaseType(CCPPScope* pcClass, CCPPSyntaxNameComponent* pcInstance, int64 lliName, bool bTypeOnly, int iDepth)
{
	CCPPSyntaxClassSpecifier**	ppcClass;
	CCPPSyntaxNameComponent*	pcArgument;
	CCPPScope*					pcBase;
	CCPPScope*					pcMembers;
	CCPPSymbol*					pcFound;
	CCPPSymbol*					pcMember;
	CCPPSyntaxBaseSpecifier*	pcSpecifier;
	size						i;
	size						j;
	bool						bOther;

	for (i = 0; (i < pcClass->mapcBases.NumElements()) && (iDepth < MAX_LOOKUP_DEPTH); i++)
	{
		if (!pcClass->IsDependentBase(i))
		{
			continue;
		}
		pcBase = pcClass->mapcBases.GetPtr(i);
		pcMember = pcBase->FindMember(lliName, CPPL_Type);
		bOther = !pcMember && pcBase->FindMember(lliName, CPPL_Ordinary);
		for (j = 0; pcBase->mpcOwner && (j < masSpecialisationScopes.NumElements()); j++)
		{
			pcMembers = masSpecialisationScopes.Get(j)->pcScope;
			if (pcMembers->mpcOwner == pcBase->mpcOwner)
			{
				pcFound = pcMembers->FindMember(lliName, CPPL_Type);
				pcMember = pcMember ? pcMember : pcFound;
				bOther |= !pcFound && pcMembers->FindMember(lliName, CPPL_Ordinary);
			}
		}
		pcMember = pcMember ? pcMember : DependentBaseType(pcBase, NULL, lliName, bTypeOnly, iDepth + 1);
		if (pcMember || bOther)
		{
			return (bOther && !bTypeOnly) ? NULL : pcMember;
		}
	}

	//A base that is a template parameter, struct D : T { }, or of one, C<T>: the instance's argument for it (each of a
	//pack's).
	ppcClass = (pcInstance && (pcClass->meKind == CPPSC_Class)) ? mcDerivedClasses.Get((int64)(size)pcClass) : NULL;
	for (i = 0; ppcClass && (i < (*ppcClass)->macpBases.NumElements()); i++)
	{
		pcSpecifier = (CCPPSyntaxBaseSpecifier*)(*ppcClass)->macpBases.GetPtr(i);
		for (j = ParameterIndex(pcSpecifier->mpcName); j < pcInstance->macpTemplateArguments.NumElements(); j++)
		{
			pcArgument = TypeComponent(pcInstance->macpTemplateArguments.GetPtr(j));
			pcMembers = (pcArgument && pcArgument->mpcSymbol) ? pcArgument->mpcSymbol->mpcMembers : NULL;
			pcMember = pcMembers ? pcMembers->FindMember(lliName, CPPL_Ordinary) : NULL;
			pcMember = pcMembers ? SpecialisationMember(pcArgument, lliName, CPPL_Ordinary, pcMember, false, bTypeOnly) : NULL;
			if (pcMember)
			{
				return (pcMember->IsType() || pcMember->IsTemplate()) ? pcMember : NULL;
			}
			if (!pcSpecifier->mbPack)
			{
				break;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its template's parameters a base's name names, T or the C of
// C<T>: MAX_SIZE if it names none.
//
//////////////////////////////////////////////////////////////////////////
size CCPPParser::ParameterIndex(CCPPSyntaxName* pcName)
{
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntax*						pcDeclared;
	size							i;

	if (!pcName || pcName->IsQualified() || !pcName->mpcSymbol || !pcName->mpcSymbol->IsTemplateParameter())
	{
		return MAX_SIZE;
	}
	pcDeclared = pcName->mpcSymbol->mpcDeclaration;
	if (!pcDeclared || !pcDeclared->mpcParent || (pcDeclared->mpcParent->GetKind() != CPPS_TemplateDeclaration))
	{
		return MAX_SIZE;
	}
	pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcDeclared->mpcParent;
	for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
	{
		if (pcTemplate->macpParameters.GetPtr(i) == pcDeclared)
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The last part of the name of the class a template argument is, or of the
// class template given for a template template parameter; NULL for any other
// argument.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPParser::TypeComponent(CCPPSyntax* pcArgument)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	if (pcArgument->GetKind() != CPPS_TypeId)
	{
		return NULL;
	}
	pcDeclarator = ((CCPPSyntaxTypeId*)pcArgument)->mpcDeclarator;
	if (pcDeclarator && ((pcDeclarator->NumPointers() > 0) || (pcDeclarator->macpSuffixes.NumElements() > 0) || pcDeclarator->mpcNested))
	{
		return NULL;
	}
	return SpecifiersComponent(((CCPPSyntaxTypeId*)pcArgument)->mpcSpecifiers);
}


//////////////////////////////////////////////////////////////////////////
//
// The last part of the name of the class a declaration's specifiers name,
// or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPParser::SpecifiersComponent(CCPPSyntaxDeclSpecifiers* pcSpecifiers)
{
	CCPPSyntaxName*	pcName;

	if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_NamedTypeSpecifier))
	{
		return NULL;
	}
	pcName = ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName;
	return pcName ? pcName->GetLast() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Once the unit is parsed, and every specialisation in it is known, each
// name in the nodes from uiSyntax on that a specialisation declares
// otherwise than its class template (UnbindSpecialisedMember).
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::UnbindSpecialisedMembers(size uiSyntax)
{
	CCPPSyntax*	pcSyntax;
	size		i;

	if (masSpecialisationScopes.NumElements() == 0)
	{
		return;
	}
	for (i = uiSyntax; i < mpcMemory->NumSyntaxes(); i++)
	{
		pcSyntax = mpcMemory->GetSyntax(i);
		if (pcSyntax->GetKind() == CPPS_Name)
		{
			UnbindSpecialisedMember((CCPPSyntaxName*)pcSyntax);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// B<T>::k of an expression or a type, which was found in the class template
// B where the name was read: if a specialisation of B, wherever it is
// written, declares a k that is something else, only the instance the
// arguments choose says what it is, and the name has no symbol from there
// on, as T::k has none.  What each token was found to be stays.
// [temp.class.spec] 1, [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::UnbindSpecialisedMember(CCPPSyntaxName* pcName)
{
	CCPPSyntaxNameComponent*	pcComponent;
	ECPPMemberWanted			eWanted;
	ECPPMemberWanted			eLast;
	size						uiComponents;
	size						i;

	uiComponents = pcName->macpComponents.NumElements();
	if ((uiComponents < 2) || !pcName->mpcSymbol || !pcName->mpcParent)
	{
		return;
	}
	if (pcName->mpcParent->GetKind() == CPPS_IdExpression)
	{
		eLast = CPPMW_Value;
	}
	else if (pcName->mpcParent->GetKind() == CPPS_NamedTypeSpecifier)
	{
		eLast = CPPMW_Type;
	}
	else
	{
		return;
	}
	for (i = 1; i < uiComponents; i++)
	{
		pcComponent = pcName->GetComponent(i);
		eWanted = (i + 1 == uiComponents) ? eLast : CPPMW_Qualifier;
		if (pcComponent->mpcSymbol && !WrittenSpecialisationScope(pcName->GetComponent(i - 1), false) && IsSpecialisedMember(pcName->GetComponent(i - 1), pcComponent->mpcSymbol, eWanted))
		{
			break;
		}
	}
	if (i == uiComponents)
	{
		return;
	}
	for (; i < uiComponents; i++)
	{
		pcName->GetComponent(i)->mpcSymbol = NULL;
	}
	pcName->mpcSymbol = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcSymbol, a member of the class template pcQualifier names an
// instance of (or of a base of the class it names), may be another member:
// one a specialisation of the template declares (IsOtherMember).
// [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsSpecialisedMember(CCPPSyntaxNameComponent* pcQualifier, CCPPSymbol* pcSymbol, ECPPMemberWanted eWanted)
{
	CCPPScope*	pcScope;
	CCPPSymbol*	pcTemplate;
	size		i;

	pcTemplate = QualifyingTemplate(pcQualifier);
	for (i = 0; pcTemplate && (i < masSpecialisationScopes.NumElements()); i++)
	{
		pcScope = masSpecialisationScopes.Get(i)->pcScope;
		if ((pcScope->mpcOwner == pcTemplate) && IsOtherMember(pcScope->FindMember(pcSymbol->mlliName), pcSymbol, eWanted))
		{
			return true;
		}
	}
	pcScope = pcQualifier->mpcSymbol ? pcQualifier->mpcSymbol->mpcMembers : NULL;
	if (!pcScope || pcScope->FindHere(pcSymbol->mlliName))
	{
		return false;
	}
	//D::k, of a class derived from an instance.
	return IsOtherMember(FindSpecialisedBaseMember(pcScope, pcSymbol->mlliName, 0), pcSymbol, eWanted);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member a specialisation declares (NULL for none) is another
// than its template's, pcSymbol, for what the name is wanted for.  A value
// is, but not one function for another, as a call finds the instance's by
// its name.  A type of the same kind is found in the instance too, but what
// is qualified by it isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsOtherMember(CCPPSymbol* pcMember, CCPPSymbol* pcSymbol, ECPPMemberWanted eWanted)
{
	if (!pcMember || (pcMember == pcSymbol) || (pcMember->IsType() != (eWanted != CPPMW_Value)))
	{
		return false;
	}
	switch (eWanted)
	{
	case CPPMW_Value:
		return (pcMember->meKind != pcSymbol->meKind) || ((pcMember->meKind != CPPSK_Function) && !pcMember->IsTemplate());
	case CPPMW_Type:
		return pcMember->meKind != pcSymbol->meKind;
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what was found for a name is only what a class template declares,
// B<T>::k for a T the instance gives, in no member of B: a specialisation of
// B may have a value of the name where the template has a type, so without
// typename it isn't taken for one.  [temp.res] 2, 3, [temp.dep.type] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsUnknownMember(CCPPSyntaxName* pcName)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSymbol*					pcTemplate;
	size						i;

	for (i = 0; i + 1 < pcName->macpComponents.NumElements(); i++)
	{
		pcComponent = pcName->GetComponent(i);
		pcTemplate = pcComponent->mbTemplateArguments ? QualifyingTemplate(pcComponent) : NULL;
		if (pcTemplate && pcComponent->NamesTemplateParameter() && !IsInTemplate(pcTemplate))
		{
			return true;
		}
	}
	return false;
}


//Walks an expression for a name whose type depends on a template parameter: a parameter's, or one declared with it.
class CCPPDependentNameFinder : public CCPPSyntaxChildVisitor
{
public:
	bool	mbFound;

	CCPPDependentNameFinder(void) { mbFound = false; }
	void	Visit(CCPPSyntax* pcChild) override
	{
		if (!mbFound)
		{
			pcChild->VisitFields(this);
		}
	}
	void	SymbolField(CCPPSymbol** ppcSymbol) override
	{
		CCPPSyntaxDeclSpecifiers*	pcSpecifiers;

		pcSpecifiers = *ppcSymbol ? (*ppcSymbol)->DeclSpecifiers() : NULL;
		mbFound |= *ppcSymbol && ((*ppcSymbol)->IsTemplateParameter() || (pcSpecifiers && pcSpecifiers->NamesTemplateParameter()));
	}
};


//////////////////////////////////////////////////////////////////////////
//
// An error where a name taken as a type needs typename and hasn't it.  It
// is still the type it was meant to be, so nothing else is said of it.
// [temp.res] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckTypename(CCPPSyntaxName* pcName)
{
	if ((miTentative == 0) && !IsSkimming(pcName->miFirstToken) && NeedsTypename(pcName))
	{
		ErrorAt(pcName->miFirstToken, (char*)"A type that is a member of what depends on a template parameter needs typename before it");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a qualified name where a declaration's type is written needs
// typename before it: a member of what depends on a template parameter,
// T::X or D<T>::X, but for one that the class template being defined, or a
// base of it that is known, has.  (A base and a constructor's initialiser of
// one, which are only ever types, and a class or enum after its key, aren't
// asked.)  [temp.res] 3, 5, [temp.dep.type] 1, 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::NeedsTypename(CCPPSyntaxName* pcName)
{
	CCPPDependentNameFinder	cFinder;
	size					uiQualifiers;
	bool					bCurrent;

	if (((miTemplates == 0) && ((mpcScope->meKind != CPPSC_Template) || (mpcScope->mcSymbols.NumElements() == 0))) || (pcName->macpComponents.NumElements() < 2))
	{
		//(Not in a template, nor in its parameters after the first.)
		return false;
	}
	if (pcName->IsQualifiedByDecltype())
	{
		cFinder.Visit(pcName->GetComponent(0));
		return cFinder.mbFound;
	}
	uiQualifiers = pcName->macpComponents.NumElements() - 1;
	return IsUnknownQualifier(pcName, uiQualifiers, 0, &bCurrent) || (bCurrent && !pcName->mpcSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the first uiQualifiers parts of a name name depends on a
// template parameter, and isn't the current instantiation (*pbCurrent when
// it is): a parameter, an instance of arguments that name one, a class, or
// an instance of a member template, in the class template being defined that
// isn't being defined itself, or a typedef of one.  [temp.dep.type] 1, 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsUnknownQualifier(CCPPSyntaxName* pcName, size uiQualifiers, int iDepth, bool* pbCurrent)
{
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSymbol*					pcSymbol;
	CCPPSymbol*					pcTemplate;
	CCPPSyntaxName*				pcNamed;
	size						i;
	bool						bInstance;

	*pbCurrent = false;
	bInstance = false;
	for (i = 0; i < uiQualifiers; i++)
	{
		pcComponent = pcName->GetComponent(i);
		pcSymbol = pcComponent->mpcSymbol;
		if (!pcSymbol)
		{
			//A member of the class being defined, from a base that only the instance knows, or no name at all.
			return *pbCurrent;
		}
		if (pcSymbol->IsTemplateParameter())
		{
			return true;
		}
		if (pcComponent->mbTemplateArguments)
		{
			pcTemplate = QualifyingTemplate(pcComponent);
			*pbCurrent = pcComponent->NamesTemplateParameter() || (!bInstance && pcTemplate && pcTemplate->mpcMembers && pcTemplate->mpcMembers->IsInClassTemplate());
			bInstance = !*pbCurrent;
			if (*pbCurrent && !IsCurrentInstance(pcComponent))
			{
				return true;
			}
			continue;
		}
		pcSpecifiers = (pcSymbol->meKind == CPPSK_Typedef) ? pcSymbol->DeclSpecifiers() : NULL;
		pcNamed = (pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_NamedTypeSpecifier)) ? ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName : NULL;
		if (pcNamed)
		{
			if (bInstance || (iDepth >= MAX_LOOKUP_DEPTH))
			{
				continue;
			}
			if (IsUnknownQualifier(pcNamed, pcNamed->macpComponents.NumElements(), iDepth + 1, pbCurrent))
			{
				return true;
			}
			bInstance = !*pbCurrent;
			continue;
		}
		*pbCurrent = pcSymbol->mpcMembers && IsDefining(pcSymbol);
		if (!*pbCurrent && !bInstance && pcSymbol->mpcMembers && pcSymbol->mpcMembers->IsInClassTemplate())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an instance written with arguments that name a template parameter
// is the class template being defined, or the partial specialisation:
// A<T> in A, its arguments A's own parameters in their order, or as the
// specialisation writes them.  [temp.dep.type] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsCurrentInstance(CCPPSyntaxNameComponent* pcComponent)
{
	SCPPSpecialisationScope*	psSpecialisation;
	CCPPSymbol*					pcTemplate;
	CCPPScope*					pcScope;
	CCPPScope*					pcOutside;
	size						i;

	pcTemplate = QualifyingTemplate(pcComponent);
	pcOutside = NULL;
	for (pcScope = mpcScope; pcTemplate && pcScope; pcScope = NextLookupScope(pcScope, &pcOutside))
	{
		if ((pcScope->meKind != CPPSC_Class) || (pcScope->mpcOwner != pcTemplate))
		{
			continue;
		}
		psSpecialisation = NULL;
		for (i = 0; !psSpecialisation && (i < masSpecialisationScopes.NumElements()); i++)
		{
			psSpecialisation = (masSpecialisationScopes.Get(i)->pcScope == pcScope) ? masSpecialisationScopes.Get(i) : NULL;
		}
		if (psSpecialisation ? SameTokens(psSpecialisation->pcComponent->miFirstToken, psSpecialisation->pcComponent->miLastToken, pcComponent->miFirstToken, pcComponent->miLastToken) : HasOwnParameters(pcComponent, pcTemplate))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class template's arguments are its own parameters, each alone
// and in its place: T and N in A<T, N>, a pack as T..., whatever the
// definition of a member calls them.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::HasOwnParameters(CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcTemplate)
{
	CCPPSyntaxTemplateDeclaration*	pcOwn;
	SCPPTokenSymbol*				psArgument;
	CCPPSyntax*						pcParent;
	CCPPToken*						pcNext;
	size							i;
	int								iTemplates;
	int								iDepth;
	int								iIndex;

	pcOwn = NULL;
	iTemplates = 0;
	for (pcParent = pcTemplate->mpcDeclaration; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_TemplateDeclaration)
		{
			pcOwn = pcOwn ? pcOwn : (CCPPSyntaxTemplateDeclaration*)pcParent;
			iTemplates++;
		}
	}
	if (!pcOwn || (pcOwn->macpParameters.NumElements() != pcComponent->macpTemplateArguments.NumElements()))
	{
		return false;
	}
	for (i = 0; i < pcComponent->macpTemplateArguments.NumElements(); i++)
	{
		psArgument = mpcTree->GetTokenSymbol(pcComponent->macpTemplateArguments.GetPtr(i)->miFirstToken);
		pcNext = mpcTokeniser->Get(pcComponent->macpTemplateArguments.GetPtr(i)->miFirstToken + 1);
		if (!psArgument || !TemplateParameterPlace(psArgument->pcSymbol, &iDepth, &iIndex) || (iDepth != iTemplates - 1) || (iIndex != (int)i))
		{
			return false;
		}
		if (!pcNext || !pcNext->IsReservedWord() || !IsArgumentEnd(((CCTReservedWord*)pcNext)->GetToken()))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token ends a template argument, or expands it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsArgumentEnd(ECppTokens eToken)
{
	return (eToken == CT_Comma) || (eToken == CT_GreaterThan) || (eToken == CT_RightShift) || (eToken == CT_Elipsis);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is being parsed is in the definition of the class, or of a
// member of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsDefining(CCPPSymbol* pcClass)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcOutside;

	pcOutside = NULL;
	for (pcScope = mpcScope; pcScope; pcScope = NextLookupScope(pcScope, &pcOutside))
	{
		if ((pcScope->meKind == CPPSC_Class) && ((pcScope == pcClass->mpcMembers) || (pcScope->mpcOwner && ((pcScope->mpcOwner == pcClass) || (pcScope->mpcOwner == pcClass->mpcMembers->mpcOwner)))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is being parsed is in a class template, or a specialisation
// of it, or in the definition of a member of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsInTemplate(CCPPSymbol* pcTemplate)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcOutside;

	pcOutside = NULL;
	for (pcScope = mpcScope; pcScope; pcScope = NextLookupScope(pcScope, &pcOutside))
	{
		if ((pcScope->meKind == CPPSC_Class) && (pcScope->mpcOwner == pcTemplate))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope a member defined outside its class is defined in, where pcScope
// is the one its name was looked up in: a specialisation's own (the B<long>
// of int B<long>::F()), not its template's.  pcQualifier is the part of the
// name before the member's, NULL for none.  [temp.expl.spec] 5,
// [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPParser::QualifyingScope(CCPPSyntaxNameComponent* pcQualifier, CCPPScope* pcScope)
{
	CCPPScope*	pcSpecialisation;

	pcSpecialisation = pcQualifier ? WrittenSpecialisationScope(pcQualifier, true) : NULL;
	return pcSpecialisation ? pcSpecialisation : pcScope;
}


//////////////////////////////////////////////////////////////////////////
//
// The members of the explicit specialisation the name writes as it was
// declared, B<long>, A<int>::P<char> or A<int>::X, or NULL.  An instance's
// own member class template, A<int>::P, is one for any arguments that no
// other is written with.  Where a member is being defined (bDeclaration)
// it may be a partial specialisation, the A<U*> of template<class U> struct
// A<U*>::X { ... }, whatever each calls its parameters (SameTokens); in any
// other name A<U*> is an instance the arguments choose.
// [temp.expl.spec] 4, [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPParser::WrittenSpecialisationScope(CCPPSyntaxNameComponent* pcComponent, bool bDeclaration)
{
	SCPPSpecialisationScope*	psScope;
	CCPPScope*					pcInstance;
	size						i;

	pcInstance = NULL;
	for (i = 0; i < masSpecialisationScopes.NumElements(); i++)
	{
		psScope = masSpecialisationScopes.Get(i);
		if ((psScope->pcNamed != pcComponent->mpcSymbol) || !IsNamedAsWritten(EnclosingComponent(psScope->pcComponent), EnclosingComponent(pcComponent)))
		{
			continue;
		}
		if (!psScope->pcComponent->mbTemplateArguments)
		{
			pcInstance = psScope->pcScope;
		}
		else if ((psScope->bExplicit || bDeclaration) && pcComponent->mbTemplateArguments && SameTokens(psScope->pcComponent->miFirstToken, psScope->pcComponent->miLastToken, pcComponent->miFirstToken, pcComponent->miLastToken))
		{
			return psScope->pcScope;
		}
	}
	return pcInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class a specialisation is a member of (pcWritten, NULL for a
// namespace's) is written the same in another name (pcComponent), and the
// classes it is in.  One defined in its class is named alone.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsNamedAsWritten(CCPPSyntaxNameComponent* pcWritten, CCPPSyntaxNameComponent* pcComponent)
{
	for (; pcWritten; pcWritten = EnclosingComponent(pcWritten), pcComponent = EnclosingComponent(pcComponent))
	{
		if (!pcComponent || (pcWritten->mpcSymbol != pcComponent->mpcSymbol) || !SameTokens(pcWritten->miFirstToken, pcWritten->miLastToken, pcComponent->miFirstToken, pcComponent->miLastToken))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The class the part of a name is written as a member of, A<int> of
// A<int>::X, or NULL if it is the name's first or a namespace's.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxNameComponent* CCPPParser::EnclosingComponent(CCPPSyntaxNameComponent* pcComponent)
{
	CCPPSyntaxNameComponent*	pcPrevious;
	CCPPSyntaxName*				pcName;
	size						i;

	if (!pcComponent || !pcComponent->mpcParent || (pcComponent->mpcParent->GetKind() != CPPS_Name))
	{
		return NULL;
	}
	pcName = (CCPPSyntaxName*)pcComponent->mpcParent;
	pcPrevious = NULL;
	for (i = 0; (i < pcName->macpComponents.NumElements()) && (pcName->GetComponent(i) != pcComponent); i++)
	{
		pcPrevious = pcName->GetComponent(i);
	}
	return (pcPrevious && !(pcPrevious->mpcSymbol && pcPrevious->mpcSymbol->IsNamespace())) ? pcPrevious : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A name alone in a class with a base that is an instance, struct D : A<char*>,
// where a specialisation of the base's template declares the name or the
// template does: which one the arguments choose isn't known here, so the
// name is kept for the unit to bind (CCPPNames::BindBaseMembers), with
// pcSymbol, what it finds (NULL for none).  Where it finds nothing it is
// taken for what a specialisation declares, to be parsed as one.
// [class.member.lookup] 5, [temp.class.spec.mfunc] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::BaseMember(CCPPSyntaxName* pcName, int64 lliName, ECPPLookup eLookup, CCPPSymbol* pcSymbol)
{
	SCPPBaseMemberName*			psName;
	CCPPSyntaxClassSpecifier**	ppcClass;
	CCPPScope*					pcScope;
	CCPPScope*					pcOutside;
	CCPPSymbol*					pcFound;
	CCPPSymbol*					pcMember;
	bool						bInBases;

	if (mcDerivedClasses.NumElements() == 0)
	{
		return pcSymbol;
	}
	pcFound = pcSymbol;
	pcOutside = NULL;
	for (pcScope = mpcScope; pcScope; pcScope = NextLookupScope(pcScope, &pcOutside))
	{
		if (pcScope->Pick(pcScope->FindHere(lliName), eLookup))
		{
			break;
		}
		ppcClass = (pcScope->meKind == CPPSC_Class) ? mcDerivedClasses.Get((int64)(size)pcScope) : NULL;
		pcMember = ppcClass ? FindSpecialisedBaseMember(pcScope, lliName, 0) : NULL;
		bInBases = ppcClass && pcScope->FindDeclared(lliName, 0, eLookup);
		if (pcMember && (miTentative == 0))
		{
			psName = mpcTree->GetBaseMemberNames()->Add();
			psName->pcName = pcName;
			psName->pcClass = *ppcClass;
			psName->pcOutside = (bInBases && pcScope->mpcParent) ? pcScope->mpcParent->Find(lliName, eLookup) : pcSymbol;
			psName->bBound = false;
			muiSpecialisedBases++;
		}
		pcFound = pcFound ? pcFound : pcMember;
		if (bInBases)
		{
			break;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope a name alone is looked for in after pcScope: the class a member
// defined outside it is of, and those that is in, then the scope pcScope is
// in (*ppcOutside, while the classes are searched).
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPParser::NextLookupScope(CCPPScope* pcScope, CCPPScope** ppcOutside)
{
	if (pcScope->mpcQualifier && !*ppcOutside)
	{
		*ppcOutside = pcScope;
		return pcScope->mpcQualifier;
	}
	if (*ppcOutside && (!pcScope->mpcParent || (pcScope->mpcParent->meKind == CPPSC_Namespace)))
	{
		pcScope = *ppcOutside;
		*ppcOutside = NULL;
	}
	return pcScope->mpcParent;
}


//////////////////////////////////////////////////////////////////////////
//
// What an instance pcClass has for a base may have of the name, as the
// parser can't tell which definition its arguments choose: what one of its
// class template's specialisations declares, or the template; or what a base
// that depends on its own template's parameters, which are known in the
// instance, declares.  NULL if there is no such base or none declares it.
// A base of pcClass itself that depends on a template parameter isn't looked
// in ([temp.dep] 3).
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::FindSpecialisedBaseMember(CCPPScope* pcClass, int64 lliName, int iDepth)
{
	CCPPScope*	pcBase;
	CCPPScope*	pcMembers;
	CCPPSymbol*	pcMember;
	size		i;
	size		j;

	for (i = 0; (i < pcClass->mapcBases.NumElements()) && (iDepth < MAX_LOOKUP_DEPTH); i++)
	{
		pcBase = pcClass->mapcBases.GetPtr(i);
		if (pcClass->IsDependentBase(i) && (iDepth == 0))
		{
			continue;
		}
		pcMember = pcClass->IsDependentBase(i) ? pcBase->FindHere(lliName) : NULL;
		for (j = 0; !pcMember && (j < masSpecialisationScopes.NumElements()); j++)
		{
			pcMembers = SpecialisedMembers(masSpecialisationScopes.Get(j)->pcScope, pcBase);
			pcMember = pcMembers ? pcMembers->FindHere(lliName) : NULL;
			pcMember = (pcMembers && !pcMember) ? pcBase->FindHere(lliName) : pcMember;
		}
		pcMember = pcMember ? pcMember : FindSpecialisedBaseMember(pcBase, lliName, iDepth + 1);
		if (pcMember)
		{
			return pcMember;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope in pcSpecialisation, a class template's specialisation's, that
// has what pcMembers has in the template: it, for the template's own scope,
// or its nested class's for a nested class's.  NULL if it is no other.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPParser::SpecialisedMembers(CCPPScope* pcSpecialisation, CCPPScope* pcMembers)
{
	CCPPSymbol*	pcOwner;
	CCPPSymbol*	pcNested;

	pcOwner = pcMembers->mpcOwner;
	if (!pcOwner || (pcOwner->mpcMembers != pcMembers))
	{
		//An explicit specialisation's own scope: it is known already.
		return NULL;
	}
	if (pcSpecialisation->mpcOwner == pcOwner)
	{
		return pcSpecialisation;
	}
	if (!pcOwner->mpcScope || (pcOwner->mpcScope->mpcOwner != pcSpecialisation->mpcOwner) || (pcOwner->mpcScope == pcSpecialisation))
	{
		return NULL;
	}
	pcNested = pcSpecialisation->FindHere(pcOwner->mlliName);
	return pcNested ? pcNested->mpcMembers : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template that the part of a name before :: names an instance
// of: A<char*>, A in one of its own specialisations, or a typedef of an
// instance.  NULL if it is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::QualifyingTemplate(CCPPSyntaxNameComponent* pcQualifier)
{
	CCPPSymbol*	pcTemplate;

	pcTemplate = pcQualifier->mpcSymbol;
	if (pcTemplate && !pcTemplate->IsTemplate())
	{
		pcTemplate = pcTemplate->mpcMembers ? pcTemplate->mpcMembers->mpcOwner : NULL;
	}
	return (pcTemplate && pcTemplate->IsTemplate()) ? pcTemplate : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A<char*>::In, where the class template A declares no In: the type of
// that name that a partial or explicit specialisation of A declares, the
// first that does, or NULL.  Which specialisation the arguments choose
// isn't known here (their types aren't), and needn't be to parse the
// name: that it is a type is, and the member is found in the instance by
// its name where it is used.  [temp.class.spec.mfunc], [temp.res] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::SpecialisationType(CCPPSyntaxNameComponent* pcQualifier, int64 lliName)
{
	CCPPScope*	pcScope;
	CCPPSymbol*	pcSymbol;
	CCPPSymbol*	pcTemplate;
	size		i;

	pcTemplate = QualifyingTemplate(pcQualifier);
	if (!pcTemplate)
	{
		return NULL;
	}
	for (i = 0; i < masSpecialisationScopes.NumElements(); i++)
	{
		pcScope = masSpecialisationScopes.Get(i)->pcScope;
		pcSymbol = (pcScope->mpcOwner == pcTemplate) ? pcScope->FindMember(lliName, CPPL_Type) : NULL;
		if (pcSymbol && pcSymbol->IsType())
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
bool CCPPParser::IsTypeNameAhead(void)
{
	CCPPSymbol*	pcSymbol;

	if (!IsIdentifier() && !Is(CT_ScopeResolution))
	{
		return false;
	}
	if (IsUnderlyingTypeAhead())
	{
		return true;
	}
	pcSymbol = LookupNameAhead(NULL);
	return pcSymbol && pcSymbol->IsType();
}


//////////////////////////////////////////////////////////////////////////
//
// True if __underlying_type(Enum) is next: the compiler's name of the
// enum's integer type (what std::underlying_type is made of), a type where
// a type can be, unless the program has a name of its own for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsUnderlyingTypeAhead(void)
{
	int		iLength;
	char*	szName;

	if (!IsIdentifier() || !IsAhead(1, CT_OpenRoundBracket))
	{
		return false;
	}
	szName = mpcTokeniser->GetIdentifier(GetIdentifier(), &iLength);
	return szName && (iLength == 17) && (memcmp(szName, "__underlying_type", 17) == 0) && (mpcScope->Find(GetIdentifier()) == NULL);
}

