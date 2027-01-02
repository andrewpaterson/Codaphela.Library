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
#include "CPPFunctionDeclarer.h"
#include "CPPSignature.h"
#include "CPPSyntaxEnums.h"


//////////////////////////////////////////////////////////////////////////
//
// The unit's types, diagnostics, declarators and context are its own,
// asked for once.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcTypes = pcUnit->GetTypes();
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcContext = pcUnit->GetContext();
	masFailed.Init();
	mapcWithDefaults.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::Kill(void)
{
	CArraySyntax*	papcArguments;
	size			i;

	for (i = 0; i < mapcWithDefaults.NumElements(); i++)
	{
		papcArguments = mapcWithDefaults.GetPtr(i);
		SafeKill(papcArguments);
	}
	mapcWithDefaults.Kill();
	masFailed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Declares a function, a member of pcClass if it is not NULL: the one
// declared before with the same signature, or a new one.  A function may
// be declared any number of times but defined once; functions with the
// same name and different parameters are overloads.  Where its return type
// is written after it or left to its body (auto), that is worked out too.
// Returns NULL after an error.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::Declare(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPClass* pcClass, ECPPDeclaredAs eAs)
{
	SCPPSignature	sSignature;
	CCPPFunction*	pcFunction;

	sSignature.Init(pcSpecifiers, pcDeclarator, pcClass, eAs);
	pcFunction = Declare(&sSignature);
	sSignature.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// Declares an instance of a function template, a member of the template's
// class if it has one, with its template arguments mangled in
// pszArguments.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::DeclareInstance(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPTemplate* pcTemplate, CChars* pszArguments, ECPPDeclaredAs eAs)
{
	SCPPSignature	sSignature;
	CCPPFunction*	pcFunction;

	sSignature.Init(pcSpecifiers, pcDeclarator, pcTemplate->mpcClass, eAs);
	sSignature.pcTemplate = pcTemplate;
	sSignature.pszArguments = pszArguments;
	pcFunction = Declare(&sSignature);
	sSignature.Kill();
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The signature read and checked (a template's instance was checked as
// the template), then the function it declares again or a new one.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::Declare(SCPPSignature* psSignature)
{
	CCPPFunction*	pcFunction;

	if (!ReadSignature(psSignature) || (!psSignature->pcTemplate && !CheckSignature(psSignature)))
	{
		return NULL;
	}
	pcFunction = FindDeclared(psSignature);
	if (!CheckDefinesDeclared(pcFunction, psSignature) || (!pcFunction && !CheckBefriendsDeclared(psSignature)))
	{
		return NULL;
	}
	if (pcFunction)
	{
		Redeclare(pcFunction, psSignature);
	}
	else
	{
		pcFunction = AddDeclared(psSignature);
	}
	if (!BindFriend(pcFunction, psSignature))
	{
		return NULL;
	}
	if (pcFunction->mpsReturn == &mpcTypes->msUndeduced)
	{
		if (psSignature->pcTemplate)
		{
			//An instance deduces with its bindings and definition, as it is written: a local class it returns is its own.
			pcFunction->mpcBindings = mpcContext->GetBindings();
			if (psSignature->pcWritten->mpcParent && (psSignature->pcWritten->mpcParent->GetKind() == CPPS_FunctionDefinition))
			{
				pcFunction->mpcDefinition = (CCPPSyntaxFunctionDefinition*)psSignature->pcWritten->mpcParent;
			}
		}
		if (!ResolveReturn(pcFunction, psSignature->pcSpecifiers, psSignature->pcWritten))
		{
			if (psSignature->pcTemplate)
			{
				//The template can't take the arguments: a later call that tries them again finds no instance of them.
				psSignature->pcTemplate->RemoveInstance(pcFunction);
			}
			return NULL;
		}
		if (psSignature->pcTemplate)
		{
			psSignature->pcTemplate->AddInstance(pcFunction);
		}
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// What a function's declaration says of it: its name and kind, what it
// returns, its parameters and their defaults, whether it is const,
// volatile, & or &&, and its namespace.  False after an error.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::ReadSignature(SCPPSignature* psSignature)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxName*			pcName;
	CCPPClass*				pcClass;
	bool					bUndeduced;

	pcDeclarator = psSignature->pcWritten;
	pcClass = psSignature->pcClass;
	pcName = pcDeclarator->GetName();
	psSignature->pcName = pcName;
	psSignature->pcComponent = pcName ? pcName->GetLast() : NULL;
	if (!psSignature->pcComponent || ((psSignature->pcComponent->meKind == CPPNC_Conversion) && !pcClass) || (!pcClass && !psSignature->pcTemplate && pcName->IsQualifiedByClass()))
	{
		return mpcDiagnostics->Error(pcDeclarator, "Conversion functions outside classes and names qualified by what isn't a namespace are not supported by the compiler yet");
	}
	psSignature->lliName = mpcUnit->GetFunctionName(psSignature->pcComponent);
	if (psSignature->lliName == -1)
	{
		return mpcDiagnostics->Error(pcDeclarator, "This function name is not supported by the compiler yet");
	}
	if (!pcClass && !psSignature->pcTemplate && psSignature->IsDefinition() && !IsDefinedWhereDeclared(pcName))
	{
		return mpcDiagnostics->Error(pcDeclarator, "The function is defined in a namespace that doesn't enclose it");
	}
	if (psSignature->pcComponent->meKind == CPPNC_Destructor)
	{
		psSignature->eKind = CPPFK_Destructor;
	}
	else if (pcClass && (psSignature->lliName == pcClass->mlliName))
	{
		psSignature->eKind = CPPFK_Constructor;
	}

	//typedef int Binary(int, int); Binary Add; declares a function by the name of its type: the typedef's declarator
	//has its parameters, and the typedef's specifiers what it returns.  [dcl.fct] 10
	if (!pcDeclarator->GetFunctionSuffix() && !(psSignature->pcSpecifiers && psSignature->pcSpecifiers->NamesFunctionType(&psSignature->pcTypeSpecifiers, &pcDeclarator)))
	{
		return mpcDiagnostics->Error(pcDeclarator, "This function declarator is not supported by the compiler yet");
	}
	psSignature->pcDeclarator = pcDeclarator;
	psSignature->pcSuffix = pcDeclarator->GetFunctionSuffix();
	if (!pcDeclarator->mpcNested && (pcDeclarator->macpSuffixes.NumElements() != 1))
	{
		return mpcDiagnostics->Error(pcDeclarator, "This function declarator is not supported by the compiler yet");
	}
	bUndeduced = mpcDeclarators->IsAuto(psSignature->pcTypeSpecifiers) || mpcDeclarators->IsDecltypeAuto(psSignature->pcTypeSpecifiers);
	if (psSignature->pcSuffix->mpcTrailingReturn && (!mpcDeclarators->IsAuto(psSignature->pcTypeSpecifiers) || pcDeclarator->mpcNested || (pcDeclarator->NumPointers() != 0)))
	{
		return mpcDiagnostics->Error(pcDeclarator, "A function whose return type is written after it is declared auto, and nothing more");
	}

	psSignature->psReturn = &mpcTypes->msVoid;
	if (psSignature->lliName == CPP_CONVERSION_NAME)
	{
		//operator T () returns T.
		psSignature->psReturn = psSignature->pcComponent->mpcType ? mpcDeclarators->GetTypeIdType(psSignature->pcComponent->mpcType) : NULL;
		if (!psSignature->psReturn)
		{
			return false;
		}
	}
	else if (psSignature->eKind == CPPFK_Function)
	{
		//auto: the type is worked out once the function is known (ResolveReturn).
		psSignature->psReturn = bUndeduced ? &mpcTypes->msUndeduced : ReturnDeclaratorType(mpcDeclarators->GetType(psSignature->pcTypeSpecifiers, NULL, pcDeclarator, NULL), pcDeclarator);
		if (!psSignature->psReturn || !mpcDeclarators->IsReturnable(mpcDeclarators->FormOf(psSignature->psReturn), pcDeclarator))
		{
			return false;
		}
	}
	if (!pcClass && (psSignature->pcSuffix->IsConst() || psSignature->pcSuffix->IsVolatile()))
	{
		//[dcl.fct] 6
		return mpcDiagnostics->Error(pcDeclarator, psSignature->pcSuffix->IsConst() ? "Only a member function is const" : "Only a member function is volatile");
	}
	psSignature->bVariadic = psSignature->pcSuffix->mbVariadic;
	psSignature->bConstThis = pcClass && psSignature->pcSuffix->IsConst();
	psSignature->bVolatileThis = pcClass && psSignature->pcSuffix->IsVolatile();
	psSignature->eRefQualifier = pcClass ? mpcUnit->GetInstantiator()->RefQualifier(psSignature->pcSuffix) : CPPRQ_None;
	if (!ReadParameters(psSignature))
	{
		return false;
	}

	psSignature->bCLinkage = mpcContext->IsCLinkage() && !pcClass;
	if (!pcClass)
	{
		psSignature->pcNamespace = NamespaceOf(pcName, psSignature->Says(CPPDS_FRIEND));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The namespace that the function a declaration in this namespace names
// pcName is of, NULL for the global one.  A friend with a simple name is
// of the namespace its class is in, whatever the name finds, unless it has
// template arguments.  [namespace.memdef] 3
//
//////////////////////////////////////////////////////////////////////////
CCPPScope* CCPPFunctionDeclarer::NamespaceOf(CCPPSyntaxName* pcName, bool bFriend)
{
	CCPPScope*	pcScope;
	bool		bHere;

	bHere = bFriend && pcName->IsSimple() && !pcName->GetLast()->mbTemplateArguments;
	//An operator has no symbol: N::operator+ is of the namespace its qualifier names.
	pcScope = (pcName->mpcSymbol && !bHere) ? pcName->mpcSymbol->mpcScope : (pcName->IsQualified() ? pcName->mpcLookup : NULL);
	return pcScope ? pcScope->GetNamespace() : mpcContext->GetNamespace();
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters' types and their defaults (GetParameterTypes).  False
// after an error.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::ReadParameters(SCPPSignature* psSignature)
{
	return mpcDeclarators->GetParameterTypes(psSignature->pcSuffix, &psSignature->apsParameters, &psSignature->apcDefaults);
}


//////////////////////////////////////////////////////////////////////////
//
// What a function's signature may not be, an operator's, an allocation
// function's and a literal operator's (false after an error), and where an
// operator new or delete is declared and whether it takes or returns an
// abstract class (said, and the declaration goes on).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckSignature(SCPPSignature* psSignature)
{
	if (!CheckAllocationFunction(psSignature) || !CheckOperatorSignature(psSignature))
	{
		return false;
	}
	if (!psSignature->pcClass && CPPIsAllocationName(psSignature->lliName))
	{
		//An allocation or deallocation function is a class's or the global namespace's, and not static.  [basic.stc.dynamic.allocation] 1, [basic.stc.dynamic.deallocation] 1
		if (psSignature->pcNamespace && psSignature->pcNamespace->mpcParent)
		{
			mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "An operator new or delete is declared in the global namespace or in a class");
		}
		else if (psSignature->Says(CPPDS_STATIC))
		{
			mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "An operator new or delete in the global namespace can't be static");
		}
	}
	CheckAbstract(psSignature->psReturn, &psSignature->apsParameters, psSignature->pcDeclarator);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function declared before that psSignature declares again, NULL for
// none.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::FindDeclared(SCPPSignature* psSignature)
{
	CCPPFunction*	pcFunction;

	for (pcFunction = mpcUnit->FirstFunctionOfName(psSignature->lliName); pcFunction; pcFunction = pcFunction->mpcNextOfName)
	{
		if (pcFunction->IsDeclaredBy(psSignature))
		{
			return pcFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function that isn't a template has been declared as these
// declare one, in pcClass or, if that is NULL, in a namespace.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::IsDeclared(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPClass* pcClass)
{
	SCPPSignature	sSignature;
	bool			bDeclared;

	sSignature.Init(pcSpecifiers, pcDeclarator, pcClass, CPPDA_Declaration);
	bDeclared = ReadSignature(&sSignature) && FindDeclared(&sSignature);
	sSignature.Kill();
	return bDeclared;
}


//////////////////////////////////////////////////////////////////////////
//
// friend int N::F(int); names a function N has declared, and declares
// none: where that is a function template's instance it is only the friend,
// and false is returned.  An error, and false, if N has neither.
// [class.friend], [temp.friend] 1, [dcl.meaning] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckBefriendsDeclared(SCPPSignature* psSignature)
{
	CCPPTemplate*	pcTemplate;

	if (psSignature->pcClass || psSignature->pcTemplate || !psSignature->Says(CPPDS_FRIEND) || !psSignature->pcName->IsQualified())
	{
		return true;
	}
	pcTemplate = mpcUnit->GetInstantiator()->SpecialisedFunctionTemplate(psSignature->pcWritten);
	if (pcTemplate && mpcUnit->GetBinder()->DeclaredTemplate(pcTemplate, psSignature->pcSpecifiers, psSignature->pcWritten, NULL))
	{
		return false;
	}
	return mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "No declaration of the namespace matches this friend function");
}


//////////////////////////////////////////////////////////////////////////
//
// A function defined outside the class or the namespace that qualifies its
// name is one it declares: an error for one that matches none of its
// declarations (pcFunction is NULL), or only a constructor, destructor or
// assignment the compiler declared.  A class template's is checked with
// each instance, whose types are known, and not in the template as itself.
// [class.mfct] 2, [namespace.memdef] 2, [class.ctor] 5, [class.copy] 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckDefinesDeclared(CCPPFunction* pcFunction, SCPPSignature* psSignature)
{
	if (psSignature->pcTemplate || !psSignature->IsDefinition() || !psSignature->pcName->IsQualified() || (mpcContext->GetBindings() && mpcContext->GetBindings()->IsSelf()))
	{
		return true;
	}
	if (!pcFunction)
	{
		return mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, psSignature->pcClass ? "No declaration of the class matches this member function" : "No declaration of the namespace matches this function");
	}
	if (pcFunction->mbImplicit && !pcFunction->mpcDeclarator)
	{
		return mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "The class doesn't declare this member function: the compiler does");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declaration is a friend's definition in its class that gives a
// default argument, which is the function's only one.  [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::GivesFriendDefaults(SCPPSignature* psSignature)
{
	size	i;

	for (i = 0; !psSignature->pcTemplate && psSignature->Says(CPPDS_FRIEND) && psSignature->IsDefinition() && (i < psSignature->apcDefaults.NumElements()); i++)
	{
		if (psSignature->apcDefaults.GetPtr(i))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A friend that isn't a template, defined in a class.  An error, and false,
// if another definition, = delete among them, defines it too: its
// namespace's, another class's,
// or another instance's of its class template, as they do one none of
// whose parameters is of the class.  In an instance it has the instance's
// bindings, as its member functions have; the template as itself defines
// none.  [temp.friend] 4, [basic.def.odr] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::BindFriend(CCPPFunction* pcFunction, SCPPSignature* psSignature)
{
	CCPPTemplateArguments*	pcBindings;
	CCPPSyntaxDeclarator*	pcDefined;

	pcBindings = mpcContext->GetBindings();
	if (psSignature->pcTemplate || psSignature->pcClass || !psSignature->Says(CPPDS_FRIEND) || !psSignature->IsDefinition())
	{
		return true;
	}
	pcDefined = pcFunction->mpcDefinition ? pcFunction->mpcDefinition->mpcDeclarator : (pcFunction->mbDeleted ? pcFunction->mpcDeclarator : NULL);
	if (pcDefined && (pcDefined != psSignature->pcDeclarator) && !(pcBindings && pcBindings->IsSelf()))
	{
		return mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "The friend function is defined twice: it has a definition already");
	}
	if (!pcBindings)
	{
		return true;
	}
	if (!pcDefined || !pcFunction->mpcBindings || pcFunction->mpcBindings->IsSelf())
	{
		pcFunction->mpcBindings = pcBindings;
		return true;
	}
	return pcBindings->IsSelf() || (pcFunction->mpcBindings == pcBindings) || mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "The friend function is defined twice: another instance of the class template defines it");
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration of a function declared before: it returns what the others
// say (what a function returns doesn't tell it from another), it gives
// each default argument once, and what it says is added.  An instance's
// declarations are its template's, checked there.  [dcl.fct] 5,
// [over.load] 2, [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::Redeclare(CCPPFunction* pcFunction, SCPPSignature* psSignature)
{
	CCPPSyntax*	pcDefault;
	size		i;

	if (!psSignature->pcTemplate && !pcFunction->IsConversion() && !pcFunction->mpsReturn->Same(psSignature->psReturn) && (pcFunction->mpsReturn != &mpcTypes->msUndeduced) && (psSignature->psReturn != &mpcTypes->msUndeduced))
	{
		mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "The function is declared again with another return type");
	}
	if (!psSignature->pcTemplate && (pcFunction->mpcDeclarator != psSignature->pcDeclarator) && (pcFunction->mbFriendDefaults || GivesFriendDefaults(psSignature)))
	{
		OperatorError(psSignature->pcDeclarator, "A friend function given a default argument is declared nowhere else");
	}
	for (i = 0; !psSignature->IsInBlock() && (i < psSignature->apcDefaults.NumElements()); i++)
	{
		pcDefault = psSignature->apcDefaults.GetPtr(i);
		if (!pcDefault)
		{
			continue;
		}
		if (pcFunction->mapcDefaults.GetPtr(i) && (pcDefault != pcFunction->mapcDefaults.GetPtr(i)) && !psSignature->pcTemplate)
		{
			OperatorError(pcDefault, "The parameter's default argument is given once: an earlier declaration has it");
		}
		pcFunction->mapcDefaults.SetPtr(i, pcDefault);
	}
	if (!psSignature->pcTemplate)
	{
		CheckDefaultsFollow(&pcFunction->mapcDefaults, psSignature->pcDeclarator);
	}
	pcFunction->Redeclare(psSignature);
	ReadAttributes(pcFunction, psSignature);
	mpcUnit->GetExceptions()->CheckRedeclaredExceptions(pcFunction, psSignature->pcDeclarator);
}


//////////////////////////////////////////////////////////////////////////
//
// A function declared for the first time: it adopts its signature, after
// what a new overload can't be is said.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::AddDeclared(SCPPSignature* psSignature)
{
	CCPPFunction*	pcFunction;
	CCPPClass*		pcClass;
	size			i;

	if (!psSignature->pcTemplate)
	{
		CheckOverloads(psSignature);
	}
	pcClass = psSignature->pcClass;
	pcFunction = mpcUnit->AddFunction(pcClass, psSignature->lliName, psSignature->eKind, psSignature->psReturn);
	pcFunction->Adopt(psSignature);
	pcFunction->mbFriendDefaults = GivesFriendDefaults(psSignature);
	for (i = 0; psSignature->IsInBlock() && (i < pcFunction->mapcDefaults.NumElements()); i++)
	{
		pcFunction->mapcDefaults.SetPtr(i, NULL);
	}
	if (!psSignature->pcTemplate)
	{
		CheckDefaultsFollow(&pcFunction->mapcDefaults, psSignature->pcDeclarator);
	}
	pcFunction->miDeprecated = (pcFunction->miDeprecated != -1) ? pcFunction->miDeprecated : mpcUnit->GetAttributes()->FindAttribute(psSignature->pcDeclarator, "deprecated");
	ReadAttributes(pcFunction, psSignature);
	mpcUnit->GetExceptions()->SetDeclaredExceptions(pcFunction, psSignature->pcDeclarator);
	pcFunction->mbOverride |= mpcUnit->GetClasses()->HasVirtSpecifier(psSignature->pcSuffix, mpcUnit->GetTokeniser()->mlliOverride);
	pcFunction->mbFinal |= mpcUnit->GetClasses()->HasVirtSpecifier(psSignature->pcSuffix, mpcUnit->GetTokeniser()->mlliFinal);
	if (psSignature->pcTemplate)
	{
		psSignature->pcTemplate->AddInstance(pcFunction);
	}
	if (psSignature->eKind == CPPFK_Constructor)
	{
		pcClass->mbConstructors = true;
	}
	else if (psSignature->eKind == CPPFK_Destructor)
	{
		pcClass->mpcDestructor = pcFunction;
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// What a new overload can't be: an extern "C" function of a name taken by
// another with other parameters, in whatever namespace each is
// ([dcl.link] 6); one declared & or && where another that takes the same
// parameters isn't, or the other way ([over.load] 2).
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::CheckOverloads(SCPPSignature* psSignature)
{
	CCPPFunction*	pcOther;

	for (pcOther = mpcUnit->FirstFunctionOfName(psSignature->lliName); pcOther; pcOther = pcOther->mpcNextOfName)
	{
		if (psSignature->bCLinkage && pcOther->mbCLinkage && !pcOther->mpcClass && !TakesSameParameters(pcOther, psSignature))
		{
			mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "Two extern \"C\" functions of one name are one function: it can't be overloaded");
			break;
		}
	}
	for (pcOther = psSignature->pcClass ? mpcUnit->FirstFunctionOfName(psSignature->lliName) : NULL; pcOther; pcOther = pcOther->mpcNextOfName)
	{
		if ((pcOther->mpcClass == psSignature->pcClass) && (pcOther->meKind == psSignature->eKind) && !pcOther->mpcTemplate && ((pcOther->meRefQualifier == CPPRQ_None) != (psSignature->eRefQualifier == CPPRQ_None)) && TakesSameParameters(pcOther, psSignature))
		{
			mpcDiagnostics->ReportOnce(psSignature->pcDeclarator, "Where one overload taking these parameters is declared & or &&, each is");
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::TakesSameParameters(CCPPFunction* pcFunction, SCPPSignature* psSignature)
{
	return (pcFunction->mbVariadic == psSignature->bVariadic) && pcFunction->TakesParameters(&psSignature->apsParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// The type of what a function declared auto f(...) -> type, auto f(...)
// { } or decltype(auto) f(...) { } returns.  Its parameters are in scope
// for the type written after it, and its locals too for the type its
// first return gives, which the others must give as well: they are made
// as they are to write the function, in a function scope of their own,
// as this may be asked while another function is being written.  A
// declaration with neither leaves the type until the definition.
// [dcl.fct] 2, [dcl.spec.auto] 2, 7-9
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::ResolveReturn(CCPPFunction* pcFunction, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxFunctionSuffix*		pcSuffix;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxTypeId*				pcTrailing;
	SCPP65Type*						psReturn;
	CArraySyntax					apcReturns;
	size							i;
	bool							bWritten;

	pcSuffix = pcDeclarator->GetFunctionSuffix();
	pcDefinition = (pcDeclarator->mpcParent && (pcDeclarator->mpcParent->GetKind() == CPPS_FunctionDefinition)) ? (CCPPSyntaxFunctionDefinition*)pcDeclarator->mpcParent : NULL;
	if (pcDefinition && (pcDefinition->meBody != CPPFB_Body))
	{
		pcDefinition = NULL;
	}

	//-> auto and -> decltype(auto) are the returns' type still, as the specifiers before the function's name make it.
	pcTrailing = pcSuffix->mpcTrailingReturn;
	bWritten = pcTrailing && !mpcDeclarators->IsAuto(pcTrailing->mpcSpecifiers) && !mpcDeclarators->IsDecltypeAuto(pcTrailing->mpcSpecifiers);
	if (!bWritten && !pcDefinition)
	{
		return true;
	}

	mpcUnit->EnterFunction(pcFunction);
	mpcUnit->AddParameters(pcFunction, pcDeclarator);
	if (pcTrailing && !bWritten)
	{
		pcSpecifiers = pcTrailing->mpcSpecifiers;
		pcDeclarator = pcTrailing->mpcDeclarator;
	}
	if (bWritten)
	{
		psReturn = mpcDeclarators->GetTypeIdType(pcTrailing);
	}
	else
	{
		mpcDiagnostics->BeginQuiet();
		mpcUnit->AllocateLocals(pcDefinition->mpcBody);
		mpcDiagnostics->EndQuiet();
		apcReturns.Init();
		FindReturns(pcDefinition->mpcBody, &apcReturns);
		psReturn = &mpcTypes->msVoid;
		for (i = 0; psReturn && (i < apcReturns.NumElements()); i++)
		{
			psReturn = ReturnedType(pcSpecifiers, pcDeclarator, (CCPPSyntaxReturnStatement*)apcReturns.GetPtr(i));
			if (i == 0)
			{
				//Known from here on, so the function can call itself after its first return.
				pcFunction->mpsReturn = psReturn ? psReturn : &mpcTypes->msUndeduced;
			}
			else if (psReturn && !psReturn->Same(pcFunction->mpsReturn))
			{
				mpcDiagnostics->Error(apcReturns.GetPtr(i), "Each return of a function declared auto must give the same type");
				psReturn = NULL;
			}
		}
		apcReturns.Kill();
	}
	mpcUnit->LeaveFunction();
	if (psReturn)
	{
		pcFunction->mpsReturn = psReturn;
	}
	return psReturn != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type return value; gives a function declared auto (as it gives a
// variable declared so, with the function's & or *) or decltype(auto):
// by the specifiers and declarator before its name, or those after its ->
// (pcDeclarator is NULL when there is none there).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPFunctionDeclarer::ReturnedType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntaxReturnStatement* pcReturn)
{
	SCPP65Type*	psType;

	if (!pcReturn->mpcValue)
	{
		return &mpcTypes->msVoid;
	}
	if (mpcDeclarators->IsDecltypeAuto(pcSpecifiers))
	{
		return mpcDeclarators->DecltypeType(pcReturn->mpcValue);
	}
	psType = mpcDeclarators->DeduceAuto(pcSpecifiers, pcDeclarator, pcReturn->mpcValue, pcReturn);
	if (psType && (pcSpecifiers->muiFlags & (CPPDS_CONST | CPPDS_VOLATILE)))
	{
		psType = mpcTypes->Qualified(psType, psType->bConst || (pcSpecifiers->muiFlags & CPPDS_CONST), psType->bVolatile || (pcSpecifiers->muiFlags & CPPDS_VOLATILE));
	}
	return pcDeclarator ? ReturnDeclaratorType(psType, pcDeclarator) : psType;
}


//////////////////////////////////////////////////////////////////////////
//
// The return statements of a function's body, in order: not those of a
// class or a lambda inside it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::FindReturns(CCPPSyntax* pcNode, CArraySyntax* papcReturns)
{
	size	i;

	if (!pcNode || (pcNode->GetKind() == CPPS_ClassSpecifier) || (pcNode->GetKind() == CPPS_LambdaExpression))
	{
		return;
	}
	if (pcNode->GetKind() == CPPS_ReturnStatement)
	{
		papcReturns->Add(pcNode);
		return;
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		FindReturns(pcNode->GetChild(i), papcReturns);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a function's declarator makes of the type before it: int (*Pick())(int)
// returns what the declarators around its name make of the int, and int*& f()
// a reference to a pointer.  NULL after an error.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPFunctionDeclarer::ReturnDeclaratorType(SCPP65Type* psReturn, CCPPSyntaxDeclarator* pcDeclarator)
{
	size		i;
	CCPPClass*	pcClass;

	if (psReturn && pcDeclarator->mpcNested)
	{
		psReturn = mpcDeclarators->GetDeclaratorType(psReturn, pcDeclarator, pcDeclarator, NULL, pcDeclarator->GetFunctionSuffix());
	}
	for (i = 0; psReturn && !pcDeclarator->mpcNested && (i < pcDeclarator->NumPointers()); i++)
	{
		switch (pcDeclarator->GetPointer(i)->meKind)
		{
		case CPPP_Pointer:
			psReturn = mpcUnit->QualifiedPointer(mpcTypes->Pointer(psReturn), pcDeclarator->GetPointer(i));
			break;
		case CPPP_Reference:
		case CPPP_RValueReference:
			psReturn = mpcTypes->Reference(psReturn, pcDeclarator->GetPointer(i)->meKind == CPPP_RValueReference);
			break;
		case CPPP_MemberPointer:
			//int B::* Get() returns a pointer to an int member of B.
			pcClass = pcDeclarator->GetPointer(i)->mpcClass ? mpcUnit->GetNames()->GetNameClass(pcDeclarator->GetPointer(i)->mpcClass, pcDeclarator) : NULL;
			psReturn = pcClass ? mpcTypes->MemberPointer(pcClass, psReturn) : NULL;
			if (!pcClass)
			{
				mpcDiagnostics->Error(pcDeclarator, "The class of a pointer to a member is not supported by the compiler yet");
			}
			break;
		default:
			mpcDiagnostics->Error(pcDeclarator, "This declarator is not supported by the compiler yet");
			psReturn = NULL;
			break;
		}
	}
	return psReturn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a qualified name (A::f) is defined in a namespace that encloses
// its declaration, as it must be: not namespace C { int A::f() { ... } }.
// [namespace.memdef] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::IsDefinedWhereDeclared(CCPPSyntaxName* pcName)
{
	CCPPScope*	pcHere;

	if ((pcName->macpComponents.NumElements() < 2) || !pcName->mpcSymbol || !pcName->mpcSymbol->mpcScope)
	{
		return true;
	}
	pcHere = mpcContext->GetNamespace();
	return !pcHere || pcHere->Encloses(pcName->mpcSymbol->mpcScope);
}


//////////////////////////////////////////////////////////////////////////
//
// Declare in quiet code: a declaration the compiler can't do is an error
// only where the function is used.  If it fails, its declarator is kept
// with what declaring it said quietly, which is said where it is called
// (ReportFailed), and that is given to *ppcErrors too; what it said loudly
// is said now.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::DeclareQuietly(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPClass* pcClass, ECPPDeclaredAs eAs, CCPPErrors** ppcErrors)
{
	CCPPFunction*			pcFunction;
	CCPPErrors*				pcErrors;
	SCPPFailedDeclaration*	psFailed;

	mpcDiagnostics->BeginQuiet();
	mpcDiagnostics->BeginKeeping(false);
	pcFunction = Declare(pcSpecifiers, pcDeclarator, pcClass, eAs);
	pcErrors = mpcDiagnostics->EndKeeping();
	mpcDiagnostics->EndQuiet();
	if (!pcFunction)
	{
		psFailed = masFailed.Add();
		psFailed->pcDeclarator = pcDeclarator;
		psFailed->pcErrors = pcErrors;
	}
	if (ppcErrors)
	{
		*ppcErrors = pcErrors;
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// int F(int a); in a block declares a function of the namespace around the
// block, as if it was declared there.  [basic.link] 6  Its default
// arguments are the block's own and stay with its declaration
// (BlockDefaults): the function doesn't get them.  [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::DeclareBlockFunction(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxInitDeclarator* pcInit)
{
	DeclareQuietly(pcSpecifiers, pcInit->mpcDeclarator, NULL, CPPDA_Block);
	CheckBlockDefaults(pcInit);
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations a name in a block means where the block, or one around
// it, declares functions of that name: the first of them (mpcNext the
// others), or NULL where the name isn't a block's function.  They hide the
// others of the name.  [over.dcl] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPFunctionDeclarer::BlockDeclarations(CCPPSyntaxName* pcName, CCPPSyntax* pcNode)
{
	CCPPSymbol*	pcSymbol;
	SCPP65Type*	psType;

	if (!pcName || !pcName->mpcSymbol || !pcName->mpcSymbol->mpcScope || ((pcName->mpcSymbol->mpcScope->meKind != CPPSC_Block) && (pcName->mpcSymbol->mpcScope->meKind != CPPSC_Function)))
	{
		return NULL;
	}
	for (pcSymbol = pcName->mpcSymbol; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		psType = (pcSymbol->meKind == CPPSK_Function) ? mpcDeclarators->GetSymbolType(pcSymbol, pcNode) : NULL;
		if (psType && psType->IsFunction())
		{
			return pcName->mpcSymbol;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The default arguments a block's declarations (pcSymbol and its mpcNext)
// that are written before pcBefore give the function of psType: one for
// each parameter, or NULL.  False if none of the declarations, wherever it
// is written, declares that function.  [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::BlockDefaults(CCPPSymbol* pcSymbol, SCPP65Type* psType, CCPPSyntax* pcBefore, CArraySyntax* papcDefaults)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	SCPP65Type*					psDeclared;
	CCPPSyntax*					pcDefault;
	size						i;
	bool						bDeclared;

	for (i = 0; psType->papsParameters && (i < psType->papsParameters->NumElements()); i++)
	{
		papcDefaults->Add(NULL);
	}
	bDeclared = false;
	for (; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		psDeclared = (pcSymbol->meKind == CPPSK_Function) ? mpcDeclarators->GetSymbolType(pcSymbol, pcBefore) : NULL;
		if (!psDeclared || !psDeclared->Equals(psType))
		{
			continue;
		}
		bDeclared = true;
		if ((pcSymbol->mpcDeclaration->GetKind() != CPPS_InitDeclarator) || (pcSymbol->mpcDeclaration->miFirstToken >= pcBefore->miFirstToken))
		{
			continue;
		}
		pcSuffix = ((CCPPSyntaxInitDeclarator*)pcSymbol->mpcDeclaration)->mpcDeclarator->GetFunctionSuffix();
		for (i = 0; pcSuffix && (i < pcSuffix->NumParameters()) && (i < papcDefaults->NumElements()); i++)
		{
			pcDefault = ((CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i))->mpcDefault;
			if (pcDefault)
			{
				papcDefaults->SetPtr(i, pcDefault);
			}
		}
	}
	return bDeclared;
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of a call to pcFunction, by the name of a block's
// declaration of it, with the default arguments the block gives after them
// (this keeps the list).  The arguments as they are for any other call, and
// where they are all given.  [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
CArraySyntax* CCPPFunctionDeclarer::WithBlockDefaults(CCPPSyntaxName* pcName, CCPPFunction* pcFunction, CArraySyntax* papcArguments, CCPPSyntax* pcCall)
{
	CCPPSymbol*		pcSymbol;
	CArraySyntax*	papcAll;
	CArraySyntax	apcDefaults;
	size			i;

	if (papcArguments->NumElements() >= pcFunction->mapsParameters.NumElements())
	{
		return papcArguments;
	}
	pcSymbol = BlockDeclarations(pcName, pcCall);
	if (!pcSymbol)
	{
		return papcArguments;
	}
	papcAll = papcArguments;
	apcDefaults.Init();
	if (BlockDefaults(pcSymbol, FunctionType(pcFunction), pcCall, &apcDefaults) && pcFunction->TakesArgumentCount(papcArguments->NumElements(), &apcDefaults))
	{
		papcAll = NewMalloc<CArraySyntax>();
		papcAll->Init();
		for (i = 0; i < apcDefaults.NumElements(); i++)
		{
			papcAll->Add((i < papcArguments->NumElements()) ? papcArguments->GetPtr(i) : apcDefaults.GetPtr(i));
		}
		mapcWithDefaults.Add(papcAll);
	}
	apcDefaults.Kill();
	return papcAll;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's declaration gives no parameter a default argument that another
// of the block's gave it before, and after one with a default every
// parameter has one, from this block's declarations alone.
// [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::CheckBlockDefaults(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	SCPP65Type*					psType;
	CCPPSyntax*					pcDefault;
	CArraySyntax				apcDefaults;
	size						i;

	pcSuffix = pcInit->mpcDeclarator->GetFunctionSuffix();
	psType = (pcSuffix && pcInit->mpcSymbol) ? mpcDeclarators->GetSymbolType(pcInit->mpcSymbol, pcInit) : NULL;
	if (!psType || !psType->IsFunction())
	{
		return;
	}
	apcDefaults.Init();
	BlockDefaults(pcInit->mpcSymbol->mpcScope->FindHere(pcInit->mpcSymbol->mlliName), psType, pcInit, &apcDefaults);
	for (i = 0; (i < pcSuffix->NumParameters()) && (i < apcDefaults.NumElements()); i++)
	{
		pcDefault = ((CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i))->mpcDefault;
		if (pcDefault && apcDefaults.GetPtr(i))
		{
			OperatorError(pcDefault, "The parameter's default argument is given once: an earlier declaration has it");
		}
		apcDefaults.SetPtr(i, pcDefault ? pcDefault : apcDefaults.GetPtr(i));
	}
	CheckDefaultsFollow(&apcDefaults, pcInit->mpcDeclarator);
	//(A template's instance's block's are checked by a call that takes them, as the instance's own are.)
	mpcDiagnostics->BeginLoud();
	for (i = 0; !mpcUnit->GetCheck()->IsOfInstance(mpcContext->GetFunction()) && (i < pcSuffix->NumParameters()) && (i < apcDefaults.NumElements()); i++)
	{
		if (((CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i))->mpcDefault)
		{
			mpcUnit->GetCheck()->CheckDefaultArgument(psType->papsParameters, &apcDefaults, i);
		}
	}
	mpcDiagnostics->EndLoud();
	apcDefaults.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function of pcClass the compiler declares, not the program (an
// implicit destructor or constructor, a closure's conversion), defined by
// the compiler too where bDefined.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::AddImplicit(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type* psReturn, bool bDefined)
{
	CCPPFunction*	pcFunction;

	pcFunction = mpcUnit->AddFunction(pcClass, lliName, eKind, psReturn);
	pcFunction->mbImplicit = true;
	pcFunction->mbDefined = bDefined;
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The copy assignment, or the move assignment (bMove), that the compiler
// declares for a class, as a function, for its address and for a call to
// choose among the class's operator=s: X& operator=(const X&), or of an X&
// where a base or a field takes no const object.  NULL if the
// class declares its own, or has no move assignment (one that can't move a
// part is passed over).  One that is deleted (mbDeleted) is given all the
// same: naming it is the error.
// [class.copy] 18, 20, 23
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPFunctionDeclarer::ImplicitAssignment(CCPPClass* pcClass, bool bMove)
{
	CCPPFunction**	ppcFunction;
	SCPP65Type*		psParameter;

	ppcFunction = bMove ? &pcClass->mpcMoveAssignment : &pcClass->mpcCopyAssignment;
	if (*ppcFunction || pcClass->GetCopier(true, bMove, true))
	{
		return *ppcFunction;
	}
	if (bMove && !mpcUnit->GetBinder()->MovesParts(pcClass, true))
	{
		return NULL;
	}
	psParameter = pcClass->mpsType;
	if (!bMove && mpcUnit->GetBinder()->CopiesFromConst(pcClass, true))
	{
		psParameter = mpcTypes->Const(psParameter);
	}
	*ppcFunction = mpcUnit->AddUnlistedFunction(pcClass, CPP_OPERATOR_NAME(CT_Assignment), CPPFK_Function, mpcTypes->Reference(pcClass->mpsType));
	(*ppcFunction)->mbImplicit = true;
	(*ppcFunction)->mbDefined = true;
	(*ppcFunction)->mapsParameters.Add(mpcTypes->Reference(psParameter, bMove));
	(*ppcFunction)->mapcDefaults.Add(NULL);
	(*ppcFunction)->mbInline = true;
	(*ppcFunction)->mpcDeclarator = bMove ? pcClass->mpcDefaultedMoveAssignment : pcClass->mpcDefaultedAssignment;
	(*ppcFunction)->mbDeleted = !bMove && mpcUnit->GetBinder()->IsAssignmentDeleted(pcClass, false);
	return *ppcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's type: its return type, parameters, whether it is variadic,
// and whether it is a member function that is const or volatile.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPFunctionDeclarer::FunctionType(CCPPFunction* pcFunction)
{
	bool	bMember;

	bMember = pcFunction->mpcClass && !pcFunction->mbStatic;
	return mpcTypes->Function(pcFunction->mpsReturn, &pcFunction->mapsParameters, pcFunction->mbVariadic, bMember && pcFunction->mbConstThis, bMember && pcFunction->mbVolatileThis);
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's type in its function's type: an array is a pointer to its
// element, a function a pointer to it, and const and volatile on the
// parameter itself go (f(const int) is f(int)).  [dcl.fct] 5
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPFunctionDeclarer::ParameterType(SCPP65Type* psType)
{
	if (psType->IsArray())
	{
		return mpcTypes->Pointer(psType->psBase);
	}
	if (psType->IsFunction())
	{
		return mpcTypes->Pointer(psType);
	}
	return psType->Unqualified();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's label is weak, so that another object's definition
// takes its place: __attribute__((weak)) on its definition, or on the
// declaration it is known by (Libc65's replaceable operator new and delete
// say it where they are defined, so that a program's own, declared by the
// same header, isn't).  [replacement.functions]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::IsWeak(CCPPFunction* pcFunction)
{
	return HasFunctionAttribute(pcFunction, pcFunction->mbWeak, "weak");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function is never inlined: __attribute__((noinline)) on any
// of its declarations or its definition, as GCC and Clang take it (the
// HCP65's kernal says it in a header).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::IsNoInline(CCPPFunction* pcFunction)
{
	return HasFunctionAttribute(pcFunction, pcFunction->mbNoInline, "noinline");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function has the attribute szName: bRead (ReadAttributes
// found it on a declaration the declarer read), or on the declarator it is
// known by or its definition's, which an instance or a closure's function
// has without the declarer reading them.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::HasFunctionAttribute(CCPPFunction* pcFunction, bool bRead, const char* szName)
{
	CCPPAttributes*	pcAttributes;

	pcAttributes = mpcUnit->GetAttributes();
	return bRead || pcAttributes->HasAttribute(pcFunction->mpcDeclarator, szName) || (pcFunction->mpcDefinition && pcAttributes->HasAttribute(pcFunction->mpcDefinition->mpcDeclarator, szName));
}


//////////////////////////////////////////////////////////////////////////
//
// The attributes any declaration of a function may give it, added from
// this one's: noinline and weak, which GCC and Clang take from any
// declaration, not only the first.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::ReadAttributes(CCPPFunction* pcFunction, SCPPSignature* psSignature)
{
	pcFunction->mbNoInline |= mpcUnit->GetAttributes()->HasAttribute(psSignature->pcDeclarator, "noinline");
	pcFunction->mbWeak |= mpcUnit->GetAttributes()->HasAttribute(psSignature->pcDeclarator, "weak");
}


//////////////////////////////////////////////////////////////////////////
//
// True if the declarator declares an operator new, new[], delete or
// delete[].
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::DeclaresAllocation(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxName*	pcName;

	pcName = pcDeclarator->GetName();
	return pcName && (pcName->GetLast()->meKind == CPPNC_Operator) && CPPIsAllocationName(mpcUnit->GetFunctionName(pcName->GetLast()));
}


//////////////////////////////////////////////////////////////////////////
//
// What an operator new or delete must be to be an allocation or a
// deallocation function: operator new returns void* and its first
// parameter is a std::size_t; operator delete returns nothing and its first
// parameter is a void*.  True for any other function.
// [basic.stc.dynamic.allocation] 1, [basic.stc.dynamic.deallocation] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckAllocationFunction(SCPPSignature* psSignature)
{
	SCPP65Type*	psVoidPointer;
	SCPP65Type*	psFirst;
	SCPP65Type*	psReturn;
	CCPPSyntax*	pcNode;

	psVoidPointer = mpcTypes->Pointer(&mpcTypes->msVoid);
	psFirst = (psSignature->apsParameters.NumElements() > 0) ? psSignature->apsParameters.GetPtr(0)->Unqualified() : NULL;
	psReturn = psSignature->psReturn;
	pcNode = psSignature->pcDeclarator;
	if (CPPIsNewName(psSignature->lliName))
	{
		if (!psReturn->Equals(psVoidPointer))
		{
			return mpcDiagnostics->Error(pcNode, "operator new returns void*");
		}
		return (psFirst && psFirst->Equals(mpcTypes->Size())) || mpcDiagnostics->Error(pcNode, "operator new's first parameter is a std::size_t");
	}
	if (CPPIsDeleteName(psSignature->lliName))
	{
		if (!psReturn->IsVoid())
		{
			return mpcDiagnostics->Error(pcNode, "operator delete returns void");
		}
		return (psFirst && psFirst->Equals(psVoidPointer)) || mpcDiagnostics->Error(pcNode, "operator delete's first parameter is a void*");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An operator function's parameters: none has a default, but operator()'s;
// one that is no class's member has a class or an enum among them (a
// reference to one too); postfix ++'s and --'s extra one is an int.  A
// literal operator's are one of the lists [over.literal] 3 gives.  An error
// (and false) if not.  [over.oper] 6, 8, [over.inc] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckOperatorSignature(SCPPSignature* psSignature)
{
	CArrayCPP65Types*	papsParameters;
	CCPPClass*			pcClass;
	CCPPSyntax*			pcNode;
	int64				lliName;
	SCPP65Type*			psType;
	SCPP65Type*			psFirst;
	size				i;
	size				uiFewest;
	size				uiMost;
	size				uiOperands;
	bool				bClass;

	papsParameters = &psSignature->apsParameters;
	pcClass = psSignature->pcClass;
	pcNode = psSignature->pcDeclarator;
	lliName = psSignature->lliName;
	if (psSignature->pcComponent->meKind == CPPNC_Literal)
	{
		psFirst = (papsParameters->NumElements() > 0) ? papsParameters->GetPtr(0)->Unqualified() : NULL;
		if (papsParameters->NumElements() == 1)
		{
			bClass = psFirst->Equals(mpcTypes->Pointer(mpcTypes->Const(&mpcTypes->msChar))) || psFirst->Equals(&mpcTypes->msUnsignedLongLong) || psFirst->Equals(&mpcTypes->msLongDouble) ||
					 psFirst->Equals(&mpcTypes->msChar) || psFirst->Equals(&mpcTypes->msWChar) || psFirst->Equals(&mpcTypes->msChar16) || psFirst->Equals(&mpcTypes->msChar32);
		}
		else if (papsParameters->NumElements() == 2)
		{
			bClass = psFirst->IsPointer() && psFirst->psBase->bConst && (psFirst->psBase->Unqualified()->Equals(&mpcTypes->msChar) || psFirst->psBase->Unqualified()->Equals(&mpcTypes->msWChar) ||
					 psFirst->psBase->Unqualified()->Equals(&mpcTypes->msChar16) || psFirst->psBase->Unqualified()->Equals(&mpcTypes->msChar32)) && papsParameters->GetPtr(1)->Unqualified()->Equals(mpcTypes->Size());
		}
		else
		{
			bClass = false;
		}
		return bClass || OperatorError(pcNode, "A literal operator's parameters are one of: const char*; unsigned long long; long double; a character type; a pointer to const characters and a size_t");
	}
	if ((psSignature->pcComponent->meKind != CPPNC_Operator) || CPPIsAllocationName(lliName))
	{
		return true;
	}
	if (lliName != CPP_OPERATOR_NAME(CT_OpenRoundBracket))
	{
		for (i = 0; i < psSignature->apcDefaults.NumElements(); i++)
		{
			if (psSignature->apcDefaults.GetPtr(i))
			{
				return OperatorError(pcNode, "An operator function has no default arguments (but operator())");
			}
		}
	}
	if (pcClass && psSignature->Says(CPPDS_STATIC))
	{
		//[over.oper] 6
		return OperatorError(pcNode, "An operator function that is a class's member can't be static (but operator new and delete)");
	}
	if (OperatorOperands(lliName, &uiFewest, &uiMost))
	{
		//[over.oper] 8, [over.unary] 1, [over.binary] 1, [over.inc] 1
		uiOperands = papsParameters->NumElements() + (pcClass ? 1 : 0);
		if (psSignature->bVariadic || (uiOperands < uiFewest) || (uiOperands > uiMost))
		{
			return OperatorError(pcNode, "An operator function has as many parameters as its operator has operands, a member's object being the first");
		}
	}
	if (!pcClass)
	{
		bClass = false;
		for (i = 0; !bClass && (i < papsParameters->NumElements()); i++)
		{
			psType = papsParameters->GetPtr(i)->WithoutReference();
			bClass = psType->IsClass() || (psType->pcEnum != NULL);
		}
		if (!bClass)
		{
			return OperatorError(pcNode, "An operator function that is no class's member has a parameter of a class or an enum");
		}
	}
	if (((lliName == CPP_OPERATOR_NAME(CT_Increment)) || (lliName == CPP_OPERATOR_NAME(CT_Decrement))) && (papsParameters->NumElements() == (pcClass ? 1 : 2)) &&
		!papsParameters->GetPtr(papsParameters->NumElements() - 1)->Unqualified()->Equals(&mpcTypes->msInt))
	{
		return OperatorError(pcNode, "A postfix ++ or --'s second parameter is an int");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many operands the operator an operator function is named for takes,
// a member's object counted: *puiFewest to *puiMost.  + - * and & are unary
// or binary, ++ and -- prefix or postfix (the postfix's int the second
// operand), -> has its object alone.  False for operator(), which takes
// any number, and for a name that isn't an operator's (operator new, a
// conversion function).  [over.oper] 8, [over.unary] 1, [over.binary] 1,
// [over.ref] 1, [over.inc] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::OperatorOperands(int64 lliName, size* puiFewest, size* puiMost)
{
	int64	lliToken;

	lliToken = -2 - lliName;
	if ((lliToken < 0) || (lliToken >= (int64)NUM_CPP_TOKENS) || (lliToken == CT_OpenRoundBracket))
	{
		return false;
	}
	*puiFewest = 2;
	*puiMost = 2;
	if ((lliToken == CT_LogicalNot) || (lliToken == CT_BitwiseNot) || (lliToken == CT_MemberByPointer))
	{
		*puiFewest = 1;
		*puiMost = 1;
	}
	else if ((lliToken == CT_Add) || (lliToken == CT_Subtract) || (lliToken == CT_Multiply) || (lliToken == CT_BitwiseAnd) || (lliToken == CT_Increment) || (lliToken == CT_Decrement))
	{
		*puiFewest = 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An error in a function's declaration that is one whether or not the
// function is ever used: kept though a class is laid out quietly and a
// function that is only declared is declared quietly (Defer), and said
// when the unit ends.  False.  [intro.compliance] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::OperatorError(CCPPSyntax* pcNode, const char* szMessage)
{
	return mpcDiagnostics->Defer(pcNode->miFirstToken, szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// After a parameter with a default argument every parameter has one, from
// this declaration or one before it: an error at pcNode if not.
// [dcl.fct.default] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::CheckDefaultsFollow(CArraySyntax* papcDefaults, CCPPSyntax* pcNode)
{
	size	i;
	bool	bDefault;

	bDefault = false;
	for (i = 0; i < papcDefaults->NumElements(); i++)
	{
		if (bDefault && !papcDefaults->GetPtr(i))
		{
			OperatorError(pcNode, "A parameter after one with a default argument needs one too");
			return;
		}
		bDefault |= papcDefaults->GetPtr(i) != NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function defined or called takes no parameter of an abstract class
// and returns no object of one (its declaration said so where the class
// was complete then; CheckSignature).  An error at pcNode if it does.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckAbstractSignature(CCPPFunction* pcFunction, CCPPSyntax* pcNode)
{
	return CheckAbstract(pcFunction->mpsReturn, &pcFunction->mapsParameters, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// No parameter's type and no return type is an abstract class that is
// complete: no object of it can be made.  An error at pcNode (and false)
// if one is.  [class.abstract] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckAbstract(SCPP65Type* psReturn, CArrayCPP65Types* papsParameters, CCPPSyntax* pcNode)
{
	SCPP65Type*	psType;
	size		i;

	for (i = 0; i <= papsParameters->NumElements(); i++)
	{
		psType = (i < papsParameters->NumElements()) ? papsParameters->GetPtr(i) : psReturn;
		if (psType && psType->IsClass() && psType->pcClass->IsComplete() && psType->pcClass->IsAbstract())
		{
			return mpcDiagnostics->ReportOnce(pcNode, "An abstract class is no function's parameter or result: no object of it can be made");
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What = default and = delete ask of the function they define.  = default
// is of a special member function: a constructor that takes nothing or
// its own class (a copy or a move), a destructor, or an operator= that
// takes its own class; and it has no default argument.  = delete is where
// the function is first declared.  An error (and false) if not; true for
// any other definition.  What the declaration alone tells (a function
// that is none of those, a default argument) the parser has said
// (CCPPParser::CheckDefaulted), so it is false without a word.
// [dcl.fct.def.default] 1, [dcl.fct.def.delete] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckDefaultedOrDeleted(CCPPFunction* pcFunction, CCPPSyntaxFunctionDefinition* pcDefinition)
{
	size		i;
	bool		bOwnClass;
	bool		bAssignment;

	if (pcDefinition->meBody == CPPFB_Delete)
	{
		return (pcFunction->mpcDeclarator == pcDefinition->mpcDeclarator) || pcFunction->mpcTemplate || mpcDiagnostics->ReportError(pcDefinition, "A function is deleted where it is first declared");
	}
	if (pcDefinition->meBody != CPPFB_Default)
	{
		return true;
	}
	bAssignment = pcFunction->mlliName == CPP_OPERATOR_NAME(CT_Assignment);
	if ((pcFunction->meKind == CPPFK_Function) && !bAssignment)
	{
		return false;
	}
	bOwnClass = (pcFunction->mapsParameters.NumElements() == 1) && TakesOwnClass(pcFunction->mapsParameters.GetPtr(0), pcFunction->mpcClass);
	if (!pcFunction->mpcClass || ((pcFunction->meKind == CPPFK_Constructor) && (pcFunction->mapsParameters.NumElements() != 0) && !bOwnClass) || (bAssignment && !bOwnClass))
	{
		return DefaultedError(pcDefinition);
	}
	for (i = 0; i < pcFunction->mapcDefaults.NumElements(); i++)
	{
		if (pcFunction->mapcDefaults.GetPtr(i))
		{
			return false;
		}
	}
	if ((pcFunction->mpcDeclarator != pcDefinition->mpcDeclarator) && !pcFunction->mpcTemplate && !pcFunction->mpcClass->mpcTemplate && IsDefaultedDeleted(pcFunction, pcDefinition))
	{
		//[dcl.fct.def.default] 5
		return mpcDiagnostics->ReportError(pcDefinition, "The function is defined = default after its class and would be deleted: a member or a base can't be made or destroyed by it");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the compiler writes for a default constructor or a
// destructor declared = default is deleted (CCPPBinder::
// HasPartNotMadeByDefault, DestroysParts).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::IsDefaultedDeleted(CCPPFunction* pcFunction, CCPPSyntax* pcNode)
{
	CCPPClass*	pcClass;

	pcClass = pcFunction->mpcClass;
	if (pcFunction->meKind == CPPFK_Destructor)
	{
		return !mpcUnit->GetBinder()->DestroysParts(pcClass, true);
	}
	return (pcFunction->meKind == CPPFK_Constructor) && (pcFunction->mapsParameters.NumElements() == 0) && !pcClass->mbUnion && mpcUnit->GetBinder()->HasPartNotMadeByDefault(pcClass, pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// A class's own operator=(...) = default, which the class doesn't declare:
// = does what it would (CCPPClasses::ClassMember), but the class keeps that
// it declares a copy or a move assignment (CCPPClass::HasMoveAssignment),
// which has the access it is declared with (CCPPBinder::ReachesCopier).
// It takes its own class, as one defined outside the class must
// (CheckDefaultedOrDeleted): an error (and false) if not.
// [dcl.fct.def.default] 1, [class.copy] 20
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckDefaultedAssignment(CCPPClass* pcClass, CCPPSyntaxFunctionDefinition* pcDefinition)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	SCPP65Type*					psParameter;

	pcSuffix = pcDefinition->mpcDeclarator->GetFunctionSuffix();
	if (!pcSuffix || (pcSuffix->macpParameters.NumElements() != 1))
	{
		return DefaultedError(pcDefinition);
	}
	pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(0);
	psParameter = mpcDeclarators->GetParameterType(pcParameter);
	if (!psParameter || !TakesOwnClass(psParameter, pcClass))
	{
		return DefaultedError(pcDefinition);
	}
	if (psParameter->IsRvalueReference())
	{
		pcClass->mpcDefaultedMoveAssignment = pcDefinition->mpcDeclarator;
	}
	else
	{
		pcClass->mpcDefaultedAssignment = pcDefinition->mpcDeclarator;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter of psParameter's type is of pcClass, or a reference
// to it: a copy or a move.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::TakesOwnClass(SCPP65Type* psParameter, CCPPClass* pcClass)
{
	psParameter = psParameter->WithoutReference();
	return psParameter->IsClass() && (psParameter->pcClass == pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The error of a function that can't be = default, at pcDefinition.  False.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::DefaultedError(CCPPSyntaxFunctionDefinition* pcDefinition)
{
	return mpcDiagnostics->ReportError(pcDefinition, "Only a constructor that takes nothing or its own class, a destructor or an operator= that takes its own class is = default");
}


//////////////////////////////////////////////////////////////////////////
//
// A constructor or a destructor the program writes destroys each base and
// member of its object, a constructor where a later one's throws: an error
// (and false) where one can't be (CCPPBinder::DestroysParts).  A delegating
// constructor leaves that to the other.  A virtual destructor frees its object
// too, where delete asks it to (CCPPBinder::DestructorFrees).
// [class.base.init] 10, [class.dtor] 8, 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckPartsDestroyed(CCPPFunction* pcFunction)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPClass*						pcClass;

	pcDefinition = pcFunction->mpcDefinition;
	pcClass = pcFunction->mpcClass;
	if (((pcFunction->meKind != CPPFK_Constructor) && (pcFunction->meKind != CPPFK_Destructor)) || !pcDefinition || !pcClass || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcDefinition))
	{
		return true;
	}
	if ((pcFunction->meKind == CPPFK_Destructor) && (pcFunction->mbVirtual || pcClass->FindOverridden(pcFunction)) && !mpcUnit->GetBinder()->DestructorFrees(pcClass))
	{
		return mpcDiagnostics->Error(pcDefinition->mpcDeclarator, "A virtual destructor uses its class's operator delete, which is deleted, two bases' or can't be reached");
	}
	if (Delegates(pcFunction) || mpcUnit->GetBinder()->DestroysParts(pcClass, false))
	{
		return true;
	}
	return mpcDiagnostics->Error(pcDefinition->mpcDeclarator, "A member or a base of the class can't be destroyed here: its destructor is deleted or can't be reached");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor delegates to another of its class, which its one
// member initialiser names.  [class.base.init] 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::Delegates(CCPPFunction* pcFunction)
{
	CArraySyntax*					papcInitialisers;
	CCPPSyntaxMemberInitializer*	pcMember;

	papcInitialisers = (pcFunction->meKind == CPPFK_Constructor) ? mpcUnit->GetPacks()->ExpandArguments(&pcFunction->mpcDefinition->macpMemberInitializers) : NULL;
	if (!papcInitialisers || (papcInitialisers->NumElements() != 1))
	{
		return false;
	}
	pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(0);
	if ((pcMember->GetKind() != CPPS_MemberInitializer) || (pcMember->mpcName->mpcSymbol && (pcMember->mpcName->mpcSymbol->meKind == CPPSK_Field)))
	{
		return false;
	}
	return mpcUnit->GetNames()->GetNameClass(pcMember->mpcName, pcMember) == pcFunction->mpcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an array member may be initialised by pcInitialiser: a list in
// braces, () or a string in parentheses.  Whether the array takes what the
// list has or the string is asked where it is made.  [dcl.init] 17
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::InitialisesArray(CCPPSyntax* pcInitialiser)
{
	CArraySyntax*	papcElements;

	if (!pcInitialiser || (pcInitialiser->GetKind() != CPPS_ParenthesisedInitializer))
	{
		return true;
	}
	papcElements = mpcUnit->GetPacks()->ListElements(pcInitialiser);
	return !papcElements || (papcElements->NumElements() == 0) || ((papcElements->NumElements() == 1) && mpcUnit->GetTypeChecker()->IsStringLiteral(papcElements->GetPtr(0)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor can make each base and each member of its class that
// its member initialisers don't name: by a default constructor it reaches,
// or a default member initialiser.  A virtual base, direct or not, is made by
// the complete object's constructor, and an abstract class makes none.  An
// error (and false) if not.  [class.base.init] 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::MakesUnnamed(CCPPClass* pcClass, CArraySyntax* papcInitialisers, CCPPSyntaxFunctionDefinition* pcDefinition)
{
	CCPPBinder*	pcBinder;
	SCPPField*	psField;
	SCPP65Type*	psType;
	size		i;
	bool		bMakes;

	pcBinder = mpcUnit->GetBinder();
	bMakes = true;
	for (i = 0; bMakes && (i < pcClass->macBases.NumElements()); i++)
	{
		bMakes = pcClass->macBases.Get(i)->bVirtual || NamesBase(papcInitialisers, pcClass->macBases.Get(i)->pcClass) || pcBinder->MakesPart(pcClass->macBases.Get(i)->pcClass, pcClass, true, pcDefinition);
	}
	for (i = 0; bMakes && !pcClass->IsAbstract() && (i < pcClass->macVirtualBases.NumElements()); i++)
	{
		bMakes = NamesBase(papcInitialisers, pcClass->macVirtualBases.Get(i)->pcClass) || pcBinder->MakesPart(pcClass->macVirtualBases.Get(i)->pcClass, pcClass, true, pcDefinition);
	}
	for (i = 0; bMakes && (i < pcClass->macFields.NumElements()); i++)
	{
		psField = pcClass->macFields.Get(i);
		psType = psField->psType->InnermostElement();
		if (psField->pcSymbol && !psField->pcInitialiser && psType->IsClass() && !NamesField(papcInitialisers, psField))
		{
			bMakes = pcBinder->MakesPart(psType->pcClass, pcClass, false, pcDefinition);
		}
	}
	return bMakes || mpcDiagnostics->Error(pcDefinition->mpcDeclarator, "The constructor gives nothing to a base or a member that can't be made without: name it in the member initialisers");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor's member initialisers name the class's field.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::NamesField(CArraySyntax* papcInitialisers, SCPPField* psField)
{
	CCPPSyntaxMemberInitializer*	pcMember;
	size							i;

	for (i = 0; i < papcInitialisers->NumElements(); i++)
	{
		pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(i);
		if ((pcMember->mpcName->mpcSymbol == psField->pcSymbol) || (mpcUnit->GetComponentName(pcMember->mpcName->GetLast()) == psField->lliName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a constructor's member initialisers name the class's base.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::NamesBase(CArraySyntax* papcInitialisers, CCPPClass* pcBase)
{
	CCPPSyntaxMemberInitializer*	pcMember;
	size							i;

	for (i = 0; i < papcInitialisers->NumElements(); i++)
	{
		pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(i);
		if (!(pcMember->mpcName->mpcSymbol && (pcMember->mpcName->mpcSymbol->meKind == CPPSK_Field)) && (mpcUnit->GetNames()->GetNameClass(pcMember->mpcName, pcMember) == pcBase))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A constructor's member initialisers: each names a member or a base of
// its class, once; a delegating one (naming the class) is the only one;
// and a reference member, or a const one of a type with no constructor of
// its own, that no default member initialiser gives a value is named; and
// so is a base or a member that can't be made by default (MakesUnnamed).
// [class.base.init] 2, 4, 6, 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunctionDeclarer::CheckMemberInitialisers(CCPPFunction* pcFunction)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CArraySyntax*					papcInitialisers;
	CCPPSyntaxMemberInitializer*	pcMember;
	CCPPSyntaxMemberInitializer*	pcOther;
	CCPPClass*						pcClass;
	CCPPClass*						pcNamed;
	CCPPClass*						pcOtherNamed;
	SCPPField*						psField;
	int64							lliName;
	size							i;
	size							j;
	int								iOffset;
	bool							bDelegating;

	pcDefinition = pcFunction->mpcDefinition;
	pcClass = pcFunction->mpcClass;
	if ((pcFunction->meKind != CPPFK_Constructor) || !pcDefinition || !pcClass || (pcDefinition->meBody != CPPFB_Body) || !mpcUnit->GetClasses()->CompleteClass(pcClass, pcDefinition))
	{
		return true;
	}
	papcInitialisers = mpcUnit->GetPacks()->ExpandArguments(&pcDefinition->macpMemberInitializers);
	if (!papcInitialisers)
	{
		return true;
	}

	bDelegating = false;
	for (i = 0; i < papcInitialisers->NumElements(); i++)
	{
		pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(i);
		if (pcMember->GetKind() != CPPS_MemberInitializer)
		{
			return true;
		}
		lliName = mpcUnit->GetComponentName(pcMember->mpcName->GetLast());
		pcNamed = (pcMember->mpcName->mpcSymbol && (pcMember->mpcName->mpcSymbol->meKind == CPPSK_Field)) ? NULL : mpcUnit->GetNames()->GetNameClass(pcMember->mpcName, pcMember);
		if (pcNamed == pcClass)
		{
			bDelegating = true;
			if (papcInitialisers->NumElements() != 1)
			{
				return mpcDiagnostics->Error(pcMember, "A constructor that names its own class in its member initialisers has no other");
			}
		}
		else if (!(pcNamed && mpcUnit->GetClasses()->IsDerived(pcClass, pcNamed, NULL)) && !pcClass->FindOwnField(lliName))
		{
			return mpcDiagnostics->Error(pcMember, "The member initialiser names no member or base of the class");
		}
		for (j = 0; j < i; j++)
		{
			pcOther = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(j);
			pcOtherNamed = (pcOther->mpcName->mpcSymbol && (pcOther->mpcName->mpcSymbol->meKind == CPPSK_Field)) ? NULL : mpcUnit->GetNames()->GetNameClass(pcOther->mpcName, pcOther);
			if (pcNamed ? (pcOtherNamed == pcNamed) : (!pcOtherNamed && (mpcUnit->GetComponentName(pcOther->mpcName->GetLast()) == lliName)))
			{
				return mpcDiagnostics->Error(pcMember, "The member or base is named twice in the member initialisers");
			}
			if (!pcNamed && !pcOtherNamed && pcClass->InOneUnion(mpcUnit->GetComponentName(pcOther->mpcName->GetLast()), lliName))
			{
				//[class.base.init] 8
				return mpcDiagnostics->Error(pcMember, "The member initialisers name two members of one union, which has one at a time");
			}
		}
		psField = pcNamed ? NULL : pcClass->FindField(lliName, &iOffset);
		if (psField && psField->psType->IsArray() && !InitialisesArray(pcMember->mpcInitializer))
		{
			return mpcDiagnostics->Error(pcMember, "An array member is given values in braces: in parentheses it takes none, or the string an array of characters is");
		}
		if (psField && !mpcUnit->GetExceptions()->CheckFieldExceptions(psField, pcMember->mpcInitializer, false))
		{
			//A member that is a pointer to a function declared noexcept, given one that isn't.  [except.spec] 5
			return false;
		}
	}
	if (bDelegating || pcClass->mbUnion)
	{
		return true;
	}

	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		if (psField->NeedsValue() && !NamesField(papcInitialisers, psField))
		{
			return mpcDiagnostics->Error(pcDefinition->mpcDeclarator, "The constructor leaves a reference or const member without a value: name it in the member initialisers");
		}
	}
	return MakesUnnamed(pcClass, papcInitialisers, pcDefinition);
}


//////////////////////////////////////////////////////////////////////////
//
// A call to a function whose declaration could not be generated: what
// declaring it said is said now (as if said here: in quiet code it only
// fails).
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunctionDeclarer::ReportFailed(int64 lliName)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	size					i;

	for (i = 0; i < masFailed.NumElements(); i++)
	{
		pcDeclarator = masFailed.Get(i)->pcDeclarator;
		if (pcDeclarator->GetName() && (mpcUnit->GetFunctionName(pcDeclarator->GetName()->GetLast()) == lliName))
		{
			mpcDiagnostics->Repeat(masFailed.Get(i)->pcErrors);
			return;
		}
	}
}

