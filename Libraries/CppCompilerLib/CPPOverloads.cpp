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
#include "CPPOverloads.h"
#include "CPPDeduction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCandidates::Init(size uiArguments)
{
	masCandidates.Init();
	maiRanks.Init();
	muiArguments = uiArguments;
	maiRanks.Resize(uiArguments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCandidates::Kill(void)
{
	maiRanks.Kill();
	masCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the ranks of the candidate that may be added next are written.  NULL for a call with no arguments.
//
//////////////////////////////////////////////////////////////////////////
int* CCPPCandidates::NextRanks(void)
{
	return (muiArguments > 0) ? maiRanks.Get(masCandidates.NumElements() * muiArguments) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a candidate, whose ranks are those written to NextRanks.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCandidates::Add(CCPPFunction* pcFunction, CCPPTemplate* pcTemplate)
{
	SCPPCandidate*	psCandidate;

	psCandidate = masCandidates.Add();
	psCandidate->pcFunction = pcFunction;
	psCandidate->pcTemplate = pcTemplate;
	maiRanks.Resize((masCandidates.NumElements() + 1) * muiArguments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mcResolved.Init();
	masOperatorUsings.Init();
	mbConverting = false;
	mpcBlock = NULL;
	mbAmbiguousConversion = false;
	mbAmbiguousTemplate = false;
	mbFunctionTakes = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::Kill(void)
{
	masOperatorUsings.Kill();
	mcResolved.Kill();
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction, a function named lliName, is one of pcClass's overloads: its
// own, or a base's brought in by a using declaration and not hidden by one of its
// own with the same parameters.  The base a using-declaration names may have the
// function from a base of its own (using Base::f; with f declared in Base's base).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsOverloadOf(CCPPClass* pcClass, CCPPFunction* pcFunction, int64 lliName)
{
	CCPPFunction*	pcOwn;
	SCPPUsing*		psUsing;
	size			i;
	bool			bUsed;

	if (pcFunction->mpcClass == pcClass)
	{
		return true;
	}
	if (!pcClass || !pcFunction->mpcClass)
	{
		return false;
	}
	bUsed = false;
	for (i = 0; i < pcClass->macUsings.NumElements(); i++)
	{
		psUsing = pcClass->macUsings.Get(i);
		if (((psUsing->pcBase == pcFunction->mpcClass) || (psUsing->pcDeclaring == pcFunction->mpcClass)) && (psUsing->lliName == lliName))
		{
			bUsed = true;
			break;
		}
	}
	if (!bUsed)
	{
		return false;
	}
	for (pcOwn = mpcUnit->FirstFunctionOfName(lliName); pcOwn; pcOwn = pcOwn->mpcNextOfName)
	{
		if ((pcOwn->mpcClass != pcClass) || (pcOwn->meKind != pcFunction->meKind) || pcOwn->mpcTemplate || (pcOwn->mapsParameters.NumElements() != pcFunction->mapsParameters.NumElements()))
		{
			continue;
		}
		if ((pcOwn->mbConstThis != pcFunction->mbConstThis) || (pcOwn->mbVolatileThis != pcFunction->mbVolatileThis) || (pcOwn->meRefQualifier != pcFunction->meRefQualifier))
		{
			//f() doesn't hide the base's f() const: the same parameters, const, volatile and & or && hide.  [namespace.udecl] 15
			continue;
		}
		if (pcOwn->TakesParameters(&pcFunction->mapsParameters))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a type is one of those a place wants an object converted to.
//
//////////////////////////////////////////////////////////////////////////
static bool IsContextualType(SCPP65Type* psType, ECPPContextualTypes eWanted)
{
	if (psType->IsPointer())
	{
		return (eWanted & (psType->psBase->IsFunction() ? CPPXT_FunctionPointer : CPPXT_ObjectPointer)) != 0;
	}
	if (psType->IsFloat())
	{
		return (eWanted & CPPXT_Float) != 0;
	}
	return psType->IsInteger() && !psType->IsScopedEnum() && ((eWanted & CPPXT_Integer) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a base's conversion function, pcFunction, is hidden from an object of
// pcClass: a class between them (pcClass itself, or a base of it derived from
// pcFunction's class) has a conversion function to the same type, which is the
// same name.  [class.conv.fct] 5, [class.member.lookup]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsConversionHidden(CCPPClass* pcClass, CCPPFunction* pcFunction)
{
	CCPPFunction*	pcOther;

	if (pcFunction->mpcClass == pcClass)
	{
		return false;
	}
	for (pcOther = mpcUnit->FirstFunctionOfName(CPP_CONVERSION_NAME); pcOther; pcOther = pcOther->mpcNextOfName)
	{
		if ((pcOther->mpcClass == pcFunction->mpcClass) || !pcOther->mpcClass || pcOther->mpcTemplate)
		{
			continue;
		}
		if (mpcUnit->GetClasses()->IsDerived(pcClass, pcOther->mpcClass, NULL) && mpcUnit->GetClasses()->IsDerived(pcOther->mpcClass, pcFunction->mpcClass, NULL) && pcOther->mpsReturn->Same(pcFunction->mpsReturn))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function an object of pcClass is contextually implicitly
// converted by, where one of the types of eWanted is wanted (an integer for
// a switch's condition or a new array's bound, a pointer to an object for
// delete's operand, a number for a built-in operator's): the class's
// conversion function that isn't explicit and gives such a type.  NULL if it
// has none, or (*pbAmbiguous) they give more than one type.  [conv] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindContextualConversion(CCPPClass* pcClass, ECPPContextualTypes eWanted, CCPPSyntax* pcNode, bool* pbAmbiguous)
{
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcFound;
	SCPP65Type*		psType;

	*pbAmbiguous = false;
	pcFound = NULL;
	if (!mpcUnit->GetClasses()->CompleteClass(pcClass, pcNode))
	{
		return NULL;
	}
	for (pcFunction = mpcUnit->FirstFunctionOfName(CPP_CONVERSION_NAME); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcTemplate || pcFunction->mbExplicit || !mpcUnit->GetClasses()->IsDerived(pcClass, pcFunction->mpcClass, NULL) || IsConversionHidden(pcClass, pcFunction))
		{
			continue;
		}
		psType = mpcUnit->GetTypes()->ValueOf(pcFunction->mpsReturn);
		if (!IsContextualType(psType, eWanted))
		{
			continue;
		}
		if (pcFound && !psType->Same(mpcUnit->GetTypes()->ValueOf(pcFound->mpsReturn)))
		{
			*pbAmbiguous = true;
			return NULL;
		}
		pcFound = pcFunction;
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function (operator T, its class's own or a base's, or a
// conversion template's instance) that converts an object of pcClass to psTo
// best: by its result's conversion to psTo (see ConversionRank; a condition is
// a conversion to bool).  explicit ones only when
// bExplicit (a cast or a condition).  Of a const object (bConstObject) only
// const ones, as the object is their this.  NULL, quietly, if none converts.
// [over.match.funcs] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindConversion(CCPPClass* pcClass, bool bConstObject, SCPP65Type* psTo, bool bExplicit, CCPPSyntax* pcNode)
{
	CArrayCPPTemplates	apcTemplates;
	CCPPTemplate*		pcBestTemplate;
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcBest;
	int					iRank;
	int					iBest;
	size				i;

	mpcUnit->GetStatistics()->Count(CPPCC_FindConversion);
	if (!mpcUnit->GetClasses()->CompleteClass(pcClass, pcNode))
	{
		return NULL;
	}
	if (pcClass->mpsLambda && pcClass->mpsLambda->bGeneric && psTo->IsPointer() && psTo->psBase->IsFunction())
	{
		//A generic lambda's conversion to this pointer to a function is made when it is first wanted.
		mpcUnit->GetClosures()->GenericLambdaConversion(pcClass->mpsLambda, psTo->psBase);
	}
	pcBest = NULL;
	iBest = CPPCR_None;
	mbAmbiguousConversion = false;
	for (pcFunction = mpcUnit->FirstFunctionOfName(CPP_CONVERSION_NAME); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcTemplate || !mpcUnit->GetClasses()->IsDerived(pcClass, pcFunction->mpcClass, NULL) || IsConversionHidden(pcClass, pcFunction) || (pcFunction->mbExplicit && !bExplicit) ||
			(bConstObject && !pcFunction->mbConstThis))
		{
			continue;
		}
		iRank = ResultRank(psTo, pcFunction->mpsReturn);
		if (iRank > iBest)
		{
			pcBest = pcFunction;
			iBest = iRank;
			mbAmbiguousConversion = false;
		}
		else if ((iRank == iBest) && (iRank != CPPCR_None) && !pcFunction->mpsReturn->Same(pcBest->mpsReturn))
		{
			//Two functions to other types whose results convert as well: ambiguous (one overriding the other has
			//the same type).  [over.match.conv] 1, [over.match.best] 2
			mbAmbiguousConversion = true;
		}
	}

	//A conversion template's instance for the type, which a function as good as it is preferred to, of the most
	//specialised of those as good.  [over.match.best] 1.6, 1.7
	apcTemplates.Init();
	pcBestTemplate = NULL;
	if (iBest < CPPCR_Exact)
	{
		GetMemberTemplates(pcClass, CPP_CONVERSION_NAME, 0, &apcTemplates);
	}
	for (i = 0; i < apcTemplates.NumElements(); i++)
	{
		pcFunction = ConversionInstance(apcTemplates.GetPtr(i), psTo, pcNode);
		if (!pcFunction || (pcFunction->mbExplicit && !bExplicit) || (bConstObject && !pcFunction->mbConstThis))
		{
			continue;
		}
		iRank = ResultRank(psTo, pcFunction->mpsReturn);
		if ((iRank > iBest) || ((iRank == iBest) && pcBestTemplate && AtLeastAsSpecialised(apcTemplates.GetPtr(i), pcBestTemplate, 0, pcNode, true) && !AtLeastAsSpecialised(pcBestTemplate, apcTemplates.GetPtr(i), 0, pcNode, true)))
		{
			pcBest = pcFunction;
			pcBestTemplate = apcTemplates.GetPtr(i);
			iBest = iRank;
			mbAmbiguousConversion = false;
		}
	}
	apcTemplates.Kill();
	return pcBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How well what a conversion function returning psReturn gives converts to
// psTo (ConversionRank), CPPCR_None if it doesn't: an array or a function it
// refers to as the pointer to it, but where one is wanted itself.
// [over.match.conv] 1, [over.match.ref] 1
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::ResultRank(SCPP65Type* psTo, SCPP65Type* psReturn)
{
	if (!ResultBinds(psTo, psReturn))
	{
		return CPPCR_None;
	}
	return ConversionRank(psTo, (psTo->IsReference() || psTo->IsArray() || psTo->IsFunction()) ? psReturn : mpcUnit->GetTypes()->ValueOf(psReturn), NULL, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a function returning psReturn gives can bind to psTo: not
// an lvalue (a T& returned) to an rvalue reference to the same type or a
// base of it, which only an rvalue binds to, and only an lvalue to an
// lvalue reference that isn't const.  [dcl.init.ref] 5.1.2, 5.2.2,
// [over.match.ref] 1.1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::ResultBinds(SCPP65Type* psTo, SCPP65Type* psReturn)
{
	SCPP65Type*	psReferred;
	SCPP65Type*	psResult;

	if (psTo->IsLvalueReference() && (!psTo->psBase->bConst || psTo->psBase->bVolatile) && !psTo->psBase->IsFunction() && !psReturn->IsLvalueReference())
	{
		return false;
	}
	if (!psTo->IsRvalueReference() || !psReturn->IsLvalueReference())
	{
		return true;
	}
	psReferred = psTo->psBase;
	psResult = psReturn->psBase;
	if (psReferred->Unqualified()->Equals(psResult->Unqualified()))
	{
		return false;
	}
	return !(psReferred->IsClass() && psResult->IsClass() && mpcUnit->GetClasses()->IsDerived(psResult->pcClass, psReferred->pcClass, NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a conversion function template that converts to psTo:
// its template parameters deduced from the type (CCPPDeduction::
// DeduceConversion).  NULL, quietly, if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::ConversionInstance(CCPPTemplate* pcTemplate, SCPP65Type* psTo, CCPPSyntax* pcNode)
{
	CCPPSyntaxTypeId*		pcType;
	CCPPTemplateArguments*	pcBindings;
	CCPPDeduction			cDeduction;
	CCPPFunction*			pcFunction;
	CChars					szArguments;

	mpcDiagnostics->BeginTrial();
	pcFunction = NULL;
	pcType = mpcUnit->GetInstantiator()->DefineMemberTemplate(pcTemplate) ? ConversionType(pcTemplate) : NULL;
	if (pcType)
	{
		cDeduction.Init(mpcUnit, pcTemplate);
		cDeduction.DeduceConversion(pcType, psTo);
		szArguments.Init();
		pcBindings = mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, NULL, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
		pcFunction = pcBindings ? mpcUnit->GetInstantiator()->InstanceOfFunction(pcTemplate, pcBindings, &szArguments, pcNode) : NULL;
		szArguments.Kill();
		cDeduction.Kill();
	}
	return mpcDiagnostics->EndTrial() ? pcFunction : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function of pcClass, or of a base, to exactly the type
// a.operator T() names, the one that takes the object best; else the
// instance of a conversion function template, of the more specialised where
// two take the object alike.  NULL if there is none.
// [over.match.best] 1, [temp.mem] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindNamedConversion(CCPPClass* pcClass, SCPP65Type* psNamed, ECPPCalledObject eObject, CCPPSyntax* pcNode)
{
	CArrayCPPFunctions	apcFunctions;
	CArrayCPPTemplates	apcTemplates;
	CCPPTemplate*		pcTemplate;
	CCPPTemplate*		pcBestTemplate;
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcBest;
	int					iBetter;
	size				i;

	pcBest = NULL;
	apcFunctions.Init();
	GetConversionsTo(pcClass, psNamed, &apcFunctions);
	for (i = 0; i < apcFunctions.NumElements(); i++)
	{
		pcFunction = apcFunctions.GetPtr(i);
		if (pcFunction->TakesObject(eObject) && (!pcBest || (CompareObjects(pcFunction, pcBest, eObject) > 0)))
		{
			pcBest = pcFunction;
		}
	}
	apcFunctions.Kill();
	if (pcBest)
	{
		return pcBest;
	}

	pcBestTemplate = NULL;
	apcTemplates.Init();
	GetMemberTemplates(pcClass, CPP_CONVERSION_NAME, 0, &apcTemplates);
	for (i = 0; i < apcTemplates.NumElements(); i++)
	{
		pcTemplate = apcTemplates.GetPtr(i);
		pcFunction = ConversionInstance(pcTemplate, psNamed, pcNode);
		if (!pcFunction || !pcFunction->mpsReturn->Same(psNamed) || !pcFunction->TakesObject(eObject))
		{
			continue;
		}
		iBetter = pcBest ? CompareObjects(pcFunction, pcBest, eObject) : 1;
		if ((iBetter > 0) || ((iBetter == 0) && AtLeastAsSpecialised(pcTemplate, pcBestTemplate, 0, pcNode, true) && !AtLeastAsSpecialised(pcBestTemplate, pcTemplate, 0, pcNode, true)))
		{
			pcBest = pcFunction;
			pcBestTemplate = pcTemplate;
		}
	}
	apcTemplates.Kill();
	return pcBest;
}


//////////////////////////////////////////////////////////////////////////
//
// pcClass's conversion functions to exactly psNamed, else its bases': the
// class's own hide those of a base.  [class.conv.fct] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetConversionsTo(CCPPClass* pcClass, SCPP65Type* psNamed, CArrayCPPFunctions* papcDest)
{
	CCPPFunction*	pcFunction;
	size			i;

	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (pcFunction->IsConversion() && !pcFunction->mpcTemplate && pcFunction->mpsReturn && pcFunction->mpsReturn->Same(psNamed))
		{
			papcDest->Add(pcFunction);
		}
	}
	for (i = 0; (papcDest->NumElements() == 0) && (i < pcClass->macBases.NumElements()); i++)
	{
		GetConversionsTo(pcClass->macBases.Get(i)->pcClass, psNamed, papcDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How well a function's name (f, &f or &Class::f) converts to psPointer (a
// pointer to a function or to a member function, or a reference to a
// function) by the overload of it that has the type pointed to: exactly, or
// for a member of a base of the class psPointer is of as a conversion.
// [over.over] 1, [conv.mem] 2
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::OverloadRank(CCPPSyntax* pcArgument, SCPP65Type* psPointer)
{
	CCPPSyntaxIdExpression*	pcFunction;
	CCPPSyntax*				pcNamed;
	CCPPFunction*			pcFound;
	CCPPClass*				pcClass;
	CCPPClass*				pcOwner;
	bool					bOverloaded;

	pcFunction = mpcUnit->GetBinder()->MemberFunctionNameFor(pcArgument, psPointer->WithoutReference());
	if (pcFunction)
	{
		pcClass = mpcUnit->GetNames()->NameQualifierClass(pcFunction->mpcName, pcFunction);
		pcOwner = NULL;
		pcFound = pcClass ? FindAddressedMember(pcClass, pcFunction->mpcName->GetLast(), psPointer->WithoutReference()->psBase, false, pcFunction, &pcOwner, &bOverloaded) : NULL;
		if (!pcFound || !psPointer->WithoutReference()->psBase->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFound)))
		{
			return CPPCR_None;
		}
		if (pcOwner == psPointer->WithoutReference()->pcClass)
		{
			return CPPCR_Exact;
		}
		return mpcUnit->GetClasses()->IsDerived(psPointer->WithoutReference()->pcClass, pcOwner, NULL) ? CPPCR_Conversion : CPPCR_None;
	}
	pcNamed = mpcUnit->GetBinder()->FunctionNameOf(pcArgument);
	if (!pcNamed)
	{
		return CPPCR_None;
	}
	if (!psPointer->IsReference() || !psPointer->psBase->IsFunction())
	{
		psPointer = psPointer->WithoutReference();
		if (!psPointer->IsFunctionPointer())
		{
			return CPPCR_None;
		}
	}
	pcFound = FindAddressedFunction(pcNamed->GetWrittenName(), mpcUnit->GetFunctionName(pcNamed->GetWrittenName()), psPointer->psBase, pcNamed, &bOverloaded);
	return (pcFound && psPointer->psBase->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFound))) ? CPPCR_Exact : CPPCR_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a function of a name whose address is wanted as a psTarget (NULL if
// that isn't known) to those found: one of psTarget's type is the one
// whatever others there are, but for another of that type.  [over.over] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddAddressed(SCPPAddressed* psAddressed, CCPPFunction* pcFunction, SCPP65Type* psTarget)
{
	bool	bOfType;

	bOfType = psTarget && psTarget->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction));
	if (psAddressed->pcFunction && ((psAddressed->bOfType && !bOfType) || IsSameCFunction(psAddressed->pcFunction, pcFunction)))
	{
		return;
	}
	psAddressed->bSeveral = psAddressed->pcFunction && (psAddressed->bOfType == bOfType);
	psAddressed->bOfType = bOfType;
	psAddressed->pcFunction = pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two functions with C linkage are one, declared in two
// namespaces: they have the same parameters.  [dcl.link] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsSameCFunction(CCPPFunction* pcFirst, CCPPFunction* pcSecond)
{
	return pcFirst->mbCLinkage && pcSecond->mbCLinkage && (pcFirst->mapsParameters.NumElements() == pcSecond->mapsParameters.NumElements()) && pcFirst->TakesParameters(&pcSecond->mapsParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// The static (bStatic) or non-static member function of the name in the
// class (its own or one of a base's its using-declarations name), or else in
// its bases (the first base that has one), and the class it is in
// (*ppcClass, if wanted): the one of psTarget's type, or the only one.
// *pbOverloaded is set when the name has several and psTarget doesn't pick
// one.  [over.over] 1, [namespace.udecl] 14
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindMemberFunction(CCPPClass* pcClass, int64 lliName, SCPP65Type* psTarget, bool bStatic, CCPPClass** ppcClass, bool* pbOverloaded)
{
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcFound;
	SCPPAddressed		sAddressed;
	CArrayCPPClasses	apcBases;
	size				i;

	mpcUnit->GetStatistics()->Count(CPPCC_FindStaticFunction);
	memset(&sAddressed, 0, sizeof(SCPPAddressed));
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcClass && (pcFunction->mbStatic == bStatic) && (pcFunction->meKind == CPPFK_Function) && !pcFunction->mpcTemplate && IsOverloadOf(pcClass, pcFunction, lliName))
		{
			AddAddressed(&sAddressed, pcFunction, psTarget);
		}
	}
	*pbOverloaded = sAddressed.bSeveral;
	if (sAddressed.pcFunction)
	{
		if (ppcClass)
		{
			*ppcClass = sAddressed.pcFunction->mpcClass;
		}
		return *pbOverloaded ? NULL : sAddressed.pcFunction;
	}
	pcFound = NULL;
	apcBases.Init();
	pcClass->GetNamingBases(lliName, &apcBases);
	for (i = 0; !pcFound && !*pbOverloaded && (i < apcBases.NumElements()); i++)
	{
		pcFound = FindMemberFunction(apcBases.GetPtr(i), lliName, psTarget, bStatic, ppcClass, pbOverloaded);
	}
	apcBases.Kill();
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The operator function of pcClass (or a base) for the arguments (FindFunctionOrInstance).
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindOperator(CCPPClass* pcClass, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, ECPPCalledObject eObject)
{
	mpcUnit->GetStatistics()->Count(CPPCC_FindOperator);
	return FindFunctionOrInstance(pcClass, lliName, CPPFK_Function, papcArguments, true, pcNode, eObject);
}


//////////////////////////////////////////////////////////////////////////
//
// The constructor of pcClass for the arguments: the best of those it
// declares and the instance the arguments deduce of a constructor template
// (ConstructorInstance), template<class T> S(T&& t), which an object of
// the class is given to as well when it takes it better than the copy
// constructor does.  Only those that aren't explicit when bConverting (copy
// initialisation).  [temp.mem] 5, [over.match.best] 1, [over.match.ctor] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindConstructor(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool bConverting)
{
	CCPPFunction*	pcInstance;
	bool			bAmbiguous;

	pcInstance = ConstructorInstance(pcClass, papcArguments, pcNode, &bAmbiguous);
	mbConverting = bConverting;
	return UnambiguousInstance(FindFunction(pcClass, pcClass->mlliName, CPPFK_Constructor, papcArguments, false, pcNode, CPPCO_None, NULL, pcInstance), pcInstance, bAmbiguous, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The member function of pcClass (or of a base, if bBases) for the arguments:
// the best of those that are declared and the instance the arguments deduce of
// a member template of the name, if it has one (FindFunction's pcInstance).
// [over.match.funcs] 7
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindFunctionOrInstance(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, CArraySyntax* papcArguments, bool bBases, CCPPSyntax* pcNode, ECPPCalledObject eObject)
{
	CCPPFunction*	pcInstance;
	bool			bAmbiguous;

	pcInstance = MemberInstance(pcClass, lliName, papcArguments, pcNode, eObject, &bAmbiguous);
	return UnambiguousInstance(FindFunction(pcClass, lliName, eKind, papcArguments, bBases, pcNode, eObject, NULL, pcInstance), pcInstance, bAmbiguous, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The function overload resolution chose, but NULL, with an error, if it is
// the instance of a template that another took the arguments as well as,
// neither more specialised (bAmbiguous).  [over.match.best] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::UnambiguousInstance(CCPPFunction* pcChosen, CCPPFunction* pcInstance, bool bAmbiguous, CCPPSyntax* pcNode)
{
	if (!bAmbiguous || !pcChosen || (pcChosen != pcInstance))
	{
		return pcChosen;
	}
	mpcDiagnostics->ErrorOnce(pcNode, "The call is ambiguous: function templates that take the arguments as well as each other, neither more specialised");
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance the arguments deduce of pcClass's (or a base's) member
// template of the name, of several the one that takes them best
// (ChooseTemplate; *pbAmbiguous if two do), or NULL: it has none, or the
// arguments deduce none of it, which is no error.  Its arguments convert
// by standard conversions alone unless bUserDefined.  [temp.deduct] 8
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::MemberInstance(CCPPClass* pcClass, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, ECPPCalledObject eObject, bool* pbAmbiguous, bool bUserDefined)
{
	CArrayCPPTemplates	apcCandidates;
	CCPPTemplate*		pcTemplate;
	CCPPFunction*		pcInstance;

	apcCandidates.Init();
	GetMemberTemplates(pcClass, lliName, papcArguments ? papcArguments->NumElements() : 0, &apcCandidates);
	pcTemplate = BestTemplate(&apcCandidates, eObject, NULL, papcArguments, pcNode, pbAmbiguous, bUserDefined);
	apcCandidates.Kill();
	if (!pcTemplate)
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	pcInstance = mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, NULL, papcArguments, pcNode);
	mpcDiagnostics->EndSilent();
	return pcInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance the arguments deduce of pcClass's constructor template, or
// NULL.  Never one that takes an object of its class by value: S(T) isn't
// S(S), which nothing could give its argument to.  [class.copy] 6
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::ConstructorInstance(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous, bool bUserDefined)
{
	CCPPFunction*	pcInstance;
	SCPP65Type*		psFirst;
	bool			bAmbiguous;

	pcInstance = MemberInstance(pcClass, pcClass->mlliName, papcArguments, pcNode, CPPCO_None, pbAmbiguous ? pbAmbiguous : &bAmbiguous, bUserDefined);
	psFirst = (pcInstance && (pcInstance->mapsParameters.NumElements() > 0)) ? pcInstance->mapsParameters.GetPtr(0) : NULL;
	if (psFirst && psFirst->IsClass() && (psFirst->pcClass == pcClass))
	{
		return NULL;
	}
	return pcInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor template's instance copies pcSource, an object of
// pcClass or of a class derived from it, rather than the copy constructor
// the compiler declares (S(const S&), or S(S&&) for what is going): it
// takes the object better.  template<class T> S(T&&) takes an S that isn't
// const as S&, and an object of a derived class as itself; of a const S
// it is S(const S&) again, and the one that isn't a template's is used.  Of
// one that is going it is S(S&&), which is better than S(const S&) and no
// better than S(S&&): it is used where the compiler declares no move
// constructor, or the object is const.  [over.match.best] 1,
// [over.ics.rank] 3, [class.copy] 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::InstanceCopies(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	CArraySyntax	apcArguments;
	CCPPFunction*	pcInstance;
	SCPP65Type*		psFirst;
	SCPP65Type*		psObject;

	apcArguments.Init();
	apcArguments.Add(pcSource);
	pcInstance = ConstructorInstance(pcClass, &apcArguments, pcSource);
	apcArguments.Kill();
	psFirst = (pcInstance && (pcInstance->mapsParameters.NumElements() > 0) && (pcInstance->RequiredParameters() <= 1)) ? pcInstance->mapsParameters.GetPtr(0) : NULL;
	psObject = psFirst ? psFirst->WithoutReference() : NULL;
	if (!psObject || !psObject->IsClass())
	{
		return false;
	}
	if (psObject->pcClass != pcClass)
	{
		return true;
	}
	if (psFirst->IsLvalueReference())
	{
		return !psObject->bConst;
	}
	return mpcUnit->GetTypeChecker()->IsRvalue(pcSource) && (mpcUnit->GetTypeChecker()->IsConstObject(pcSource) || !mpcUnit->GetBinder()->MovesParts(pcClass, false));
}


//////////////////////////////////////////////////////////////////////////
//
// The scope code being written is in, as far as the generator knows without
// its block: the one the function's name is declared from, or the namespace
// being declared in.
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPOverloads::CurrentLookupScope(void)
{
	CCPPSyntaxName*	pcName;
	CCPPFunction*	pcFunction;
	CCPPScope*		pcNamespace;

	pcFunction = mpcUnit->GetClosures()->OuterFunction();
	pcName = pcFunction ? pcFunction->DeclaredName() : NULL;
	if (pcName && pcName->mpcLookup)
	{
		return pcName->mpcLookup;
	}
	if (pcFunction && pcFunction->mpcClass && pcFunction->mpcClass->mpcSymbol)
	{
		return pcFunction->mpcClass->mpcSymbol->mpcScope;
	}
	pcNamespace = pcFunction ? pcFunction->mpcNamespace : mpcUnit->GetContext()->GetNamespace();
	return pcNamespace ? pcNamespace : mpcUnit->GetTree()->GetSymbols()->GetGlobalScope();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operator function of the name that is no class's is declared,
// or a function template of the name that isn't a member.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::HasFreeOperator(int64 lliName)
{
	CCPPFunction*		pcFunction;
	size				i;

	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (!pcFunction->mpcClass)
		{
			return true;
		}
	}
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		if (IsOperatorTemplate(mpcUnit->GetTemplates()->GetPtr(i), lliName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The namespace a using-declaration brings an operator function or a
// literal operator from, and its name in *plliName: an operator has no
// symbol for the scope to have an alias of.  False if it is of anything
// else.  [namespace.udecl] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::GetOperatorUsing(CCPPSyntaxUsingDeclaration* pcUsing, SCPPOperatorUsing* psUsing)
{
	CCPPSyntaxNameComponent*	pcLast;

	pcLast = pcUsing->mpcName ? pcUsing->mpcName->GetLast() : NULL;
	if (!pcLast || ((pcLast->meKind != CPPNC_Operator) && (pcLast->meKind != CPPNC_Literal)) || !pcUsing->mpcName->mpcLookup || (pcUsing->mpcName->mpcLookup->meKind != CPPSC_Namespace))
	{
		return false;
	}
	psUsing->pcScope = NULL;
	psUsing->pcFrom = pcUsing->mpcName->mpcLookup->GetNamespace();
	psUsing->lliName = mpcUnit->GetFunctionName(pcLast);
	return psUsing->lliName != -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A using-declaration in the namespace being declared: an operator's is
// kept for the expressions in that namespace (FindFreeOperator).
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddOperatorUsing(CCPPSyntaxUsingDeclaration* pcUsing)
{
	SCPPOperatorUsing	sUsing;
	CCPPScope*			pcScope;

	if (GetOperatorUsing(pcUsing, &sUsing))
	{
		pcScope = mpcUnit->GetContext()->GetNamespace();
		sUsing.pcScope = pcScope ? pcScope->GetNamespace() : NULL;
		masOperatorUsings.Add(&sUsing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNamespace (NULL for the global one) has an operator lliName that
// a lookup from pcNode finds, so that those of the namespaces around it are
// hidden: a function or a function template declared before pcNode, or a
// using-declaration of one.  [basic.lookup.unqual] 1, 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::HidesOperator(int64 lliName, CCPPScope* pcNamespace, CCPPSyntax* pcNode)
{
	CCPPFunction*		pcFunction;
	CCPPTemplate*		pcTemplate;
	size				i;
	int					iBefore;

	iBefore = (pcNode && (pcNode->mpcTree == mpcUnit->GetTree())) ? pcNode->miFirstToken : -1;
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->IsOfNamespace(pcNamespace) && ((iBefore == -1) || (DeclarationToken(pcFunction) < iBefore)) && !pcFunction->IsHidden())
		{
			return true;
		}
	}
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (IsOperatorTemplate(pcTemplate, lliName) && (pcTemplate->mpcNamespace == pcNamespace) && !pcTemplate->mbHidden)
		{
			return true;
		}
	}
	for (i = 0; i < masOperatorUsings.NumElements(); i++)
	{
		if ((masOperatorUsings.Get(i)->lliName == lliName) && (masOperatorUsings.Get(i)->pcScope == pcNamespace))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the template is one of functions of the operator name lliName that
// are no class's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsOperatorTemplate(CCPPTemplate* pcTemplate, int64 lliName)
{
	CCPPSyntaxName*	pcName;

	if (pcTemplate->mbMember || (pcTemplate->mpcPrimary != pcTemplate) || !pcTemplate->IsFunction())
	{
		return false;
	}
	pcName = pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->GetName() : NULL;
	return pcName && (mpcUnit->GetFunctionName(pcName->GetLast()) == lliName);
}


//////////////////////////////////////////////////////////////////////////
//
// The namespace (NULL for the global one), and those its using-declarations
// of the operator lliName name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddOperatorNamespace(int64 lliName, CCPPScope* pcNamespace, CCPPOverloadScopes* pcNamespaces)
{
	size	i;
	bool	bHas;

	//(Once more takes a limit off it: Add.)
	bHas = pcNamespaces->Has(pcNamespace);
	pcNamespaces->Add(pcNamespace);
	if (bHas)
	{
		return;
	}
	for (i = 0; i < masOperatorUsings.NumElements(); i++)
	{
		if ((masOperatorUsings.Get(i)->lliName == lliName) && (masOperatorUsings.Get(i)->pcScope == pcNamespace))
		{
			AddOperatorNamespace(lliName, masOperatorUsings.Get(i)->pcFrom, pcNamespaces);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unqualified lookup of an operator in the blocks around pcNode: whether one
// has a using-declaration of it before pcNode, whose namespace is added, and
// the operators further out are hidden.  What the using-directives met on
// the way nominate is added to papcNominated.  [namespace.udecl] 1,
// [namespace.udir] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::AddBlockOperators(int64 lliName, CCPPSyntax* pcNode, CArrayScopes* papcNominated, CCPPOverloadScopes* pcNamespaces)
{
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntaxDeclaration*			pcDeclaration;
	CCPPSyntax*						pcParent;
	CCPPSymbol*						pcSymbol;
	SCPPOperatorUsing				sUsing;
	size							i;
	bool							bFound;

	bFound = false;
	for (pcParent = pcNode ? pcNode->mpcParent : NULL; pcParent && !bFound; pcNode = pcParent, pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() != CPPS_CompoundStatement)
		{
			continue;
		}
		pcBlock = (CCPPSyntaxCompoundStatement*)pcParent;
		for (i = 0; (i < pcBlock->macpStatements.NumElements()) && (pcBlock->macpStatements.GetPtr(i) != pcNode); i++)
		{
			pcDeclaration = (pcBlock->macpStatements.GetPtr(i)->GetKind() == CPPS_DeclarationStatement) ? ((CCPPSyntaxDeclarationStatement*)pcBlock->macpStatements.GetPtr(i))->mpcDeclaration : NULL;
			if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_UsingDirective))
			{
				pcSymbol = ((CCPPSyntaxUsingDirective*)pcDeclaration)->mpcName->mpcSymbol;
				if (pcSymbol && pcSymbol->mpcMembers)
				{
					pcSymbol->mpcMembers->AddNamespace(papcNominated);
				}
			}
			else if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_UsingDeclaration) && GetOperatorUsing((CCPPSyntaxUsingDeclaration*)pcDeclaration, &sUsing) && (sUsing.lliName == lliName))
			{
				AddOperatorNamespace(lliName, sUsing.pcFrom, pcNamespaces);
				bFound = true;
			}
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Unqualified lookup of an operator from pcNode: outwards through its blocks
// and the namespaces around it, to the first that has it, which hides the
// others (CCPPScope::GatherUnqualified, for a name with no symbol).  What a
// using-directive nominates counts as in the nearest namespace enclosing
// both.  [over.match.oper] 3, [basic.lookup.unqual] 1, [namespace.udir] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddOperatorNamespaces(int64 lliName, CCPPSyntax* pcNode, CCPPOverloadScopes* pcNamespaces)
{
	CArrayScopes	apcNominated;
	CCPPScope*		pcScope;
	CCPPScope*		pcNominated;
	size			i;
	bool			bFound;

	apcNominated.Init();
	bFound = AddBlockOperators(lliName, pcNode, &apcNominated, pcNamespaces);
	for (pcScope = CurrentLookupScope(); pcScope && !bFound; pcScope = pcScope->mpcParent)
	{
		pcScope->AddNominated(&apcNominated);
		if (pcScope->meKind != CPPSC_Namespace)
		{
			continue;
		}
		AddOperatorNamespace(lliName, pcScope->GetNamespace(), pcNamespaces);
		bFound = HidesOperator(lliName, pcScope->GetNamespace(), pcNode);
		for (i = 0; i < apcNominated.NumElements(); i++)
		{
			pcNominated = apcNominated.GetPtr(i);
			if (pcScope->Encloses(pcNominated))
			{
				AddOperatorNamespace(lliName, pcNominated->GetNamespace(), pcNamespaces);
				bFound |= HidesOperator(lliName, pcNominated->GetNamespace(), pcNode);
			}
		}
	}
	apcNominated.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Qualified lookup of an operator in the namespace pcScope: whether it or an
// inline namespace of it has the operator, or else a namespace its
// using-directives nominate (CCPPScope::GatherQualified, for a name with no
// symbol).  [namespace.qual] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::AddQualifiedOperators(int64 lliName, CCPPScope* pcScope, CCPPSyntax* pcNode, CCPPOverloadScopes* pcNamespaces, int iDepth)
{
	CCPPScope*	pcNamespace;
	CCPPScope*	pcUsing;
	size		i;
	bool		bFound;

	if (iDepth > CPP65_MAX_ASSOCIATED_DEPTH)
	{
		return false;
	}
	pcNamespace = pcScope->GetNamespace();
	if (pcNamespace)
	{
		mpcUnit->DeclareNamed(pcNamespace, lliName);
	}
	bFound = HidesOperator(lliName, pcNamespace, pcNode);
	if (bFound)
	{
		AddOperatorNamespace(lliName, pcNamespace, pcNamespaces);
	}
	for (i = 0; i < pcScope->mapcUsings.NumElements(); i++)
	{
		pcUsing = pcScope->mapcUsings.GetPtr(i);
		if (pcScope->IsInlineSet(pcUsing))
		{
			bFound |= AddQualifiedOperators(lliName, pcUsing, pcNode, pcNamespaces, iDepth + 1);
		}
	}
	if (bFound)
	{
		return true;
	}
	for (i = 0; i < pcScope->mapcUsings.NumElements(); i++)
	{
		bFound |= AddQualifiedOperators(lliName, pcScope->mapcUsings.GetPtr(i), pcNode, pcNamespaces, iDepth + 1);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces the functions an operator's name, pcName, finds are in: the
// one that qualifies it, or those a lookup from where it is finds, but for a
// member function's, whose class has the operator and hides them.
// [basic.lookup.qual] 1, [basic.lookup.unqual] 8
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddNamedOperators(CCPPSyntaxName* pcName, int64 lliName, CCPPOverloadScopes* pcNamespaces)
{
	CCPPClass*	pcClass;

	if (pcName->mbGlobal || pcName->GetQualifier())
	{
		if (pcName->mpcLookup && (pcName->mpcLookup->meKind == CPPSC_Namespace))
		{
			AddQualifiedOperators(lliName, pcName->mpcLookup, pcName, pcNamespaces, 0);
		}
		return;
	}
	pcClass = mpcUnit->GetClosures()->MemberClass();
	if (!pcClass || !mpcUnit->GetNames()->HasMember(pcClass, lliName))
	{
		AddOperatorNamespaces(lliName, pcName, pcNamespaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether T::Name or B<T*>::Name, a name only the instance says the meaning
// of, is one of the class's member functions.  [temp.res] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::NamesMemberFunction(CCPPSyntaxName* pcName)
{
	CArrayCPPTemplates	apcTemplates;
	CCPPClass*			pcClass;
	int64				lliName;
	bool				bFound;

	if (pcName->mpcSymbol || !pcName->IsQualifiedByClass() || (pcName->GetLast()->meKind != CPPNC_Identifier))
	{
		return false;
	}
	lliName = mpcUnit->GetFunctionName(pcName);
	pcClass = (lliName != -1) ? mpcUnit->GetNames()->QualifyingClass(pcName, pcName) : NULL;
	if (!pcClass || pcClass->IsBeingMade())
	{
		return false;
	}
	mpcDiagnostics->BeginQuiet();
	bFound = mpcUnit->GetClasses()->CompleteClass(pcClass, pcName) && mpcUnit->GetNames()->HasMember(pcClass, lliName);
	mpcDiagnostics->EndQuiet();
	if (!bFound)
	{
		apcTemplates.Init();
		GetMemberTemplates(pcClass, lliName, &apcTemplates);
		bFound = apcTemplates.NumElements() > 0;
		apcTemplates.Kill();
	}
	return bFound;
}



//////////////////////////////////////////////////////////////////////////
//
// Whether the name is an operator function's or a literal operator's, which
// has no symbol, and finds one: a member of the class that qualifies it or
// whose member function it is in, or a function or function template of a
// namespace.  [over.oper] 1, [over.literal] 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::NamesOperator(CCPPSyntaxName* pcName)
{
	CCPPOverloadScopes		apcNamespaces;
	CCPPClass*				pcClass;
	int64					lliName;
	size					i;
	bool					bFound;

	if (pcName->mpcSymbol || ((pcName->GetLast()->meKind != CPPNC_Operator) && (pcName->GetLast()->meKind != CPPNC_Literal)))
	{
		return false;
	}
	lliName = mpcUnit->GetFunctionName(pcName);
	if (lliName == -1)
	{
		return false;
	}
	if (pcName->IsQualifiedByClass())
	{
		mpcDiagnostics->BeginQuiet();
		pcClass = mpcUnit->GetNames()->NameQualifierClass(pcName, pcName);
		mpcDiagnostics->EndQuiet();
	}
	else
	{
		pcClass = pcName->IsQualified() ? NULL : mpcUnit->GetClosures()->MemberClass();
	}
	if (pcClass && mpcUnit->GetNames()->HasMember(pcClass, lliName))
	{
		return true;
	}
	if (pcClass && (lliName == CPP_OPERATOR_NAME(CT_Assignment)))
	{
		//Every class has one, the compiler's if it declares none.  [class.copy] 18
		return true;
	}
	if (pcName->IsQualifiedByClass())
	{
		return false;
	}
	bFound = false;
	apcNamespaces.Init();
	AddNamedOperators(pcName, lliName, &apcNamespaces);
	for (i = 0; !bFound && (i < apcNamespaces.NumElements()); i++)
	{
		bFound = HidesOperator(lliName, apcNamespaces.GetPtr(i), pcName);
	}
	apcNamespaces.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The operator function (not a member) for the arguments: the best of those
// declared and the instance of a function template of that name (only an
// instance, for papcExplicit's template arguments).  Those a lookup from pcNode finds
// (AddOperatorNamespaces), and those of the namespaces the arguments are
// associated with.  A call by the operator's name, pcName, finds what the
// name does (AddNamedOperators), and those of the arguments' only as any
// name's call does.  NULL, quietly, if none matches.  [over.match.oper] 3,
// [over.oper] 4, [lex.ext] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindFreeOperator(int64 lliName, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPSyntaxName* pcName)
{
	CCPPFunction*					pcFunction;
	CCPPFunction*					pcInstance;
	CCPPOverloadScopes				apcNamespaces;
	CCPPOverloadScopes				apcAssociated;
	size							i;
	bool							bDeclared;
	bool							bAmbiguous;
	bool							bInstance;

	mpcUnit->GetStatistics()->Count(CPPCC_FindFreeOperator);
	mpcDiagnostics->BeginSilent();
	apcNamespaces.Init();
	apcAssociated.Init();
	bInstance = mpcUnit->GetContext()->GetBindings() != NULL;
	if (pcName)
	{
		AddNamedOperators(pcName, lliName, &apcNamespaces);
	}
	else
	{
		AddOperatorNamespaces(lliName, pcNode, &apcNamespaces);
	}
	if (bInstance)
	{
		LimitToUse(pcNode, &apcNamespaces);
	}
	if (!pcName || UsesArgumentLookup(pcName))
	{
		AddArgumentNamespaces(papcArguments, &apcAssociated);
		NormaliseNamespaces(&apcAssociated);
		DeclareNamed(lliName, &apcAssociated);
	}
	bDeclared = false;
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (!pcFunction->mpcClass && !pcFunction->mpcTemplate)
		{
			bDeclared = true;
		}
	}
	pcFunction = NULL;
	for (i = 0; i < apcAssociated.NumElements(); i++)
	{
		AddOperatorNamespace(lliName, apcAssociated.GetPtr(i), &apcNamespaces);
	}
	apcNamespaces.AddClassesOf(&apcAssociated);
	if (!bInstance)
	{
		LimitToUse(pcNode, &apcNamespaces);
	}
	apcAssociated.Kill();
	pcInstance = OperatorInstance(lliName, &apcNamespaces, papcExplicit, papcArguments, pcNode, &bAmbiguous);
	if (papcExplicit)
	{
		pcFunction = bAmbiguous ? NULL : pcInstance;
	}
	else if (bDeclared || pcInstance)
	{
		pcFunction = UnambiguousInstance(FindFunction(NULL, lliName, CPPFK_Function, papcArguments, false, pcNode, CPPCO_None, &apcNamespaces, pcInstance), pcInstance, bAmbiguous, pcNode);
	}
	apcNamespaces.Kill();
	mpcDiagnostics->EndSilent();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance the arguments deduce, or papcExplicit's template arguments
// make, of an operator's function template declared in the namespaces: of
// several the one that takes the arguments best (*pbAmbiguous if two do).
// NULL, quietly, if there is none.  [over.match.oper] 3, [temp.func.order] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::OperatorInstance(int64 lliName, CCPPOverloadScopes* pcNamespaces, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous)
{
	CArrayCPPTemplates			apcCandidates;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPTemplate*				pcTemplate;
	size						uiArguments;
	size						i;

	uiArguments = papcArguments ? papcArguments->NumElements() : 0;
	apcCandidates.Init();
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (!pcTemplate->mbHidden && IsOperatorTemplate(pcTemplate, lliName) && (pcTemplate->FunctionDeclarator()->GetName()->macpComponents.NumElements() == 1) &&
			pcNamespaces->Takes(pcTemplate->mpcNamespace, TemplateToken(pcTemplate)))
		{
			pcSuffix = pcTemplate->FunctionDeclarator()->GetFunctionSuffix();
			if (pcSuffix && pcSuffix->TakesArgumentCount(uiArguments))
			{
				apcCandidates.Add(pcTemplate);
			}
		}
	}
	AddFriendTemplates(lliName, uiArguments, pcNamespaces, &apcCandidates);
	pcTemplate = BestTemplate(&apcCandidates, CPPCO_None, papcExplicit, papcArguments, pcNode, pbAmbiguous);
	apcCandidates.Kill();
	return pcTemplate ? mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, papcArguments, pcNode) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The error for a call no function of the name matches: the arguments' types
// and, when there is only one function of the name, its parameters'.  An
// unsigned short* passed for an unsigned long* (a 16 bit size where a 32 bit
// lsize is wanted) says so.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::NoFunctionMatches(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type** apsArguments, size uiArguments, CCPPSyntax* pcNode)
{
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcOnly;
	CChars				szMessage;
	size				i;
	size				uiCandidates;

	pcOnly = NULL;
	uiCandidates = 0;
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if ((pcFunction->meKind == eKind) && !pcFunction->mpcTemplate && IsOverloadOf(pcClass, pcFunction, lliName))
		{
			pcOnly = pcFunction;
			uiCandidates++;
		}
	}

	szMessage.Init("No function matches the arguments (");
	for (i = 0; i < uiArguments; i++)
	{
		if (i != 0)
		{
			szMessage.Append(", ");
		}
		if (apsArguments[i])
		{
			apsArguments[i]->Append(&szMessage);
		}
		else
		{
			szMessage.Append("overloaded function");
		}
	}
	szMessage.Append(")");
	if (uiCandidates == 1)
	{
		szMessage.Append(": it takes (");
		for (i = 0; i < pcOnly->mapsParameters.NumElements(); i++)
		{
			if (i != 0)
			{
				szMessage.Append(", ");
			}
			pcOnly->mapsParameters.GetPtr(i)->Append(&szMessage);
		}
		szMessage.Append(pcOnly->mbVariadic ? ", ...)" : ")");
	}
	mpcDiagnostics->ErrorOnce(pcNode, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The best of the candidates: the one whose every argument converts at least as well as
// for any other, and one better (CompareCandidates).  It is found by comparing each with the best
// so far, then checked to be better than every other: *pbAmbiguous if it is not.  NULL
// if there are no candidates.  [over.match.best]
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::ChooseFunction(CCPPCandidates* pcCandidates, CArraySyntax* papcArguments, ECPPCalledObject eObject, bool* pbAmbiguous)
{
	size	uiBest;
	size	i;

	*pbAmbiguous = false;
	if (pcCandidates->NumElements() == 0)
	{
		return NULL;
	}
	uiBest = 0;
	for (i = 1; i < pcCandidates->NumElements(); i++)
	{
		if (CompareCandidates(pcCandidates, i, uiBest, papcArguments, eObject) > 0)
		{
			uiBest = i;
		}
	}
	for (i = 0; i < pcCandidates->NumElements(); i++)
	{
		if (i == uiBest)
		{
			continue;
		}
		if (CompareCandidates(pcCandidates, uiBest, i, papcArguments, eObject) <= 0)
		{
			*pbAmbiguous = true;
		}
	}
	return pcCandidates->GetFunction(uiBest);
}


//////////////////////////////////////////////////////////////////////////
//
// Overload resolution: of the functions of the name (in the class, then its bases if
// bBases) that take the number of arguments (default arguments make the rest), the
// one whose every argument converts at least as well as for any other, and one
// better (see ConversionRank).  A template's instances aren't among them, but
// for the one the call's arguments deduced (pcInstance, of pcClass or the base it
// is a member of), which is chosen when it is better than each declared one.
// Returns NULL with an error if no one is best, or none matches functions of the
// name; NULL without an error if there are none.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindFunction(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, CArraySyntax* papcArguments, bool bBases, CCPPSyntax* pcNode, ECPPCalledObject eObject, CCPPOverloadScopes* pcNamespaces, CCPPFunction* pcInstance)
{
	CCPPCandidates		cCandidates;
	CCPPFunction*		pcFunction;
	CCPPFunction*		pcBest;
	SCPP65Type*			apsArguments[32];
	size				uiArguments;
	size				uiLooked;
	size				i;
	int64				lliResolved;
	char				cResolved;
	bool				bAmbiguous;
	bool				bFound;
	bool				bQualifiedObject;
	bool				bConverting;
	CCPPSymbol*			pcBlock;
	CArraySyntax		apcDefaults;
	CArrayCPPFunctions	apcAssignments;
	CArrayCPPClasses	apcBases;
	bool				bTakes;

	//Asked of this search only (FindConstructor, FindNamedFunction), not of those made to rank its candidates.
	bConverting = mbConverting && (eKind == CPPFK_Constructor);
	mbConverting = false;
	pcBlock = mpcBlock;
	mpcBlock = NULL;
	mpcUnit->GetStatistics()->Count(CPPCC_FindFunction);
	lliResolved = (int64)(size)pcNode + lliName * 31;
	if (mcResolved.Get(lliResolved))
	{
		mpcUnit->GetStatistics()->Count(CPPCC_FindFunctionAgain);
	}
	else
	{
		cResolved = 1;
		mcResolved.Put(lliResolved, &cResolved);
	}
	if (pcClass && !mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode))
	{
		return NULL;
	}
	uiArguments = papcArguments ? papcArguments->NumElements() : 0;
	if (uiArguments > 32)
	{
		mpcDiagnostics->Error(pcNode, "Too many arguments");
		return NULL;
	}
	for (i = 0; i < uiArguments; i++)
	{
		//An overloaded function's name and a list in braces have no type of their own (NULL): RankArguments
		//matches the name to a parameter that points to one of its overloads, and the list to what it can make.
		apsArguments[i] = mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i));
		if (!apsArguments[i] && !mpcUnit->GetBinder()->FunctionNameOf(papcArguments->GetPtr(i)) && (papcArguments->GetPtr(i)->GetKind() != CPPS_InitializerList))
		{
			//Its errors.
			mpcUnit->GetTypeChecker()->Value(papcArguments->GetPtr(i));
			return NULL;
		}
	}

	//The candidates: the functions of the name that the call can see, that take its arguments.
	cCandidates.Init(uiArguments);
	uiLooked = 0;
	bQualifiedObject = false;
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if ((pcFunction->meKind != eKind) || pcFunction->mpcTemplate || !IsOverloadOf(pcClass, pcFunction, lliName) || (pcNamespaces && !TakesFunction(pcNamespaces, pcFunction)))
		{
			continue;
		}
		if ((pcFunction->mbCLinkage && IsCandidate(&cCandidates, pcFunction)) || (bConverting && pcFunction->mbExplicit))
		{
			continue;
		}
		apcDefaults.Init();
		if (pcBlock && !mpcUnit->GetFunctionDeclarer()->BlockDefaults(pcBlock, mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction), pcNode, &apcDefaults))
		{
			apcDefaults.Kill();
			continue;
		}
		uiLooked++;
		bTakes = (pcFunction->TakesObject(eObject) || pcFunction->TakesObject(CPPCalledUnqualified(eObject))) && RankArguments(pcFunction, apsArguments, papcArguments, cCandidates.NextRanks(), pcBlock ? &apcDefaults : NULL);
		apcDefaults.Kill();
		if (bTakes && pcFunction->TakesObject(eObject))
		{
			cCandidates.Add(pcFunction, NULL);
		}
		else if (bTakes)
		{
			//It would take the arguments, but not an object that is const or volatile.
			bQualifiedObject = true;
		}
	}
	if (pcClass && (lliName == CPP_OPERATOR_NAME(CT_Assignment)) && (eKind == CPPFK_Function))
	{
		//Every class has an operator=, the compiler's where it declares none that copies or moves.
		apcAssignments.Init();
		GetImplicitAssignments(pcClass, &apcAssignments);
		for (i = 0; i < apcAssignments.NumElements(); i++)
		{
			uiLooked++;
			if (apcAssignments.GetPtr(i)->TakesObject(eObject) && RankArguments(apcAssignments.GetPtr(i), apsArguments, papcArguments, cCandidates.NextRanks()))
			{
				cCandidates.Add(apcAssignments.GetPtr(i), NULL);
			}
		}
		apcAssignments.Kill();
	}
	if (pcInstance && IsOverloadOf(pcClass, pcInstance, lliName) && !(bConverting && pcInstance->mbExplicit))
	{
		uiLooked++;
		if (pcInstance->TakesObject(eObject) && RankArguments(pcInstance, apsArguments, papcArguments, cCandidates.NextRanks()))
		{
			cCandidates.Add(pcInstance, NULL);
		}
	}
	bFound = uiLooked > 0;
	mpcUnit->GetStatistics()->Count(CPPCC_Candidates, uiLooked);
	mpcUnit->GetStatistics()->Count(CPPCC_CandidatesViable, cCandidates.NumElements());
	mbFunctionTakes = cCandidates.NumElements() > 0;
	pcBest = ChooseFunction(&cCandidates, papcArguments, eObject, &bAmbiguous);
	cCandidates.Kill();

	if (pcBest && !bAmbiguous)
	{
		if (pcBest->mpsReturn == &mpcUnit->GetTypes()->msUndeduced)
		{
			mpcDiagnostics->Error(pcNode, "The function is declared auto and what it returns isn't known until it is defined");
			return NULL;
		}
		if (pcBest->mbDeleted && !pcBest->IsImplicitAssignment())
		{
			//It was the best match, and so the call is wrong: that is what deleting it is for.  [dcl.fct.def.delete]
			//(Why the compiler's own operator= is deleted is said where it assigns.)
			mpcDiagnostics->ErrorOnce(pcNode, "The function chosen is deleted");
			return NULL;
		}
		return pcBest;
	}
	if (bAmbiguous)
	{
		mpcDiagnostics->ErrorOnce(pcNode, "The call is ambiguous");
		return NULL;
	}
	if (bFound && bQualifiedObject)
	{
		mpcDiagnostics->Error(pcNode, CPPCalledConst(eObject) ? "The object is const and the function that takes these arguments isn't a const member function" : "The object is volatile and the function that takes these arguments isn't a volatile member function");
		return NULL;
	}
	if (bFound)
	{
		NoFunctionMatches(pcClass, lliName, eKind, apsArguments, uiArguments, pcNode);
		return NULL;
	}
	pcFunction = NULL;
	if (bBases && pcClass)
	{
		apcBases.Init();
		pcClass->GetNamingBases(lliName, &apcBases);
		for (i = 0; !pcFunction && (i < apcBases.NumElements()); i++)
		{
			pcFunction = FindFunction(apcBases.GetPtr(i), lliName, eKind, papcArguments, true, pcNode, eObject, NULL, pcInstance);
		}
		apcBases.Kill();
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// True if a function of C linkage is a candidate already, declared in
// another namespace: extern "C" functions of a name with the same
// parameters are one function, so finding it twice isn't ambiguous.
// [dcl.link] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsCandidate(CCPPCandidates* pcCandidates, CCPPFunction* pcFunction)
{
	CCPPFunction*	pcOther;
	size			i;

	for (i = 0; i < pcCandidates->NumElements(); i++)
	{
		pcOther = pcCandidates->GetFunction(i);
		if (!pcOther || !pcOther->mbCLinkage || (pcOther->mapsParameters.NumElements() != pcFunction->mapsParameters.NumElements()))
		{
			continue;
		}
		if (pcOther->TakesParameters(&pcFunction->mapsParameters))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The token a function is first declared at, as a using-declaration's
// overloads are those declared before it (CCPPOverloadScopes::Takes), or -1
// if it isn't in this unit's tree (an import's).
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::DeclarationToken(CCPPFunction* pcFunction)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = pcFunction->mpcVisibleDeclarator ? pcFunction->mpcVisibleDeclarator : pcFunction->mpcDeclarator;
	return (pcDeclarator && (pcDeclarator->mpcTree == mpcUnit->GetTree())) ? pcDeclarator->miFirstToken : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The token a function template is first declared at, or -1 if it isn't in
// this unit's tree.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::TemplateToken(CCPPTemplate* pcTemplate)
{
	CCPPSyntax*	pcDeclaration;

	pcDeclaration = (pcTemplate->mpcSymbol && pcTemplate->mpcSymbol->mpcDeclaration) ? pcTemplate->mpcSymbol->mpcDeclaration : pcTemplate->FunctionDeclarator();
	return (pcDeclaration && (pcDeclaration->mpcTree == mpcUnit->GetTree())) ? pcDeclaration->miFirstToken : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves of the namespaces' functions those pcUse finds: declared before it,
// however much later it is worked out (a member function's body, a default
// argument), or a friend in the class it is in, which is complete in them.
// [basic.lookup.unqual] 1, 8, [class.mem] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::LimitToUse(CCPPSyntax* pcUse, CCPPOverloadScopes* pcNamespaces)
{
	CCPPSyntax*	pcParent;
	CCPPSyntax*	pcClass;

	if (!pcUse || (pcUse->mpcTree != mpcUnit->GetTree()) || (pcUse->miFirstToken < 0))
	{
		return;
	}
	pcClass = NULL;
	for (pcParent = pcUse->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_ClassSpecifier)
		{
			pcClass = pcParent;
		}
	}
	pcNamespaces->LimitTo(pcUse->miFirstToken, pcClass ? pcClass->miFirstToken : -1, pcClass ? pcClass->miLastToken : -1);
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces as functions have them: NULL for the global one, as an
// operator's name's are already.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::NormaliseNamespaces(CCPPOverloadScopes* pcNamespaces)
{
	size	i;

	for (i = 0; i < pcNamespaces->NumElements(); i++)
	{
		if (pcNamespaces->GetPtr(i))
		{
			pcNamespaces->SetPtr(i, pcNamespaces->GetPtr(i)->GetNamespace());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces (as the scopes they are) a name's function can be in
// (CCPPScope::GatherOverloadScopes, and for an operator's name
// AddNamedOperators).
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetOverloadNamespaces(CCPPSyntaxName* pcName, int64 lliName, CCPPOverloadScopes* pcNamespaces)
{
	if (!pcName->mpcSymbol && ((pcName->GetLast()->meKind == CPPNC_Operator) || (pcName->GetLast()->meKind == CPPNC_Literal)))
	{
		AddNamedOperators(pcName, lliName, pcNamespaces);
		return;
	}
	if (pcName->mpcLookup)
	{
		pcName->mpcLookup->GatherOverloadScopes(lliName, pcName->mbGlobal || (pcName->GetQualifier() != NULL), pcNamespaces);
	}
	if ((pcNamespaces->NumElements() == 0) && pcName->mpcSymbol)
	{
		pcNamespaces->Add(pcName->mpcSymbol->mpcScope->GetEnclosingNamespace());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the namespace pcScope is in, with the namespaces an inline one is in
// and the inline namespaces directly in it.  [basic.lookup.argdep] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddNamespaceOf(CCPPScope* pcScope, CCPPOverloadScopes* pcNamespaces)
{
	CCPPScope*	pcNamespace;
	CCPPScope*	pcInline;
	size		i;

	pcNamespace = pcScope->GetEnclosingNamespace();
	pcNamespaces->Add(pcNamespace);
	for (i = 0; i < pcNamespace->mapcUsings.NumElements(); i++)
	{
		pcInline = pcNamespace->mapcUsings.GetPtr(i);
		if (pcInline->mbInline && (pcInline->mpcParent == pcNamespace))
		{
			pcNamespaces->Add(pcInline);
		}
	}
	for (; pcNamespace->mbInline; pcNamespace = pcNamespace->mpcParent)
	{
		pcNamespaces->Add(pcNamespace->mpcParent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call that looks in pcNamespaces finds a function that is no
// class's: its namespace is one of them, and declares it before the call,
// or a class associated with an argument declares it a friend.  (In a
// block that declares the name, that declaration is what is found.)
// [namespace.memdef] 3, [basic.lookup.argdep] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::TakesFunction(CCPPOverloadScopes* pcNamespaces, CCPPFunction* pcFunction)
{
	size	i;

	if ((mpcBlock || !pcFunction->IsHidden()) && pcNamespaces->Takes(pcFunction->mpcNamespace, DeclarationToken(pcFunction)))
	{
		return true;
	}
	for (i = 0; i < pcFunction->mapcFriendOf.NumElements(); i++)
	{
		if (pcNamespaces->HasClass(pcFunction->mapcFriendOf.GetPtr(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a class associated with an argument.  A class template's instance
// with friends is laid out, which declares them: a reference to it needs it
// for nothing else.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddAssociatedClass(CCPPClass* pcClass, CCPPOverloadScopes* pcNamespaces)
{
	pcNamespaces->AddClass(pcClass);
	if ((pcClass->meState == CPPCS_Declared) && pcClass->mpcSpecifier && CCPPClasses::Befriends(pcClass->mpcSpecifier))
	{
		mpcUnit->GetClasses()->CompleteClass(pcClass, pcClass->mpcSpecifier);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the class that a class or an enum declared in pcScope is a member
// of, if it is one: pcEnclosing where each instance has its own.
// [basic.lookup.argdep] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddClassAround(CCPPScope* pcScope, CCPPClass* pcEnclosing, CCPPOverloadScopes* pcNamespaces)
{
	CCPPSymbol*	pcOwner;
	CCPPClass*	pcClass;

	pcOwner = (pcScope && (pcScope->meKind == CPPSC_Class)) ? pcScope->mpcOwner : NULL;
	pcClass = pcEnclosing;
	if (!pcClass && pcOwner && (pcOwner->meKind == CPPSK_Class) && pcOwner->mpcDeclaration)
	{
		pcClass = mpcUnit->GetClasses()->GetClass(pcOwner, pcOwner->mpcDeclaration);
	}
	if (pcClass)
	{
		AddAssociatedClass(pcClass, pcNamespaces);
	}
}



//////////////////////////////////////////////////////////////////////////
//
// Adds the namespaces associated with a type: a class's, its bases' and its
// template arguments', an enum's, and those of what a pointer, reference, array
// or function type is made from.  [basic.lookup.argdep] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddAssociatedNamespaces(SCPP65Type* psType, CCPPOverloadScopes* pcNamespaces, int iDepth)
{
	CCPPClass*		pcClass;
	SCPPBinding*	psBinding;
	size			i;
	size			j;

	if (!psType || (iDepth > CPP65_MAX_ASSOCIATED_DEPTH))
	{
		return;
	}
	switch (psType->eKind)
	{
	case CPP65TK_Class:
		pcClass = psType->pcClass;
		if (pcClass->mpcSymbol)
		{
			AddNamespaceOf(pcClass->mpcSymbol->mpcScope, pcNamespaces);
		}
		AddAssociatedClass(pcClass, pcNamespaces);
		AddClassAround(pcClass->mpcSymbol ? pcClass->mpcSymbol->mpcScope : NULL, pcClass->mpcEnclosing, pcNamespaces);
		for (i = 0; i < pcClass->macBases.NumElements(); i++)
		{
			AddAssociatedNamespaces(pcClass->macBases.Get(i)->pcClass->mpsType, pcNamespaces, iDepth + 1);
		}
		for (i = 0; pcClass->mpcBindings && (i < pcClass->mpcBindings->macBindings.NumElements()); i++)
		{
			psBinding = pcClass->mpcBindings->macBindings.Get(i);
			AddAssociatedNamespaces(psBinding->psType, pcNamespaces, iDepth + 1);
			for (j = 0; psBinding->papsPack && (j < psBinding->papsPack->NumElements()); j++)
			{
				AddAssociatedNamespaces(psBinding->papsPack->GetPtr(j), pcNamespaces, iDepth + 1);
			}
		}
		break;
	case CPP65TK_Function:
		AddAssociatedNamespaces(psType->psBase, pcNamespaces, iDepth + 1);
		for (i = 0; psType->papsParameters && (i < psType->papsParameters->NumElements()); i++)
		{
			AddAssociatedNamespaces(psType->papsParameters->GetPtr(i), pcNamespaces, iDepth + 1);
		}
		break;
	case CPP65TK_MemberPointer:
		AddAssociatedNamespaces(psType->pcClass->mpsType, pcNamespaces, iDepth + 1);
		AddAssociatedNamespaces(psType->psBase, pcNamespaces, iDepth + 1);
		break;
	case CPP65TK_Pointer:
	case CPP65TK_Reference:
	case CPP65TK_Array:
		AddAssociatedNamespaces(psType->psBase, pcNamespaces, iDepth + 1);
		break;
	default:
		if (psType->pcEnum)
		{
			AddNamespaceOf(psType->pcEnum->mpcScope, pcNamespaces);
			AddClassAround(psType->pcEnum->mpcScope, psType->pcEnumClass, pcNamespaces);
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the namespaces associated with the types of a call's arguments, and
// for the name of a function those of its overloads' types.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddArgumentNamespaces(CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces)
{
	CCPPSyntax*	pcFunctionName;
	size		i;

	for (i = 0; papcArguments && (i < papcArguments->NumElements()); i++)
	{
		pcFunctionName = mpcUnit->GetBinder()->FunctionNameOf(papcArguments->GetPtr(i));
		if (pcFunctionName && (pcFunctionName->GetKind() == CPPS_IdExpression))
		{
			AddOverloadSetNamespaces(pcFunctionName->GetWrittenName(), pcNamespaces);
		}
		else
		{
			AddAssociatedNamespaces(mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i)), pcNamespaces, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces' functions called lliName that are in header declarations
// left unparsed are declared.  A name found where the call is written was
// looked up by the parser, which parsed them; only the arguments' types
// lead here.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::DeclareNamed(int64 lliName, CCPPOverloadScopes* pcNamespaces)
{
	size	i;

	for (i = 0; i < pcNamespaces->NumElements(); i++)
	{
		if (pcNamespaces->GetPtr(i))
		{
			mpcUnit->DeclareNamed(pcNamespaces->GetPtr(i), lliName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An argument that names a function (z(N::cb)) is associated with what its
// overloads' parameter and return types are.  [basic.lookup.argdep] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddOverloadSetNamespaces(CCPPSyntaxName* pcName, CCPPOverloadScopes* pcNamespaces)
{
	CCPPOverloadScopes	apcOverloads;
	CCPPFunction*		pcFunction;
	int64				lliName;
	size				i;

	lliName = mpcUnit->GetFunctionName(pcName);
	apcOverloads.Init();
	GetOverloadNamespaces(pcName, lliName, &apcOverloads);
	NormaliseNamespaces(&apcOverloads);
	LimitToUse(pcName, &apcOverloads);
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcClass || pcFunction->mpcTemplate || !TakesFunction(&apcOverloads, pcFunction))
		{
			continue;
		}
		AddAssociatedNamespaces(pcFunction->mpsReturn, pcNamespaces, 1);
		for (i = 0; i < pcFunction->mapsParameters.NumElements(); i++)
		{
			AddAssociatedNamespaces(pcFunction->mapsParameters.GetPtr(i), pcNamespaces, 1);
		}
	}
	apcOverloads.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The namespaces a call's function can be in: what the name finds, and for
// a name that isn't qualified the namespaces its arguments are associated with.
// They are the functions declared before the call (LimitToUse); in a
// template's instance, where the template is written, but those the
// arguments' namespaces have are any declared.  A function declared in a
// block (T Back(T);) is the namespace's function of the name, defined
// wherever.  [basic.lookup.argdep] 3, [temp.nondep] 1, [temp.dep.candidate] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetCallNamespaces(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces)
{
	bool	bLimited;
	bool	bInstance;

	bLimited = !(pcName->mpcSymbol && pcName->mpcSymbol->mpcScope && ((pcName->mpcSymbol->mpcScope->meKind == CPPSC_Block) || (pcName->mpcSymbol->mpcScope->meKind == CPPSC_Function)));
	bInstance = mpcUnit->GetContext()->GetBindings() != NULL;
	GetOverloadNamespaces(pcName, lliName, pcNamespaces);
	if (bLimited && bInstance)
	{
		LimitToUse(pcName, pcNamespaces);
	}
	if (UsesArgumentLookup(pcName))
	{
		AddArgumentNamespaces(papcArguments, pcNamespaces);
		DeclareNamed(lliName, pcNamespaces);
	}
	if (bLimited && !bInstance)
	{
		LimitToUse(pcName, pcNamespaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call of the name looks in its arguments' namespaces: a name
// neither qualified nor in parentheses, as (p)(s) isn't.
// [basic.lookup.argdep] 1, 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::UsesArgumentLookup(CCPPSyntaxName* pcName)
{
	CCPPSyntax*	pcId;

	pcId = pcName->mpcParent;
	return !pcName->mbGlobal && !pcName->GetQualifier() && !(pcId && pcId->mpcParent && (pcId->mpcParent->GetKind() == CPPS_ParenthesisedExpression));
}


//////////////////////////////////////////////////////////////////////////
//
// The function a call of a name that isn't a member's means.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindNamedFunction(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPFunction* pcInstance)
{
	CCPPOverloadScopes	apcNamespaces;
	CCPPFunction*		pcFunction;
	CCPPSymbol*			pcBlock;

	mpcUnit->GetStatistics()->Count(CPPCC_FindNamedFunction);
	//A function declared in a block hides the others of its name: only its declarations there are candidates (a
	//call doesn't look in the arguments' namespaces either).  [over.dcl] 2, [basic.lookup.argdep] 3
	pcBlock = mpcUnit->GetFunctionDeclarer()->BlockDeclarations(pcName, pcNode);
	apcNamespaces.Init();
	if (pcBlock)
	{
		GetOverloadNamespaces(pcName, lliName, &apcNamespaces);
		mpcBlock = pcBlock;
	}
	else
	{
		GetCallNamespaces(pcName, lliName, papcArguments, &apcNamespaces);
	}
	NormaliseNamespaces(&apcNamespaces);
	pcFunction = FindFunction(NULL, lliName, CPPFK_Function, papcArguments, false, pcNode, CPPCO_None, &apcNamespaces, pcInstance);
	mpcBlock = NULL;
	apcNamespaces.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The function a call of pcName chooses of those of the name and pcInstance
// (NULL for none), the instance its arguments deduced of the templates of
// the name, bAmbiguous if two of those are as good.  The instance is
// compared with each function argument by argument, as they are with each
// other, so one better for some and worse for others is ambiguous.  NULL,
// with an error, if none is best.  [over.match.best] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::ChooseWithInstance(CCPPSyntaxName* pcName, int64 lliName, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPFunction* pcInstance, bool bAmbiguous)
{
	return UnambiguousInstance(FindNamedFunction(pcName, lliName, papcArguments, pcNode, pcInstance), pcInstance, bAmbiguous, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The function or function template's instance a call of a name nothing
// declares where it is means: one only its arguments' namespaces have.  NULL
// if there is none.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindAssociatedFunction(CCPPSyntaxName* pcName, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments)
{
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcInstance;
	CCPPTemplate*	pcTemplate;
	size			uiErrors;
	bool			bAmbiguous;

	mpcUnit->GetStatistics()->Count(CPPCC_FindAssociatedFunction);
	if ((lliName == -1) || pcName->mbGlobal || pcName->GetQualifier() || (papcArguments->NumElements() == 0) || pcName->GetLast()->mbTemplateArguments)
	{
		//(In F<int>(c) the < is an operator, unless F is found without looking where c is from.  [temp.arg.explicit] 8)
		return NULL;
	}
	mpcDiagnostics->BeginSilentTrial();
	pcTemplate = GetCallTemplate(NULL, lliName, pcCall, papcArguments, NULL);
	bAmbiguous = mbAmbiguousTemplate;
	pcInstance = (pcTemplate && TemplateTakes(pcTemplate, NULL, papcArguments, pcCall, NULL)) ? mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, NULL, papcArguments, pcCall) : NULL;
	mpcDiagnostics->EndSilentTrial();
	uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
	pcFunction = ChooseWithInstance(pcName, lliName, papcArguments, pcCall, pcInstance, bAmbiguous);
	if (pcFunction || !pcTemplate || pcInstance || (mpcDiagnostics->GetErrors()->NumErrors() != uiErrors))
	{
		return pcFunction;
	}
	//Why the template doesn't take them.
	return mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, NULL, papcArguments, pcCall);
}


//////////////////////////////////////////////////////////////////////////
//
// The function a name's address is of: a static member of the class that
// qualifies it, or, for a name nothing qualifies, of the class of the
// function being written or of one that class is nested in, or a function
// it can name; and where pcNode is object.name, of the object's class.  The one
// of psTarget's type, else the only one; *pbOverloaded is set when the name has
// several and psTarget doesn't pick one.
// [basic.lookup.unqual] 7, 8, [basic.lookup.qual] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindAddressedFunction(CCPPSyntaxName* pcName, int64 lliName, SCPP65Type* psTarget, CCPPSyntax* pcNode, bool* pbOverloaded)
{
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcFound;
	CCPPClass*		pcClass;
	CArraySyntax*	papcExplicit;
	CCPPOverloadScopes	apcNamespaces;
	SCPPAddressed	sAddressed;
	bool			bQualified;
	bool			bAmbiguous;

	mpcUnit->GetStatistics()->Count(CPPCC_FindAddressedFunction);
	pcFound = NULL;
	*pbOverloaded = false;
	pcClass = NULL;
	bQualified = pcName && pcName->IsQualifiedByClass();
	if (pcNode && (pcNode->GetKind() == CPPS_MemberExpression))
	{
		pcClass = mpcUnit->GetBinder()->MemberLookupClass((CCPPSyntaxMemberExpression*)pcNode);
		bQualified = true;
	}
	else if (bQualified)
	{
		mpcDiagnostics->BeginQuiet();
		pcClass = mpcUnit->GetNames()->NameQualifierClass(pcName, pcNode);
		mpcDiagnostics->EndQuiet();
	}
	else if (!pcName || (!pcName->mbGlobal && (pcName->macpComponents.NumElements() == 1) && !mpcUnit->GetFunctionDeclarer()->BlockDeclarations(pcName, pcNode)))
	{
		//Not a function a block declares, which hides the class's of its name.  [basic.scope.hiding] 1
		pcClass = mpcUnit->GetClosures()->MemberClass();
		if (pcName && pcName->mpcSymbol && (pcName->mpcSymbol->meKind == CPPSK_Function) && !(pcClass && mpcUnit->GetNames()->HasMember(pcClass, lliName)))
		{
			//A static member function of a class the function's class is nested in.  [class.nest] 1
			pcClass = mpcUnit->GetNames()->MemberScopeClass(pcName->mpcSymbol);
		}
		else if (pcName && pcName->mpcSymbol && (pcName->mpcSymbol->meKind == CPPSK_FunctionTemplate) && !(pcClass && HasStaticFunction(pcClass, lliName)))
		{
			pcClass = mpcUnit->GetNames()->MemberScopeClass(pcName->mpcSymbol);
		}
	}
	if (pcClass && mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode))
	{
		pcFound = pcName ? FindAddressedMember(pcClass, pcName->GetLast(), psTarget, true, pcNode, NULL, pbOverloaded) : FindMemberFunction(pcClass, lliName, psTarget, true, NULL, pbOverloaded);
	}
	if (pcFound || bQualified || *pbOverloaded)
	{
		return pcFound;
	}

	papcExplicit = mpcUnit->GetInstantiator()->WrittenArguments(pcName ? pcName->GetLast() : NULL);
	apcNamespaces.Init();
	if (pcName)
	{
		GetOverloadNamespaces(pcName, lliName, &apcNamespaces);
		NormaliseNamespaces(&apcNamespaces);
		LimitToUse(pcName, &apcNamespaces);
	}
	memset(&sAddressed, 0, sizeof(SCPPAddressed));
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (!papcExplicit && !pcFunction->mpcClass && !pcFunction->mpcTemplate && (!pcName || TakesFunction(&apcNamespaces, pcFunction)))
		{
			AddAddressed(&sAddressed, pcFunction, psTarget);
		}
	}
	pcFound = sAddressed.pcFunction;
	*pbOverloaded = sAddressed.bSeveral;
	if (sAddressed.bOfType && sAddressed.bSeveral)
	{
		mpcDiagnostics->ErrorOnce(pcNode, "The function's address is ambiguous: functions of the type wanted are declared in more than one namespace");
		pcFound = NULL;
	}
	if (papcExplicit || (psTarget && psTarget->IsFunction() && !sAddressed.bOfType))
	{
		//No function of the type that isn't a template's: an instance of a function template of the name may be.
		pcFunction = AddressedInstance(pcName, lliName, psTarget, pcName ? &apcNamespaces : NULL, pcNode, &bAmbiguous);
		if (pcFunction || bAmbiguous)
		{
			pcFound = pcFunction;
			*pbOverloaded = bAmbiguous;
		}
	}
	apcNamespaces.Kill();
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The types an argument that is a function's name (f, &f or &Class::f) may
// have, one for each overload: what a function template's parameter is
// deduced from if one alone matches it.  None if a template's among them, or
// for any other argument.  [temp.deduct.call] 6
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetAddressedTypes(CCPPSyntax* pcArgument, CArrayCPP65Types* papsDest)
{
	CCPPSyntax*				pcId;
	CCPPSyntaxName*			pcName;
	CCPPClass*				pcClass;
	CCPPFunction*			pcFunction;
	CCPPOverloadScopes		apcNamespaces;
	CArrayCPPTemplates		apcTemplates;
	int64					lliName;

	pcId = mpcUnit->GetBinder()->FunctionNameOf(pcArgument);
	if (!pcId || pcId->GetWrittenName()->GetLast()->mbTemplateArguments)
	{
		return;
	}
	pcName = pcId->GetWrittenName();
	lliName = mpcUnit->GetFunctionName(pcName);
	if (pcId->GetKind() == CPPS_MemberExpression)
	{
		pcClass = mpcUnit->GetBinder()->MemberLookupClass((CCPPSyntaxMemberExpression*)pcId);
		if (pcClass)
		{
			GetMemberTypes(pcClass, lliName, false, papsDest);
		}
		return;
	}
	mpcDiagnostics->BeginQuiet();
	pcClass = pcName->IsQualifiedByClass() ? mpcUnit->GetNames()->NameQualifierClass(pcName, pcId) : (pcName->IsQualified() ? NULL : mpcUnit->GetClosures()->MemberClass());
	mpcDiagnostics->EndQuiet();
	if (pcClass && (GetMemberTypes(pcClass, lliName, pcName->IsQualifiedByClass() && CCPPSyntaxUnaryExpression::AddressOperand(pcArgument), papsDest) || pcName->IsQualifiedByClass()))
	{
		return;
	}

	apcNamespaces.Init();
	apcTemplates.Init();
	GetOverloadNamespaces(pcName, lliName, &apcNamespaces);
	NormaliseNamespaces(&apcNamespaces);
	LimitToUse(pcName, &apcNamespaces);
	GetAddressedTemplates(lliName, &apcNamespaces, &apcTemplates);
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction && (apcTemplates.NumElements() == 0); pcFunction = pcFunction->mpcNextOfName)
	{
		if (!pcFunction->mpcClass && !pcFunction->mpcTemplate && TakesFunction(&apcNamespaces, pcFunction))
		{
			papsDest->Add(mpcUnit->GetTypes()->Pointer(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction)));
		}
	}
	apcTemplates.Kill();
	apcNamespaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// GetAddressedTypes of the member functions of a class, or of its first base
// that has any: a static one's is a pointer to a function, and another's, which
// only &Class::f (bAddress) names, one to a member.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::GetMemberTypes(CCPPClass* pcClass, int64 lliName, bool bAddress, CArrayCPP65Types* papsDest)
{
	CArrayCPPTemplates	apcTemplates;
	CCPPFunction*		pcFunction;
	SCPP65Type*			psFunction;
	CArrayCPPClasses	apcBases;
	size				i;
	bool				bFound;

	apcTemplates.Init();
	GetMemberTemplates(pcClass, lliName, &apcTemplates);
	bFound = apcTemplates.NumElements() > 0;
	apcTemplates.Kill();
	if (bFound)
	{
		return true;
	}
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcClass && (pcFunction->meKind == CPPFK_Function) && !pcFunction->mpcTemplate && IsOverloadOf(pcClass, pcFunction, lliName))
		{
			bFound = true;
			psFunction = mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction);
			if (pcFunction->mbStatic || bAddress)
			{
				papsDest->Add(pcFunction->mbStatic ? mpcUnit->GetTypes()->Pointer(psFunction) : mpcUnit->GetTypes()->MemberPointer(pcFunction->mpcClass, psFunction));
			}
		}
	}
	apcBases.Init();
	pcClass->GetNamingBases(lliName, &apcBases);
	for (i = 0; !bFound && (i < apcBases.NumElements()); i++)
	{
		bFound = GetMemberTypes(apcBases.GetPtr(i), lliName, bAddress, papsDest);
	}
	apcBases.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The function templates of a name (in pcNamespaces, if given).
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetAddressedTemplates(int64 lliName, CCPPOverloadScopes* pcNamespaces, CArrayCPPTemplates* papcDest)
{
	CCPPTemplate*		pcTemplate;
	CCPPSyntaxName*		pcTemplateName;
	size				i;

	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (pcTemplate->mbMember || pcTemplate->mpcClass || pcTemplate->mbHidden || (pcTemplate->mpcPrimary != pcTemplate) || !pcTemplate->IsFunction())
		{
			continue;
		}
		pcTemplateName = pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->GetName() : NULL;
		if (!pcTemplateName || (mpcUnit->GetFunctionName(pcTemplateName->GetLast()) != lliName) || (pcNamespaces && !pcNamespaces->Takes(pcTemplate->mpcNamespace, TemplateToken(pcTemplate))))
		{
			continue;
		}
		papcDest->Add(pcTemplate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class, or a base, has a static member function of the name,
// or a template of one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::HasStaticFunction(CCPPClass* pcClass, int64 lliName)
{
	CArrayCPPTemplates	apcTemplates;
	CArrayCPPClasses	apcBases;
	size				i;
	bool				bFound;

	if (FindMemberFunction(pcClass, lliName, NULL, true, NULL, &bFound) || bFound)
	{
		return true;
	}
	apcTemplates.Init();
	GetMemberTemplates(pcClass, lliName, &apcTemplates);
	for (i = 0; !bFound && (i < apcTemplates.NumElements()); i++)
	{
		bFound = apcTemplates.GetPtr(i)->mbStatic;
	}
	apcTemplates.Kill();
	apcBases.Init();
	pcClass->GetNamingBases(lliName, &apcBases);
	for (i = 0; !bFound && (i < apcBases.NumElements()); i++)
	{
		bFound = HasStaticFunction(apcBases.GetPtr(i), lliName);
	}
	apcBases.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's own member function templates of a name, and those of its bases
// that its using-declarations name.  [namespace.udecl] 14
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetMemberTemplates(CCPPClass* pcClass, int64 lliName, CArrayCPPTemplates* papcDest)
{
	CCPPTemplate*	pcTemplate;
	SCPPUsing*		psUsing;
	size			i;

	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (pcTemplate->mbMemberTemplate && (pcTemplate->mpcClass == pcClass) && (pcTemplate->mlliName == lliName) && pcTemplate->mpcDeclarator->GetFunctionSuffix())
		{
			papcDest->Add(pcTemplate);
		}
	}
	for (i = 0; i < pcClass->macUsings.NumElements(); i++)
	{
		psUsing = pcClass->macUsings.Get(i);
		if (psUsing->lliName == lliName)
		{
			GetMemberTemplates(psUsing->pcDeclaring, lliName, papcDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a function template of the name (in pcNamespaces, if
// given) whose arguments the name has written or psTarget's function type
// deduces (InstanceOfType).
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::AddressedInstance(CCPPSyntaxName* pcName, int64 lliName, SCPP65Type* psTarget, CCPPOverloadScopes* pcNamespaces, CCPPSyntax* pcNode, bool* pbAmbiguous)
{
	CArrayCPPTemplates		apcTemplates;
	CCPPFunction*			pcInstance;

	apcTemplates.Init();
	GetAddressedTemplates(lliName, pcNamespaces, &apcTemplates);
	pcInstance = InstanceOfType(&apcTemplates, mpcUnit->GetInstantiator()->WrittenArguments(pcName ? pcName->GetLast() : NULL), psTarget, pcNode, pbAmbiguous);
	apcTemplates.Kill();
	return pcInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of the type psTarget that one of the templates of a name
// makes, with papcExplicit's arguments if any are written: the most
// specialised template's of those that make one.  With no type wanted, the
// one those arguments give, if only one template takes them.  *pbAmbiguous if two
// are as good.  NULL if none does.  [over.over] 2, 3, 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::InstanceOfType(CArrayCPPTemplates* papcTemplates, CArraySyntax* papcExplicit, SCPP65Type* psTarget, CCPPSyntax* pcNode, bool* pbAmbiguous)
{
	CArrayCPPTemplates	apcMaking;
	CCPPFunction*		pcInstance;
	size				i;

	*pbAmbiguous = false;
	if (!psTarget && !papcExplicit)
	{
		return NULL;
	}
	apcMaking.Init();
	for (i = 0; i < papcTemplates->NumElements(); i++)
	{
		if (mpcUnit->GetInstantiator()->InstantiateFunctionFor(papcTemplates->GetPtr(i), papcExplicit, psTarget, pcNode))
		{
			apcMaking.Add(papcTemplates->GetPtr(i));
		}
	}
	if (psTarget && (apcMaking.NumElements() > 1))
	{
		MostSpecialised(&apcMaking, psTarget->papsParameters ? psTarget->papsParameters->NumElements() : 0, pcNode);
	}
	*pbAmbiguous = apcMaking.NumElements() > 1;
	pcInstance = (apcMaking.NumElements() == 1) ? mpcUnit->GetInstantiator()->InstantiateFunctionFor(apcMaking.GetPtr(0), papcExplicit, psTarget, pcNode) : NULL;
	apcMaking.Kill();
	return pcInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// The assignments the compiler declares that are pcClass's overloads of
// operator=: its own copy and move, and those of each base a
// using-declaration in it names (using Base::operator=;).
// [class.copy] 18, 20, [over.ass] 1, [namespace.udecl] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetImplicitAssignments(CCPPClass* pcClass, CArrayCPPFunctions* papcDest)
{
	CCPPClass*		pcDeclaring;
	CCPPFunction*	pcFunction;
	size			i;
	int				j;

	for (i = 0; i <= pcClass->macUsings.NumElements(); i++)
	{
		pcDeclaring = pcClass;
		if (i > 0)
		{
			if (pcClass->macUsings.Get(i - 1)->lliName != CPP_OPERATOR_NAME(CT_Assignment))
			{
				continue;
			}
			pcDeclaring = pcClass->macUsings.Get(i - 1)->pcBase;
		}
		for (j = 0; j < 2; j++)
		{
			pcFunction = mpcUnit->GetClasses()->CompleteClass(pcDeclaring, NULL) ? mpcUnit->GetFunctionDeclarer()->ImplicitAssignment(pcDeclaring, j == 1) : NULL;
			if (pcFunction)
			{
				papcDest->Add(pcFunction);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The assignment the compiler declares for pcClass that has psTarget's type,
// or with no target the last there is; *puiAssignments is how many there
// are, of a copy and a move.  [class.copy] 18, 20
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindImplicitAssignment(CCPPClass* pcClass, SCPP65Type* psTarget, size* puiAssignments)
{
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcFound;
	int				i;

	pcFound = NULL;
	*puiAssignments = 0;
	for (i = 0; i < 2; i++)
	{
		pcFunction = mpcUnit->GetFunctionDeclarer()->ImplicitAssignment(pcClass, i == 1);
		if (pcFunction)
		{
			(*puiAssignments)++;
			pcFound = (!psTarget || psTarget->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction))) ? pcFunction : pcFound;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The static (bStatic) or non-static member function the address of
// Class::name is of, and the class it is in (*ppcClass, if wanted): as
// FindMemberFunction finds it, or an instance of one of the class's member
// templates of the name (or of its first base's that has any), which alone
// can have template arguments written.  An error if the name is a member of
// more than one of the class's bases.  [over.over] 1, 2,
// [class.member.lookup] 6
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindAddressedMember(CCPPClass* pcClass, CCPPSyntaxNameComponent* pcComponent, SCPP65Type* psTarget, bool bStatic, CCPPSyntax* pcNode, CCPPClass** ppcClass, bool* pbOverloaded)
{
	CArrayCPPTemplates	apcTemplates;
	CCPPFunction*		pcFound;
	CCPPFunction*		pcInstance;
	int64				lliName;
	size				uiAssignments;
	size				i;
	CArrayCPPClasses	apcBases;
	bool				bAmbiguous;

	lliName = mpcUnit->GetFunctionName(pcComponent);
	*pbOverloaded = false;
	if (mpcUnit->GetNames()->IsAmbiguousInBases(pcClass, lliName))
	{
		mpcDiagnostics->ErrorOnce(pcNode, "The name is a member of more than one of the class's bases");
		*pbOverloaded = true;
		return NULL;
	}
	uiAssignments = 0;
	if ((lliName == mpcUnit->GetOperatorName(CT_Assignment, false)) && !bStatic && !pcComponent->mbTemplateArguments && mpcUnit->GetClasses()->CompleteClass(pcClass, pcNode))
	{
		//Every class has one, the compiler's if it declares none, and it hides its bases'.
		pcFound = FindImplicitAssignment(pcClass, psTarget, &uiAssignments);
		if (pcFound && (psTarget || ((uiAssignments == 1) && !mpcUnit->GetNames()->HasOperator(pcClass, lliName, 1))))
		{
			if (ppcClass)
			{
				*ppcClass = pcClass;
			}
			return pcFound;
		}
		*pbOverloaded = !psTarget && (uiAssignments > 0);
		if (*pbOverloaded || ((uiAssignments > 0) && !mpcUnit->GetNames()->HasOperator(pcClass, lliName, 1)))
		{
			return NULL;
		}
	}
	pcFound = pcComponent->mbTemplateArguments ? NULL : FindMemberFunction(pcClass, lliName, psTarget, bStatic, ppcClass, pbOverloaded);
	if (pcFound && (uiAssignments > 0) && (pcFound->mpcClass != pcClass) && !pcClass->HasUsing(lliName))
	{
		pcFound = NULL;
	}
	if (pcFound && (!psTarget || psTarget->Equals(mpcUnit->GetFunctionDeclarer()->FunctionType(pcFound))))
	{
		return pcFound;
	}
	apcTemplates.Init();
	GetMemberTemplates(pcClass, lliName, &apcTemplates);
	pcInstance = InstanceOfType(&apcTemplates, mpcUnit->GetInstantiator()->WrittenArguments(pcComponent), psTarget, pcNode, &bAmbiguous);
	if ((pcInstance && (pcInstance->mbStatic == bStatic)) || bAmbiguous)
	{
		pcFound = pcInstance;
		*pbOverloaded = bAmbiguous;
		if (ppcClass)
		{
			*ppcClass = pcInstance ? pcInstance->mpcClass : pcClass;
		}
	}
	apcBases.Init();
	pcClass->GetNamingBases(lliName, &apcBases);
	for (i = 0; !pcFound && !*pbOverloaded && (apcTemplates.NumElements() == 0) && (i < apcBases.NumElements()); i++)
	{
		pcFound = FindAddressedMember(apcBases.GetPtr(i), pcComponent, psTarget, bStatic, pcNode, ppcClass, pbOverloaded);
	}
	apcBases.Kill();
	apcTemplates.Kill();
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the left operand's own operator function (pcMember, of pcClass or a
// base) and an operator function that is no class's (pcFree), the one an
// operator expression means: the one whose operands convert better, none
// worse; with them as good, the one that isn't a template's instance.  The
// left operand is the member function's object, bound to its this as T&
// (const T& adding const, a base's member a conversion).  1 for the member,
// -1 for the other, 0 if neither is better: the expression is ambiguous.
// [over.match.oper] 3, [over.match.funcs] 4, [over.match.best] 1
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareOperators(CCPPFunction* pcMember, CCPPClass* pcClass, CCPPFunction* pcFree, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, ECPPCalledObject eObject)
{
	CArraySyntax	apcFree;
	CArraySyntax	apcMember;
	SCPP65Type*		apsArguments[2];
	int				aiMember[2];
	int				aiFree[2];
	size			uiOperands;
	size			i;
	bool			bMember;
	bool			bFree;
	bool			bRanked;

	uiOperands = pcRight ? 2 : 1;
	apcFree.Init();
	apcFree.Add(pcLeft);
	apcMember.Init();
	if (pcRight)
	{
		apcFree.Add(pcRight);
		apcMember.Add(pcRight);
	}
	apsArguments[0] = mpcUnit->GetTypeChecker()->TypeOf(pcLeft);
	apsArguments[1] = pcRight ? mpcUnit->GetTypeChecker()->TypeOf(pcRight) : NULL;
	bRanked = RankArguments(pcFree, apsArguments, &apcFree, aiFree) && RankArguments(pcMember, &apsArguments[1], &apcMember, &aiMember[1]);
	apcMember.Kill();
	apcFree.Kill();
	if (!bRanked)
	{
		return 0;
	}
	if (pcMember->mpcClass != pcClass)
	{
		aiMember[0] = CPPCR_Conversion;
	}
	else
	{
		aiMember[0] = (pcMember->QualifiersAdded(eObject) > 0) ? CPPCR_Qualification : CPPCR_Exact;
	}
	bMember = false;
	bFree = false;
	for (i = 0; i < uiOperands; i++)
	{
		bMember |= aiMember[i] > aiFree[i];
		bFree |= aiFree[i] > aiMember[i];
	}
	if (bMember != bFree)
	{
		return bMember ? 1 : -1;
	}
	if (bMember)
	{
		return 0;
	}
	return (pcFree->mpcTemplate ? 1 : 0) - (pcMember->mpcTemplate ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How the operator function chosen for left op right (pcFunction: a member
// of pcClass or a base, or no class's when pcClass is NULL) compares with
// the built-in operator on the numbers the operands are or convert to,
// which the compiler looks at only when no operator function fits: 1 if the
// function is better, or there is no such built-in operator; 0 if neither
// is better, so C++14 finds the expression ambiguous; -1 if the built-in
// operator is better.  Only the arithmetic, bitwise, shift and comparison
// operators are looked at.  [over.match.oper] 3, [over.built] 12, 13, 17
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareWithBuiltin(ECppTokens eOperator, CCPPFunction* pcFunction, CCPPClass* pcClass, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, ECPPCalledObject eObject)
{
	CArraySyntax	apcArguments;
	SCPP65Type*		apsArguments[2];
	int				aiFunction[2];
	int				aiBuiltin[2];
	bool			bRanked;
	bool			bFunction;
	bool			bBuiltin;
	size			i;

	switch (eOperator)
	{
	case CT_Add:
	case CT_Subtract:
	case CT_Multiply:
	case CT_Divide:
	case CT_Modulus:
	case CT_BitwiseAnd:
	case CT_BitwiseOr:
	case CT_BitwiseXor:
	case CT_LeftShift:
	case CT_RightShift:
	case CT_LessThan:
	case CT_GreaterThan:
	case CT_LessThanEqualTo:
	case CT_GreaterThanEqualTo:
	case CT_EqualTo:
	case CT_NotEqualTo:
		break;
	default:
		return 1;
	}
	if (!pcFunction || !pcRight)
	{
		return 1;
	}
	apsArguments[0] = mpcUnit->GetTypeChecker()->TypeOf(pcLeft);
	apsArguments[1] = mpcUnit->GetTypeChecker()->TypeOf(pcRight);
	if (!apsArguments[0] || !apsArguments[1] ||
		!BuiltinRank(pcLeft, apsArguments[0], CPPBinaryOperandTypes(eOperator), &aiBuiltin[0]) ||
		!BuiltinRank(pcRight, apsArguments[1], CPPBinaryOperandTypes(eOperator), &aiBuiltin[1]))
	{
		return 1;
	}

	apcArguments.Init();
	if (pcClass)
	{
		apcArguments.Add(pcRight);
		bRanked = RankArguments(pcFunction, &apsArguments[1], &apcArguments, &aiFunction[1]);
		aiFunction[0] = (pcFunction->mpcClass != pcClass) ? CPPCR_Conversion : ((pcFunction->QualifiersAdded(eObject) > 0) ? CPPCR_Qualification : CPPCR_Exact);
	}
	else
	{
		apcArguments.Add(pcLeft);
		apcArguments.Add(pcRight);
		bRanked = RankArguments(pcFunction, apsArguments, &apcArguments, aiFunction);
	}
	apcArguments.Kill();
	if (!bRanked)
	{
		return 1;
	}
	bFunction = false;
	bBuiltin = false;
	for (i = 0; i < 2; i++)
	{
		bFunction |= aiFunction[i] > aiBuiltin[i];
		bBuiltin |= aiBuiltin[i] > aiFunction[i];
	}
	if (bFunction != bBuiltin)
	{
		return bFunction ? 1 : -1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How well an operand converts to the built-in operator that takes the
// promoted arithmetic types (there is one for each pair of them, so the
// operand's own type or its promotion): an integer that promotes or an
// unscoped enum's value by promotion, a promoted integer or a floating type
// exactly, an object by its conversion function to such a number (as
// CCPP65TypeChecker::BuiltinOperand converts it).  False if it is none of
// these, or eWanted is integers and it isn't one.  [over.built] 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::BuiltinRank(CCPPSyntax* pcOperand, SCPP65Type* psType, ECPPContextualTypes eWanted, int* piRank)
{
	CCPPFunction*	pcConversion;
	bool			bAmbiguous;
	bool			bObject;

	psType = psType->WithoutReference()->Unqualified();
	bObject = psType->IsClass();
	if (bObject)
	{
		pcConversion = FindContextualConversion(psType->pcClass, eWanted, pcOperand, &bAmbiguous);
		if (!pcConversion)
		{
			return false;
		}
		psType = mpcUnit->GetTypes()->ValueOf(pcConversion->mpsReturn);
	}
	if (psType->pcEnum)
	{
		if (psType->IsScopedEnum())
		{
			return false;
		}
		*piRank = CPPCR_Promotion;
	}
	else if (psType->IsFloat() && (eWanted != CPPXT_Integer))
	{
		*piRank = CPPCR_Exact;
	}
	else if (psType->IsInteger())
	{
		*piRank = psType->Equals(mpcUnit->GetTypes()->Promote(psType)) ? CPPCR_Exact : CPPCR_Promotion;
	}
	else
	{
		return false;
	}
	if (bObject)
	{
		*piRank = CPPCR_UserDefinedExact;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function type a conversion function's result calls: operator F*()
// and operator F&() for a function type F.  NULL for any other.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPOverloads::SurrogateType(CCPPFunction* pcConversion)
{
	SCPP65Type*	psType;

	psType = pcConversion->mpsReturn ? pcConversion->mpsReturn->WithoutReference() : NULL;
	if (psType && psType->IsPointer())
	{
		psType = psType->psBase;
	}
	return (psType && psType->IsFunction()) ? psType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The rank of each argument's conversion to a function type's parameter,
// in aiRanks (an ellipsis's for those past its parameters).  False if it
// can't take them.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::RankFunctionType(SCPP65Type* psFunction, CArraySyntax* papcArguments, int* aiRanks)
{
	size		uiParameters;
	size		i;
	SCPP65Type*	psArgument;

	uiParameters = psFunction->papsParameters ? psFunction->papsParameters->NumElements() : 0;
	if ((papcArguments->NumElements() != uiParameters) && !(psFunction->bVariadic && (papcArguments->NumElements() > uiParameters)))
	{
		return false;
	}
	for (i = 0; i < papcArguments->NumElements(); i++)
	{
		if (i >= uiParameters)
		{
			aiRanks[i] = CPPCR_Ellipsis;
			continue;
		}
		psArgument = mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i));
		aiRanks[i] = psArgument ? ConversionRank(psFunction->papsParameters->GetPtr(i), psArgument, papcArguments->GetPtr(i)) : CPPCR_None;
		if (aiRanks[i] == CPPCR_None)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function of pcClass (or a base) to a pointer or reference
// to a function whose call is an object's call with papcArguments (a
// surrogate call function), if it is better than the class's operator()
// for them (pcMember, or NULL).  The surrogate's first parameter takes the
// object by the conversion, a user-defined one, so operator() takes the
// object better; the surrogate wins only where it takes the arguments
// better and operator() takes none better.  *pbAmbiguous if neither is
// better, or two surrogates are as good.  [over.call.object] 2, 3
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPOverloads::FindSurrogate(CCPPClass* pcClass, CCPPFunction* pcMember, CArraySyntax* papcArguments, bool* pbAmbiguous)
{
	CCPPFunction*	pcConversion;
	CCPPFunction*	pcBest;
	SCPP65Type*		apsArguments[CPP_BETTER_FUNCTION_ARGUMENTS];
	int				aiRanks[CPP_BETTER_FUNCTION_ARGUMENTS];
	int				aiBest[CPP_BETTER_FUNCTION_ARGUMENTS];
	int				aiMember[CPP_BETTER_FUNCTION_ARGUMENTS];
	size			uiArguments;
	size			i;
	bool			bBetter;
	bool			bWorse;

	*pbAmbiguous = false;
	uiArguments = papcArguments->NumElements();
	if (uiArguments > CPP_BETTER_FUNCTION_ARGUMENTS)
	{
		return NULL;
	}
	pcBest = NULL;
	for (pcConversion = mpcUnit->FirstFunctionOfName(CPP_CONVERSION_NAME); pcConversion; pcConversion = pcConversion->mpcNextOfName)
	{
		if (pcConversion->mpcTemplate || pcConversion->mbExplicit || !pcConversion->mpcClass || !mpcUnit->GetClasses()->IsDerived(pcClass, pcConversion->mpcClass, NULL) ||
			IsConversionHidden(pcClass, pcConversion) || !SurrogateType(pcConversion) || !RankFunctionType(SurrogateType(pcConversion), papcArguments, aiRanks))
		{
			continue;
		}
		if (!pcBest)
		{
			pcBest = pcConversion;
			memcpy(aiBest, aiRanks, sizeof(int) * uiArguments);
			continue;
		}
		bBetter = false;
		bWorse = false;
		for (i = 0; i < uiArguments; i++)
		{
			bBetter |= aiRanks[i] > aiBest[i];
			bWorse |= aiRanks[i] < aiBest[i];
		}
		if (bBetter && !bWorse)
		{
			pcBest = pcConversion;
			memcpy(aiBest, aiRanks, sizeof(int) * uiArguments);
			*pbAmbiguous = false;
		}
		else if (bBetter == bWorse)
		{
			*pbAmbiguous = true;
		}
	}
	if (!pcBest || *pbAmbiguous || !pcMember)
	{
		return pcBest;
	}
	for (i = 0; i < uiArguments; i++)
	{
		apsArguments[i] = mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i));
	}
	if (!RankArguments(pcMember, apsArguments, papcArguments, aiMember))
	{
		return pcBest;
	}
	bBetter = false;
	bWorse = false;
	for (i = 0; i < uiArguments; i++)
	{
		bBetter |= aiBest[i] > aiMember[i];
		bWorse |= aiBest[i] < aiMember[i];
	}
	if (!bBetter)
	{
		//operator() takes the object better, and the arguments no worse.
		return NULL;
	}
	*pbAmbiguous = true;
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The rank of each argument's conversion to its parameter, in aiRanks.  Returns
// false if the function cannot take the arguments, with papcDefaults the default
// arguments of a block's declarations of it in the place of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::RankArguments(CCPPFunction* pcFunction, SCPP65Type** apsArguments, CArraySyntax* papcArguments, int* aiRanks, CArraySyntax* papcDefaults)
{
	size	uiArguments;
	size	i;

	uiArguments = papcArguments ? papcArguments->NumElements() : 0;
	if (!pcFunction->TakesArgumentCount(uiArguments, papcDefaults))
	{
		return false;
	}
	for (i = 0; i < uiArguments; i++)
	{
		if (!apsArguments[i] && (papcArguments->GetPtr(i)->GetKind() == CPPS_InitializerList))
		{
			aiRanks[i] = (i < pcFunction->mapsParameters.NumElements()) ? ListRank(pcFunction->mapsParameters.GetPtr(i), papcArguments->GetPtr(i)) : CPPCR_None;
			if (aiRanks[i] == CPPCR_None)
			{
				return false;
			}
			continue;
		}
		if (!apsArguments[i])
		{
			//An overloaded function's name (FindFunction) is an exact match for a pointer to one of its overloads.
			aiRanks[i] = (i < pcFunction->mapsParameters.NumElements()) ? OverloadRank(papcArguments->GetPtr(i), pcFunction->mapsParameters.GetPtr(i)) : CPPCR_None;
			aiRanks[i] = ((aiRanks[i] == CPPCR_Exact) && pcFunction->mapsParameters.GetPtr(i)->IsRvalueReference()) ? CPPCR_RvalueToConst : aiRanks[i];
			if (aiRanks[i] == CPPCR_None)
			{
				return false;
			}
			continue;
		}
		aiRanks[i] = (i < pcFunction->mapsParameters.NumElements()) ? ConversionRank(pcFunction->mapsParameters.GetPtr(i), apsArguments[i], papcArguments->GetPtr(i)) : CPPCR_Ellipsis;
		if (aiRanks[i] == CPPCR_None)
		{
			//&Class::f, whose type is the member function's, for a pointer to a static f.  [over.over] 1
			aiRanks[i] = OverloadRank(papcArguments->GetPtr(i), pcFunction->mapsParameters.GetPtr(i));
		}
		if (aiRanks[i] == CPPCR_None)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How well a list in braces converts to a parameter ([over.ics.list]): to
// a std::initializer_list, the worst of its elements' conversions; to
// another class (or a const reference to one), a user defined conversion if
// the class can be made from it; to anything else, its one element's
// conversion if that doesn't narrow, or an exact match for {}.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::ListRank(SCPP65Type* psParameter, CCPPSyntax* pcList)
{
	SCPP65Type*		psType;
	SCPP65Type*		psElement;
	CArraySyntax*	papcElements;
	size			i;
	int				iRank;
	int				iElement;

	psType = psParameter;
	if (psParameter->IsReference())
	{
		if (!psParameter->psBase->bConst && !psParameter->IsRvalueReference())
		{
			return CPPCR_None;
		}
		psType = psParameter->psBase;
	}
	if (!mpcUnit->GetTypeChecker()->CanInitialise(psType, pcList))
	{
		return CPPCR_None;
	}
	papcElements = mpcUnit->GetPacks()->ListElements(pcList);
	psElement = mpcUnit->GetDesugarings()->InitializerListElement(psType);
	if (psElement)
	{
		//To a std::initializer_list, the worst of its elements' conversions.  [over.ics.list] 4
		iRank = CPPCR_Exact;
		for (i = 0; i < papcElements->NumElements(); i++)
		{
			psType = mpcUnit->GetTypeChecker()->TypeOf(papcElements->GetPtr(i));
			iElement = psType ? ConversionRank(psElement, psType, papcElements->GetPtr(i)) : CPPCR_UserDefined;
			iRank = (iElement < iRank) ? iElement : iRank;
		}
		return iRank;
	}
	if (psType->IsClass())
	{
		return CPPCR_UserDefined;
	}
	if (papcElements->NumElements() == 0)
	{
		return CPPCR_Exact;
	}
	psElement = mpcUnit->GetTypeChecker()->TypeOf(papcElements->GetPtr(0));
	return psElement ? ConversionRank(psType->Unqualified(), psElement, papcElements->GetPtr(0)) : CPPCR_None;
}


//////////////////////////////////////////////////////////////////////////
//
// How well an argument converts to a parameter: an exact match (the same type, an
// array or function to a pointer to it), a promotion (bool, the chars, short and enums
// to int as CCPP65Types::Promote has them, float to double), a conversion (between other arithmetic types, a derived class
// or its pointer to a base, a pointer to void*, in C a void* to any object's pointer and a number to an enum, 0 to
// a pointer, a pointer to bool),
// a user defined conversion (a constructor of the parameter's class, only when
// bUserDefined) or none.  A reference parameter matches its referred type.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::ConversionRank(SCPP65Type* psParameter, SCPP65Type* psArgument, CCPPSyntax* pcArgument, bool bUserDefined)
{
	bool			bReference;
	bool			bRvalue;
	bool			bTemporary;
	CCPPFunction*	pcConversion;
	SCPP65Type*		psPlace;
	SCPP65Type*		psResult;
	int				iOffset;

	bReference = psParameter->IsReference();
	bRvalue = psParameter->IsRvalueReference();
	bTemporary = bReference && pcArgument && mpcUnit->GetBinder()->BindsToTemporary(psParameter, pcArgument);
	psParameter = bReference ? psParameter->psBase : psParameter;
	psArgument = psArgument->WithoutReference();
	if (bReference && (psParameter->IsFunction() || psParameter->IsArray()) && pcArgument)
	{
		//A reference to a function or an array binds to the function or the array, which the argument's value, a pointer
		//to it, isn't: its place.  [dcl.init.ref] 5
		psPlace = mpcUnit->GetTypeChecker()->PlaceOf(pcArgument);
		psArgument = psPlace ? psPlace : psArgument;
	}
	if (bRvalue)
	{
		if (pcArgument && !psParameter->IsFunction() && !mpcUnit->GetTypeChecker()->IsRvalue(pcArgument) && !bTemporary && !(bUserDefined && IsOtherClass(psArgument, psParameter)))
		{
			//What has a name doesn't bind to T&&, but for the temporary it is converted to, or what an object of
			//another class's conversion function returns as an rvalue (below), and a function.  [dcl.init.ref] 5.2
			return CPPCR_None;
		}
	}
	else if (bReference && !psParameter->bConst && !psParameter->IsClass() && pcArgument && mpcUnit->GetTypeChecker()->IsRvalue(pcArgument))
	{
		//A value with no name only binds to a const reference or T&&.
		return CPPCR_None;
	}
	if (psParameter->IsPointer() && psArgument->IsPointer() && psParameter->psBase->Equals(psArgument->psBase) && pcArgument && mpcUnit->GetTypeChecker()->IsStringLiteral(CPPSkipParentheses(pcArgument)))
	{
		//A string literal's characters are const: char* p = "x" is allowed, but const char* is the better match.
		return psParameter->psBase->bConst ? CPPCR_Exact : CPPCR_Qualification;
	}
	if (psParameter->Equals(psArgument))
	{
		if (bRvalue)
		{
			//T&& takes what it binds to as it is, and const T&& a T.  A function's name, an lvalue, is better taken
			//by an lvalue reference.  [over.ics.rank] 3.2.4
			if (psParameter->IsFunction())
			{
				return CPPCR_RvalueToConst;
			}
			return psParameter->HasQualifiersOf(psArgument) ? CPPCR_Exact : CPPCR_None;
		}
		if (bReference && psArgument->IsClass() && !psArgument->bConst && pcArgument && IsTemporary(pcArgument, psArgument->pcClass))
		{
			//An object made for the call binds to a const reference (T& takes it too, as MSVC lets it, last).
			return psParameter->bConst ? CPPCR_RvalueToConst : CPPCR_RvalueToReference;
		}
		if (bReference && !psParameter->bConst && psArgument->IsClass() && pcArgument && mpcUnit->GetTypeChecker()->IsRvalue(pcArgument))
		{
			//An xvalue (std::move(b)) to T&: MSVC's allowance too, last.  [over.ics.ref] 3
			return CPPCR_RvalueToReference;
		}
		//A copy doesn't care what its source's own const is; a reference does, as does what a pointer points to.
		return QualificationRank(psParameter, psArgument, bReference);
	}
	if (psParameter->IsPointer() && psArgument->IsFunction() && psParameter->psBase->Equals(psArgument))
	{
		return CPPCR_Exact;
	}
	if (psParameter->IsPointer() && psArgument->IsArray() && psParameter->psBase->Equals(psArgument->psBase))
	{
		return QualificationRank(psParameter->psBase, psArgument->psBase, true);
	}
	if ((psParameter->IsInteger() || psParameter->IsFloat()) && (psArgument->IsInteger() || psArgument->IsFloat()))
	{
		if (psParameter->pcEnum && !psParameter->IsScopedEnum() && mpcUnit->IsCSource())
		{
			//C's number is an enum's value (C11 6.7.2.2 4: an enum's type is an integer type), as the type checker has it.
			return CPPCR_Conversion;
		}
		if (psParameter->pcEnum || (psArgument->IsScopedEnum() && !mpcUnit->GetObserver()->IsRecordedEnum(psArgument)))
		{
			//Only the same enum (an exact match) converts to an enum, and an enum class's value to nothing else.
			return CPPCR_None;
		}
		if (psArgument->bFixedEnum && psArgument->eInteger && psParameter->Unqualified()->Equals(mpcUnit->GetTypes()->IntegerOfKind(psArgument->eInteger)))
		{
			//enum E : short to short, a promotion as to int is, and the better of the two.  [conv.prom] 4, [over.ics.rank] 4
			return CPPCR_FixedPromotion;
		}
		if (psArgument->IsInteger() && psParameter->Unqualified()->Equals(mpcUnit->GetTypes()->Promote(psArgument)))
		{
			//An integral promotion (short to int, unsigned short to unsigned int where int is 16 bits); int to long is a
			//conversion though they are as wide.  [over.ics.scs] 3, [conv.prom]
			return CPPCR_Promotion;
		}
		if (psParameter->IsFloat() && (psParameter->iBytes == 8) && !psParameter->bLongDouble && psArgument->IsFloat() && (psArgument->iBytes == 4))
		{
			return CPPCR_Promotion;
		}
		return CPPCR_Conversion;
	}
	if (psArgument->IsNullPointer() && !psParameter->IsClass())
	{
		//A std::nullptr_t is one exactly, becomes a null pointer or pointer to a member of any type ([conv.ptr] 1,
		//[conv.mem] 1), and nothing else without a cast, but a class whose constructor takes it (below): not a bool
		//([conv.bool]: direct initialisation only).
		if (psParameter->WithoutReference()->IsNullPointer())
		{
			return CPPCR_Exact;
		}
		return (psParameter->IsPointer() || psParameter->IsMemberPointer()) ? CPPCR_Conversion : CPPCR_None;
	}
	if (psParameter->IsNullPointer())
	{
		//Only a null pointer constant becomes a std::nullptr_t.
		return (pcArgument && mpcUnit->GetTypeChecker()->IsNullPointerConstant(pcArgument)) ? CPPCR_Conversion : CPPCR_None;
	}
	if (psParameter->IsPointer() && psArgument->IsPointer())
	{
		if (psParameter->psBase->HasQualifiersOf(psArgument->psBase) &&
			(psParameter->psBase->IsVoid() || (psParameter->psBase->IsClass() && psArgument->psBase->IsClass() && mpcUnit->GetClasses()->IsDerived(psArgument->psBase->pcClass, psParameter->psBase->pcClass, NULL))))
		{
			return CPPCR_Conversion;
		}
		if (psArgument->psBase->IsVoid() && !psParameter->psBase->IsFunction() && psParameter->psBase->HasQualifiersOf(psArgument->psBase) && mpcUnit->IsCSource())
		{
			//C's void* is any object's pointer (C11 6.3.2.3 1), as the type checker has it (CCPP65TypeChecker's
			//pointer conversions).
			return CPPCR_Conversion;
		}
		return CPPCR_None;
	}
	if (psParameter->IsMemberPointer() && psArgument->IsMemberPointer())
	{
		//A pointer to a member of a base converts to a pointer to the same member of a derived class (not through a
		//virtual base).  [conv.mem] 2
		if (psParameter->pcClass && psArgument->pcClass && psParameter->psBase->Equals(psArgument->psBase) && mpcUnit->GetClasses()->IsDerived(psParameter->pcClass, psArgument->pcClass, &iOffset) &&
			(iOffset != CPP_VIRTUAL_PATH))
		{
			return CPPCR_Conversion;
		}
		return CPPCR_None;
	}
	if ((psParameter->IsPointer() || psParameter->IsMemberPointer()) && psArgument->IsInteger() && pcArgument && mpcUnit->GetTypeChecker()->IsNullPointerConstant(pcArgument))
	{
		//The literal 0, not all that is zero: an enumerator or a const int isn't one.  [conv.ptr] 1
		return CPPCR_Conversion;
	}
	if ((psParameter->eKind == CPP65TK_Bool) && (psArgument->IsPointer() || psArgument->IsMemberPointer()))
	{
		return CPPCR_Boolean;
	}
	if (psParameter->IsClass() && psArgument->IsClass() && mpcUnit->GetClasses()->IsDerived(psArgument->pcClass, psParameter->pcClass, NULL))
	{
		if (bReference && !bRvalue && !psParameter->bConst && psParameter->HasQualifiersOf(psArgument) && pcArgument &&
			(mpcUnit->GetTypeChecker()->IsRvalue(pcArgument) || IsTemporary(pcArgument, psArgument->pcClass)))
		{
			//A derived class's rvalue to its base's T&: MSVC's allowance, last.  [over.ics.ref] 3
			return CPPCR_RvalueToReference;
		}
		return (!bReference || psParameter->HasQualifiersOf(psArgument)) ? CPPCR_Conversion : CPPCR_None;
	}
	if (bUserDefined && psParameter->IsClass() && HasConvertingConstructor(psParameter->pcClass, psArgument, pcArgument))
	{
		return CPPCR_UserDefinedExact;
	}
	if (bUserDefined && !psParameter->IsClass() && psArgument->IsClass())
	{
		//The conversion function's result is then converted to the parameter, which tells overloads apart.  A
		//reference binds to a temporary of it, or to what the function refers to.  [over.match.conv], [over.match.ref]
		pcConversion = FindConversion(psArgument->pcClass, psArgument->bConst, psParameter, false, pcArgument);
		if (pcConversion && (!bReference || bTemporary || RefersTo(pcConversion->mpsReturn, psParameter)))
		{
			return (ConversionRank(psParameter, pcConversion->mpsReturn, NULL, false) >= CPPCR_Promotion) ? CPPCR_UserDefinedExact : CPPCR_UserDefined;
		}
	}
	if (bUserDefined && psParameter->IsClass() && psArgument->IsClass())
	{
		//An object of another class with a conversion function to the parameter's class, or to a reference to it.  A
		//copy takes any; a const reference any it has the qualifiers of; a reference that isn't const what a T&
		//returned refers to; T&& what is returned as an rvalue (a T, or a T&&), not a T&'s lvalue.
		//[over.match.copy], [over.match.ref], [dcl.init.ref] 5
		pcConversion = FindConversion(psArgument->pcClass, psArgument->bConst, psParameter->Unqualified(), false, pcArgument);
		psResult = pcConversion ? pcConversion->mpsReturn->WithoutReference() : NULL;
		if (psResult && psResult->IsClass() && mpcUnit->GetClasses()->IsDerived(psResult->pcClass, psParameter->pcClass, NULL))
		{
			if (!bReference)
			{
				return CPPCR_UserDefinedExact;
			}
			if (bRvalue)
			{
				return (!pcConversion->mpsReturn->IsLvalueReference() && psParameter->HasQualifiersOf(psResult)) ? CPPCR_UserDefinedExact : CPPCR_None;
			}
			if ((psParameter->bConst && psParameter->HasQualifiersOf(psResult)) || RefersTo(pcConversion->mpsReturn, psParameter))
			{
				return CPPCR_UserDefinedExact;
			}
		}
	}
	return CPPCR_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psArgument is an object of a class that is neither psParameter's
// class nor derived from it, which binds a reference to psParameter only
// through a conversion function or a converting constructor.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsOtherClass(SCPP65Type* psArgument, SCPP65Type* psParameter)
{
	return psArgument->IsClass() && psParameter->IsClass() && !mpcUnit->GetClasses()->IsDerived(psArgument->pcClass, psParameter->pcClass, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a reference to psReferred binds to what a function returning
// psReturn gives, itself: the function returns T&, and what it refers to
// has no const or volatile the reference lacks.  [dcl.init.ref] 5.1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::RefersTo(SCPP65Type* psReturn, SCPP65Type* psReferred)
{
	return psReturn->IsReference() && !psReturn->bRvalue && psReferred->HasQualifiersOf(psReturn->psBase);
}


//////////////////////////////////////////////////////////////////////////
//
// How psFrom converts to psTo, the same type (Equals) but for const and
// volatile: exactly (Exact), adding const or volatile at a level with const
// on every level above it (Qualification), or not at all (None: one is
// taken away, as const T* to T*).  psTo's and psFrom's own qualifiers count
// only with bTopLevel (a reference bound, a pointer's target); a copy is
// made of a value.  [conv.qual]
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::QualificationRank(SCPP65Type* psTo, SCPP65Type* psFrom, bool bTopLevel)
{
	bool	bAdded;
	bool	bAllConst;

	bAdded = false;
	bAllConst = true;
	if (!bTopLevel)
	{
		if (!psTo->IsPointer() || !psFrom->IsPointer())
		{
			return CPPCR_Exact;
		}
		psTo = psTo->psBase;
		psFrom = psFrom->psBase;
	}
	for (;;)
	{
		if (!psTo->HasQualifiersOf(psFrom))
		{
			return CPPCR_None;
		}
		if ((psTo->bConst != psFrom->bConst) || (psTo->bVolatile != psFrom->bVolatile))
		{
			if (!bAllConst)
			{
				return CPPCR_None;
			}
			bAdded = true;
		}
		bAllConst &= psTo->bConst;
		if (!(psTo->IsPointer() && psFrom->IsPointer()) && !(psTo->IsArray() && psFrom->IsArray()))
		{
			return bAdded ? CPPCR_Qualification : CPPCR_Exact;
		}
		psTo = psTo->psBase;
		psFrom = psFrom->psBase;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass has a constructor that takes one argument of psArgument's type
// through a standard conversion (any other parameters have defaults): one it
// declares, or else the instance of a constructor template for the argument.
// It is not the class's copy constructor or explicit.  No argument is converted by
// two constructors, so a template's is held to a standard conversion too: asked for
// another, template<class D = int> S(S&&) would ask it of S again.  [over.best.ics] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::HasConvertingConstructor(CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument)
{
	return ConvertingConstructorRank(pcClass, psArgument, pcArgument) != CPPCR_None;
}


//////////////////////////////////////////////////////////////////////////
//
// How well the best of pcClass's converting constructors (see
// HasConvertingConstructor) takes an argument of psArgument's type: the
// rank of the argument's conversion to its parameter, CPPCR_None if none
// takes it.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::ConvertingConstructorRank(CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument)
{
	CArraySyntax	apcArguments;
	CCPPFunction*	pcFunction;
	size			i;
	int				iBest;
	int				iRank;

	if (!mpcUnit->GetClasses()->CompleteClass(pcClass, pcArgument) || !pcClass->mbConstructors)
	{
		return CPPCR_None;
	}
	iBest = CPPCR_None;
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if ((pcFunction->meKind == CPPFK_Constructor) && !pcFunction->mpcTemplate)
		{
			iRank = ConvertRank(pcFunction, pcClass, psArgument, pcArgument);
			iBest = (iRank > iBest) ? iRank : iBest;
		}
	}
	if (!pcArgument || (iBest == CPPCR_Exact))
	{
		return iBest;
	}
	apcArguments.Init();
	apcArguments.Add(pcArgument);
	pcFunction = ConstructorInstance(pcClass, &apcArguments, pcArgument, NULL, false);
	apcArguments.Kill();
	iRank = pcFunction ? ConvertRank(pcFunction, pcClass, psArgument, pcArgument) : CPPCR_None;
	return (iRank > iBest) ? iRank : iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, as the rank of the argument's conversion to the constructor's
// parameter: CPPCR_None if it doesn't convert it.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::ConvertRank(CCPPFunction* pcConstructor, CCPPClass* pcClass, SCPP65Type* psArgument, CCPPSyntax* pcArgument)
{
	SCPP65Type*	psParameter;

	if (pcConstructor->mbExplicit || (pcConstructor->mapsParameters.NumElements() == 0) || (pcConstructor->RequiredParameters() > 1))
	{
		return CPPCR_None;
	}
	psParameter = pcConstructor->mapsParameters.GetPtr(0)->WithoutReference();
	if (psParameter->IsClass() && (psParameter->pcClass == pcClass))
	{
		return CPPCR_None;
	}
	return ConversionRank(pcConstructor->mapsParameters.GetPtr(0), psArgument, pcArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an argument is an object of the class made for the call: what a call or an
// operator returns (IsMadeObject), or one constructed where it is passed, S() and
// S(1), itself or as the right of a comma.  It has no name to change it by
// afterwards, so it binds better to a const reference.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsTemporary(CCPPSyntax* pcArgument, CCPPClass* pcClass)
{
	SCPP65Type*	psType;

	pcArgument = mpcUnit->GetTypeChecker()->CommaResult(pcArgument);
	if (mpcUnit->GetTypeChecker()->IsMadeObject(pcArgument, pcClass))
	{
		return true;
	}
	if (pcArgument->GetKind() != CPPS_ConstructExpression)
	{
		return false;
	}
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcArgument);
	return psType && psType->IsClass() && (psType->pcClass == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a reference to pcClass bound to a value of psSource binds to an
// rvalue the conversion gives: a temporary a converting constructor makes
// from a value that isn't an object of the class or of one derived from it,
// or what a conversion function returns by value or as T&&; not what one
// returns by lvalue reference.  [dcl.init.ref] 5, [over.ics.ref] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsConvertedTemporary(SCPP65Type* psSource, CCPPClass* pcClass)
{
	CCPPFunction*	pcConversion;
	SCPP65Type*		psReturn;

	if (!psSource->IsClass())
	{
		return true;
	}
	if (mpcUnit->GetClasses()->IsDerived(psSource->pcClass, pcClass, NULL))
	{
		return false;
	}
	for (pcConversion = mpcUnit->FirstFunctionOfName(CPP_CONVERSION_NAME); pcConversion; pcConversion = pcConversion->mpcNextOfName)
	{
		psReturn = pcConversion->mpsReturn;
		if (pcConversion->mpcClass && !pcConversion->mpcTemplate && psReturn && psReturn->IsLvalueReference() && psReturn->psBase->IsClass() &&
			mpcUnit->GetClasses()->IsDerived(psSource->pcClass, pcConversion->mpcClass, NULL) && mpcUnit->GetClasses()->IsDerived(psReturn->psBase->pcClass, pcClass, NULL))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of two candidates is the better: each argument converts no worse
// for it and one better ([over.match.best] 1), where conversions of one
// rank are told apart as [over.ics.rank] 3 and 4 do (CompareConversions), and
// the object a member function is called on (eObject) is an argument too
// (CompareObjects); with all as good, the one that isn't a template's
// instance.  1 if the first is, -1 if the second is, 0 if neither.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareCandidates(CCPPCandidates* pcCandidates, size uiFirst, size uiSecond, CArraySyntax* papcArguments, ECPPCalledObject eObject)
{
	CCPPFunction*	pcFirst;
	CCPPFunction*	pcSecond;
	size			i;
	int				iFirst;
	int				iSecond;
	int				iCompared;
	bool			bFirst;
	bool			bSecond;

	pcFirst = pcCandidates->GetFunction(uiFirst);
	pcSecond = pcCandidates->GetFunction(uiSecond);
	iCompared = CompareObjects(pcFirst, pcSecond, eObject);
	bFirst = iCompared > 0;
	bSecond = iCompared < 0;
	for (i = 0; papcArguments && (i < papcArguments->NumElements()); i++)
	{
		iFirst = pcCandidates->Rank(uiFirst, i);
		iSecond = pcCandidates->Rank(uiSecond, i);
		iCompared = CompareConversions(iFirst, ParameterAt(pcFirst, i), iSecond, ParameterAt(pcSecond, i), papcArguments->GetPtr(i));
		bFirst |= iCompared > 0;
		bSecond |= iCompared < 0;
	}
	if (bFirst != bSecond)
	{
		return bFirst ? 1 : -1;
	}
	if (bFirst)
	{
		return 0;
	}
	return (pcSecond->mpcTemplate ? 1 : 0) - (pcFirst->mpcTemplate ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of two function templates that take a call's arguments converts
// them better (ChooseTemplate), as CompareCandidates compares functions:
// by the ranks, and conversions of one rank by the parameter types their
// instances would have (papsParameters, a candidate's after another's), as
// f(const W<T>*) before f(const volatile W<T>*) for a W<int>*; the object
// a member template's are called on (eObject) is an argument too.  1 if the
// first does, -1 if the second does, 0 if neither: *pbCrossed when each
// converts one of them better than the other.  [over.ics.rank] 3
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareTemplates(CCPPCandidates* pcTaken, CArrayCPP65Types* papsParameters, size uiFirst, size uiSecond, CArraySyntax* papcArguments, ECPPCalledObject eObject, bool* pbCrossed)
{
	SCPPObjectParameter	sFirst;
	SCPPObjectParameter	sSecond;
	SCPP65Type*			psFirst;
	SCPP65Type*			psSecond;
	size				uiArguments;
	size				i;
	int					iFirst;
	int					iSecond;
	int					iCompared;
	bool				bFirst;
	bool				bSecond;

	uiArguments = papcArguments->NumElements();
	sFirst = ObjectParameter(pcTaken->GetTemplate(uiFirst));
	sSecond = ObjectParameter(pcTaken->GetTemplate(uiSecond));
	iCompared = sFirst.Compare(&sSecond, eObject);
	bFirst = iCompared > 0;
	bSecond = iCompared < 0;
	for (i = 0; i < uiArguments; i++)
	{
		iFirst = pcTaken->Rank(uiFirst, i);
		iSecond = pcTaken->Rank(uiSecond, i);
		psFirst = papsParameters->GetPtr(uiFirst * uiArguments + i);
		psSecond = papsParameters->GetPtr(uiSecond * uiArguments + i);
		iCompared = CompareConversions(iFirst, psFirst, iSecond, psSecond, papcArguments->GetPtr(i));
		bFirst |= iCompared > 0;
		bSecond |= iCompared < 0;
	}
	*pbCrossed = bFirst && bSecond;
	return (bFirst ? 1 : 0) - (bSecond ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How two member functions take the object they are called on (eObject,
// SCPPObjectParameter::Compare).
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareObjects(CCPPFunction* pcFirst, CCPPFunction* pcSecond, ECPPCalledObject eObject)
{
	SCPPObjectParameter	sFirst;
	SCPPObjectParameter	sSecond;

	sFirst = pcFirst->ObjectParameter();
	sSecond = pcSecond->ObjectParameter();
	return sFirst.Compare(&sSecond, eObject);
}


//////////////////////////////////////////////////////////////////////////
//
// How a member template's instances take the object they are called on.
//
//////////////////////////////////////////////////////////////////////////
SCPPObjectParameter CCPPOverloads::ObjectParameter(CCPPTemplate* pcTemplate)
{
	SCPPObjectParameter			sObject;
	CCPPSyntaxFunctionSuffix*	pcSuffix;

	pcSuffix = (pcTemplate->mpcClass && pcTemplate->mpcDeclarator) ? pcTemplate->mpcDeclarator->GetFunctionSuffix() : NULL;
	sObject = { !pcSuffix || pcTemplate->mbStatic, false, false, CPPRQ_None };
	if (pcSuffix)
	{
		sObject.bConst = pcSuffix->IsConst();
		sObject.bVolatile = pcSuffix->IsVolatile();
		sObject.eRefQualifier = mpcUnit->GetInstantiator()->RefQualifier(pcSuffix);
	}
	return sObject;
}


//////////////////////////////////////////////////////////////////////////
//
// Of two conversions of an argument, of the ranks iFirst and iSecond, to the
// first function's parameter and to the second's (NULL for one f(...)
// takes), the better: the one of the better rank, or of one rank:
// [over.ics.rank]
//   - a braced list to a std::initializer_list (3.1);
//   - of T* and const T*, or T& and const T&, the one without const (and
//     of const and const volatile, the one without volatile), but an object
//     made by the argument (a temporary) or a const object binds better to a
//     const reference (3.2.6);
//   - a pointer, reference or object of a derived class to its nearer base,
//     or to a class's rather than void*; a pointer to a base's member to the
//     nearer derived class's (4.2, 4.4).
// 1 if the first is better, -1 if the second is, 0 if neither.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareConversions(int iFirst, SCPP65Type* psFirst, int iSecond, SCPP65Type* psSecond, CCPPSyntax* pcArgument)
{
	if ((iFirst != iSecond) && !(psFirst && psSecond && IsSameByReference(iFirst, psFirst, iSecond, psSecond)))
	{
		return (iFirst > iSecond) ? 1 : -1;
	}
	return (psFirst && psSecond) ? CompareParameters(psFirst, psSecond, pcArgument) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an argument is given to a T and to a reference to T, const or not,
// each an exact match: neither is the better, const being told apart only
// between two references.  [over.ics.ref] 1, [over.ics.rank] 3.2.6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsSameByReference(int iFirst, SCPP65Type* psFirst, int iSecond, SCPP65Type* psSecond)
{
	SCPP65Type*	psReference;
	SCPP65Type*	psValue;
	int			iReference;

	if (psFirst->IsReference() == psSecond->IsReference())
	{
		return false;
	}
	psReference = psFirst->IsReference() ? psFirst : psSecond;
	psValue = psFirst->IsReference() ? psSecond : psFirst;
	iReference = psFirst->IsReference() ? iFirst : iSecond;
	return ((psFirst->IsReference() ? iSecond : iFirst) == CPPCR_Exact) && ((iReference == CPPCR_Qualification) || (iReference == CPPCR_RvalueToConst)) && psReference->psBase->Unqualified()->Same(psValue->Unqualified());
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the function's parameter for the argument at uiArgument, or
// NULL if f(...) takes it.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPOverloads::ParameterAt(CCPPFunction* pcFunction, size uiArgument)
{
	return (uiArgument < pcFunction->mapsParameters.NumElements()) ? pcFunction->mapsParameters.GetPtr(uiArgument) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// CompareConversions's comparison of an argument's conversions to the
// parameter types psFirst and psSecond, of one rank.
//
//////////////////////////////////////////////////////////////////////////
int CCPPOverloads::CompareParameters(SCPP65Type* psFirst, SCPP65Type* psSecond, CCPPSyntax* pcArgument)
{
	SCPP65Type*	psFirstBase;
	SCPP65Type*	psSecondBase;
	bool		bConstBetter;
	SCPP65Type*	psMade;
	bool		bTemporary;
	bool		bFirstList;
	bool		bSecondList;

	if (pcArgument->GetKind() == CPPS_InitializerList)
	{
		bFirstList = mpcUnit->GetDesugarings()->InitializerListElement(psFirst->WithoutReference()) != NULL;
		bSecondList = mpcUnit->GetDesugarings()->InitializerListElement(psSecond->WithoutReference()) != NULL;
		if (bFirstList != bSecondList)
		{
			return bFirstList ? 1 : -1;
		}
	}

	if ((psFirst->IsPointer() && psSecond->IsPointer()) || (psFirst->IsReference() && psSecond->IsReference()))
	{
		if (psFirst->psBase->Equals(psSecond->psBase))
		{
			//A temporary of the class or of one derived from it ([dcl.init.ref] 5).
			psMade = (psFirst->IsReference() && psFirst->psBase->IsClass()) ? mpcUnit->GetTypeChecker()->TypeOf(pcArgument) : NULL;
			psMade = psMade ? psMade->WithoutReference() : NULL;
			bTemporary = psMade && ((psMade->IsClass() && IsTemporary(pcArgument, psMade->pcClass)) || IsConvertedTemporary(psMade, psFirst->psBase->pcClass));
			if (psFirst->IsReference() && (psFirst->IsRvalueReference() != psSecond->IsRvalueReference()) && (bTemporary || mpcUnit->GetTypeChecker()->IsRvalue(pcArgument)))
			{
				//An rvalue binds better to T&& than to const T& (a derived class's too, whose conversions rank alike).
				//[over.ics.rank] 3.2.3
				return psFirst->IsRvalueReference() ? 1 : -1;
			}
			if (psFirst->psBase->bConst != psSecond->psBase->bConst)
			{
				//A temporary or a const object binds better to a const reference.  [over.ics.rank] 3.2.6
				bConstBetter = psFirst->IsReference() && (bTemporary || mpcUnit->GetTypeChecker()->IsConstObject(pcArgument));
				return (psFirst->psBase->bConst == bConstBetter) ? 1 : -1;
			}
			if (psFirst->psBase->bVolatile != psSecond->psBase->bVolatile)
			{
				return psFirst->psBase->bVolatile ? -1 : 1;
			}
			return 0;
		}
		psFirstBase = psFirst->psBase;
		psSecondBase = psSecond->psBase;
	}
	else if (psFirst->IsClass() && psSecond->IsClass())
	{
		psFirstBase = psFirst;
		psSecondBase = psSecond;
	}
	else if ((psFirst->IsClass() && psSecond->IsReference() && psSecond->psBase->IsClass()) || (psFirst->IsReference() && psFirst->psBase->IsClass() && psSecond->IsClass()))
	{
		//An object of a derived class to one base by value and to another by reference: both are derived to base
		//Conversions ([over.best.ics] 6, [over.ics.ref] 1), the nearer base's the better, as g++, clang++ and MSVC
		//take them (4.4 names the two forms in two bullets).
		psFirstBase = psFirst->IsReference() ? psFirst->psBase : psFirst;
		psSecondBase = psSecond->IsReference() ? psSecond->psBase : psSecond;
	}
	else if (psFirst->IsMemberPointer() && psSecond->IsMemberPointer() && psFirst->pcClass && psSecond->pcClass && (psFirst->pcClass != psSecond->pcClass))
	{
		//int A::* to int B::* is better than to int C::* where C is derived from B.
		if (mpcUnit->GetClasses()->IsDerived(psSecond->pcClass, psFirst->pcClass, NULL))
		{
			return 1;
		}
		return mpcUnit->GetClasses()->IsDerived(psFirst->pcClass, psSecond->pcClass, NULL) ? -1 : 0;
	}
	else
	{
		return 0;
	}

	if (psFirst->IsPointer() && psFirstBase->IsClass() && psSecondBase->IsVoid())
	{
		return 1;
	}
	if (psSecond->IsPointer() && psSecondBase->IsClass() && psFirstBase->IsVoid())
	{
		return -1;
	}
	if (!psFirstBase->IsClass() || !psSecondBase->IsClass() || (psFirstBase->pcClass == psSecondBase->pcClass))
	{
		return 0;
	}
	if (mpcUnit->GetClasses()->IsDerived(psFirstBase->pcClass, psSecondBase->pcClass, NULL))
	{
		return 1;
	}
	return mpcUnit->GetClasses()->IsDerived(psSecondBase->pcClass, psFirstBase->pcClass, NULL) ? -1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A member template of pcClass (or of a base) named lliName that takes uiArguments
// arguments.  Of two that do, the one whose const matches the object's (eObject)
// is chosen.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::FindMemberTemplate(CCPPClass* pcClass, int64 lliName, size uiArguments, ECPPCalledObject eObject)
{
	CArrayCPPTemplates		apcCandidates;
	CCPPTemplate*			pcTemplate;

	mpcUnit->GetStatistics()->Count(CPPCC_FindMemberTemplate);
	apcCandidates.Init();
	GetMemberTemplates(pcClass, lliName, uiArguments, &apcCandidates);
	pcTemplate = ChooseTemplate(&apcCandidates, eObject, NULL, NULL, NULL);
	apcCandidates.Kill();
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// The member template of pcClass (or of a base) named lliName that pcCall, with
// the explicit template arguments papcExplicit, uses (ChooseTemplate).
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::ChooseMemberTemplate(CCPPClass* pcClass, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, CArraySyntax* papcExplicit, ECPPCalledObject eObject)
{
	CArrayCPPTemplates		apcCandidates;
	CCPPTemplate*			pcTemplate;

	mpcUnit->GetStatistics()->Count(CPPCC_ChooseMemberTemplate);
	apcCandidates.Init();
	GetMemberTemplates(pcClass, lliName, papcArguments->NumElements(), &apcCandidates);
	pcTemplate = ChooseTemplate(&apcCandidates, eObject, papcExplicit, pcCall, papcArguments);
	apcCandidates.Kill();
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds pcClass's member templates named lliName that take uiArguments arguments,
// and those of the bases its using-declarations name (using Base::f;) that
// none of its own hides (IsHiddenTemplate), or with neither those of its
// first base that has any (never of operator=, which every class has its own
// of).
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::GetMemberTemplates(CCPPClass* pcClass, int64 lliName, size uiArguments, CArrayCPPTemplates* papcCandidates)
{
	CCPPTemplate*				pcTemplate;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	SCPPUsing*					psUsing;
	size						uiOwn;
	size						i;
	size						j;
	bool						bAssignment;
	bool						bUsed;
	bool						bOwn;

	bAssignment = lliName == CPP_OPERATOR_NAME(CT_Assignment);
	bUsed = pcClass->HasUsing(lliName);
	bOwn = bAssignment || bUsed;
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (!pcTemplate->mbMemberTemplate || (pcTemplate->mpcClass != pcClass) || (pcTemplate->mlliName != lliName))
		{
			continue;
		}
		bOwn = true;
		pcSuffix = pcTemplate->mpcDeclarator->GetFunctionSuffix();
		if (pcSuffix && pcSuffix->TakesArgumentCount(uiArguments))
		{
			papcCandidates->Add(pcTemplate);
		}
	}

	for (i = 0; !bAssignment && !bUsed && (papcCandidates->NumElements() == 0) && (i < pcClass->macBases.NumElements()); i++)
	{
		GetMemberTemplates(pcClass->macBases.Get(i)->pcClass, lliName, uiArguments, papcCandidates);
	}

	//using Base::f; makes Base's member templates named f overloads of the class's own.  [namespace.udecl] 15
	if (bOwn)
	{
		uiOwn = papcCandidates->NumElements();
		for (i = 0; i < pcClass->macUsings.NumElements(); i++)
		{
			psUsing = pcClass->macUsings.Get(i);
			if (psUsing->lliName == lliName)
			{
				GetMemberTemplates(psUsing->pcBase, lliName, uiArguments, papcCandidates);
			}
		}
		for (j = papcCandidates->NumElements(); j > uiOwn; j--)
		{
			if (IsHiddenTemplate(papcCandidates->GetPtr(j - 1), papcCandidates, uiOwn))
			{
				papcCandidates->RemoveAt(j - 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a base's member template that a using-declaration names is hidden
// by one of the first uiOwn of papcOwn, the class's own: one with the same
// parameters, template parameters, const, volatile, & and &&.
// [namespace.udecl] 15
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsHiddenTemplate(CCPPTemplate* pcTemplate, CArrayCPPTemplates* papcOwn, size uiOwn)
{
	SCPPObjectParameter	sObject;
	SCPPObjectParameter	sOwn;
	CCPPInstantiator*	pcInstantiator;
	CCPPTemplate*		pcOwn;
	CChars				szSignature;
	CChars				szOwn;
	size				i;
	bool				bHidden;

	pcInstantiator = mpcUnit->GetInstantiator();
	szSignature.Init();
	pcInstantiator->FunctionTemplateSignature(pcTemplate->mpcDeclaration, pcTemplate->mpcDeclarator, &szSignature);
	sObject = ObjectParameter(pcTemplate);
	bHidden = false;
	for (i = 0; !bHidden && (i < uiOwn); i++)
	{
		pcOwn = papcOwn->GetPtr(i);
		sOwn = ObjectParameter(pcOwn);
		szOwn.Init();
		pcInstantiator->FunctionTemplateSignature(pcOwn->mpcDeclaration, pcOwn->mpcDeclarator, &szOwn);
		bHidden = szOwn.Equals(&szSignature) && (sOwn.bConst == sObject.bConst) && (sOwn.bVolatile == sObject.bVolatile) && (sOwn.eRefQualifier == sObject.eRefQualifier) && pcInstantiator->SameTemplateHeads(pcOwn->mpcDeclaration, pcTemplate->mpcDeclaration);
		szOwn.Kill();
	}
	szSignature.Kill();
	return bHidden;
}


//////////////////////////////////////////////////////////////////////////
//
// The function template pcCall to pcSymbol, with the explicit template arguments
// papcExplicit, uses: of its overloads (the declarations chained by mpcNext) that
// take the call's arguments, the one ChooseTemplate chooses, or else
// GetTemplate's.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::GetCallTemplate(CCPPSymbol* pcSymbol, int64 lliName, CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, CArraySyntax* papcExplicit)
{
	CArrayCPPTemplates		apcCandidates;
	CCPPOverloadScopes		apcNamespaces;
	CCPPTemplate*			pcTemplate;
	size					i;

	mpcUnit->GetStatistics()->Count(CPPCC_GetCallTemplate);
	apcCandidates.Init();
	apcNamespaces.Init();
	if (pcCall->mpcCallee->GetKind() == CPPS_IdExpression)
	{
		GetCallNamespaces(((CCPPSyntaxIdExpression*)pcCall->mpcCallee)->mpcName, lliName, papcArguments, &apcNamespaces);
	}
	for (i = 0; i < apcNamespaces.NumElements(); i++)
	{
		AddCallTemplates(apcNamespaces.GetPtr(i)->FindHere(lliName), papcArguments, &apcNamespaces, i, &apcCandidates);
	}
	if (apcNamespaces.NumElements() == 0)
	{
		AddCallTemplates(pcSymbol, papcArguments, NULL, 0, &apcCandidates);
	}
	AddFriendTemplates(lliName, papcArguments->NumElements(), &apcNamespaces, &apcCandidates);
	pcTemplate = NULL;
	if (apcCandidates.NumElements() > 0)
	{
		pcTemplate = ChooseTemplate(&apcCandidates, CPPCO_None, papcExplicit, pcCall, papcArguments);
	}
	else if (pcSymbol)
	{
		pcTemplate = mpcUnit->GetInstantiator()->GetTemplate(pcSymbol);
	}
	apcNamespaces.Kill();
	apcCandidates.Kill();
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the friend templates of the name that only the classes a call's
// arguments are associated with declare, and that take its number of
// arguments.  [basic.lookup.argdep] 4, [namespace.memdef] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddFriendTemplates(int64 lliName, size uiArguments, CCPPOverloadScopes* pcNamespaces, CArrayCPPTemplates* papcCandidates)
{
	CCPPTemplate*				pcTemplate;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	size						i;

	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (!pcTemplate->mbHidden || (pcTemplate->mlliName != lliName) || !pcNamespaces->HasClass(pcTemplate->mpcFriendOf))
		{
			continue;
		}
		pcSuffix = pcTemplate->FunctionDeclarator()->GetFunctionSuffix();
		if (pcSuffix && pcSuffix->TakesArgumentCount(uiArguments))
		{
			papcCandidates->Add(pcTemplate);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the function templates of pcSymbol's declarations that take the call's
// number of arguments, and that the call finds: those the scope of
// pcNamespaces (if given) at uiScope takes.
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::AddCallTemplates(CCPPSymbol* pcSymbol, CArraySyntax* papcArguments, CCPPOverloadScopes* pcNamespaces, size uiScope, CArrayCPPTemplates* papcCandidates)
{
	CCPPTemplate*				pcTemplate;
	CCPPSymbol*					pcDeclaration;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	size						i;

	for (pcDeclaration = pcSymbol; pcDeclaration; pcDeclaration = pcDeclaration->mpcNext)
	{
		if (pcDeclaration->meKind != CPPSK_FunctionTemplate)
		{
			continue;
		}
		for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
		{
			pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
			if (pcTemplate->mbMember || (pcTemplate->mpcPrimary != pcTemplate) || (pcTemplate->mpcSymbol != pcDeclaration) || !pcTemplate->IsFunction() ||
				(pcNamespaces && !pcNamespaces->TakesAt(uiScope, TemplateToken(pcTemplate))))
			{
				continue;
			}
			pcSuffix = pcTemplate->FunctionDeclarator()->GetFunctionSuffix();
			if (pcSuffix && pcSuffix->TakesArgumentCount(papcArguments->NumElements()) && (papcCandidates->Find(pcTemplate) == ARRAY_ELEMENT_NOT_FOUND))
			{
				papcCandidates->Add(pcTemplate);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of papsCandidates, the templates that take a call's number of arguments in the
// order they were found, the one the call uses.  When there are several, the ones
// the call can use are chosen from, if there are any: those that take the object
// called on (eObject) and the arguments (TemplateTakes), as SMemberCall::Init's
// overloads differ only in their function's type.  Of those the best is chosen
// (KeepBestTemplates), and mbAmbiguousTemplate says that another is as good.
// pcCall, the call or the expression that calls, is NULL to choose by the number of
// arguments and the object alone.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::ChooseTemplate(CArrayCPPTemplates* papcCandidates, ECPPCalledObject eObject, CArraySyntax* papcExplicit, CCPPSyntax* pcCall, CArraySyntax* papcArguments, bool bUserDefined)
{
	CCPPCandidates		cTaken;
	CArrayCPP65Types	apsParameters;
	CArrayCPPTemplates	apcBest;
	CArraySyntax		apcNone;
	SCPPObjectParameter	sObject;
	CCPPTemplate*		pcTemplate;
	size				uiArguments;
	size				i;

	mpcUnit->GetStatistics()->Count(CPPCC_ChooseTemplate);
	mbAmbiguousTemplate = false;
	if (papcCandidates->NumElements() <= 1)
	{
		return (papcCandidates->NumElements() == 1) ? papcCandidates->GetPtr(0) : NULL;
	}
	apcNone.Init();
	papcArguments = pcCall ? papcArguments : &apcNone;
	uiArguments = papcArguments->NumElements();
	cTaken.Init(uiArguments);
	apsParameters.Init();
	for (i = 0; i < papcCandidates->NumElements(); i++)
	{
		pcTemplate = papcCandidates->GetPtr(i);
		while (apsParameters.NumElements() < (cTaken.NumElements() + 1) * uiArguments)
		{
			apsParameters.Add(NULL);
		}
		sObject = ObjectParameter(pcTemplate);
		if (sObject.Takes(eObject) && (!pcCall || TemplateTakes(pcTemplate, papcExplicit, papcArguments, pcCall, cTaken.NextRanks(), (uiArguments > 0) ? apsParameters.Get(cTaken.NumElements() * uiArguments) : NULL, bUserDefined)))
		{
			cTaken.Add(NULL, pcTemplate);
		}
	}
	apcBest.Init();
	KeepBestTemplates(&cTaken, &apsParameters, papcArguments, eObject, pcCall, &apcBest);
	mbAmbiguousTemplate = pcCall && (apcBest.NumElements() > 1);
	pcTemplate = (apcBest.NumElements() > 0) ? apcBest.GetPtr(0) : papcCandidates->GetPtr(0);
	apcBest.Kill();
	apsParameters.Kill();
	cTaken.Kill();
	apcNone.Kill();
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// The best of the templates that take a call's object and arguments
// (pcTaken): the ones no other's convert better (CompareTemplates, as plain
// overloads are ranked), as CObjects::Get<M>(OIndex) and Get<M>(const char*)
// differ only in their parameter's type, and none that converts them as
// well is more specialised than (IsMoreSpecialised: f(T*) before f(T) for a
// pointer).  Several left are as good: the call is ambiguous, unless there is
// no call (pcNode is NULL).  [over.match.best] 1, [temp.func.order] 5
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::KeepBestTemplates(CCPPCandidates* pcTaken, CArrayCPP65Types* papsParameters, CArraySyntax* papcArguments, ECPPCalledObject eObject, CCPPSyntax* pcNode, CArrayCPPTemplates* papcBest)
{
	size	i;
	size	j;
	bool	bBest;
	bool	bCrossed;
	int		iCompared;

	for (i = 0; i < pcTaken->NumElements(); i++)
	{
		bBest = true;
		for (j = 0; bBest && (j < pcTaken->NumElements()); j++)
		{
			if (i != j)
			{
				iCompared = CompareTemplates(pcTaken, papsParameters, j, i, papcArguments, eObject, &bCrossed);
				bBest = (iCompared <= 0) && !(pcNode && (iCompared == 0) && !bCrossed && IsMoreSpecialised(pcTaken->GetTemplate(j), pcTaken->GetTemplate(i), papcArguments->NumElements(), pcNode, true));
			}
		}
		if (bBest)
		{
			papcBest->Add(pcTaken->GetTemplate(i));
		}
	}
	if (papcBest->NumElements() == 0)
	{
		//Each is worse than another: no one is best.
		for (i = 0; i < pcTaken->NumElements(); i++)
		{
			papcBest->Add(pcTaken->GetTemplate(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template of papcCandidates that takes the arguments of a call that
// isn't written as one, an operator's or a constructor's (ChooseTemplate),
// *pbAmbiguous if another takes them as well.  The call it may be found for,
// which has its own (mbAmbiguousTemplate), isn't told.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::BestTemplate(CArrayCPPTemplates* papcCandidates, ECPPCalledObject eObject, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool* pbAmbiguous, bool bUserDefined)
{
	CArraySyntax	apcNone;
	CCPPTemplate*	pcTemplate;
	bool			bAmbiguousTemplate;

	bAmbiguousTemplate = mbAmbiguousTemplate;
	apcNone.Init();
	pcTemplate = ChooseTemplate(papcCandidates, eObject, papcExplicit, pcNode, papcArguments ? papcArguments : &apcNone, bUserDefined);
	apcNone.Kill();
	*pbAmbiguous = mbAmbiguousTemplate;
	mbAmbiguousTemplate = bAmbiguousTemplate;
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps only the templates no other is more specialised than, of those a
// function's type is given for.  [temp.func.order], [over.over] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPOverloads::MostSpecialised(CArrayCPPTemplates* papcTemplates, size uiArguments, CCPPSyntax* pcNode)
{
	CArrayCPPTemplates	apcKept;
	CCPPTemplate*		pcTemplate;
	CCPPTemplate*		pcOther;
	size				i;
	size				j;
	bool				bLess;

	apcKept.Init();
	for (i = 0; i < papcTemplates->NumElements(); i++)
	{
		pcTemplate = papcTemplates->GetPtr(i);
		bLess = false;
		for (j = 0; !bLess && (j < papcTemplates->NumElements()); j++)
		{
			pcOther = papcTemplates->GetPtr(j);
			bLess = (pcOther != pcTemplate) && IsMoreSpecialised(pcOther, pcTemplate, uiArguments, pcNode, false);
		}
		if (!bLess)
		{
			apcKept.Add(pcTemplate);
		}
	}
	if (apcKept.NumElements() > 0)
	{
		papcTemplates->ReInit();
		for (i = 0; i < apcKept.NumElements(); i++)
		{
			papcTemplates->Add(apcKept.GetPtr(i));
		}
	}
	apcKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcFirst is more specialised than pcSecond for a call's first
// uiArguments parameters, or for all a function's type has where it is no
// call (bCall).  [temp.deduct.partial] 10, 11
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsMoreSpecialised(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, size uiArguments, CCPPSyntax* pcNode, bool bCall)
{
	if (!AtLeastAsSpecialised(pcFirst, pcSecond, uiArguments, pcNode, bCall))
	{
		return false;
	}
	//As specialised as each other, f(T) is before f(T, U...).
	//noinspection SwappedArguments: it is asked the other way round as well.
	return !AtLeastAsSpecialised(pcSecond, pcFirst, uiArguments, pcNode, bCall) || (EndsWithPackAfter(pcSecond, uiArguments) && !EndsWithPackAfter(pcFirst, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcFirst is at least as specialised as pcSecond for a call's
// first uiArguments parameters: pcSecond's template parameters can be
// deduced from pcFirst's parameter types, with pcFirst's own template
// parameters standing for types and templates of their own (BindAsItself), so that
// pcSecond's parameters are then those types.  A pack of pcFirst's is one
// type of its pattern (A*...), and deduces no parameter of pcSecond's that
// isn't a pack (f(T) before f(T...)).  Of two references deduced from each other, an lvalue
// reference is the more specialised, then the more const or volatile one
// (f(const T&) before f(T&)).  Conversion functions are compared by the
// types they convert to.  A parameter of pcSecond's that its types don't
// name, as R in R f(T), needs nothing deduced for a call (StandIns); where
// a function's address is taken it makes pcSecond the more specialised, as
// in g++.
// [temp.deduct.partial] 3, 8, 9, 11
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::AtLeastAsSpecialised(CCPPTemplate* pcFirst, CCPPTemplate* pcSecond, size uiArguments, CCPPSyntax* pcNode, bool bCall)
{
	CArrayCPP65Types		apsFirst;
	CArrayCPP65Types		apsSecond;
	CArrayCPP65Types		apsDeduce;
	CCPPTemplateArguments*	pcBindings;
	CCPPDeduction			cDeduction;
	CChars					szArguments;
	SCPP65Type*				psFirst;
	SCPP65Type*				psSecond;
	size					uiFirstPack;
	size					uiSecondPack;
	size					i;
	bool					bResult;
	CCPPSyntaxTypeId*		pcConversion;

	pcConversion = ConversionType(pcSecond);
	mpcDiagnostics->BeginTrial();
	apsFirst.Init();
	apsSecond.Init();
	szArguments.Init();
	pcBindings = mpcUnit->GetInstantiator()->BindAsItself(pcFirst->mpcDeclaration, &szArguments, pcNode, true, true);
	bResult = pcBindings && TemplateParameterTypes(pcFirst, pcBindings, uiArguments, &apsFirst, &uiFirstPack);
	szArguments.Clear();
	if (bResult)
	{
		//Deduced from the types referred to, without their own const and volatile.  [temp.deduct.partial] 5, 7
		apsDeduce.Init();
		for (i = 0; i < apsFirst.NumElements(); i++)
		{
			apsDeduce.Add(apsFirst.GetPtr(i)->WithoutReference()->Unqualified());
		}
		cDeduction.Init(mpcUnit, pcSecond);
		if (pcConversion)
		{
			cDeduction.DeduceConversion(pcConversion, apsDeduce.GetPtr(0));
		}
		else
		{
			cDeduction.Deduce(&apsDeduce, NULL);
		}
		apsDeduce.Kill();
		if (bCall)
		{
			cDeduction.StandIns();
		}
		pcBindings = mpcUnit->GetArgumentBinder()->BindArguments(pcSecond, NULL, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
		bResult = pcBindings && !DeducesFromPack(pcFirst, cDeduction.GetTypes());
		cDeduction.Kill();
		bResult = bResult && TemplateParameterTypes(pcSecond, pcBindings, uiArguments, &apsSecond, &uiSecondPack);
	}
	if (bResult)
	{
		//The types of pcFirst's pack are for one of pcSecond's.  [temp.deduct.partial] 8
		bResult = (apsSecond.NumElements() == apsFirst.NumElements()) && ((uiFirstPack >= apsFirst.NumElements()) || (uiSecondPack <= uiFirstPack));
	}
	for (i = 0; bResult && (i < apsFirst.NumElements()); i++)
	{
		//A parameter taken by value takes its argument's type without its own const.  [temp.deduct.partial] 7
		psFirst = apsFirst.GetPtr(i);
		psSecond = apsSecond.GetPtr(i);
		bResult = psSecond->WithoutReference()->Unqualified()->Same(psFirst->WithoutReference()->Unqualified());
		if (bResult && psFirst->IsReference() && psSecond->IsReference())
		{
			if (psFirst->IsRvalueReference() && psSecond->IsLvalueReference())
			{
				bResult = false;
			}
			else if (psFirst->IsRvalueReference() == psSecond->IsRvalueReference())
			{
				bResult = psFirst->psBase->HasQualifiersOf(psSecond->psBase);
			}
		}
	}
	szArguments.Kill();
	apsSecond.Kill();
	apsFirst.Kill();
	return mpcDiagnostics->EndTrial() && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function template's last parameter is a pack, and comes after
// the ones a call's uiArguments are for.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::EndsWithPackAfter(CCPPTemplate* pcTemplate, size uiArguments)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;

	pcSuffix = pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->GetFunctionSuffix() : NULL;
	return pcSuffix && (pcSuffix->macpParameters.NumElements() > uiArguments) && pcSuffix->EndsWithPack();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter that isn't a pack was deduced as an element of one of
// pcFirst's packs, bound to itself (IsPackElement): Box<T> from Box<A...>.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::DeducesFromPack(CCPPTemplate* pcFirst, CArrayCPP65Types* papsDeduced)
{
	size	i;

	for (i = 0; i < papsDeduced->NumElements(); i++)
	{
		if (mpcUnit->GetInstantiator()->IsPackElement(papsDeduced->GetPtr(i), pcFirst->mpcDeclaration))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a conversion function template converts to, as it is written, or
// NULL for any other template.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTypeId* CCPPOverloads::ConversionType(CCPPTemplate* pcTemplate)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = pcTemplate->FunctionDeclarator();
	return (pcDeclarator && pcDeclarator->GetName() && (pcDeclarator->GetName()->GetLast()->meKind == CPPNC_Conversion)) ? pcDeclarator->GetName()->GetLast()->mpcType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The types of a function template's first uiArguments parameters with
// its template parameters bound as pcBindings says, those of the class it is
// a member of as they are there, or the type a conversion function converts to.  A function parameter pack is as many as its packs
// have; *puiPack is where it starts, or past them all.  False if one can't be
// worked out.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::TemplateParameterTypes(CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcBindings, size uiArguments, CArrayCPP65Types* papsTypes, size* puiPack)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPSyntaxTypeId*			pcConversion;
	SCPP65Type*					psType;
	size						i;
	bool						bResult;

	*puiPack = ARRAY_ELEMENT_NOT_FOUND;
	pcSuffix = pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->GetFunctionSuffix() : NULL;
	if (!pcSuffix)
	{
		return false;
	}
	//A member template's class is the instance it is in, wherever the call is.
	pcBindings->mpcOuter = pcTemplate->ClassAround() ? mpcUnit->GetInstantiator()->MemberTemplateClassBindings(pcTemplate) : mpcUnit->GetContext()->GetBindings();
	mpcUnit->GetContext()->EnterBindings(pcBindings);
	bResult = true;
	pcConversion = ConversionType(pcTemplate);
	if (pcConversion)
	{
		psType = mpcUnit->GetDeclarators()->GetType(pcConversion->mpcSpecifiers, pcConversion->mpcDeclarator, pcConversion);
		bResult = psType != NULL;
		if (bResult)
		{
			papsTypes->Add(psType);
		}
	}
	for (i = 0; bResult && (i < uiArguments) && (i < pcSuffix->macpParameters.NumElements()); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		if (pcParameter->mpcDeclarator && pcParameter->mpcDeclarator->IsPack() && (*puiPack == ARRAY_ELEMENT_NOT_FOUND))
		{
			*puiPack = papsTypes->NumElements();
		}
		bResult = mpcUnit->GetDeclarators()->ParameterDeclares(pcParameter, papsTypes);
	}
	mpcUnit->GetContext()->LeaveBindings();
	pcBindings->mpcOuter = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The function template that an explicit specialisation or an explicit
// instantiation (pcDeclarator, with the template arguments papcExplicit, or
// NULL) is of: of those overloaded with pcAny, the most specialised with an
// instance of the type declared.  pcAny if that type isn't known yet, as an
// auto function's isn't, and NULL if none has.  [temp.deduct.decl] 1, 2
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::DeclaredTemplate(CCPPTemplate* pcAny, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CArraySyntax* papcExplicit)
{
	CCPPTemplate*	pcTemplate;
	SCPP65Type*		psFunction;

	mpcDiagnostics->BeginSilent();
	mpcUnit->GetContext()->EnterBindings(pcAny->mpcClass ? pcAny->mpcClass->mpcBindings : NULL);
	psFunction = mpcUnit->GetDeclarators()->GetDeclaredFunctionType(pcSpecifiers, pcDeclarator);
	mpcUnit->GetContext()->LeaveBindings();
	pcTemplate = (psFunction && psFunction->IsFunction()) ? TemplateOfType(pcAny, psFunction, papcExplicit, pcDeclarator, NULL) : pcAny;
	mpcDiagnostics->EndSilent();
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// The function template that an instance of the type psFunction, with the
// template arguments papcExplicit (NULL for none), is of: of those
// overloaded with pcAny, the most specialised that has one.  NULL if none
// has.  pszArguments, if it isn't NULL, is given the instance's arguments,
// mangled.  Asked in silent code.  [temp.deduct.decl] 1, 2
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::TemplateOfType(CCPPTemplate* pcAny, SCPP65Type* psFunction, CArraySyntax* papcExplicit, CCPPSyntax* pcNode, CChars* pszArguments)
{
	CArrayCPPTemplates	apcTemplates;
	CCPPTemplate*		pcTemplate;
	size				i;

	apcTemplates.Init();
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (IsOverloadedWith(pcTemplate, pcAny) && HasInstanceOf(pcTemplate, psFunction, papcExplicit, pcNode, NULL))
		{
			apcTemplates.Add(pcTemplate);
		}
	}
	if (apcTemplates.NumElements() > 1)
	{
		MostSpecialised(&apcTemplates, psFunction->papsParameters->NumElements(), pcNode);
	}
	pcTemplate = (apcTemplates.NumElements() > 0) ? apcTemplates.GetPtr(0) : NULL;
	apcTemplates.Kill();
	if (pcTemplate && pszArguments)
	{
		HasInstanceOf(pcTemplate, psFunction, papcExplicit, pcNode, pszArguments);
	}
	return pcTemplate;
}


//////////////////////////////////////////////////////////////////////////
//
// A template of the operator, or literal operator, that is explicitly
// specialised: it has no symbol, and is one of its operator in the namespace
// the specialisation names or is in.
//
//////////////////////////////////////////////////////////////////////////
CCPPTemplate* CCPPOverloads::OperatorTemplate(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxNameComponent*	pcQualifier;
	CCPPSyntaxName*				pcName;
	CCPPScope*					pcNamespace;
	CCPPScope*					pcScope;
	int64						lliName;
	CCPPTemplate*				pcTemplate;
	size						i;

	pcName = pcDeclarator->GetName();
	pcQualifier = pcName->GetQualifier();
	pcNamespace = (pcQualifier && pcQualifier->mpcSymbol) ? pcQualifier->mpcSymbol->mpcMembers : mpcUnit->GetContext()->GetNamespace();
	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (pcTemplate->mpcSymbol || pcTemplate->mbHidden || !IsOperatorTemplate(pcTemplate, lliName))
		{
			continue;
		}
		//One of an inline namespace is specialised as if it were of the namespace around it.  [namespace.def] 8
		for (pcScope = pcTemplate->mpcNamespace; pcScope && (pcScope != pcNamespace) && pcScope->mbInline; pcScope = pcScope->mpcParent->GetNamespace())
		{
		}
		if (pcScope == pcNamespace)
		{
			return pcTemplate;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two function templates have one name in one scope.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::IsOverloadedWith(CCPPTemplate* pcTemplate, CCPPTemplate* pcOther)
{
	if (pcTemplate->IsOperatorOfNamespace() && pcOther->IsOperatorOfNamespace())
	{
		return (pcTemplate->mpcNamespace == pcOther->mpcNamespace) && IsOperatorTemplate(pcTemplate, mpcUnit->GetFunctionName(pcOther->FunctionDeclarator()->GetName()->GetLast()));
	}
	return pcTemplate->IsNamedAs(pcOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function template has an instance of the type psFunction, with
// the explicit arguments and those deduced from its parameters, which
// pszArguments is given mangled, if it isn't NULL.  The instance isn't made.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::HasInstanceOf(CCPPTemplate* pcTemplate, SCPP65Type* psFunction, CArraySyntax* papcExplicit, CCPPSyntax* pcNode, CChars* pszArguments)
{
	CCPPTemplateArguments*	pcBindings;
	CArrayCPP65Types		apsArguments;
	CCPPDeduction			cDeduction;
	SCPP65Type*				psInstance;
	CChars					szArguments;
	size					i;

	apsArguments.Init();
	for (i = 0; i < psFunction->papsParameters->NumElements(); i++)
	{
		apsArguments.Add(psFunction->papsParameters->GetPtr(i)->WithoutReference());
	}
	cDeduction.Init(mpcUnit, pcTemplate);
	cDeduction.Deduce(&apsArguments, NULL);
	cDeduction.DeduceReturned(psFunction);
	apsArguments.Kill();
	szArguments.Init();
	pcBindings = mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, papcExplicit, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
	if (pszArguments)
	{
		pszArguments->Append(&szArguments);
	}
	szArguments.Kill();
	cDeduction.Kill();
	if (!pcBindings)
	{
		return false;
	}
	pcBindings->mpcOuter = pcTemplate->ClassAround() ? mpcUnit->GetInstantiator()->MemberTemplateClassBindings(pcTemplate) : NULL;
	mpcUnit->GetContext()->EnterBindings(pcBindings);
	psInstance = mpcUnit->GetDeclarators()->GetDeclaredFunctionType(pcTemplate->FunctionSpecifiers(), pcTemplate->FunctionDeclarator());
	mpcUnit->GetContext()->LeaveBindings();
	return psInstance && psInstance->IsFunction() && psInstance->Same(psFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call with papcArguments (and the explicit template arguments
// papcExplicit) can use pcTemplate: its parameters can be deduced and bound, each
// parameter whose argument is a pointer to a member function is of that
// argument's type, and every other argument converts to its parameter, by a
// constructor or a conversion function only if bUserDefined.  aiRanks
// (one per argument, may be NULL) gets each conversion's rank (ConversionRank).
// Nothing is reported; a template the call can't use is passed over.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPOverloads::TemplateTakes(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode, int* aiRanks, SCPP65Type** apsParameters, bool bUserDefined)
{
	CArrayCPP65Types			apsArguments;
	CCPPDeduction				cDeduction;
	CChars						szArguments;
	CCPPTemplateArguments*		pcBindings;
	CCPPTemplateArguments*		pcClassBindings;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxParameter*		pcParameter;
	CArrayCPP65Types			apsDeclared;
	SCPP65Type*					psArgument;
	SCPP65Type*					psParameter;
	CCPPFunction*				pcInstance;
	SCPPSubstitution			sSubstitution;
	size						uiParameters;
	bool						bTakes;
	int							iRank;
	size						i;

	for (i = 0; aiRanks && (i < papcArguments->NumElements()); i++)
	{
		aiRanks[i] = CPPCR_Exact;
	}

	//A failure here is not one of the quiet code around it.
	mpcDiagnostics->BeginTrial();
	sSubstitution = { pcTemplate, pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->mpcParent : NULL, NULL };
	mpcUnit->GetContext()->EnterSubstitution(&sSubstitution);
	apsArguments.Init();
	pcBindings = NULL;
	bTakes = !pcTemplate->mpcClass || mpcUnit->GetInstantiator()->DefineMemberTemplate(pcTemplate);
	if (bTakes)
	{
		for (i = 0; i < papcArguments->NumElements(); i++)
		{
			apsArguments.Add(mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(i)));
		}
		//A member template's parameters may name its class's (f(void (M::*)(S*)) in a class template of S).
		pcClassBindings = pcTemplate->ClassAround() ? mpcUnit->GetInstantiator()->MemberTemplateClassBindings(pcTemplate) : NULL;
		if (pcClassBindings)
		{
			mpcUnit->GetContext()->EnterBindings(pcClassBindings);
		}
		cDeduction.Init(mpcUnit, pcTemplate);
		cDeduction.Deduce(&apsArguments, papcArguments);
		bTakes = !cDeduction.HasConflict() || papcExplicit;
		szArguments.Init();
		pcBindings = mpcUnit->GetArgumentBinder()->BindArguments(pcTemplate, papcExplicit, cDeduction.GetTypes(), &szArguments, pcNode, cDeduction.GetValues(), cDeduction.GetPacks());
		szArguments.Kill();
		cDeduction.Kill();
		if (pcClassBindings)
		{
			mpcUnit->GetContext()->LeaveBindings();
		}
		bTakes = bTakes && (pcBindings != NULL);
	}

	if (bTakes)
	{
		//The parameters' types are worked out as InstantiateFunction declares them.
		if (pcTemplate->ClassAround())
		{
			pcBindings->mpcOuter = mpcUnit->GetInstantiator()->MemberTemplateClassBindings(pcTemplate);
		}
		else
		{
			pcBindings->mpcOuter = mpcUnit->GetContext()->GetBindings();
		}
		mpcUnit->GetContext()->EnterBindings(pcBindings);
		pcSuffix = pcTemplate->FunctionDeclarator() ? pcTemplate->FunctionDeclarator()->GetFunctionSuffix() : NULL;
		apsDeclared.Init();
		for (i = 0; bTakes && pcSuffix && (i < pcSuffix->macpParameters.NumElements()); i++)
		{
			//A parameter the call leaves to its default argument has a type that can be formed too, or the template
			//is passed over: F(T t, typename T::X* = 0) for a T without X.  [temp.deduct] 8
			pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
			bTakes = mpcUnit->GetDeclarators()->ParameterDeclares(pcParameter, &apsDeclared) && ((apsDeclared.NumElements() <= apsArguments.NumElements()) || !pcParameter->mpcDeclarator || !pcParameter->mpcDeclarator->IsPack());
		}
		uiParameters = apsDeclared.NumElements();
		bTakes = bTakes && pcSuffix && ((apsArguments.NumElements() <= uiParameters) || pcSuffix->mbVariadic);
		for (i = 0; bTakes && (i < uiParameters) && (i < apsArguments.NumElements()); i++)
		{
			psArgument = apsArguments.GetPtr(i);
			psParameter = apsDeclared.GetPtr(i);
			if (!psArgument)
			{
				continue;
			}
			psArgument = psArgument->WithoutReference();
			if (psArgument->IsMemberPointer() && psArgument->psBase && psArgument->psBase->IsFunction())
			{
				bTakes = psParameter->Equals(psArgument);
				continue;
			}
			iRank = ConversionRank(psParameter, apsArguments.GetPtr(i), papcArguments->GetPtr(i), bUserDefined);
			bTakes = iRank != CPPCR_None;
			if (aiRanks)
			{
				aiRanks[i] = iRank;
			}
			if (apsParameters)
			{
				apsParameters[i] = psParameter;
			}
		}
		apsDeclared.Kill();

		//An argument f(...) takes is the worst match there is.  [over.ics.ellipsis]
		for (i = uiParameters; aiRanks && pcSuffix && pcSuffix->mbVariadic && (i < papcArguments->NumElements()); i++)
		{
			aiRanks[i] = CPPCR_Ellipsis;
		}

		//The function's type, what it returns too, must be one with these arguments, or it is passed over (SFINAE:
		//typename EnableIf<B, int>::Type f(T) where B is false, or auto f(T t) -> decltype(t.m) for a T without
		//m).  [temp.deduct] 8
		pcSpecifiers = pcTemplate->FunctionSpecifiers();
		if (bTakes && pcSpecifiers && pcSpecifiers->mpcType && !(pcSuffix && pcSuffix->mpcTrailingReturn))
		{
			bTakes = mpcUnit->GetDeclarators()->GetType(pcSpecifiers, pcTemplate->FunctionDeclarator(), pcNode) != NULL;
		}
		mpcUnit->GetContext()->LeaveBindings();
		if (!pcTemplate->ClassAround())
		{
			pcBindings->mpcOuter = NULL;
		}
		if (bTakes && pcSuffix && pcSuffix->mpcTrailingReturn)
		{
			//A trailing return type names the parameters (decltype(t.m)): the instance is declared to work it out.
			pcInstance = mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, papcArguments, pcNode);
			bTakes = pcInstance && pcInstance->mpsReturn;
		}
	}
	apsArguments.Kill();
	mpcUnit->GetContext()->LeaveSubstitution();
	bTakes = mpcDiagnostics->EndTrial() && bTakes;
	return bTakes;
}


size CCPPCandidates::NumElements(void) const { return masCandidates.NumElements(); }
