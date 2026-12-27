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
#include "CppParser.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// Makes pcParent the parent of each node in papcNodes (moved to it from a
// specifier that is left).
//
//////////////////////////////////////////////////////////////////////////
static void SetParents(CArraySyntax* papcNodes, CCPPSyntax* pcParent)
{
	size	i;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		papcNodes->GetPtr(i)->mpcParent = pcParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a class is declared that struct E first names in a type (struct E*
// p; a parameter's struct E&): the smallest namespace or block the
// declaration is in.  Not the class it is a member's type in, and not the
// parameters of a function it is a parameter's type in, of which one is
// passed over for each function declarator the type is written in.
// [basic.scope.pdecl] 7
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPParser::ElaboratedScope(CCPPSyntax* pcParent)
{
	CCPPSyntax*	pcNode;
	CCPPScope*	pcScope;
	size		uiFunctions;

	uiFunctions = 0;
	for (pcNode = pcParent; pcNode && (pcNode->GetKind() != CPPS_CompoundStatement); pcNode = pcNode->mpcParent)
	{
		if (pcNode->GetKind() == CPPS_FunctionSuffix)
		{
			uiFunctions++;
		}
	}
	for (pcScope = mpcScope; pcScope->mpcParent; pcScope = pcScope->mpcParent)
	{
		if ((pcScope->meKind == CPPSC_Namespace) || (pcScope->meKind == CPPSC_Block))
		{
			break;
		}
		if (pcScope->meKind == CPPSC_Function)
		{
			if (uiFunctions == 0)
			{
				break;
			}
			uiFunctions--;
		}
	}
	return pcScope;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTypeSpecifier* CCPPParser::ParseClassSpecifier(CCPPSyntax* pcParent, bool bFriend)
{
	CCPPSyntaxClassSpecifier*			pcClass;
	CCPPSyntaxElaboratedTypeSpecifier*	pcElaborated;
	CCPPSyntaxNameComponent*			pcComponent;
	CCPPSyntaxAlignasSpecifier*			pcAlignas;
	CCPPSymbol*							pcSymbol;
	CCPPSymbol*							pcNamed;
	CCPPScope*							pcDeclarationScope;
	CCPPScope*							pcQualifier;
	CArraySyntax						apcAttributes;
	ECppTokens							eKey;
	ECppTokens							eDeclared;
	int									iFirstToken;
	int64								lliName;
	bool								bSimple;
	bool								bTemplate;
	bool								bSpecialisation;

	//class-key attributes name final base-clause { members } or an elaborated type specifier.  [class] [dcl.type.elab]
	iFirstToken = CurrentToken();
	eKey = ((CCTReservedWord*)Peek(0))->GetToken();
	bTemplate = IsDeclaringTemplate();
	Next();

	//alignas is an attribute-specifier, so it can come before the name too.  [dcl.attr.grammar] 1
	apcAttributes.Init();
	for (;;)
	{
		ParseAttributes(&apcAttributes, pcParent);
		if (!Is(CT_alignas))
		{
			break;
		}
		pcAlignas = ParseAlignasSpecifier(pcParent);
		if (!pcAlignas)
		{
			apcAttributes.Kill();
			return NULL;
		}
		apcAttributes.Add(pcAlignas);
	}

	pcClass = mpcMemory->Create<CCPPSyntaxClassSpecifier>(pcParent);
	pcClass->miFirstToken = iFirstToken;
	pcClass->meKey = eKey;
	pcClass->miPack = miPack;
	pcClass->macpAttributes.InsertArrayAfterEnd(&apcAttributes);
	apcAttributes.Kill();

	pcQualifier = NULL;
	if (IsIdentifier() || Is(CT_ScopeResolution))
	{
		meNameLookup = CPPL_Type;
		pcClass->mpcName = ParseName(pcClass, true, &pcQualifier);
		if (!pcClass->mpcName)
		{
			return NULL;
		}
	}
	ParseAttributes(&pcClass->macpAttributes, pcClass);

	lliName = GetIdentifier();
	if ((lliName == mpcTokeniser->mlliFinal) && (IsAhead(1, CT_Colon) || IsAhead(1, CT_OpenCurlyBracket)))
	{
		pcClass->mbFinal = true;
		Next();
	}

	pcComponent = pcClass->mpcName ? pcClass->mpcName->GetLast() : NULL;
	bSimple = pcClass->mpcName && pcClass->mpcName->IsSimple();
	lliName = (pcComponent && (pcComponent->miName != -1)) ? GetTokenIdentifier(pcComponent->miName) : -1;
	pcDeclarationScope = mpcScope->GetDeclarationScope();

	if (!Is(CT_OpenCurlyBracket) && !Is(CT_Colon))
	{
		//An elaborated type specifier: class X; or class X* p;  An unknown name is declared.  [basic.scope.pdecl] 7
		if (!pcClass->mpcName)
		{
			Error("Expected a class name or a class body.");
			return NULL;
		}
		//The class specifier made before its body was looked for is left: the tree's memory is freed only with the tree.
		pcElaborated = mpcMemory->Create<CCPPSyntaxElaboratedTypeSpecifier>(pcParent);
		pcElaborated->miFirstToken = iFirstToken;
		pcElaborated->meKey = eKey;
		pcElaborated->macpAttributes.InsertArrayAfterEnd(&pcClass->macpAttributes);
		SetParents(&pcElaborated->macpAttributes, pcElaborated);
		pcElaborated->mpcName = pcClass->mpcName;
		pcClass->mpcName->mpcParent = pcElaborated;

		pcSymbol = pcClass->mpcName->mpcSymbol;
		if (pcSymbol && pcSymbol->IsClass() && pcSymbol->mpcDeclaration && (miTentative == 0) && !IsSkimming(iFirstToken))
		{
			//A union is named with union, a class with class or struct.  [dcl.type.elab] 3
			eDeclared = (pcSymbol->mpcDeclaration->GetKind() == CPPS_ClassSpecifier) ? ((CCPPSyntaxClassSpecifier*)pcSymbol->mpcDeclaration)->meKey :
						((pcSymbol->mpcDeclaration->GetKind() == CPPS_ElaboratedTypeSpecifier) ? ((CCPPSyntaxElaboratedTypeSpecifier*)pcSymbol->mpcDeclaration)->meKey : CT_class);
			if ((eDeclared == CT_union) != (eKey == CT_union))
			{
				ErrorAt(iFirstToken, (char*)"A union is named with union, and a class with class or struct");
			}
		}
		if (bSimple)
		{
			if (bFriend)
			{
				pcDeclarationScope = pcDeclarationScope->GetEnclosingNamespace();
			}
			if (Is(CT_SemiColon) || !pcSymbol)
			{
				if (!Is(CT_SemiColon) && !bFriend)
				{
					pcDeclarationScope = ElaboratedScope(pcParent);
				}
				pcSymbol = pcDeclarationScope->FindHere(lliName);
				pcSymbol = ReuseOrDeclare((pcSymbol && pcSymbol->IsClass()) ? pcSymbol : NULL, lliName, pcComponent->miName, bTemplate ? CPPSK_ClassTemplate : CPPSK_Class, pcElaborated, pcDeclarationScope);
			}
			pcElaborated->mpcName->mpcSymbol = pcSymbol;
			if (pcComponent)
			{
				pcComponent->mpcSymbol = pcSymbol;
			}
		}
		pcElaborated->miLastToken = PreviousToken();
		return pcElaborated;
	}

	//A class definition.
	pcSymbol = NULL;
	pcNamed = NULL;
	bSpecialisation = false;
	if (bSimple)
	{
		pcSymbol = pcDeclarationScope->FindHere(lliName);
		if (!pcSymbol || !pcSymbol->IsClass() || (pcSymbol->mpcMembers && (pcSymbol->mpcMembers->mpcOwner != pcSymbol)))
		{
			pcSymbol = Declare(lliName, pcComponent->miName, bTemplate ? CPPSK_ClassTemplate : CPPSK_Class, pcClass, pcDeclarationScope);
		}
		else
		{
			Resolve(pcComponent->miName, pcSymbol, CPPTR_Declaration);
			if ((miTentative == 0) && pcSymbol->mpcDeclaration && (pcSymbol->mpcDeclaration->GetKind() == CPPS_ClassSpecifier) && (pcSymbol->mpcDeclaration != pcClass))
			{
				//[basic.def.odr] 1
				ErrorAt(pcComponent->miName, "The class is defined twice");
			}
			if (miTentative == 0)
			{
				pcSymbol->mpcDeclaration = pcClass;
			}
		}
	}
	else if (pcClass->mpcName)
	{
		//A nested class defined outside its class, or a specialisation, X<int>.
		pcSymbol = pcClass->mpcName->mpcSymbol;
		pcNamed = pcSymbol;
		if (pcClass->mpcName->IsQualified())
		{
			CheckNestedDefinition(pcClass, pcComponent);
		}
		bSpecialisation = pcSymbol && pcSymbol->IsClass() && IsMemberSpecialisation(pcClass);
		if (bSpecialisation && !pcSymbol->IsTemplate())
		{
			//template<> struct A<int>::X { ... }; is a class of its own that no lookup in A finds: the instance is
			//given it (CCPPClasses::Specialise).  [temp.expl.spec] 1
			pcSymbol = mpcSymbols->CreateSymbol(pcSymbol->mlliName, CPPSK_Class, pcClass, pcSymbol->mpcScope);
			pcClass->mpcName->mpcSymbol = pcSymbol;
		}
	}
	pcClass->mpcSymbol = pcSymbol;
	if (pcComponent)
	{
		pcComponent->mpcSymbol = pcSymbol;
	}

	//A symbol declared before is only changed by the real parse: a tentative one is rewound, its class dropped.
	//A nested class defined outside its class is in the scope it is defined in (whose template parameters it names),
	//the class it is a member of searched first, as a member function's defined outside is.
	pcClass->mpcScope = mpcSymbols->CreateScope(CPPSC_Class, mpcScope, pcSymbol);
	pcClass->mpcScope->mpcQualifier = pcQualifier;
	if (pcSymbol && (miTentative == 0))
	{
		if (!pcSymbol->mpcMembers || bSimple)
		{
			pcSymbol->mpcMembers = pcClass->mpcScope;
		}
		//The injected class name.  [class] 2
		pcClass->mpcScope->AddAlias(pcSymbol->mlliName, pcSymbol, -1);
		if (!bSimple && pcComponent && (bSpecialisation || (pcComponent->mbTemplateArguments && pcSymbol->IsTemplate())))
		{
			//A specialisation's members, which a name through an instance of it may be one of (SpecialisationMember).
			AddSpecialisationScope(pcClass, pcComponent, pcNamed);
		}
	}
	if (bTemplate || mpcScope->IsDependent())
	{
		pcClass->mpcScope->mbDependent = true;
	}

	if (Is(CT_Colon))
	{
		if (!ParseBaseSpecifiers(pcClass))
		{
			return NULL;
		}
	}

	if (!ParseClassBody(pcClass))
	{
		return NULL;
	}
	pcClass->miLastToken = PreviousToken();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's bases.  One that depends on a template parameter is marked in
// the class's scope (CCPPScope::IsDependentBase): a name that isn't
// qualified isn't looked for in it.  [temp.dep] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ParseBaseSpecifiers(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPSyntaxBaseSpecifier*	pcBase;
	CCPPSymbol*					pcSymbol;
	CCPPScope*					pcMembers;

	//: base-specifier, ...  [class.derived]
	Expect(CT_Colon);
	mcDerivedClasses.Put((int64)(size)pcClass->mpcScope, &pcClass);
	for (;;)
	{
		pcBase = mpcMemory->Create<CCPPSyntaxBaseSpecifier>(pcClass);
		pcBase->miFirstToken = CurrentToken();
		ParseAttributes(&pcBase->macpAttributes, pcBase);
		for (;;)
		{
			if (Accept(CT_virtual))
			{
				pcBase->mbVirtual = true;
			}
			else if (Accept(CT_public))
			{
				pcBase->meAccess = CPPA_Public;
			}
			else if (Accept(CT_protected))
			{
				pcBase->meAccess = CPPA_Protected;
			}
			else if (Accept(CT_private))
			{
				pcBase->meAccess = CPPA_Private;
			}
			else
			{
				break;
			}
		}

		pcBase->mpcName = ParseName(pcBase, false, NULL);
		if (!pcBase->mpcName)
		{
			return false;
		}
		pcBase->mbPack = Accept(CT_Elipsis);
		pcBase->miLastToken = PreviousToken();
		pcClass->macpBases.Add(pcBase);

		pcSymbol = pcBase->mpcName->mpcSymbol;
		pcMembers = pcSymbol ? NamedMembers(pcBase->mpcName, pcSymbol) : NULL;
		if (pcMembers && (pcMembers != pcClass->mpcScope))
		{
			if (pcBase->mpcName->NamesTemplateParameter())
			{
				pcClass->mpcScope->SetDependentBase(pcClass->mpcScope->mapcBases.NumElements());
			}
			muiSpecialisedBases += (pcMembers != pcSymbol->mpcMembers);
			pcClass->mpcScope->mapcBases.Add(pcMembers);
		}
		else
		{
			//A base that depends on a template parameter, or that is unknown: names can be missing from the class.
			pcClass->mpcScope->mbDependent = true;
		}

		if (!Accept(CT_Comma))
		{
			break;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ParseClassBody(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPSyntaxAccessSpecifier*		pcAccess;
	CCPPSyntaxDeclaration*			pcMember;
	CCPPSyntaxSkippedDeclaration*	pcSkipped;
	SCPPParserPosition				sStart;
	SCPPParserState					sOutside;
	SCPPParserState					sMembers;

	//{ member-specification }  [class.mem]
	if (!Expect(CT_OpenCurlyBracket))
	{
		return false;
	}

	sOutside = SaveState();
	mpcScope = pcClass->mpcScope;
	mbDeclaringTemplate = false;
	mbNoGreater = false;
	miClassDepth++;
	sMembers = SaveState();

	while (!IsEnd() && !Is(CT_CloseCurlyBracket))
	{
		if ((Is(CT_public) || Is(CT_protected) || Is(CT_private)) && IsAhead(1, CT_Colon))
		{
			pcAccess = mpcMemory->Create<CCPPSyntaxAccessSpecifier>(pcClass);
			pcAccess->meAccess = Is(CT_public) ? CPPA_Public : (Is(CT_protected) ? CPPA_Protected : CPPA_Private);
			pcAccess->SetTokens(CurrentToken(), CurrentToken() + 1);
			Next();
			Next();
			pcClass->macpMembers.Add(pcAccess);
			continue;
		}
		if (SkipPragma())
		{
			continue;
		}

		sStart = Mark();
		pcMember = ParseDeclaration(pcClass, CPPDC_Class);
		if (pcMember)
		{
			pcClass->macpMembers.Add(pcMember);
		}
		else
		{
			RecoverAt(sStart, &sMembers, false);
			pcSkipped = mpcMemory->Create<CCPPSyntaxSkippedDeclaration>(pcClass);
			pcSkipped->SetTokens(sStart.iToken, PreviousToken());
			pcClass->macpMembers.Add(pcSkipped);
		}
	}

	RestoreState(&sOutside);
	if (!Expect(CT_CloseCurlyBracket))
	{
		return false;
	}
	CheckClassMembers(pcClass);

	if (!pcClass->mpcName && (miTentative == 0))
	{
		//The members of an anonymous union or struct are members of the enclosing class.  [class.union.anon]
		mpcScope->mapcUsings.Add(pcClass->mpcScope);
	}

	if (miClassDepth == 0)
	{
		ParseDeferredBodies();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration of a data member whose initialiser can't be read is kept
// as its tokens in its class, as any other that can't be parsed.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::SkipMember(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPSyntaxClassSpecifier*		pcClass;
	CCPPSyntaxSkippedDeclaration*	pcSkipped;
	CCPPSyntax*						pcMember;
	size							i;

	pcMember = pcInit->mpcParent;
	if (!pcMember->mpcParent || (pcMember->mpcParent->GetKind() != CPPS_ClassSpecifier))
	{
		return;
	}
	pcClass = (CCPPSyntaxClassSpecifier*)pcMember->mpcParent;
	for (i = 0; i < pcClass->macpMembers.NumElements(); i++)
	{
		if (pcClass->macpMembers.GetPtr(i) == pcMember)
		{
			pcSkipped = mpcMemory->Create<CCPPSyntaxSkippedDeclaration>(pcClass);
			pcSkipped->SetTokens(pcMember->miFirstToken, pcMember->miLastToken);
			pcClass->macpMembers.SetPtr(i, pcSkipped);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::ParseDeferredBodies(void)
{
	SCPPDeferredBody	sDeferred;
	SCPPParserPosition	sPosition;
	SCPPParserPosition	sBody;
	SCPPParserState		sState;
	CCPPSyntax*			pcDefault;
	ECPPInitializer		eInitializer;

	//The bodies of member functions defined in a class, now that the class is complete.  [class.mem] 6  A class in one
	//of them comes back here when it ends, and takes the rest: this loop then has none left.
	while (muiDeferredNext < macDeferred.NumElements())
	{
		sDeferred = *macDeferred.Get(muiDeferredNext);
		muiDeferredNext++;

		sPosition = Mark();
		sState = SaveState();
		mbNoGreater = false;

		sBody.iToken = sDeferred.iStart;
		sBody.bHalf = false;
		Rewind(sBody);
		if (sDeferred.pcParameter)
		{
			//A default argument, parsed again over the same tokens in its function's scope, now finding the members
			//declared after it.  What doesn't end where it did the first time keeps the first parse.
			mpcScope = sDeferred.pcScope;
			pcDefault = ParseInitializerClause(sDeferred.pcParameter);
			if (pcDefault && (PreviousToken() == sDeferred.iEnd))
			{
				sDeferred.pcParameter->mpcDefault = pcDefault;
			}
		}
		else if (sDeferred.pcInit)
		{
			//A non-static data member's initialiser, the same way: in int a = k; static const int k = 6; it now
			//finds k, and an enumerator, a type or a member function the class declares after it.
			//One that couldn't be read where it is written, int b = (I)4; typedef int I;, is first read here.
			mpcScope = sDeferred.pcScope;
			pcDefault = ParseInitializer(sDeferred.pcInit, &eInitializer);
			if (pcDefault && (PreviousToken() == sDeferred.iEnd))
			{
				sDeferred.pcInit->mpcInitializer = pcDefault;
				sDeferred.pcInit->meInitializer = eInitializer;
			}
			else if (!sDeferred.pcInit->mpcInitializer)
			{
				if (pcDefault)
				{
					Expect(CT_SemiColon);
				}
				SkipMember(sDeferred.pcInit);
			}
		}
		else if (ParseFunctionBody(sDeferred.pcFunction))
		{
			if (PreviousToken() != sDeferred.iEnd)
			{
				ErrorAt(sDeferred.iStart, "The function body did not end where it was expected to.");
			}
		}
		else
		{
			sDeferred.pcFunction->meBody = CPPFB_Skipped;
		}

		Rewind(sPosition);
		RestoreState(&sState);
	}
	macDeferred.FakeSetUsedElements(0);
	muiDeferredNext = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTypeSpecifier* CCPPParser::ParseEnumSpecifier(CCPPSyntax* pcParent)
{
	CCPPSyntaxEnumSpecifier*			pcEnum;
	CCPPSyntaxElaboratedTypeSpecifier*	pcElaborated;
	CCPPSyntaxEnumerator*				pcEnumerator;
	CCPPSyntaxNameComponent*			pcComponent;
	CCPPSymbol*							pcSymbol;
	CCPPSymbol*							pcEnumeratorSymbol;
	CCPPScope*							pcDeclarationScope;
	CCPPScope*							pcQualifier;
	SCPPParserState						sOutside;
	int64								lliName;
	bool	bSpecialisation;

	//enum [class] name [: type] { enumerators }  [dcl.enum]
	pcQualifier = NULL;
	pcEnum = mpcMemory->Create<CCPPSyntaxEnumSpecifier>(pcParent);
	pcEnum->miFirstToken = CurrentToken();
	Expect(CT_enum);
	if (Is(CT_class) || Is(CT_struct))
	{
		pcEnum->mbScoped = true;
		pcEnum->meScopeKey = ((CCTReservedWord*)Peek(0))->GetToken();
		Next();
	}
	ParseAttributes(&pcEnum->macpAttributes, pcEnum);

	if (IsIdentifier() || Is(CT_ScopeResolution))
	{
		meNameLookup = CPPL_Type;
		pcEnum->mpcName = ParseName(pcEnum, true, &pcQualifier);
		if (!pcEnum->mpcName)
		{
			return NULL;
		}
	}

	if (Is(CT_Colon))
	{
		Next();
		pcEnum->mpcBase = ParseTypeId(pcEnum);
		if (!pcEnum->mpcBase)
		{
			return NULL;
		}
	}

	pcComponent = pcEnum->mpcName ? pcEnum->mpcName->GetLast() : NULL;
	lliName = (pcComponent && (pcComponent->miName != -1) && pcEnum->mpcName->IsSimple()) ? GetTokenIdentifier(pcComponent->miName) : -1;
	pcDeclarationScope = mpcScope->GetDeclarationScope();

	if (!Is(CT_OpenCurlyBracket))
	{
		//enum X; or enum X x;
		if (!pcEnum->mpcName)
		{
			Error("Expected an enum name or body.");
			return NULL;
		}
		if (!pcEnum->mbScoped && !pcEnum->mpcBase && Is(CT_SemiColon) && (miTentative == 0) && !IsSkimming(pcEnum->miFirstToken))
		{
			//An unscoped enum declared without its body gives its type: enum E : int;  [dcl.enum] 2
			ErrorAt(pcEnum->miFirstToken, (char*)"An enum declared without its enumerators is a scoped one, or gives its underlying type");
		}
		if ((pcEnum->mbScoped || pcEnum->mpcBase) && !pcEnum->mpcName->IsSimple() && (miTentative == 0) && !IsSkimming(pcEnum->miFirstToken))
		{
			//enum S::E : int; isn't a declaration: only a definition's name is qualified.  [dcl.enum] 1
			ErrorAt(pcEnum->miFirstToken, (char*)"An enum declared without its enumerators has a name that isn't qualified");
		}
		//The enum specifier made before its body was looked for is left: the tree's memory is freed only with the tree.
		pcElaborated = mpcMemory->Create<CCPPSyntaxElaboratedTypeSpecifier>(pcParent);
		pcElaborated->miFirstToken = pcEnum->miFirstToken;
		pcElaborated->meKey = CT_enum;
		pcElaborated->mbScoped = pcEnum->mbScoped;
		pcElaborated->meScopeKey = pcEnum->meScopeKey;
		pcElaborated->macpAttributes.InsertArrayAfterEnd(&pcEnum->macpAttributes);
		SetParents(&pcElaborated->macpAttributes, pcElaborated);
		pcElaborated->mpcName = pcEnum->mpcName;
		pcEnum->mpcName->mpcParent = pcElaborated;
		pcElaborated->mpcBase = pcEnum->mpcBase;
		if (pcElaborated->mpcBase)
		{
			pcElaborated->mpcBase->mpcParent = pcElaborated;
		}
		if ((lliName != -1) && !pcEnum->mpcName->mpcSymbol)
		{
			if (!(Is(CT_SemiColon) && (pcEnum->mbScoped || pcEnum->mpcBase)) && (miTentative == 0) && !IsSkimming(pcEnum->miFirstToken))
			{
				//enum Q* q; names an enumeration that is declared: only enum Q : int; and enum class Q; declare
				//one without its enumerators, as struct E declares a class.  [dcl.type.elab] 2, [dcl.enum] 2
				ErrorAt(pcComponent->miName, (char*)"The enumeration has not been declared");
			}
			pcEnum->mpcName->mpcSymbol = Declare(lliName, pcComponent->miName, CPPSK_Enum, pcElaborated, pcDeclarationScope);
		}
		if (pcEnum->mbScoped || pcEnum->mpcBase)
		{
			CheckEnumRedeclaration(pcEnum->mpcName->mpcSymbol, pcEnum);
		}
		pcElaborated->miLastToken = PreviousToken();
		return pcElaborated;
	}

	bSpecialisation = false;
	pcSymbol = NULL;
	if (lliName != -1)
	{
		pcSymbol = pcDeclarationScope->FindHere(lliName);
		if (pcSymbol && (pcSymbol->meKind == CPPSK_Enum) && pcSymbol->mpcMembers && (miTentative == 0) && !IsSkimming(pcEnum->miFirstToken))
		{
			//[basic.def.odr] 1
			ErrorAt(pcComponent->miName, "The enum is defined twice");
		}
		pcSymbol = ReuseOrDeclare((pcSymbol && (pcSymbol->meKind == CPPSK_Enum)) ? pcSymbol : NULL, lliName, pcComponent->miName, CPPSK_Enum, pcEnum, pcDeclarationScope);
		CheckEnumRedeclaration(pcSymbol, pcEnum);
	}
	else if (pcEnum->mpcName)
	{
		pcSymbol = pcEnum->mpcName->mpcSymbol;
		if (pcQualifier)
		{
			//enum A::E : int { e1 }; defines the enumeration that A, a class or a namespace, declared: an unscoped
			//one's enumerators are A's names, as if it were defined there.  It is one A declared, defined once, as
			//it was declared.  [dcl.enum] 2, 5, 10
			pcDeclarationScope = pcQualifier;
			bSpecialisation = (mpcScope->meKind == CPPSC_Template) && !mbDeclaringTemplate;
			if ((miTentative == 0) && !IsSkimming(pcEnum->miFirstToken))
			{
				if (!pcSymbol || (pcSymbol->meKind != CPPSK_Enum))
				{
					ErrorAt(pcEnum->miFirstToken, (char*)"The class or namespace declares no enum of that name");
				}
				else if ((mpcScope->meKind != CPPSC_Template) && pcEnum->mpcName->GetQualifier()->mbTemplateArguments && !WrittenSpecialisationScope(pcEnum->mpcName->GetQualifier(), false))
				{
					ErrorAt(pcEnum->miFirstToken, (char*)"The explicit specialisation of a class template's member begins with template<>");
				}
				else if (pcSymbol->mpcMembers && !(bSpecialisation && pcEnum->mbScoped))
				{
					//Naming A<int> made its unscoped enumerations, defined if the class template's were; its scoped
					//ones are only declared.  [temp.inst] 2
					ErrorAt(pcEnum->miFirstToken, (char*)"The enum is defined twice");
				}
				else
				{
					CheckEnumRedeclaration(pcSymbol, pcEnum, bSpecialisation);
				}
			}
			if (bSpecialisation && pcSymbol && (pcSymbol->meKind == CPPSK_Enum))
			{
				//template<> enum A<int>::E : int { ... }; is an enumeration of its own that no lookup in A finds: the
				//instance is given it (CCPPEnums::Specialise).  [temp.expl.spec] 1
				pcSymbol = mpcSymbols->CreateSymbol(pcSymbol->mlliName, CPPSK_Enum, pcEnum, pcSymbol->mpcScope);
			}
		}
	}
	pcEnum->mpcSymbol = pcSymbol;
	if (pcEnum->mpcName)
	{
		pcEnum->mpcName->mpcSymbol = pcSymbol;
	}

	//Defined outside its class, it is in the scope it is defined in (whose template parameters its enumerators' values
	//name), the class it is a member of searched first, as a nested class defined outside is.
	pcEnum->mpcScope = mpcSymbols->CreateScope(CPPSC_Enum, mpcScope, pcSymbol);
	pcEnum->mpcScope->mpcQualifier = pcQualifier;
	if (pcSymbol && (miTentative == 0))
	{
		pcSymbol->mpcMembers = pcEnum->mpcScope;
	}

	Next();
	pcEnum->mbBody = true;
	sOutside = SaveState();
	mpcScope = pcEnum->mpcScope;
	mbNoGreater = false;
	while (!Is(CT_CloseCurlyBracket))
	{
		if (!IsIdentifier())
		{
			RestoreState(&sOutside);
			Error("Expected an enumerator.");
			return NULL;
		}
		pcEnumerator = mpcMemory->Create<CCPPSyntaxEnumerator>(pcEnum);
		pcEnumerator->miFirstToken = CurrentToken();
		pcEnumerator->miName = CurrentToken();
		lliName = GetIdentifier();
		Next();

		ParseAttributes(&pcEnumerator->macpAttributes, pcEnumerator);
		if (Accept(CT_Assignment))
		{
			pcEnumerator->mpcValue = ParseConstantExpression(pcEnumerator);
			if (!pcEnumerator->mpcValue)
			{
				RestoreState(&sOutside);
				return NULL;
			}
		}

		//An enumerator is declared after its definition, so its own value names the x outside in enum { x = x };, and
		//it can be used in the values of the ones after it.  [basic.scope.pdecl] 3
		CheckRedeclaration(lliName, CPPSK_Enumerator, false, pcEnumerator->miName, (pcEnum->mbScoped || bSpecialisation) ? pcEnum->mpcScope : pcDeclarationScope);
		pcEnumeratorSymbol = Declare(lliName, pcEnumerator->miName, CPPSK_Enumerator, pcEnumerator, pcEnum->mpcScope);
		pcEnumerator->mpcSymbol = pcEnumeratorSymbol;
		if (pcEnumeratorSymbol && !pcEnum->mbScoped && !bSpecialisation)
		{
			pcDeclarationScope->AddAlias(lliName, pcEnumeratorSymbol, -1);
			if (mpapcRecorded && (pcDeclarationScope == mpcRecordScope))
			{
				mpapcRecorded->Add(&pcEnumeratorSymbol);
			}
		}
		pcEnumerator->miLastToken = PreviousToken();
		pcEnum->macpEnumerators.Add(pcEnumerator);

		if (!Accept(CT_Comma))
		{
			break;
		}
		if (Is(CT_CloseCurlyBracket))
		{
			pcEnum->mbTrailingComma = true;
		}
	}
	RestoreState(&sOutside);

	if (!Expect(CT_CloseCurlyBracket))
	{
		return NULL;
	}
	pcEnum->miLastToken = PreviousToken();
	return pcEnum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclaration* CCPPParser::ParseTemplateDeclaration(CCPPSyntax* pcParent, ECPPDeclarationContext eContext)
{
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPScope*						pcScope;
	bool							bDeclaringTemplate;

	//template < parameters > declaration, template<> for a specialisation and template declaration for an explicit
	//instantiation.  [temp] [temp.expl.spec] [temp.explicit]
	pcTemplate = mpcMemory->Create<CCPPSyntaxTemplateDeclaration>(pcParent);
	pcTemplate->miFirstToken = CurrentToken();
	pcTemplate->mbExtern = Accept(CT_extern);
	Expect(CT_template);

	bDeclaringTemplate = mbDeclaringTemplate;
	CheckSpecialisesInNamespace(pcTemplate, eContext);
	if (!Is(CT_LessThan))
	{
		pcTemplate->mbInstantiation = true;
		mbDeclaringTemplate = false;
		pcTemplate->mpcDeclaration = ParseDeclaration(pcTemplate, eContext);
		mbDeclaringTemplate = bDeclaringTemplate;
		if (!pcTemplate->mpcDeclaration)
		{
			return NULL;
		}
		pcTemplate->miLastToken = PreviousToken();
		CheckDeclaresOne(pcTemplate);
		return pcTemplate;
	}

	pcScope = PushScope(CPPSC_Template, NULL);
	pcTemplate->mpcScope = pcScope;
	if (!ParseTemplateParameters(pcTemplate))
	{
		PopScope(pcScope);
		return NULL;
	}

	//template<> declares specialisations, not templates.
	mbDeclaringTemplate = pcTemplate->macpParameters.NumElements() > 0;
	if (mbDeclaringTemplate)
	{
		miTemplates++;
	}
	pcTemplate->mpcDeclaration = ParseDeclaration(pcTemplate, eContext);
	if (pcTemplate->macpParameters.NumElements() > 0)
	{
		miTemplates--;
	}
	mbDeclaringTemplate = bDeclaringTemplate;
	PopScope(pcScope);
	if (!pcTemplate->mpcDeclaration)
	{
		return NULL;
	}
	pcTemplate->miLastToken = PreviousToken();
	CheckDeclaresOne(pcTemplate);
	if (pcTemplate->macpParameters.NumElements() > 0)
	{
		CheckTemplateDeclaration(pcTemplate);
	}
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit specialisation, template<>, and an explicit instantiation are
// written in a namespace, and not among a class's members, which later
// standards take a specialisation in.  [temp.expl.spec] 2, [temp.explicit] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckSpecialisesInNamespace(CCPPSyntaxTemplateDeclaration* pcTemplate, ECPPDeclarationContext eContext)
{
	if ((eContext != CPPDC_Class) || (miTentative > 0) || IsSkimming(pcTemplate->miFirstToken))
	{
		return;
	}
	if (!Is(CT_LessThan))
	{
		ErrorAt(pcTemplate->miFirstToken, (char*)"An explicit instantiation is written in a namespace, not in a class");
	}
	else if (IsAhead(1, CT_GreaterThan))
	{
		ErrorAt(pcTemplate->miFirstToken, (char*)"An explicit specialisation is written in a namespace, not in a class");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A template, an explicit specialisation and an explicit instantiation
// declare one thing: one declarator, and none after a class's or an enum's
// definition.  [temp] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckDeclaresOne(CCPPSyntaxTemplateDeclaration* pcTemplate)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntax*						pcType;
	bool							bDefines;

	if ((miTentative > 0) || (pcTemplate->mpcDeclaration->GetKind() != CPPS_SimpleDeclaration))
	{
		return;
	}
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcTemplate->mpcDeclaration;
	pcType = pcSimple->mpcSpecifiers ? pcSimple->mpcSpecifiers->mpcType : NULL;
	bDefines = pcType && ((pcType->GetKind() == CPPS_ClassSpecifier) || (pcType->GetKind() == CPPS_EnumSpecifier));
	if (pcSimple->macpDeclarators.NumElements() > (size)(bDefines ? 0 : 1))
	{
		ErrorAt(pcSimple->macpDeclarators.GetPtr(bDefines ? 0 : 1)->miFirstToken, (char*)"A declaration after template declares one thing: nothing else follows it");
	}
}


//Walks a node's descendants for a name, written alone, of the identifier.
class CCPPNameFinder : public CCPPSyntaxChildVisitor
{
public:
	int64			mlliName;
	CCPPParser*		mpcParser;
	bool			mbFound;

	void	Visit(CCPPSyntax* pcChild) override
	{
		CCPPSyntaxName*				pcName;
		CCPPSyntaxNameComponent*	pcFirst;

		if (mbFound)
		{
			return;
		}
		if (pcChild->GetKind() == CPPS_Name)
		{
			pcName = (CCPPSyntaxName*)pcChild;
			pcFirst = (!pcName->mbGlobal && (pcName->macpComponents.NumElements() >= 1)) ? pcName->GetComponent(0) : NULL;
			if (pcFirst && (pcFirst->meKind == CPPNC_Identifier) && (mpcParser->TokenIdentifier(pcFirst->miName) == mlliName))
			{
				mbFound = true;
				return;
			}
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A class template declared again (template<class T = int> struct A;
// then its definition) gives none of its parameters a default the first
// declaration gave.  [temp.param] 12
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckDefaultsOnce(CCPPSyntaxTemplateDeclaration* pcTemplate, CCPPSymbol* pcSymbol)
{
	CCPPSyntaxTemplateDeclaration**	ppcFirst;
	CCPPSyntaxTemplateDeclaration*	pcFirstTemplate;
	size							i;

	if (!pcSymbol || (pcSymbol->meKind != CPPSK_ClassTemplate) || (miTentative > 0))
	{
		return;
	}
	ppcFirst = mcFirstClassTemplates.Get((int64)(size)pcSymbol);
	if (!ppcFirst)
	{
		mcFirstClassTemplates.Put((int64)(size)pcSymbol, &pcTemplate);
		return;
	}
	pcFirstTemplate = *ppcFirst;
	if ((pcFirstTemplate == pcTemplate) || (pcFirstTemplate->miFirstToken == pcTemplate->miFirstToken) || (pcFirstTemplate->mpcTree != pcTemplate->mpcTree) || (pcFirstTemplate->macpParameters.NumElements() != pcTemplate->macpParameters.NumElements()))
	{
		return;
	}
	for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
	{
		if (pcTemplate->WrittenDefault(i) && pcFirstTemplate->WrittenDefault(i))
		{
			ErrorAt(pcTemplate->macpParameters.GetPtr(i)->miFirstToken, (char*)"A template parameter's default is given once, where the template is first declared to have it");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a template's parameter is a pack (class... T, int... N).
//
//////////////////////////////////////////////////////////////////////////
static bool IsTemplateParameterPack(CCPPSyntax* pcParameter)
{
	if (pcParameter->GetKind() == CPPS_TypeParameter)
	{
		return ((CCPPSyntaxTypeParameter*)pcParameter)->mbPack;
	}
	if (pcParameter->GetKind() == CPPS_Parameter)
	{
		return ((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator && ((CCPPSyntaxParameter*)pcParameter)->mpcDeclarator->IsPack();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A partial specialisation's arguments aren't the primary template's
// parameters as they are (A<T, U> of template<class T, class U> struct A),
// and a non-type argument it specialises isn't for a parameter whose type
// is the primary template's type parameter (template<class T, T V> struct
// C; then C<T, 1>).  [temp.class.spec] 8
//
// The primary's own list has a pack as its expansion (T...), so a
// specialisation naming its parameters in order is that list only when the
// primary has as many parameters and none of them is a pack: C<T> and
// C<T, U> of template<class... T> struct C specialise it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckPartialSpecialisation(CCPPSyntaxTemplateDeclaration* pcTemplate, CCPPSyntaxName* pcName)
{
	CCPPSyntaxTemplateDeclaration**	ppcPrimary;
	CCPPSyntaxNameComponent*		pcComponent;
	CCPPSyntax*						pcArgument;
	CCPPSyntax*						pcParameter;
	CCPPSyntax*						pcPrimaryParameter;
	CCPPSymbol*						pcArgumentSymbol;
	CCPPSymbol*						pcParameterSymbol;
	size							i;
	bool							bSame;

	pcComponent = pcName->GetLast();
	if ((miTentative > 0) || !pcName->mpcSymbol)
	{
		return;
	}
	bSame = pcComponent->macpTemplateArguments.NumElements() == pcTemplate->macpParameters.NumElements();
	for (i = 0; bSame && (i < pcComponent->macpTemplateArguments.NumElements()); i++)
	{
		pcArgument = pcComponent->macpTemplateArguments.GetPtr(i);
		pcParameter = pcTemplate->macpParameters.GetPtr(i);
		pcArgumentSymbol = ArgumentSymbol(pcArgument);
		pcParameterSymbol = (pcParameter->GetKind() == CPPS_TypeParameter) ? ((CCPPSyntaxTypeParameter*)pcParameter)->mpcSymbol : ((pcParameter->GetKind() == CPPS_Parameter) ? ((CCPPSyntaxParameter*)pcParameter)->mpcSymbol : NULL);
		bSame = pcArgumentSymbol && (pcArgumentSymbol == pcParameterSymbol);
	}
	ppcPrimary = mcFirstClassTemplates.Get((int64)(size)pcName->mpcSymbol);
	if (bSame && ppcPrimary)
	{
		bSame = (*ppcPrimary)->macpParameters.NumElements() == pcTemplate->macpParameters.NumElements();
		for (i = 0; bSame && (i < (*ppcPrimary)->macpParameters.NumElements()); i++)
		{
			bSame = !IsTemplateParameterPack((*ppcPrimary)->macpParameters.GetPtr(i));
		}
	}
	if (bSame)
	{
		ErrorAt(pcComponent->miFirstToken, (char*)"A partial specialisation's arguments are not the primary template's parameters as they are");
		return;
	}

	for (i = 0; ppcPrimary && (i < pcComponent->macpTemplateArguments.NumElements()) && (i < (*ppcPrimary)->macpParameters.NumElements()); i++)
	{
		pcArgument = pcComponent->macpTemplateArguments.GetPtr(i);
		pcPrimaryParameter = (*ppcPrimary)->macpParameters.GetPtr(i);
		if ((pcPrimaryParameter->GetKind() == CPPS_Parameter) && !ArgumentSymbol(pcArgument) && ((CCPPSyntaxParameter*)pcPrimaryParameter)->mpcSpecifiers &&
			((CCPPSyntaxParameter*)pcPrimaryParameter)->mpcSpecifiers->NamesTemplateParameter())
		{
			ErrorAt(pcArgument->miFirstToken, (char*)"A specialised non-type argument's parameter has no type that depends on the specialisation's parameters");
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol a template argument is just the name of (T, N), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::ArgumentSymbol(CCPPSyntax* pcArgument)
{
	CCPPSyntaxTypeId*			pcTypeId;
	CCPPSyntaxTypeSpecifier*	pcType;

	if (pcArgument->GetKind() == CPPS_IdExpression)
	{
		return ((CCPPSyntaxIdExpression*)pcArgument)->mpcName->mpcSymbol;
	}
	if (pcArgument->GetKind() != CPPS_TypeId)
	{
		return NULL;
	}
	pcTypeId = (CCPPSyntaxTypeId*)pcArgument;
	if (pcTypeId->mbPack || (pcTypeId->mpcDeclarator && !pcTypeId->mpcDeclarator->IsEmpty()) || !pcTypeId->mpcSpecifiers || (pcTypeId->mpcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)))
	{
		return NULL;
	}
	pcType = pcTypeId->mpcSpecifiers->mpcType;
	return (pcType && (pcType->GetKind() == CPPS_NamedTypeSpecifier)) ? ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName->mpcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// template<class T> enum A<T>::E : int { e1 }; defines a member enum of a
// class template, which the class declared: the one enum a template
// declaration declares.  An enum with a name of its own is no template.
// [temp.mem.enum] 1, [temp] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckMemberEnumDefinition(CCPPSyntaxEnumSpecifier* pcEnum)
{
	if (!pcEnum->mpcName || pcEnum->mpcName->IsSimple() || !pcEnum->mpcName->GetQualifier() || !pcEnum->mpcName->GetQualifier()->mbTemplateArguments)
	{
		ErrorAt(pcEnum->miFirstToken, (char*)"An enum is no template: only a class template's member enum is defined in a template declaration");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a template's parameters and declaration may not be.  A parameter
// pack has no default; in a class, alias or variable template a default is
// followed only by defaults (or a pack), and a pack is the last parameter;
// a partial specialisation's have no defaults.  A non-type parameter isn't
// of a class type.  A member function template isn't virtual.  An alias
// template's type doesn't name the alias template.  [temp.param] 7, 9, 11,
// [temp.class.spec] 8, [temp.mem] 3, [temp.alias] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckTemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplate)
{
	CCPPSyntax*						pcDeclaration;
	CCPPSyntax*						pcParameter;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxParameter*			pcValue;
	CCPPSyntaxTypeParameter*		pcType;
	CCPPSyntaxClassSpecifier*		pcClass;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSymbol*						pcTypeSymbol;
	CCPPNameFinder					cFinder;
	size							i;
	bool							bDefault;
	bool							bPack;
	bool							bDefaulted;
	bool							bClassLike;
	bool							bPartial;

	pcDeclaration = pcTemplate->mpcDeclaration;
	pcSpecifiers = NULL;
	bClassLike = false;
	bPartial = false;
	if (pcDeclaration->GetKind() == CPPS_AliasDeclaration)
	{
		bClassLike = true;
		cFinder.mlliName = TokenIdentifier(((CCPPSyntaxAliasDeclaration*)pcDeclaration)->miName);
		cFinder.mpcParser = this;
		cFinder.mbFound = false;
		cFinder.NodeField((CCPPSyntax**)&((CCPPSyntaxAliasDeclaration*)pcDeclaration)->mpcType);
		if (cFinder.mbFound)
		{
			ErrorAt(pcDeclaration->miFirstToken, (char*)"An alias template's type can't name the alias template");
		}
	}
	else if (pcDeclaration->GetKind() == CPPS_SimpleDeclaration)
	{
		pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
		pcSpecifiers = pcSimple->mpcSpecifiers;
		pcInit = (pcSimple->macpDeclarators.NumElements() > 0) ? (CCPPSyntaxInitDeclarator*)pcSimple->macpDeclarators.GetPtr(0) : NULL;
		if (!pcInit && pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_ClassSpecifier))
		{
			bClassLike = true;
			pcClass = (CCPPSyntaxClassSpecifier*)pcSpecifiers->mpcType;
			bPartial = pcClass->mpcName && pcClass->mpcName->GetLast() && pcClass->mpcName->GetLast()->mbTemplateArguments;
			if (pcClass->mpcName && !bPartial)
			{
				CheckDefaultsOnce(pcTemplate, pcClass->mpcSymbol);
			}
			else if (bPartial)
			{
				CheckPartialSpecialisation(pcTemplate, pcClass->mpcName);
			}
		}
		else if (!pcInit && pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_ElaboratedTypeSpecifier) && ((CCPPSyntaxElaboratedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName)
		{
			CheckDefaultsOnce(pcTemplate, ((CCPPSyntaxElaboratedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName->mpcSymbol);
		}
		else if (!pcInit && pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_EnumSpecifier))
		{
			CheckMemberEnumDefinition((CCPPSyntaxEnumSpecifier*)pcSpecifiers->mpcType);
		}
		else if (pcInit && pcInit->mpcDeclarator && !pcInit->mpcDeclarator->IsFunction())
		{
			bClassLike = true;
		}
	}
	else if (pcDeclaration->GetKind() == CPPS_FunctionDefinition)
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcSpecifiers;
	}
	if (pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_VIRTUAL))
	{
		ErrorAt(pcDeclaration->miFirstToken, (char*)"A member function template can't be virtual");
	}

	bDefaulted = false;
	for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
	{
		pcParameter = pcTemplate->macpParameters.GetPtr(i);
		bDefault = false;
		bPack = false;
		if (pcParameter->GetKind() == CPPS_TypeParameter)
		{
			pcType = (CCPPSyntaxTypeParameter*)pcParameter;
			bDefault = pcType->mpcDefault != NULL;
			bPack = pcType->mbPack;
		}
		else if (pcParameter->GetKind() == CPPS_Parameter)
		{
			pcValue = (CCPPSyntaxParameter*)pcParameter;
			bDefault = pcValue->mpcDefault != NULL;
			bPack = pcValue->mpcDeclarator && pcValue->mpcDeclarator->IsPack();
			pcTypeSymbol = (pcValue->mpcSpecifiers && pcValue->mpcSpecifiers->GetTypeName()) ? pcValue->mpcSpecifiers->GetTypeName()->mpcSymbol : NULL;
			if (pcTypeSymbol && ((pcTypeSymbol->meKind == CPPSK_Class) || (pcTypeSymbol->meKind == CPPSK_ClassTemplate)) && !(pcValue->mpcDeclarator && ((pcValue->mpcDeclarator->NumPointers() > 0) || pcValue->mpcDeclarator->mpcNested)))
			{
				ErrorAt(pcParameter->miFirstToken, (char*)"A non-type template parameter isn't of a class type");
			}
		}
		if (bPack && bDefault)
		{
			ErrorAt(pcParameter->miFirstToken, (char*)"A template parameter pack has no default");
		}
		else if (bPartial && bDefault)
		{
			ErrorAt(pcParameter->miFirstToken, (char*)"A partial specialisation's template parameters have no defaults");
		}
		else if (bClassLike && !bPartial && bDefaulted && !bDefault && !bPack)
		{
			ErrorAt(pcParameter->miFirstToken, (char*)"A template parameter after one with a default has a default too");
		}
		else if (bClassLike && !bPartial && bPack && (i + 1 < pcTemplate->macpParameters.NumElements()))
		{
			ErrorAt(pcParameter->miFirstToken, (char*)"A class template's parameter pack is its last parameter");
		}
		bDefaulted |= bDefault;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The default of a type parameter or a template template parameter, if it has
// one, after its name.  A template's is read as an argument is: only an
// instance can say what the A of T::template A is.  [temp.param] 14
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::EndTypeParameter(CCPPSyntaxTypeParameter* pcType)
{
	if (Accept(CT_Assignment))
	{
		pcType->mpcDefault = pcType->mpcTemplate ? ParseTemplateArgument(pcType) : ParseTypeId(pcType);
		if (!pcType->mpcDefault)
		{
			return NULL;
		}
		if ((pcType->mpcDefault->GetKind() != CPPS_TypeId) && (pcType->mpcDefault->GetKind() != CPPS_IdExpression))
		{
			Error("Expected the name of a class template or an alias template.");
			return NULL;
		}
	}
	pcType->miLastToken = PreviousToken();
	return pcType;
}


//////////////////////////////////////////////////////////////////////////
//
// template<class> class C (= Default): a template parameter that is a class
// template, with template parameters of its own, in a scope of their own.
// [temp.param] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::ParseTemplateTemplateParameter(CCPPSyntax* pcParent)
{
	CCPPSyntaxTypeParameter*	pcType;
	CCPPScope*					pcScope;
	int64						lliName;
	bool						bParameters;

	pcType = mpcMemory->Create<CCPPSyntaxTypeParameter>(pcParent);
	pcType->miFirstToken = CurrentToken();
	pcType->mpcTemplate = mpcMemory->Create<CCPPSyntaxTemplateDeclaration>(pcType);
	pcType->mpcTemplate->miFirstToken = CurrentToken();
	Expect(CT_template);
	pcScope = PushScope(CPPSC_Template, NULL);
	pcType->mpcTemplate->mpcScope = pcScope;
	bParameters = ParseTemplateParameters(pcType->mpcTemplate);
	PopScope(pcScope);
	pcType->mpcTemplate->miLastToken = PreviousToken();
	if (!bParameters || (!Is(CT_class) && !Is(CT_typename)))
	{
		Error("Expected class after a template template parameter's parameters.");
		return NULL;
	}
	pcType->mbTypename = Is(CT_typename);
	Next();
	pcType->mbPack = Accept(CT_Elipsis);
	if (IsIdentifier())
	{
		pcType->miName = CurrentToken();
		lliName = GetIdentifier();
		Next();
		pcType->mpcSymbol = Declare(lliName, pcType->miName, CPPSK_TemplateTemplateParameter, pcType, mpcScope);
	}
	return EndTypeParameter(pcType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ParseTemplateParameters(CCPPSyntaxTemplateDeclaration* pcTemplate)
{
	CCPPSyntax*		pcParameter;
	bool			bNoGreater;

	//< template-parameter-list >  [temp.param]
	if (!Expect(CT_LessThan))
	{
		return false;
	}
	bNoGreater = mbNoGreater;
	mbNoGreater = true;
	while (!IsCloseAngle())
	{
		pcParameter = ParseTemplateParameter(pcTemplate);
		if (!pcParameter)
		{
			mbNoGreater = bNoGreater;
			return false;
		}
		pcTemplate->macpParameters.Add(pcParameter);
		if (!Accept(CT_Comma))
		{
			break;
		}
	}
	mbNoGreater = bNoGreater;
	if (!AcceptCloseAngle())
	{
		return Error("Expected '>' to end the template parameters.");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPParser::ParseTemplateParameter(CCPPSyntax* pcParent)
{
	CCPPSyntaxTypeParameter*	pcType;
	CCPPSyntaxParameter*		pcValue;
	int64						lliName;
	int							i;

	//class T, typename... Ts, class T = int or a parameter-declaration like int N = 3.
	if (Is(CT_class) || Is(CT_typename))
	{
		i = 1;
		if (IsAhead(i, CT_Elipsis))
		{
			i++;
		}
		if (IsIdentifierAhead(i))
		{
			i++;
		}
		if (IsAhead(i, CT_Comma) || IsAhead(i, CT_GreaterThan) || IsAhead(i, CT_RightShift) || IsAhead(i, CT_Assignment))
		{
			pcType = mpcMemory->Create<CCPPSyntaxTypeParameter>(pcParent);
			pcType->miFirstToken = CurrentToken();
			pcType->mbTypename = Is(CT_typename);
			Next();
			pcType->mbPack = Accept(CT_Elipsis);
			if (IsIdentifier())
			{
				pcType->miName = CurrentToken();
				lliName = GetIdentifier();
				Next();
				pcType->mpcSymbol = Declare(lliName, pcType->miName, CPPSK_TypeParameter, pcType, mpcScope);
			}
			return EndTypeParameter(pcType);
		}
	}

	if (Is(CT_template))
	{
		return ParseTemplateTemplateParameter(pcParent);
	}

	pcValue = ParseParameter(pcParent);
	if (pcValue && pcValue->mpcSymbol)
	{
		pcValue->mpcSymbol->meKind = CPPSK_ValueParameter;
	}
	return pcValue;
}


//////////////////////////////////////////////////////////////////////////
//
// An enum declared again is scoped or not as it was first, with the same
// underlying type: a scoped one's is int where none is given.  An explicit
// specialisation's (bSpecialisation) is the instance's, E : int for a
// template's E : T: only the unit can compare it (CCPPEnums::Specialise).
// [dcl.enum] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckEnumRedeclaration(CCPPSymbol* pcSymbol, CCPPSyntaxEnumSpecifier* pcEnum, bool bSpecialisation)
{
	SCPPEnumFirst*	psFirst;
	SCPPEnumFirst	sFirst;
	int				iFirst;
	int				iLast;
	int				iType;
	bool			bSame;

	if (!pcSymbol || (miTentative > 0) || IsSkimming(pcEnum->miFirstToken))
	{
		return;
	}
	iFirst = pcEnum->mpcBase ? pcEnum->mpcBase->miFirstToken : -1;
	iLast = pcEnum->mpcBase ? pcEnum->mpcBase->miLastToken : -1;
	psFirst = mcEnumFirsts.Get((int64)(size)pcSymbol);
	if (!psFirst)
	{
		sFirst.bScoped = pcEnum->mbScoped;
		sFirst.iBaseFirst = iFirst;
		sFirst.iBaseLast = iLast;
		mcEnumFirsts.Put((int64)(size)pcSymbol, &sFirst);
		return;
	}
	bSame = psFirst->bScoped == pcEnum->mbScoped;
	if ((psFirst->iBaseFirst == -1) != (iFirst == -1))
	{
		//Without one a scoped enumeration's is int; an unscoped one's isn't fixed, which is another enumeration's.
		iType = (iFirst == -1) ? psFirst->iBaseFirst : iFirst;
		bSame = bSame && pcEnum->mbScoped && (bSpecialisation || ((iType == ((iFirst == -1) ? psFirst->iBaseLast : iLast)) && mpcTokeniser->Get(iType)->Is(CT_int)));
	}
	else if ((iFirst != -1) && !bSpecialisation)
	{
		bSame = bSame && SameTokens(psFirst->iBaseFirst, psFirst->iBaseLast, iFirst, iLast);
	}
	if (!bSame)
	{
		ErrorAt(pcEnum->miFirstToken, (char*)"An enum declared again is scoped as it was, with the same underlying type");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a class's members may not be, seen in its definition alone: a
// union has no base and no virtual function; a local class has no static
// data member and no member template; a static member function isn't
// const, volatile or ref-qualified; a static data member doesn't have the
// class's name, nor is it constexpr without an initialiser; and a data
// member is declared once.  [class.union] 2, [class.local] 4, [temp.mem] 2,
// [class.static.mfct] 2, [class.static.data] 3, [class.mem] 1, 13
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckClassMembers(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPSyntax*						pcMember;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxFunctionSuffix*		pcSuffix;
	CArrayInt64						alliNames;
	size							i;
	size							j;
	bool							bLocal;
	bool							bUnion;
	int64							lliName;

	if ((miTentative > 0) || IsSkimming(pcClass->miFirstToken))
	{
		return;
	}
	bUnion = pcClass->meKey == CT_union;
	if (bUnion && (pcClass->macpBases.NumElements() > 0))
	{
		ErrorAt(pcClass->miFirstToken, (char*)"A union has no base class");
	}
	bLocal = IsLocalClass(pcClass);
	alliNames.Init();
	for (i = 0; i < pcClass->macpMembers.NumElements(); i++)
	{
		pcMember = pcClass->macpMembers.GetPtr(i);
		if (pcMember->GetKind() == CPPS_TemplateDeclaration)
		{
			if (bLocal)
			{
				ErrorAt(pcMember->miFirstToken, (char*)"A local class has no member template");
			}
			continue;
		}
		if (pcMember->GetKind() == CPPS_FunctionDefinition)
		{
			pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcMember)->mpcSpecifiers;
			pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcMember)->mpcDeclarator;
		}
		else if (pcMember->GetKind() == CPPS_SimpleDeclaration)
		{
			pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcMember)->mpcSpecifiers;
			pcDeclarator = NULL;
		}
		else
		{
			continue;
		}
		if (!pcSpecifiers || (pcSpecifiers->muiFlags & (CPPDS_FRIEND | CPPDS_TYPEDEF)))
		{
			continue;
		}
		if (bUnion && (pcSpecifiers->muiFlags & CPPDS_VIRTUAL))
		{
			ErrorAt(pcMember->miFirstToken, (char*)"A union has no virtual function");
		}
		for (j = 0; pcDeclarator || (j < ((pcMember->GetKind() == CPPS_SimpleDeclaration) ? ((CCPPSyntaxSimpleDeclaration*)pcMember)->macpDeclarators.NumElements() : 0)); j++)
		{
			pcInit = pcDeclarator ? NULL : (CCPPSyntaxInitDeclarator*)((CCPPSyntaxSimpleDeclaration*)pcMember)->macpDeclarators.GetPtr(j);
			if (pcInit)
			{
				pcDeclarator = pcInit->mpcDeclarator;
			}
			if (pcDeclarator->IsFunction())
			{
				pcSuffix = pcDeclarator->GetFunctionSuffix();
				if ((pcSpecifiers->muiFlags & CPPDS_STATIC) && pcSuffix && (pcSuffix->macpQualifiers.NumElements() > 0))
				{
					ErrorAt(pcDeclarator->miFirstToken, (char*)"A static member function isn't const, volatile, & or &&: it has no object");
				}
				CheckSpecialMember(pcClass, pcSpecifiers, pcDeclarator);
			}
			else if (pcInit && pcInit->mpcSymbol && !pcInit->mpcBitField)
			{
				lliName = pcInit->mpcSymbol->mlliName;
				if (pcSpecifiers->muiFlags & CPPDS_STATIC)
				{
					if (bLocal)
					{
						ErrorAt(pcDeclarator->miFirstToken, (char*)"A local class has no static data member");
					}
					if (pcClass->mpcSymbol && (lliName == pcClass->mpcSymbol->mlliName))
					{
						ErrorAt(pcDeclarator->miFirstToken, (char*)"A static data member doesn't have its class's name");
					}
					if ((pcSpecifiers->muiFlags & CPPDS_CONSTEXPR) && !pcInit->mpcInitializer)
					{
						ErrorAt(pcDeclarator->miFirstToken, (char*)"A constexpr static data member is initialised in its class");
					}
				}
				if (alliNames.Contains(&lliName))
				{
					ErrorAt(pcDeclarator->miFirstToken, (char*)"The class's member is declared twice");
				}
				alliNames.Add(lliName);
			}
			pcDeclarator = NULL;
		}
	}
	alliNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a constructor, conversion function or destructor's declaration
// isn't: a constructor virtual or static, a constructor or conversion
// function with a return type written, a conversion function or destructor
// with a parameter.  [class.ctor] 4, 6, [class.conv.fct] 1, [class.dtor] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckSpecialMember(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	bool						bType;
	bool						bConstructor;

	pcName = pcDeclarator->GetName();
	pcComponent = pcName ? pcName->GetLast() : NULL;
	pcSuffix = pcDeclarator->GetFunctionSuffix();
	if (!pcComponent || !pcSuffix || (pcName->macpComponents.NumElements() != 1))
	{
		return;
	}
	bType = pcSpecifiers->NamesType();
	bConstructor = (pcComponent->meKind == CPPNC_Identifier) && (pcComponent->miName != -1) && pcClass->mpcSymbol && (GetTokenIdentifier(pcComponent->miName) == pcClass->mpcSymbol->mlliName);
	if (bConstructor && (pcSpecifiers->muiFlags & (CPPDS_VIRTUAL | CPPDS_STATIC)))
	{
		ErrorAt(pcDeclarator->miFirstToken, (char*)"A constructor is neither virtual nor static");
	}
	else if (bConstructor && bType)
	{
		ErrorAt(pcDeclarator->miFirstToken, (char*)"A constructor has no return type");
	}
	else if ((pcComponent->meKind == CPPNC_Conversion) && bType)
	{
		ErrorAt(pcDeclarator->miFirstToken, (char*)"A conversion function has no return type written: its name says it");
	}
	else if (((pcComponent->meKind == CPPNC_Conversion) || (pcComponent->meKind == CPPNC_Destructor)) && (pcSuffix->NumParameters() > 0))
	{
		ErrorAt(pcDeclarator->miFirstToken, (char*)"A conversion function or destructor takes no parameter");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// union { ... }; is an anonymous union: it has only public data members
// that aren't static, and in a named namespace or the global one it is
// static; directly in an unnamed namespace it needn't be (g++ refuses it
// there).  [class.union] 5, 6
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckAnonymousUnion(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECPPDeclarationContext eContext)
{
	CCPPSyntaxClassSpecifier*	pcUnion;
	CCPPSyntax*					pcMember;
	CCPPSyntaxDeclSpecifiers*	pcMemberSpecifiers;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	size						i;
	size						j;
	bool						bData;

	if (!pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier) || (miTentative > 0) || IsSkimming(pcSpecifiers->miFirstToken))
	{
		return;
	}
	pcUnion = (CCPPSyntaxClassSpecifier*)pcSpecifiers->mpcType;
	if ((pcUnion->meKey != CT_union) || pcUnion->mpcName)
	{
		return;
	}
	if ((eContext == CPPDC_Namespace) && !(pcSpecifiers->muiFlags & CPPDS_STATIC) && !(mpcScope && mpcScope->IsUnnamedNamespace()))
	{
		ErrorAt(pcSpecifiers->miFirstToken, (char*)"An anonymous union at namespace scope is static");
	}
	for (i = 0; i < pcUnion->macpMembers.NumElements(); i++)
	{
		pcMember = pcUnion->macpMembers.GetPtr(i);
		if (pcMember->GetKind() == CPPS_AccessSpecifier)
		{
			bData = ((CCPPSyntaxAccessSpecifier*)pcMember)->meAccess == CPPA_Public;
		}
		else if (pcMember->GetKind() == CPPS_SimpleDeclaration)
		{
			pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcMember;
			pcMemberSpecifiers = pcDeclaration->mpcSpecifiers;
			bData = pcMemberSpecifiers && !(pcMemberSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_TYPEDEF | CPPDS_FRIEND)) && (pcDeclaration->macpDeclarators.NumElements() > 0) &&
					!(pcMemberSpecifiers->mpcType && (pcMemberSpecifiers->mpcType->GetKind() == CPPS_ClassSpecifier) && ((CCPPSyntaxClassSpecifier*)pcMemberSpecifiers->mpcType)->mpcName);
			for (j = 0; bData && (j < pcDeclaration->macpDeclarators.NumElements()); j++)
			{
				bData = !((CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(j))->mpcDeclarator->IsFunction();
			}
		}
		else
		{
			bData = (pcMember->GetKind() == CPPS_EmptyDeclaration) || (pcMember->GetKind() == CPPS_StaticAssert);
		}
		if (!bData)
		{
			ErrorAt(pcMember->miFirstToken, (char*)"An anonymous union has only public data members that aren't static");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class is defined in a function (or is a member of one that
// is).  [class.local]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsLocalClass(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPScope*	pcScope;

	for (pcScope = pcClass->mpcScope ? pcClass->mpcScope->mpcParent : NULL; pcScope; pcScope = pcScope->mpcParent)
	{
		if ((pcScope->meKind == CPPSC_Function) || (pcScope->meKind == CPPSC_Block))
		{
			return true;
		}
		if (pcScope->meKind == CPPSC_Namespace)
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A class defined outside the class or namespace that qualifies its name
// (pcComponent its last component): an error if that declares no class of
// the name, or if it is defined already.  A class template's member class
// may be a partial specialisation's (SpecialisationType), and a second
// definition of one is found where it is kept
// (CCPPInstantiator::AddOutsideDefinition).  [class.nest] 3,
// [namespace.memdef] 2, [basic.def.odr] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::CheckNestedDefinition(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxNameComponent* pcComponent)
{
	CCPPSyntaxName*	pcName;
	CCPPSymbol*		pcSymbol;
	CCPPSyntax*		pcParent;

	pcName = pcClass->mpcName;
	pcSymbol = pcName->mpcSymbol;
	if ((miTentative != 0) || IsSkimming(pcClass->miFirstToken) || !pcComponent || pcComponent->mbTemplateArguments || !pcName->mpcLookup)
	{
		return;
	}
	for (pcParent = pcClass->mpcParent; pcParent && (pcParent->GetKind() != CPPS_TemplateDeclaration); pcParent = pcParent->mpcParent)
	{
	}
	if (!pcSymbol)
	{
		if ((pcName->macpComponents.NumElements() < 2) || !SpecialisationType((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(pcName->macpComponents.NumElements() - 2), GetTokenIdentifier(pcComponent->miName)))
		{
			ErrorAt(pcComponent->miName, "The qualified name is of nothing its namespace or class declares");
		}
		return;
	}
	if (pcSymbol->mpcDeclaration && (pcSymbol->mpcDeclaration->GetKind() == CPPS_ClassSpecifier) && (pcSymbol->mpcDeclaration != pcClass) && !pcParent)
	{
		ErrorAt(pcComponent->miName, "The class is defined twice");
		return;
	}
	if (!pcParent)
	{
		pcSymbol->mpcDeclaration = pcClass;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The members of a specialisation that is being defined are kept, with its
// name (pcComponent, B<long>) and what that finds, for a name through an
// instance of it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::AddSpecialisationScope(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcNamed)
{
	SCPPSpecialisationScope*	psScope;
	CCPPSyntax*					pcParent;

	for (pcParent = pcClass->mpcParent; pcParent && (pcParent->GetKind() != CPPS_TemplateDeclaration); pcParent = pcParent->mpcParent)
	{
	}
	psScope = masSpecialisationScopes.Add();
	psScope->pcScope = pcClass->mpcScope;
	psScope->pcNamed = pcNamed;
	psScope->pcComponent = pcComponent;
	psScope->bExplicit = pcParent && (((CCPPSyntaxTemplateDeclaration*)pcParent)->macpParameters.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class is defined after template<> as an instance's member
// written without arguments of its own: template<> struct A<int>::X { ... }
// and template<> template<class U> struct A<int>::P { ... }.
// [temp.expl.spec] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsMemberSpecialisation(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPSyntax*						pcParent;
	CCPPSyntaxTemplateDeclaration*	pcOutermost;

	if (!pcClass->mpcName || !pcClass->mpcName->IsQualified() || !pcClass->mpcName->GetLast() || pcClass->mpcName->GetLast()->mbTemplateArguments)
	{
		return false;
	}
	pcOutermost = NULL;
	for (pcParent = pcClass->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_TemplateDeclaration)
		{
			pcOutermost = (CCPPSyntaxTemplateDeclaration*)pcParent;
		}
	}
	return pcOutermost && (pcOutermost->macpParameters.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two identifiers are the same name: a template parameter's is its
// place in its parameter list, as a member defined outside its class
// template may name the parameters its own way.  [temp.over.link] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::SameName(int iToken, int iOther)
{
	SCPPTokenSymbol*	psToken;
	SCPPTokenSymbol*	psOther;
	int					iDepth;
	int					iOtherDepth;
	int					iIndex;
	int					iOtherIndex;
	bool				bParameter;
	bool				bOtherParameter;

	psToken = mpcTree->GetTokenSymbol(iToken);
	psOther = mpcTree->GetTokenSymbol(iOther);
	bParameter = psToken && TemplateParameterPlace(psToken->pcSymbol, &iDepth, &iIndex);
	bOtherParameter = psOther && TemplateParameterPlace(psOther->pcSymbol, &iOtherDepth, &iOtherIndex);
	if (bParameter && bOtherParameter)
	{
		return (iDepth == iOtherDepth) && (iIndex == iOtherIndex);
	}
	return (bParameter == bOtherParameter) && (GetTokenIdentifier(iToken) == GetTokenIdentifier(iOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a template parameter is: how many template declarations the one it
// is of is in, and its place in that one's list.  False if the symbol isn't
// a template parameter's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::TemplateParameterPlace(CCPPSymbol* pcSymbol, int* piDepth, int* piIndex)
{
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntax*						pcParent;
	size							i;

	pcParent = (pcSymbol && pcSymbol->mpcDeclaration) ? pcSymbol->mpcDeclaration->mpcParent : NULL;
	if (!pcParent || (pcParent->GetKind() != CPPS_TemplateDeclaration))
	{
		return false;
	}
	pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcParent;
	for (i = 0; (i < pcTemplate->macpParameters.NumElements()) && (pcTemplate->macpParameters.GetPtr(i) != pcSymbol->mpcDeclaration); i++)
	{
	}
	if (i == pcTemplate->macpParameters.NumElements())
	{
		return false;
	}
	*piIndex = (int)i;
	*piDepth = 0;
	for (pcParent = pcParent->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		*piDepth += (pcParent->GetKind() == CPPS_TemplateDeclaration) ? 1 : 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two runs of tokens are the same words and names.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::SameTokens(int iFirst, int iLast, int iOtherFirst, int iOtherLast)
{
	CCPPToken*	pcToken;
	CCPPToken*	pcOther;
	int			i;

	if ((iLast - iFirst) != (iOtherLast - iOtherFirst))
	{
		return false;
	}
	for (i = 0; i <= iLast - iFirst; i++)
	{
		pcToken = mpcTokeniser->Get(iFirst + i);
		pcOther = mpcTokeniser->Get(iOtherFirst + i);
		if (!pcToken || !pcOther)
		{
			return false;
		}
		if (pcToken->IsReservedWord() && pcOther->IsReservedWord())
		{
			if (((CCTReservedWord*)pcToken)->GetToken() != ((CCTReservedWord*)pcOther)->GetToken())
			{
				return false;
			}
		}
		else if (pcToken->IsIdentifier() && pcOther->IsIdentifier())
		{
			if (!SameName(iFirst + i, iOtherFirst + i))
			{
				return false;
			}
		}
		else if (!SameText(pcToken, pcOther))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two tokens are written the same: a number's, say.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::SameText(CCPPToken* pcToken, CCPPToken* pcOther)
{
	CChars	szToken;
	CChars	szOther;
	bool	bSame;

	szToken.Init();
	szOther.Init();
	pcToken->Append(&szToken, mpcTokeniser);
	pcOther->Append(&szOther, mpcTokeniser);
	bSame = szToken.Equals(&szOther);
	szOther.Kill();
	szToken.Kill();
	return bSame;
}
