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
#ifndef __C_P_P_PARSER_H__
#define __C_P_P_PARSER_H__
#include "BaseLib/MapLongTemplate.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayInt64.h"
#include "CppTokeniser.h"
#include "CPPSyntaxes.h"
#include "CppTokenCursor.h"
#include "CPPSyntaxEnums.h"


class CCPPHeaderIndex;
class CSourceFile;


//What parsing a declaration or statement changes as it goes and puts back when it ends: the scope, how deep in
//classes it is, whether a '>' ends an expression (mbNoGreater) and whether a template is being declared.  A failed
//one's is put back by RecoverAt.
struct SCPPParserState
{
	CCPPScope*	pcScope;
	int			iClassDepth;
	bool		bNoGreater;
	bool		bDeclaringTemplate;
};


//A member function body, parsed when its class is complete; or a member function's parameter's default argument or a
//non-static data member's initialiser, parsed then again so it finds the members declared after it.  [class.mem] 2,
//[basic.scope.class] 1
struct SCPPDeferredBody
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxParameter*			pcParameter;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPScope*						pcScope;
	int								iStart;
	int								iEnd;
};


//A tentative parse: where it started, the scope it started in, whether the parse around it had already failed, and
//the nodes, scopes and lazy declarations loaded before it (what it makes is taken back).
struct SCPPTentative
{
	SCPPParserPosition	sPosition;
	CCPPScope*			pcScope;
	bool				bSavedFailed;
	size				uiSyntaxes;
	size				uiScopes;
	size				uiLazy;
};


typedef CArrayTemplate<SCPPDeferredBody>	CArrayDeferredBodies;


//An enum's first declaration: whether it is scoped, and its underlying type's tokens (-1 for none), which every later
//declaration gives again.  [dcl.enum] 5
//Where a function body's labels and gotos start in the parser's lists (CCPPParser::BeginLabels), and the enclosing
//body's, put back when it ends.
struct SCPPLabelsStart
{
	size	uiLabels;
	size	uiGotos;
};


struct SCPPEnumFirst
{
	bool	bScoped;
	int		iBaseFirst;
	int		iBaseLast;
};


typedef CHashMapLongTemplate<SCPPEnumFirst>	CMapEnumFirsts;


//The members of a definition of a class that isn't the one its name's symbol has: a class template's partial or explicit
//specialisation (B<long>), and what an instance has for a nested class (A<int>::X) or a member class template
//(A<int>::P) of its class template.
struct SCPPSpecialisationScope
{
	CCPPScope*					pcScope;
	CCPPSymbol*					pcNamed;		//The class or class template the name finds.
	CCPPSyntaxNameComponent*	pcComponent;	//The last part of the name it is defined with.
	bool						bExplicit;		//After template<>: it is one class, whatever is written with its name.
};


typedef CArrayTemplate<SCPPSpecialisationScope>	CArraySpecialisationScopes;


//What a part of a name after a :: is wanted for (CCPPParser::IsOtherMember).
enum ECPPMemberWanted
{
	CPPMW_Value,		//An expression's name.
	CPPMW_Type,			//A type's.
	CPPMW_Qualifier,	//What the parts after it are members of.
};


enum ECPPDeclarationContext
{
	CPPDC_Namespace,
	CPPDC_Class,
	CPPDC_Block,
	CPPDC_Parameter,
	CPPDC_Condition,
	CPPDC_ForInit,
	CPPDC_TypeId,
	CPPDC_ConversionTypeId,  //The type after operator: an unknown name in it is a type (of the object's class, in s.operator I()).
};


//What ParseDeclSpecifiers does after a specifier is looked for.
enum ECPPDeclSpecifierStep
{
	CPPDSS_Next,	//One was parsed: look for another.
	CPPDSS_Stop,	//There isn't one here: they have ended.
	CPPDSS_Failed,
};


enum ECPPDeclaratorKind
{
	CPPDK_Named,		//A declarator-id is required.
	CPPDK_Abstract,		//No declarator-id, as in a type-id.
	CPPDK_Either,		//Parameters may or may not have names.
};


//C++14 recursive descent parser.  Names are looked up as they are parsed so types can be told from values.  Member
//function bodies are parsed when their class is complete.  Declarations in system headers are only skimmed: their
//function bodies are skipped (unless the unit is compiled, SetSystemBodies) and parse errors in them are ignored.
//Design page: Docs/compiler/design/front-end.md
class CCPPParser : public CCPPLazyLoader, protected CCPPTokenCursor
{
protected:
	CCPPTokeniser*			mpcTokeniser;
	CCPPSyntaxTree*			mpcTree;
	CCPPSyntaxMemory*		mpcMemory;
	CCPPSymbolTable*		mpcSymbols;
	CCPPScope*				mpcScope;

	int						miTentative;			//Parsing to see if something is a declaration; nothing is recorded.
	bool					mbFailed;				//The tentative parse failed.
	size					muiTentativeParses;		//How many tentative parses there have been (for tests).
	int						miTemplateArguments;	//Template arguments being parsed, nested; while above 0 each one's
	CHashMapLongTemplate<bool>	mcTypeIdArguments;		//decision (type-id or not) is kept by its first token.
	CHashMapLongTemplate<CCPPSyntaxTemplateDeclaration*>	mcFirstClassTemplates;	//Each class template's first declaration, by its symbol (CheckDefaultsOnce).
	CHashMapLongTemplate<CCPPSyntaxClassSpecifier*>	mcDerivedClasses;	//Each class with bases, by its scope (BaseMember).
	size					muiSpecialisedBases;	//Bases written as an explicit specialisation, and names that wait for a base's instance, so far.
	CArraySpecialisationScopes	masSpecialisationScopes;	//The members of each partial and explicit specialisation of a class template (SpecialisationMember).
	bool					mbParsed;		//The whole unit is parsed: what is read now is a declaration that was left (LoadDeclaration).
	bool					mbNoGreater;			//In a template argument list, where '>' ends the argument.
	bool					mbLambdaDeclarator;		//A lambda's parameters are being read: mutable is one of their qualifiers.
	bool					mbMemberName;			//The name after . or ->, which is a member of a type the parser doesn't know.
	ECPPLookup				meNameLookup;			//What the next name's last part is looked up as: a type after class, a namespace after using namespace.
	int						miClassDepth;
	bool					mbDeclaringTemplate;	//The declaration directly in a template declaration declares a template.
	int						miTemplates;			//Templates being parsed, nested: their bodies are parsed in a system header too (ParseFunctionDefinition).
	CMapEnumFirsts			mcEnumFirsts;			//Each enum's first declaration (CheckEnumRedeclaration).
	CArrayInt64				malliLabels;			//The labels of the function bodies being parsed, from muiLabelsStart the innermost's...
	CArrayTemplate<CCPPSymbol*>	mapcLabels;		//...each one's symbol (CPPSK_Label), its function's, in no scope (a label's name isn't an ordinary name).
	size					muiLabelsStart;
	CArrayInt				maiGotos;				//The label tokens of the gotos of the function bodies being parsed, resolved to their labels as each body ends...
	size					muiGotosStart;			//...from this one the innermost's.
	CArrayDeferredBodies	macDeferred;			//The bodies of member functions to parse once their class is complete, first found first...
	size					muiDeferredNext;		//...from this one: those before it have been.
	int						miErrors;
	int						miSkimmedErrors;
	bool					mbReportSkimmed;
	bool					mbSystemBodies;			//Function bodies in system headers are parsed, as templates' are: the unit is compiled (SetSystemBodies).
	int64					mlliFunction;
	int64					mlliFuncsig;
	int64					mlliFuncdname;
	int64					mlliPack;
	int						miPack;					//The current #pragma pack, as __pragma(pack(n)): 0 for none.
	CArrayInt				maiPacks;				//pack(push) saves miPack here.
	//noinspection LockConsistency: each unit has a parser of its own, and is given the index before it starts.
	CCPPHeaderIndex*		mpcHeaderIndex;			//Header declarations seen before, which are parsed when first used (SetHeaderIndex), or NULL.
	bool					mbHeaderReads;			//A declaration it has is left unparsed,
	bool					mbHeaderAdds;			//and one it hasn't is added to it.
	CArrayChars*			mpaszWholeHeaders;		//The headers that are parsed whole all the same (SetWholeHeaders), or NULL for none.
	CArrayTemplate<CCPPSymbol*>*	mpapcRecorded;	//The symbols the namespace declaration being parsed declares, for the index.
	CCPPScope*				mpcRecordScope;
	size					muiLazySkipped;			//Header declarations left unparsed...
	size					muiLazyLoaded;			//...and how many of them were parsed when used...
	size					muiLazyRead;			//...or read as parsed before (CPPSyntaxBlock).

public:
	int64							TokenIdentifier(int iToken);
	bool							IsReservedName(int64 lliName);
	void							Init(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree);
	void							Kill(void);
	bool							Parse(void);
	int								NumErrors(void) const;
	int								NumSkimmedErrors(void) const;
	void							ReportSkimmedErrors(bool bReport);
	void							SetSystemBodies(bool bSystemBodies);
	void							SetHeaderIndex(CCPPHeaderIndex* pcIndex, bool bReads = true, bool bAdds = true);
	void							SetWholeHeaders(CArrayChars* paszHeaders);
	void							LoadLazy(CCPPScope* pcScope, int64 lliName) override;
	size							NumLazySkipped(void) const;
	size							NumLazyLoaded(void) const;
	size							NumLazyRead(void) const;
	size							NumTentativeParses(void) const;

protected:
	//Lazy header declarations.  CppParserLazy.cpp
	bool							HeaderTokens(int iFirst, int iLast, CSourceFile** ppcFile, uint64* puiHash);
	bool							IsWholeHeader(CSourceFile* pcFile);
	bool							SkipLazy(CArraySyntax* papcDeclarations, CCPPSyntax* pcParent);
	void							RecordHeaderDeclaration(int iFirst, int iLast, CCPPSyntaxDeclaration* pcDeclaration, CArrayTemplate<CCPPSymbol*>* papcDeclared, bool bWrong);
	void							LoadDeclaration(CCPPSyntaxLazyDeclaration* pcLazy);
	bool							ReadDeclaration(CCPPSyntaxLazyDeclaration* pcLazy);
	void							LoadMembers(CCPPSyntaxLazyDeclaration* pcLazy);
	CCPPSymbol*						MemberDefinitionClass(CCPPSyntaxDeclaration* pcDeclaration);
	CCPPSyntaxLazyDeclaration*		UnloadedClass(const char* szName);
	bool							HasParsedSymbol(const char* szName);

	//Tokens (and CCPPTokenCursor's).  CppParser.cpp
	bool							Expect(ECppTokens eToken);
	SCPPParserState					SaveState(void);
	void							RestoreState(SCPPParserState* psState);
	void							RecoverAt(SCPPParserPosition sStart, SCPPParserState* psState, bool bStatement);
	bool							IsSkimming(void);
	bool							IsSkimming(int iToken);
	bool							IsDeclaringTemplate(void) const;
	bool							Error(char* szError);
	bool							ErrorAt(int iToken, char* szError);
	int64							GetTokenIdentifier(int iToken);
	void							BeginTentative(SCPPTentative* psTentative);
	bool							EndTentative(SCPPTentative* psTentative, bool bParsed);
	void							Resolve(int iToken, CCPPSymbol* pcSymbol, ECPPTokenRole eRole);
	bool							SkipBalanced(void);
	bool							IsDecltypeQualifier(void);
	bool							SkipPragma(void);
	bool							SkipFunctionBody(void);
	bool							SkipMemberInitializer(void);
	void							SkipDeclaration(void);
	void							SkipStatement(void);
	CCPPScope*						PushScope(ECPPScopeKind eKind, CCPPSymbol* pcOwner);
	void							PopScope(CCPPScope* pcScope);
	CCPPSymbol*						Declare(int64 lliName, int iToken, ECPPSymbolKind eKind, CCPPSyntax* pcDeclaration, CCPPScope* pcScope);
	CCPPScope*						ElaboratedScope(CCPPSyntax* pcParent);
	CCPPSymbol*						ReuseOrDeclare(CCPPSymbol* pcFound, int64 lliName, int iToken, ECPPSymbolKind eKind, CCPPSyntax* pcDeclaration, CCPPScope* pcScope);
	void							DeclareBuiltins(void);

	//Declarations.  CppParserDeclarations.cpp
	void							ParseDeclarations(CArraySyntax* papcDeclarations, CCPPSyntax* pcParent, bool bInBraces);
	CCPPSyntaxDeclaration*			ParseDeclaration(CCPPSyntax* pcParent, ECPPDeclarationContext eContext);
	CCPPSyntaxDeclaration*			ParseNamespace(CCPPSyntax* pcParent);
	CCPPSyntaxDeclaration*			ParseLinkageSpecification(CCPPSyntax* pcParent);
	CCPPSyntaxDeclaration*			ParseUsing(CCPPSyntax* pcParent);
	bool							NamesInstanceType(CCPPSyntaxUsingDeclaration* pcUsing);
	bool							IsUsingConflict(CCPPSymbol* pcSymbol);
	CCPPSyntaxDeclaration*			ParseStaticAssert(CCPPSyntax* pcParent);
	CCPPSyntaxDeclaration*			ParseAsmDeclaration(CCPPSyntax* pcParent);
	CCPPSyntaxDeclaration*			ParseSimpleDeclaration(CCPPSyntax* pcParent, ECPPDeclarationContext eContext);
	CCPPSyntaxDeclaration*			ParseFunctionDefinition(CCPPSyntax* pcParent, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, ECPPDeclarationContext eContext, int iFirstToken);
	bool							ParseFunctionBody(CCPPSyntaxFunctionDefinition* pcFunction);
	bool							ParseMemberInitializers(CCPPSyntaxFunctionDefinition* pcFunction);
	void							ResolveMemberInitializerName(CCPPSyntaxName* pcName);
	bool							IsFunctionDefinitionStart(void);
	bool							IsDeclaringSpecifiers(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	CCPPSymbol*						DeclareDeclarator(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcDeclaration, ECPPDeclarationContext eContext);
	CCPPSyntaxSimpleDeclaration*	NewSimpleDeclaration(CCPPSyntax* pcParent, CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	CCPPSyntaxDeclSpecifiers*		ParseDeclSpecifiers(CCPPSyntax* pcParent, ECPPDeclarationContext eContext);
	ECPPDeclSpecifierStep			ParseKeywordDeclSpecifier(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECPPDeclarationContext eContext, ECppTokens eToken, bool* pbType);
	ECPPDeclSpecifierStep			ParseNamedDeclSpecifier(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECPPDeclarationContext eContext, bool* pbType);
	void							AddKeywordSpecifier(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECppTokens eToken);
	CCPPSyntaxNamedTypeSpecifier*	ParseTypenameSpecifier(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	CCPPSyntaxDecltypeSpecifier*	ParseDecltypeSpecifier(CCPPSyntax* pcParent, ECppTokens eToken, bool bUnderlyingType);
	bool							IsUnknownNameAType(ECPPDeclarationContext eContext);
	CCPPSyntaxAttribute*			ParseAttribute(CCPPSyntax* pcParent);
	bool							IsAttributeStart(void);
	void							ParseAttributes(CArraySyntax* papcAttributes, CCPPSyntax* pcParent);
	CCPPSyntaxAlignasSpecifier*		ParseAlignasSpecifier(CCPPSyntax* pcParent);
	bool							IsDeclSpecifierKeyword(ECppTokens eToken);
	bool							DeclSpecifierFlag(ECppTokens eToken, uint32* puiFlag);
	bool							IsSimpleTypeKeyword(ECppTokens eToken);
	bool							IsTypeStartKeyword(ECppTokens eToken);
	bool							IsConstructorName(CCPPSyntaxName* pcName);
	CCPPSymbol*						GetTypeSymbol(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	CCPPScope*						TypeMembers(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSymbol* pcType);
	CCPPScope*						NamedMembers(CCPPSyntaxName* pcName, CCPPSymbol* pcSymbol);

	//Classes, enums and templates.  CppParserClasses.cpp
	CCPPSyntaxTypeSpecifier*		ParseClassSpecifier(CCPPSyntax* pcParent, bool bFriend);
	bool							ParseBaseSpecifiers(CCPPSyntaxClassSpecifier* pcClass);
	void							CheckTemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplate);
	void							CheckSpecialisesInNamespace(CCPPSyntaxTemplateDeclaration* pcTemplate, ECPPDeclarationContext eContext);
	void							CheckDeclaresOne(CCPPSyntaxTemplateDeclaration* pcTemplate);
	void							CheckMemberEnumDefinition(CCPPSyntaxEnumSpecifier* pcEnum);
	void							CheckDependentMemberTemplate(CCPPSyntaxMemberExpression* pcMember);
	void							CheckDefaultsOnce(CCPPSyntaxTemplateDeclaration* pcTemplate, CCPPSymbol* pcSymbol);
	void							CheckPartialSpecialisation(CCPPSyntaxTemplateDeclaration* pcTemplate, CCPPSyntaxName* pcName);
	CCPPSymbol*						ArgumentSymbol(CCPPSyntax* pcArgument);
	bool							ParseClassBody(CCPPSyntaxClassSpecifier* pcClass);
	void							SkipMember(CCPPSyntaxInitDeclarator* pcInit);
	void							ParseDeferredBodies(void);
	CCPPSyntaxTypeSpecifier*		ParseEnumSpecifier(CCPPSyntax* pcParent);
	CCPPSyntaxDeclaration*			ParseTemplateDeclaration(CCPPSyntax* pcParent, ECPPDeclarationContext eContext);
	CCPPSyntax*						EndTypeParameter(CCPPSyntaxTypeParameter* pcType);
	CCPPSyntax*						ParseTemplateTemplateParameter(CCPPSyntax* pcParent);
	bool							ParseTemplateParameters(CCPPSyntaxTemplateDeclaration* pcTemplate);
	CCPPSyntax*						ParseTemplateParameter(CCPPSyntax* pcParent);

	//Declarators.  CppParserDeclarators.cpp
	CCPPSyntaxDeclarator*			ParseDeclarator(CCPPSyntax* pcParent, ECPPDeclaratorKind eKind, ECPPDeclarationContext eContext);
	CCPPSyntaxPointerOperator*		ParsePointerOperator(CCPPSyntax* pcParent);
	bool							IsPointerOperatorStart(void);
	int								TemplateArgumentsEnd(int iAhead);
	bool							IsMemberPointerAhead(void);
	CCPPSyntaxFunctionSuffix*		ParseFunctionSuffix(CCPPSyntax* pcParent, CCPPScope* pcQualifierScope);
	CCPPScope*						QualifierScope(CCPPSyntaxDeclarator* pcDeclarator);
	bool							DeclaresFunction(CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	void							CheckQualifiedKind(CCPPSymbol* pcSymbol, bool bFunction, int iToken);
	void							CheckRedeclaration(int64 lliName, ECPPSymbolKind eKind, bool bExtern, int iToken, CCPPScope* pcScope);
	void							CheckDeclSpecifiers(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECPPDeclarationContext eContext);
	void							CheckEnumRedeclaration(CCPPSymbol* pcSymbol, CCPPSyntaxEnumSpecifier* pcEnum, bool bSpecialisation = false);
	bool							SameTokens(int iFirst, int iLast, int iOtherFirst, int iOtherLast);
	bool							SameName(int iToken, int iOther);
	bool							SameText(CCPPToken* pcToken, CCPPToken* pcOther);
	bool							TemplateParameterPlace(CCPPSymbol* pcSymbol, int* piDepth, int* piIndex);
	void							CheckClassMembers(CCPPSyntaxClassSpecifier* pcClass);
	void							CheckSpecialMember(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator);
	void							CheckAnonymousUnion(CCPPSyntaxDeclSpecifiers* pcSpecifiers, ECPPDeclarationContext eContext);
	bool							IsLocalClass(CCPPSyntaxClassSpecifier* pcClass);
	bool							Clash(CCPPScope* pcScope, int64 lliName, ECPPSymbolKind eKind, bool bExtern);
	bool							OuterDeclares(CCPPScope* pcScope, int64 lliName, bool bParameters);
	bool							IsExternDeclaration(CCPPSymbol* pcSymbol);
	void							BeginLabels(SCPPLabelsStart* psStart);
	void							EndLabels(SCPPLabelsStart* psStart);
	CCPPSyntaxExpression*			ParseLambdaExpression(CCPPSyntax* pcParent);
	CCPPSyntaxLambdaCapture*		ParseLambdaCapture(CCPPSyntaxLambdaExpression* pcLambda);
	CCPPSyntaxParameter*			ParseParameter(CCPPSyntax* pcParent);
	CCPPSyntaxArraySuffix*			ParseArraySuffix(CCPPSyntax* pcParent);
	CCPPSyntaxExceptionSpecification*	ParseExceptionSpecification(CCPPSyntax* pcParent);
	bool							IsParameterClause(void);
	bool							IsQualifiedVariable(CCPPSyntaxName* pcName);
	bool							IsMemberParameterClause(CCPPScope* pcQualifierScope);
	bool							IsFunctionSuffixAhead(void);
	void							CheckDefaulted(CCPPSyntaxDeclarator* pcDeclarator);
	void							CheckNoDefaults(CCPPSyntaxDeclarator* pcDeclarator, char* szError);
	bool							IsNestedDeclarator(ECPPDeclaratorKind eKind);
	void							ParseQualifiers(CArraySyntax* papcQualifiers, CCPPSyntax* pcParent, bool bRefQualifiers);
	CCPPSyntaxTypeId*				ParseTypeId(CCPPSyntax* pcParent);
	CCPPSyntaxTypeId*				ParseConversionTypeId(CCPPSyntax* pcParent, CCPPScope* pcQualifierScope);
	bool							ParseConversionType(CCPPSyntaxTypeId* pcType);
	CCPPSyntax*						ParseTypeIdOrExpression(CCPPSyntax* pcParent, bool bConstant);
	bool							IsTypeIdStart(void);
	bool							IsTypeIdAhead(ECppTokens eFollowing);
	CCPPSyntax*						ParseInitializer(CCPPSyntax* pcParent, ECPPInitializer* peKind);

	//Names.  CppParserNames.cpp
	CCPPSyntaxName*					ParseName(CCPPSyntax* pcParent, bool bDeclaration, CCPPScope** ppcQualifier);
	CCPPSyntaxNameComponent*		ParseOperatorName(CCPPSyntax* pcParent, CCPPScope* pcQualifierScope);
	CCPPSyntaxNameComponent*		ParseDecltypeQualifier(CCPPSyntaxName* pcName);
	bool							ParseTemplateArguments(CCPPSyntaxNameComponent* pcComponent);
	CCPPSyntax*						ParseTemplateArgument(CCPPSyntax* pcParent);
	bool							IsTypeIdArgument(void);
	bool							IsNameStart(void);
	CCPPSymbol*						LookupNameAhead(int* piLength);
	CCPPSymbol*						SpecialisationMember(CCPPSyntaxNameComponent* pcQualifier, int64 lliName, ECPPLookup eLookup, CCPPSymbol* pcSymbol, bool bDeclaration, bool bTypeOnly);
	CCPPSymbol*						InstanceBaseType(CCPPSyntaxNameComponent* pcInstance, int64 lliName, bool bTypeOnly);
	CCPPSymbol*						DependentBaseType(CCPPScope* pcClass, CCPPSyntaxNameComponent* pcInstance, int64 lliName, bool bTypeOnly, int iDepth);
	size								ParameterIndex(CCPPSyntaxName* pcName);
	CCPPSyntaxNameComponent*		TypeComponent(CCPPSyntax* pcArgument);
	CCPPSyntaxNameComponent*		SpecifiersComponent(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	CCPPScope*						QualifyingScope(CCPPSyntaxNameComponent* pcQualifier, CCPPScope* pcScope);
	CCPPScope*						WrittenSpecialisationScope(CCPPSyntaxNameComponent* pcComponent, bool bDeclaration);
	CCPPSymbol*						BaseMember(CCPPSyntaxName* pcName, int64 lliName, ECPPLookup eLookup, CCPPSymbol* pcSymbol);
	CCPPScope*						NextLookupScope(CCPPScope* pcScope, CCPPScope** ppcOutside);
	CCPPScope*						SpecialisedMembers(CCPPScope* pcSpecialisation, CCPPScope* pcMembers);
	CCPPSymbol*						FindSpecialisedBaseMember(CCPPScope* pcClass, int64 lliName, int iDepth);
	CCPPSymbol*						SpecialisationType(CCPPSyntaxNameComponent* pcQualifier, int64 lliName);
	CCPPSymbol*						QualifyingTemplate(CCPPSyntaxNameComponent* pcQualifier);
	void							UnbindSpecialisedMembers(size uiSyntax);
	void							UnbindSpecialisedMember(CCPPSyntaxName* pcName);
	bool							IsSpecialisedMember(CCPPSyntaxNameComponent* pcQualifier, CCPPSymbol* pcSymbol, ECPPMemberWanted eWanted);
	static bool						IsOtherMember(CCPPSymbol* pcMember, CCPPSymbol* pcSymbol, ECPPMemberWanted eWanted);
	bool							IsUnknownMember(CCPPSyntaxName* pcName);
	void							CheckTypename(CCPPSyntaxName* pcName);
	bool							NeedsTypename(CCPPSyntaxName* pcName);
	bool							IsUnknownQualifier(CCPPSyntaxName* pcName, size uiQualifiers, int iDepth, bool* pbCurrent);
	bool							IsCurrentInstance(CCPPSyntaxNameComponent* pcComponent);
	bool							HasOwnParameters(CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcTemplate);
	bool							IsArgumentEnd(ECppTokens eToken);
	bool							IsDefining(CCPPSymbol* pcClass);
	bool							IsInTemplate(CCPPSymbol* pcTemplate);
	void							CheckNestedDefinition(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxNameComponent* pcComponent);
	void							AddSpecialisationScope(CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcNamed);
	bool							IsMemberSpecialisation(CCPPSyntaxClassSpecifier* pcClass);
	bool							IsNamedAsWritten(CCPPSyntaxNameComponent* pcWritten, CCPPSyntaxNameComponent* pcComponent);
	static CCPPSyntaxNameComponent*	EnclosingComponent(CCPPSyntaxNameComponent* pcComponent);
	bool							IsTypeNameAhead(void);
	bool							IsUnderlyingTypeAhead(void);

	//Statements.  CppParserStatements.cpp
	CCPPSyntaxCompoundStatement*	ParseCompoundStatement(CCPPSyntax* pcParent, bool bNewScope);
	CCPPSyntaxStatement*			ParseStatement(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseIfStatement(CCPPSyntax* pcParent);
	template<class M> M*			ParseConditionStatement(CCPPSyntax* pcParent, ECppTokens eKeyword);
	template<class M> M*			ParseWordStatement(CCPPSyntax* pcParent);
	template<class M> M*			ParseForBody(M* pcFor, CCPPScope* pcScope);
	CCPPSyntaxStatement*			ParseDoStatement(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseForStatement(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseReturnStatement(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseCaseStatement(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseTryStatement(CCPPSyntax* pcParent, CCPPSyntaxFunctionDefinition* pcFunction = NULL);
	CCPPSyntax*						ParseCondition(CCPPSyntax* pcParent);
	CCPPSyntaxStatement*			ParseDeclarationStatement(CCPPSyntax* pcParent, ECPPDeclarationContext eContext);
	bool							IsDeclarationStatement(ECPPDeclarationContext eContext);

	//Expressions.  CppParserExpressions.cpp
	CCPPSyntaxExpression*			ParseExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseAssignmentExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseConditionalExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseConstantExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			MakeBinary(CCPPSyntax* pcParent, CCPPSyntaxExpression* pcLeft, ECppTokens eOperator, CCPPSyntax* pcRight);
	CCPPSyntaxExpression*			ParseBracketedExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseBinaryExpression(CCPPSyntax* pcParent, int iMinPrecedence);
	CCPPSyntaxExpression*			ParseCastExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseUnaryExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParsePostfixExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParsePrimaryExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseNewExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseDeleteExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseSizeofExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseNamedCastExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseTypeTraitExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseStringExpression(CCPPSyntax* pcParent);
	CCPPSyntaxExpression*			ParseConstructExpression(CCPPSyntax* pcParent, CCPPSyntaxTypeId* pcType);
	CCPPSyntaxInitializerList*		ParseBracedInitList(CCPPSyntax* pcParent);
	CCPPSyntax*						AcceptPackExpansion(CCPPSyntax* pcParent, CCPPSyntax* pcPattern);
	CCPPSyntax*						ParseInitializerClause(CCPPSyntax* pcParent);
	bool							ParseExpressionList(CArraySyntax* papcExpressions, CCPPSyntax* pcParent, ECppTokens eClose);
	bool							SkipCallArguments(CCPPSyntax* pcParent);
	bool							HasTypeArgument(CCPPSyntaxNameComponent* pcComponent);
	int								GetBinaryPrecedence(void);
	bool							IsTypeTraitName(void);
	bool							IsStringPart(void);
	bool							IsCastAhead(void);
	bool							IsOperandAhead(void);
	bool							IsDecltypeMemberCast(CCPPSyntaxName* pcName);
	int								DecltypeMemberIsType(CCPPSyntaxName* pcName);
	int								DeclaredClassMemberIsType(CCPPSyntax* pcDeclaration, bool bFunction, int64 lliMember);
	CCPPSyntaxTypeId*				CreateSimpleTypeId(CCPPSyntax* pcParent);
	CCPPSyntaxTypeId*				WrapTypeSpecifier(CCPPSyntax* pcParent, CCPPSyntaxTypeSpecifier* pcSpecifier);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CCPPParser::ParseConditionStatement(CCPPSyntax* pcParent, ECppTokens eKeyword)
{
	M*	pcStatement;

	//keyword ( condition ) statement, for switch and while, whose nodes have the same scope, condition and body.
	//[stmt.switch] [stmt.while]
	pcStatement = mpcMemory->Create<M>(pcParent);
	pcStatement->miFirstToken = CurrentToken();
	Expect(eKeyword);
	if (!Expect(CT_OpenRoundBracket))
	{
		return NULL;
	}
	pcStatement->mpcScope = PushScope(CPPSC_Block, NULL);
	pcStatement->mpcCondition = ParseCondition(pcStatement);
	if (!pcStatement->mpcCondition || !Expect(CT_CloseRoundBracket))
	{
		PopScope(pcStatement->mpcScope);
		return NULL;
	}
	pcStatement->mpcBody = ParseStatement(pcStatement);
	PopScope(pcStatement->mpcScope);
	if (!pcStatement->mpcBody)
	{
		return NULL;
	}
	pcStatement->miLastToken = PreviousToken();
	return pcStatement;
}


//////////////////////////////////////////////////////////////////////////
//
// keyword ;  as break and continue are.  [stmt.jump]
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CCPPParser::ParseWordStatement(CCPPSyntax* pcParent)
{
	M*	pcStatement;

	pcStatement = mpcMemory->Create<M>(pcParent);
	pcStatement->miFirstToken = CurrentToken();
	Next();
	if (!Expect(CT_SemiColon))
	{
		return NULL;
	}
	pcStatement->miLastToken = PreviousToken();
	return pcStatement;
}


//////////////////////////////////////////////////////////////////////////
//
// The statement a for or a range for repeats, after its ), and the end of its
// scope.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CCPPParser::ParseForBody(M* pcFor, CCPPScope* pcScope)
{
	pcFor->mpcBody = ParseStatement(pcFor);
	PopScope(pcScope);
	if (!pcFor->mpcBody)
	{
		return NULL;
	}
	pcFor->miLastToken = PreviousToken();
	return pcFor;
}


#endif // !__C_P_P_PARSER_H__

