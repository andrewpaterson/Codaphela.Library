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
#ifndef __C_P_P_OVERLOADS_H__
#define __C_P_P_OVERLOADS_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "CPPSyntaxes.h"
#include "CPP65Type.h"
#include "CPPFunction.h"
#include "CPPTemplate.h"


class CCPPSymbol;
class CCPPClass;
class CCPPUnit;
class CCPPDiagnostics;


//One of the functions a call could mean, or one of the templates.
struct SCPPCandidate
{
	CCPPFunction*	pcFunction;
	CCPPTemplate*	pcTemplate;
};


typedef CArrayTemplate<SCPPCandidate>	CArrayCPPCandidates;


//A using-declaration of an operator function or a literal operator: using N::operator+;.
struct SCPPOperatorUsing
{
	CCPPScope*	pcScope;	//The namespace it is in, NULL for the global one.
	CCPPScope*	pcFrom;		//The namespace it names, N.
	int64		lliName;
};


typedef CArrayTemplate<SCPPOperatorUsing>	CArrayCPPOpUsings;


//What a function's name whose address is taken has been found to be, a function of it at a time (AddAddressed).
struct SCPPAddressed
{
	CCPPFunction*	pcFunction;		//The one of the type wanted, else the last: NULL if there is none.
	bool			bOfType;		//It has the type wanted.
	bool			bSeveral;		//There are others as good.
};


//The functions (or the function templates) a call could mean: those of its name that take its arguments, each
//with the rank of every argument's conversion to its parameter (see CCPPOverloads::ConversionRank).  A candidate's
//ranks are written to NextRanks, and Add keeps them with it.
class CCPPCandidates
{
protected:
	CArrayCPPCandidates	masCandidates;
	CArrayInt			maiRanks;
	size				muiArguments;

public:
	void			Init(size uiArguments);
	void			Kill(void);

	int*			NextRanks(void);
	void			Add(CCPPFunction* pcFunction, CCPPTemplate* pcTemplate);
	size			NumElements(void) const;
	CCPPFunction*	GetFunction(size uiIndex) { return masCandidates.Get(uiIndex)->pcFunction; }
	CCPPTemplate*	GetTemplate(size uiIndex) { return masCandidates.Get(uiIndex)->pcTemplate; }
	int				Rank(size uiCandidate, size uiArgument) { return maiRanks.GetValue(uiCandidate * muiArguments + uiArgument); }
};


typedef CHashMapLongTemplate<char>	CMapCPPResolved;


//Chooses the function a call means.  [over.match]  The candidates are the functions of a name that a class, the
//namespaces in reach or the arguments' own namespaces have, and the function templates among them whose arguments
//can be deduced; each is ranked by the conversions its parameters need of the arguments, and the best is the
//answer, or none is if two are as good as each other.  It asks the unit what a name is and where the compiler
//is; it keeps only what it has chosen for before, to count the calls it is asked about again.
#define CPP_BETTER_FUNCTION_ARGUMENTS	32


class CCPPOverloads
{
protected:
	CCPPUnit*			mpcUnit;
	CCPPDiagnostics*	mpcDiagnostics;	//Where its errors go: the unit's.
	CMapCPPResolved		mcResolved;		//The nodes and names FindFunction has chosen for (CPPCC_FindFunctionAgain).
	CArrayCPPOpUsings		masOperatorUsings;	//Those in namespaces, in the order seen (AddOperatorUsing).
	bool				mbConverting;	//The next FindFunction of constructors takes only converting ones (FindConstructor).
	CCPPSymbol*			mpcBlock;		//The next FindFunction takes only the functions these declarations of a block declare, with the default arguments they give (FindNamedFunction).

public:
	bool				mbAmbiguousConversion;	//FindConversion found two as good.
	bool				mbAmbiguousTemplate;	//ChooseTemplate found two function templates as good and as specialised.
	bool				mbFunctionTakes;		//The last FindFunction had a function that takes the arguments, though none may be best.

protected:

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	CCPPTemplate*			FindMemberTemplate(CCPPClass* pcClass, int64 lliName, size uiArguments, ECPPCalledObject eObject = CPPCO_None);
	CCPPTemplate*			ChooseMemberTemplate(CCPPClass* pcClass, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, CArraySyntax* papcExplicit, ECPPCalledObject eObject);
	void					GetMemberTemplates(CCPPClass* pcClass, int64 lliName, size uiArguments, CArrayCPPTemplates* papcCandidates);
	CCPPTemplate*			GetCallTemplate(CCPPSymbol* pcSymbol, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, CArraySyntax* papcExplicit);
	void					AddFriendTemplates(int64 lliName, size uiArguments, CCPPOverloadScopes* pcNamespaces, CArrayCPPTemplates* papcCandidates);
	void					AddCallTemplates(CCPPSymbol* pcSymbol, CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces, size uiScope, CArrayCPPTemplates* papcCandidates);
	CCPPTemplate*			BestTemplate(CArrayCPPTemplates* papcCandidates, ECPPCalledObject eObject, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous, bool bUserDefined = true);
	CCPPTemplate*			ChooseTemplate(CArrayCPPTemplates* papcCandidates, ECPPCalledObject eObject, CArraySyntax* papcExplicit, CCPPSyntax* pcCall, CArraySyntax* papcArguments, bool bUserDefined = true);
	bool					TemplateTakes(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, int* aiRanks, SCPP65Type** apsParameters = NULL, bool bUserDefined = true);
	CCPPTemplate*			DeclaredTemplate(CCPPTemplate* pcAny, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CArraySyntax* papcExplicit);
	CCPPTemplate*			OperatorTemplate(CCPPSyntaxDeclarator* pcDeclarator);
	bool					IsOverloadedWith(CCPPTemplate* pcTemplate, CCPPTemplate* pcOther);
	CCPPTemplate*			TemplateOfType(CCPPTemplate* pcAny, SCPP65Type* psFunction, CArraySyntax* papcExplicit, CCPPSyntax* pcNode, CChars* pszArguments);
	bool					HasInstanceOf(CCPPTemplate* pcTemplate, SCPP65Type* psFunction, CArraySyntax* papcExplicit, CCPPSyntax* pcNode, CChars* pszArguments);
	void					MostSpecialised(CArrayCPPTemplates* papcTemplates, size uiArguments, CCPPSyntax* pcNode);
	bool					IsMoreSpecialised(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, size uiArguments, CCPPSyntax* pcNode, bool bCall);
	SCPPObjectParameter		ObjectParameter(CCPPTemplate* pcTemplate);
	bool					IsHiddenTemplate(CCPPTemplate* pcTemplate, CArrayCPPTemplates* papcOwn, size uiOwn);
	void					KeepBestTemplates(CCPPCandidates* pcTaken, CArrayCPP65Types* papsParameters, CArraySyntax* papcArguments, ECPPCalledObject eObject, CCPPSyntax* pcNode, CArrayCPPTemplates* papcBest);
	bool					AtLeastAsSpecialised(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, size uiArguments, CCPPSyntax* pcNode, bool bCall);
	bool					EndsWithPackAfter(CCPPTemplate* pcTemplate, size uiArguments);
	bool					DeducesFromPack(CCPPTemplate* pcFirst, CArrayCPP65Types* papsDeduced);
	CCPPSyntaxTypeId*		ConversionType(CCPPTemplate* pcTemplate);
	bool					TemplateParameterTypes(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, size uiArguments, CArrayCPP65Types* papsTypes, size* puiPack);
	bool					IsOverloadOf(CCPPClass* pcClass, CCPPFunction* pcFunction, int64 lliName);
	CCPPFunction*			FindFunction(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, CArraySyntax* papcArguments, bool bBases, CCPPSyntax* pcNode, ECPPCalledObject eObject = CPPCO_None, CCPPOverloadScopes* pcNamespaces = NULL, CCPPFunction* pcInstance = NULL);
	CCPPFunction*			FindFunctionOrInstance(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, CArraySyntax* papcArguments, bool bBases, CCPPSyntax* pcNode, ECPPCalledObject eObject);
	CCPPFunction*			FindConstructor(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool bConverting = false);
	CCPPFunction*			FindNamedFunction(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPFunction* pcInstance = NULL);
	CCPPFunction*			ChooseWithInstance(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPFunction* pcInstance, bool bAmbiguous);
	CCPPFunction*			FindAddressedFunction(CCPPSyntaxName* pcName, int64 lliName, SCPP65Type* psTarget, CCPPSyntax* pcNode, bool* pbOverloaded);
	void					GetAddressedTypes(CCPPSyntax* pcArgument, CArrayCPP65Types* papsDest);
	bool					GetMemberTypes(CCPPClass* pcClass, int64 lliName, bool bAddress, CArrayCPP65Types* papsDest);
	void					GetAddressedTemplates(int64 lliName, CCPPOverloadScopes* pcNamespaces, CArrayCPPTemplates* papcDest);
	void					GetMemberTemplates(CCPPClass* pcClass, int64 lliName, CArrayCPPTemplates* papcDest);
	bool					HasStaticFunction(CCPPClass* pcClass, int64 lliName);
	CCPPFunction*			AddressedInstance(CCPPSyntaxName* pcName, int64 lliName, SCPP65Type* psTarget, CCPPOverloadScopes* pcNamespaces, CCPPSyntax* pcNode, bool* pbAmbiguous);
	CCPPFunction*			InstanceOfType(CArrayCPPTemplates* papcTemplates, CArraySyntax* papcExplicit, SCPP65Type* psTarget, CCPPSyntax* pcNode, bool* pbAmbiguous);
	void					GetImplicitAssignments(CCPPClass* pcClass, CArrayCPPFunctions* papcDest);
	CCPPFunction*			FindImplicitAssignment(CCPPClass* pcClass, SCPP65Type* psTarget, size* puiAssignments);
	CCPPFunction*			FindAddressedMember(CCPPClass* pcClass, CCPPSyntaxNameComponent* pcComponent, SCPP65Type* psTarget, bool bStatic, CCPPSyntax* pcNode, CCPPClass** ppcClass, bool* pbOverloaded);
	CCPPFunction*			FindAssociatedFunction(CCPPSyntaxName* pcName, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments);
	void					GetOverloadNamespaces(CCPPSyntaxName* pcName, int64 lliName, CCPPOverloadScopes* pcNamespaces);
	bool					AddQualifiedOperators(int64 lliName, CCPPScope* pcScope, CCPPSyntax* pcNode, CCPPOverloadScopes* pcNamespaces, int iDepth);
	void					AddNamedOperators(CCPPSyntaxName* pcName, int64 lliName, CCPPOverloadScopes* pcNamespaces);
	bool					NamesOperator(CCPPSyntaxName* pcName);
	bool					NamesMemberFunction(CCPPSyntaxName* pcName);
	void					GetCallNamespaces(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces);
	void					AddArgumentNamespaces(CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces);
	void					DeclareNamed(int64 lliName, CCPPOverloadScopes* pcNamespaces);
	bool					UsesArgumentLookup(CCPPSyntaxName* pcName);
	void					AddOverloadSetNamespaces(CCPPSyntaxName* pcName, CCPPOverloadScopes* pcNamespaces);
	void					AddAssociatedNamespaces(SCPP65Type* psType, CCPPOverloadScopes* pcNamespaces, int iDepth);
	void					AddNamespaceOf(CCPPScope* pcScope, CCPPOverloadScopes* pcNamespaces);
	void					NormaliseNamespaces(CCPPOverloadScopes* pcNamespaces);
	int						DeclarationToken(CCPPFunction* pcFunction);
	bool					TakesFunction(CCPPOverloadScopes* pcNamespaces, CCPPFunction* pcFunction);
	void					AddAssociatedClass(CCPPClass* pcClass, CCPPOverloadScopes* pcNamespaces);
	void					AddClassAround(CCPPScope* pcScope, CCPPClass* pcEnclosing, CCPPOverloadScopes* pcNamespaces);
	int						TemplateToken(CCPPTemplate* pcTemplate);
	void					LimitToUse(CCPPSyntax* pcUse, CCPPOverloadScopes* pcNamespaces);
	bool					IsCandidate(CCPPCandidates* pcCandidates, CCPPFunction* pcFunction);
	bool					RankArguments(CCPPFunction* pcFunction, SCPP65Type** apsArguments, CArraySyntax* papcArguments, int* aiRanks, CArraySyntax* papcDefaults = NULL);
	int						CompareOperators(CCPPFunction* pcMember, CCPPClass* pcClass, CCPPFunction* pcFree, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, ECPPCalledObject eObject);
	int						CompareWithBuiltin(ECppTokens eOperator, CCPPFunction* pcFunction, CCPPClass* pcClass, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, ECPPCalledObject eObject);
	bool					BuiltinRank(CCPPSyntax* pcOperand, SCPP65Type* psType, ECPPContextualTypes eWanted, int* piRank);
	CCPPFunction*			FindSurrogate(CCPPClass* pcClass, CCPPFunction* pcMember, CArraySyntax* papcArguments, bool* pbAmbiguous);
	bool					RankFunctionType(SCPP65Type* psFunction, CArraySyntax* papcArguments, int* aiRanks);
	static SCPP65Type*		SurrogateType(CCPPFunction* pcConversion);
	int						ListRank(SCPP65Type* psParameter, CCPPSyntax* pcList);
	int						ConversionRank(SCPP65Type* psParameter, SCPP65Type* psArgument, CCPPSyntax* pcArgument, bool bUserDefined = true);
	bool					HasConvertingConstructor(CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument);
	int						ConvertRank(CCPPFunction* pcConstructor, CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument);
	int						ConvertingConstructorRank(CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument);
	CCPPFunction*			OperatorInstance(int64 lliName, CCPPOverloadScopes* pcNamespaces, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous);
	CCPPFunction*			MemberInstance(CCPPClass* pcClass, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, ECPPCalledObject eObject, bool* pbAmbiguous, bool bUserDefined = true);
	CCPPFunction*			UnambiguousInstance(CCPPFunction* pcChosen, CCPPFunction* pcInstance, bool bAmbiguous, CCPPSyntax* pcNode);
	CCPPFunction*			ConstructorInstance(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous = NULL, bool bUserDefined = true);
	bool					InstanceCopies(CCPPClass* pcClass, CCPPSyntax* pcSource);
	CCPPFunction*			ChooseFunction(CCPPCandidates* pcCandidates, CArraySyntax* papcArguments, ECPPCalledObject eObject, bool* pbAmbiguous);
	int						QualificationRank(SCPP65Type* psTo, SCPP65Type* psFrom, bool bTopLevel);
	bool					IsTemporary(CCPPSyntax* pcArgument, CCPPClass* pcClass);
	int						CompareCandidates(CCPPCandidates* pcCandidates, size uiFirst, size uiSecond, CArraySyntax* papcArguments, ECPPCalledObject eObject);
	int						CompareObjects(CCPPFunction* pcFirst, CCPPFunction* pcSecond, ECPPCalledObject eObject);
	int						CompareConversions(int iFirst, SCPP65Type* psFirst, int iSecond, SCPP65Type* psSecond, CCPPSyntax* pcArgument);
	bool					IsSameByReference(int iFirst, SCPP65Type* psFirst, int iSecond, SCPP65Type* psSecond);
	SCPP65Type*				ParameterAt(CCPPFunction* pcFunction, size uiArgument);
	int						CompareParameters(SCPP65Type* psFirst, SCPP65Type* psSecond, CCPPSyntax* pcArgument);
	int						CompareTemplates(CCPPCandidates* pcTaken, CArrayCPP65Types* papsParameters, size uiFirst, size uiSecond, CArraySyntax* papcArguments, ECPPCalledObject eObject, bool* pbCrossed);
	CCPPFunction*			FindConversion(CCPPClass* pcClass, bool bConstObject, SCPP65Type* psTo, bool bExplicit, CCPPSyntax* pcNode);
	bool					RefersTo(SCPP65Type* psReturn, SCPP65Type* psReferred);
	CCPPFunction*			FindContextualConversion(CCPPClass* pcClass, ECPPContextualTypes eWanted, CCPPSyntax* pcNode, bool* pbAmbiguous);
	bool					IsConversionHidden(CCPPClass* pcClass, CCPPFunction* pcFunction);
	bool					IsConvertedTemporary(SCPP65Type* psSource, CCPPClass* pcClass);
	bool					ResultBinds(SCPP65Type* psTo, SCPP65Type* psReturn);
	int						ResultRank(SCPP65Type* psTo, SCPP65Type* psReturn);
	bool					IsOtherClass(SCPP65Type* psArgument, SCPP65Type* psParameter);
	CCPPFunction*			ConversionInstance(CCPPTemplate* pcTemplate, SCPP65Type* psTo, CCPPSyntax* pcNode);
	CCPPFunction*			FindNamedConversion(CCPPClass* pcClass, SCPP65Type* psNamed, ECPPCalledObject eObject, CCPPSyntax* pcNode);
	void					GetConversionsTo(CCPPClass* pcClass, SCPP65Type* psNamed, CArrayCPPFunctions* papcDest);
	void					NoFunctionMatches(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type** apsArguments, size uiArguments, CCPPSyntax* pcNode);
	int					OverloadRank(CCPPSyntax* pcArgument, SCPP65Type* psPointer);
	void					AddAddressed(SCPPAddressed* psAddressed, CCPPFunction* pcFunction, SCPP65Type* psTarget);
	bool					IsSameCFunction(CCPPFunction* pcFirst, CCPPFunction* pcSecond);
	CCPPFunction*			FindMemberFunction(CCPPClass* pcClass, int64 lliName, SCPP65Type* psTarget, bool bStatic, CCPPClass** ppcClass, bool* pbOverloaded);
	CCPPFunction*			FindOperator(CCPPClass* pcClass, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, ECPPCalledObject eObject);
	CCPPScope*				CurrentLookupScope(void);
	bool					HasFreeOperator(int64 lliName);
	bool					GetOperatorUsing(CCPPSyntaxUsingDeclaration* pcUsing, SCPPOperatorUsing* psUsing);
	void					AddOperatorUsing(CCPPSyntaxUsingDeclaration* pcUsing);
	bool					IsOperatorTemplate(CCPPTemplate* pcTemplate, int64 lliName);
	bool					HidesOperator(int64 lliName, CCPPScope* pcNamespace, CCPPSyntax* pcNode);
	void					AddOperatorNamespace(int64 lliName, CCPPScope* pcNamespace, CCPPOverloadScopes* pcNamespaces);
	bool					AddBlockOperators(int64 lliName, CCPPSyntax* pcNode, CArrayScopes* papcNominated, CCPPOverloadScopes* pcNamespaces);
	void					AddOperatorNamespaces(int64 lliName, CCPPSyntax* pcNode, CCPPOverloadScopes* pcNamespaces);
	CCPPFunction*			FindFreeOperator(int64 lliName, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPSyntaxName* pcName = NULL);
};


#endif // __C_P_P_OVERLOADS_H__
