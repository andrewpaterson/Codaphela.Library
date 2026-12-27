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
#include "CPPScope.h"
#include "CPPClass.h"
#include "CPPFunction.h"
#include "CPPSignature.h"
#include "CPPTemplate.h"
#include "CPPSyntaxEnums.h"


//A function the compiler knows: what it is asked about itself.


//////////////////////////////////////////////////////////////////////////
//
// Not an instance yet, held by pcClass or pcFunction.
//
//////////////////////////////////////////////////////////////////////////
void SCPPNeededBy::Init(CCPPClass* pcClass, CCPPFunction* pcFunction)
{
	psBy = NULL;
	this->pcClass = pcClass;
	this->pcFunction = pcFunction;
	uiDepth = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunction::Init(CCPPClass* pcClass, int64 lliName, ECPPFunctionKind eKind, SCPP65Type* psReturn)
{
	mlliName = lliName;
	mpsReturn = psReturn;
	mapsParameters.Init();
	mbDefined = false;
	mpcClass = pcClass;
	mpcNamespace = NULL;
	meKind = eKind;
	mbStatic = false;
	mbVirtual = false;
	mbPure = false;
	miSlot = -1;
	mbCLinkage = false;
	mbExplicit = false;
	miDeprecated = -1;
	mbConstThis = false;
	mbVolatileThis = false;
	mbConstexpr = false;
	mcExceptions.Init();
	mbExceptionsWritten = false;
	mbExceptionsWaiting = false;
	mbExceptionsKnown = false;
	mbOverride = false;
	mbFinal = false;
	mbNoInline = false;
	mbWeak = false;
	mpcAddressOf = NULL;
	meRefQualifier = CPPRQ_None;
	mbImplicit = false;
	mbDeleting = false;
	mbDefaultedAfter = false;
	mbDefaultsChecked = false;
	mbDeleted = false;
	mpcInherited = NULL;
	mpcCovariantOf = NULL;
	miCovariantAdjust = 0;
	mapcDefaults.Init();
	mbVariadic = false;
	mpcDefinition = NULL;
	mbFriendDefaults = false;
	mpcDeclarator = NULL;
	mpcVisibleDeclarator = NULL;
	mapcFriendOf.Init();
	mpcBindings = pcClass ? pcClass->mpcBindings : NULL;
	mbInline = false;
	mbQueued = false;
	mbGenerated = false;
	mbCalled = false;
	mpcTemplate = NULL;
	mszArguments.Init();
	msNeeded.Init(NULL, this);
	mbSpecialised = false;
	mbExternInstance = false;
	mpcNextOfName = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunction::Kill(void)
{
	mcExceptions.Kill();
	mszArguments.Kill();
	mapcFriendOf.Kill();
	mapcDefaults.Kill();
	mapsParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The number of parameters a call must give: those before the trailing ones
// with defaults, its own or, for a call in a block that declares it, the
// block's (papcDefaults, CCPPFunctionDeclarer::BlockDefaults).
//
//////////////////////////////////////////////////////////////////////////
size CCPPFunction::RequiredParameters(CArraySyntax* papcDefaults)
{
	size	uiRequired;

	papcDefaults = papcDefaults ? papcDefaults : &mapcDefaults;
	uiRequired = mapsParameters.NumElements();
	while ((uiRequired > 0) && papcDefaults->GetPtr(uiRequired - 1))
	{
		uiRequired--;
	}
	return uiRequired;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call can give the function uiArguments arguments: at least its
// required parameters (RequiredParameters), and no more than it has unless
// it is variadic.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::TakesArgumentCount(size uiArguments, CArraySyntax* papcDefaults)
{
	return (uiArguments >= RequiredParameters(papcDefaults)) && ((uiArguments <= mapsParameters.NumElements()) || mbVariadic);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// Whether the function's parameters are papsParameters' types, as many and
// the same, const and volatile below the top too (Same): what makes two
// declarations one function, one hide another, or an inherited constructor
// one the class has.  Not whether it is variadic.  [over.load] 1, [dcl.fct] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::TakesParameters(CArrayCPP65Types* papsParameters)
{
	size	i;

	if (mapsParameters.NumElements() != papsParameters->NumElements())
	{
		return false;
	}
	for (i = 0; i < mapsParameters.NumElements(); i++)
	{
		if (!mapsParameters.GetPtr(i)->Same(papsParameters->GetPtr(i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declaration with psSignature declares this function again:
// the same name in the same class or namespace, the same kind, template
// instance and parameters, and the same const, volatile, & and &&.  What
// a function returns doesn't tell it from another, but a conversion
// function's is its name.  [over.load] 2, [dcl.fct] 5, [class.conv.fct] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsDeclaredBy(SCPPSignature* psSignature)
{
	if ((mpcClass != psSignature->pcClass) || (mpcNamespace != psSignature->pcNamespace) || (meKind != psSignature->eKind) || (mpcTemplate != psSignature->pcTemplate) || (mbVariadic != psSignature->bVariadic))
	{
		return false;
	}
	if (mpcTemplate && !mszArguments.Equals(psSignature->pszArguments))
	{
		return false;
	}
	if ((IsConversion() && !mpsReturn->Equals(psSignature->psReturn)) || (mbConstThis != psSignature->bConstThis) || (mbVolatileThis != psSignature->bVolatileThis) || (meRefQualifier != psSignature->eRefQualifier))
	{
		return false;
	}
	return TakesParameters(&psSignature->apsParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// A function declared first takes what its signature says: its
// parameters, its qualifiers and what its specifiers make it.  A member
// operator new or delete is static whether or not it is declared so.
// [class.free] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunction::Adopt(SCPPSignature* psSignature)
{
	size	i;

	mpcNamespace = psSignature->pcNamespace;
	mpcDeclarator = psSignature->pcDeclarator;
	mpcVisibleDeclarator = psSignature->Says(CPPDS_FRIEND) ? NULL : psSignature->pcDeclarator;
	for (i = 0; i < psSignature->apsParameters.NumElements(); i++)
	{
		mapsParameters.Add(psSignature->apsParameters.GetPtr(i));
		mapcDefaults.Add(psSignature->apcDefaults.GetPtr(i));
	}
	mbConstThis = psSignature->bConstThis;
	mbVolatileThis = psSignature->bVolatileThis;
	meRefQualifier = psSignature->eRefQualifier;
	mbVariadic = psSignature->bVariadic;
	mbStatic = psSignature->Says(CPPDS_STATIC) || (mpcClass && CPPIsAllocationName(mlliName));
	mbVirtual = psSignature->Says(CPPDS_VIRTUAL);
	mbPure = psSignature->IsPure();
	mbInline = psSignature->Says(CPPDS_INLINE | CPPDS_CONSTEXPR);
	mbConstexpr = psSignature->Says(CPPDS_CONSTEXPR);
	mpcTemplate = psSignature->pcTemplate;
	mbCLinkage = psSignature->bCLinkage;
	mbExplicit = psSignature->Says(CPPDS_EXPLICIT);
	if (psSignature->pszArguments)
	{
		mszArguments.Append(psSignature->pszArguments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a later declaration adds: virtual, = 0, extern "C", explicit and
// constexpr said on any declaration are the function's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunction::Redeclare(SCPPSignature* psSignature)
{
	mbVirtual |= psSignature->Says(CPPDS_VIRTUAL);
	mbPure |= psSignature->IsPure();
	mbCLinkage |= psSignature->bCLinkage;
	mbExplicit |= psSignature->Says(CPPDS_EXPLICIT);
	mbConstexpr |= psSignature->Says(CPPDS_CONSTEXPR);
	if (!mpcVisibleDeclarator && !psSignature->Says(CPPDS_FRIEND) && !psSignature->IsInBlock())
	{
		mpcVisibleDeclarator = psSignature->pcDeclarator;
	}
}


//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::SameParameters(CCPPFunction* pcOther)
{
	return (mbVariadic == pcOther->mbVariadic) && TakesParameters(&pcOther->mapsParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// True if this function overrides pcVirtual: destructors override destructors, other
// functions need the same name and parameters.  A conversion function's type is
// part of its name, so operator int doesn't override operator bool.
// [class.virtual] 2, [class.conv.fct] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::Overrides(CCPPFunction* pcVirtual)
{
	if ((pcVirtual->meKind != meKind) || (meKind == CPPFK_Destructor))
	{
		return pcVirtual->meKind == meKind;
	}
	if ((pcVirtual->mlliName != mlliName) || !pcVirtual->SameParameters(this))
	{
		return false;
	}
	return !IsConversion() || !mpsReturn || !pcVirtual->mpsReturn || mpsReturn->Same(pcVirtual->mpsReturn);
}


//////////////////////////////////////////////////////////////////////////
//
// How the function takes the object it is called on.
//
//////////////////////////////////////////////////////////////////////////
SCPPObjectParameter CCPPFunction::ObjectParameter(void)
{
	SCPPObjectParameter	sObject;

	sObject = { !mpcClass || mbStatic, mbConstThis, mbVolatileThis, meRefQualifier };
	return sObject;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function can be called on the object (eObject): a const object
// takes only const and static member functions (a volatile one, volatile),
// and a function declared & or && only an object that is, or isn't, an
// rvalue.  [over.match.funcs] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::TakesObject(ECPPCalledObject eObject)
{
	SCPPObjectParameter	sObject;

	sObject = ObjectParameter();
	return sObject.Takes(eObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object is taken: CCPPFunction::TakesObject's, for a function
// or a member template.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPObjectParameter::Takes(ECPPCalledObject eObject) const
{
	if ((eObject == CPPCO_None) || bAny)
	{
		return true;
	}
	if ((eRefQualifier != CPPRQ_None) && ((eRefQualifier == CPPRQ_Rvalue) != CPPCalledRvalue(eObject)))
	{
		//f() const & takes an object that is going too, as const T& does.
		if (!((eRefQualifier == CPPRQ_Lvalue) && bConst))
		{
			return false;
		}
	}
	return (!CPPCalledConst(eObject) || bConst) && (!CPPCalledVolatile(eObject) || bVolatile);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of const and volatile this has that the object called on
// (eObject) hasn't.
//
//////////////////////////////////////////////////////////////////////////
int SCPPObjectParameter::QualifiersAdded(ECPPCalledObject eObject) const
{
	return ((bConst && !CPPCalledConst(eObject)) ? 1 : 0) + ((bVolatile && !CPPCalledVolatile(eObject)) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How two member functions take the object they are called on (eObject):
// an object that is going is taken by f() && before f() const &, as T&&
// before const T&; else f() before f() const for one that isn't const, as
// T& before const T&; and a static one no better and no worse than any.
// 1 if this takes it better, -1 if the other does, 0 if neither.
// [over.match.funcs] 4, [over.match.best] 1, [over.ics.rank] 3.2.3, 3.2.6
//
//////////////////////////////////////////////////////////////////////////
int SCPPObjectParameter::Compare(const SCPPObjectParameter* psOther, ECPPCalledObject eObject) const
{
	if ((eObject == CPPCO_None) || bAny || psOther->bAny)
	{
		return 0;
	}
	if (CPPCalledRvalue(eObject) && (eRefQualifier != psOther->eRefQualifier))
	{
		if (eRefQualifier == CPPRQ_Rvalue)
		{
			return 1;
		}
		return (psOther->eRefQualifier == CPPRQ_Rvalue) ? -1 : 0;
	}
	return psOther->QualifiersAdded(eObject) - QualifiersAdded(eObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is its class's copy (or move) constructor or assignment: a
// constructor or operator= whose one parameter is a reference to the class.
// [class.copy] 2, 17
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsCopy(void)
{
	SCPP65Type*	psParameter;

	if (!mpcClass || (mapsParameters.NumElements() != 1) || !((meKind == CPPFK_Constructor) || ((meKind == CPPFK_Function) && (mlliName == CPP_OPERATOR_NAME(CT_Assignment)))))
	{
		return false;
	}
	psParameter = mapsParameters.GetPtr(0);
	return psParameter->IsReference() && psParameter->psBase->IsClass() && (psParameter->psBase->pcClass == mpcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is the copy or the move assignment the compiler declares for
// its class (CCPPFunctionDeclarer::ImplicitAssignment).  [class.copy] 18, 20
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsImplicitAssignment(void)
{
	return mpcClass && ((this == mpcClass->mpcCopyAssignment) || (this == mpcClass->mpcMoveAssignment));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of const and volatile a member function's this has that the
// object it is called on (eObject) hasn't: of two functions that take the
// object, the one that adds fewer is the better.  [over.ics.rank] 3
//
//////////////////////////////////////////////////////////////////////////
int CCPPFunction::QualifiersAdded(ECPPCalledObject eObject)
{
	SCPPObjectParameter	sObject;

	sObject = ObjectParameter();
	return sObject.QualifiersAdded(eObject);
}


//////////////////////////////////////////////////////////////////////////
//
// True if every unit that needs the function writes it, each in a COMDAT
// section the linker keeps one of (inline, a template's instance, or
// implicit), so what is in it is one thing in every unit: its lambdas'
// closures and its static locals.  [basic.def.odr] 6, [dcl.fct.spec] 4
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsShared(void)
{
	return !IsUnitFunction() && (mbInline || mbImplicit || mpcTemplate);
}


//////////////////////////////////////////////////////////////////////////
//
// A static function, a member of a class that is the unit's own
// (CCPPClass::IsUnitClass), what is in a namespace without a name, a
// template's instance with an argument that is the unit's own, and one that
// takes a type that is: another unit's of the same name is another function,
// so its label is local to the object.  [basic.link] 4, 8
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsUnitFunction(void)
{
	size	i;

	if (mpcClass ? mpcClass->IsUnitClass() : (mbStatic || (mpcNamespace && mpcNamespace->IsInUnnamedNamespace())))
	{
		return true;
	}
	if (mbCLinkage)
	{
		//Its label is its name only, whatever it takes.
		return false;
	}
	if (mpcTemplate && mpcBindings && mpcBindings->HasUnitArgument())
	{
		return true;
	}
	for (i = 0; i < mapsParameters.NumElements(); i++)
	{
		if (mapsParameters.GetPtr(i)->IsUnitType())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Records the function's definition.  Functions defined in classes, inline,
// constexpr and template functions are generated when they are first called.
// Bodies that were skipped (in system headers) are not definitions; = default
// makes the generator write a constructor or destructor, and = delete makes
// choosing the function an error (CCPPOverloads::FindFunction).
//
//////////////////////////////////////////////////////////////////////////
void CCPPFunction::SetDefinition(CCPPSyntaxFunctionDefinition* pcDefinition)
{
	if ((pcDefinition->meBody == CPPFB_Default) && ((meKind != CPPFK_Function) || IsCopy()))
	{
		//A copy assignment's too, defaulted after its class (in the class it isn't declared: = does what it would).
		mbImplicit = true;
		mbDefaultedAfter = pcDefinition->mpcDeclarator != mpcDeclarator;
		mbDefined = true;
		return;
	}
	if (pcDefinition->meBody == CPPFB_Delete)
	{
		mbDeleted = true;
		return;
	}
	if (pcDefinition->meBody != CPPFB_Body)
	{
		return;
	}
	mpcDefinition = pcDefinition;
	mbDefined = true;
	mbInline = true;
	if (!mpcBindings && mpcClass)
	{
		mpcBindings = mpcClass->mpcBindings;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name its first declaration declares, or NULL for a function the
// compiler wrote.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPFunction::DeclaredName(void) const
{
	return mpcDeclarator ? mpcDeclarator->GetName() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether only classes declare the function, as their friend: a call finds
// it through the class of an argument alone.  [namespace.memdef] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsHidden(void) const
{
	return !mpcVisibleDeclarator && (mapcFriendOf.NumElements() > 0);
}



//////////////////////////////////////////////////////////////////////////
//
// Whether it is a function of the namespace (NULL for the global one), no
// class's member and no function template's instance.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPFunction::IsOfNamespace(CCPPScope* pcNamespace) const
{
	return !mpcClass && !mpcTemplate && (mpcNamespace == pcNamespace);
}


bool CCPPFunction::IsConversion(void) const { return mlliName == CPP_CONVERSION_NAME; }
bool CCPPFunction::IsOperator(void) const { return mlliName < 0; }
