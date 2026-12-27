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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "CTIdentifier.h"
#include "CppTokeniser.h"
#include "CPPSyntaxTree.h"
#include "CPPUnit.h"
#include "CPP65IRFrontEnd.h"
#include "CPPConstants.h"
#include "CPPExceptions.h"


//The children of an expression CCPPExceptions::MayThrow asks about.
class CCPPThrowFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPExceptions*	mpcExceptions;
	bool		mbThrows;

	void	Init(CCPPExceptions* pcExceptions) { mpcExceptions = pcExceptions; mbThrows = false; }
	void	Visit(CCPPSyntax* pcChild) override { mbThrows = mbThrows || mpcExceptions->MayThrow(pcChild); }
};


//////////////////////////////////////////////////////////////////////////
//
// A declaration's declarator: a variable's, a parameter's or a field's.
//
//////////////////////////////////////////////////////////////////////////
static CCPPSyntaxDeclarator* DeclaratorOfDeclaration(CCPPSyntax* pcDeclaration)
{
	if (!pcDeclaration)
	{
		return NULL;
	}
	switch (pcDeclaration->GetKind())
	{
	case CPPS_Declarator:
		return (CCPPSyntaxDeclarator*)pcDeclaration;
	case CPPS_InitDeclarator:
		return ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
	case CPPS_Parameter:
		return ((CCPPSyntaxParameter*)pcDeclaration)->mpcDeclarator;
	default:
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcBinder = pcUnit->GetBinder();
	mpcDeclarators = pcUnit->GetDeclarators();
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcTypes = pcUnit->GetTypes();
	mpcFolder = pcUnit->GetFolder();
	masThrownDestroyers.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::Kill(void)
{
	CCPPUnitData::KillRoutines(&masThrownDestroyers);
	masThrownDestroyers.Kill();
	mpcFolder = NULL;
	mpcTypes = NULL;
	mpcTokeniser = NULL;
	mpcDeclarators = NULL;
	mpcBinder = NULL;
	mpcDiagnostics = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What throw's operand makes can be thrown: not an object of an incomplete
// or abstract class, nor a pointer to an incomplete class.  [except.throw] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckThrown(CCPPSyntaxThrowExpression* pcThrow)
{
	SCPP65Type*	psType;

	psType = mpcUnit->GetTypeChecker()->TypeOf(pcThrow->mpcOperand);
	if (!psType)
	{
		return false;
	}
	psType = psType->WithoutReference()->Unqualified();
	if (psType->IsVoid())
	{
		return mpcDiagnostics->Error(pcThrow, "A throw's operand can't be void");
	}
	if (psType->IsClass())
	{
		if (!mpcUnit->GetClasses()->CompleteClass(psType->pcClass, pcThrow))
		{
			return false;
		}
		if (psType->pcClass->IsAbstract())
		{
			return mpcDiagnostics->Error(pcThrow, "An object of an abstract class can't be thrown");
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The body's labels and gotos, for CheckTryJumps; and each case label is
// checked here: it can't be in a try block or a handler that is inside its
// switch.  A lambda's body is its own function's.  [except] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CollectTryJumps(CCPPSyntax* pcNode, CCPPSyntax* pcBody, CArraySyntax* papcLabels, CArraySyntax* papcGotos)
{
	CCPPSyntax*	pcSwitch;
	size		i;
	bool		bResult;

	if (!pcNode || (pcNode->GetKind() == CPPS_LambdaExpression))
	{
		return true;
	}
	bResult = true;
	if (pcNode->GetKind() == CPPS_LabelStatement)
	{
		papcLabels->Add(pcNode);
	}
	else if (pcNode->GetKind() == CPPS_GotoStatement)
	{
		papcGotos->Add(pcNode);
	}
	else if (pcNode->GetKind() == CPPS_CaseStatement)
	{
		for (pcSwitch = pcNode->mpcParent; pcSwitch && (pcSwitch->GetKind() != CPPS_SwitchStatement) && (pcSwitch != pcBody); pcSwitch = pcSwitch->mpcParent)
		{
		}
		if (pcSwitch && (pcSwitch->GetKind() == CPPS_SwitchStatement) && TryRegionOf(pcNode, pcSwitch))
		{
			bResult = mpcDiagnostics->Error(pcNode, "A switch can't jump into a try block or a handler");
		}
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		bResult &= CollectTryJumps(pcNode->GetChild(i), pcBody, papcLabels, papcGotos);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// No goto or switch of the function's body jumps into a try block or a
// handler: a goto whose label is in one must be in it too.  [except] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckTryJumps(CCPPSyntax* pcBody)
{
	CArraySyntax	apcLabels;
	CArraySyntax	apcGotos;
	CCPPSyntax*		pcGoto;
	CCPPSyntax*		pcLabel;
	CCPPSyntax*		pcRegion;
	CCPPSyntax*		pcParent;
	CCPPToken*		pcGotoName;
	CCPPToken*		pcLabelName;
	size			i;
	size			j;
	bool			bResult;

	if (!mpcUnit->GetOptions()->mbExceptions || !pcBody)
	{
		return true;
	}
	apcLabels.Init();
	apcGotos.Init();
	bResult = CollectTryJumps(pcBody, pcBody, &apcLabels, &apcGotos);
	for (i = 0; i < apcGotos.NumElements(); i++)
	{
		pcGoto = apcGotos.GetPtr(i);
		pcGotoName = mpcTokeniser->Get(((CCPPSyntaxGotoStatement*)pcGoto)->miLabel);
		for (j = 0; j < apcLabels.NumElements(); j++)
		{
			pcLabel = apcLabels.GetPtr(j);
			pcLabelName = mpcTokeniser->Get(((CCPPSyntaxLabelStatement*)pcLabel)->miName);
			if (!pcGotoName || !pcLabelName || !pcGotoName->IsIdentifier() || !pcLabelName->IsIdentifier() ||
				(((CCTIdentifier*)pcGotoName)->miIdentifier != ((CCTIdentifier*)pcLabelName)->miIdentifier))
			{
				continue;
			}
			pcRegion = TryRegionOf(pcLabel, pcBody);
			for (pcParent = pcGoto; pcRegion && pcParent && (pcParent != pcRegion); pcParent = pcParent->mpcParent)
			{
			}
			if (pcRegion && !pcParent)
			{
				bResult = mpcDiagnostics->Error(pcGoto, "A goto can't jump into a try block or a handler");
			}
		}
	}
	apcGotos.Kill();
	apcLabels.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The exception specification a function's declarator is written with,
// NULL for none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxExceptionSpecification* CCPPExceptions::WrittenSpecification(CCPPSyntaxFunctionSuffix* pcSuffix)
{
	if (!pcSuffix || !pcSuffix->mpcExceptionSpecification || (pcSuffix->mpcExceptionSpecification->GetKind() != CPPS_ExceptionSpecification))
	{
		return NULL;
	}
	return (CCPPSyntaxExceptionSpecification*)pcSuffix->mpcExceptionSpecification;
}


//////////////////////////////////////////////////////////////////////////
//
// What an exception specification that is written allows: noexcept,
// noexcept(true) and throw() nothing, noexcept(false) and Microsoft's
// throw(...) anything, throw(A, B) those types.  [except.spec] 2 and 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::WrittenExceptions(CCPPSyntaxExceptionSpecification* pcSpecification, CCPPExceptionSpec* pcDest)
{
	CArrayCPPExpandedArguments	asTypes;
	SCPP65Type*					psType;
	int64						lliValue;
	size						i;

	pcDest->SetAnything();
	if (pcSpecification->mbNoexcept)
	{
		if (!pcSpecification->mpcCondition || (mpcFolder->Constant(pcSpecification->mpcCondition, &lliValue) && (lliValue != 0)))
		{
			pcDest->SetNothing();
		}
		return;
	}
	if (pcSpecification->mbAnything)
	{
		return;
	}
	//throw(T...) allows each type of the pack.  [except.spec] 17
	pcDest->SetNothing();
	pcDest->mbDynamic = true;
	asTypes.Init();
	mpcUnit->GetPacks()->ExpandTemplateArguments(&pcSpecification->macpTypes, &asTypes);
	for (i = 0; i < asTypes.NumElements(); i++)
	{
		psType = mpcUnit->GetPacks()->ExpandedArgumentType(asTypes.Get(i));
		if (psType)
		{
			pcDest->AddType(mpcUnit->GetFunctionDeclarer()->ParameterType(psType)->Unqualified());
		}
	}
	asTypes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a function's declarator that isn't a destructor's allows: anything
// if it is written with no exception specification.  [except.spec] 2, 12
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::SuffixExceptions(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPExceptionSpec* pcDest)
{
	CCPPSyntaxExceptionSpecification*	pcSpecification;

	pcSpecification = WrittenSpecification(pcSuffix);
	if (pcSpecification)
	{
		WrittenExceptions(pcSpecification, pcDest);
	}
	else
	{
		pcDest->SetAnything();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the exception specification a function is declared with allows.
// noexcept(e)'s e may name the function's parameters, as the return type
// written after them may: noexcept(noexcept(t.f())).
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::DeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntaxExceptionSpecification* pcSpecification, CCPPExceptionSpec* pcDest)
{
	if (!pcSpecification->mpcCondition)
	{
		WrittenExceptions(pcSpecification, pcDest);
		return;
	}
	mpcUnit->EnterFunction(pcFunction);
	mpcUnit->AddParameters(pcFunction, pcDeclarator);
	WrittenExceptions(pcSpecification, pcDest);
	if (pcSpecification->mbNoexcept && !pcFunction->mpcTemplate && !pcFunction->mpcBindings && !(pcFunction->mpcClass && (pcFunction->mpcClass->mpcTemplate || pcFunction->mpcClass->mpcEnclosing || pcFunction->mpcClass->mpcLocalFunction)))
	{
		//noexcept(e)'s e is a constant: one that is ill formed is an error where the function is declared.  An
		//instance's is worked out when it is needed, where what is wrong is only that it isn't noexcept.
		//[except.spec] 1, 13
		CheckCondition(pcSpecification->mpcCondition);
	}
	mpcUnit->LeaveFunction();
}


//////////////////////////////////////////////////////////////////////////
//
// noexcept(e)'s e: a constant, which may only be worked out as the
// function is declared (errors dropped), so what is wrong is deferred.
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::CheckCondition(CCPPSyntax* pcCondition)
{
	int64	lliValue;
	bool	bConstant;

	mpcFolder->DeferredConstant(pcCondition, "noexcept's expression must be a constant", &lliValue, &bConstant);
}


//////////////////////////////////////////////////////////////////////////
//
// A new function's exception specification, from its declarator.  One
// declared with none allows anything, but: an operator delete allows
// nothing ([except.spec] 15), and a destructor's is worked out from its
// class when it is asked for (ExceptionsOf).
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::SetDeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxExceptionSpecification*	pcSpecification;

	pcSpecification = WrittenSpecification(pcDeclarator->GetFunctionSuffix());
	if (pcSpecification && pcSpecification->mpcCondition && pcFunction->mpcClass && pcFunction->mpcClass->IsBeingMade() && (pcDeclarator == pcFunction->mpcDeclarator))
	{
		pcFunction->mbExceptionsWaiting = true;
		pcFunction->mbExceptionsWritten = true;
	}
	else if (pcSpecification)
	{
		DeclaredExceptions(pcFunction, pcDeclarator, pcSpecification, &pcFunction->mcExceptions);
		pcFunction->mbExceptionsWritten = true;
	}
	else if (CPPIsDeleteName(pcFunction->mlliName))
	{
		pcFunction->mcExceptions.SetNothing();
		pcFunction->mbExceptionsWritten = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The noexcept(e)s of a class that is now complete, which each e takes it
// to be: void f() noexcept(sizeof(A) == 2).  [class.mem] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::SetMemberExceptions(CCPPClass* pcClass)
{
	size	i;

	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		WaitingExceptions(pcClass->mapcMembers.GetPtr(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Works out the noexcept(e) of a member function that waits for its class
// to be complete, if it does.
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::WaitingExceptions(CCPPFunction* pcFunction)
{
	if (!pcFunction->mbExceptionsWaiting)
	{
		return;
	}
	pcFunction->mbExceptionsWaiting = false;
	mpcUnit->GetContext()->EnterBindings(pcFunction->mpcBindings ? pcFunction->mpcBindings : pcFunction->mpcClass->mpcBindings);
	DeclaredExceptions(pcFunction, pcFunction->mpcDeclarator, WrittenSpecification(pcFunction->mpcDeclarator->GetFunctionSuffix()), &pcFunction->mcExceptions);
	mpcUnit->GetContext()->LeaveBindings();
}


//////////////////////////////////////////////////////////////////////////
//
// A function declared again: its exception specification must be
// compatible with the one it has ([except.spec] 3).  A declaration
// without one has what the function would have with none written, which
// for a destructor is its class's parts' ([class.dtor] 3).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckRedeclaredExceptions(CCPPFunction* pcFunction, CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxExceptionSpecification*	pcSpecification;
	CCPPExceptionSpec					cDeclared;
	bool								bCompatible;

	if (pcDeclarator == pcFunction->mpcDeclarator)
	{
		return true;
	}
	pcSpecification = WrittenSpecification(pcDeclarator->GetFunctionSuffix());
	cDeclared.Init();
	if (pcSpecification)
	{
		DeclaredExceptions(pcFunction, pcDeclarator, pcSpecification, &cDeclared);
	}
	else if (CPPIsDeleteName(pcFunction->mlliName))
	{
		cDeclared.SetNothing();
	}
	else if ((pcFunction->meKind == CPPFK_Destructor) || pcFunction->mbImplicit)
	{
		if (!pcFunction->mbExceptionsWritten || !pcFunction->mpcClass || !pcFunction->mpcClass->IsComplete())
		{
			cDeclared.Kill();
			return true;
		}
		cDeclared.SetNothing();
		ImplicitExceptions(pcFunction, &cDeclared);
	}
	bCompatible = cDeclared.IsCompatible(ExceptionsOf(pcFunction));
	cDeclared.Kill();
	if (!bCompatible)
	{
		//Declarations are made quietly (one that fails is only an error if it is used); this one is wrong where it is.
		mpcDiagnostics->BeginLoud();
		mpcDiagnostics->Error(pcDeclarator, "The function is declared again with a different exception specification");
		mpcDiagnostics->EndLoud();
	}
	return bCompatible;
}


//////////////////////////////////////////////////////////////////////////
//
// What a function may throw.  One declared with a specification has that.
// A destructor declared without one, and a function the compiler writes,
// allow what the functions they call allow ([except.spec] 14): it is
// worked out here, once the class is complete.
//
//////////////////////////////////////////////////////////////////////////
CCPPExceptionSpec* CCPPExceptions::ExceptionsOf(CCPPFunction* pcFunction)
{
	WaitingExceptions(pcFunction);
	if (pcFunction->mbExceptionsWritten || pcFunction->mbExceptionsKnown)
	{
		return &pcFunction->mcExceptions;
	}
	pcFunction->mbExceptionsKnown = true;
	if (!pcFunction->mpcClass || ((pcFunction->meKind != CPPFK_Destructor) && !pcFunction->mbImplicit))
	{
		return &pcFunction->mcExceptions;
	}
	pcFunction->mcExceptions.SetNothing();
	ImplicitExceptions(pcFunction, &pcFunction->mcExceptions);
	pcFunction->mbExceptionsKnown = pcFunction->mpcClass->IsComplete();
	return &pcFunction->mcExceptions;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::IsNoexcept(CCPPFunction* pcFunction)
{
	return ExceptionsOf(pcFunction)->IsNonThrowing();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds to pcDest what a function with no specification written allows
// because of what it does to its class's bases and fields: a destructor
// destroys them, a default constructor makes them, a copy or move
// constructor or operator= copies or moves them, and an inherited
// constructor calls the base's and makes the rest.  [except.spec] 14
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::ImplicitExceptions(CCPPFunction* pcFunction, CCPPExceptionSpec* pcDest)
{
	CCPPClass*			pcClass;
	SCPP65Type*			psParameter;
	ECPPSpecialMember	eMember;
	bool				bCopier;
	bool				bMove;

	pcClass = pcFunction->mpcClass;
	psParameter = (pcFunction->mapsParameters.NumElements() > 0) ? pcFunction->mapsParameters.GetPtr(0) : NULL;
	bCopier = psParameter && psParameter->IsReference() && psParameter->psBase->IsClass() && (psParameter->psBase->pcClass == pcClass);
	bMove = bCopier && psParameter->bRvalue;
	if (pcFunction->meKind == CPPFK_Destructor)
	{
		eMember = CPPSM_Destroy;
	}
	else if (pcFunction->meKind == CPPFK_Constructor)
	{
		eMember = bCopier ? (bMove ? CPPSM_Move : CPPSM_Copy) : CPPSM_DefaultConstruct;
		if (pcFunction->mpcInherited)
		{
			pcDest->Add(ExceptionsOf(pcFunction->mpcInherited));
		}
	}
	else if (bCopier && (pcFunction->mlliName == CPP_OPERATOR_NAME(CT_Assignment)))
	{
		eMember = bMove ? CPPSM_MoveAssign : CPPSM_Assign;
	}
	else if (pcFunction->mbDeleting)
	{
		//A deleting destructor lets out what the destructor it calls does.
		pcDest->Add(ExceptionsOf(pcClass->mpcDestructor));
		return;
	}
	else
	{
		//A closure's conversion to a pointer to a function, which does nothing that throws.
		return;
	}
	PartsExceptions(pcClass, eMember, pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds to pcDest what doing eMember to each base and field of the class
// allows, and for making an object what its fields' default member
// initialisers do.  What is copied is const where the class's copy takes a
// const object.
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::PartsExceptions(CCPPClass* pcClass, ECPPSpecialMember eMember, CCPPExceptionSpec* pcDest)
{
	SCPPField*	psField;
	SCPP65Type*	psType;
	bool		bConst;
	size		i;

	bConst = ((eMember == CPPSM_Copy) || (eMember == CPPSM_Assign)) && mpcBinder->CopiesFromConst(pcClass, eMember == CPPSM_Assign);
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psType = pcClass->macBases.Get(i)->pcClass->mpsType;
		ClassExceptions(psType, mpcUnit->GetTypes()->Qualified(psType, bConst, false), eMember, pcDest);
	}
	for (i = 0; i < pcClass->macVirtualBases.NumElements(); i++)
	{
		psType = pcClass->macVirtualBases.Get(i)->pcClass->mpsType;
		ClassExceptions(psType, mpcUnit->GetTypes()->Qualified(psType, bConst, false), eMember, pcDest);
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		psType = psField->psType->InnermostElement();
		if (psType->IsClass() && (psType->pcClass != pcClass))
		{
			ClassExceptions(psType, mpcBinder->FieldSource(pcClass, i, bConst), eMember, pcDest);
		}
		if ((eMember == CPPSM_DefaultConstruct) && psField->pcInitialiser && MayThrow(psField->pcInitialiser))
		{
			pcDest->SetAnything();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds to pcDest what doing eMember to psObject, an object, allows (copying
// it from psSource, of its class, each const and volatile as it is): what
// the function the class has for it allows, and when it has none (the
// compiler copies, makes or destroys the object part by part where it is
// needed) what its parts' do.
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::ClassExceptions(SCPP65Type* psObject, SCPP65Type* psSource, ECPPSpecialMember eMember, CCPPExceptionSpec* pcDest)
{
	CCPPClass*		pcClass;
	CCPPFunction*	pcFunction;
	CCPPFunction*	pcMember;
	size			i;

	pcClass = psObject->pcClass;
	pcFunction = NULL;
	switch (eMember)
	{
	case CPPSM_Destroy:
		if (pcClass->mpcDestructor)
		{
			pcDest->Add(ExceptionsOf(pcClass->mpcDestructor));
		}
		return;
	case CPPSM_DefaultConstruct:
		for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
		{
			pcMember = pcClass->mapcMembers.GetPtr(i);
			if ((pcMember->meKind == CPPFK_Constructor) && !pcMember->mbDeleted && !pcMember->mpcInherited && (pcMember->RequiredParameters() == 0))
			{
				pcFunction = pcMember;
				break;
			}
		}
		break;
	case CPPSM_Copy:
	case CPPSM_Move:
		pcFunction = mpcBinder->PartCopier(psSource, eMember == CPPSM_Move);
		break;
	default:
		pcFunction = mpcBinder->PartAssigner(psSource, psObject, eMember == CPPSM_MoveAssign);
		if (pcFunction && pcFunction->mapsParameters.GetPtr(0)->IsClass())
		{
			//A copy assignment taking its object by value: the copy made for its parameter too.
			ClassExceptions(psObject, psSource, (eMember == CPPSM_MoveAssign) ? CPPSM_Move : CPPSM_Copy, pcDest);
		}
		break;
	}
	if (pcFunction)
	{
		pcDest->Add(ExceptionsOf(pcFunction));
	}
	else
	{
		if ((eMember == CPPSM_MoveAssign) && (psSource->bConst || !mpcBinder->MovesParts(pcClass, true)))
		{
			//A const object, and one of a class with no move assignment, is copied.  [class.copy] 20
			eMember = CPPSM_Assign;
		}
		if ((eMember == CPPSM_Move) && (psSource->bConst || !mpcBinder->MovesParts(pcClass, false)))
		{
			//A const object, and one of a class with no move constructor, is copied.  [class.copy] 9
			eMember = CPPSM_Copy;
		}
		PartsExceptions(pcClass, eMember, pcDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether doing eMember to an object of psSource's class may throw:
// copying or moving it from psSource, const and volatile as it is.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ClassMayThrow(SCPP65Type* psSource, ECPPSpecialMember eMember)
{
	CCPPExceptionSpec	cExceptions;
	bool				bThrows;

	cExceptions.Init();
	cExceptions.SetNothing();
	ClassExceptions(psSource->pcClass->mpsType, psSource, eMember, &cExceptions);
	bThrows = !cExceptions.IsNonThrowing();
	cExceptions.Kill();
	return bThrows;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcTighter allows only what pcLooser allows: what an overriding
// function's must do against the function's it overrides, and a function's
// against the pointer's it is assigned to.  A class is allowed where a
// base of it is.  [except.spec] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::AllowsOnlyWhat(CCPPExceptionSpec* pcTighter, CCPPExceptionSpec* pcLooser)
{
	SCPP65Type*	psType;
	SCPP65Type*	psAllowed;
	size		i;
	size		j;
	int			iOffset;
	bool		bAllowed;

	if (pcLooser->IsAnything() || pcTighter->IsNonThrowing())
	{
		return true;
	}
	if (pcTighter->IsAnything())
	{
		return false;
	}
	for (i = 0; i < pcTighter->mapsTypes.NumElements(); i++)
	{
		psType = pcTighter->mapsTypes.GetPtr(i);
		bAllowed = pcLooser->HasType(psType);
		for (j = 0; !bAllowed && (j < pcLooser->mapsTypes.NumElements()); j++)
		{
			psAllowed = pcLooser->mapsTypes.GetPtr(j);
			if (psType->IsPointer() && psAllowed->IsPointer() && !psType->IsMemberPointer() && !psAllowed->IsMemberPointer())
			{
				psType = psType->psBase->Unqualified();
				psAllowed = psAllowed->psBase->Unqualified();
			}
			bAllowed = psType->IsClass() && psAllowed->IsClass() && mpcUnit->GetClasses()->IsDerived(psType->pcClass, psAllowed->pcClass, &iOffset);
			psType = pcTighter->mapsTypes.GetPtr(i);
		}
		if (!bAllowed)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a call through pcCallee may throw, when pcCallee names a pointer
// or a reference to a function (p, *p, object.p, object->p): what its
// declarator says, anything if it says nothing.  False if pcCallee isn't
// such a name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::PointerExceptions(CCPPSyntax* pcCallee, CCPPExceptionSpec* pcDest)
{
	CCPPSyntaxExceptionSpecification*	pcSpecification;
	CCPPSyntaxDeclarator*				pcDeclarator;
	CCPPSymbol*							pcSymbol;

	pcCallee = CPPSkipParentheses(pcCallee);
	while (pcCallee && (pcCallee->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcCallee)->meOperator == CT_Multiply))
	{
		pcCallee = CPPSkipParentheses(((CCPPSyntaxUnaryExpression*)pcCallee)->mpcOperand);
	}
	pcSymbol = NULL;
	if (pcCallee && (pcCallee->GetKind() == CPPS_IdExpression))
	{
		pcSymbol = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName->mpcSymbol;
	}
	else if (pcCallee && (pcCallee->GetKind() == CPPS_MemberExpression) && ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName)
	{
		pcSymbol = ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName->mpcSymbol;
	}
	pcDeclarator = pcSymbol ? DeclaratorOfDeclaration(pcSymbol->mpcDeclaration) : NULL;
	if (!pcDeclarator)
	{
		return false;
	}
	pcDest->SetAnything();
	pcSpecification = WrittenSpecification(PointedFunctionSuffix(pcDeclarator));
	if (pcSpecification)
	{
		WrittenExceptions(pcSpecification, pcDest);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// void (*p)() noexcept = f;  A pointer to a function declared with an
// exception specification is given only a function, or a pointer, that
// allows no more than it does.  [except.spec] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckPointerExceptions(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPSyntaxFunctionSuffix*		pcPointed;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	SCPP65Type*						psType;

	pcPointed = PointedFunctionSuffix(pcInit->mpcDeclarator);
	if (!WrittenSpecification(pcPointed) || !pcInit->mpcInitializer || !pcInit->mpcParent || (pcInit->mpcParent->GetKind() != CPPS_SimpleDeclaration))
	{
		return true;
	}
	pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	mpcDiagnostics->BeginSilent();
	psType = mpcDeclarators->GetType(pcDeclaration->mpcSpecifiers, pcInit->mpcDeclarator, pcInit, pcInit->mpcInitializer);
	mpcDiagnostics->EndSilent();
	return CheckGivenExceptions(pcPointed, psType, pcInit->mpcInitializer, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A member that is a pointer or reference to a function declared with an
// exception specification and the value its initialiser gives it, a
// constructor's member initialiser or the member's own default one: as
// CheckPointerExceptions.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckFieldExceptions(SCPPField* psField, CCPPSyntax* pcInitialiser, bool bLoud)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = psField->pcSymbol ? DeclaratorOfDeclaration(psField->pcSymbol->mpcDeclaration) : NULL;
	if (!pcDeclarator)
	{
		return true;
	}
	return CheckGivenExceptions(PointedFunctionSuffix(pcDeclarator), psField->psType, pcInitialiser, bLoud);
}


//////////////////////////////////////////////////////////////////////////
//
// p = f;  As CheckPointerExceptions, for a pointer to a function that is
// assigned to.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckAssignedExceptions(CCPPSyntaxBinaryExpression* pcAssignment)
{
	CCPPExceptionSpec	cPointer;
	SCPP65Type*			psType;
	bool				bAllowed;

	cPointer.Init();
	bAllowed = true;
	mpcDiagnostics->BeginSilent();
	if (PointerExceptions(pcAssignment->mpcLeft, &cPointer) && !cPointer.IsAnything())
	{
		psType = mpcUnit->GetTypeChecker()->TypeOf(pcAssignment->mpcLeft);
		bAllowed = !psType || ValueAllowsOnly(pcAssignment->mpcRight, psType, &cPointer);
	}
	mpcDiagnostics->EndSilent();
	cPointer.Kill();
	if (!bAllowed)
	{
		return mpcDiagnostics->Error(pcAssignment, "The pointer is declared to allow fewer exceptions than the function it is given");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A value given to a pointer or a reference to a function, or a pointer
// to a member function, of psType, whose declarator's function suffix is
// pcPointed: if that has an exception specification, the value allows no
// more than it does.  An error at the value (and false) if not, said
// aloud for bLoud, where the IR front end asks, which works quietly.  The
// value is an expression or an initialiser of one, (f) or {f}.  It is for
// every initialisation: an argument for a parameter, a returned value.
// [except.spec] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckGivenExceptions(CCPPSyntaxFunctionSuffix* pcPointed, SCPP65Type* psType, CCPPSyntax* pcValue, bool bLoud)
{
	CCPPSyntaxExceptionSpecification*	pcSpecification;
	CCPPExceptionSpec					cPointer;
	bool								bAllowed;

	pcSpecification = WrittenSpecification(pcPointed);
	pcValue = pcValue ? mpcUnit->GetPacks()->OnlyElement(pcValue) : NULL;
	if (!pcSpecification || !psType || !pcValue)
	{
		return true;
	}
	cPointer.Init();
	WrittenExceptions(pcSpecification, &cPointer);
	mpcDiagnostics->BeginSilent();
	bAllowed = ValueAllowsOnly(pcValue, psType, &cPointer);
	mpcDiagnostics->EndSilent();
	cPointer.Kill();
	if (!bAllowed)
	{
		if (bLoud)
		{
			return mpcDiagnostics->ReportOnce(pcValue, "The pointer is declared to allow fewer exceptions than the function it is given");
		}
		return mpcDiagnostics->Error(pcValue, "The pointer is declared to allow fewer exceptions than the function it is given");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// F(f): each argument given to a parameter that is a pointer or reference
// to a function declared with an exception specification, as
// CheckGivenExceptions; a parameter given none is given its default
// argument, so that is looked at where a call uses it.  The parameters are
// read where the function is declared; a function whose declaration's
// parameters aren't its own one for one (a template's instance of a pack)
// isn't looked at.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckArgumentExceptions(CCPPFunction* pcFunction, CArraySyntax* papcArguments)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPSyntax*					pcValue;
	size						uiArguments;
	size						i;
	bool						bResult;

	if (!pcFunction->mpcDeclarator)
	{
		return true;
	}
	pcSuffix = pcFunction->mpcDeclarator->GetFunctionSuffix();
	if (!pcSuffix || (pcSuffix->macpParameters.NumElements() != pcFunction->mapsParameters.NumElements()))
	{
		return true;
	}
	uiArguments = papcArguments ? papcArguments->NumElements() : 0;
	bResult = true;
	for (i = 0; i < pcSuffix->macpParameters.NumElements(); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		pcValue = (i < uiArguments) ? papcArguments->GetPtr(i) : ((i < pcFunction->mapcDefaults.NumElements()) ? pcFunction->mapcDefaults.GetPtr(i) : NULL);
		if ((pcParameter->GetKind() == CPPS_Parameter) && pcParameter->mpcDeclarator && pcValue)
		{
			bResult &= CheckGivenExceptions(PointedFunctionSuffix(pcParameter->mpcDeclarator), pcFunction->mapsParameters.GetPtr(i), pcValue, false);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// return f; in a function that returns a pointer or reference to a
// function declared with an exception specification, void (*Give())()
// noexcept: as CheckGivenExceptions.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CheckReturnedExceptions(CCPPFunction* pcFunction, CCPPSyntaxReturnStatement* pcReturn)
{
	if (!pcFunction->mpcDeclarator || !pcReturn->mpcValue || !pcFunction->mpsReturn)
	{
		return true;
	}
	return CheckGivenExceptions(ReturnedFunctionSuffix(pcFunction->mpcDeclarator), pcFunction->mpsReturn, pcReturn->mpcValue, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a value given to a pointer (or a reference) to a function, or a
// pointer to a member function, of the type psPointer allows only the
// exceptions pcPointer does: the function it names, or the pointer it
// names.  True for any other value.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ValueAllowsOnly(CCPPSyntax* pcValue, SCPP65Type* psPointer, CCPPExceptionSpec* pcPointer)
{
	CCPPSyntaxIdExpression*	pcName;
	CCPPSyntax*				pcNamed;
	CCPPFunction*			pcFunction;
	CCPPClass*				pcClass;
	CCPPClass*				pcFoundClass;
	CCPPExceptionSpec		cValue;
	int64					lliName;
	bool					bOverloaded;
	bool					bAllowed;

	if (psPointer->IsReference())
	{
		psPointer = mpcTypes->Pointer(psPointer->psBase);
	}
	pcNamed = mpcBinder->FunctionNameFor(pcValue, psPointer);
	if (pcNamed)
	{
		pcFunction = mpcBinder->FindAddressedFunction(pcNamed->GetWrittenName(), mpcUnit->GetFunctionName(pcNamed->GetWrittenName()), psPointer->psBase, pcNamed, &bOverloaded);
		return !pcFunction || AllowsOnlyWhat(ExceptionsOf(pcFunction), pcPointer);
	}
	pcName = mpcBinder->MemberFunctionNameFor(pcValue, psPointer);
	if (pcName)
	{
		//&Class::F for a pointer to a member function.
		pcClass = mpcUnit->GetNames()->NameQualifierClass(pcName->mpcName, pcName);
		lliName = mpcUnit->GetFunctionName(pcName->mpcName->GetLast());
		pcFunction = (pcClass && (lliName != -1) && mpcUnit->GetClasses()->CompleteClass(pcClass, pcName)) ? mpcBinder->FindMemberFunction(pcClass, pcName, psPointer->psBase, &pcFoundClass, &bOverloaded) : NULL;
		return !pcFunction || AllowsOnlyWhat(ExceptionsOf(pcFunction), pcPointer);
	}
	cValue.Init();
	bAllowed = !PointerExceptions(pcValue, &cValue) || AllowsOnlyWhat(&cValue, pcPointer);
	cValue.Kill();
	return bAllowed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether making an object of the class from a list of arguments (NULL
// for none), and destroying it when it is a temporary, may throw: the
// constructor chosen and giving its parameters their arguments (a
// conversion function making one, ArgumentMayThrow), or with one argument
// that is an object of the class its copy (its move for an rvalue), and
// the destructor.  [except.spec] 13
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ConstructionMayThrow(CCPPClass* pcClass, CArraySyntax* papcArguments, CCPPSyntax* pcNode, bool bTemporary)
{
	CCPPBoundConstruction	cBound;
	CArraySyntax			apcNone;
	SCPP65Type*				psArgument;
	bool					bThrows;
	size					i;

	if (bTemporary && ClassMayThrow(pcClass->mpsType, CPPSM_Destroy))
	{
		return true;
	}
	if (papcArguments && (papcArguments->NumElements() == 1))
	{
		psArgument = mpcUnit->GetTypeChecker()->TypeOf(papcArguments->GetPtr(0));
		psArgument = psArgument ? psArgument->WithoutReference() : NULL;
		if (psArgument && psArgument->IsClass() && (psArgument->pcClass == pcClass))
		{
			return ClassMayThrow(psArgument, mpcUnit->GetTypeChecker()->IsRvalue(papcArguments->GetPtr(0)) ? CPPSM_Move : CPPSM_Copy);
		}
	}
	apcNone.Init();
	bThrows = true;
	if (mpcBinder->BindConstruction(pcClass, papcArguments ? papcArguments : &apcNone, pcNode, &cBound, false))
	{
		bThrows = (cBound.meHow == CPPBO_Failed) || ((cBound.meHow == CPPBO_Constructor) && (!cBound.mpcConstructor || !IsNoexcept(cBound.mpcConstructor)));
		for (i = 0; !bThrows && (cBound.meHow == CPPBO_Constructor) && papcArguments && (i < papcArguments->NumElements()) && (i < cBound.mpcConstructor->mapsParameters.NumElements()); i++)
		{
			bThrows = ArgumentMayThrow(papcArguments->GetPtr(i), cBound.mpcConstructor->mapsParameters.GetPtr(i));
		}
	}
	apcNone.Kill();
	return bThrows;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether assigning pcSource to an object of pcClass by the compiler's own
// operator= (the class declares none; = default declares none) may throw,
// as the IR front end assigns it (CCPP65IRFrontEnd::AssignedObject): the
// copy or move assignment of each part ([except.spec] 14), the move for an
// rvalue that isn't const; for an object of another class its conversion
// to the parameter as an argument's (CCPPBinder::AssignedReference); for a
// list or a value a constructor takes, the temporary made, moved from and
// destroyed.  [over.match.oper] 3, [class.copy] 18
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ImplicitAssignmentMayThrow(CCPPClass* pcClass, CCPPSyntax* pcSource)
{
	SCPP65Type*		psReference;
	SCPP65Type*		psSource;
	CArraySyntax	apcArgument;
	CCPPSyntax*		pcList;
	bool			bThrows;

	psReference = mpcBinder->AssignedReference(pcClass, pcSource);
	if (psReference)
	{
		return ArgumentMayThrow(pcSource, psReference) || ClassMayThrow(psReference->psBase, psReference->bRvalue ? CPPSM_MoveAssign : CPPSM_Assign);
	}
	pcList = CPPSkipParentheses(pcSource);
	if (pcList->GetKind() == CPPS_InitializerList)
	{
		return ConstructionMayThrow(pcClass, mpcUnit->GetPacks()->ListElements(pcList), pcSource, true) || ClassMayThrow(pcClass->mpsType, CPPSM_MoveAssign);
	}
	if (!mpcUnit->GetTypeChecker()->IsObject(pcSource) && mpcBinder->ConvertsByConstructor(pcClass, pcSource))
	{
		apcArgument.Init();
		apcArgument.Add(pcSource);
		bThrows = ConstructionMayThrow(pcClass, &apcArgument, pcSource, true) || ClassMayThrow(pcClass->mpsType, CPPSM_MoveAssign);
		apcArgument.Kill();
		return bThrows;
	}
	psSource = mpcUnit->GetTypeChecker()->TypeOf(pcSource);
	psSource = psSource ? psSource->WithoutReference() : NULL;
	psSource = mpcUnit->GetTypes()->Qualified(pcClass->mpsType, psSource && psSource->bConst, psSource && psSource->bVolatile);
	return ClassMayThrow(psSource, mpcUnit->GetTypeChecker()->IsRvalue(pcSource) ? CPPSM_MoveAssign : CPPSM_Assign);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a built-in operator's operand may throw for what it is
// converted to: an object by the conversion function to the type the
// operator takes (eWanted) that the type checker and the IR front end
// convert it by (CCPPBinder::ContextualType).  [over.match.oper] 7,
// [over.built]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::OperandMayThrow(CCPPSyntax* pcOperand, ECPPContextualTypes eWanted)
{
	CCPPBoundConversion	cConversion;
	SCPP65Type*			psType;

	if (!mpcUnit->GetTypeChecker()->IsObject(pcOperand))
	{
		return false;
	}
	psType = mpcBinder->ContextualType(pcOperand, eWanted);
	if (!psType)
	{
		return false;
	}
	mpcBinder->BindConversion(pcOperand, psType, false, &cConversion);
	return (cConversion.meHow == CPPBV_Function) && (!cConversion.mpcFunction || !IsNoexcept(cConversion.mpcFunction));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operator function's call may throw (CCPPBinder::BindOperator
// or BindOwnOperator bound it): the function, and its operands given its
// parameters as a call's arguments are (ArgumentMayThrow): a member's the
// right operand, the left being its object, one that is no class's both.
// A postfix ++'s int has no operand.  [over.match.oper] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::OperatorCallMayThrow(CCPPBoundCall* pcBound)
{
	CCPPSyntax*	apcOperands[2];
	size		uiFirst;
	size		i;

	if (pcBound->meHow == CPPBC_ImplicitAssignment)
	{
		return ImplicitAssignmentMayThrow(pcBound->mpcQualifier, pcBound->GetAssigned());
	}
	if (!pcBound->mpcFunction || !IsNoexcept(pcBound->mpcFunction))
	{
		return true;
	}
	apcOperands[0] = pcBound->mpcLeft;
	apcOperands[1] = pcBound->mpcRight;
	uiFirst = (pcBound->meHow == CPPBC_Member) ? 1 : 0;
	for (i = uiFirst; i < 2; i++)
	{
		if (apcOperands[i] && ((i - uiFirst) < pcBound->mpcFunction->mapsParameters.NumElements()) && ArgumentMayThrow(apcOperands[i], pcBound->mpcFunction->mapsParameters.GetPtr(i - uiFirst)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a condition (of !, && and ||, and ?:) may throw for what it is
// converted to: an object by its conversion function to bool, an explicit
// one too.  [conv] 4, [expr.unary.op] 9, [expr.log.and] 1, [expr.cond] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ConditionMayThrow(CCPPSyntax* pcCondition)
{
	CCPPBoundConversion	cConversion;

	if (!mpcUnit->GetTypeChecker()->IsObject(pcCondition))
	{
		return false;
	}
	mpcBinder->BindConversion(pcCondition, &mpcUnit->GetTypes()->msBool, true, &cConversion);
	return (cConversion.meHow == CPPBV_Function) && (!cConversion.mpcFunction || !IsNoexcept(cConversion.mpcFunction));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether c ? x : y may throw for what it converts: c to bool, and x or y,
// an object of another type than the result's, to that type, as an
// argument is (ArgumentMayThrow).  [expr.cond] 3, 6
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ConditionalMayThrow(CCPPSyntaxConditionalExpression* pcConditional)
{
	SCPP65Type*	psResult;
	SCPP65Type*	psBranch;
	CCPPSyntax*	apcBranches[2];
	int			i;

	if (ConditionMayThrow(pcConditional->mpcCondition))
	{
		return true;
	}
	psResult = mpcUnit->GetTypeChecker()->TypeOf(pcConditional);
	psResult = psResult ? psResult->WithoutReference()->Unqualified() : NULL;
	if (!psResult || psResult->IsVoid())
	{
		return false;
	}
	apcBranches[0] = pcConditional->mpcTrue;
	apcBranches[1] = pcConditional->mpcFalse;
	for (i = 0; i < 2; i++)
	{
		psBranch = mpcUnit->GetTypeChecker()->IsObject(apcBranches[i]) ? mpcUnit->GetTypeChecker()->TypeOf(apcBranches[i]) : NULL;
		psBranch = psBranch ? psBranch->WithoutReference()->Unqualified() : NULL;
		if (psBranch && !psBranch->Equals(psResult) && ArgumentMayThrow(apcBranches[i], psResult))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a built-in unary operator (no operator function takes its
// operand) may throw converting an object for an operand: !'s to bool, *'s
// to a pointer, and +, - and ~'s to a number.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::BuiltinUnaryMayThrow(CCPPSyntaxUnaryExpression* pcUnary)
{
	switch (pcUnary->meOperator)
	{
	case CT_LogicalNot:
		return ConditionMayThrow(pcUnary->mpcOperand);
	case CT_Multiply:
		return OperandMayThrow(pcUnary->mpcOperand, CPPXT_Pointer);
	case CT_Add:
	case CT_Subtract:
	case CT_BitwiseNot:
		return OperandMayThrow(pcUnary->mpcOperand, CPPUnaryOperandTypes(pcUnary->meOperator));
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a built-in binary operator (no operator function takes its
// operands) may throw converting an object for an operand: && and ||'s to
// bool, a scalar's = the right to the left's type, op= the right as op
// takes it, and the rest both as the operator takes them.  [expr.ass] 3, 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::BuiltinBinaryMayThrow(CCPPSyntaxBinaryExpression* pcBinary)
{
	SCPP65Type*	psLeft;
	ECppTokens	eOperation;

	switch (pcBinary->meOperator)
	{
	case CT_LogicalAnd:
	case CT_LogicalOr:
		return ConditionMayThrow(pcBinary->mpcLeft) || ConditionMayThrow(pcBinary->mpcRight);
	case CT_Comma:
		return false;
	case CT_Assignment:
		psLeft = mpcUnit->GetTypeChecker()->TypeOf(pcBinary->mpcLeft);
		psLeft = psLeft ? psLeft->WithoutReference() : NULL;
		return psLeft && !psLeft->IsClass() && ArgumentMayThrow(pcBinary->mpcRight, psLeft->Unqualified());
	default:
		break;
	}
	eOperation = CPPCompoundOperation(pcBinary->meOperator);
	if (eOperation != pcBinary->meOperator)
	{
		return OperandMayThrow(pcBinary->mpcRight, CPPBinaryOperandTypes(eOperation));
	}
	return OperandMayThrow(pcBinary->mpcLeft, CPPBinaryOperandTypes(pcBinary->meOperator)) || OperandMayThrow(pcBinary->mpcRight, CPPBinaryOperandTypes(pcBinary->meOperator));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a cast of pcOperand to psType may throw for what it converts:
// static_cast<T>(e), (T)e and T(e) make a T as T t(e) does, a temporary of
// a class by its constructor (ConstructionMayThrow, which asks a
// conversion function making its argument), a value by e's conversion
// function, an explicit one too, a reference as an argument is bound.  A
// cast that converts nothing throws nothing.  [expr.static.cast] 4,
// [expr.cast] 4, [expr.type.conv] 1, [class.conv.fct] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CastMayThrow(SCPP65Type* psType, CCPPSyntax* pcOperand, CCPPSyntax* pcNode)
{
	CCPPBoundConversion	cConversion;
	CArraySyntax		apcOperand;
	SCPP65Type*			psFrom;
	bool				bThrows;

	if (!psType || !pcOperand || psType->IsVoid())
	{
		return false;
	}
	if (psType->IsClass())
	{
		apcOperand.Init();
		apcOperand.Add(pcOperand);
		bThrows = ConstructionMayThrow(psType->pcClass, &apcOperand, pcNode, true);
		apcOperand.Kill();
		return bThrows;
	}
	if (psType->IsReference())
	{
		return ArgumentMayThrow(pcOperand, psType);
	}
	psFrom = mpcUnit->GetTypeChecker()->TypeOf(pcOperand);
	psFrom = psFrom ? psFrom->WithoutReference() : NULL;
	if (!psFrom || !psFrom->IsClass())
	{
		return false;
	}
	mpcBinder->BindConversion(pcOperand, psType, true, &cConversion);
	return (cConversion.meHow == CPPBV_Function) && (!cConversion.mpcFunction || !IsNoexcept(cConversion.mpcFunction));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether giving a parameter its argument may throw: an object of a class
// made from the argument by a constructor (and destroyed afterwards, a
// temporary), an object copied to be passed by value, or an object
// converted by its conversion function: to a class, the one copy
// initialisation chooses (CCPPBinder::ConversionToClass), whose result the
// reference refers to, or which is made where the temporary or the
// parameter is (destroyed after), or copied there from what a reference it
// returns refers to.  [dcl.init.ref] 5, [over.match.copy]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::ArgumentMayThrow(CCPPSyntax* pcArgument, SCPP65Type* psParameter)
{
	CCPPBoundConversion	cConversion;
	CArraySyntax		apcArgument;
	SCPP65Type*			psTo;
	SCPP65Type*			psFrom;
	SCPP65Type*			psReturn;
	CCPPFunction*		pcConversion;
	int					iOffset;
	bool				bThrows;
	bool				bMove;
	bool				bConst;
	bool				bVolatile;

	psTo = (psParameter->IsReference() ? psParameter->psBase : psParameter)->Unqualified();
	psFrom = mpcUnit->GetTypeChecker()->TypeOf(pcArgument);
	if (!psFrom)
	{
		return false;
	}
	psFrom = psFrom->IsReference() ? psFrom->psBase : psFrom;
	bConst = psFrom->bConst;
	bVolatile = psFrom->bVolatile;
	psFrom = psFrom->Unqualified();
	if (psTo->IsClass())
	{
		if (psFrom->IsClass() && ((psFrom->pcClass == psTo->pcClass) || mpcUnit->GetClasses()->IsDerived(psFrom->pcClass, psTo->pcClass, &iOffset)))
		{
			//The object itself for a reference; a copy of it, which the function destroys, by value: moved from an
			//rvalue, as ConstructionMayThrow makes one.  [class.copy] 9
			bMove = mpcUnit->GetTypeChecker()->IsRvalue(pcArgument);
			psFrom = mpcUnit->GetTypes()->Qualified(psTo->pcClass->mpsType, bConst, bVolatile);
			return !psParameter->IsReference() && (ClassMayThrow(psFrom, bMove ? CPPSM_Move : CPPSM_Copy) || ClassMayThrow(psTo, CPPSM_Destroy));
		}
		pcConversion = psFrom->IsClass() ? mpcBinder->ConversionToClass(psTo->pcClass, pcArgument, pcArgument) : NULL;
		if (pcConversion)
		{
			psReturn = pcConversion->mpsReturn;
			if (!IsNoexcept(pcConversion) || (psParameter->IsReference() && !mpcBinder->BindsToTemporary(psParameter, pcArgument)))
			{
				return !IsNoexcept(pcConversion);
			}
			if (psReturn->IsReference())
			{
				psFrom = mpcUnit->GetTypes()->Qualified(psTo->pcClass->mpsType, psReturn->psBase->bConst, psReturn->psBase->bVolatile);
				return ClassMayThrow(psFrom, psReturn->bRvalue ? CPPSM_Move : CPPSM_Copy) || ClassMayThrow(psTo, CPPSM_Destroy);
			}
			return psReturn->IsClass() && ClassMayThrow(psReturn, CPPSM_Destroy);
		}
		apcArgument.Init();
		apcArgument.Add(pcArgument);
		bThrows = ConstructionMayThrow(psTo->pcClass, &apcArgument, pcArgument, true);
		apcArgument.Kill();
		return bThrows;
	}
	if (psFrom->IsClass())
	{
		mpcBinder->BindConversion(pcArgument, psParameter, false, &cConversion);
		return (cConversion.meHow == CPPBV_Function) && (!cConversion.mpcFunction || !IsNoexcept(cConversion.mpcFunction));
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call may throw: the function it calls allows an exception, or
// it is through a pointer that does, or giving a parameter its argument
// may.  A destructor's call on an object whose class has none asks the
// class's parts.  C++14 says a call that is a constant expression doesn't
// throw whatever it is declared ([expr.unary.noexcept] 3); neither g++
// -std=c++14 nor the Microsoft compiler has that, C++17 took it out, and
// nor has this.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::CallMayThrow(CCPPSyntaxCallExpression* pcCall)
{
	CCPPBoundCall		cBound;
	CCPPExceptionSpec	cPointer;
	size				i;
	bool				bThrows;

	if (!mpcBinder->Bind(pcCall, &cBound, false))
	{
		return true;
	}
	switch (cBound.meHow)
	{
	case CPPBC_Destructor:
		if (cBound.mpcFunction)
		{
			return !IsNoexcept(cBound.mpcFunction);
		}
		return cBound.mpcClass && ClassMayThrow(cBound.mpcClass->mpsType, CPPSM_Destroy);
	case CPPBC_Pointer:
		cPointer.Init();
		bThrows = !PointerExceptions(cBound.mpcCallee, &cPointer) || !cPointer.IsNonThrowing();
		cPointer.Kill();
		return bThrows;
	case CPPBC_Builtin:
	case CPPBC_InlineMemcpy:
		return false;
	case CPPBC_ImplicitAssignment:
		return ImplicitAssignmentMayThrow(cBound.mpcQualifier, cBound.GetAssigned());
	case CPPBC_Member:
	case CPPBC_Function:
		break;
	default:
		return true;
	}
	if (!cBound.mpcFunction)
	{
		return true;
	}
	bThrows = !IsNoexcept(cBound.mpcFunction);
	for (i = 0; !bThrows && cBound.mpapcArguments && (i < cBound.mpapcArguments->NumElements()) && (i < cBound.mpcFunction->mapsParameters.NumElements()); i++)
	{
		bThrows = ArgumentMayThrow(cBound.mpapcArguments->GetPtr(i), cBound.mpcFunction->mapsParameters.GetPtr(i));
	}
	return bThrows;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether new may throw: its allocation function (the program's operator
// new unless the class has one; new (address) T allocates with nothing),
// and the constructor of what it makes.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::NewMayThrow(CCPPSyntaxNewExpression* pcNew)
{
	CCPPFunction*	pcAllocation;
	SCPP65Type*		psType;
	CArraySyntax	apcArguments;
	bool			bFailed;

	psType = mpcUnit->GetTypeChecker()->NewElementType(pcNew);
	if (!psType)
	{
		return true;
	}
	bFailed = false;
	apcArguments.Init();
	mpcUnit->GetTypeChecker()->NewArguments(pcNew, &apcArguments);
	pcAllocation = mpcBinder->FindAllocation(pcNew, psType, &apcArguments, &bFailed);
	apcArguments.Kill();
	if (bFailed || (pcAllocation ? !IsNoexcept(pcAllocation) : !pcNew->mbPlacement))
	{
		return true;
	}
	psType = psType->InnermostElement();
	return psType->IsClass() && ConstructionMayThrow(psType->pcClass, mpcUnit->GetPacks()->ListElements(pcNew->mpcInitializer), pcNew, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether delete may throw: the destructor of what is deleted, and the
// class's operator delete if it has one (the program's doesn't).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::DeleteMayThrow(CCPPSyntaxDeleteExpression* pcDelete)
{
	CCPPFunction*	pcDeallocation;
	SCPP65Type*		psType;

	psType = mpcUnit->GetTypeChecker()->TypeOf(pcDelete->mpcOperand);
	psType = psType ? psType->WithoutReference() : NULL;
	psType = (psType && psType->IsPointer()) ? psType->psBase->Unqualified() : NULL;
	if (!psType || !psType->IsClass())
	{
		return false;
	}
	pcDeallocation = mpcBinder->FindDeallocation(psType->pcClass, pcDelete->mbArray);
	return ClassMayThrow(psType, CPPSM_Destroy) || (pcDeallocation && !IsNoexcept(pcDeallocation));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression may throw ([expr.unary.noexcept] 3): it, or an
// operand of it that is worked out, calls a function that may (CallMayThrow),
// makes or converts an object with one that may, is a throw, a dynamic_cast
// to a reference or a typeid of an object of a polymorphic class, or is a
// new or a delete that may.  A lambda's body isn't its expression's, and the
// operands of sizeof, decltype and noexcept aren't worked out.  Not asked:
// the copies a lambda makes of what it captures by value.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::MayThrow(CCPPSyntax* pcExpression)
{
	CCPPSyntaxUnaryExpression*		pcUnary;
	CCPPSyntaxBinaryExpression*		pcBinary;
	CCPPSyntaxConstructExpression*	pcConstruct;
	CCPPSyntaxNamedCastExpression*	pcCast;
	CCPPSyntaxCastExpression*		pcCStyle;
	CCPPSyntaxTypeidExpression*		pcTypeid;
	CCPPSyntaxSubscriptExpression*	pcSubscript;
	CArraySyntax*					papcElements;
	CCPPBoundCall					cBound;
	CCPPThrowFinder					cFinder;
	SCPP65Type*						psType;
	bool							bThrows;

	bThrows = false;
	mpcDiagnostics->BeginSilent();
	switch (pcExpression->GetKind())
	{
	case CPPS_ThrowExpression:
		bThrows = true;
		break;
	case CPPS_SizeofExpression:
	case CPPS_TypeTraitExpression:
	case CPPS_NoexceptExpression:
	case CPPS_LambdaExpression:
		mpcDiagnostics->EndSilent();
		return false;
	case CPPS_CallExpression:
		bThrows = CallMayThrow((CCPPSyntaxCallExpression*)pcExpression);
		break;
	case CPPS_UnaryExpression:
		//An operator function's call, or the built-in operator on what an object converts to.
		pcUnary = (CCPPSyntaxUnaryExpression*)pcExpression;
		if (mpcBinder->IsOperatorOperand(pcUnary->mpcOperand, pcUnary->meOperator) && mpcBinder->BindOperator(pcUnary->meOperator, pcUnary->mpcOperand, NULL, pcUnary, &cBound, false))
		{
			bThrows = OperatorCallMayThrow(&cBound);
		}
		else
		{
			bThrows = BuiltinUnaryMayThrow(pcUnary);
		}
		break;
	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcExpression;
		if ((mpcBinder->IsOperatorOperand(pcBinary->mpcLeft, pcBinary->meOperator) || mpcBinder->IsOperatorOperand(pcBinary->mpcRight, pcBinary->meOperator)) && mpcBinder->BindOperator(pcBinary->meOperator, pcBinary->mpcLeft, pcBinary->mpcRight, pcBinary, &cBound, false))
		{
			bThrows = OperatorCallMayThrow(&cBound);
		}
		else
		{
			bThrows = BuiltinBinaryMayThrow(pcBinary);
		}
		if (!bThrows && (pcBinary->meOperator == CT_Assignment))
		{
			//x = y for a class with no operator= of its own: the compiler's.
			psType = mpcUnit->GetTypeChecker()->TypeOf(pcBinary->mpcLeft);
			psType = psType ? psType->WithoutReference() : NULL;
			bThrows = psType && psType->IsClass() && !mpcUnit->GetNames()->HasOperator(psType->pcClass, mpcUnit->GetOperatorName(CT_Assignment, false), 1) && ImplicitAssignmentMayThrow(psType->pcClass, pcBinary->mpcRight);
		}
		break;
	case CPPS_NewExpression:
		bThrows = NewMayThrow((CCPPSyntaxNewExpression*)pcExpression);
		break;
	case CPPS_ConditionalExpression:
		bThrows = ConditionalMayThrow((CCPPSyntaxConditionalExpression*)pcExpression);
		break;
	case CPPS_SubscriptExpression:
		//An object's operator[], and its index given the parameter as an argument is; or the built-in [] on what an
		//object converts to: a pointer, or an integer beside one.  [over.sub] 1
		pcSubscript = (CCPPSyntaxSubscriptExpression*)pcExpression;
		if (mpcUnit->GetTypeChecker()->IsObjectSubscript(pcSubscript))
		{
			bThrows = !mpcBinder->BindOwnOperator(CT_OpenSquareBracket, pcSubscript->mpcArray, pcSubscript->mpcIndex, pcSubscript, &cBound, false) || OperatorCallMayThrow(&cBound);
		}
		else
		{
			bThrows = OperandMayThrow(pcSubscript->mpcArray, mpcUnit->GetTypeChecker()->SubscriptOperandType(pcSubscript, false)) ||
					  OperandMayThrow(pcSubscript->mpcIndex, mpcUnit->GetTypeChecker()->SubscriptOperandType(pcSubscript, true));
		}
		break;
	case CPPS_DeleteExpression:
		bThrows = DeleteMayThrow((CCPPSyntaxDeleteExpression*)pcExpression);
		break;
	case CPPS_ConstructExpression:
		//T(arguments) and T{arguments}: a temporary of a class, or T(e) of another type converting e as (T)e.
		pcConstruct = (CCPPSyntaxConstructExpression*)pcExpression;
		psType = mpcDeclarators->GetTypeIdType(pcConstruct->mpcType);
		papcElements = mpcUnit->GetPacks()->ListElements(pcConstruct->mpcInitializer);
		if (psType && psType->IsClass())
		{
			bThrows = ConstructionMayThrow(psType->pcClass, papcElements, pcConstruct, true);
		}
		else if (papcElements && (papcElements->NumElements() == 1))
		{
			bThrows = CastMayThrow(psType, papcElements->GetPtr(0), pcConstruct);
		}
		break;
	case CPPS_NamedCastExpression:
		//dynamic_cast<T&> throws std::bad_cast when the object isn't a T.  [expr.dynamic.cast] 9
		pcCast = (CCPPSyntaxNamedCastExpression*)pcExpression;
		psType = ((pcCast->meCast == CT_dynamic_cast) || (pcCast->meCast == CT_static_cast)) ? mpcDeclarators->GetTypeIdType(pcCast->mpcType) : NULL;
		if (pcCast->meCast == CT_dynamic_cast)
		{
			bThrows = psType && psType->IsReference();
		}
		else
		{
			bThrows = CastMayThrow(psType, pcCast->mpcOperand, pcCast);
		}
		break;
	case CPPS_CastExpression:
		//(T)e: as static_cast<T>(e) where that is what it does; the casts it may be otherwise convert no object.
		pcCStyle = (CCPPSyntaxCastExpression*)pcExpression;
		bThrows = CastMayThrow(mpcDeclarators->GetTypeIdType(pcCStyle->mpcType), pcCStyle->mpcOperand, pcCStyle);
		break;
	case CPPS_PackExpansionExpression:
		//a...: each element's copy of the pattern, the pattern itself naming the pack and no element.  [temp.variadic] 5
		mpcDiagnostics->EndSilent();
		return PackExpansionMayThrow((CCPPSyntaxPackExpansionExpression*)pcExpression);
	case CPPS_TypeidExpression:
		//typeid of an object of a polymorphic class throws std::bad_typeid for *null.  [expr.typeid] 2
		pcTypeid = (CCPPSyntaxTypeidExpression*)pcExpression;
		psType = pcTypeid->mpcOperand ? mpcUnit->GetTypeChecker()->TypeOf(pcTypeid->mpcOperand) : NULL;
		psType = psType ? psType->WithoutReference() : NULL;
		bThrows = psType && psType->IsClass() && psType->pcClass->IsPolymorphic();
		break;
	default:
		break;
	}
	mpcDiagnostics->EndSilent();
	if (bThrows)
	{
		return true;
	}

	cFinder.Init(this);
	pcExpression->VisitFields(&cFinder);
	return cFinder.mbThrows;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an element of a pack expansion may throw, the pattern copied for
// each (CCPPPacks::ExpandPattern).  True if it can't be expanded.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::PackExpansionMayThrow(CCPPSyntaxPackExpansionExpression* pcPack)
{
	CArraySyntax	apcElements;
	size			i;
	bool			bThrows;

	apcElements.Init();
	mpcDiagnostics->BeginSilent();
	bThrows = !mpcUnit->GetPacks()->ExpandPattern(pcPack->mpcPattern, pcPack->mpcParent, &apcElements);
	mpcDiagnostics->EndSilent();
	for (i = 0; !bThrows && (i < apcElements.NumElements()); i++)
	{
		bThrows = MayThrow(apcElements.GetPtr(i));
	}
	apcElements.Kill();
	return bThrows;
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost try block or handler pcNode is in, looking no further out
// than pcStop: the block's or the handler's node, or NULL for none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPExceptions::TryRegionOf(CCPPSyntax* pcNode, CCPPSyntax* pcStop)
{
	CCPPSyntax*	pcParent;

	for (pcParent = pcNode->mpcParent; pcParent && (pcNode != pcStop); pcNode = pcParent, pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_CatchHandler)
		{
			return pcParent;
		}
		if ((pcParent->GetKind() == CPPS_TryStatement) && (((CCPPSyntaxTryStatement*)pcParent)->mpcBlock == pcNode))
		{
			return pcNode;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a handler is written with (catch (const E& e): const E&); NULL,
// with the error said, if it can't be worked out.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPExceptions::HandlerType(CCPPSyntaxCatchHandler* pcHandler)
{
	if (!pcHandler->mpcParameter)
	{
		return NULL;
	}
	return mpcDeclarators->GetType(pcHandler->mpcParameter->mpcSpecifiers, pcHandler->mpcParameter->mpcDeclarator, pcHandler->mpcParameter, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A handler's parameter is a local variable of the function the handler is
// in.  Its type can't be an rvalue reference, or an incomplete or abstract
// class (a pointer or reference to an incomplete one neither, but void's).
// [except.handle] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::HandlerLocal(CCPPSyntaxCatchHandler* pcHandler)
{
	CCPPSyntaxTryStatement*	pcTry;
	SCPP65Type*				psType;
	SCPP65Type*				psObject;

	if (!pcHandler->mpcParameter)
	{
		//catch (...) is its try's last handler.  [except.handle] 5
		pcTry = (pcHandler->mpcParent && (pcHandler->mpcParent->GetKind() == CPPS_TryStatement)) ? (CCPPSyntaxTryStatement*)pcHandler->mpcParent : NULL;
		if (pcTry && (pcTry->macpHandlers.NumElements() > 0) && (pcTry->macpHandlers.GetPtr(pcTry->macpHandlers.NumElements() - 1) != pcHandler))
		{
			return mpcDiagnostics->Error(pcHandler, "catch (...) must be the last handler of its try");
		}
		return true;
	}
	psType = HandlerType(pcHandler);
	if (!psType)
	{
		return false;
	}
	if (psType->IsReference() && psType->bRvalue)
	{
		return mpcDiagnostics->Error(pcHandler->mpcParameter, "A handler's parameter can't be an rvalue reference");
	}
	psObject = psType->WithoutReference()->Unqualified();
	if (psObject->IsArray() || psObject->IsFunction())
	{
		return mpcDiagnostics->Error(pcHandler->mpcParameter, "A handler of an array or a function is not supported by the compiler yet");
	}
	if (psObject->IsClass() && !mpcUnit->GetClasses()->CompleteObjectClass(psObject->pcClass, pcHandler->mpcParameter))
	{
		return false;
	}
	if (pcHandler->mpcParameter->mpcSymbol)
	{
		mpcUnit->AddVariable(mpcUnit->GetLocals(), pcHandler->mpcParameter->mpcSymbol, psType, CPPVS_Local, 0);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The label of the function that destroys a thrown object of psType (a
// class with a destructor), for the runtime to call when the exception's
// last handler is left; the function is written with the unit's others
// (WriteThrownDestroyers), once, in a COMDAT section unless the class is
// the unit's own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPExceptions::ThrownDestroyer(SCPP65Type* psType, CChars* pszLabel)
{
	CChars	szLabel;
	size	i;

	szLabel.Init();
	mpcUnit->GetMangler()->AppendThrownDestroyerLabel(&szLabel, psType);
	pszLabel->Append(&szLabel);
	for (i = 0; i < masThrownDestroyers.NumElements(); i++)
	{
		if (szLabel.Equals(masThrownDestroyers.Get(i)->szLabel.Text()))
		{
			szLabel.Kill();
			return;
		}
	}
	if (mpcUnit->Emit(&szLabel))
	{
		CCPPUnitData::AddRoutine(&masThrownDestroyers, szLabel.Text(), psType, !psType->IsUnitType());
	}
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Once the unit's functions are written: the functions that destroy the
// thrown objects of the classes they throw (ThrownDestroyer).  True if it
// wrote any (which may queue destructors to generate).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPExceptions::WriteThrownDestroyers(void)
{
	CChars	szLabel;
	size	i;
	bool	bWritten;

	bWritten = false;
	for (i = 0; i < masThrownDestroyers.NumElements(); i++)
	{
		szLabel.Init(masThrownDestroyers.Get(i)->szLabel.Text());
		CCPPUnitData::AppendRoutineSection(mpcUnit->GetCode(), &szLabel, masThrownDestroyers.Get(i)->bShared);
		if (!mpcUnit->GetIRFrontEnd()->ThrownDestroyerRoutine(szLabel.Text(), masThrownDestroyers.Get(i)->psType))
		{
			mpcDiagnostics->ErrorAt(-1, "This thrown object's destruction uses C++ the IR front end doesn't support yet");
		}
		szLabel.Kill();
		bWritten = true;
	}
	CCPPUnitData::KillRoutines(&masThrownDestroyers);
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// The function suffix of the function that the pointer or reference a
// function's declarator returns is to: void (*Give())() noexcept's
// "() noexcept", the suffix about the declarator that has the function's
// own.  A return type that trails, auto Give() -> void (*)() noexcept, has
// it in its own declarator, which has no name: the innermost suffix about
// a declarator.  NULL for a function that returns anything else.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxFunctionSuffix* CCPPExceptions::ReturnedFunctionSuffix(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntaxFunctionSuffix*	pcOwn;
	CCPPSyntaxFunctionSuffix*	pcTrailing;
	CCPPSyntaxDeclarator*		pcNested;

	pcOwn = pcDeclarator->GetFunctionSuffix();
	if (pcOwn && pcOwn->mpcTrailingReturn)
	{
		pcTrailing = NULL;
		for (pcNested = pcOwn->mpcTrailingReturn->mpcDeclarator; pcNested; pcNested = pcNested->mpcNested)
		{
			if (pcNested->mpcNested && (pcNested->macpSuffixes.NumElements() > 0) && (pcNested->macpSuffixes.GetPtr(0)->GetKind() == CPPS_FunctionSuffix))
			{
				pcTrailing = (CCPPSyntaxFunctionSuffix*)pcNested->macpSuffixes.GetPtr(0);
			}
		}
		return pcTrailing;
	}
	for (; pcOwn && pcDeclarator && pcDeclarator->mpcNested; pcDeclarator = pcDeclarator->mpcNested)
	{
		pcNested = pcDeclarator->mpcNested;
		if ((pcNested->macpSuffixes.NumElements() > 0) && (pcNested->macpSuffixes.GetPtr(0) == pcOwn) && (pcDeclarator->macpSuffixes.NumElements() > 0) && (pcDeclarator->macpSuffixes.GetPtr(0)->GetKind() == CPPS_FunctionSuffix))
		{
			return (CCPPSyntaxFunctionSuffix*)pcDeclarator->macpSuffixes.GetPtr(0);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The function suffix of the function a declarator's pointer or reference
// is to: void (*p)() noexcept's "() noexcept".  NULL for a declarator of
// anything else.  The specification is the pointer's, not its type's
// ([except.spec] 13), so it is read from where the pointer is declared.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxFunctionSuffix* CCPPExceptions::PointedFunctionSuffix(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPSyntax*	pcSuffix;

	while (pcDeclarator)
	{
		if (pcDeclarator->mpcNested && !pcDeclarator->GetFunctionSuffix() && (pcDeclarator->macpSuffixes.NumElements() > 0))
		{
			pcSuffix = pcDeclarator->macpSuffixes.GetPtr(0);
			if (pcSuffix->GetKind() == CPPS_FunctionSuffix)
			{
				return (CCPPSyntaxFunctionSuffix*)pcSuffix;
			}
		}
		pcDeclarator = pcDeclarator->mpcNested;
	}
	return NULL;
}
