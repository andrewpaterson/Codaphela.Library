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
#ifndef __C_P_P_INSTANTIATOR_H__
#define __C_P_P_INSTANTIATOR_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "CPPSyntaxes.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "CPPTemplate.h"
#include "CPPVariable.h"


class CCPPUnit;
class CCPPDiagnostics;
class CCPPContext;
class CCPPMangler;
class CCPPDeclarators;
class CCPPTokeniser;
class CCPPSyntaxTree;
class CCPPConstantFolder;
class CCPP65Types;
class CCPPClass;
class CCPPFunction;
class CCPPSymbol;
class CCPPVariable;
struct SCPP65Type;
struct SCPPBinding;


typedef CArrayTemplatePtr<CArrayCPP65Types>	CArrayCPPPacks;
typedef CArrayTemplatePtr<CArrayInt64>		CArrayCPPValuePacks;


//A template parameter pack's element as a parameter of its own (CCPPInstantiator::PackElement), in the bindings it is bound
//in; or a function parameter pack's as a variable of its own (FunctionPackElement), in the function it is of.
struct SCPPPackElement
{
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcFunction;
	CCPPSymbol*				pcPack;
	size					uiIndex;
	CCPPSymbol*				pcElement;
};


typedef CArrayTemplate<SCPPPackElement>	CArrayCPPPackElements;


//An argument list with its pack expansions expanded, for the bindings and function it was expanded in
//(CCPPInstantiator::ExpandArguments).  papcExpanded is NULL if it couldn't be.
struct SCPPExpandedArguments
{
	CArraySyntax*			papcArguments;
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcIn;
	CArraySyntax*			papcExpanded;
};


typedef CArrayTemplate<SCPPExpandedArguments>	CArrayCPPExpandedArgumentLists;


//What a definition written outside its class template defines (SCPPOutsideDefinition).
enum ECPPOutsideDefinition
{
	CPPOD_MemberSpecialisation,			//template<> R Class<Arguments>::f() { ... }, given to its instance (SpecialiseMembers).
	CPPOD_MemberTemplateSpecialisation,	//template<> template<> R Class<Arguments>::f<T>(...) { ... }, given to the instance's member template (AddMemberTemplateSpecialisations).
	CPPOD_MemberClass,					//template<class T> struct Class<T>::Inner { ... }; and template<class T> template<class U> struct Class<T>::Pair { ... }; (FindOutsideDefinition).
	CPPOD_MemberVariableTemplate,		//template<class C> template<class T> T W<C>::value = ...;, each instance's member variable template's definition (TakeOutsideDefinitions).
	CPPOD_MemberVariableSpecialisation,	//template<class C> template<class T> T W<C>::value<T*> = ...;, each instance's member variable template's partial specialisation.
	CPPOD_StaticMember,					//template<class T> int Class<T>::s = ...;, defined for each instance (DefineInstanceStatics).
};


//A definition written outside its class template, kept to be given to each instance: what it is, and the pieces of it
//its readers want, worked out once when it is seen (AddOutsideDefinition).
struct SCPPOutsideDefinition
{
	ECPPOutsideDefinition			eKind;
	CCPPSyntaxTemplateDeclaration*	pcDeclaration;	//The template declaration whose parameters name the class template's (the inner template<> of a member template's specialisation); NULL for a member's specialisation.
	CCPPSyntaxTemplateDeclaration*	pcMember;		//A member template's own template declaration, in pcDeclaration; else NULL.
	CCPPSyntaxFunctionDefinition*	pcFunction;		//The function defined, or NULL.
	CCPPSyntaxSimpleDeclaration*	pcSimple;		//The declaration of the class, variable or static member defined, or NULL.
	CCPPSyntaxClassSpecifier*		pcSpecifier;	//The member class defined, or NULL.
	CCPPSyntaxInitDeclarator*		pcInit;			//The static member's declarator, or NULL.
	CCPPSyntaxName*					pcName;			//The name defined (Class<T>::s, W<C>::value).
	CCPPSyntaxName*					pcInstance;		//pcName if it is a member template one instance has for its own (template<> template<class U> ...), or NULL: every instance's.
	CCPPTemplate*					pcOwner;		//A static member's class template, or the partial specialisation it is a member of (OutsideMemberNameOwner); NULL for a member class template's, found by the name (NamesTemplateOf).

	CCPPSyntax*	Defined(void) const;
	CCPPSymbol*	Symbol(void) const;
	CCPPSyntaxTemplateDeclaration*	ClassDeclaration(void) const;
};


typedef CArrayTemplate<SCPPOutsideDefinition>	CArrayCPPOutsideDefinitions;


//What a template declaration declares (CCPPInstantiator::ClassifyTemplateDeclaration), by what it is given.
enum ECPPTemplateForm
{
	CPPTF_None,							//Nothing recorded.
	CPPTF_MemberTemplateSpecialisation,	//template<> template<> int S<int>::f<char>(char) { ... }
	CPPTF_OutsideMemberClassTemplate,	//template<class T> template<class U> struct Outer<T>::Pair { ... };
	CPPTF_MemberVariableSpecialisation,	//template<class C> template<class T> constexpr bool W<C>::same<T*> = true;
	CPPTF_MemberVariableDefinition,		//template<class C> template<class T> T W<C>::value = T(2);
	CPPTF_ClassSpecialisation,			//template<class T> struct SAlign<T*> { ... } and template<> struct SAlign<char> { ... }
	CPPTF_OutsideMemberClass,			//template<class T> struct Outer<T>::Inner { ... };
	CPPTF_MemberClassSpecialisation,	//template<> struct Outer<int>::Inner { ... };
	CPPTF_MemberEnumSpecialisation,		//template<> enum Outer<int>::E : int { ... };
	CPPTF_ClassTemplate,				//template<class T> struct SAlign { ... };
	CPPTF_ClassTemplateDeclaration,		//template<class... T> struct Tuple;
	CPPTF_StaticMember,					//template<class T> int S<T>::count = 3;
	CPPTF_StaticMemberSpecialisation,	//template<> int S<int>::count = 5;
	CPPTF_StaticMemberTemplate,			//template<class T> int S::kind<T*> = 2; (a class's static member variable template)
	CPPTF_VariableTemplate,				//template<class T> T pi = T(3);, and its specialisations
	CPPTF_FunctionTemplateDeclaration,	//template<class T> T Twice(T v);
	CPPTF_OutsideMember,				//template<class M> M* CArrayTemplate<M>::Get(size iIndex) { ... }, and member templates
	CPPTF_MemberSpecialisation,			//template<> int S<char>::f() { ... }
	CPPTF_FunctionSpecialisation,		//template<> int Size<char>(char c) { ... }
	CPPTF_FunctionTemplate,				//template<class T> T Twice(T v) { ... }
};


//What a template's arguments that aren't written come from, and where the arguments go (CCPPInstantiator::BindParameters).
struct SCPPArgumentSources
{
	CCPPTemplate*			pcTemplate;		//The template, whose class template's parameters its default arguments may name; NULL for an alias template.
	CArrayCPP65Types*		papsDeduced;	//The type deduced for each parameter, NULL for one that wasn't; or NULL.
	CArrayInt64*			palliDeduced;	//The values of the non-type parameters among them; or NULL.
	CArrayCPPDeducedPacks*	pasPacks;		//The packs deduced whole; or NULL.
	CChars*					pszArguments;	//The arguments, mangled, are appended here.
	CCPPSyntax*				pcNode;			//What an error is about.

	SCPP65Type*	Deduced(size uiParameter) const;
};


//A template declaration's pieces, as its kind wants them (ClassifyTemplateDeclaration).
struct SCPPTemplateForm
{
	CCPPSyntaxTemplateDeclaration*	pcDeclaration;		//The template declaration whose parameters are the declared template's (a member template's own).
	CCPPSyntaxTemplateDeclaration*	pcClassTemplate;	//A member template's class template's declaration (template<class M> template<class N> ...); else NULL.
	CCPPSyntax*						pcDefined;			//The declaration in pcDeclaration.
	CCPPSyntaxClassSpecifier*		pcSpecifier;		//The class defined, or NULL.
	CCPPSyntaxName*					pcName;				//The name defined, or NULL.
	bool							bExplicit;			//template<>: an explicit specialisation.
	bool							bInstance;			//The name is qualified by an instance of a class template, or a typedef of one.
	bool							bOwn;				//pcDeclaration is the declared template's own, not that of a class it is a member of.
};


//The unit's templates (CCPPUnit::GetInstantiator): each template declaration read, a class template's, a function
//template's and a variable template's instances made for their arguments, their explicit and partial
//specialisations found, the definitions written outside a class template given to each instance, and explicit
//instantiations.  [temp]
class CCPPInstantiator
{
protected:
	CCPPUnit*						mpcUnit;
	CCPPDiagnostics*				mpcDiagnostics;
	CCPPContext*					mpcContext;
	CCPPMangler*					mpcMangler;
	CCPPDeclarators*				mpcDeclarators;
	CCPPTokeniser*					mpcTokeniser;
	CCPPSyntaxTree*					mpcTree;
	CCPPConstantFolder*				mpcFolder;
	CCPP65Types*					mpcTypes;
	CArrayCPPOutsideDefinitions		masOutsideDefinitions;	//The definitions written outside their class template, in the order seen, to give each instance.
	bool						mbInstanceMembers;	//A member function template one instance has for its own has been seen (CCPPTemplate::mpcInstance).
	CArrayCPPPacks					mapapsPacks;			//The packs' types (NewPack).
	CArrayCPPValuePacks				mapalliPacks;			//The non-type packs' values (NewValuePack).
	CArrayCPPSymbols				mapcPackSymbols;		//The symbols made for function and template parameter packs' elements.
	CArrayCPPPackElements			masPackElements;		//Template parameter packs' elements in each bindings (PackElement), and function ones' in each function.
	CArrayCPPExpandedArgumentLists	masExpandedArguments;	//Argument lists with their packs expanded (ExpandArguments).
	size							muiRefusedArguments;	//Template arguments whose values weren't of their parameters' types (ValueArgumentFits), all told.
	CArrayCPPTemplates				mapcTemplates;			//Every template of the unit, primaries and specialisations (CCPPUnit::GetTemplates).
	CArrayCPPTemplates				mapcPlaceholders;		//The templates that stand for template template parameters (PlaceholderTemplate).
	CArrayCPPTemplateArguments		mapcAllBindings;		//Every bindings made (NewBindings), killed with the instantiator.
	CHashMapLongTemplate<char>		mcExplicitInstances;	//The classes and functions explicitly instantiated (ExplicitlyInstantiatedOnce).
	CArrayCPPVariables				mapcVariableInstances;	//Variable templates' instances (VariableInstance), in the unit's globals too.
	SCPPNeededBy*					mpsNeeding;				//The instance whose definition or body is being worked on: it needs those made now.

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);
	CArrayCPPTemplates*		GetTemplates(void);
	size					NumRefusedArguments(void) const;
	SCPPNeededBy*			EnterNeeding(SCPPNeededBy* psInstance);
	SCPPNeededBy*			EnterFunctionNeeding(CCPPFunction* pcFunction);
	SCPPNeededBy*			ClassNeeded(CCPPClass* pcClass);
	void					LeaveNeeding(SCPPNeededBy* psPrevious);
	bool					CanInstantiate(CCPPTemplate* pcTemplate, CCPPSyntax* pcNode);
	void					Needed(SCPPNeededBy* psInstance);
	void					AppendNeededBy(CChars* psz, SCPPNeededBy* psInstance);

	bool					IsStaticMemberDefinition(CCPPSyntaxSimpleDeclaration* pcSimple);
	void					DefineInstanceData(void);
	bool					DefineInstanceStatics(bool* pbResult);
	CCPPSyntax*				InstanceStaticInitialiser(CCPPClass* pcClass, CCPPSymbol* pcSymbol, CCPPTemplateArguments** ppcBindings);
	bool					DefineVariableInstances(bool* pbResult);
	CCPPSyntaxName*			VariableTemplateName(CCPPSyntaxSimpleDeclaration* pcSimple);
	CCPPSyntaxName*			MemberVariableTemplateName(CCPPSyntaxSimpleDeclaration* pcSimple);
	CCPPTemplate*			VariableTemplate(CCPPSymbol* pcSymbol, CCPPSyntax* pcNode, CCPPClass* pcClass);
	CCPPTemplate*			OwnTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass);
	CCPPTemplate*			NextTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass, size* puiNext);
	CCPPTemplate*			NewSpecialisation(CCPPTemplate* pcPrimary, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern);
	void					TakeOutsideDefinitions(CCPPTemplate* pcTemplate);
	SCPPOutsideDefinition*	FindOutsideDefinition(CCPPSymbol* pcSymbol, CCPPClass* pcInstance);
	void					SpecialiseMemberTemplate(CCPPTemplate* pcPrimary, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcClassDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern);
	CCPPSyntaxInitDeclarator*	VariableDeclarator(CCPPVariable* pcVariable);
	CCPPVariable*			VariableInstance(CCPPSyntaxName* pcName, CCPPSyntax* pcNode);
	bool					ExplicitVariableInstantiation(CCPPSyntaxInitDeclarator* pcInit, bool bExtern);
	CCPPVariable*			ClassVariableInstance(CCPPSymbol* pcSymbol, CCPPSyntaxNameComponent* pcComponent, CCPPClass* pcClass, CCPPSyntax* pcNode);
	bool					IsInstanceStaticDefined(CCPPClass* pcClass, CCPPSyntaxName* pcName);
	CCPPVariable*			OwnStatic(CCPPClass* pcClass, CCPPSymbol* pcSymbol);
	bool					TemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration);
	ECPPTemplateForm		ClassifyTemplateDeclaration(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration, SCPPTemplateForm* psForm);
	ECPPTemplateForm		ClassifyFunction(SCPPTemplateForm* psForm, bool bNested);
	ECPPTemplateForm		ClassifyClass(SCPPTemplateForm* psForm);
	bool					FindTemplateHeads(CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration, SCPPTemplateForm* psForm);
	CCPPSyntaxName*			DefinedName(CCPPSyntax* pcDeclaration);
	bool					IsInMemberTemplate(CCPPSyntaxName* pcName);
	bool					NamesTemplateOf(CCPPSyntaxName* pcName, size uiComponents, CCPPSyntaxTemplateDeclaration* pcHead, CCPPClass* pcClass);
	void					GiveMemberTemplates(void);
	void					SpecifyInstances(CCPPTemplate* pcTemplate, CCPPSyntaxClassSpecifier* pcSpecifier);
	CCPPTemplateArguments*	PatternBindings(CCPPTemplate* pcTemplate);
	void					DefineVariableTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxSimpleDeclaration* pcSimple);
	void					StaticMemberTemplate(SCPPTemplateForm* psForm);
	void					OutsideMember(SCPPTemplateForm* psForm);
	void					FunctionSpecialisation(SCPPTemplateForm* psForm);
	bool					FunctionTemplateDefinition(SCPPTemplateForm* psForm);
	bool					IsOutsideMemberTemplate(CCPPSyntax* pcDeclaration);
	void					DeclareFunctionTemplate(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxSimpleDeclaration* pcSimple);
	void					DefineFunctionTemplate(CCPPTemplate* pcTemplate, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxFunctionDefinition* pcDefinition);
	void					NoDefaultArguments(CCPPSyntaxDeclarator* pcDeclarator, const char* szError);
	void					DeclaredDefaultArguments(CCPPSyntaxTemplateDeclaration* pcDeclared, CCPPSyntaxDeclarator* pcDeclaredDeclarator, CCPPSyntaxTemplateDeclaration* pcDefined, CCPPSyntaxDeclarator* pcDefinedDeclarator);
	CCPPTemplate*			FindFunctionTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxDeclarator* pcDeclarator);
	void					FunctionTemplateSignature(CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest);
	void					DeclaredTemplateDefaults(CCPPSyntaxTemplateDeclaration* pcFrom, CCPPSyntaxTemplateDeclaration* pcTo);
	bool					IsSameSignature(CCPPSyntaxDeclarator* pcFirst, CCPPSyntaxDeclarator* pcSecond);
	void					NameParametersByPlace(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszWritten, CChars* pszDest);
	void					NameOuterParametersByPlace(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszSignature);
	void					DeclareClassTemplate(CCPPSyntaxElaboratedTypeSpecifier* pcSpecifier, CCPPSyntaxTemplateDeclaration* pcDeclaration);
	void					DefineClassTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxClassSpecifier* pcSpecifier);
	CArraySyntax*			WrittenArguments(CCPPSyntaxNameComponent* pcComponent);
	CCPPTemplate*			Specialisation(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, CCPPSyntaxNameComponent* pcPattern);
	bool					NamesPrimary(CCPPSyntaxNameComponent* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcPrimary);
	CCPPTemplate*			OutsideMemberOwner(CCPPTemplate* pcPrimary, CCPPSyntaxNameComponent* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration);
	CCPPTemplate*			OutsideMemberNameOwner(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcDeclaration, bool bMember);
	CCPPTemplate*			NewTemplate(CCPPSymbol* pcSymbol, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntax* pcDefinition, bool bMember);
	bool					ExplicitInstantiation(CCPPSyntax* pcDeclaration, bool bExtern);
	bool					ExplicitlyInstantiatedOnce(void* pvInstance, CCPPSyntax* pcNode);
	bool					ExplicitMemberInstantiation(CCPPSyntaxInitDeclarator* pcInit, bool bExtern);
	bool					SameParameters(SCPP65Type* psFirst, SCPP65Type* psSecond);
	bool					ExplicitFunctionInstantiation(CCPPSyntaxInitDeclarator* pcInit, bool bExtern);
	bool					IsInstantiatedElsewhere(CCPPFunction* pcFunction);
	CCPPTemplate*			MemberClassTemplate(CCPPSymbol* pcSymbol, CCPPClass* pcClass);
	CCPPTemplate*			GetTemplate(CCPPSymbol* pcSymbol);
	CCPPTemplate*			GetTemplateByName(int64 lliName, ECPPSyntax eDefinition, CCPPScope* pcLookup);
	CCPPTemplate*			GetComponentTemplate(CCPPSyntaxNameComponent* pcComponent);
	bool					IsDefinedForInstance(CCPPSymbol* pcSymbol, CCPPClass* pcClass);
	CCPPTemplateArguments*	BindArguments(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayInt64* palliDeduced = NULL, CArrayCPPDeducedPacks* pasPacks = NULL);
	CCPPTemplateArguments*	BindArguments(CCPPTemplate* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayInt64* palliDeduced = NULL, CArrayCPPDeducedPacks* pasPacks = NULL);
	CCPPTemplateArguments*	BindParameters(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, SCPPArgumentSources* psSources);
	bool					BindPack(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiParameter, SCPPBinding* psBinding, CArrayCPPExpandedArguments* pasArguments, size* puiExplicit, SCPPArgumentSources* psSources);
	bool					BindParameter(CCPPSyntax* pcParameter, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	bool					BindTemplateParameter(CCPPSyntaxTypeParameter* pcType, SCPPBinding* psBinding, SCPPExpandedArgument* psArgument, SCPP65Type* psDeduced, SCPPArgumentSources* psSources);
	bool					BindTypeParameter(CCPPSyntaxTypeParameter* pcType, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	bool					BindValueParameter(CCPPSyntaxParameter* pcValue, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	void					EnterDefault(CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate);
	void					LeaveDefault(CCPPTemplateArguments* pcBindings);
	bool					ValueArgumentFits(CCPPSyntaxParameter* pcParameter, SCPPExpandedArgument* psArgument, int64 lliValue, CCPPTemplateArguments* pcBindings);
	bool					ConstantFits(SCPP65Type* psType, int64 lliValue);
	SCPP65Type*				ValueParameterType(CCPPSymbol* pcParameter, SCPP65Type* psOtherwise);
	CCPPFunction*			ArgumentFunction(CCPPSymbol* pcParameter, CCPPSyntax* pcArgument);
	bool					IsEntityParameter(CCPPSyntaxParameter* pcParameter);
	bool					BindEntity(SCPPBinding* psBinding, SCPPExpandedArgument* psArgument, CCPPTemplateArguments* pcBindings, CChars* pszArguments);
	CCPPFunction*			EntityFunction(CCPPSyntaxIdExpression* pcEntity, CCPPSymbol* pcParameter);
	CCPPSyntaxIdExpression*	ArgumentFunctionName(CCPPSyntax* pcArgument);
	bool					BindTemplate(SCPPBinding* psBinding, CCPPSyntax* pcArgument, CCPPTemplate* pcDeduced, CCPPSyntax* pcNode, CChars* pszArguments);
	bool					BindTypePack(SCPPBinding* psBinding, CArrayCPPExpandedArguments* pasArguments, size uiFirst, CArrayCPP65Types* papsDeduced, size uiDeducedFirst, CChars* pszArguments);
	bool					SameReturnWritten(CCPPSyntaxDeclSpecifiers* pcFirst, CCPPSyntaxDeclSpecifiers* pcSecond);
	bool					TemplateParametersMatch(CCPPSyntaxTemplateDeclaration* pcParameter, CCPPSyntaxTemplateDeclaration* pcArgument);
	bool					IsPackParameter(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiIndex);
	bool					BindDeducedPack(SCPPBinding* psBinding, CArrayCPPDeducedPacks* pasPacks, size uiParameter, CChars* pszArguments);
	bool					BindValuePack(SCPPBinding* psBinding, CArrayCPPExpandedArguments* pasArguments, size uiFirst, CChars* pszArguments);
	void					AppendMangledValue(CChars* pszArguments, int64 lliValue);
	SCPPBinding*			FindBinding(CCPPSymbol* pcParameter);
	CCPPClass*				InstantiateClass(CCPPTemplate* pcTemplate, CArraySyntax* papcArguments, CCPPSyntax* pcNode);
	CCPPClass*				InstanceOfClass(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, CChars* pszArguments, CCPPSyntax* pcNode);
	CCPPClass*				PlaceholderClass(CCPPSymbol* pcParameter);
	CCPPTemplate*			PlaceholderTemplate(CCPPSyntaxTypeParameter* pcParameter);
	CCPPTemplateArguments*	BindAsItself(CCPPSyntaxTemplateDeclaration* pcDeclaration, CChars* pszArguments, CCPPSyntax* pcNode, bool bTemplates = false);
	CCPPClass*				InstantiateClassAsItself(CCPPTemplate* pcTemplate);
	CCPPFunction*			InstantiateFunctionAsItself(CCPPTemplate* pcTemplate);
	CCPPClass*				UndefinedInstance(CCPPSymbol* pcSymbol, CArraySyntax* papcArguments, CCPPSyntax* pcNode);
	CCPPTemplate*			FindSpecialisation(CCPPTemplate* pcPrimary, CCPPTemplateArguments* pcArguments, CCPPTemplateArguments** ppcBindings, CCPPSyntax* pcNode);
	bool					SpecialisationAtLeastAs(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, CCPPTemplate* pcPrimary, CCPPSyntax* pcNode, bool* pbKnown);
	CCPPTemplateArguments*	NewBindings(void);
	CCPPFunction*			InstantiateFunction(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode);
	CCPPFunction*			InstantiateFunctionFor(CCPPTemplate* pcTemplate, SCPP65Type* psFunction, CCPPSyntax* pcNode);
	CCPPFunction*			InstanceOfFunction(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, CChars* pszArguments, CCPPSyntax* pcNode);
	void					AddMemberTemplateSpecialisations(CCPPTemplate* pcPrimary);
	bool					IsOfMemberTemplate(CCPPSyntaxFunctionDefinition* pcDefinition);
	void					SpecialisationArguments(CCPPTemplate* pcTemplate, CCPPSyntax* pcNode);
	CCPPTemplate*			FindFunctionSpecialisation(CCPPTemplate* pcPrimary, CChars* pszArguments, CCPPSyntax* pcNode);
	CCPPTemplateArguments*	RenameBindings(CCPPClass* pcClass, CCPPSyntaxTemplateDeclaration* pcDeclaration);
	bool					DefinesStaticOf(SCPPOutsideDefinition* psDefinition, CCPPClass* pcClass);
	CCPPClass*				TemplateClass(CCPPClass* pcClass);
	CCPPTemplateArguments*	RenamedBindings(CCPPTemplateArguments* pcFrom, CCPPSyntaxTemplateDeclaration* pcDeclaration);
	CCPPSyntaxClassSpecifier*	ClassDefinition(CCPPSyntax* pcDeclaration);
	CCPPTemplateArguments*	MemberTemplateClassBindings(CCPPTemplate* pcTemplate);
	bool					MemberTemplate(CCPPClass* pcClass, CCPPSyntaxTemplateDeclaration* pcTemplateDeclaration);
	ECPPRefQualifier		RefQualifier(CCPPSyntaxFunctionSuffix* pcSuffix);
	bool					DefineMemberTemplate(CCPPTemplate* pcTemplate);
	CCPPTemplate*			FindOutsideMemberTemplate(CCPPTemplate* pcTemplate, bool bInstance);
	bool					IsOverloadedMemberTemplate(CCPPTemplate* pcTemplate);

	bool					FindSpecifier(CCPPClass* pcClass);
	void					AddOutsideDefinition(ECPPOutsideDefinition eKind, CCPPSyntaxTemplateDeclaration* pcDeclaration, CCPPSyntaxTemplateDeclaration* pcMember, CCPPSyntax* pcDefined);
	void					CheckMemberClassDefinition(CCPPSyntaxClassSpecifier* pcSpecifier);
	void					MemberSpecialisation(CCPPSyntaxFunctionDefinition* pcDefinition);
	void					SpecialiseMembers(CCPPClass* pcClass);
	void					SpecialiseMember(CCPPClass* pcClass, CCPPSyntaxFunctionDefinition* pcDefinition);
	bool					NamesMemberOf(CCPPSyntaxName* pcName, CCPPClass* pcClass);
	bool					NamesClass(CCPPSyntaxName* pcName, size uiComponents, CCPPClass* pcClass);
	void					DefineOutsideMember(CCPPClass* pcClass, CCPPTemplate* pcMember);
	void					DefineOutsideMembers(CCPPTemplate* pcMember);
	bool					IsOutsideMemberOf(CCPPTemplate* pcMember, CCPPClass* pcClass);

	CArrayCPP65Types*		NewPack(void);
	CArrayInt64*			NewValuePack(void);
	void					FindPacks(CCPPSyntax* pcPattern, CArrayCPPBindingPtrs* papsPacks, CArrayCPPSymbols* papcFunctionPacks);
	bool					PackExpansionLength(CArrayCPPBindingPtrs* papsPacks, CArrayCPPSymbols* papcFunctionPacks, CCPPSyntax* pcNode, size* puiElements);
	SCPPFunctionPack*		FindFunctionPack(CCPPSymbol* pcSymbol);
	bool					ExpandPattern(CCPPSyntax* pcPattern, CCPPSyntax* pcParent, CArraySyntax* papcExpanded);
	CArraySyntax*			ExpandArguments(CArraySyntax* papcArguments);
	CArraySyntax*			ListElements(CCPPSyntax* pcList);
	CCPPSyntax*				OnlyElement(CCPPSyntax* pcInitialiser);
	CCPPSymbol*				PackElement(SCPPBinding* psPack, size k);
	bool					ExpandTemplateArguments(CArraySyntax* papcArguments, CArrayCPPExpandedArguments* pasExpanded);
	SCPP65Type*				ExpandedArgumentType(SCPPExpandedArgument* psArgument);
	bool					ExpandedArgumentValue(SCPPExpandedArgument* psArgument, int64* plliValue);
	bool					PackSize(CCPPSymbol* pcPack, int64* plliValue);
	SCPPBinding*			PackBinding(CCPPSyntaxParameter* pcParameter);
	CCPPSymbol*				FunctionPackElement(CCPPFunction* pcFunction, CCPPSymbol* pcPack, size k);
	bool					HasPackExpansion(CArraySyntax* papcArguments);
	CCPPSyntax*				ExpansionPattern(CCPPSyntax* pcNode);
};


#endif // __C_P_P_INSTANTIATOR_H__

