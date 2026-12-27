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
#include "CPPConstants.h"
#include "CPPTemplateEntities.h"


//The entities template arguments name.  [temp.arg.nontype]


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateEntities::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mapsEntities.Init();
	mcByNamed.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateEntities::Kill(void)
{
	size	i;

	mcByNamed.Kill();
	for (i = 0; i < mapsEntities.NumElements(); i++)
	{
		free(mapsEntities.GetPtr(i));
	}
	mapsEntities.Kill();
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The entity of what is named, for a parameter of psType (NULL for a
// parameter that stands for itself): the same one each time.
//
//////////////////////////////////////////////////////////////////////////
SCPPTemplateEntity* CCPPTemplateEntities::Entity(SCPPNamedEntity* psNamed, SCPP65Type* psType)
{
	SCPPTemplateEntity**	ppsLast;
	SCPPTemplateEntity*		psEntity;
	void*					pvNamed;
	int64					lliKey;

	//A null pointer names nothing: each type's is found among those of NULL.
	pvNamed = psNamed->pcVariable;
	pvNamed = psNamed->pcFunction ? (void*)psNamed->pcFunction : pvNamed;
	pvNamed = psNamed->psField ? (void*)psNamed->psField : pvNamed;
	pvNamed = psNamed->pcParameter ? (void*)psNamed->pcParameter : pvNamed;
	lliKey = (int64)(size)pvNamed;
	ppsLast = mcByNamed.Get(lliKey);
	for (psEntity = ppsLast ? *ppsLast : NULL; psEntity; psEntity = psEntity->psNext)
	{
		if ((psEntity->psType == psType) || (psEntity->psType && psType && psEntity->psType->Same(psType)))
		{
			return psEntity;
		}
	}

	psEntity = NewEntity(psNamed->eKind, lliKey, ppsLast ? *ppsLast : NULL);
	psEntity->psType = psType;
	psEntity->pcVariable = psNamed->pcVariable;
	psEntity->pcFunction = psNamed->pcFunction;
	psEntity->psField = psNamed->psField;
	psEntity->pcParameter = psNamed->pcParameter;
	return psEntity;
}


//////////////////////////////////////////////////////////////////////////
//
// An entity with nothing named yet, found by lliKey before those already
// there (psNext).
//
//////////////////////////////////////////////////////////////////////////
SCPPTemplateEntity* CCPPTemplateEntities::NewEntity(ECPPTemplateEntity eKind, int64 lliKey, SCPPTemplateEntity* psNext)
{
	SCPPTemplateEntity*	psEntity;

	psEntity = NewMalloc<SCPPTemplateEntity>();
	memset(psEntity, 0, sizeof(SCPPTemplateEntity));
	psEntity->eKind = eKind;
	psEntity->psNext = psNext;
	mapsEntities.Add(psEntity);
	mcByNamed.Put(lliKey, &psEntity);
	return psEntity;
}


//////////////////////////////////////////////////////////////////////////
//
// The class template or alias template a binding has, as a value: one of a
// pack of templates, or one deduced.  Two are the same if the templates are
// (SCPPBinding::SameTemplate).
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateEntities::Template(const SCPPBinding* psTemplate, SCPPTemplateValue* psValue)
{
	SCPPTemplateEntity**	ppsLast;
	SCPPTemplateEntity*		psEntity;
	int64					lliKey;

	lliKey = (int64)(size)(psTemplate->pcTemplate ? (void*)psTemplate->pcTemplate : (void*)psTemplate->pcAlias);
	ppsLast = mcByNamed.Get(lliKey);
	psEntity = ppsLast ? *ppsLast : NULL;
	while (psEntity && (psEntity->pcAliasClass != psTemplate->pcAliasClass))
	{
		psEntity = psEntity->psNext;
	}
	if (!psEntity)
	{
		psEntity = NewEntity(CPPTE_Template, lliKey, ppsLast ? *ppsLast : NULL);
		psEntity->pcTemplate = psTemplate->pcTemplate;
		psEntity->pcAlias = psTemplate->pcAlias;
		psEntity->pcAliasClass = psTemplate->pcAliasClass;
	}
	psValue->lliValue = 0;
	psValue->psEntity = psEntity;
}


//////////////////////////////////////////////////////////////////////////
//
// The binding of the template's parameter that is all the argument names
// (P, or &P), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPBinding* CCPPTemplateEntities::ParameterNamed(CCPPSyntax* pcArgument)
{
	CCPPSyntax*	pcNamed;
	CCPPSymbol*	pcSymbol;

	pcNamed = CCPPSyntaxUnaryExpression::AddressOperand(pcArgument);
	pcNamed = CPPSkipParentheses(pcNamed ? pcNamed : pcArgument);
	pcSymbol = (pcNamed && (pcNamed->GetKind() == CPPS_IdExpression)) ? ((CCPPSyntaxIdExpression*)pcNamed)->mpcName->mpcSymbol : NULL;
	return (pcSymbol && (pcSymbol->meKind == CPPSK_ValueParameter)) ? mpcUnit->GetContext()->FindBinding(pcSymbol) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a parameter that stands for itself
// (CCPPInstantiator::BindAsItself): 1 where a number is needed, and no
// other parameter's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateEntities::Itself(CCPPSymbol* pcParameter, SCPPTemplateValue* psValue)
{
	SCPPNamedEntity	sNamed;

	memset(&sNamed, 0, sizeof(SCPPNamedEntity));
	sNamed.eKind = CPPTE_Parameter;
	sNamed.pcParameter = pcParameter;
	psValue->lliValue = 1;
	psValue->psEntity = pcParameter ? Entity(&sNamed, NULL) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the argument is just the name (or the address) of a parameter that
// stands for itself, and its value.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::ItselfOf(CCPPSyntax* pcArgument, SCPPTemplateValue* psValue)
{
	SCPPBinding*	psBinding;

	psBinding = ParameterNamed(pcArgument);
	if (!psBinding || !psBinding->bSelf || psBinding->IsPack())
	{
		return false;
	}
	*psValue = psBinding->sValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What an expression names that a parameter of psWanted (NULL if that isn't
// known) can be given: a global, a function (the overload of the type
// wanted), a member of a class (&C::m), a null pointer, or what a parameter
// of the template around it is.  An error, and false, for any other.
// [temp.arg.nontype] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::Name(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed)
{
	CCPPSyntax*				pcNamed;
	CCPPSyntaxIdExpression*	pcId;
	SCPPBinding*			psBinding;
	CCPPBoundName			cBound;
	bool					bAddress;
	bool					bMember;

	memset(psNamed, 0, sizeof(SCPPNamedEntity));
	psBinding = ParameterNamed(pcArgument);
	pcNamed = CCPPSyntaxUnaryExpression::AddressOperand(pcArgument);
	bAddress = pcNamed != NULL;
	if (psBinding)
	{
		return NameParameter(&psBinding->sValue, bAddress, psNamed, pcArgument);
	}
	pcNamed = CPPSkipParentheses(bAddress ? pcNamed : pcArgument);
	pcId = (pcNamed && (pcNamed->GetKind() == CPPS_IdExpression)) ? (CCPPSyntaxIdExpression*)pcNamed : NULL;
	if (pcId && bAddress && pcId->mpcName->IsQualifiedByClass())
	{
		if (!NameMember(pcId, psWanted, psNamed, &bMember) || bMember)
		{
			return bMember;
		}
	}
	if (pcId && mpcUnit->GetBinder()->FunctionNameOf(pcId))
	{
		return NameFunction(pcId, psWanted, bAddress, psNamed, pcArgument);
	}
	if (!bAddress && NameNull(pcArgument, psWanted, psNamed))
	{
		return true;
	}
	if (pcId)
	{
		mpcUnit->GetBinder()->BindName(pcId, &cBound);
		if ((cBound.meWhat == CPPBN_Variable) && (cBound.mpcVariable->meStorage == CPPVS_Global) && !cBound.mpcVariable->mpsType->IsReference())
		{
			psNamed->eKind = CPPTE_Variable;
			psNamed->pcVariable = cBound.mpcVariable;
			psNamed->psType = bAddress ? mpcUnit->GetTypes()->Pointer(cBound.mpcVariable->mpsType) : cBound.mpcVariable->mpsType;
			psNamed->bLvalue = !bAddress;
			return true;
		}
	}
	return mpcDiagnostics->Error(pcArgument, "The template argument must name a global or a function");
}


//////////////////////////////////////////////////////////////////////////
//
// Name, with nothing said of what names none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::NameQuietly(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed)
{
	bool	bResult;

	mpcDiagnostics->BeginTrial();
	bResult = Name(pcArgument, psWanted, psNamed);
	mpcDiagnostics->EndTrial();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A template's parameter given as an argument: what it is bound to itself.
// A reference's name is what it refers to, and has an address.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::NameParameter(SCPPTemplateValue* psValue, bool bAddress, SCPPNamedEntity* psNamed, CCPPSyntax* pcArgument)
{
	SCPPTemplateEntity*	psEntity;

	psEntity = psValue->psEntity;
	if (!psEntity || (bAddress && psEntity->psType && !psEntity->psType->IsReference()))
	{
		return mpcDiagnostics->Error(pcArgument, "The template argument must name a global or a function");
	}
	psNamed->eKind = psEntity->eKind;
	psNamed->pcVariable = psEntity->pcVariable;
	psNamed->pcFunction = psEntity->pcFunction;
	psNamed->psField = psEntity->psField;
	psNamed->pcParameter = psEntity->pcParameter;
	psNamed->psType = psEntity->psType;
	if (psEntity->psType && psEntity->psType->IsReference())
	{
		psNamed->psType = bAddress ? mpcUnit->GetTypes()->Pointer(psEntity->psType->psBase) : psEntity->psType->psBase;
		psNamed->bLvalue = !bAddress;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// &C::m of a member that isn't static, *pbMember set: a function, the one of
// the type wanted, or a field, each a member of the class that declares it.
// False after an error.  [expr.unary.op] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::NameMember(CCPPSyntaxIdExpression* pcId, SCPP65Type* psWanted, SCPPNamedEntity* psNamed, bool* pbMember)
{
	CCPPClass*	pcClass;
	CCPPClass*	pcFoundClass;
	SCPP65Type*	psTarget;
	SCPP65Type*	psType;
	int			iOffset;
	bool		bOverloaded;

	*pbMember = false;
	psTarget = (psWanted && psWanted->IsMemberPointer()) ? psWanted->psBase : NULL;
	if (!mpcUnit->GetTypeChecker()->MemberAddress(pcId, psTarget, &psType))
	{
		return true;
	}
	if (!psType)
	{
		return false;
	}
	*pbMember = true;
	pcClass = mpcUnit->GetNames()->NameQualifierClass(pcId->mpcName, pcId);
	psNamed->psType = psType;
	psNamed->pcFunction = mpcUnit->GetBinder()->FindMemberFunction(pcClass, pcId, psTarget, &pcFoundClass, &bOverloaded);
	psNamed->psField = psNamed->pcFunction ? NULL : psType->pcClass->FindField(mpcUnit->GetFunctionName(pcId->mpcName->GetLast()), &iOffset);
	psNamed->eKind = psNamed->pcFunction ? CPPTE_Function : CPPTE_Field;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of function that a parameter of psType, a pointer or a
// reference to one, wants of its argument; NULL if it is neither, or
// psType is NULL, as it isn't known.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPTemplateEntities::FunctionWanted(SCPP65Type* psType)
{
	if (!psType)
	{
		return NULL;
	}
	psType = psType->WithoutReference();
	if (psType->IsPointer() && !psType->IsMemberPointer())
	{
		psType = psType->psBase;
	}
	return (psType && psType->IsFunction()) ? psType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// f or &f, a function's name: the overload of the type wanted, or else the
// only one.  [over.over], [temp.arg.nontype] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::NameFunction(CCPPSyntaxIdExpression* pcId, SCPP65Type* psWanted, bool bAddress, SCPPNamedEntity* psNamed, CCPPSyntax* pcArgument)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psType;
	CCPPSymbol*		pcSymbol;
	bool			bOverloaded;

	mpcDiagnostics->BeginTrial();
	pcFunction = mpcUnit->GetBinder()->FindAddressedFunction(pcId->mpcName, mpcUnit->GetFunctionName(pcId->mpcName), FunctionWanted(psWanted), pcId, &bOverloaded);
	mpcDiagnostics->EndTrial();
	if (!pcFunction || bOverloaded)
	{
		pcSymbol = pcId->mpcName->mpcSymbol;
		return mpcDiagnostics->Error(pcArgument, (pcSymbol && (pcSymbol->meKind == CPPSK_FunctionTemplate)) ? "No instance of the function template has these arguments and the type wanted" : "The template argument is a function of another type than the parameter's");
	}
	psType = mpcUnit->GetFunctionDeclarer()->FunctionType(pcFunction);
	psNamed->eKind = CPPTE_Function;
	psNamed->pcFunction = pcFunction;
	psNamed->psType = bAddress ? mpcUnit->GetTypes()->Pointer(psType) : psType;
	psNamed->bLvalue = !bAddress;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the expression is nullptr or, for a pointer, a constant
// expression of a pointer type whose value is null.  [temp.arg.nontype] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::NameNull(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed)
{
	SCPP65Type*	psType;

	mpcDiagnostics->BeginTrial();
	psType = mpcUnit->GetTypeChecker()->TypeOf(pcArgument);
	mpcDiagnostics->EndTrial();
	if (!psType || !(psType->IsNullPointer() || (psWanted && !psWanted->IsReference() && (psType->IsPointer() || psType->IsMemberPointer()) && mpcUnit->GetConstants()->IsNull(pcArgument, psType))))
	{
		return false;
	}
	psNamed->eKind = CPPTE_Null;
	psNamed->psType = psType;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What is named as the value of a parameter of psWanted (as it is, if that
// is NULL), which it converts to only by what a function or an array decays
// to, by const and volatile, and from nullptr.  An error if it doesn't.
// [temp.arg.nontype] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::Convert(SCPPNamedEntity* psNamed, SCPP65Type* psWanted, SCPPTemplateValue* psValue, CCPPSyntax* pcNode)
{
	SCPP65Type*	psType;
	SCPP65Type*	psTo;
	SCPP65Type*	psFrom;
	bool		bResult;

	if (psNamed->eKind == CPPTE_Parameter)
	{
		Itself(psNamed->pcParameter, psValue);
		return true;
	}
	psType = psNamed->psType;
	if (!psWanted)
	{
		psWanted = psNamed->bLvalue ? mpcUnit->GetTypes()->Reference(psType) : psType;
	}
	psTo = psWanted->psBase;
	if (psWanted->IsReference())
	{
		bResult = psNamed->bLvalue;
		psFrom = psType;
	}
	else if (psNamed->bLvalue)
	{
		bResult = psWanted->IsPointer() && (psType->IsFunction() || psType->IsArray());
		psFrom = psType->IsFunction() ? psType : psType->psBase;
	}
	else if (psType->IsNullPointer())
	{
		bResult = psWanted->IsPointer() || psWanted->IsMemberPointer();
		psFrom = psTo;
	}
	else
	{
		bResult = (psWanted->IsPointer() == psType->IsPointer()) && (psWanted->IsMemberPointer() == psType->IsMemberPointer()) && (!psWanted->IsMemberPointer() || (psWanted->pcClass == psType->pcClass));
		psFrom = psType->psBase;
	}
	if (!bResult || !psTo || !(psTo->IsFunction() ? psTo->Equals(psFrom) : (psTo->Unqualified()->Same(psFrom->Unqualified()) && psTo->HasQualifiersOf(psFrom))))
	{
		return mpcDiagnostics->Error(pcNode, (psNamed->eKind == CPPTE_Function) ? "The template argument is a function of another type than the parameter's" : "The template argument is of another type than the parameter's");
	}
	psValue->lliValue = 0;
	psValue->psEntity = Entity(psNamed, psWanted->Unqualified());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of a pointer, a reference or a pointer to a member parameter of
// psWanted (NULL if that isn't known) given the argument.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::Value(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPTemplateValue* psValue)
{
	SCPPNamedEntity	sNamed;

	return Name(pcArgument, psWanted, &sNamed) && Convert(&sNamed, psWanted, psValue, pcArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an argument, a specialisation's, is what an instance's
// is (psValue, one that names an entity).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPTemplateEntities::Matches(CCPPSyntax* pcArgument, SCPPTemplateValue* psValue)
{
	SCPPTemplateValue	sValue;
	bool				bResult;

	mpcDiagnostics->BeginTrial();
	bResult = Value(pcArgument, psValue->psEntity->psType, &sValue);
	mpcDiagnostics->EndTrial();
	return bResult && sValue.Same(psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The entity as it is mangled: XA, a global's label, E for its address, and
// X, the global's or the function's label, E for a reference or a function (a
// function and its address are one argument: Call<Fn> is Call<&Fn>); XM,
// the class, the field's name, E for a field; XNE for a null pointer.  The
// label or name of one that is an element of a pack (bElement) has its length
// before it, as nothing else says where it ends.
// [temp.type] 1
//
//////////////////////////////////////////////////////////////////////////
void CCPPTemplateEntities::AppendMangled(CChars* psz, SCPPTemplateEntity* psEntity, bool bElement)
{
	CChars	szName;

	szName.Init();
	psz->Append('X');
	switch (psEntity->eKind)
	{
	case CPPTE_Variable:
		psz->Append(psEntity->psType->IsReference() ? "" : "A");
		mpcUnit->GetMangler()->AppendGlobalLabel(&szName, psEntity->pcVariable);
		break;
	case CPPTE_Function:
		//Its whole label, so N::Fn and M::Fn, a static member and its class's, and two overloads are apart.
		mpcUnit->GetMangler()->AppendFunctionLabel(&szName, psEntity->pcFunction, false);
		break;
	case CPPTE_Field:
		psz->Append('M');
		mpcUnit->GetMangler()->AppendType(psz, psEntity->psType->pcClass->mpsType);
		mpcUnit->GetMangler()->AppendFunctionName(&szName, psEntity->psField->lliName);
		break;
	default:
		psz->Append('N');
		break;
	}
	if (bElement && (szName.Length() > 0))
	{
		psz->Append((int)szName.Length());
	}
	psz->Append(&szName);
	psz->Append('E');
	szName.Kill();
}
