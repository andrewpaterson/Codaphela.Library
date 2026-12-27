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
#ifndef __C_P_P_DEDUCTION_H__
#define __C_P_P_DEDUCTION_H__
#include "BaseLib/ArrayInt64.h"
#include "CPPSyntaxes.h"
#include "CPPSymbol.h"
#include "CPP65Type.h"
#include "CPPClass.h"
#include "CPPTemplate.h"


class CCPPPatternMatch;
class CCPPUnit;
class CCPPDiagnostics;


//One deduction of a function template's arguments from a call's.  [temp.deduct.call]  It is made for the
//template, Deduce is given the call's arguments, and what it found is kept here: for each of the template's
//parameters the type deduced, or NULL if none was, and for a parameter that isn't a type its value or its
//template (CCPPTemplateEntities::Template).  A parameter pack's types, values or templates are in GetPacks.  The unit
//binds them (BindArguments), with the defaults for those not deduced.
class CCPPDeduction
{
protected:
	CCPPUnit*			mpcUnit;
	CCPPDiagnostics*	mpcDiagnostics;	//Where its errors go: the unit's.
	CCPPTemplate*		mpcTemplate;
	CArrayCPP65Types	mapsDeduced;
	CArrayCPPTemplateValues	masDeduced;
	CArrayCPPDeducedPacks	masPacks;
	bool				mbConflict;	//A parameter was deduced as two types (DeduceType).

public:
	void				Init(CCPPUnit* pcUnit, CCPPTemplate* pcTemplate);
	void				Kill(void);

	void				Deduce(CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments);
	void				DeduceConversion(CCPPSyntaxTypeId* pcType, SCPP65Type* psTo);
	void				DeduceReturned(SCPP65Type* psFunction);
	void				DeduceResult(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psTo);
	void				StandIns(void);
	CArrayCPP65Types*	GetTypes(void);
	CArrayCPPTemplateValues*	GetValues(void);
	CArrayCPPDeducedPacks*	GetPacks(void);
	bool				HasConflict(void) const;

	static CCPPSyntaxAliasDeclaration*	AliasDeclaration(CCPPSymbol* pcTemplate);
	static CCPPSymbol*	GetArgumentSymbol(CCPPSyntax* pcArgument);
	static CCPPSymbol*	PlainParameter(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	static CCPPSymbol*	ArgumentParameter(CCPPSyntax* pcArgument);

protected:
	bool				KnownPackSize(CCPPSyntaxParameter* pcParameter, size* puiSize);
	void				DeduceElements(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments, size uiFirst);
	void				DeduceElement(CCPPDeduction* pcElement, CArrayCPPDeducedPacks* pasFound);
	void				FindPacks(CCPPSyntax* pcPattern, CArrayCPPDeducedPacks* pasFound);
	void				AddPacks(CArrayCPPDeducedPacks* pasFound);
	void				AddPack(SCPPDeducedPack* psFound);
	void				DeduceParameters(CCPPSyntaxFunctionSuffix* pcSuffix, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments);
	void				DeduceParameter(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsArguments, CArraySyntax* papcArguments, size i);
	SCPP65Type*			WithoutQualifiersOf(CCPPSyntaxDeclSpecifiers* pcSpecifiers, SCPP65Type* psType);
	bool				HasArray(CCPPSyntaxDeclarator* pcDeclarator);
	SCPP65Type*			StripDeclarator(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psType);
	void				DeduceBound(CCPPSyntax* pcSize, int iCount);
	bool				IsForwardingReference(CCPPSyntaxParameter* pcParameter);
	SCPP65Type*			ForwardedType(SCPP65Type* psArgument, CCPPSyntax* pcArgument);
	void				DeduceMemberPointer(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type* psArgument);
	bool				IsConflict(SCPP65Type* psType, SCPP65Type* psDeduced);
	void				DeduceFromMatch(CCPPPatternMatch* pcMatch);
	void				DeduceFromTypeId(CCPPSyntaxTypeId* pcTypeId, SCPP65Type* psType);
	void				DeduceFromInstance(CCPPSyntaxNameComponent* pcComponent, SCPP65Type* psArgument);
	CCPPTemplateArguments*	ArgumentsFor(CCPPSymbol* pcTemplate, SCPP65Type* psType);
	void				FindInstance(CCPPClass* pcClass, CCPPSymbol* pcTemplate, CCPPClass** ppcFound, bool* pbAmbiguous);
	CCPPTemplateArguments*	AliasArguments(CCPPSymbol* pcTemplate, SCPP65Type* psType);
	CCPPTemplateArguments*	BaseAliasArguments(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType, CCPPClass** ppcFound, bool* pbAmbiguous);
	CCPPTemplateArguments*	MatchAlias(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType);
	CCPPTemplateArguments*	MatchAliasType(CCPPSyntaxAliasDeclaration* pcAlias, SCPP65Type* psType);
	CCPPSymbol*			AliasedParameter(CCPPSyntaxDeclSpecifiers* pcSpecifiers, bool* pbRvalue);
	void				DeduceType(CCPPSymbol* pcSymbol, SCPP65Type* psType);
	void				DeduceValue(CCPPSymbol* pcSymbol, SCPPTemplateValue* psValue);
	void				DeduceTemplate(CCPPSymbol* pcSymbol, SCPPTemplateValue* psTemplate);
	void				DeduceTemplateOf(CCPPSymbol* pcSymbol, CCPPClass* pcInstance);
	bool				IsTypeOnly(size uiParameter);
	void				DeduceArgument(CCPPSyntax* pcArgument, SCPPBinding* psBinding);
	bool				DeducePack(CCPPSyntax* pcArgument, CArrayCPPBindings* pasArguments, size uiFirst);
	void				DeduceWholePack(SCPPBinding* psPack);
	SCPPDeducedPack*	FindPack(size uiParameter);
	bool				SameTypes(CArrayCPP65Types* papsTypes, CArrayCPP65Types* papsOthers);
	bool				SameValues(CArrayCPPTemplateValues* pasValues, CArrayCPPTemplateValues* pasOthers);
	void				DeduceFromList(CCPPSyntaxName* pcName, CCPPSyntax* pcList);
	SCPP65Type*			ArrayPlace(CCPPSyntax* pcArgument);
	bool				IsReference(CCPPSyntaxDeclarator* pcDeclarator);
	bool				EndsInReference(CCPPSyntaxDeclarator* pcDeclarator);
	size				NumPointersTo(CCPPSyntaxDeclarator* pcDeclarator);
	bool				IsPlainType(SCPP65Type* psType);
	bool				NeedsPattern(CCPPSyntaxDeclarator* pcDeclarator);
	void				DeduceByPattern(CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument);
	SCPP65Type*			PatternArgument(CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument);
	bool				MatchesParameter(CCPPPatternMatch* pcMatch, CCPPSyntaxParameter* pcParameter, SCPP65Type* psArgument);
	SCPP65Type*			OverloadFor(CCPPSyntaxParameter* pcParameter, CCPPSyntax* pcArgument);
};


//A pattern whose type can only be worked out once the specialisation's parameters are known, and the argument it
//must then be.
struct SCPPDeferredPattern
{
	CCPPSyntax*	pcPattern;
	SCPP65Type*	psArgument;
};


typedef CArrayTemplate<SCPPDeferredPattern>	CArrayCPPDeferredPatterns;


//One try at matching what is written with a template declaration's parameters against what it must be: a
//specialisation's arguments (X<T*, int>) against those an instance is wanted for, or an alias template's type
//against a type.  If it matches, GetDeduced is what the parameters are, and GetScore how special the pattern is
//(the specialisation with the highest score that matches is the one used).  [temp.class.spec.match],
//[temp.deduct.type]
class CCPPPatternMatch
{
protected:
	CCPPUnit*					mpcUnit;
	CCPPDiagnostics*			mpcDiagnostics;	//Where its errors go: the unit's.
	CCPPSyntaxTemplateDeclaration*	mpcDeclaration;	//The template's, whose parameters are deduced.
	CCPPTemplateArguments*		mpcDeduced;		//The parameters, deduced as the pattern is matched.  The unit's.
	CArrayCPPDeferredPatterns	masDeferred;
	int							miScore;

public:
	void					Init(CCPPUnit* pcUnit, CCPPSyntaxTemplateDeclaration* pcDeclaration);
	void					Kill(void);

	bool					Match(CArraySyntax* papcPattern, CCPPTemplateArguments* pcArguments);
	bool					MatchType(CCPPSyntax* pcPattern, SCPP65Type* psArgument);
	bool					MatchTypeId(CCPPSyntaxTypeId* pcPattern, SCPP65Type* psType);
	bool					MatchParameter(CCPPSyntaxParameter* pcParameter, SCPP65Type* psType);
	CCPPTemplateArguments*	GetDeduced(void) const;
	int						GetScore(void) const;
	static void				FlattenArguments(CCPPTemplateArguments* pcArguments, CArrayCPPBindings* pasArguments);

protected:
	bool					MatchPattern(CArraySyntax* papcPattern, CCPPTemplateArguments* pcArguments);
	bool					MatchArguments(CArraySyntax* papcPattern, CArrayCPPBindings* pasArguments);
	bool					MatchAlias(CCPPSyntaxAliasDeclaration* pcAlias, CArraySyntax* papcPattern, SCPP65Type* psType, bool* pbMatches);
	bool					MatchTemplate(CCPPSyntax* pcPattern, SCPPBinding* psArgument);
	bool					DeduceTemplate(SCPPBinding* psBinding, SCPPBinding* psArgument);
	bool					ParameterTakes(CCPPSymbol* pcSymbol, SCPPBinding* psArgument);
	bool					MatchDeclarator(CCPPSyntaxDeclarator* pcDeclarator, SCPP65Type** ppsType);
	bool					MatchPointer(CCPPSyntaxPointerOperator* pcOperator, SCPP65Type* psType);
	bool					MatchClass(CCPPSyntaxName* pcName, CCPPClass* pcClass);
	bool					MatchFunction(CCPPSyntaxFunctionSuffix* pcSuffix, SCPP65Type* psType);
	bool					MatchBound(CCPPSyntax* pcSize, int iCount);
	bool					IsDeduced(void);
	bool					MatchDeferred(void);
	bool					Deduce(SCPPBinding* psBinding, SCPP65Type* psType);
	bool					DeduceValue(SCPPBinding* psBinding, SCPPTemplateValue* psValue);
	SCPP65Type*				ElementType(SCPP65Type* psType);
	SCPP65Type*				WithoutQualifiers(SCPP65Type* psType, bool bConst, bool bVolatile);
	bool					PatternParts(CCPPSyntax* pcPattern, CCPPSyntaxDeclSpecifiers** ppcSpecifiers, CCPPSyntaxDeclarator** ppcDeclarator);
	bool					IsPackExpansion(CCPPSyntax* pcPattern);
	SCPPBinding*			ExpandedParameter(CCPPSyntax* pcPattern);
	CCPPSyntaxNamedTypeSpecifier*	NamedType(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	bool					MatchPack(SCPPBinding* psPack, CArrayCPPBindings* pasArguments, size uiFirst);
	bool					MatchElements(CCPPSyntax* pcPattern, CArrayCPPBindings* pasArguments, size uiFirst);
	bool					DefersPack(size uiFirst);
	bool					TakeElement(SCPPBinding* psPack, SCPPDeducedPack* psFound);
	bool					SamePack(SCPPBinding* psPack, SCPPDeducedPack* psFound);
};


#endif // __C_P_P_DEDUCTION_H__
