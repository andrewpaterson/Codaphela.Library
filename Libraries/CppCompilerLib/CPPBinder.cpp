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
#include "CPPBinder.h"
#include "CPPSyntaxEnums.h"
#include "CPPClassLayout.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBoundCall::Init(void)
{
	meHow = CPPBC_Failed;
	mpcCallee = NULL;
	mpcName = NULL;
	mlliName = -1;
	mpcFunction = NULL;
	mpapcArguments = NULL;
	mpcObject = NULL;
	mpcClass = NULL;
	mpcQualifier = NULL;
	mbArrow = false;
	mbVirtual = false;
	mpcLeft = NULL;
	mpcRight = NULL;
	mbOwnOnly = false;
	mpcBindings = NULL;
	mpcIn = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcContext = pcUnit->GetContext();
	mpcTypes = pcUnit->GetTypes();
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcTypeChecker = pcUnit->GetTypeChecker();
	mcOverloads.Init(pcUnit);
	mcAccess.Init(pcUnit);
	mcNames.Init(pcUnit, this);
	mcBound.Init();
	mcOperators.Init();
	mapcSizedDeallocations[0] = NULL;
	mapcSizedDeallocations[1] = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::Kill(void)
{
	mcOperators.Kill();
	mcBound.Kill();
	mcOverloads.Kill();
	mcNames.Kill();
	mpcTypeChecker = NULL;
	mpcTokeniser = NULL;
	mpcTypes = NULL;
	mpcContext = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPNames* CCPPBinder::GetNames(void) { return &mcNames; }
CCPPAccess* CCPPBinder::GetAccess(void) { return &mcAccess; }


//////////////////////////////////////////////////////////////////////////
//
// It calls the member function chosen, on its object: a virtual one through
// the vtable, bVirtual; or, of the assignment the compiler declares for a
// class, assigns as that does.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBoundCall::SetMember(CCPPFunction* pcFunction, bool bVirtual)
{
	if (pcFunction->IsImplicitAssignment())
	{
		meHow = CPPBC_ImplicitAssignment;
		mpcQualifier = pcFunction->mpcClass;
		mpcFunction = NULL;
		mbVirtual = false;
		return;
	}
	meHow = CPPBC_Member;
	mpcFunction = pcFunction;
	mbVirtual = bVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
// What a CPPBC_ImplicitAssignment assigns: the call's argument, or the right
// of =.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPBoundCall::GetAssigned(void)
{
	return mpapcArguments ? mpapcArguments->GetPtr(0) : mpcRight;
}


//////////////////////////////////////////////////////////////////////////
//
// The function chosen for a call or an operator must be one that may be
// named there, for the object it is called on.  If it isn't the call has
// failed, so that it is bound again, and the error reported again, when its
// errors are wanted.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::CheckAccess(CCPPBoundCall* pcBound, CCPPSyntax* pcNode)
{
	bool	bReached;

	if ((pcBound->meHow == CPPBC_Failed) || !pcBound->mpcFunction)
	{
		return;
	}
	if (pcBound->mpcObject || pcBound->mpcLeft)
	{
		bReached = ReachesFunction(pcBound->mpcFunction, pcBound->mpcClass, pcNode);
	}
	else
	{
		//X::f() is called on this, whatever class it is named in.
		bReached = mcAccess.CheckFunction(pcBound->mpcFunction, pcBound->mpcClass, pcNode);
	}
	if (!bReached)
	{
		pcBound->meHow = CPPBC_Failed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the call is, in *pcBound.  False if it can't be made (CPPBC_Failed).  Its
// arguments are the bound call's: the node's own, or with their pack expansions
// expanded (CCPPPacks::ExpandArguments).  bReport when the
// errors of a call that failed before are wanted again (the type checker's, which
// ReportTypeOf reports); without it a failure is as it was remembered.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::Bind(CCPPSyntaxCallExpression* pcCall, CCPPBoundCall* pcBound, bool bReport)
{
	CCPPBoundCall*	pcRemembered;

	mpcUnit->GetStatistics()->Count(CPPCC_BoundCalls);
	pcRemembered = mcBound.Get((int64)(size)pcCall);
	if (pcRemembered && (pcRemembered->mpcBindings == mpcContext->GetBindings()) && (pcRemembered->mpcIn == mpcContext->GetFunction()))
	{
		if ((pcRemembered->meHow != CPPBC_Failed) || !bReport)
		{
			*pcBound = *pcRemembered;
			return pcBound->meHow != CPPBC_Failed;
		}
	}

	mpcUnit->GetStatistics()->Count(CPPCC_BoundCallsResolved);
	pcBound->Init();
	pcBound->mpcBindings = mpcContext->GetBindings();
	pcBound->mpcIn = mpcContext->GetFunction();
	pcBound->mpapcArguments = mpcUnit->GetPacks()->ExpandArguments(&pcCall->macpArguments);
	if (pcBound->mpapcArguments)
	{
		Resolve(pcCall, pcBound);
		if ((pcBound->meHow != CPPBC_Failed) && pcBound->mpcFunction && pcBound->mpcFunction->mbDeleted && pcBound->mpcFunction->mpcTemplate)
		{
			//A deleted function template's instance was the best match (one that is no template's is refused where it
			//is chosen, CCPPOverloads::FindFunction).  [dcl.fct.def.delete] 2
			mpcDiagnostics->ErrorOnce(pcCall, "The function chosen is deleted");
			pcBound->meHow = CPPBC_Failed;
		}
		CheckAccess(pcBound, pcCall);
		if ((pcBound->meHow == CPPBC_Function) && pcBound->mpcFunction && !pcBound->mpcFunction->mpcTemplate)
		{
			pcBound->mpapcArguments = mpcUnit->GetFunctionDeclarer()->WithBlockDefaults(pcBound->mpcName, pcBound->mpcFunction, pcBound->mpapcArguments, pcCall);
		}
	}
	else
	{
		pcBound->mpapcArguments = &pcCall->macpArguments;
	}
	mcBound.Put((int64)(size)pcCall, pcBound);
	return pcBound->meHow != CPPBC_Failed;
}


//////////////////////////////////////////////////////////////////////////
//
// The call is to pcFunction, which pcName (NULL where nothing is written) names.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::BindFunction(CCPPBoundCall* pcBound, CCPPSyntaxName* pcName, CCPPFunction* pcFunction)
{
	mpcUnit->GetCheck()->Resolved(pcName, pcFunction);
	pcBound->meHow = CPPBC_Function;
	pcBound->mpcFunction = pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The cascade.  pcBound->meHow is CPPBC_Failed until something else is found.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::Resolve(CCPPSyntaxCallExpression* pcCall, CCPPBoundCall* pcBound)
{
	CCPPSyntax*					pcCallee;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CArraySyntax*				papcExplicit;
	CCPPSymbol*					pcSymbol;
	CCPPFunction*				pcFunction;
	CCPPClass*					pcInClass;
	CCPPFunction*				pcInstance;
	CCPPSymbol*					pcDeclaration;
	CCPPTemplate*				pcTemplate;
	size						uiErrors;
	bool						bInlineMemcpy;
	bool						bOperatorTemplate;
	bool						bAmbiguous;
	bool						bFunctionTakes;
	int64						lliName;

	pcCallee = pcCall->mpcCallee->WithoutParentheses();
	pcBound->mpcCallee = pcCallee;
	if (pcCallee->GetKind() == CPPS_MemberExpression)
	{
		ResolveMember(pcCall, pcBound);
		return;
	}
	if (IsMemberPointerAccess(pcCallee))
	{
		pcBound->meHow = CPPBC_MemberPointer;
		return;
	}
	pcSymbol = NULL;
	pcName = NULL;
	pcComponent = NULL;
	if (pcCallee->GetKind() == CPPS_IdExpression)
	{
		pcName = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName;
		pcSymbol = pcName->mpcSymbol;
		pcComponent = pcName->GetLast();
		pcBound->mpcName = pcName;
		if (pcName->IsQualifiedByClass())
		{
			ResolveMember(pcCall, pcBound);
			return;
		}
	}
	pcInClass = mpcUnit->GetClosures()->MemberClass();

	//In a class but not in its member functions (sizeof(test<T>(0)) in an enumerator), a member's name is its member.
	//(N::f() and ::f(), here and below, are never one: a namespace qualifies them.  [namespace.qual] 1)
	if (pcName && !pcName->IsQualified() && !pcInClass && mcNames.MemberScopeClass(pcSymbol))
	{
		ResolveMember(pcCall, pcBound);
		return;
	}

	//f<Arguments>(...) and f(...) for a function template; in a member function it may be a member template.
	if (pcSymbol && (pcSymbol->meKind == CPPSK_FunctionTemplate))
	{
		pcBound->mlliName = pcSymbol->mlliName;
		if (pcInClass && !pcName->IsQualified() && (mcOverloads.FindMemberTemplate(pcInClass, pcSymbol->mlliName, pcBound->mpapcArguments->NumElements()) || mcNames.HasMember(pcInClass, pcSymbol->mlliName)))
		{
			ResolveMember(pcCall, pcBound);
			return;
		}
		papcExplicit = (pcComponent && pcComponent->mbTemplateArguments) ? &pcComponent->macpTemplateArguments : NULL;

		//A function of the name that isn't a template's, and takes the arguments as they are, is the better match
		//than any template's instance.  [over.match.best] 2.4
		pcFunction = NULL;
		bFunctionTakes = false;
		if (!papcExplicit)
		{
			mpcDiagnostics->BeginSilentTrial();
			pcFunction = mcOverloads.FindNamedFunction(pcName, pcSymbol->mlliName, pcBound->mpapcArguments, pcCall);
			bFunctionTakes = mcOverloads.mbFunctionTakes;
			mpcDiagnostics->EndSilentTrial();
			if (pcFunction && TakesAsTheyAre(pcFunction, pcBound->mpapcArguments))
			{
				BindFunction(pcBound, pcName, pcFunction);
				return;
			}
		}
		mcOverloads.mbAmbiguousTemplate = false;
		pcTemplate = mcOverloads.GetCallTemplate(pcSymbol, pcSymbol->mlliName, pcCall, pcBound->mpapcArguments, papcExplicit);
		if (!pcTemplate)
		{
			mpcDiagnostics->Error(pcCallee, "The function template has not been defined");
			return;
		}
		bAmbiguous = mcOverloads.mbAmbiguousTemplate;
		if (bAmbiguous && !bFunctionTakes)
		{
			mpcDiagnostics->Error(pcCallee, "The call is ambiguous: function templates that take the arguments as well as each other, neither more specialised");
			return;
		}
		if (bFunctionTakes && !mcOverloads.TemplateTakes(pcTemplate, papcExplicit, pcBound->mpapcArguments, pcCall, NULL))
		{
			//The template can't be used with the arguments (SFINAE: a default template argument or the function's
			//type fails), so the function that takes them converted is.  [temp.deduct] 8
			pcInstance = NULL;
		}
		else
		{
			pcInstance = mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, pcBound->mpapcArguments, pcCall);
			if (!pcInstance)
			{
				return;
			}
		}
		pcFunction = bFunctionTakes ? mcOverloads.ChooseWithInstance(pcName, pcSymbol->mlliName, pcBound->mpapcArguments, pcCall, pcInstance, bAmbiguous) : pcInstance;
		if (!pcFunction)
		{
			return;
		}
		BindFunction(pcBound, pcName, pcFunction);
		return;
	}

	//f() in a member function may be a member, even when the parser could not resolve it in a template: unless a block
	//declares it, which hides the member.  [basic.scope.hiding] 1
	lliName = pcSymbol ? pcSymbol->mlliName : mpcUnit->GetFunctionName(pcComponent);
	pcBound->mlliName = lliName;
	bOperatorTemplate = !pcSymbol && pcInClass && pcComponent && (pcComponent->meKind == CPPNC_Operator) && mcOverloads.FindMemberTemplate(pcInClass, lliName, pcBound->mpapcArguments->NumElements());
	if (!mpcUnit->GetFunctionDeclarer()->BlockDeclarations(pcName, pcCall) && pcName && !pcName->IsQualified() && pcInClass && (!pcSymbol || (pcSymbol->meKind == CPPSK_Function)) && ((pcComponent->meKind == CPPNC_Conversion) || bOperatorTemplate || (lliName == CPP_OPERATOR_NAME(CT_Assignment)) || mcNames.HasMember(pcInClass, lliName)))
	{
		ResolveMember(pcCall, pcBound);
		return;
	}
	if (pcName && !pcName->IsQualified() && pcSymbol && (pcSymbol->meKind == CPPSK_Function) && mcNames.MemberScopeClass(pcSymbol))
	{
		//A member function of a class the function's class is nested in (or the function is a friend in): one of its
		//static members, with no object.  [class.nest] 1
		ResolveMember(pcCall, pcBound);
		return;
	}

	if (!pcSymbol && mpcUnit->GetBuiltins()->IsInlineMemcpy(lliName, pcBound->mpapcArguments))
	{
		pcBound->meHow = CPPBC_InlineMemcpy;
		return;
	}

	//A __builtin_ function is the builtin whether or not something declares it.
	if (pcName && (!pcSymbol || (pcSymbol->meKind == CPPSK_Function)) && mpcUnit->GetBuiltins()->IsBuiltin(lliName))
	{
		pcBound->meHow = CPPBC_Builtin;
		return;
	}

	if (!pcSymbol && mpcUnit->GetSemanticPass() && mpcUnit->GetBuiltins()->IsIntrinsic(lliName))
	{
		//Only checking: an intrinsic of the host's compiler (__debugbreak()), declared by no header.
		pcBound->meHow = CPPBC_Unchecked;
		return;
	}
	if (!pcSymbol && pcComponent && ((pcComponent->meKind == CPPNC_Operator) || (pcComponent->meKind == CPPNC_Literal)))
	{
		//operator delete(p), operator+(a, b), N::operator+<int>(a, b) and operator""_k(1): an operator function called by
		//its name, which no symbol has.  [over.oper] 4, [over.literal] 7
		pcFunction = mcOverloads.FindFreeOperator(lliName, mpcUnit->GetInstantiator()->WrittenArguments(pcComponent), pcBound->mpapcArguments, pcCall, pcName);
		if (!pcFunction)
		{
			mpcDiagnostics->Error(pcCallee, "No operator function of the name takes these arguments");
			return;
		}
		BindFunction(pcBound, pcName, pcFunction);
		return;
	}
	if (!pcSymbol && pcName && mcOverloads.UsesArgumentLookup(pcName))
	{
		//Nothing declares it here: it may be in a namespace of its arguments'.
		uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
		pcFunction = mcOverloads.FindAssociatedFunction(pcName, lliName, pcCall, pcBound->mpapcArguments);
		if (pcFunction)
		{
			BindFunction(pcBound, pcName, pcFunction);
			return;
		}
		if (mpcDiagnostics->GetErrors()->NumErrors() != uiErrors)
		{
			return;
		}
	}
	if (!pcSymbol || (pcSymbol->meKind != CPPSK_Function))
	{
		//A variable, or an expression: an object with an operator(), or else a pointer to a function if it is anything.
		if (!ResolveCallOperator(pcCall, pcBound))
		{
			pcBound->meHow = CPPBC_Pointer;
		}
		return;
	}

	//The name may be a template's as well (declared after the function the name was first): its instance is one more
	//candidate.  [over.match.best] 1
	//noinspection ListByHand: a chain through a name's other declarations in one scope, from the scope's symbol: no array per name.
	for (pcDeclaration = pcSymbol->mpcNext; pcDeclaration && (pcDeclaration->meKind != CPPSK_FunctionTemplate); pcDeclaration = pcDeclaration->mpcNext)
	{
	}
	if (pcDeclaration && pcComponent && pcComponent->mbTemplateArguments)
	{
		//f<Arguments>(...) names only the templates' specialisations: the function that isn't a template's is no
		//candidate, however well it takes the arguments.  [temp.arg.explicit] 1, [over.match.funcs] 7
		papcExplicit = &pcComponent->macpTemplateArguments;
		mcOverloads.mbAmbiguousTemplate = false;
		pcTemplate = mcOverloads.GetCallTemplate(pcSymbol, lliName, pcCall, pcBound->mpapcArguments, papcExplicit);
		if (!pcTemplate)
		{
			mpcDiagnostics->Error(pcCallee, "No function template of the name takes the template arguments");
			return;
		}
		if (mcOverloads.mbAmbiguousTemplate)
		{
			mpcDiagnostics->Error(pcCallee, "The call is ambiguous: function templates that take the arguments as well as each other, neither more specialised");
			return;
		}
		pcInstance = mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, pcBound->mpapcArguments, pcCall);
		if (!pcInstance)
		{
			return;
		}
		BindFunction(pcBound, pcName, pcInstance);
		return;
	}
	if (pcDeclaration)
	{
		mpcDiagnostics->BeginSilentTrial();
		pcFunction = mcOverloads.FindNamedFunction(pcName, lliName, pcBound->mpapcArguments, pcCall);
		bFunctionTakes = mcOverloads.mbFunctionTakes;
		pcInstance = NULL;
		bAmbiguous = false;
		bInlineMemcpy = pcFunction && mpcUnit->GetBuiltins()->IsInlineMemcpy(lliName, pcBound->mpapcArguments);
		if (!bInlineMemcpy && (!pcFunction || !TakesAsTheyAre(pcFunction, pcBound->mpapcArguments)))
		{
			mcOverloads.mbAmbiguousTemplate = false;
			pcTemplate = mcOverloads.GetCallTemplate(pcSymbol, lliName, pcCall, pcBound->mpapcArguments, NULL);
			bAmbiguous = mcOverloads.mbAmbiguousTemplate;
			pcInstance = pcTemplate ? mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, NULL, pcBound->mpapcArguments, pcCall) : NULL;
		}
		mpcDiagnostics->EndSilentTrial();
		if (pcInstance)
		{
			pcFunction = bFunctionTakes ? mcOverloads.ChooseWithInstance(pcName, lliName, pcBound->mpapcArguments, pcCall, pcInstance, bAmbiguous) : mcOverloads.UnambiguousInstance(pcInstance, pcInstance, bAmbiguous, pcCall);
			if (!pcFunction)
			{
				return;
			}
		}
		if (pcFunction)
		{
			mpcUnit->GetCheck()->Resolved(pcName, pcFunction);
			if (bInlineMemcpy)
			{
				//A few bytes, a constant count: copied where it is called (as below), whichever memcpy a template of
				//the name would have made for the count's type (BaseLib's on the W65C816 choose memcpy32 by it).
				pcBound->meHow = CPPBC_InlineMemcpy;
				return;
			}
			pcBound->meHow = CPPBC_Function;
			pcBound->mpcFunction = pcFunction;
			return;
		}
	}

	uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
	pcFunction = mcOverloads.FindNamedFunction(pcName, lliName, pcBound->mpapcArguments, pcCall);
	if (!pcFunction)
	{
		if (mpcDiagnostics->GetErrors()->NumErrors() == uiErrors)
		{
			mpcUnit->GetFunctionDeclarer()->ReportFailed(lliName);
			mpcDiagnostics->Error(pcCallee, "The function has not been declared");
		}
		return;
	}
	mpcUnit->GetCheck()->Resolved(pcName, pcFunction);

	//memcpy of a few bytes, a constant count, is copied where it is called: any function of the name, as the
	//code has always been written (the type checker asked for C linkage, and gave the same type either way).
	if (mpcUnit->GetBuiltins()->IsInlineMemcpy(lliName, pcBound->mpapcArguments))
	{
		pcBound->meHow = CPPBC_InlineMemcpy;
		return;
	}
	pcBound->meHow = CPPBC_Function;
	pcBound->mpcFunction = pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// object(arguments) for an object of a class: its operator(), a member
// called on it.  False if the callee isn't an object of a class; true with
// the call still failed if no operator() takes the arguments.  [over.call]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ResolveCallOperator(CCPPSyntaxCallExpression* pcCall, CCPPBoundCall* pcBound)
{
	SCPP65Type*		psType;
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcSurrogate;
	size			uiErrors;
	bool			bOperator;
	bool			bAmbiguous;

	mpcDiagnostics->BeginQuiet();
	psType = mpcTypeChecker->ValueTypeOf(pcBound->mpcCallee);
	mpcDiagnostics->EndQuiet();
	if (!psType || !psType->IsClass())
	{
		return false;
	}
	if (!mpcUnit->GetClasses()->CompleteClass(psType->pcClass, pcCall))
	{
		return true;
	}
	if (psType->pcClass->mpsLambda && psType->pcClass->mpsLambda->bGeneric)
	{
		//A generic lambda's operator() for these arguments.
		mpcUnit->GetClosures()->GenericLambdaCall(psType->pcClass->mpsLambda, pcBound->mpapcArguments);
	}

	//The object is what is called, whatever it is itself named through.
	pcBound->mbArrow = false;
	pcBound->mpcQualifier = NULL;
	pcBound->mlliName = mpcUnit->GetOperatorName(CT_OpenRoundBracket, false);
	uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
	pcFunction = NULL;
	bOperator = mcNames.HasOperator(psType->pcClass, pcBound->mlliName, pcBound->mpapcArguments->NumElements());
	if (bOperator)
	{
		mpcDiagnostics->BeginQuiet();
		pcFunction = mcOverloads.FindOperator(psType->pcClass, pcBound->mlliName, pcBound->mpapcArguments, pcCall, CalledObject(pcBound->mpcCallee, false));
		mpcDiagnostics->EndQuiet();
	}

	//Or a surrogate call function: through the pointer to a function the object converts to.  [over.call.object] 2
	pcSurrogate = mcOverloads.FindSurrogate(psType->pcClass, pcFunction, pcBound->mpapcArguments, &bAmbiguous);
	if (bAmbiguous)
	{
		mpcDiagnostics->Error(pcCall, "The call is ambiguous: the class's operator() and a function its conversion function points to take the arguments as well as each other");
		return true;
	}
	if (pcSurrogate)
	{
		pcBound->meHow = CPPBC_Surrogate;
		pcBound->mpcFunction = pcSurrogate;
		pcBound->mpcObject = pcBound->mpcCallee;
		pcBound->mpcClass = psType->pcClass;
		ReachesFunction(pcSurrogate, psType->pcClass, pcCall);
		return true;
	}
	if (!pcFunction && bOperator)
	{
		//Said again with its errors.
		pcFunction = mcOverloads.FindOperator(psType->pcClass, pcBound->mlliName, pcBound->mpapcArguments, pcCall, CalledObject(pcBound->mpcCallee, false));
	}
	if (!pcFunction)
	{
		if (mpcDiagnostics->GetErrors()->NumErrors() == uiErrors)
		{
			mpcDiagnostics->Error(pcCall, "The class has no operator() for these arguments");
		}
		return true;
	}
	pcBound->meHow = CPPBC_Member;
	pcBound->mpcFunction = pcFunction;
	pcBound->mpcObject = pcBound->mpcCallee;
	pcBound->mpcClass = psType->pcClass;
	pcBound->mbVirtual = !IsNamedObject(pcBound->mpcCallee);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// object.~T() or pointer->~T() of a psType that isn't a class, as a
// template writes for any T: it does nothing but work the object out.  T
// is the object's type (a template's T the type it is bound to), and
// nothing is in the brackets.  [expr.pseudo]
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::ResolvePseudoDestructor(CCPPSyntaxMemberExpression* pcMember, SCPP65Type* psType, CCPPBoundCall* pcBound)
{
	CCPPSymbol*		pcNamed;
	SCPP65Type*		psNamed;
	SCPPBinding*	psBinding;

	pcNamed = pcMember->mpcName->GetLast()->mpcSymbol;
	if (pcNamed && (pcNamed->meKind == CPPSK_TypeParameter))
	{
		psBinding = mpcUnit->GetContext()->FindBinding(pcNamed);
		psNamed = psBinding ? psBinding->psType : NULL;
	}
	else
	{
		psNamed = pcNamed ? mpcUnit->GetDeclarators()->GetSymbolType(pcNamed, pcMember) : NULL;
	}
	if (psNamed && !psNamed->Unqualified()->Same(psType->Unqualified()))
	{
		mpcDiagnostics->Error(pcMember, "The destructor's name is not the type of the object");
		return;
	}
	if (pcBound->mpapcArguments->NumElements() != 0)
	{
		mpcDiagnostics->Error(pcMember, "A destructor takes no arguments");
		return;
	}
	pcBound->meHow = CPPBC_PseudoDestructor;
	pcBound->mpcName = pcMember->mpcName;
	pcBound->mpcObject = pcMember->mpcObject;
	pcBound->mbArrow = pcMember->mbArrow;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is called, a name or object.name, is a static data member.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::NamesStaticMember(CCPPSyntax* pcCallee)
{
	CCPPBoundName	cBound;

	if (pcCallee->GetKind() == CPPS_MemberExpression)
	{
		return MemberStatic((CCPPSyntaxMemberExpression*)pcCallee) != NULL;
	}
	BindName((CCPPSyntaxIdExpression*)pcCallee, &cBound);
	return (cBound.meWhat == CPPBN_Variable) && cBound.mpcVariable && cBound.mpcVariable->mpcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// A call on an object, or one in a member function that means a member: the object
// and its class, then the destructor, a field that points to a function, or the member
// function of the name chosen for the arguments and for whether the object is const
// (a member template's instance if no function fits).  pcBound->mpcCallee is the
// callee: a member expression, or a name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::ResolveMember(CCPPSyntaxCallExpression* pcCall, CCPPBoundCall* pcBound)
{
	CCPPSyntaxMemberExpression*	pcMember;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxNameComponent*	pcComponent;
	CArraySyntax*				papcExplicit;
	CCPPSyntax*					pcCallee;
	CCPPSyntax*					pcObject;
	CCPPClass*					pcClass;
	CCPPClass*					pcObjectClass;
	CCPPClass*					pcLookup;
	CCPPClass*					pcThis;
	CCPPClass*					pcInClass;
	CCPPFunction*				pcFunction;
	CCPPFunction*				pcInstance;
	CCPPFunction*				pcIn;
	CCPPTemplate*				pcTemplate;
	SCPP65Type*					psType;
	int64						lliName;
	int							iOffset;
	ECPPCalledObject			eObject;
	size						uiErrors;
	bool						bAmbiguous;
	bool						bArrow;
	bool						bVirtual;

	pcCallee = pcBound->mpcCallee;
	pcIn = mpcUnit->GetClosures()->OuterFunction();
	pcInClass = mpcUnit->GetClosures()->MemberClass();
	pcClass = NULL;
	pcObjectClass = pcInClass;
	pcObject = NULL;
	bArrow = false;
	bVirtual = true;
	if (pcCallee->GetKind() == CPPS_MemberExpression)
	{
		pcMember = (CCPPSyntaxMemberExpression*)pcCallee;
		psType = mpcTypeChecker->TypeOf(pcMember->mpcObject);
		if (!psType)
		{
			//Its errors.
			mpcTypeChecker->Value(pcMember->mpcObject);
			return;
		}
		bArrow = pcMember->mbArrow;
		if (bArrow)
		{
			psType = mpcUnit->GetClasses()->ArrowType(pcMember->mpcObject, pcCallee);
			psType = (psType && psType->IsPointer()) ? psType->psBase : NULL;
		}
		else
		{
			psType = psType->WithoutReference();
		}
		if (psType && psType->IsScalar() && (pcMember->mpcName->GetLast()->meKind == CPPNC_Destructor))
		{
			ResolvePseudoDestructor(pcMember, psType, pcBound);
			return;
		}
		if (!psType || !psType->IsClass())
		{
			mpcDiagnostics->Error(pcCallee, "Member functions need an object of a class");
			return;
		}
		pcClass = psType->pcClass;
		if (!mpcUnit->GetClasses()->MembersKnown(pcClass, pcCallee))
		{
			return;
		}
		pcObjectClass = pcClass;
		pcObject = pcMember->mpcObject;
		pcName = pcMember->mpcName;

		bVirtual = bArrow || !IsNamedObject(pcObject);
	}
	else
	{
		pcName = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName;
		if (pcName->IsQualifiedByClass())
		{
			pcClass = mcNames.NameQualifierClass(pcName, pcCallee);
			bVirtual = false;
		}
		else
		{
			pcClass = pcInClass ? pcInClass : mcNames.MemberScopeClass(pcName->mpcSymbol);
			if (pcClass && mcNames.MemberScopeClass(pcName->mpcSymbol) && !mcNames.HasMember(pcClass, mpcUnit->GetFunctionName(pcName->GetLast())))
			{
				//The enclosing class's member, which the function's own class doesn't have.
				pcClass = mcNames.MemberScopeClass(pcName->mpcSymbol);
				bVirtual = false;
			}
		}
	}
	pcBound->mpcName = pcName;
	pcBound->mpcObject = pcObject;
	pcBound->mpcClass = pcClass;
	pcBound->mbArrow = bArrow;

	//p->~X(), o.~X(), p->X::~X() or ~X() (this's): nothing if the class has no destructor; an error if it is deleted
	//or can't be named here.  [class.dtor] 11
	if (pcName->GetLast()->meKind == CPPNC_Destructor)
	{
		if (!pcClass || (pcBound->mpapcArguments->NumElements() != 0) || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcCallee))
		{
			mpcDiagnostics->Error(pcCallee, "This destructor call is not supported by the compiler yet");
			return;
		}
		if (!ReachesDestructor(pcClass, pcCallee, pcObjectClass))
		{
			return;
		}
		if (pcClass->mpcDestructor)
		{
			mpcUnit->GetCheck()->Resolved(pcName, pcClass->mpcDestructor);
		}
		pcBound->meHow = CPPBC_Destructor;
		pcBound->mpcFunction = pcClass->mpcDestructor;
		pcBound->mbVirtual = pcName->IsQualifiedByClass() ? false : bVirtual;
		return;
	}

	lliName = mpcUnit->GetFunctionName(pcName->GetLast());
	pcBound->mlliName = lliName;
	if (!pcClass || (lliName == -1))
	{
		mpcDiagnostics->Error(pcCallee, "This call is not supported by the compiler yet");
		return;
	}

	pcLookup = pcClass;
	if (pcObject && pcName->IsQualifiedByClass())
	{
		pcLookup = mcNames.QualifierClass(pcClass, pcName->GetQualifier(), pcCallee);
		if (!pcLookup)
		{
			return;
		}
		pcBound->mpcQualifier = pcLookup;
		bVirtual = false;
	}

	//object.f() and A::f(), of a data member: an object with an operator(), or else a pointer to a function if it is
	//anything.  [over.call.object] 1, [expr.call] 1
	if (!mcNames.HasMember(pcLookup, lliName) && (pcLookup->FindField(lliName, &iOffset) || NamesStaticMember(pcCallee)))
	{
		if (!ResolveCallOperator(pcCall, pcBound))
		{
			pcBound->meHow = CPPBC_Pointer;
		}
		return;
	}

	uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
	pcComponent = pcName->GetLast();
	papcExplicit = pcComponent->mbTemplateArguments ? &pcComponent->macpTemplateArguments : NULL;
	eObject = CalledObject(pcObject, bArrow);
	if (mpcUnit->GetClasses()->MembersKnown(pcLookup, pcCall) && !HasOneMeaning(pcLookup, lliName, pcCallee))
	{
		return;
	}
	pcTemplate = mpcUnit->GetClasses()->MembersKnown(pcLookup, pcCall) ? mcOverloads.ChooseMemberTemplate(pcLookup, lliName, pcCall, pcBound->mpapcArguments, papcExplicit, eObject) : NULL;
	bAmbiguous = pcTemplate && mcOverloads.mbAmbiguousTemplate;
	pcFunction = NULL;
	if (pcComponent->meKind == CPPNC_Conversion)
	{
		//s.operator double(): the conversion function to the type it names, not the class's others.
		pcFunction = FindConversion(pcLookup, pcComponent, eObject);
		pcTemplate = NULL;
		if (!pcFunction)
		{
			if (mpcDiagnostics->GetErrors()->NumErrors() == uiErrors)
			{
				mpcDiagnostics->Error(pcCallee, "The class has no conversion function to the type named that takes the object");
			}
			return;
		}
	}
	if (!pcFunction && (!pcTemplate || !papcExplicit))
	{
		//With a member template to fall back on, that no function fits is no error.
		if (pcTemplate)
		{
			mpcDiagnostics->BeginQuiet();
		}
		pcFunction = mcOverloads.FindFunction(pcLookup, lliName, CPPFK_Function, pcBound->mpapcArguments, true, pcCall, eObject);
		if (pcTemplate)
		{
			mpcDiagnostics->EndQuiet();
		}
	}
	if (!pcFunction && pcTemplate)
	{
		pcFunction = TemplateMember(pcTemplate, papcExplicit, pcBound, eObject, bAmbiguous, pcCall);
	}
	else if (pcFunction && pcTemplate && !(TakesAsTheyAre(pcFunction, pcBound->mpapcArguments) && (pcFunction->mbStatic || (pcFunction->QualifiersAdded(eObject) == 0))))
	{
		//The member template's instance, if it takes the object and the arguments better than the function that
		//converts them.  [over.match.best] 1
		mpcDiagnostics->BeginSilentTrial();
		pcInstance = mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, pcBound->mpapcArguments, pcCall);
		mpcDiagnostics->EndSilentTrial();
		if (pcInstance)
		{
			pcFunction = mcOverloads.UnambiguousInstance(mcOverloads.FindFunction(pcLookup, lliName, CPPFK_Function, pcBound->mpapcArguments, true, pcCall, eObject, NULL, pcInstance), pcInstance, bAmbiguous, pcCall);
		}
	}
	if (!pcFunction)
	{
		if (mpcDiagnostics->GetErrors()->NumErrors() == uiErrors)
		{
			mpcDiagnostics->Error(pcCallee, "The class has no member function of that name");
		}
		return;
	}
	if (!pcObject && !pcFunction->mbStatic && (!pcInClass || !mpcUnit->GetClasses()->IsDerived(pcInClass, pcFunction->mpcClass, NULL)))
	{
		mpcDiagnostics->Error(pcCallee, "A member function needs an object");
		return;
	}
	if (!pcObject && !pcFunction->mbStatic && pcIn && pcIn->mbStatic && !mpcContext->GetObject() && !mpcUnit->GetClosures()->WritingLambda())
	{
		//A static member function has no this to call it on.  [over.call.func] 3, [class.static.mfct] 2
		mpcDiagnostics->Error(pcCallee, "A member function that isn't static is called with no object: a static member function has none");
		return;
	}
	pcThis = pcObject ? pcClass : mpcUnit->GetClosures()->ThisClass();
	if (pcThis && !pcFunction->mbStatic && !HasOneMember(pcThis, pcLookup, pcFunction->mpcClass, pcCallee))
	{
		return;
	}
	if (!pcObject && pcThis && (pcLookup != pcThis) && mpcUnit->GetClasses()->IsDerived(pcThis, pcLookup, NULL))
	{
		//C::f() on this, in a member function of a class derived from C.
		pcBound->mpcQualifier = pcLookup;
	}
	mpcUnit->GetCheck()->Resolved(pcName, pcFunction);
	pcBound->SetMember(pcFunction, bVirtual);
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function of pcClass, or of a base, to the type a
// conversion-function-id names (pcComponent), that takes the object: its
// type's name is looked up in the class first, then where the call is.
// NULL if there is none, or the type isn't known.
// [basic.lookup.classref] 7, [class.conv.fct] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindConversion(CCPPClass* pcClass, CCPPSyntaxNameComponent* pcComponent, ECPPCalledObject eObject)
{
	CCPPSyntaxTypeId*			pcTypeId;
	CCPPSyntax*					pcSpecifier;
	CCPPSyntaxName*				pcName;
	CCPPSymbol*					pcSymbol;
	SCPP65Type*					psTarget;

	pcTypeId = (CCPPSyntaxTypeId*)pcComponent->mpcType;
	if (!pcTypeId || !pcTypeId->mpcSpecifiers)
	{
		return NULL;
	}
	pcSpecifier = pcTypeId->mpcSpecifiers->mpcType;
	pcName = (pcSpecifier && (pcSpecifier->GetKind() == CPPS_NamedTypeSpecifier)) ? ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifier)->mpcName : NULL;
	if (pcName && pcName->IsSimple() && pcClass->mpcSymbol && pcClass->mpcSymbol->mpcMembers)
	{
		pcSymbol = pcClass->mpcSymbol->mpcMembers->FindMember(mpcUnit->GetComponentName(pcName->GetLast()), CPPL_Type);
		if (pcSymbol)
		{
			pcName->mpcSymbol = pcSymbol;
			pcName->GetLast()->mpcSymbol = pcSymbol;
		}
	}
	psTarget = mpcUnit->GetDeclarators()->GetTypeIdType(pcTypeId);
	if (!psTarget)
	{
		return NULL;
	}
	return mcOverloads.FindNamedConversion(pcClass, psTarget, eObject, pcComponent);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a value that isn't an object (pcSource) converts to pcClass by a
// constructor that isn't explicit: x = 6 assigns a temporary made so.
// [class.conv.ctor] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ConvertsByConstructor(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	SCPP65Type*	psSource;

	psSource = mpcTypeChecker->TypeOf(pcSource);
	psSource = psSource ? psSource->WithoutReference() : NULL;
	return psSource && !psSource->IsClass() && mcOverloads.HasConvertingConstructor(pcClass, psSource, pcSource);
}


//////////////////////////////////////////////////////////////////////////
//
// left op right, or op left when pcRight is NULL, where an operand is an object:
// the left object's own operator function if it has one that fits (CPPBC_Member, on
// pcBound->mpcObject), or else an operator function that is no class's, declared or a
// template's instance (CPPBC_Function, whose arguments are the operands).  False,
// with no error of its own, if neither fits.  [over.match.oper]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindOperator(ECppTokens eOperator, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, CCPPSyntax* pcNode, CCPPBoundCall* pcBound, bool bReport)
{
	return BindAnOperator(eOperator, pcLeft, pcRight, pcNode, pcBound, bReport, false);
}


//////////////////////////////////////////////////////////////////////////
//
// object op argument (pcArgument NULL for none) as a call of the object's own
// operator function: object[index], object->, and an operator that must be a member.
// False with an error if it has none that fits.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindOwnOperator(ECppTokens eOperator, CCPPSyntax* pcObject, CCPPSyntax* pcArgument, CCPPSyntax* pcNode, CCPPBoundCall* pcBound, bool bReport)
{
	return BindAnOperator(eOperator, pcObject, pcArgument, pcNode, pcBound, bReport, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Either, remembered by its left operand for the same question asked again.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindAnOperator(ECppTokens eOperator, CCPPSyntax* pcLeft, CCPPSyntax* pcRight, CCPPSyntax* pcNode, CCPPBoundCall* pcBound, bool bReport, bool bOwnOnly)
{
	CCPPBoundCall*	pcRemembered;
	int64			lliName;

	lliName = mpcUnit->GetOperatorName(eOperator, false);
	mpcUnit->GetStatistics()->Count(CPPCC_BoundCalls);
	pcRemembered = mcOperators.Get((int64)(size)pcLeft);
	if (pcRemembered && (pcRemembered->mpcLeft == pcLeft) && (pcRemembered->mpcRight == pcRight) && (pcRemembered->mlliName == lliName) && (pcRemembered->mbOwnOnly == bOwnOnly) &&
		(pcRemembered->mpcBindings == mpcContext->GetBindings()) && (pcRemembered->mpcIn == mpcContext->GetFunction()))
	{
		if ((pcRemembered->meHow != CPPBC_Failed) || !bReport)
		{
			*pcBound = *pcRemembered;
			return pcBound->meHow != CPPBC_Failed;
		}
	}

	mpcUnit->GetStatistics()->Count(CPPCC_BoundCallsResolved);
	pcBound->Init();
	pcBound->mpcBindings = mpcContext->GetBindings();
	pcBound->mpcIn = mpcContext->GetFunction();
	pcBound->mpcLeft = pcLeft;
	pcBound->mpcRight = pcRight;
	pcBound->mlliName = lliName;
	pcBound->mbOwnOnly = bOwnOnly;
	if (bOwnOnly)
	{
		ResolveOwnOperator(pcNode, pcBound);
	}
	else
	{
		ResolveOperator(pcNode, pcBound);
		WarnBuiltinAmbiguity(eOperator, pcNode, pcBound);
	}
	CheckAccess(pcBound, pcNode);
	mcOperators.Put((int64)(size)pcLeft, pcBound);
	return pcBound->meHow != CPPBC_Failed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::ResolveOperator(CCPPSyntax* pcNode, CCPPBoundCall* pcBound)
{
	SCPP65Type*		psType;
	CCPPFunction*	pcMember;
	CCPPFunction*	pcFunction;
	CArraySyntax	apcArguments;
	int				iBetter;

	psType = mpcTypeChecker->ValueTypeOf(pcBound->mpcLeft);
	apcArguments.Init();
	pcMember = NULL;
	if (psType && psType->IsClass() && mpcUnit->GetClasses()->CompleteClass(psType->pcClass, pcNode) && mcNames.HasOperator(psType->pcClass, pcBound->mlliName, pcBound->mpcRight ? 1 : 0))
	{
		if (pcBound->mpcRight)
		{
			apcArguments.Add(pcBound->mpcRight);
		}

		//That none of its own fits is no error: one that is no class's may.
		mpcDiagnostics->BeginSilent();
		pcMember = mcOverloads.FindOperator(psType->pcClass, pcBound->mlliName, &apcArguments, pcNode, CalledObject(pcBound->mpcLeft, false));
		mpcDiagnostics->EndSilent();
		apcArguments.ReInit();
	}

	//operator op(left, right), declared or from a function template; never operator=, a member only.  [over.ass] 1
	pcFunction = NULL;
	if (!pcMember || (pcBound->mlliName != mpcUnit->GetOperatorName(CT_Assignment, false)))
	{
		apcArguments.Add(pcBound->mpcLeft);
		if (pcBound->mpcRight)
		{
			apcArguments.Add(pcBound->mpcRight);
		}
		pcFunction = mcOverloads.FindFreeOperator(pcBound->mlliName, NULL, &apcArguments, pcNode);
	}
	apcArguments.Kill();

	//Both are candidates, and the better is chosen.  [over.match.oper] 3
	iBetter = (pcMember && pcFunction) ? mcOverloads.CompareOperators(pcMember, psType->pcClass, pcFunction, pcBound->mpcLeft, pcBound->mpcRight, CalledObject(pcBound->mpcLeft, false)) : (pcMember ? 1 : -1);
	if (pcMember && pcFunction && (iBetter == 0))
	{
		mpcDiagnostics->Error(pcNode, "The operator is ambiguous: the class's own operator function and one that is no class's take the operands as well as each other");
		return;
	}
	if (iBetter > 0)
	{
		pcBound->mpcObject = pcBound->mpcLeft;
		pcBound->mpcClass = psType->pcClass;
		pcBound->SetMember(pcMember, !IsNamedObject(pcBound->mpcLeft));
		return;
	}
	if (pcFunction)
	{
		pcBound->meHow = CPPBC_Function;
		pcBound->mpcFunction = pcFunction;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The operator function an operator was bound to is called, but C++14 puts
// the built-in operator beside it as a candidate, which the compiler looks
// at only when no operator function fits: where C++14 would find the two
// ambiguous, or choose the built-in operator, it is warned about.  g++
// calls the operator function where C++14 finds them ambiguous, with a
// warning too.  [over.match.oper] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::WarnBuiltinAmbiguity(ECppTokens eOperator, CCPPSyntax* pcNode, CCPPBoundCall* pcBound)
{
	int		iBetter;

	if ((pcBound->meHow != CPPBC_Member) && (pcBound->meHow != CPPBC_Function))
	{
		return;
	}
	iBetter = mcOverloads.CompareWithBuiltin(eOperator, pcBound->mpcFunction, (pcBound->meHow == CPPBC_Member) ? pcBound->mpcClass : NULL, pcBound->mpcLeft, pcBound->mpcRight, CalledObject(pcBound->mpcLeft, false));
	if (iBetter == 0)
	{
		mpcDiagnostics->Warning(pcNode, "C++14 finds the operator ambiguous between the operator function and the built-in operator: the operator function is called");
	}
	else if (iBetter < 0)
	{
		mpcDiagnostics->Warning(pcNode, "C++14 chooses the built-in operator over the operator function here: the operator function is called");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::ResolveOwnOperator(CCPPSyntax* pcNode, CCPPBoundCall* pcBound)
{
	SCPP65Type*		psType;
	CCPPFunction*	pcFunction;
	CArraySyntax	apcArguments;
	size			uiErrors;

	psType = mpcTypeChecker->ValueTypeOf(pcBound->mpcLeft);
	if (!psType || !psType->IsClass())
	{
		mpcDiagnostics->Error(pcNode, "An operator call needs an object");
		return;
	}
	if (!mpcUnit->GetClasses()->CompleteClass(psType->pcClass, pcNode))
	{
		return;
	}
	apcArguments.Init();
	if (pcBound->mpcRight)
	{
		apcArguments.Add(pcBound->mpcRight);
	}
	uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
	pcFunction = mcOverloads.FindOperator(psType->pcClass, pcBound->mlliName, &apcArguments, pcNode, CalledObject(pcBound->mpcLeft, false));
	apcArguments.Kill();
	if (!pcFunction)
	{
		if (mpcDiagnostics->GetErrors()->NumErrors() == uiErrors)
		{
			mpcDiagnostics->Error(pcNode, "The class has no operator for this");
		}
		return;
	}
	pcBound->mpcObject = pcBound->mpcLeft;
	pcBound->mpcClass = psType->pcClass;
	pcBound->SetMember(pcFunction, !IsNamedObject(pcBound->mpcLeft));
}


//////////////////////////////////////////////////////////////////////////
//
// The function a name used for its address means: the only one of the name, or the
// one of psTarget's type.  *pbOverloaded if there are several and none is chosen.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindAddressedFunction(CCPPSyntaxName* pcName, int64 lliName, SCPP65Type* psTarget, CCPPSyntax* pcNode, bool* pbOverloaded)
{
	return mcOverloads.FindAddressedFunction(pcName, lliName, psTarget, pcNode, pbOverloaded);
}


//////////////////////////////////////////////////////////////////////////
//
// The types a function's name for an argument may have (CCPPOverloads).
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::GetAddressedTypes(CCPPSyntax* pcArgument, CArrayCPP65Types* papsDest)
{
	mcOverloads.GetAddressedTypes(pcArgument, papsDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The non-static member function &Class::name means (the one of psTarget's
// type if it has several, CCPPOverloads::FindMemberFunction) and the class
// it is in.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindMemberFunction(CCPPClass* pcClass, CCPPSyntaxIdExpression* pcId, SCPP65Type* psTarget, CCPPClass** ppcClass, bool* pbOverloaded)
{
	return mcOverloads.FindAddressedMember(pcClass, pcId->mpcName->GetLast(), psTarget, false, pcId, ppcClass, pbOverloaded);
}


//////////////////////////////////////////////////////////////////////////
//
// The constructor a list in braces makes an object of pcClass with before
// any other ([over.match.list] 1): one whose first parameter is a
// std::initializer_list (or a const reference to one) that the list can
// make, the others defaulted.  NULL if there is none, or for {} of a class
// that has a default constructor ([dcl.init.list] 3).
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::InitializerListConstructor(CCPPClass* pcClass, CCPPSyntax* pcList)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psParameter;
	size			i;

	if (mpcUnit->GetPacks()->ListElements(pcList)->NumElements() == 0)
	{
		for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
		{
			pcFunction = pcClass->mapcMembers.GetPtr(i);
			if ((pcFunction->meKind == CPPFK_Constructor) && pcFunction->TakesArgumentCount(0))
			{
				return NULL;
			}
		}
	}
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if ((pcFunction->meKind != CPPFK_Constructor) || pcFunction->mbDeleted || pcFunction->mpcTemplate || (pcFunction->mapsParameters.NumElements() == 0) || !pcFunction->TakesArgumentCount(1))
		{
			continue;
		}
		psParameter = pcFunction->mapsParameters.GetPtr(0);
		if (psParameter->IsReference() && !psParameter->psBase->bConst)
		{
			continue;
		}
		if (mpcUnit->GetDesugarings()->InitializerListElement(psParameter) && ListConverts(mpcUnit->GetDesugarings()->InitializerListElement(psParameter), pcList))
		{
			return pcFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operator function of the name that is no class's is declared,
// or a function template of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasFreeOperator(int64 lliName)
{
	return mcOverloads.HasFreeOperator(lliName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::AddOperatorUsing(CCPPSyntaxUsingDeclaration* pcUsing)
{
	mcOverloads.AddOperatorUsing(pcUsing);
}


CCPPTemplate* CCPPBinder::OperatorTemplate(CCPPSyntaxDeclarator* pcDeclarator) { return mcOverloads.OperatorTemplate(pcDeclarator); }
CCPPTemplate* CCPPBinder::DeclaredTemplate(CCPPTemplate* pcAny, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CArraySyntax* papcExplicit) { return mcOverloads.DeclaredTemplate(pcAny, pcSpecifiers, pcDeclarator, papcExplicit); }
CCPPTemplate* CCPPBinder::TemplateOfType(CCPPTemplate* pcAny, SCPP65Type* psFunction, CArraySyntax* papcExplicit, CCPPSyntax* pcNode, CChars* pszArguments) { return mcOverloads.TemplateOfType(pcAny, psFunction, papcExplicit, pcNode, pszArguments); }


//////////////////////////////////////////////////////////////////////////
//
// Whether each of a braced list's elements converts to psElement, as an
// initializer_list<psElement>'s: an implicit conversion, though it may
// narrow, which is an error once the constructor is chosen.
// [over.match.list] 1, [over.ics.list] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ListConverts(SCPP65Type* psElement, CCPPSyntax* pcList)
{
	CArraySyntax*	papcElements;
	CCPPSyntax*		pcValue;
	SCPP65Type*		psValue;
	size			i;

	papcElements = mpcUnit->GetPacks()->ListElements(pcList);
	for (i = 0; i < papcElements->NumElements(); i++)
	{
		pcValue = papcElements->GetPtr(i);
		psValue = (pcValue->GetKind() == CPPS_InitializerList) ? NULL : mpcTypeChecker->TypeOf(pcValue);
		if (psValue ? (mcOverloads.ConversionRank(psElement, psValue, pcValue) == CPPCR_None) : !mpcTypeChecker->CanInitialise(psElement, pcValue))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The literal operator of lliName (CPP_LITERAL_NAME) that takes
// papcArguments, or the instance of one that is a template for
// papcExplicit; NULL, quietly, if there is none.  [over.literal]
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindLiteralOperator(int64 lliName, CArraySyntax* papcExplicit, CArraySyntax* papcArguments, CCPPSyntax* pcNode)
{
	return mcOverloads.FindFreeOperator(lliName, papcExplicit, papcArguments, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The allocation function a new expression of psType (an array's element)
// calls with papcArguments, its size (CCPP65TypeChecker::NewSize) then its
// placement arguments: the class's own operator new or new[] (or a
// base's), unless it is ::new, or one of the program's global ones that
// the placement arguments choose.  NULL for the runtime's operator new,
// or for new (address) Type with no operator new of the program's that
// takes a pointer, the address itself; *pbFailed when no operator new
// takes placement arguments.  [expr.new] 9
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindAllocation(CCPPSyntaxNewExpression* pcNew, SCPP65Type* psType, CArraySyntax* papcArguments, bool* pbFailed)
{
	CCPPFunction*	pcFunction;
	CCPPClass*		pcClass;
	int64			lliName;

	//An array of arrays of a class is of the class for this too.  [expr.new] 9
	for (; psType->IsArray(); psType = psType->psBase)
	{
	}
	*pbFailed = false;
	lliName = mpcUnit->GetOperatorName(CT_new, mpcTypeChecker->IsArrayNew(pcNew));
	pcClass = (psType->IsClass() && !pcNew->mbGlobal) ? psType->pcClass : NULL;
	if (pcClass && mcNames.HasMember(pcClass, lliName))
	{
		pcFunction = mcOverloads.FindFunction(pcClass, lliName, CPPFK_Function, papcArguments, true, pcNew, CPPCO_None);
		*pbFailed = !pcFunction;
		return pcFunction;
	}
	if (papcArguments->NumElements() == 1)
	{
		return NULL;
	}

	mpcDiagnostics->BeginSilentTrial();
	pcFunction = mcOverloads.FindFunction(NULL, lliName, CPPFK_Function, papcArguments, false, pcNew, CPPCO_None);
	mpcDiagnostics->EndSilentTrial();
	if (pcFunction && IsReservedPlacement(pcFunction))
	{
		//operator new(size_t, void*) is the library's, which returns the address, whoever declares it.
		pcFunction = NULL;
	}
	*pbFailed = !pcFunction && !IsBuiltinPlacement(papcArguments);
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a global operator new or new[] is the placement form the library
// reserves, which takes a void* and returns it: a program's own declaration
// of it (<new>'s, say) is the library's.  [new.delete.placement] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsReservedPlacement(CCPPFunction* pcFunction)
{
	SCPP65Type*	psAddress;

	if (pcFunction->mpcClass || (pcFunction->mapsParameters.NumElements() != 2))
	{
		return false;
	}
	psAddress = pcFunction->mapsParameters.GetPtr(1)->Unqualified();
	return psAddress->IsPointer() && psAddress->psBase->IsVoid();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a new expression's memory is the library's operator new's, or
// that of what the program replaces it with: new with no placement
// arguments of a class without an operator new of its own (pcAllocation
// NULL), and new (std::nothrow).  Its memory is aligned to
// CPP_NEW_ALIGNMENT and no more.  Any other new's memory is the program's:
// the address a placement new is given, or what the class's operator new
// or a placement one of the program's returns.
// [basic.stc.dynamic.allocation] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsLibraryAllocation(CCPPSyntaxNewExpression* pcNew, CCPPFunction* pcAllocation)
{
	SCPP65Type*	psSecond;

	if (!pcAllocation)
	{
		return !pcNew->mbPlacement;
	}
	if (pcAllocation->mpcClass || (pcAllocation->mapsParameters.NumElements() != 2))
	{
		return false;
	}
	psSecond = pcAllocation->mapsParameters.GetPtr(1)->WithoutReference()->Unqualified();
	return psSecond->IsClass() && psSecond->pcClass->mpcSymbol && IsStdName(psSecond->pcClass->mlliName, psSecond->pcClass->mpcSymbol->mpcScope, "nothrow_t");
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes new[] puts in front of the elements when it keeps their count
// (KeepsArrayCount): the count's own (iCountBytes), or the elements'
// alignment if that is more, so that elements aligned to 8 start on a
// multiple of 8 in memory that does.  The count is the last of them, just
// before the first element, where delete[] reads it.
//
//////////////////////////////////////////////////////////////////////////
int CCPPBinder::ArrayCountBytes(SCPP65Type* psElement, int iCountBytes)
{
	int	iAlign;

	iAlign = CCPPClassLayout::TypeAlignment(psElement);
	return (iAlign > iCountBytes) ? iAlign : iCountBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// new (address) Type with nothing of the program's for it: the object is
// made at the address.  [new.delete.placement] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsBuiltinPlacement(CArraySyntax* papcArguments)
{
	SCPP65Type*	psAddress;

	if (papcArguments->NumElements() != 2)
	{
		return false;
	}
	psAddress = mpcTypeChecker->TypeOf(papcArguments->GetPtr(1));
	return psAddress && psAddress->WithoutReference()->IsPointer();
}


//////////////////////////////////////////////////////////////////////////
//
// The operator delete (or delete[]) that matches a placement allocation
// function: of the same class (or both global), its parameters after the
// pointer the same as the allocation function's after the size.  NULL if
// there is none.  [expr.new] 20
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindPlacementDeallocation(CCPPFunction* pcAllocation, bool bArray)
{
	CCPPFunction*	pcFunction;
	int64			lliName;
	size			uiParameters;
	size			ui;
	bool			bSame;

	lliName = mpcUnit->GetOperatorName(CT_delete, bArray);
	uiParameters = pcAllocation->mapsParameters.NumElements();
	//noinspection ListByHand: a chain through the functions of one name, hanging off the unit's map of names (FirstFunctionOfName): a map of chains, no array per name.
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if ((pcFunction->mpcClass != pcAllocation->mpcClass) || (pcFunction->mapsParameters.NumElements() != uiParameters))
		{
			continue;
		}
		bSame = pcFunction->mapsParameters.GetPtr(0)->Unqualified()->IsPointer();
		for (ui = 1; bSame && (ui < uiParameters); ui++)
		{
			bSame = pcFunction->mapsParameters.GetPtr(ui)->Equals(pcAllocation->mapsParameters.GetPtr(ui));
		}
		if (bSame)
		{
			return pcFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a new expression may use the class's own functions: the
// allocation function it chose (pcAllocation, NULL for one that is no
// class's), and the class's operator delete (delete[]) that frees the
// memory where the constructor throws: the one with the placement
// arguments' types, or the one delete would call.  An error (and false) if
// it may not.  [expr.new] 18, 20, [class.free] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesAllocation(CCPPSyntaxNewExpression* pcNew, CCPPClass* pcClass, CCPPFunction* pcAllocation)
{
	CCPPFunction*	pcDeallocation;
	bool			bArray;

	if (pcNew->mbGlobal)
	{
		return true;
	}
	bArray = mpcTypeChecker->IsArrayNew(pcNew);
	if (!pcNew->mbPlacement)
	{
		pcDeallocation = FindDeallocation(pcClass, bArray);
	}
	else
	{
		pcDeallocation = pcAllocation ? FindPlacementDeallocation(pcAllocation, bArray) : NULL;
	}
	return mcAccess.CheckFunction(pcAllocation, pcClass, pcNew) && mcAccess.CheckFunction(pcDeallocation, pcClass, pcNew);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a delete expression may use the operator delete (delete[]) it
// calls, the class's own: the one the pointer's class names, though the
// object's own class frees one with a virtual destructor.  An error (and
// false) if it may not.  [class.free] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesDeallocation(CCPPSyntaxDeleteExpression* pcDelete, CCPPClass* pcClass)
{
	CCPPFunction*	pcDeallocation;

	if (pcDelete->mbGlobal)
	{
		return true;
	}
	pcDeallocation = FindDeallocation(pcClass, pcDelete->mbArray);
	if (pcDeallocation && pcDeallocation->mbDeleted)
	{
		//[dcl.fct.def.delete] 2
		return mpcDiagnostics->ReportOnce(pcDelete, "The class's operator delete is deleted: delete can't free an object of it");
	}
	if (IsDeallocationAmbiguous(pcClass, pcDeallocation))
	{
		return mpcDiagnostics->ReportOnce(pcDelete, "The operator delete is ambiguous: two of the class's bases each have one");
	}
	return mcAccess.CheckFunction(pcDeallocation, pcClass, pcDelete);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class's virtual destructor may use the operator delete an object
// of it is freed by, as it must wherever it is defined, though nothing
// deletes one: it isn't deleted or two bases', and the class reaches it.
// [class.dtor] 5, 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::DestructorFrees(CCPPClass* pcClass)
{
	CCPPFunction*	pcDeallocation;

	pcDeallocation = FindDeallocation(pcClass, false);
	if (!pcDeallocation)
	{
		return true;
	}
	return !pcDeallocation->mbDeleted && !IsDeallocationAmbiguous(pcClass, pcDeallocation) && mcAccess.ClassReaches(pcDeallocation->mpcDeclarator, pcDeallocation->mpcClass, pcClass, pcDeallocation->mpcClass != pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another base of the class than that of pcFound, its operator
// delete (FindDeallocation), declares one of the kind that pcFound's class
// doesn't hide.  [class.member.lookup] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsDeallocationAmbiguous(CCPPClass* pcClass, CCPPFunction* pcFound)
{
	CCPPFunction*	pcFunction;

	if (!pcFound || !pcFound->mpcClass || (pcFound->mpcClass == pcClass))
	{
		return false;
	}
	for (pcFunction = mpcUnit->FirstFunctionOfName(pcFound->mlliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->mpcClass && IsUsualDeallocation(pcFunction) && mpcUnit->GetClasses()->IsDerived(pcClass, pcFunction->mpcClass, NULL) && !mpcUnit->GetClasses()->IsDerived(pcFound->mpcClass, pcFunction->mpcClass, NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The deallocation function delete (or delete[], bArray) of an object of
// pcClass calls (NULL for what is no class's, and for ::delete), or NULL
// for the one that takes the pointer alone and is no class's, which is the
// runtime's unless the program defines it: the operator delete of the
// class, or of the nearest base that declares one, that takes the pointer
// alone, or failing that the pointer and a size_t; and for a class that
// has none, where the size freed is asked for (bSized), the global one that
// takes the size, which is chosen before the one that doesn't, whether or
// not the unit declares it.  [expr.delete] 9, 10,
// [basic.stc.dynamic.deallocation] 2, [basic.stc.dynamic] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindDeallocation(CCPPClass* pcClass, bool bArray, bool bSized)
{
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcFound;
	int64			lliName;
	bool			bMember;

	lliName = mpcUnit->GetOperatorName(CT_delete, bArray);
	bMember = pcClass && mcNames.HasMember(pcClass, lliName);
	pcFound = NULL;
	for (pcFunction = mpcUnit->FirstFunctionOfName(lliName); (bMember || bSized) && pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (!IsUsualDeallocation(pcFunction))
		{
			continue;
		}
		if (bMember ? (pcFunction->mpcClass && mpcUnit->GetClasses()->IsDerived(pcClass, pcFunction->mpcClass, NULL) && IsNearerDeallocation(pcFunction, pcFound)) : IsGlobalSizedDeallocation(pcFunction))
		{
			pcFound = pcFunction;
		}
	}
	return (pcFound || bMember || !bSized) ? pcFound : ImplicitSizedDeallocation(bArray);
}


//////////////////////////////////////////////////////////////////////////
//
// The global operator delete (or delete[], bArray) that takes a size, which
// every unit has declared though nothing in it does: made when it is first
// asked for.  No name finds it, as a unit that calls it by name includes
// <new>.  [basic.stc.dynamic] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::ImplicitSizedDeallocation(bool bArray)
{
	CCPPFunction**	ppcFunction;

	ppcFunction = &mapcSizedDeallocations[bArray ? 1 : 0];
	if (!*ppcFunction)
	{
		*ppcFunction = mpcUnit->AddUnlistedFunction(NULL, mpcUnit->GetOperatorName(CT_delete, bArray), CPPFK_Function, &mpcTypes->msVoid);
		(*ppcFunction)->mapsParameters.Add(mpcTypes->Pointer(&mpcTypes->msVoid));
		(*ppcFunction)->mapsParameters.Add(mpcTypes->Size());
		(*ppcFunction)->mcExceptions.SetNothing();
		(*ppcFunction)->mbExceptionsWritten = true;
	}
	return *ppcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function an object of pcClass is direct initialised from
// pcSource by, (K)o, K(o), static_cast<K>(o) or K k(o): when pcSource is an
// object of another class whose conversion function makes one (copy
// initialisation's, ConversionToClass), and the constructor that would take
// its result is pcClass's copy or move constructor, declared or the
// compiler's, not one that takes pcSource itself.  Its result is then the
// object, as = o's is (made in place as C++17 has it, C++14 letting the copy
// be left out).  NULL otherwise, and nothing is reported.  [dcl.init] 17.6.2,
// [class.copy] 31
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::DirectConversionToClass(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	SCPP65Type*		psSource;
	CCPPFunction*	pcConversion;
	CCPPFunction*	pcConstructor;
	CArraySyntax	apcArguments;

	psSource = mpcTypeChecker->ValueTypeOf(pcSource);
	psSource = psSource ? psSource->WithoutReference() : NULL;
	if (!psSource || !psSource->IsClass() || mpcUnit->GetClasses()->IsDerived(psSource->pcClass, pcClass, NULL) ||
		!mpcUnit->GetClasses()->CompleteClass(psSource->pcClass, pcSource))
	{
		return NULL;
	}
	mpcDiagnostics->BeginSilent();
	pcConversion = ConversionToClass(pcClass, pcSource, pcSource);
	pcConstructor = NULL;
	if (pcConversion && pcClass->mbConstructors)
	{
		apcArguments.Init();
		apcArguments.Add(pcSource);
		pcConstructor = mcOverloads.FindConstructor(pcClass, &apcArguments, pcSource, false);
		apcArguments.Kill();
	}
	mpcDiagnostics->EndSilent();
	if (pcConstructor && (pcConstructor != pcClass->GetCopier(false, false)) && (pcConstructor != pcClass->GetCopier(false, true)))
	{
		return NULL;
	}
	return pcConversion;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor copies pcSource, an object of pcClass or of a class
// derived from it, into a new one: the class's own copy or move
// constructor, or a constructor template's instance that takes the object
// better than the copy constructor the compiler declares would
// (CCPPOverloads::InstanceCopies).  Otherwise the compiler copies it, part
// by part or as its bytes.  [class.copy] 7, [over.match.best] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesByConstructor(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	return pcClass->HasCopyConstructor() || mcOverloads.InstanceCopies(pcClass, pcSource);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether new[] of elements of psElement keeps their count in front of
// them, which delete[] reads: always, as only the count says what size the
// operator delete[] that takes one is given, except where the program gives
// the address (IsAtAddress), whose memory may be the elements' and no more.
// There it is kept only for objects that have a destructor (each is
// destroyed), and objects whose class's operator delete[] takes the size.
// [expr.new] 11, [expr.delete] 10
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::KeepsArrayCount(CCPPSyntaxNewExpression* pcNew, SCPP65Type* psElement)
{
	CCPPFunction*	pcDeallocation;

	if (!IsAtAddress(pcNew, psElement))
	{
		return true;
	}
	for (; psElement->IsArray(); psElement = psElement->psBase)
	{
	}
	if (!psElement->IsClass())
	{
		return false;
	}
	if (psElement->pcClass->mpcDestructor)
	{
		return true;
	}
	pcDeallocation = FindDeallocation(psElement->pcClass, true);
	return pcDeallocation && (pcDeallocation->mapsParameters.NumElements() == 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a new expression makes what it makes at an address it is given:
// new (address) Type, by the library's placement form, which allocates
// nothing.  [new.delete.placement] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsAtAddress(CCPPSyntaxNewExpression* pcNew, SCPP65Type* psType)
{
	CArraySyntax	apcArguments;
	CCPPFunction*	pcAllocation;
	bool			bFailed;

	if (!pcNew->mbPlacement)
	{
		return false;
	}
	apcArguments.Init();
	mpcTypeChecker->NewArguments(pcNew, &apcArguments);
	pcAllocation = FindAllocation(pcNew, psType, &apcArguments, &bFailed);
	apcArguments.Kill();
	return !pcAllocation && !bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operator delete is one a delete expression calls: it takes
// the pointer, or the pointer and the size as a size_t.
// [basic.stc.dynamic.deallocation] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsUsualDeallocation(CCPPFunction* pcFunction)
{
	size	uiParameters;

	uiParameters = pcFunction->mapsParameters.NumElements();
	return (uiParameters == 1) || ((uiParameters == 2) && pcFunction->mapsParameters.GetPtr(1)->Unqualified()->Equals(mpcTypes->Size()));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a usual deallocation function is the global one that takes the
// size: void operator delete(void*, std::size_t).  [new.delete.single] 16
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsGlobalSizedDeallocation(CCPPFunction* pcFunction)
{
	return !pcFunction->mpcClass && !pcFunction->mpcNamespace && !pcFunction->mpcTemplate && (pcFunction->mapsParameters.NumElements() == 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class's operator delete, pcFunction, is chosen before pcFound
// (NULL for none yet): it is a more derived class's, which hides a base's,
// or it is the same class's and takes the pointer alone.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsNearerDeallocation(CCPPFunction* pcFunction, CCPPFunction* pcFound)
{
	if (!pcFound)
	{
		return true;
	}
	if (pcFunction->mpcClass == pcFound->mpcClass)
	{
		return pcFunction->mapsParameters.NumElements() == 1;
	}
	return mpcUnit->GetClasses()->IsDerived(pcFunction->mpcClass, pcFound->mpcClass, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The conversion function an object of pcClass is copy initialised from
// pcSource by: when pcSource is an object of another class (not derived
// from pcClass), its operator T whose T is pcClass (or derived from it, or
// a reference to one), unless one of pcClass's converting constructors
// takes the object as well or better.  The object is the function's this,
// bound as T& (or const T& for a const function: worse for an object that
// isn't const, which T& takes).  NULL with an error if the two are as good.
// [over.match.copy] 1, [over.ics.rank] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::ConversionToClass(CCPPClass* pcClass, CCPPSyntax* pcSource, CCPPSyntax* pcNode)
{
	SCPP65Type*		psSource;
	SCPP65Type*		psResult;
	CCPPFunction*	pcFunction;
	int				iConstructor;
	int				iConversion;

	psSource = mpcTypeChecker->TypeOf(pcSource);
	psSource = psSource ? psSource->WithoutReference() : NULL;
	if (!psSource || !psSource->IsClass() || mpcUnit->GetClasses()->IsDerived(psSource->pcClass, pcClass, NULL))
	{
		return NULL;
	}
	iConstructor = mcOverloads.ConvertingConstructorRank(pcClass, psSource, pcSource);
	if (iConstructor == CPPCR_Exact)
	{
		return NULL;
	}
	pcFunction = mcOverloads.FindConversion(psSource->pcClass, psSource->bConst, pcClass->mpsType, false, pcNode);
	psResult = pcFunction ? pcFunction->mpsReturn->WithoutReference() : NULL;
	if (!psResult || !psResult->IsClass() || !mpcUnit->GetClasses()->IsDerived(psResult->pcClass, pcClass, NULL))
	{
		return NULL;
	}
	if (iConstructor == CPPCR_None)
	{
		return pcFunction;
	}
	if (!pcFunction->mbConstThis && psSource->bConst)
	{
		return NULL;
	}
	iConversion = (pcFunction->mbConstThis && !psSource->bConst) ? CPPCR_Qualification : CPPCR_Exact;
	if (iConversion == iConstructor)
	{
		mpcDiagnostics->Error(pcNode, "The conversion is ambiguous: a constructor of the class and a conversion function of the value's take it as well as each other");
		return NULL;
	}
	return (iConversion > iConstructor) ? pcFunction : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A conversion function chosen to convert an object of pcObjectClass (the
// naming class) implicitly must be one that may be named at pcNode, as a
// function chosen for a call: an error (and false) if not.  Its choice
// isn't changed by it.  [class.access] 4, [class.access.base] 5,
// [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CheckConversionAccess(CCPPFunction* pcConversion, CCPPClass* pcObjectClass, CCPPSyntax* pcNode)
{
	return ReachesFunction(pcConversion, pcObjectClass, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The parameter of pcClass's own operator= that pcSource, an object of
// another class (not derived from pcClass), is assigned through: const T&
// when the object's conversion function returns an lvalue reference to a
// T (or to a class derived from it), bound to what it returns, and so
// copied; else T&&, bound to what an operator T&& returns or to a
// temporary that a conversion function or a converting constructor makes,
// and so moved from.  NULL for any other source, and for an object that
// nothing converts.  [class.copy] 18, [dcl.init.ref] 5, [over.ics.rank] 3
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPBinder::AssignedReference(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	SCPP65Type*			psSource;
	SCPP65Type*			psCopy;
	CCPPBoundConversion	cConversion;

	if (CPPSkipParentheses(pcSource)->GetKind() == CPPS_InitializerList)
	{
		return NULL;
	}
	psSource = mpcTypeChecker->TypeOf(pcSource);
	psSource = psSource ? psSource->WithoutReference() : NULL;
	if (!psSource || !psSource->IsClass() || mpcUnit->GetClasses()->IsDerived(psSource->pcClass, pcClass, NULL))
	{
		return NULL;
	}
	if (!mcOverloads.FindConversion(psSource->pcClass, psSource->bConst, pcClass->mpsType, false, NULL) && (mcOverloads.ConvertingConstructorRank(pcClass, psSource, pcSource) == CPPCR_None))
	{
		return NULL;
	}
	psCopy = mpcTypes->Reference(mpcTypes->Const(pcClass->mpsType));
	if (ConvertsToReferred(psSource->pcClass, psSource->bConst, psCopy))
	{
		BindObjectConversion(psSource->pcClass, psSource->bConst, psCopy, false, NULL, &cConversion);
		if (cConversion.mpcFunction->mpsReturn->IsLvalueReference())
		{
			return psCopy;
		}
	}
	return mpcTypes->Reference(pcClass->mpsType, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The class's operator-> for the object (NULL for an object an operator->
// returned), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindArrowOperator(CCPPClass* pcClass, CCPPSyntax* pcObject, CCPPSyntax* pcNode)
{
	CArraySyntax	apcNone;
	CCPPFunction*	pcFunction;

	apcNone.Init();
	pcFunction = mcOverloads.FindFunction(pcClass, mpcUnit->GetOperatorName(CT_MemberByPointer, false), CPPFK_Function, &apcNone, true, pcNode, pcObject ? CalledObject(pcObject, false) : CPPCalledObject(false));
	apcNone.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class (or a base) has a member template of the name that takes
// uiArguments arguments.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasMemberTemplate(CCPPClass* pcClass, int64 lliName, size uiArguments)
{
	return mcOverloads.FindMemberTemplate(pcClass, lliName, uiArguments) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class itself (not a base) has a member template of the name
// that takes uiArguments arguments.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasOwnMemberTemplate(CCPPClass* pcClass, int64 lliName, size uiArguments)
{
	CCPPTemplate*	pcTemplate;

	pcTemplate = mcOverloads.FindMemberTemplate(pcClass, lliName, uiArguments);
	return pcTemplate && (pcTemplate->mpcClass == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether converting psFrom to psTo, the same type but for const and volatile,
// takes none away.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::KeepsQualifiers(SCPP65Type* psTo, SCPP65Type* psFrom)
{
	return mcOverloads.QualificationRank(psTo, psFrom, false) != CPPCR_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of the member template chosen for a call that no member
// function of the name that isn't a template's takes; NULL, with an error,
// if another template is as good (bAmbiguous), or its instances don't take
// the object.  [over.match.best] 2, [over.match.funcs] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::TemplateMember(CCPPTemplate* pcTemplate, CArraySyntax* papcExplicit, CCPPBoundCall* pcBound, ECPPCalledObject eObject, bool bAmbiguous, CCPPSyntaxCallExpression* pcCall)
{
	SCPPObjectParameter	sObject;

	if (bAmbiguous)
	{
		mpcDiagnostics->Error(pcCall, "The call is ambiguous: function templates that take the arguments as well as each other, neither more specialised");
		return NULL;
	}
	sObject = mcOverloads.ObjectParameter(pcTemplate);
	if (sObject.Takes(eObject))
	{
		return mpcUnit->GetInstantiator()->InstantiateFunction(pcTemplate, papcExplicit, pcBound->mpapcArguments, pcCall);
	}
	if (!sObject.Takes(CPPCalledUnqualified(eObject)))
	{
		mpcDiagnostics->Error(pcCall, CPPCalledRvalue(eObject) ? "The function template is declared &, and the object is an rvalue" : "The function template is declared &&, and the object isn't an rvalue");
	}
	else
	{
		mpcDiagnostics->Error(pcCall, CPPCalledConst(eObject) ? "The object is const and the function template isn't of const member functions" : "The object is volatile and the function template isn't of volatile member functions");
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function takes each of the arguments as its parameter's own type, but
// for const and a reference: no argument is converted.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::TakesAsTheyAre(CCPPFunction* pcFunction, CArraySyntax* papcArguments)
{
	SCPP65Type*	psArgument;
	size		i;

	if (pcFunction->mbVariadic || (pcFunction->mapsParameters.NumElements() != papcArguments->NumElements()))
	{
		return false;
	}
	for (i = 0; i < papcArguments->NumElements(); i++)
	{
		psArgument = mpcTypeChecker->ValueTypeOf(papcArguments->GetPtr(i));
		if (!psArgument || !pcFunction->mapsParameters.GetPtr(i)->WithoutReference()->Unqualified()->Equals(psArgument->Unqualified()))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression converts to psTo as a function's argument does, by
// one constructor or conversion function at most.  [over.best.ics]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsConvertible(SCPP65Type* psTo, CCPPSyntax* pcFrom)
{
	SCPP65Type*	psFrom;

	psFrom = mpcTypeChecker->TypeOf(pcFrom);
	return psFrom && (mcOverloads.ConversionRank(psTo, psFrom, pcFrom, true) != CPPCR_None);
}


//////////////////////////////////////////////////////////////////////////
//
// begin or end of a range-for's range (pcRange, an object): the member of
// that name of pcClass that takes nothing, or with no class the function
// of that name that takes the range, of the namespaces around and those
// its type is of.  NULL, quietly, if there is none.  [stmt.ranged] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::BindRangeFunction(int64 lliName, CCPPClass* pcClass, CCPPSyntax* pcRange, CCPPSyntax* pcNode)
{
	CArraySyntax	apcArguments;
	CCPPFunction*	pcFunction;

	apcArguments.Init();
	if (pcClass)
	{
		mpcDiagnostics->BeginSilent();
		pcFunction = mcOverloads.FindFunction(pcClass, lliName, CPPFK_Function, &apcArguments, true, pcNode, CalledObject(pcRange, false));
		mpcDiagnostics->EndSilent();
	}
	else
	{
		apcArguments.Add(pcRange);
		pcFunction = mcOverloads.FindFreeOperator(lliName, NULL, &apcArguments, pcNode);
	}
	apcArguments.Kill();
	return (pcFunction && ReachesFunction(pcFunction, pcClass, pcNode)) ? pcFunction : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the object a member function is called on can only be of the
// class it is declared as, so that its virtual functions are called by
// their labels: an object that is named.  A name that is a reference is
// not one: what it refers to may be of a derived class, as what a pointer
// points to may, and its virtual functions are called through its vtable.
// [expr.call] 1, [class.virtual] 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsNamedObject(CCPPSyntax* pcObject)
{
	CCPPBoundName	cBound;

	pcObject = pcObject->WithoutParentheses();
	if (pcObject->GetKind() != CPPS_IdExpression)
	{
		return false;
	}

	ResolveName((CCPPSyntaxIdExpression*)pcObject, &cBound);
	switch (cBound.meWhat)
	{
	case CPPBN_Variable:
		return !cBound.mpcVariable->mpsType->IsReference();
	case CPPBN_Field:
		return !cBound.mpsField->psType->IsReference();
	case CPPBN_Capture:
		return !cBound.mpsCapture->bReference && !cBound.mpsField->psType->IsReference();
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The object a member function is called on, for the choice among const
// and & and && overloads: pcObject (what a pointer points to with
// bArrow), or the function's own when there is none.
//
//////////////////////////////////////////////////////////////////////////
ECPPCalledObject CCPPBinder::CalledObject(CCPPSyntax* pcObject, bool bArrow)
{
	SCPP65Type*	psType;

	if (!pcObject)
	{
		return CPPCalledObject(mpcTypeChecker->IsConstThis(), mpcTypeChecker->IsVolatileThis());
	}
	psType = mpcTypeChecker->ValueTypeOf(pcObject);
	if (bArrow)
	{
		psType = (psType && psType->IsPointer()) ? psType->psBase : NULL;
	}
	return CPPCalledObject(psType && psType->bConst, psType && psType->bVolatile, !bArrow && mpcTypeChecker->IsRvalue(pcObject));
}


//////////////////////////////////////////////////////////////////////////
//
// What a name used as an expression is (ResolveName), which must be what
// may be named there: a field or a static member of a class, an
// enumerator or a member function.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::BindName(CCPPSyntaxIdExpression* pcId, CCPPBoundName* pcBound)
{
	ResolveName(pcId, pcBound);
	if ((pcBound->meWhat != CPPBN_Nothing) && (pcBound->meWhat != CPPBN_FunctionName))
	{
		if (!mcAccess.CheckSymbol(pcBound->mpcSymbol, pcBound->mpcClass ? pcBound->mpcClass : NamingClass(pcId->mpcName, pcId), pcId) && mcAccess.IsSubstituted(pcId))
		{
			//The template can't take these arguments.  [temp.deduct] 8
			pcBound->meWhat = CPPBN_Nothing;
		}
	}
	if ((pcBound->meWhat != CPPBN_Nothing) && (pcBound->meWhat != CPPBN_FunctionName) && (pcBound->meWhat != CPPBN_Field))
	{
		//A static member or an enumerator of a base, by its name alone.  (A field's is HasOneMeaning's.)
		if (!mcNames.CheckBaseMemberName(pcId->mpcName, pcId))
		{
			pcBound->meWhat = CPPBN_Nothing;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The variable of a static data member of a class that is defined but not
// laid out, which it then is: its own static_assert or enumerator names the
// member as soon as it is defined.  NULL for any other symbol.
// [class.static.data] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPVariable* CCPPBinder::StaticOfWholeClass(CCPPSymbol* pcSymbol)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPClass*						pcClass;

	if ((pcSymbol->meKind != CPPSK_Field) || !pcSymbol->mpcDeclaration || !pcSymbol->mpcDeclaration->mpcParent || (pcSymbol->mpcDeclaration->mpcParent->GetKind() != CPPS_SimpleDeclaration))
	{
		return NULL;
	}
	pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcSymbol->mpcDeclaration->mpcParent;
	if (!pcDeclaration->mpcSpecifiers || !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_STATIC))
	{
		return NULL;
	}
	pcClass = mcNames.MemberScopeClass(pcSymbol);
	if (!pcClass || !pcClass->mpcSpecifier || pcClass->IsComplete() || pcClass->IsBeingMade() || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcSymbol->mpcDeclaration))
	{
		return NULL;
	}
	return mpcUnit->GetVariable(pcSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// What the name is, in *pcBound: the one cascade, in the order a name is looked at.
// It reports nothing and remembers nothing (a local's variable is made again each
// time its function is written): what a name can't be used as is its user's error.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::ResolveName(CCPPSyntaxIdExpression* pcId, CCPPBoundName* pcBound)
{
	CCPPSymbol*		pcSymbol;
	CCPPFunction*	pcIn;
	CCPPClass*		pcClass;
	CCPPClass*		pcEnumeratorClass;
	CCPPClass*		pcMemberClass;
	CCPPClass*		pcLookup;
	CCPPSymbol*		pcMember;
	SCPPBinding*	psBinding;
	SCPPLambda*		psLambda;

	pcBound->meWhat = CPPBN_Nothing;
	pcBound->mpcVariable = NULL;
	pcBound->mpcClass = NULL;
	pcBound->mpsField = NULL;
	pcBound->miOffset = 0;
	pcBound->mpcQualifier = NULL;
	pcBound->mpcVirtualBase = NULL;
	pcBound->mpsCapture = NULL;
	pcBound->mpsEntity = NULL;
	pcSymbol = pcId->mpcName->mpcSymbol;
	pcBound->mpcSymbol = pcSymbol;

	//In a lambda's body, what it captures is its closure's.
	pcBound->mpsCapture = (pcId->mpcName->macpComponents.NumElements() == 1) ? mpcUnit->GetClosures()->FindCapture(pcSymbol) : NULL;
	if (pcBound->mpsCapture)
	{
		pcBound->meWhat = CPPBN_Capture;
		pcBound->mpcClass = mpcUnit->GetClosures()->WritingLambda()->pcClass;
		pcBound->mpsField = pcBound->mpcClass->macFields.Get(pcBound->mpsCapture->uiField);
		pcBound->miOffset = pcBound->mpsField->iOffset;
		return;
	}

	//A constant of the function it is in that it doesn't capture is its value (its object is the type checker's error).
	psLambda = (pcSymbol && (pcId->mpcName->macpComponents.NumElements() == 1)) ? mpcUnit->GetClosures()->WritingLambda() : NULL;
	if (psLambda && mpcUnit->GetClosures()->IsEnclosingConstant(pcSymbol, psLambda))
	{
		pcBound->meWhat = CPPBN_EnclosingConstant;
		return;
	}
	if (!psLambda && pcSymbol && (pcId->mpcName->macpComponents.NumElements() == 1) && mpcUnit->GetClosures()->IsOuterConstant(pcSymbol))
	{
		//A local class's member function, and a constant of the function the class is in.  [class.local] 1
		pcBound->meWhat = CPPBN_EnclosingConstant;
		return;
	}
	if (mpcUnit->GetStrings()->IsFunctionName(pcId))
	{
		pcBound->meWhat = CPPBN_FunctionName;
		return;
	}
	if (!pcSymbol && mcOverloads.NamesOperator(pcId->mpcName))
	{
		//operator+, which has no symbol.  [over.oper] 1
		pcBound->meWhat = CPPBN_Function;
		return;
	}

	//A pointer or reference parameter of the template being generated is its argument: P is &g, R is g.
	psBinding = (pcSymbol && (pcSymbol->meKind == CPPSK_ValueParameter)) ? mpcUnit->GetContext()->FindBinding(pcSymbol) : NULL;
	if (psBinding && psBinding->sValue.IsAddress())
	{
		pcBound->meWhat = CPPBN_TemplateArgument;
		pcBound->mpsEntity = psBinding->sValue.psEntity;
		return;
	}

	//A static member is the variable of the class the name means: every instance of a class template has its own
	//under the template's symbol.  SIZE::Max with SIZE bound to a class, STwice<7>::Value, and in a member function
	//of an instance its own Max.
	pcBound->mpcVariable = NULL;
	if (!pcSymbol || (pcSymbol->meKind == CPPSK_Field))
	{
		pcMemberClass = NULL;
		pcMember = mcNames.QualifiedMember(pcId->mpcName, CPPSK_Field, pcId, &pcMemberClass);
		if (!pcMemberClass && pcSymbol && (pcId->mpcName->macpComponents.NumElements() == 1))
		{
			pcIn = mpcUnit->GetClosures()->OuterFunction();
			pcMemberClass = (pcIn && pcIn->mpcClass && pcIn->mpcClass->mpcTemplate) ? pcIn->mpcClass : NULL;
		}
		if (pcMemberClass)
		{
			pcBound->mpcVariable = mpcUnit->GetClasses()->FindStatic(pcMemberClass, mpcUnit->GetComponentName(pcId->mpcName->GetLast()));
			//T::s, which has no symbol until T is a class.
			pcBound->mpcSymbol = (pcBound->mpcVariable && !pcSymbol) ? pcMember : pcSymbol;
		}
	}

	//A local, a parameter, a global or a static member; pi<int> a variable template's instance.
	if (!pcBound->mpcVariable && pcSymbol && (pcSymbol->meKind == CPPSK_VariableTemplate))
	{
		pcBound->mpcVariable = mpcUnit->GetInstantiator()->VariableInstance(pcId->mpcName, pcId);
	}
	if (!pcBound->mpcVariable && pcSymbol)
	{
		pcBound->mpcVariable = mpcUnit->GetVariable(pcSymbol);
		pcBound->mpcVariable = pcBound->mpcVariable ? pcBound->mpcVariable : StaticOfWholeClass(pcSymbol);
	}
	if (!pcBound->mpcVariable && pcSymbol && (pcSymbol->meKind == CPPSK_Variable))
	{
		//A static local of the function a local class is in, named in one of the class's member functions: the static of the class's instance of its function.
		pcIn = mpcUnit->GetClosures()->OuterFunction();
		pcBound->mpcVariable = mpcUnit->GetClosures()->EnclosingStatic(pcSymbol, (pcIn && pcIn->mpcClass) ? pcIn->mpcClass->mpcBindings : NULL);
	}
	if (pcBound->mpcVariable)
	{
		pcBound->meWhat = CPPBN_Variable;
		return;
	}

	if (!pcSymbol || ((pcSymbol->meKind == CPPSK_Enumerator) && !CCPPEnums::IsOutsideTemplates(pcSymbol->mpcDeclaration)))
	{
		pcSymbol = mcNames.NamedEnumerator(pcId->mpcName, pcId, &pcEnumeratorClass);
		pcBound->mpcSymbol = pcSymbol;
	}
	if (pcSymbol && ((pcSymbol->meKind == CPPSK_Enumerator) || (pcSymbol->meKind == CPPSK_ValueParameter)))
	{
		pcBound->meWhat = CPPBN_Constant;
		return;
	}
	if (pcSymbol && (pcSymbol->meKind == CPPSK_Function))
	{
		pcBound->meWhat = CPPBN_Function;
		return;
	}
	if (pcSymbol && (pcSymbol->meKind == CPPSK_FunctionTemplate))
	{
		pcBound->meWhat = CPPBN_FunctionTemplate;
		return;
	}

	if (!pcSymbol && mcOverloads.NamesMemberFunction(pcId->mpcName))
	{
		//T::k, which has no symbol until T is a class.  [temp.dep.expr] 3
		pcBound->meWhat = CPPBN_Function;
		return;
	}

	//A field of this, of the base a qualifier names (B::a) if it does; a name in a template that the parser could not
	//resolve may be one too.  In a static member function it is the class's field still, which has no object there:
	//only what doesn't evaluate it (sizeof, decltype) can name it.  [expr.prim.general] 13
	pcClass = mpcUnit->GetClosures()->ThisClass();
	pcIn = mpcUnit->GetClosures()->OuterFunction();
	if (!pcClass && pcIn && pcIn->mbStatic)
	{
		pcClass = pcIn->mpcClass;
	}
	if (pcSymbol && (pcSymbol->meKind == CPPSK_Field) && pcClass)
	{
		pcLookup = pcId->mpcName->IsQualifiedByClass() ? mcNames.GetComponentClass(pcId->mpcName->GetQualifier(), NULL, pcId, pcClass) : NULL;
		if (pcLookup && (pcLookup != pcClass) && mpcUnit->GetClasses()->IsDerived(pcClass, pcLookup, NULL))
		{
			pcBound->mpcQualifier = pcLookup;
		}
		pcBound->mpsField = (pcBound->mpcQualifier ? pcBound->mpcQualifier : pcClass)->FindFieldSymbol(pcSymbol, &pcBound->miOffset, &pcBound->mpcVirtualBase);
	}
	else if (!pcSymbol && pcClass && (pcId->mpcName->macpComponents.NumElements() == 1))
	{
		pcBound->mpsField = pcClass->FindField(mpcUnit->GetComponentName(pcId->mpcName->GetLast()), &pcBound->miOffset, &pcBound->mpcVirtualBase);
		if (pcBound->mpsField && !pcClass->HasUsing(pcBound->mpsField->lliName) && InDependentBase(pcClass, pcClass->FindFieldClass(pcBound->mpsField)))
		{
			//A name that isn't qualified isn't looked for in a base that depends on a template parameter.  [temp.dep] 3
			mpcDiagnostics->ReportOnce(pcId, "The name is declared only in a base class that depends on a template parameter: it is named this->name there");
			pcBound->mpsField = NULL;
		}
	}
	if (pcBound->mpsField)
	{
		pcBound->meWhat = CPPBN_Field;
		pcBound->mpcClass = pcClass;
		pcLookup = pcBound->mpcQualifier ? pcBound->mpcQualifier : pcClass;
		HasOneMember(pcClass, pcLookup, pcLookup->FindFieldClass(pcBound->mpsField), pcId);
		HasOneMeaning(pcLookup, pcBound->mpsField->pcSymbol->mlliName, pcId);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcDeclaring, a base of the class template instance pcClass, is
// reached through one of its bases that its template names with its
// parameters (CCPPScope::IsDependentBase).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::InDependentBase(CCPPClass* pcClass, CCPPClass* pcDeclaring)
{
	CCPPScope*	pcScope;
	CCPPScope*	pcBaseScope;
	CCPPClass*	pcBase;
	size		i;
	size		j;

	pcScope = (pcClass->mpcTemplate && pcClass->mpcSymbol) ? pcClass->mpcSymbol->mpcMembers : NULL;
	if (!pcScope || !pcDeclaring || (pcDeclaring == pcClass) || (pcScope->muiDependentBases == 0))
	{
		return false;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		pcBase = pcClass->macBases.Get(i)->pcClass;
		if ((pcBase != pcDeclaring) && !mpcUnit->GetClasses()->IsDerived(pcBase, pcDeclaring, NULL))
		{
			continue;
		}
		pcBaseScope = pcBase->mpcSymbol ? pcBase->mpcSymbol->mpcMembers : NULL;
		for (j = 0; j < pcScope->mapcBases.NumElements(); j++)
		{
			if (pcScope->mapcBases.GetPtr(j) == pcBaseScope)
			{
				return pcScope->IsDependentBase(j);
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// object.name and pointer->name, once the object's class is known: the class's field
// of the name, or a base's, with where it is in the object (CPPBN_Field), or else its
// static member, which a member variable template's instance is (CPPBN_Variable).
// False if it has neither (CPPBN_Nothing), if two of its bases each have the name
// (HasOneMeaning), or the class can't be completed, which is reported at pcNode.  In the class's own
// definition it needn't be complete: a member function's trailing return type names
// the members declared before it (auto Get(void) -> decltype(this->m)), which haven't
// been placed yet.  [expr.ref] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindMember(CCPPClass* pcClass, CCPPSyntaxName* pcName, CCPPSyntax* pcNode, CCPPBoundName* pcBound)
{
	int64		lliName;
	CCPPClass*	pcLookup;
	CCPPClass*	pcDeclaring;
	CCPPSymbol*	pcSymbol;

	pcBound->meWhat = CPPBN_Nothing;
	pcBound->mpcSymbol = NULL;
	pcBound->mpcVariable = NULL;
	pcBound->mpcClass = pcClass;
	pcBound->mpsField = NULL;
	pcBound->miOffset = 0;
	pcBound->mpcQualifier = NULL;
	pcBound->mpcVirtualBase = NULL;
	if (!pcClass || !mpcUnit->GetClasses()->MembersKnown(pcClass, pcNode))
	{
		return false;
	}
	if (!mpcUnit->GetClasses()->IsDefinedBefore(pcClass, pcNode))
	{
		//[expr.ref] 2, [basic.types] 5
		return mpcDiagnostics->ReportOnce(pcNode, "The class is incomplete here: it is defined further on");
	}
	lliName = mpcUnit->GetComponentName(pcName->GetLast());
	pcLookup = pcClass;
	if (pcName->IsQualifiedByClass())
	{
		pcLookup = mcNames.QualifierClass(pcClass, pcName->GetQualifier(), pcNode);
		if (!pcLookup)
		{
			return false;
		}
		pcBound->mpcQualifier = (pcLookup != pcClass) ? pcLookup : NULL;
	}
	if (!HasOneMeaning(pcLookup, lliName, pcNode))
	{
		return false;
	}
	pcBound->mpsField = pcLookup->FindField(lliName, &pcBound->miOffset, &pcBound->mpcVirtualBase);
	if (pcBound->mpsField)
	{
		pcBound->meWhat = CPPBN_Field;
		pcBound->mpcSymbol = pcBound->mpsField->pcSymbol;
		HasOneMember(pcClass, pcLookup, pcLookup->FindFieldClass(pcBound->mpsField), pcNode);
	}
	else
	{
		//object.size<char> is its class's member variable template's instance for the arguments (each a static member
		//of the name).  [temp.variable] 1
		pcSymbol = pcName->GetLast()->mbTemplateArguments ? pcLookup->FindMemberSymbol(lliName, CPPSK_VariableTemplate, &pcDeclaring) : NULL;
		pcBound->mpcVariable = pcSymbol ? mpcUnit->GetInstantiator()->ClassVariableInstance(pcSymbol, pcName->GetLast(), pcLookup, pcNode) : mpcUnit->GetClasses()->FindStatic(pcClass, lliName);
		if (!pcBound->mpcVariable)
		{
			return false;
		}
		pcBound->meWhat = CPPBN_Variable;
		pcBound->mpcSymbol = pcBound->mpcVariable->mpcSymbol;
	}

	//It is the member whether or not it may be named here: that it may not is an error of its own.
	if (mcAccess.CheckSymbol(pcBound->mpcSymbol, pcClass, pcNode))
	{
		mcAccess.CheckProtectedObject(pcBound->mpcSymbol ? pcBound->mpcSymbol->mpcDeclaration : NULL, pcClass, pcNode);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of pcClass has one pcBase to be (the class itself, or a
// base it has once): an error (and false) for a base it has more than once,
// which a pcClass doesn't become, nor is a member of it the class's without
// saying whose.  [class.mi] 4, [class.member.lookup]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasOneBase(CCPPClass* pcClass, CCPPClass* pcBase, CCPPSyntax* pcNode)
{
	return (mpcUnit->GetClasses()->CountBases(pcClass, pcBase) <= 1) || mpcDiagnostics->ReportOnce(pcNode, "The base class is in the class more than once: say which is meant with a qualified name or a cast to a class between");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member that pcDeclaring declares (a field or a member function
// that isn't static; NULL when it isn't known), found in pcLookup, is one
// member of an object of pcClass: the object has one pcLookup (itself, or
// the base that qualifies the member's name) and that one pcDeclaring.  An
// error (and false) if not.  [class.member.lookup], [expr.ref] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasOneMember(CCPPClass* pcClass, CCPPClass* pcLookup, CCPPClass* pcDeclaring, CCPPSyntax* pcNode)
{
	return HasOneBase(pcClass, pcLookup, pcNode) && (!pcDeclaring || HasOneBase(pcLookup, pcDeclaring, pcNode));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member's name, looked up in the class, means one thing: an
// error (and false) if two of its bases each declare it and neither's is
// hidden (CCPPNames::IsAmbiguousInBases), whatever each declares it as and
// whether or not one would fit better.  [class.member.lookup] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasOneMeaning(CCPPClass* pcClass, int64 lliName, CCPPSyntax* pcNode)
{
	return !mcNames.IsAmbiguousInBases(pcClass, lliName) || mpcDiagnostics->ReportOnce(pcNode, "The name is a member of more than one of the class's bases");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pcClass becomes its base pcBase at pcNode, or the base the
// class, as a pointer, a reference or a pointer to a member does: the base
// is there once and may be reached.  An error (and false) if not.
// [conv.ptr] 3, [conv.mem] 2, [expr.static.cast] 2, 11, 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesBase(CCPPClass* pcClass, CCPPClass* pcBase, CCPPSyntax* pcNode)
{
	return HasOneBase(pcClass, pcBase, pcNode) && mcAccess.CheckBase(pcClass, pcBase, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of pcClass is made from arguments that aren't a list in
// braces: by a constructor, or from none.  A class with no constructor is
// an aggregate, whose members only a list in braces gives values: S(1, 2),
// S s = 1 and (S)1 are errors (and false) where S{1, 2} isn't.
// [dcl.init] 17, [dcl.init.aggr]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ConstructsWithoutBraces(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode)
{
	CCPPBoundConstruction	cBound;

	if ((papcArguments->NumElements() == 0) || !BindConstruction(pcClass, papcArguments, pcNode, &cBound, false, true))
	{
		//(What doesn't bind, or is protected, is reported where it is made.)
		return true;
	}
	return (cBound.meHow != CPPBO_Aggregate) || mpcDiagnostics->ReportOnce(pcNode, "The class has no constructor for this: its members are given values by a list in braces");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's copy constructor is deleted: the one it declares is,
// or it declares none but declares a move (which deletes the one the
// compiler would declare), or the one the compiler writes can't copy a
// base or a field (CopiesParts).  [class.copy] 7, 11
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsCopyDeleted(CCPPClass* pcClass)
{
	CCPPFunction*	pcCopy;

	pcCopy = pcClass->GetCopier(false, false);
	if (pcCopy)
	{
		return pcCopy->mbDeleted;
	}
	if (pcClass->GetCopier(false, true) || pcClass->GetCopier(true, true))
	{
		return true;
	}
	return !CopiesParts(pcClass, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of the class can't be made from an rvalue of it: the
// move constructor it declares is deleted, or with none the copy
// constructor it declares; with neither, the move the compiler writes
// makes it (MovesParts) or, where that is deleted or there is none, the
// copy does (IsCopyDeleted).  [class.copy] 9, 11
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsMoveDeleted(CCPPClass* pcClass)
{
	CCPPFunction*	pcCopier;

	pcCopier = pcClass->GetCopier(false, true);
	if (!pcCopier)
	{
		pcCopier = pcClass->GetCopier(false, false);
	}
	if (pcCopier)
	{
		return pcCopier->mbDeleted;
	}
	return !MovesParts(pcClass, false) && IsCopyDeleted(pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's objects can't be assigned unless it says how: the
// compiler may not write its operator=, as a move it declares takes its
// copies away (CCPPClass::IsCopyDeleted), or it is a lambda's closure, or
// the operator= the compiler writes can't assign a base or a field
// (CopiesParts).  bRvalue: what is assigned is an rvalue, which the move
// assignment the compiler writes takes where it can (MovesParts), whatever
// the copy assignment can't.  [class.copy] 18, 20, 23, [expr.prim.lambda] 20
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsAssignmentDeleted(CCPPClass* pcClass, bool bRvalue)
{
	if (pcClass->GetCopier(true, false) || (bRvalue && MovesParts(pcClass, true)))
	{
		return false;
	}
	if (pcClass->IsCopyDeleted() || pcClass->mpsLambda)
	{
		return true;
	}
	return !CopiesParts(pcClass, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// What declares, = default, the constructor (the operator=, bAssignment)
// the compiler writes that takes an lvalue of the class, or an rvalue of it
// (bRvalue: its move, where that moves it).  NULL if the class doesn't.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CCPPBinder::DefaultedCopier(CCPPClass* pcClass, bool bAssignment, bool bRvalue)
{
	CCPPFunction*	pcFunction;
	bool			bMove;

	bMove = bRvalue && MovesParts(pcClass, bAssignment);
	if (bAssignment)
	{
		return bMove ? pcClass->mpcDefaultedMoveAssignment : pcClass->mpcDefaultedAssignment;
	}
	pcFunction = pcClass->GetCopier(false, bMove, true);
	return (pcFunction && pcFunction->mbImplicit) ? pcFunction->mpcDeclarator : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of the class may be copied or moved (assigned,
// bAssignment) at pcNode by what the compiler writes for it: one that is
// declared = default has the access of its declaration.  pcAssigned is the
// class of the object assigned, NULL for this's.  An error, and
// false, if not.  [class.access] 4, [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesCopier(CCPPClass* pcClass, CCPPClass* pcAssigned, bool bAssignment, bool bRvalue, CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = DefaultedCopier(pcClass, bAssignment, bRvalue);
	if (!bAssignment && !IsBaseInitialiser(pcNode))
	{
		//An object of its own.
		pcAssigned = pcClass;
	}
	return !pcDeclarator || (mcAccess.Check(pcDeclarator, pcClass, pcNode) && mcAccess.CheckProtectedObject(pcDeclarator, pcAssigned, pcNode));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the copy constructor the compiler writes for the class takes
// pcSource, one of its objects: a const object only where each part's copy
// does, and never a volatile one, whose move takes none either.  An error
// (and false) if not.  [class.copy] 8, 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopierTakes(CCPPClass* pcClass, CCPPSyntax* pcSource, CCPPSyntax* pcNode)
{
	if (mpcTypeChecker->IsVolatileObject(pcSource))
	{
		return mpcDiagnostics->ReportOnce(pcNode, "The class's copy constructor takes an object that isn't volatile: a volatile object can't be copied");
	}
	if (!mpcTypeChecker->IsRvalue(pcSource) && mpcTypeChecker->IsConstObject(pcSource) && !CopiesFromConst(pcClass, false))
	{
		return mpcDiagnostics->ReportOnce(pcNode, "The class's copy constructor takes an object that isn't const, as a member's or a base's does: a const object can't be copied");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an rvalue of the class is moved part by part: the class has a
// move constructor (a move assignment, bAssignment) that is the compiler's
// to write, and each part can be moved.  One that can't move a part is
// deleted, and a deleted move is passed over: the rvalue is copied, as it
// is for a class with no move.  [class.copy] 9, 11, 20, 23
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::MovesParts(CCPPClass* pcClass, bool bAssignment)
{
	return (bAssignment ? pcClass->HasMoveAssignment() : pcClass->HasMoveConstructor()) && CopiesParts(pcClass, bAssignment, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of a constructor template of the class that makes an object
// from an rvalue of it (a const one, bConst), better than any constructor
// that is no template's: template<class T> S(T&&) where neither the class
// nor the compiler declares S(S&&).  NULL if there is none.  Remembered by
// the class.  [over.match.best] 1, [class.copy] 9
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::MovingInstance(CCPPClass* pcClass, bool bConst)
{
	CCPPSyntaxImplicitArgument*	pcObject;
	CCPPFunction*				pcMover;
	SCPP65Type*					psType;
	CArraySyntax				apcArguments;

	if (pcClass->mabMovers[bConst] || !pcClass->mpcSpecifier || !HasOwnMemberTemplate(pcClass, pcClass->mlliName, 1))
	{
		return pcClass->mapcMovers[bConst];
	}
	//(Asked again while its arguments are deduced, it is none.)
	pcClass->mabMovers[bConst] = true;
	psType = bConst ? mpcTypes->Const(pcClass->mpsType) : pcClass->mpsType;
	pcObject = mpcUnit->GetDesugarings()->TypedArgument(psType, pcClass->mpcSpecifier);
	apcArguments.Init();
	apcArguments.Add(pcObject);
	mpcDiagnostics->BeginSilent();
	pcMover = mcOverloads.FindConstructor(pcClass, &apcArguments, pcObject, false);
	if (pcMover && (!pcMover->mpcTemplate || (!pcClass->HasCopyConstructor() && !mcOverloads.InstanceCopies(pcClass, pcObject))))
	{
		pcMover = NULL;
	}
	mpcDiagnostics->EndSilent();
	apcArguments.Kill();
	pcClass->mapcMovers[bConst] = pcMover;
	return pcMover;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether making an object of the class from pcSource, one of its objects,
// is its bytes: the constructor chosen for it is the compiler's, declared
// = default or not declared, and so is each part's.  [class.copy] 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesTrivially(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	CCPPFunction*	pcConstructor;
	CArraySyntax	apcArguments;
	bool			bMove;

	bMove = mpcTypeChecker->IsRvalue(pcSource);
	if (CopiesByConstructor(pcClass, pcSource))
	{
		apcArguments.Init();
		apcArguments.Add(pcSource);
		mpcDiagnostics->BeginSilent();
		pcConstructor = mcOverloads.FindConstructor(pcClass, &apcArguments, pcSource, false);
		mpcDiagnostics->EndSilent();
		apcArguments.Kill();
		if (!pcConstructor || !pcConstructor->mbImplicit || pcConstructor->mpcTemplate || (pcConstructor->mapsParameters.NumElements() == 0))
		{
			return false;
		}
		bMove = pcConstructor->mapsParameters.GetPtr(0)->bRvalue;
	}
	return CopiesPartsTrivially(pcClass, false, bMove);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the copy constructor the compiler writes for the class (its
// operator=, bAssignment), or its move, bMove, copies its bytes: it has no
// vtable, and none the program writes does a part of it.
// [class.copy] 12, 25
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesPartsTrivially(CCPPClass* pcClass, bool bAssignment, bool bMove)
{
	SCPP65Type*	psType;
	SCPP65Type*	psSource;
	size		i;
	bool		bConst;

	if (pcClass->HasVtable())
	{
		return false;
	}
	bMove = bMove && MovesParts(pcClass, bAssignment);
	bConst = !bMove && CopiesFromConst(pcClass, bAssignment);
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psType = pcClass->BaseType(i);
		psSource = mpcTypes->Qualified(psType, bConst, false);
		if ((bAssignment ? PartAssigner(psSource, psType, bMove) : PartCopier(psSource, bMove)) || !CopiesPartsTrivially(psType->pcClass, bAssignment, bMove))
		{
			return false;
		}
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psType = pcClass->InnermostFieldType(i);
		if (!psType->IsClass())
		{
			continue;
		}
		psSource = FieldSource(pcClass, i, bConst);
		if ((bAssignment ? PartAssigner(psSource, psType, bMove) : PartCopier(psSource, bMove)) || !CopiesPartsTrivially(psType->pcClass, bAssignment, bMove && !psSource->bConst))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the class's field of the number (or of its elements), as the
// function that copies the class's objects finds it in the one it copies:
// const in a const object, bConst, unless it is mutable.  [class.copy] 15
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPBinder::FieldSource(CCPPClass* pcClass, size uiField, bool bConst)
{
	SCPP65Type*	psType;

	psType = pcClass->InnermostFieldType(uiField);
	return mpcTypes->Qualified(psType, psType->bConst || (bConst && !pcClass->macFields.Get(uiField)->bMutable), psType->bVolatile);
}


//////////////////////////////////////////////////////////////////////////
//
// The constructor that makes an object that is part of another from the
// other's, which is psSource, const and volatile as it is there: the one
// the class declares that best takes it (FindCopier), or moves it, bMove,
// which a constructor template's instance may do better (MovingInstance).
// NULL if its own parts are done.  [class.copy] 15
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::PartCopier(SCPP65Type* psSource, bool bMove)
{
	CCPPFunction*	pcCopier;

	pcCopier = (bMove && !psSource->bVolatile) ? MovingInstance(psSource->pcClass, psSource->bConst) : NULL;
	if (!pcCopier && ((FindCopier(psSource, psSource, false, bMove, &pcCopier) != CPPCP_Function) || pcCopier->mbImplicit))
	{
		return NULL;
	}
	return pcCopier;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of the class is copied as its bytes, or moved so,
// bMove: no constructor but the compiler's own makes it or a part of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesAsBytes(CCPPClass* pcClass, bool bMove)
{
	if (!pcClass->IsTriviallyCopyable() || (bMove && MovingInstance(pcClass, false)))
	{
		return false;
	}
	if (!bMove || !MovesParts(pcClass, false))
	{
		return true;
	}
	return MovesPartsAsBytes(pcClass, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each base and field of the class, which the compiler's own
// constructor moves (its operator= does, bAssignment), is moved as its
// bytes (MovesPartAsBytes).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::MovesPartsAsBytes(CCPPClass* pcClass, bool bAssignment)
{
	SCPP65Type*	psType;
	size		i;

	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if (!MovesPartAsBytes(pcClass->BaseType(i), bAssignment))
		{
			return false;
		}
	}
	for (i = 0; !pcClass->mbUnion && (i < pcClass->macFields.NumElements()); i++)
	{
		psType = pcClass->InnermostFieldType(i);
		if (psType->IsClass() && !MovesPartAsBytes(psType, bAssignment))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a part psPart of a class, a base or a field that is an object, is
// moved (assigned so, bAssignment) as its bytes: by no template's instance,
// and a const one, which is copied, by none that takes it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::MovesPartAsBytes(SCPP65Type* psPart, bool bAssignment)
{
	if (bAssignment)
	{
		return !MovingAssignment(psPart->pcClass) && AssignsAsBytes(psPart->pcClass, true);
	}
	return psPart->bConst ? !MovingInstance(psPart->pcClass, true) : CopiesAsBytes(psPart->pcClass, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance of an operator= template of the class that assigns an rvalue
// of it, better than any operator= that is no template's, the compiler's
// too: template<class T> S& operator=(T&&) where neither the class nor the
// compiler declares S& operator=(S&&).  NULL if there is none.  Remembered
// by the class.  [over.match.best] 1, [class.copy] 20
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::MovingAssignment(CCPPClass* pcClass)
{
	CCPPSyntaxImplicitArgument*	pcObject;
	CCPPFunction*				pcMover;
	CArraySyntax				apcArguments;
	int64						lliName;

	lliName = mpcUnit->GetOperatorName(CT_Assignment, false);
	if (pcClass->mbMovingAssignment || !pcClass->mpcSpecifier || !HasOwnMemberTemplate(pcClass, lliName, 1))
	{
		return pcClass->mpcMovingAssignment;
	}
	//(Asked again while its arguments are deduced, it is none.)
	pcClass->mbMovingAssignment = true;
	pcObject = mpcUnit->GetDesugarings()->TypedArgument(pcClass->mpsType, pcClass->mpcSpecifier);
	apcArguments.Init();
	apcArguments.Add(pcObject);
	mpcDiagnostics->BeginSilent();
	pcMover = mcOverloads.FindOperator(pcClass, lliName, &apcArguments, pcObject, CPPCO_Object);
	mpcDiagnostics->EndSilent();
	apcArguments.Kill();
	pcClass->mpcMovingAssignment = (pcMover && pcMover->mpcTemplate) ? pcMover : NULL;
	return pcClass->mpcMovingAssignment;
}


//////////////////////////////////////////////////////////////////////////
//
// The operator= that assigns psObject, part of another object, from the
// other's, which is psSource, each const and volatile as it is there: the
// one the class declares that best takes them (FindCopier), or moves it,
// bMove, which an operator= template's instance may do better
// (MovingAssignment).  NULL if its own parts are done.  [class.copy] 28
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::PartAssigner(SCPP65Type* psSource, SCPP65Type* psObject, bool bMove)
{
	CCPPFunction*	pcCopier;

	pcCopier = (bMove && !psSource->bVolatile && !psObject->bVolatile) ? MovingAssignment(psSource->pcClass) : NULL;
	if (!pcCopier && ((FindCopier(psSource, psObject, true, bMove, &pcCopier) != CPPCP_Function) || pcCopier->mbImplicit))
	{
		return NULL;
	}
	return pcCopier;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the operator= the compiler writes for the class assigns an object
// of it as its bytes, or moves it so, bMove: no part of it has an operator=
// for it, and it has no vtable pointers, which stay.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::AssignsAsBytes(CCPPClass* pcClass, bool bMove)
{
	if (!pcClass->IsTriviallyAssignable() || pcClass->HasVtable())
	{
		return false;
	}
	if (!bMove || !MovesParts(pcClass, true))
	{
		return true;
	}
	return MovesPartsAsBytes(pcClass, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's copy constructor (its copy assignment, bAssignment)
// takes a const object: the one it declares does, or with none each base's
// and each field's does, which makes the one the compiler writes
// C(const C&); otherwise that is C(C&).  [class.copy] 8, 18
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesFromConst(CCPPClass* pcClass, bool bAssignment)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psType;
	size			i;
	bool			bDeclared;

	bDeclared = false;
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (!IsCopierOf(pcClass, pcFunction, bAssignment))
		{
			continue;
		}
		psType = pcFunction->mapsParameters.GetPtr(0);
		if (psType->IsClass() || (!psType->bRvalue && psType->psBase->bConst))
		{
			return true;
		}
		bDeclared = bDeclared || !psType->bRvalue;
	}
	if (bDeclared || pcClass->mbUnion)
	{
		return !bDeclared;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if (!CopiesFromConst(pcClass->macBases.Get(i)->pcClass, bAssignment))
		{
			return false;
		}
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psType = pcClass->InnermostFieldType(i);
		if (psType->IsClass() && !CopiesFromConst(psType->pcClass, bAssignment))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the copy constructor the compiler writes for the class can copy
// each of its parts: the move constructor, bRvalue; the copy or the move
// assignment, bAssignment.  One that can't is deleted.  A base or a field
// that is an object is done by its own class (CopiesPart).  A reference
// can't be assigned, nor an rvalue reference copied, nor a const field
// that is no object assigned.  A union's fields are copied as its bytes.
// [class.copy] 11, 23
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesParts(CCPPClass* pcClass, bool bAssignment, bool bRvalue)
{
	CCPP65Types*	pcTypes;
	SCPP65Type*		psType;
	size			i;
	bool			bConst;

	bConst = !bRvalue && CopiesFromConst(pcClass, bAssignment);
	pcTypes = mpcUnit->GetTypes();
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psType = pcClass->BaseType(i);
		if (!CopiesPart(pcTypes->Qualified(psType, bConst, false), psType, pcClass, true, bAssignment, bRvalue))
		{
			return false;
		}
	}
	for (i = 0; !pcClass->mbUnion && (i < pcClass->macFields.NumElements()); i++)
	{
		psType = pcClass->InnermostFieldType(i);
		if (psType->IsReference())
		{
			if (bAssignment || (psType->bRvalue && !bRvalue))
			{
				return false;
			}
		}
		else if (!psType->IsClass())
		{
			if (bAssignment && psType->bConst)
			{
				return false;
			}
		}
		else if (!CopiesPart(FieldSource(pcClass, i, bConst), psType, pcClass, false, bAssignment, bRvalue))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function the compiler writes for pcFrom can copy (move,
// bRvalue; assign, bAssignment) its part of class pcPart, a base (bBase)
// or a field: what pcPart has for it is one function (FindCopier) that
// isn't deleted and that pcFrom reaches, and for a part made, its
// destructor likewise; where pcPart declares none, its own that the
// compiler writes, if that isn't deleted, which takes no volatile object
// and assigns to none.  psSource is the part copied from, a pcPart, const or
// volatile as it is, and psObject the field assigned to.
// [class.copy] 8, 11, 18, 23
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopiesPart(SCPP65Type* psSource, SCPP65Type* psObject, CCPPClass* pcFrom, bool bBase, bool bAssignment, bool bRvalue)
{
	CCPPClass*		pcPart;
	CCPPFunction*	pcFunction;
	ECPPCopier		eCopier;

	pcPart = psSource->pcClass;
	if (!bAssignment && !DestroysPart(pcPart, pcFrom, bBase))
	{
		return false;
	}
	pcFunction = !bRvalue ? NULL : (bAssignment ? ((psObject->bConst || psObject->bVolatile) ? NULL : MovingAssignment(pcPart)) : MovingInstance(pcPart, psSource->bConst));
	if (pcFunction)
	{
		return !pcFunction->mbDeleted && mcAccess.ClassReaches(pcFunction->mpcDeclarator, pcPart, pcFrom, bBase);
	}
	eCopier = FindCopier(psSource, psObject, bAssignment, bRvalue, &pcFunction);
	if ((eCopier == CPPCP_None) || (eCopier == CPPCP_Ambiguous))
	{
		return false;
	}
	if (eCopier == CPPCP_Function)
	{
		if (pcFunction->mbDeleted || !mcAccess.ClassReaches(pcFunction->mpcDeclarator, pcPart, pcFrom, bBase))
		{
			return false;
		}
		if (!pcFunction->mbImplicit)
		{
			return true;
		}
		//(Declared = default: the compiler's own, with the access it is declared with.)
	}
	if (psSource->bVolatile)
	{
		//The compiler's own take a const object.
		return false;
	}
	if (bAssignment)
	{
		//The compiler's own operator= is no const member, nor a volatile one.
		return !psObject->bConst && !psObject->bVolatile && !IsAssignmentDeleted(pcPart, bRvalue) && mcAccess.ClassReaches(DefaultedCopier(pcPart, true, bRvalue), pcPart, pcFrom, bBase);
	}
	return !(bRvalue ? IsMoveDeleted(pcPart) : IsCopyDeleted(pcPart));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction is a constructor of pcClass that makes an object
// from another of the class, to copy or to move it (an operator= that
// takes one, bAssignment): what the class declares (= default too), no
// template's instance, its first parameter a reference to the class (or,
// an operator='s, an object of it) and any others with defaults.
// [class.copy] 2, 3, 17, 19
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsCopierOf(CCPPClass* pcClass, CCPPFunction* pcFunction, bool bAssignment)
{
	SCPP65Type*	psParameter;

	if (bAssignment ? (pcFunction->mlliName != mpcUnit->GetOperatorName(CT_Assignment, false)) : (pcFunction->meKind != CPPFK_Constructor))
	{
		return false;
	}
	if ((pcFunction->mbImplicit && !pcFunction->mpcDeclarator) || pcFunction->mpcTemplate || pcFunction->mpcInherited || (pcFunction->mapsParameters.NumElements() == 0) || (pcFunction->RequiredParameters() > 1))
	{
		return false;
	}
	psParameter = pcFunction->mapsParameters.GetPtr(0);
	if (psParameter->IsReference())
	{
		return psParameter->psBase->IsClass() && (psParameter->psBase->pcClass == pcClass);
	}
	return bAssignment && psParameter->IsClass() && (psParameter->pcClass == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// What copies an object of the class that is a part of another being
// copied by the function the compiler writes for it: the constructor (the
// operator=, bAssignment) the class declares that best takes an lvalue of
// the class, or an rvalue (bRvalue), const and volatile as psSource is,
// chosen as a call's is among those that copy or move ([over.ics.rank] 3):
// T& before const T& for what isn't const, T&& before const T&& before
// const T& for an rvalue, and only a volatile T& or T&& for what is volatile.  An
// operator= of a const or a volatile field (psObject) is such a member, and
// for one that isn't const the one that isn't const comes first.  CPPCP_Ambiguous if two take it as well: the same
// parameter with different defaults, or an operator= taking the object by
// value beside one taking a reference.  CPPCP_None if the class declares
// some and none takes it; CPPCP_Own if it declares none.
// [class.copy] 11, 23
//
//////////////////////////////////////////////////////////////////////////
ECPPCopier CCPPBinder::FindCopier(SCPP65Type* psSource, SCPP65Type* psObject, bool bAssignment, bool bRvalue, CCPPFunction** ppcFunction)
{
	CCPPClass*		pcClass;
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcMaker;
	SCPP65Type*		psParameter;
	SCPP65Type*		psReferred;
	size			i;
	size			uiTaking;
	size			uiBest;
	int				iRank;
	int				iBest;
	bool			bDeclared;
	bool			bByValue;

	pcClass = psSource->pcClass;
	*ppcFunction = NULL;
	bDeclared = false;
	bByValue = false;
	uiTaking = 0;
	uiBest = 0;
	iBest = 0;
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (!IsCopierOf(pcClass, pcFunction, bAssignment))
		{
			continue;
		}
		bDeclared = true;
		psParameter = pcFunction->mapsParameters.GetPtr(0);
		iRank = 0;
		if (!psParameter->IsReference())
		{
			iRank = (psSource->bVolatile && (FindCopier(psSource, psSource->Unqualified(), false, bRvalue, &pcMaker) != CPPCP_Function)) ? 0 : 4;
		}
		else
		{
			psReferred = psParameter->psBase;
			if ((psSource->bVolatile && !psReferred->bVolatile) || (psSource->bConst && !psReferred->bConst) || (psParameter->bRvalue && !bRvalue))
			{
				iRank = 0;
			}
			else if (bRvalue && !psParameter->bRvalue)
			{
				iRank = (psReferred->bConst && !psReferred->bVolatile) ? 1 : 0;
			}
			else
			{
				//The fewer const and volatile the source hasn't got, the better.
				iRank = 4 - ((psReferred->bConst && !psSource->bConst) ? 1 : 0) - ((psReferred->bVolatile && !psSource->bVolatile) ? 1 : 0);
			}
		}
		if (bAssignment && (iRank > 0))
		{
			if ((psObject->bConst && !pcFunction->mbConstThis) || (psObject->bVolatile && !pcFunction->mbVolatileThis) || (pcFunction->meRefQualifier == CPPRQ_Rvalue))
			{
				iRank = 0;
			}
			else
			{
				iRank = iRank * 2 + (pcFunction->mbConstThis ? 0 : 1);
			}
		}
		if (iRank == 0)
		{
			continue;
		}
		uiTaking++;
		bByValue = bByValue || !psParameter->IsReference();
		if (iRank > iBest)
		{
			iBest = iRank;
			uiBest = 1;
			*ppcFunction = pcFunction;
		}
		else if (iRank == iBest)
		{
			uiBest++;
		}
	}
	if (!bDeclared)
	{
		return CPPCP_Own;
	}
	if (uiTaking == 0)
	{
		*ppcFunction = NULL;
		return CPPCP_None;
	}
	if ((uiBest > 1) || (bByValue && (uiTaking > 1)))
	{
		*ppcFunction = NULL;
		return CPPCP_Ambiguous;
	}
	return CPPCP_Function;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member's name (a field, a function, a type) may be named at
// pcNode as a member of pcNaming, for a pointer to member (&C::m: the
// protected rule's object is pcNaming).  An error (and false) if not.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesMember(CCPPSymbol* pcSymbol, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	return mcAccess.CheckSymbol(pcSymbol, pcNaming, pcNode) && mcAccess.CheckProtectedObject(pcSymbol->mpcDeclaration, pcNaming, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a friend template defined in a class is pcTemplate, which its
// namespace declares or another class defines (CCPPFriends).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsSameTemplate(CCPPTemplate* pcFriend, CCPPTemplate* pcTemplate)
{
	return mcAccess.GetFriends()->IsSameTemplate(pcFriend, pcTemplate);
}



//////////////////////////////////////////////////////////////////////////
//
// The same for a member function: one whose address is taken, &C::F or F
// (the overload chosen, which no symbol says), or that is called, by its name
// or as an operator, a conversion or a range's begin, on an object of
// pcNaming.  A function that is no class's is reached from anywhere.
// [class.access] 4, [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesFunction(CCPPFunction* pcFunction, CCPPClass* pcNaming, CCPPSyntax* pcNode)
{
	return mcAccess.CheckFunction(pcFunction, pcNaming, pcNode) && (!pcFunction->mpcClass || pcFunction->mbStatic || mcAccess.CheckProtectedObject(pcFunction->mpcDeclarator, pcNaming, pcNode));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class's using-declaration may name a base's member (it isn't
// private there; CCPPAccess::CheckUsing).  An error (and false) if not.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::UsingReaches(CCPPSymbol* pcSymbol, CCPPSyntax* pcUsing)
{
	return mcAccess.CheckUsing(pcSymbol, pcUsing);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a base of a class that declares no constructor, or a field
// without a default member initialiser, is an object of a class that can't
// be made with no arguments (MakesPart), or any part of the class one
// that it can't destroy (DestroysParts), as a constructor does where a later
// part's throws: the class's implicit default constructor is then deleted.
// A union's members have a rule of their own (HasMemberMadeByCode).
// [class.ctor] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasPartNotMadeByDefault(CCPPClass* pcClass, CCPPSyntax* pcNode)
{
	SCPPField*		psField;
	SCPP65Type*		psType;
	size			i;

	if (!DestroysParts(pcClass, true))
	{
		return true;
	}
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if (!MakesPart(pcClass->macBases.Get(i)->pcClass, pcClass, true, pcNode))
		{
			return true;
		}
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		if (!psField->pcSymbol || psField->pcInitialiser)
		{
			continue;
		}
		psType = psField->psType->InnermostElement();
		if (psType->IsClass() && !MakesPart(psType->pcClass, pcClass, false, pcNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor is the default constructor the compiler writes for
// its class, declared = default or not, and is deleted, as it can't make or
// destroy a part (HasPartNotMadeByDefault).
// [class.ctor] 4, [dcl.fct.def.default] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsDefaultDeleted(CCPPFunction* pcConstructor, CCPPSyntax* pcNode)
{
	return pcConstructor->mbImplicit && !pcConstructor->mpcInherited && !pcConstructor->mpcClass->mbUnion && (pcConstructor->mapsParameters.NumElements() == 0) && HasPartNotMadeByDefault(pcConstructor->mpcClass, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the default constructor the compiler writes for pcFrom can make
// its part of class pcPart, a base (bBase) or a field, with no arguments: by
// a constructor that takes none, isn't deleted and that pcFrom reaches or,
// where the part's class declares none, as its own parts can be.  Asked
// quietly.  [class.ctor] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::MakesPart(CCPPClass* pcPart, CCPPClass* pcFrom, bool bBase, CCPPSyntax* pcNode)
{
	CArraySyntax	apcNone;
	CCPPFunction*	pcConstructor;

	if (pcPart->mbUnion || pcPart->mpsLambda || !mpcUnit->GetClasses()->CompleteClass(pcPart, pcNode))
	{
		return true;
	}
	if (!pcPart->mbConstructors)
	{
		return !HasPartNotMadeByDefault(pcPart, pcNode);
	}
	apcNone.Init();
	mpcDiagnostics->BeginQuiet();
	pcConstructor = mcOverloads.FindConstructor(pcPart, &apcNone, pcNode, false);
	mpcDiagnostics->EndQuiet();
	apcNone.Kill();
	return pcConstructor && !pcConstructor->mbDeleted && !IsDefaultDeleted(pcConstructor, pcNode) && mcAccess.ClassReaches(pcConstructor->mpcDeclarator, pcPart, pcFrom, bBase);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field of the class (a union's, say) is an object that making
// it runs code: a constructor of its class, or what NeedsConstructor says.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasMemberMadeByCode(CCPPClass* pcClass)
{
	SCPPField*		psField;
	SCPP65Type*		psType;
	size			i;

	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		psType = psField->psType->InnermostElement();
		if (psType->IsClass() && psType->pcClass->NeedsConstructor())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcInit's = value, or = { values }, may make an object of pcClass
// (CopyInitialises, below).  Any other initialiser may.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopyInitialises(CCPPClass* pcClass, CCPPSyntaxInitDeclarator* pcInit)
{
	return (pcInit->meInitializer != CPPI_Equals) || !pcInit->mpcInitializer || CopyInitialises(pcClass, pcInit->mpcInitializer, pcInit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a value, or { values }, may make an object of pcClass by copy
// initialisation, by the constructor that takes it: it uses no explicit
// constructor, and the constructor is the one conversion of the program's
// own there is, so its parameter takes the value by none.  An error at
// pcNode (and false) if not.  An object of another class that its
// conversion function makes one of may (ConversionToClass).
// [dcl.init] 17, [over.match.copy], [over.match.list], [class.conv] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CopyInitialises(CCPPClass* pcClass, CCPPSyntax* pcInitialiser, CCPPSyntax* pcNode)
{
	CCPPBoundConstruction	cBound;
	CArraySyntax			apcValue;
	CArraySyntax*			papcArguments;
	CCPPSyntax*				pcValue;
	SCPP65Type*				psValue;
	SCPP65Type*				psParameter;
	bool					bResult;

	if (!pcClass->mbConstructors || ((pcInitialiser->GetKind() == CPPS_InitializerList) && mpcUnit->GetDesugarings()->InitializerListElement(pcClass->mpsType)))
	{
		//(A std::initializer_list is made from the list itself, by no constructor.  [dcl.init.list] 5)
		return true;
	}
	apcValue.Init();
	apcValue.Add(pcInitialiser);
	papcArguments = (pcInitialiser->GetKind() == CPPS_InitializerList) ? mpcUnit->GetPacks()->ListElements(pcInitialiser) : &apcValue;
	pcValue = (papcArguments->NumElements() == 1) ? papcArguments->GetPtr(0) : NULL;
	if (pcValue && (pcValue->GetKind() != CPPS_InitializerList) && !CopiesByConstructor(pcClass, pcValue))
	{
		//= an object of the class, or a list of one, which no constructor of its own copies: it is copied as its parts
		//or bytes are.
		psValue = mpcTypeChecker->ValueTypeOf(pcValue);
		psValue = psValue ? psValue->WithoutReference() : NULL;
		if (psValue && psValue->IsClass() && mpcUnit->GetClasses()->IsDerived(psValue->pcClass, pcClass, NULL))
		{
			apcValue.Kill();
			return true;
		}
	}
	if ((papcArguments == &apcValue) && ConversionToClass(pcClass, pcInitialiser, pcNode))
	{
		apcValue.Kill();
		return true;
	}
	bResult = true;
	if ((papcArguments->NumElements() > 0) && BindConstruction(pcClass, papcArguments, pcNode, &cBound, false) && (cBound.meHow == CPPBO_Constructor))
	{
		psValue = (papcArguments == &apcValue) ? mpcTypeChecker->ValueTypeOf(pcInitialiser) : NULL;
		psParameter = (cBound.mpcConstructor->mapsParameters.NumElements() > 0) ? cBound.mpcConstructor->mapsParameters.GetPtr(0)->WithoutReference() : NULL;
		if (cBound.mpcConstructor->mbExplicit)
		{
			bResult = mpcDiagnostics->ReportOnce(pcNode, (IsCopyList(pcInitialiser) && (pcInitialiser->mpcParent->GetKind() != CPPS_InitDeclarator)) ? "An explicit constructor isn't used by a list in braces: write the class's name before it" : "An explicit constructor isn't used by = : write the class's name before the value");
		}
		else if (psValue && psParameter && !(psParameter->IsClass() && (psParameter->pcClass == pcClass)) && (mcOverloads.ConversionRank(psParameter, psValue, pcInitialiser, false) == CPPCR_None))
		{
			bResult = mpcDiagnostics->ReportOnce(pcNode, "= converts the value by one constructor or conversion function of the program's, not two");
		}
	}
	apcValue.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's destructor is deleted: the one it declares is, or
// the one the compiler writes can't destroy a part of an object of it
// (DestroysParts) or, a virtual one, free one (DestructorFrees), which the
// class remembers.  [class.dtor] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsDestructorDeleted(CCPPClass* pcClass)
{
	if (!pcClass->mpcDestructor || !pcClass->mpcDestructor->mbImplicit)
	{
		return pcClass->mpcDestructor && pcClass->mpcDestructor->mbDeleted;
	}
	if (!pcClass->mbDestroysPartsKnown)
	{
		pcClass->mbDestroysParts = DestroysParts(pcClass, true) && (!(pcClass->mpcDestructor->mbVirtual || pcClass->FindOverridden(pcClass->mpcDestructor)) || DestructorFrees(pcClass));
		pcClass->mbDestroysPartsKnown = true;
	}
	return !pcClass->mbDestroysParts;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor or a destructor of the class can destroy each part
// of an object of it (DestroysPart): its bases, the virtual bases a complete
// object has (an abstract class makes no complete one) and its fields.
// bVariants: an anonymous union's members too, which a constructor or a
// destructor the program writes leaves alone.
// [class.dtor] 5, 8, [class.ctor] 4, [class.base.init] 10
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::DestroysParts(CCPPClass* pcClass, bool bVariants)
{
	SCPP65Type*	psType;
	size		i;

	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		if (!DestroysPart(pcClass->macBases.Get(i)->pcClass, pcClass, true))
		{
			return false;
		}
	}
	for (i = 0; !pcClass->IsAbstract() && (i < pcClass->macVirtualBases.NumElements()); i++)
	{
		if (!DestroysPart(pcClass->macVirtualBases.Get(i)->pcClass, pcClass, true))
		{
			return false;
		}
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		if (!bVariants && (pcClass->mbUnion || !pcClass->macFields.Get(i)->pcSymbol))
		{
			continue;
		}
		psType = pcClass->InnermostFieldType(i);
		if (psType->IsClass() && !DestroysPart(psType->pcClass, pcClass, false))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor or a destructor of pcFrom can destroy its part of
// class pcPart, a base (bBase) or a field: pcPart's destructor isn't deleted
// and pcFrom reaches it.  [class.dtor] 5, [class.copy] 11
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::DestroysPart(CCPPClass* pcPart, CCPPClass* pcFrom, bool bBase)
{
	return !pcPart->mpcDestructor || (!IsDestructorDeleted(pcPart) && mcAccess.ClassReaches(pcPart->mpcDestructor->mpcDeclarator, pcPart, pcFrom, bBase));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of pcClass may be destroyed at pcNode: its destructor,
// if it has one, isn't deleted (IsDestructorDeleted) and may be named there
// for an object of pcObjectClass, pcClass itself where it is NULL.  An error
// (and false) if not.  [class.dtor] 11, [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ReachesDestructor(CCPPClass* pcClass, CCPPSyntax* pcNode, CCPPClass* pcObjectClass)
{
	if (IsDestructorDeleted(pcClass))
	{
		return mpcDiagnostics->ReportOnce(pcNode, pcClass->mpcDestructor->mbDeleted ? "The class's destructor is deleted: no object of it is made where it would be destroyed" : "The class's destructor is deleted, as a member's or a base's is deleted or private: no object of it is made where it would be destroyed");
	}
	return !pcClass->mpcDestructor || (mcAccess.CheckFunction(pcClass->mpcDestructor, pcClass, pcNode) && mcAccess.CheckProtectedObject(pcClass->mpcDestructor->mpcDeclarator, pcObjectClass ? pcObjectClass : pcClass, pcNode));
}


//////////////////////////////////////////////////////////////////////////
//
// How the expression's value becomes psTo (NULL when no type is known): an object
// wanted as a type that isn't a class or a reference is converted by its class's
// conversion function, if one converts to it; an explicit one only when bExplicit (a
// cast, or a condition).  Anything else is used as it is.  [class.conv.fct]
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::BindConversion(CCPPSyntax* pcExpression, SCPP65Type* psTo, bool bExplicit, CCPPBoundConversion* pcBound)
{
	pcBound->meHow = CPPBV_AsItIs;
	pcBound->mpcFunction = NULL;
	pcBound->mpcClass = NULL;
	if (psTo && !psTo->IsClass() && !psTo->IsReference() && !psTo->IsVoid() && mpcTypeChecker->IsObject(pcExpression))
	{
		BindObjectConversion(mpcTypeChecker->ObjectClass(pcExpression), mpcTypeChecker->ValueTypeOf(pcExpression)->bConst, psTo, bExplicit, pcExpression, pcBound);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same for an object of pcClass that is already a value, const with
// bConstObject.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBinder::BindObjectConversion(CCPPClass* pcClass, bool bConstObject, SCPP65Type* psTo, bool bExplicit, CCPPSyntax* pcNode, CCPPBoundConversion* pcBound)
{
	pcBound->mpcClass = pcClass;
	pcBound->mpcFunction = mcOverloads.FindConversion(pcClass, bConstObject, psTo, bExplicit, pcNode);
	pcBound->meHow = pcBound->mpcFunction ? CPPBV_Function : CPPBV_AsItIs;
	if (pcBound->mpcFunction && mcOverloads.mbAmbiguousConversion && pcNode)
	{
		mpcDiagnostics->ReportOnce(pcNode, "The conversion is ambiguous: two conversion functions' results convert to the type as well as each other");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type an expression is contextually implicitly converted to where one
// of the types of eWanted is wanted (an integer for a switch's condition or a
// new array's bound, a pointer to an object for delete's operand, a number
// for the built-in -): its own, or for an object the type its class's one
// fitting conversion function gives (CCPPOverloads::FindContextualConversion).
// NULL, with why, for an object of a class with none or with more than one,
// or whose one may not be named here.  [conv] 5, [over.built], [class.access] 4
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPBinder::ContextualType(CCPPSyntax* pcExpression, ECPPContextualTypes eWanted)
{
	CCPPFunction*	pcConversion;
	const char*		szNone;
	bool			bAmbiguous;

	if (!mpcTypeChecker->IsObject(pcExpression))
	{
		return mpcTypeChecker->ValueTypeOf(pcExpression);
	}
	pcConversion = mcOverloads.FindContextualConversion(mpcTypeChecker->ObjectClass(pcExpression), eWanted, pcExpression, &bAmbiguous);
	if (!pcConversion)
	{
		szNone = (eWanted == CPPXT_ObjectPointer) ? "The object doesn't convert to a pointer" : ((eWanted == CPPXT_Integer) ? "The object doesn't convert to an integer" : "The object doesn't convert to a number");
		if (bAmbiguous || !mpcDiagnostics->HasErrorAt(pcExpression))
		{
			//(Where its own operator was ambiguous, that has been said, and is why.)
			mpcDiagnostics->Error(pcExpression, bAmbiguous ? "The object converts to more than one type here" : szNone);
		}
		return NULL;
	}
	if (!CheckConversionAccess(pcConversion, mpcTypeChecker->ObjectClass(pcExpression), pcExpression))
	{
		return NULL;
	}
	return mpcTypes->ValueOf(pcConversion->mpsReturn);
}


//////////////////////////////////////////////////////////////////////////
//
// The one conversion function of a class that gives an integer, by which an
// object of it is one where an integer is wanted, or NULL.  [conv] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPBinder::FindIntegerConversion(CCPPClass* pcClass, CCPPSyntax* pcNode)
{
	bool	bAmbiguous;

	return mcOverloads.FindContextualConversion(pcClass, CPPXT_Integer, pcNode, &bAmbiguous);
}


//////////////////////////////////////////////////////////////////////////
//
// A type named in a declaration (Class::Nested, or a name alone): if it is
// a class's member (a nested class or enum, or a typedef) it must be one
// that may be named there, as a member of the class before :: if there is
// one.  typename T::P, which has no symbol, is a member of what T is.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CheckTypeName(CCPPSymbol* pcSymbol, CCPPSyntaxName* pcName)
{
	return mcAccess.CheckSymbol(pcSymbol ? pcSymbol : mcNames.QualifiedType(pcName, pcName), NamingClass(pcName, pcName), pcName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member of what a template parameter is may be named, T::k: the
// parser, which doesn't know T, couldn't say.  False where it is in a
// template's declaration whose arguments are being put into it (char
// (*)[T::k]): they can't be.  Elsewhere it is an error, and named all the
// same.  [temp.deduct] 8, [class.access] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::CanName(CCPPSymbol* pcMember, CCPPSyntaxName* pcName)
{
	return mcAccess.CheckSymbol(pcMember, NamingClass(pcName, pcName), pcName) || !mcAccess.IsSubstituted(pcName);
}


//////////////////////////////////////////////////////////////////////////
//
// The class a qualified name names its member in, E in E::s: the naming
// class its access is asked of, so a member or friend of E names what E
// reaches of its bases' as E::s.  In object.s (pcNode) it is the object's.
// NULL for a name that no class qualifies.  [class.access.base] 5
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPBinder::NamingClass(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSyntaxNameComponent*	pcQualifier;

	if (pcNode && (pcNode->GetKind() == CPPS_MemberExpression))
	{
		return MemberLookupClass((CCPPSyntaxMemberExpression*)pcNode);
	}
	pcQualifier = (pcName && (pcName->macpComponents.NumElements() >= 2)) ? pcName->GetQualifier() : NULL;
	if (!pcQualifier || !pcQualifier->mpcSymbol)
	{
		//(A qualifier the parser bound to nothing gives no naming class here.)
		return NULL;
	}
	return mcNames.QualifyingClass(pcName, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an initialiser initialises directly: (value) wherever it is, and
// {value} of a variable (not = {value}), of a member in a constructor's
// list, or of a new expression.  A number or pointer made so from an object
// takes the class's explicit conversion function too.  [dcl.init] 16,
// [over.match.conv] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsDirectInitialiser(CCPPSyntax* pcInitialiser)
{
	CCPPSyntax*	pcParent;

	if (!pcInitialiser)
	{
		return false;
	}
	if (pcInitialiser->GetKind() == CPPS_ParenthesisedInitializer)
	{
		return true;
	}
	pcParent = pcInitialiser->mpcParent;
	if ((pcInitialiser->GetKind() != CPPS_InitializerList) || !pcParent)
	{
		return false;
	}
	if (pcParent->GetKind() == CPPS_InitDeclarator)
	{
		return ((CCPPSyntaxInitDeclarator*)pcParent)->meInitializer == CPPI_Braces;
	}
	return (pcParent->GetKind() == CPPS_MemberInitializer) || (pcParent->GetKind() == CPPS_NewExpression);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a list in braces makes what it initialises by copy list
// initialisation, which uses no explicit constructor: = { 1, 2 }, an
// argument, a value of another list or a return's.  [dcl.init.list] 1,
// [over.match.list] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsCopyList(CCPPSyntax* pcList)
{
	if ((pcList->GetKind() != CPPS_InitializerList) || !pcList->mpcParent)
	{
		return false;
	}
	switch (pcList->mpcParent->GetKind())
	{
	case CPPS_InitDeclarator:
		return ((CCPPSyntaxInitDeclarator*)pcList->mpcParent)->meInitializer == CPPI_Equals;
	case CPPS_InitializerList:
	case CPPS_ParenthesisedInitializer:
	case CPPS_CallExpression:
	case CPPS_SubscriptExpression:
	case CPPS_BinaryExpression:
	case CPPS_ReturnStatement:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression is the value of a declaration's = value: what it
// is made with is copy initialised.  [dcl.init] 15
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsCopyInitialiser(CCPPSyntax* pcValue)
{
	CCPPSyntaxInitDeclarator*	pcInit;

	if (!pcValue->mpcParent || (pcValue->mpcParent->GetKind() != CPPS_InitDeclarator))
	{
		return false;
	}
	pcInit = (CCPPSyntaxInitDeclarator*)pcValue->mpcParent;
	return (pcInit->meInitializer == CPPI_Equals) && (pcInit->mpcInitializer == pcValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is a constructor's member initialiser that names a base
// (or its own class), and not a member.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsBaseInitialiser(CCPPSyntax* pcNode)
{
	CCPPSyntaxMemberInitializer*	pcMember;

	if (!pcNode || (pcNode->GetKind() != CPPS_MemberInitializer))
	{
		return false;
	}
	pcMember = (CCPPSyntaxMemberInitializer*)pcNode;
	return !(pcMember->mpcName->mpcSymbol && (pcMember->mpcName->mpcSymbol->meKind == CPPSK_Field)) && (mcNames.GetNameClass(pcMember->mpcName, pcMember) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// How an object of pcClass is made from papcArguments: by the constructor that
// matches them; by nothing, when it has no constructor and there are none; or else as
// an aggregate, its fields in order, which a class with bases or virtual functions
// can't be.  False if it can't be made; its own two errors are reported only when
// bReport (the type checker's: the front end is asked what was already checked).
// A protected constructor makes the base of an object being made (bBase, or pcNode
// is the member initialiser that names it) in a class derived from pcClass, and no
// object of its own.  [dcl.init], [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindConstruction(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, CCPPBoundConstruction* pcBound, bool bReport, bool bBase)
{
	pcBound->meHow = CPPBO_Failed;
	pcBound->mpcConstructor = NULL;
	if (!mpcUnit->GetClasses()->CompleteClass(pcClass, pcNode))
	{
		return false;
	}
	if (pcClass->mpsLambda && (papcArguments->NumElements() == 0))
	{
		//decltype(lambda) object;  [expr.prim.lambda] 20
		return mpcDiagnostics->ReportOnce(pcNode, "A lambda's closure has no default constructor: it is made by its lambda, or copied");
	}
	if (pcClass->mbUnion && pcClass->mpcSpecifier && pcClass->mpcSpecifier->mpcName && !pcClass->mbConstructors && (papcArguments->NumElements() == 0) && HasMemberMadeByCode(pcClass))
	{
		//(An anonymous union's members are its class's, which its constructor makes or not.)  [class.union] 2, [class.ctor] 4
		return mpcDiagnostics->ReportOnce(pcNode, "The union's default constructor is deleted: a member of it is made by a constructor, which the union can't choose to call");
	}
	if (!pcClass->mbUnion && !pcClass->mbConstructors && (papcArguments->NumElements() == 0) && HasPartNotMadeByDefault(pcClass, pcNode))
	{
		//[class.ctor] 4
		return mpcDiagnostics->ReportOnce(pcNode, "The class's default constructor is deleted: a member or base of it has no default constructor, or can't be destroyed");
	}
	if (pcClass->mbConstructors || (papcArguments->NumElements() == 0))
	{
		//T x = value; has only the converting constructors as candidates.  [over.match.ctor] 1
		pcBound->mpcConstructor = mcOverloads.FindConstructor(pcClass, papcArguments, pcNode, (papcArguments->NumElements() == 1) && IsCopyInitialiser(papcArguments->GetPtr(0)));
		if (pcBound->mpcConstructor)
		{
			if (IsDefaultDeleted(pcBound->mpcConstructor, pcNode))
			{
				return mpcDiagnostics->ReportOnce(pcNode, "The class's default constructor is deleted: a member or base of it has no default constructor, or can't be destroyed");
			}
			if (!mcAccess.CheckFunction(pcBound->mpcConstructor, pcClass, pcNode) || (!bBase && !IsBaseInitialiser(pcNode) && !mcAccess.CheckProtectedObject(pcBound->mpcConstructor->mpcDeclarator, pcClass, pcNode)))
			{
				return false;
			}
			pcBound->meHow = CPPBO_Constructor;
			return true;
		}
		if (pcClass->mbConstructors)
		{
			if (bReport && !mpcDiagnostics->HasErrorAt(pcNode))
			{
				//(Where choosing among the constructors said why, that is the reason.)
				mpcDiagnostics->Error(pcNode, "No constructor matches the arguments");
			}
			return false;
		}
		pcBound->meHow = CPPBO_Nothing;
		return true;
	}

	if ((pcClass->macBases.NumElements() > 0) || pcClass->HasVtable() || (papcArguments->NumElements() > pcClass->NumAggregateFields()) ||
		!mcAccess.HasOnlyPublicFields(pcClass))
	{
		if (bReport)
		{
			mpcDiagnostics->Error(pcNode, "These initialisers do not match the class");
		}
		return false;
	}
	pcBound->meHow = CPPBO_Aggregate;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The class of the object in object.member or pointer->member, or NULL if
// it isn't an object of a class.  Nothing is reported.
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPBinder::MemberObjectClass(CCPPSyntaxMemberExpression* pcMember)
{
	SCPP65Type*	psObject;

	mpcDiagnostics->BeginQuiet();
	psObject = pcMember->mbArrow ? mpcUnit->GetClasses()->ArrowType(pcMember->mpcObject, pcMember) : mpcTypeChecker->ValueTypeOf(pcMember->mpcObject);
	mpcDiagnostics->EndQuiet();
	if (psObject && pcMember->mbArrow)
	{
		psObject = psObject->IsPointer() ? psObject->psBase : NULL;
	}
	return (psObject && psObject->IsClass()) ? psObject->pcClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The class the member of object.member is looked for in, complete: the
// object's, or the base that qualifies the name, object.Base::member.  NULL
// if there is none.  Nothing is reported.  [basic.lookup.classref] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPClass* CCPPBinder::MemberLookupClass(CCPPSyntaxMemberExpression* pcMember)
{
	CCPPClass*	pcClass;

	pcClass = MemberObjectClass(pcMember);
	if (!pcClass || pcClass->IsBeingMade())
	{
		return NULL;
	}
	mpcDiagnostics->BeginQuiet();
	if (pcMember->mpcName->IsQualifiedByClass())
	{
		pcClass = mcNames.QualifierClass(pcClass, pcMember->mpcName->GetQualifier(), pcMember);
	}
	pcClass = (pcClass && mpcUnit->GetClasses()->CompleteClass(pcClass, pcMember)) ? pcClass : NULL;
	mpcDiagnostics->EndQuiet();
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member of object.member is a static member function, or a
// template of one, which it names without calling it.  [expr.ref] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::NamesStaticFunction(CCPPSyntaxMemberExpression* pcMember)
{
	CCPPClass*	pcClass;
	int64		lliName;
	int			iOffset;

	lliName = (pcMember->mpcName->GetLast()->meKind != CPPNC_Destructor) ? mpcUnit->GetFunctionName(pcMember->mpcName->GetLast()) : -1;
	pcClass = (lliName != -1) ? MemberLookupClass(pcMember) : NULL;
	return pcClass && !pcClass->FindField(lliName, &iOffset) && mcOverloads.HasStaticFunction(pcClass, lliName);
}


//////////////////////////////////////////////////////////////////////////
//
// What the member of object.member or pointer->member is, in *pcBound
// (CCPPBinder::BindMember, in the object's class), with nothing reported:
// false if it is nothing, or the object isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindMemberOf(CCPPSyntaxMemberExpression* pcMember, CCPPBoundName* pcBound)
{
	CCPPClass*	pcClass;
	bool		bBound;

	pcClass = MemberObjectClass(pcMember);
	mpcDiagnostics->BeginQuiet();
	bBound = pcClass && BindMember(pcClass, pcMember->mpcName, pcMember, pcBound);
	mpcDiagnostics->EndQuiet();
	return bBound;
}


//////////////////////////////////////////////////////////////////////////
//
// The enumerator that object.name or pointer->name names, a member of the
// object's class (s.E is S::E, once s is worked out), or NULL; in ppcClass
// the class that declares it (an instance's enum is its own).  [expr.ref] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPBinder::MemberEnumerator(CCPPSyntaxMemberExpression* pcMember, CCPPClass** ppcClass)
{
	CCPPClass*	pcClass;
	CCPPClass*	pcDeclaring;
	CCPPSymbol*	pcEnumerator;

	pcClass = MemberObjectClass(pcMember);
	pcDeclaring = NULL;
	pcEnumerator = (pcClass && mpcUnit->GetClasses()->CompleteClass(pcClass, pcMember)) ? pcClass->FindMemberSymbol(mpcUnit->GetComponentName(pcMember->mpcName->GetLast()), CPPSK_Enumerator, &pcDeclaring) : NULL;
	if (ppcClass)
	{
		*ppcClass = pcEnumerator ? pcDeclaring : NULL;
	}
	return pcEnumerator;
}


//////////////////////////////////////////////////////////////////////////
//
// The static data member object.member names, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPVariable* CCPPBinder::MemberStatic(CCPPSyntaxMemberExpression* pcMember)
{
	CCPPClass*		pcClass;
	CCPPBoundName	cBound;

	pcClass = MemberObjectClass(pcMember);
	return (pcClass && BindMember(pcClass, pcMember->mpcName, pcMember, &cBound) && (cBound.meWhat == CPPBN_Variable)) ? cBound.mpcVariable : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The bit-field an expression names, or NULL: a field of this named alone,
// or one after . or ->, that is declared with a width, and c ? x : y that
// picks one (its first).
//
//////////////////////////////////////////////////////////////////////////
SCPPField* CCPPBinder::BitFieldOf(CCPPSyntax* pcExpression)
{
	CCPPSyntaxConditionalExpression*	pcConditional;
	CCPPBoundName						cBound;
	SCPPField*							psField;

	pcExpression = CPPSkipParentheses(pcExpression);
	cBound.meWhat = CPPBN_Nothing;
	if (pcExpression->GetKind() == CPPS_ConditionalExpression)
	{
		pcConditional = (CCPPSyntaxConditionalExpression*)pcExpression;
		psField = BitFieldOf(pcConditional->mpcTrue);
		return psField ? psField : BitFieldOf(pcConditional->mpcFalse);
	}
	if (pcExpression->GetKind() == CPPS_IdExpression)
	{
		mpcDiagnostics->BeginQuiet();
		BindName((CCPPSyntaxIdExpression*)pcExpression, &cBound);
		mpcDiagnostics->EndQuiet();
	}
	else if ((pcExpression->GetKind() == CPPS_MemberExpression) && !BindMemberOf((CCPPSyntaxMemberExpression*)pcExpression, &cBound))
	{
		cBound.meWhat = CPPBN_Nothing;
	}
	return ((cBound.meWhat == CPPBN_Field) && cBound.mpsField->IsBitField()) ? cBound.mpsField : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a reference is initialised from: a list in braces with one element
// the reference binds to as it is (its type the reference's, or a class
// derived from it) is that element, int& r{x}; any other list makes a
// temporary the reference is bound to (BindsToTemporary).
// [dcl.init.list] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPBinder::BoundInitialiser(SCPP65Type* psReference, CCPPSyntax* pcInitialiser)
{
	CArraySyntax*	papcElements;
	CCPPSyntax*		pcElement;
	SCPP65Type*		psElement;
	SCPP65Type*		psReferred;

	if (!pcInitialiser || (pcInitialiser->GetKind() != CPPS_InitializerList))
	{
		return pcInitialiser;
	}
	papcElements = mpcUnit->GetPacks()->ListElements(pcInitialiser);
	pcElement = (papcElements->NumElements() == 1) ? papcElements->GetPtr(0) : NULL;
	if (!pcElement || (pcElement->GetKind() == CPPS_InitializerList))
	{
		return pcInitialiser;
	}
	mpcDiagnostics->BeginQuiet();
	psElement = mpcTypeChecker->PlaceOf(pcElement);
	psElement = psElement ? psElement : mpcTypeChecker->ValueTypeOf(pcElement);
	mpcDiagnostics->EndQuiet();
	psElement = psElement ? psElement->WithoutReference()->Unqualified() : NULL;
	psReferred = psReference->psBase->Unqualified();
	if (psElement && (psElement->Equals(psReferred) || (psElement->IsClass() && psReferred->IsClass() && mpcUnit->GetClasses()->IsDerived(psElement->pcClass, psReferred->pcClass, NULL))))
	{
		return pcElement;
	}
	return pcInitialiser;
}


//////////////////////////////////////////////////////////////////////////
//
// True if a reference gets a temporary holding the value, not the value's
// address: a const reference or T&&, and a value that has no address or
// is of another type (const long& of a char, const char* const& of an
// array, const Class& of what a Class is made from, a list in braces).  An
// object of the class, or of one derived from it, is referred to itself.
// [dcl.init.ref]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::BindsToTemporary(SCPP65Type* psReference, CCPPSyntax* pcArgument)
{
	SCPP65Type*			psPlace;
	SCPP65Type*			psValue;
	CCPPBoundConversion	cConversion;

	if (!(psReference->psBase->bConst || psReference->bRvalue) || (psReference->psBase->IsFunction() && FunctionNameOf(pcArgument)))
	{
		//(A function is itself what a reference to one is bound to, int (&&f)(int) = F; too.  [dcl.init.ref] 5.2.1)
		return false;
	}
	if (pcArgument->GetKind() == CPPS_InitializerList)
	{
		//const S& s = {1, 2}: what the list makes.  [dcl.init.list] 3
		return true;
	}
	if (psReference->psBase->IsClass())
	{
		psValue = mpcTypeChecker->ValueTypeOf(pcArgument);
		if (!psValue || (psValue->IsClass() && ((psValue->pcClass == psReference->psBase->pcClass) || mpcUnit->GetClasses()->IsDerived(psValue->pcClass, psReference->psBase->pcClass, NULL))))
		{
			return false;
		}
		//An object of another class: the reference binds to what its operator T& or operator T&& returns, itself
		//(ConvertedAddress); a temporary holds a T it returns, or one a converting constructor makes.  [dcl.init.ref] 5.2.1
		return !(psValue->IsClass() && ConvertsToReferred(psValue->pcClass, psValue->bConst, psReference));
	}
	psValue = mpcTypeChecker->ValueTypeOf(pcArgument);
	if (psValue && psValue->IsClass() && !psReference->bRvalue)
	{
		//const T& binds to what the object's operator T& returns, itself; a temporary only holds what another
		//conversion function's result converts to.  [dcl.init.ref] 5.1.2, [over.match.ref]
		BindObjectConversion(psValue->pcClass, psValue->bConst, psReference, false, NULL, &cConversion);
		return !cConversion.mpcFunction || !cConversion.mpcFunction->mpsReturn->IsLvalueReference() ||
			   !psReference->psBase->Unqualified()->Equals(cConversion.mpcFunction->mpsReturn->psBase->Unqualified()) || !psReference->psBase->HasQualifiersOf(cConversion.mpcFunction->mpsReturn->psBase);
	}
	if (IsUncapturedConstant(pcArgument))
	{
		//A constant a lambda doesn't capture has no object in it to refer to: binding a reference to it odr-uses it.
		//[basic.def.odr] 3
		mpcDiagnostics->ReportOnce(pcArgument, "The lambda doesn't capture the variable");
		return true;
	}
	psPlace = mpcTypeChecker->PlaceOf(pcArgument);
	return !psPlace || !psReference->psBase->Equals(psPlace->WithoutReference());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object of pcClass (const with bConstObject) converts to
// psReference, a reference to a class, by a conversion function returning a
// reference to that class or to one derived from it, with no const or
// volatile the reference lacks: the reference then refers to what the
// function returns.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::ConvertsToReferred(CCPPClass* pcClass, bool bConstObject, SCPP65Type* psReference)
{
	CCPPBoundConversion	cConversion;
	SCPP65Type*			psReturn;

	BindObjectConversion(pcClass, bConstObject, psReference, false, NULL, &cConversion);
	psReturn = cConversion.mpcFunction ? cConversion.mpcFunction->mpsReturn : NULL;
	if (!psReturn || !psReturn->IsReference() || !psReturn->psBase->IsClass() || !psReference->psBase->HasQualifiersOf(psReturn->psBase))
	{
		return false;
	}
	return (psReturn->psBase->pcClass == psReference->psBase->pcClass) || mpcUnit->GetClasses()->IsDerived(psReturn->psBase->pcClass, psReference->psBase->pcClass, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the expression names a constant of the function a lambda being
// written is in, which the lambda doesn't capture (CPPBN_EnclosingConstant):
// only its value can be used.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsUncapturedConstant(CCPPSyntax* pcExpression)
{
	CCPPBoundName	cBound;

	pcExpression = CPPSkipParentheses(pcExpression);
	if (!pcExpression || (pcExpression->GetKind() != CPPS_IdExpression))
	{
		return false;
	}
	BindName((CCPPSyntaxIdExpression*)pcExpression, &cBound);
	return cBound.meWhat == CPPBN_EnclosingConstant;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether left, right is a call of an operator, because an operand is an
// object and one matches.  Other operators with an object need one; a comma
// without one is the built in comma.  [over.match.oper] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsOverloadedComma(CCPPSyntaxBinaryExpression* pcBinary)
{
	CCPPBoundCall	cBound;
	bool			bOverloaded;

	if (!mpcTypeChecker->IsObject(pcBinary->mpcLeft) && !mpcTypeChecker->IsObject(pcBinary->mpcRight))
	{
		return false;
	}
	mpcDiagnostics->BeginSilent();
	bOverloaded = BindOperator(CT_Comma, pcBinary->mpcLeft, pcBinary->mpcRight, pcBinary, &cBound, false);
	mpcDiagnostics->EndSilent();
	return bOverloaded;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether &operand is a call of an operator&, because the operand is an
// object, or an enum's value, that one takes: the built-in & otherwise, as
// of a class that only has the operator& of two operands.  &Class::member is
// never one.  [over.match.oper] 1, 9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsOverloadedAddress(CCPPSyntaxUnaryExpression* pcAddress)
{
	CCPPBoundCall	cBound;
	CCPPSyntax*		pcOperand;
	SCPP65Type*		psType;
	int64			lliName;

	pcOperand = CPPSkipParentheses(pcAddress->mpcOperand);
	if ((MemberPointerName(pcAddress) && mpcTypeChecker->QualifiedFieldType(MemberPointerName(pcAddress))) || !IsOperatorOperand(pcOperand, CT_BitwiseAnd))
	{
		return false;
	}

	//Most classes have none, and an object of a class only declared has an address too.
	lliName = mpcUnit->GetOperatorName(CT_BitwiseAnd, false);
	psType = mpcTypeChecker->ValueTypeOf(pcOperand);
	if (!HasFreeOperator(lliName) && !(psType->IsClass() && mcNames.HasOperator(psType->pcClass, lliName, 0)))
	{
		return false;
	}
	return BindOperator(CT_BitwiseAnd, pcOperand, NULL, pcAddress, &cBound, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a unary or binary operator with an object or an enum's value for
// an operand is an operator function's call (the object's own or one that is
// no class's).  Where it is none, the operator is the built-in one, on what
// an object converts to.  [over.match.oper] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::HasOperatorFunction(CCPPSyntax* pcExpression)
{
	CCPPSyntaxUnaryExpression*	pcUnary;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPBoundCall				cBound;

	if (pcExpression->GetKind() == CPPS_BinaryExpression)
	{
		pcBinary = (CCPPSyntaxBinaryExpression*)pcExpression;
		return (IsOperatorOperand(pcBinary->mpcLeft, pcBinary->meOperator) || IsOperatorOperand(pcBinary->mpcRight, pcBinary->meOperator)) &&
			   BindOperator(pcBinary->meOperator, pcBinary->mpcLeft, pcBinary->mpcRight, pcBinary, &cBound, false);
	}
	if (pcExpression->GetKind() != CPPS_UnaryExpression)
	{
		return false;
	}
	pcUnary = (CCPPSyntaxUnaryExpression*)pcExpression;
	if (pcUnary->meOperator == CT_BitwiseAnd)
	{
		return IsOverloadedAddress(pcUnary);
	}
	return IsOperatorOperand(pcUnary->mpcOperand, pcUnary->meOperator) &&
		   BindOperator(pcUnary->meOperator, pcUnary->mpcOperand, pcUnary->mbPostfix ? mpcUnit->GetDesugarings()->ImplicitZero() : NULL, pcUnary, &cBound, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression is object.*member or pointer->*member, the built-in
// operators: ->* of an object is its operator function's call.
// [expr.mptr.oper] 2, 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsMemberPointerAccess(CCPPSyntax* pcExpression)
{
	CCPPSyntaxBinaryExpression*	pcBinary;

	if (!pcExpression->IsMemberPointerOperator())
	{
		return false;
	}
	pcBinary = (CCPPSyntaxBinaryExpression*)pcExpression;
	return (pcBinary->meOperator == CT_MemberFunctionPointerIndirection) || !mpcTypeChecker->IsObject(pcBinary->mpcLeft);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operator's operand may make it an operator function's call: an
// object, or an enumerator or enum value where an operator function of the
// operator's name that is no class's is declared (else it is only ever the
// built-in operator, and isn't looked for).  [over.match.oper] 1, 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsOperatorOperand(CCPPSyntax* pcExpression, ECppTokens eOperator)
{
	SCPP65Type*	psType;

	psType = mpcTypeChecker->ValueTypeOf(pcExpression);
	if (!psType)
	{
		return false;
	}
	if (psType->IsClass())
	{
		return true;
	}
	return psType->pcEnum && HasFreeOperator(mpcUnit->GetOperatorName(eOperator, false)) && !IsInOwnEnum(pcExpression, psType->pcEnum);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression is in the list of the enum pcEnum (enum E { A, B,
// C = A | B }), where an enumerator is a number: it has the enum's type
// after the closing brace.  [dcl.enum] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsInOwnEnum(CCPPSyntax* pcExpression, CCPPSymbol* pcEnum)
{
	CCPPSyntax*	pcParent;

	for (pcParent = pcExpression; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_EnumSpecifier)
		{
			return (((CCPPSyntaxEnumSpecifier*)pcParent)->mpcSymbol == pcEnum) || (pcEnum->mpcDeclaration == pcParent);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an identifier (lliName) is szName.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsNamed(int64 lliName, const char* szName)
{
	char*	szIdentifier;
	int		iLength;

	if (lliName < 0)
	{
		return false;
	}
	szIdentifier = mpcTokeniser->GetIdentifier(lliName, &iLength);
	return ((size)iLength == strlen(szName)) && (memcmp(szIdentifier, szName, iLength) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name declared in pcScope is std::szName: the library's, which
// the compiler knows (std::initializer_list, std::type_info).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPBinder::IsStdName(int64 lliName, CCPPScope* pcScope, const char* szName)
{
	return pcScope && pcScope->mpcOwner && IsNamed(lliName, szName) && IsNamed(pcScope->mpcOwner->mlliName, "std") && (!pcScope->mpcParent || !pcScope->mpcParent->mpcOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// f or &f (a function's name) when the value is for psTo, a pointer to a
// function: its address is the overload of f with psTo's function type.  NULL
// for any other expression or type.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPBinder::FunctionNameFor(CCPPSyntax* pcExpression, SCPP65Type* psTo)
{
	if (!pcExpression || !psTo || !psTo->IsFunctionPointer())
	{
		return NULL;
	}
	return FunctionNameOf(pcExpression);
}


//////////////////////////////////////////////////////////////////////////
//
// &Class::f when the value is for psTo, a pointer to a member function:
// the member is the overload of f with psTo's function type.  NULL for any
// other expression or type.  [over.over] 1
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxIdExpression* CCPPBinder::MemberFunctionNameFor(CCPPSyntax* pcExpression, SCPP65Type* psTo)
{
	pcExpression = CPPSkipParentheses(pcExpression);
	if (!pcExpression || !psTo || !psTo->IsMemberPointer() || !psTo->psBase->IsFunction() || (pcExpression->GetKind() != CPPS_UnaryExpression) || (((CCPPSyntaxUnaryExpression*)pcExpression)->meOperator != CT_BitwiseAnd))
	{
		return NULL;
	}
	return MemberPointerName((CCPPSyntaxUnaryExpression*)pcExpression);
}


//////////////////////////////////////////////////////////////////////////
//
// The name &Class::member forms a pointer to a member from, or NULL: the
// operand of & as it is written, a name a class qualifies with no brackets
// about it (&(Class::member) is the member's own address, where it has
// one).  [expr.unary.op] 4
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxIdExpression* CCPPBinder::MemberPointerName(CCPPSyntaxUnaryExpression* pcAddress)
{
	CCPPSyntax*	pcOperand;

	pcOperand = pcAddress->mpcOperand;
	if (!pcOperand || (pcOperand->GetKind() != CPPS_IdExpression) || !((CCPPSyntaxIdExpression*)pcOperand)->mpcName->IsQualifiedByClass())
	{
		return NULL;
	}
	return (CCPPSyntaxIdExpression*)pcOperand;
}


//////////////////////////////////////////////////////////////////////////
//
// f or &f: the name of a function (overloaded or not) or an operator
// function's, or object.f, f a static member function, else NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPBinder::FunctionNameOf(CCPPSyntax* pcExpression)
{
	CCPPSyntax*				pcFunction;
	CCPPSyntaxIdExpression*	pcId;
	CCPPSymbol*				pcSymbol;

	pcFunction = CCPPSyntaxUnaryExpression::AddressOperand(pcExpression);
	if (!pcFunction)
	{
		pcFunction = CPPSkipParentheses(pcExpression);
	}
	if (pcFunction && (pcFunction->GetKind() == CPPS_MemberExpression))
	{
		return NamesStaticFunction((CCPPSyntaxMemberExpression*)pcFunction) ? pcFunction : NULL;
	}
	if (!pcFunction || (pcFunction->GetKind() != CPPS_IdExpression))
	{
		return NULL;
	}
	pcId = (CCPPSyntaxIdExpression*)pcFunction;
	pcSymbol = pcId->mpcName->mpcSymbol;
	//A function template's name is an overload set too, of its instances: their arguments are those written or
	//deduced from the type wanted.  [over.over] 2
	return (pcSymbol ? pcSymbol->IsFunction() : (mcOverloads.NamesOperator(pcId->mpcName) || mcOverloads.NamesMemberFunction(pcId->mpcName))) ? pcId : NULL;
}
