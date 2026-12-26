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
#include "CTReservedWord.h"
#include "CPPLambda.h"
#include "CPPTemplate.h"
#include "CPPMangler.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::Init(CCPPTokeniser* pcTokeniser, CArrayCPPClasses* papcClasses, CMapCPPFunctionsOfNames* pcFunctionsOfNames)
{
	mpcTokeniser = pcTokeniser;
	mpapcClasses = papcClasses;
	mpcFunctionsOfNames = pcFunctionsOfNames;
	mapcUnnamedNamespaces.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::Kill(void)
{
	mapcUnnamedNamespaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first function with the name, of those the unit has declared.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPMangler::FirstOfName(int64 lliName)
{
	SCPPFunctionsOfName*	psOfName;

	psOfName = mpcFunctionsOfNames->Get(lliName);
	return psOfName ? psOfName->pcFirst : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Functions are _name, operators _opName and conversion functions
// _opConvert_Type.  Members are _Class__name, constructors
// _Class__0 and destructors _Class__1; the vtable is _Class__2.  A template
// instance's class is Class__T and its arguments, mangled.  An overloaded member
// has its parameters on the end, as a function that is not a member always does,
// so adding an overload never moves another's label.  The base version of a
// constructor or destructor of a class with virtual bases (bBaseVersion) ends
// __B.  C++ names cannot contain __
// and cannot start with a digit, so none can clash.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendFunctionLabel(CChars* psz, CCPPFunction* pcFunction, bool bBaseVersion)
{
	CChars	szName;
	size	i;
	bool	bPlainName;

	if (pcFunction->mpcCovariantOf)
	{
		//A covariant thunk: its overrider's label and how far it moves the result.
		AppendFunctionLabel(psz, pcFunction->mpcCovariantOf, bBaseVersion);
		psz->Append("__CV");
		psz->Append(pcFunction->miCovariantAdjust);
		return;
	}
	szName.Init();
	if (pcFunction->meKind == CPPFK_Constructor)
	{
		szName.Append('0');
	}
	else if (pcFunction->meKind == CPPFK_Destructor)
	{
		szName.Append('1');
	}
	else
	{
		AppendFunctionName(&szName, pcFunction->mlliName);
		if (pcFunction->mlliName == CPP_CONVERSION_NAME)
		{
			//Conversion functions have no parameters; they differ by what they convert to: opConvert_PKc is operator const char*.
			szName.Append('_');
			AppendType(&szName, pcFunction->mpsReturn);
		}
	}

	//main, and the global operator new and delete the generator calls by name, are just their names.
	bPlainName = !pcFunction->mpcClass && !pcFunction->mpcNamespace && (szName.Equals("main") ||
			((pcFunction->mapsParameters.NumElements() == 1) && (szName.Equals("opNew") || szName.Equals("opNewArray") || szName.Equals("opDelete") || szName.Equals("opDeleteArray"))));
	if (pcFunction->mpcClass)
	{
		AppendClassLabel(psz, pcFunction->mpcClass, szName.Text());
	}
	else
	{
		psz->Append('_');
		if (!pcFunction->mbCLinkage)
		{
			AppendScopeNames(psz, pcFunction->mpcNamespace);
		}
		psz->Append(&szName);
	}
	szName.Kill();

	if (pcFunction->mszArguments.Length() > 0)
	{
		psz->Append("__T");
		psz->Append(&pcFunction->mszArguments);
	}
	if (((!pcFunction->mpcClass && !pcFunction->mpcTemplate) || (pcFunction->mszArguments.Length() > 0) || IsOverloaded(pcFunction)) && !pcFunction->mbCLinkage && !bPlainName)
	{
		//A function that is not a member has its parameters in its label, as units can declare different sets of
		//overloads.  With C linkage it is just its name.  Without parameters it is just its name too (only one such
		//overload can exist), but at global scope it is __Fv, so int F() isn't extern "C" int F(int)'s _F.
		//So does an instance of a function template, as Add<M>(void) and Add<M>(size) are both Add__T_..., and an
		//overloaded member (hand-written assembly calls it by a label that doesn't depend on the order of its
		//overloads); a const one ends in K, a volatile one in V, and one declared & or && in R or O.
		if (pcFunction->mbConstThis)
		{
			psz->Append("__K");
		}
		if (pcFunction->mbVolatileThis)
		{
			psz->Append("__V");
		}
		if (pcFunction->meRefQualifier != CPPRQ_None)
		{
			psz->Append((pcFunction->meRefQualifier == CPPRQ_Rvalue) ? "__O" : "__R");
		}
		if ((pcFunction->mapsParameters.NumElements() > 0) || pcFunction->mbVariadic)
		{
			psz->Append("__F");
			for (i = 0; i < pcFunction->mapsParameters.NumElements(); i++)
			{
				AppendType(psz, pcFunction->mapsParameters.GetPtr(i));
			}
			if (pcFunction->mbVariadic)
			{
				//f(int) and f(int, ...) are different overloads.
				psz->Append('z');
			}
		}
		else if (!pcFunction->mpcClass && !pcFunction->mpcNamespace && (pcFunction->mszArguments.Length() == 0))
		{
			//A C name has no __, so this label can't be one.  [dcl.link] 6
			psz->Append("__Fv");
		}
	}
	if (bBaseVersion)
	{
		psz->Append("__B");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// _name, or _Class__name for a static data member.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendGlobalLabel(CChars* psz, CCPPVariable* pcVariable)
{
	CChars	szName;
	char*	szIdentifier;
	int		iLength;
	int64	lliName;

	lliName = pcVariable->mpcSymbol->mlliName;
	szIdentifier = mpcTokeniser->GetIdentifier(lliName, &iLength);
	if (pcVariable->mpcClass)
	{
		szName.Init(szIdentifier, 0, iLength);
		AppendClassLabel(psz, pcVariable->mpcClass, szName.Text());
		szName.Kill();
	}
	else
	{
		psz->Append('_');
		if (!pcVariable->mbCLinkage)
		{
			AppendScopeNames(psz, pcVariable->mpcSymbol->mpcScope->GetNamespace());
		}
		psz->Append(szIdentifier, iLength);
	}
	if (pcVariable->mszArguments.Length() > 0)
	{
		//A variable template's instance, as a class template's is.
		psz->Append("__T");
		psz->Append(&pcVariable->mszArguments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another function (not a template) of the same class (or none), kind and
// name.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::IsOverloaded(CCPPFunction* pcFunction)
{
	CCPPFunction*	pcOther;

	if (pcFunction->mpcClass && pcFunction->mpcClass->mpsLambda && pcFunction->mpcClass->mpsLambda->bGeneric)
	{
		//A generic lambda's operator() is made for each call's arguments, one after another: its label has its
		//parameters from the first, or a call written before the second was made would name the first by another label.
		return true;
	}
	if (pcFunction->mpcClass && ((pcFunction == pcFunction->mpcClass->mpcCopyAssignment) || (pcFunction == pcFunction->mpcClass->mpcMoveAssignment)))
	{
		//The two the compiler declares, and any the class does, which no list has together.
		return true;
	}
	for (pcOther = FirstOfName(pcFunction->mlliName); pcOther; pcOther = pcOther->mpcNextOfName)
	{
		if ((pcOther != pcFunction) && (pcOther->mpcClass == pcFunction->mpcClass) && (pcOther->meKind == pcFunction->meKind) && !pcOther->mpcTemplate)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__part.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendClassLabel(CChars* psz, CCPPClass* pcClass, const char* szPart)
{
	psz->Append('_');
	AppendClassName(psz, pcClass);
	psz->Append("__");
	psz->Append(szPart);
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__2, the class's vtable (CPP65_VTABLE_LABEL).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendVtableLabel(CChars* psz, CCPPClass* pcClass)
{
	AppendClassLabel(psz, pcClass, CPP65_VTABLE_LABEL);
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__3, the class's type info (CPP65_TYPE_INFO_LABEL).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendTypeInfoLabel(CChars* psz, CCPPClass* pcClass)
{
	AppendClassLabel(psz, pcClass, CPP65_TYPE_INFO_LABEL);
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__4, the class's VTT (CPP65_VTT_LABEL): the vtables its constructors
// and destructor give their bases' base versions.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendVTTLabel(CChars* psz, CCPPClass* pcClass)
{
	AppendClassLabel(psz, pcClass, CPP65_VTT_LABEL);
}


//////////////////////////////////////////////////////////////////////////
//
// _Complete__5_offset_Class, the construction vtable of the pcClass subobject
// at iOffset in a pcComplete (CPP65_CONSTRUCTION_LABEL).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendConstructionVtableLabel(CChars* psz, CCPPClass* pcComplete, CCPPClass* pcClass, int iOffset)
{
	AppendClassLabel(psz, pcComplete, CPP65_CONSTRUCTION_LABEL);
	psz->Append('_');
	psz->Append(iOffset);
	psz->Append('_');
	AppendClassName(psz, pcClass);
}

//////////////////////////////////////////////////////////////////////////
//
// A vtable entry's label: R_Pure for a pure virtual function, else the
// function's, or its thunk's when this is adjusted by iAdjust first: __t
// and the adjustment's negation, or __u and the adjustment when it moves this
// on.  AppendVtableEntry writes the thunk.
//
//////////////////////////////////////////////////////////////////////////
//
// The label of a global, a static data member or a static local (S, its
// number in its function, _ and its name; a shared function's has the
// function's label and __ before it).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendVariableLabel(CChars* psz, CCPPVariable* pcVariable)
{
	if (pcVariable->meStorage == CPPVS_Static)
	{
		AppendStaticLocalLabel(psz, pcVariable, 'S');
		return;
	}
	AppendGlobalLabel(psz, pcVariable);
}


//////////////////////////////////////////////////////////////////////////
//
// The label of a guarded static local's guard: G, its number, _ and its
// name, as its own is S.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendGuardLabel(CChars* psz, CCPPVariable* pcVariable)
{
	AppendStaticLocalLabel(psz, pcVariable, 'G');
}


//////////////////////////////////////////////////////////////////////////
//
// A static local's label of the kind cKind (S its own, G its guard's).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendStaticLocalLabel(CChars* psz, CCPPVariable* pcVariable, char cKind)
{
	char*	szName;
	int		iLength;

	szName = mpcTokeniser->GetIdentifier(pcVariable->mpcSymbol->mlliName, &iLength);
	if (pcVariable->mpcSharedIn)
	{
		//A shared function's: its label, __S and its number in the function.
		AppendFunctionLabel(psz, pcVariable->mpcSharedIn);
		psz->Append("__");
	}
	psz->Append(cKind);
	psz->Append(pcVariable->miOffset);
	psz->Append('_');
	psz->Append(szName, iLength);
}


//////////////////////////////////////////////////////////////////////////
//
// The routine that constructs what szOf labels when the program starts
// (R_Initialise), or with bFinalise destroys it at exit (R_Finalise).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendStartUpLabel(CChars* psz, bool bFinalise, const char* szOf)
{
	psz->Append(bFinalise ? "R_Finalise" : "R_Initialise");
	psz->Append(szOf);
}


//////////////////////////////////////////////////////////////////////////
//
// A global's R_Initialise or R_Finalise, by the unit's number for its
// routines (CCPPUnitData::GetStartUp).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendStartUpLabel(CChars* psz, bool bFinalise, int iNumber)
{
	psz->Append(bFinalise ? "R_Finalise" : "R_Initialise");
	psz->Append(iNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// The exit list node of what szOf labels, which puts it on an exit list
// once it is made.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendExitNodeLabel(CChars* psz, const char* szOf)
{
	psz->Append(szOf);
	psz->Append("__ExitNode");
}


//////////////////////////////////////////////////////////////////////////
//
// The temporary a reference of static storage (szOf) is bound to, or the
// iNumber'th that an object of static storage's reference members are.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendBoundLabel(CChars* psz, const char* szOf, int iNumber)
{
	psz->Append(szOf);
	psz->Append("__Bound");
	if (iNumber > 0)
	{
		psz->Append(iNumber);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type info of a type that isn't a class (a class's is
// AppendTypeInfoLabel's of it): _3 and the type mangled.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendTypeInfoLabel(CChars* psz, SCPP65Type* psType)
{
	psz->Append("_3");
	AppendType(psz, psType);
}


//////////////////////////////////////////////////////////////////////////
//
// The name string of the type info szInfo labels (type_info::name).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendTypeNameLabel(CChars* psz, const char* szInfo)
{
	psz->Append(szInfo);
	psz->Append("__Name");
}


//////////////////////////////////////////////////////////////////////////
//
// The thunk that calls the virtual function in a vtable's slot iSlot
// through a pointer to a member, its vtable pointer at iPointerOffset:
// __vcall_8_3, every class's and unit's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendVirtualCallLabel(CChars* psz, int iPointerOffset, int iSlot)
{
	psz->Append("__vcall_");
	psz->Append(iPointerOffset);
	psz->Append('_');
	psz->Append(iSlot);
}


//////////////////////////////////////////////////////////////////////////
//
// The function that destroys a thrown object of psType.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendThrownDestroyerLabel(CChars* psz, SCPP65Type* psType)
{
	psz->Append("R_DestroyThrown");
	AppendType(psz, psType);
}


//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendVtableEntryLabel(CChars* psz, CCPPFunction* pcFunction, int iAdjust)
{
	if (pcFunction->mbPure)
	{
		psz->Append("R_Pure");
		return;
	}
	AppendFunctionLabel(psz, pcFunction);
	if (iAdjust < 0)
	{
		psz->Append("__t");
		psz->Append(-iAdjust);
	}
	else if (iAdjust > 0)
	{
		//this moved on, to an overrider after the part (in a virtual base's part): __u and the adjustment.
		psz->Append("__u");
		psz->Append(iAdjust);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A name as it is written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendIdentifier(CChars* psz, int64 lliName)
{
	char*	szName;
	int		iLength;

	szName = mpcTokeniser->GetIdentifier(lliName, &iLength);
	psz->Append(szName, iLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Class, or Class__T and the template arguments, after the classes and
// namespaces it is in (Outer__Class), or for a member class template's
// instance after the class that has it.  A class without a name is the
// typedef's that names it for linkage, or else _Unnamed and its number.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendClassName(CChars* psz, CCPPClass* pcClass)
{

	if (pcClass->mpsLambda && !pcClass->mpsLambda->szName.Empty())
	{
		//The closure of a lambda in a function every unit may write: named for the function.
		psz->Append(&pcClass->mpsLambda->szName);
		return;
	}
	if (pcClass->mpcTypedef)
	{
		AppendScopeNames(psz, pcClass->mpcTypedef->mpcScope);
		AppendIdentifier(psz, pcClass->mpcTypedef->mlliName);
		return;
	}
	if (pcClass->IsUnnamed())
	{
		//A class without a name is the unit's own (its labels are local to the object): _Unnamed and a number, which
		//no program's name can be, as a name that starts with _ and a capital is the implementation's.  [global.names] 1
		psz->Append("_Unnamed");
		psz->Append((int)mpapcClasses->Find(pcClass));
		return;
	}
	if (pcClass->mpcTemplate && pcClass->mpcTemplate->mpcPrimary->mpcClass)
	{
		//A member class template's instance is its class's (P<char>::Q<long>), which may be an instance too.
		AppendClassName(psz, pcClass->mpcTemplate->mpcPrimary->mpcClass);
		psz->Append("__");
	}
	else if (pcClass->mpcEnclosing)
	{
		//A class template's instance's member class is its instance's (P<char>::Inner), and one in a class without a name
		//or a local class is that class's.
		AppendClassName(psz, pcClass->mpcEnclosing);
		psz->Append("__");
	}
	else if (pcClass->mpcLocalFunction && pcClass->mpcSpecifier)
	{
		//A local class is its function's (f__T_l's L), as two functions' may share a name.  [class.local]
		AppendLocalScope(psz, pcClass->mpcLocalFunction, pcClass->mpcSpecifier, pcClass->mlliName);
	}
	else if (pcClass->mpcSymbol)
	{
		AppendScopeNames(psz, pcClass->mpcSymbol->mpcScope);
	}
	AppendIdentifier(psz, pcClass->mlliName);
	if (pcClass->mszArguments.Length() > 0)
	{
		psz->Append("__T");
		psz->Append(&pcClass->mszArguments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An enum's own name.  One without a name is the typedef's that names it, or
// else _Unnamed_ and its first enumerator's name, which no other enum in its
// scope has and which is the same in every unit (a class's member is one type
// in them all: [basic.link] 8), or for one without enumerators where it is
// in its unit.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendEnumName(CChars* psz, SCPP65Type* psEnum)
{
	CCPPSyntaxEnumSpecifier*	pcSpecifier;
	CCPPSyntaxEnumerator*		pcFirst;

	if ((psEnum->pcEnum->mlliName >= 0) || psEnum->pcEnumTypedef)
	{
		AppendIdentifier(psz, psEnum->pcEnumTypedef ? psEnum->pcEnumTypedef->mlliName : psEnum->pcEnum->mlliName);
		return;
	}
	psz->Append("_Unnamed_");
	pcSpecifier = (CCPPSyntaxEnumSpecifier*)psEnum->pcEnum->mpcDeclaration;
	pcFirst = (pcSpecifier->macpEnumerators.NumElements() > 0) ? (CCPPSyntaxEnumerator*)pcSpecifier->macpEnumerators.GetPtr(0) : NULL;
	if (pcFirst && pcFirst->mpcSymbol)
	{
		AppendIdentifier(psz, pcFirst->mpcSymbol->mlliName);
	}
	else
	{
		psz->Append((int)pcSpecifier->miFirstToken);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a local class or enum's name follows: its function's label, and
// after the first of its name in the function (in another block) its
// number among them, D1 and on, each followed by __.  Written the same in
// every unit, as a closure's name is (CCPPClosures::NameLambda).
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendLocalScope(CChars* psz, CCPPFunction* pcFunction, CCPPSyntax* pcDeclaration, int64 lliName)
{
	size	uiNumber;

	AppendFunctionLabel(psz, pcFunction, false);
	psz->Append("__");
	uiNumber = 0;
	if (pcFunction->mpcDefinition && LocalTypeNumber(pcFunction->mpcDefinition, pcDeclaration, lliName, &uiNumber) && (uiNumber > 0))
	{
		psz->Append('D');
		psz->Append((int)uiNumber);
		psz->Append("__");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcDeclaration is in pcNode, with *puiNumber the classes and enums
// named lliName defined before it (in the order they are written), or the
// enums without a name for -1.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::LocalTypeNumber(CCPPSyntax* pcNode, CCPPSyntax* pcDeclaration, int64 lliName, size* puiNumber)
{
	CCPPSymbol*	pcSymbol;
	size		i;

	if (!pcNode)
	{
		return false;
	}
	if (pcNode == pcDeclaration)
	{
		return true;
	}
	pcSymbol = NULL;
	if (pcNode->GetKind() == CPPS_ClassSpecifier)
	{
		pcSymbol = ((CCPPSyntaxClassSpecifier*)pcNode)->mpcSymbol;
	}
	else if (pcNode->GetKind() == CPPS_EnumSpecifier)
	{
		pcSymbol = ((CCPPSyntaxEnumSpecifier*)pcNode)->mpcSymbol;
		*puiNumber += (!pcSymbol && (lliName < 0)) ? 1 : 0;
	}
	if (pcSymbol && (pcSymbol->mlliName == lliName))
	{
		(*puiNumber)++;
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		if (LocalTypeNumber(pcNode->GetChild(i), pcDeclaration, lliName, puiNumber))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The named classes and namespaces pcScope is in, outermost first, each
// followed by __, so N::Outer::Inner's class is N__Outer__Inner and two
// Inners (of different classes) have different labels.  A namespace without
// a name is Unnamed and its number, so what it declares doesn't clash with
// the same name outside it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendScopeNames(CChars* psz, CCPPScope* pcScope)
{
	CCPPSymbol*	pcOwner;
	size		uiUnnamed;

	if (!pcScope || ((pcScope->meKind != CPPSC_Class) && (pcScope->meKind != CPPSC_Namespace)))
	{
		return;
	}
	pcOwner = pcScope->mpcOwner;
	AppendScopeNames(psz, pcScope->mpcParent);
	if (pcOwner && (pcOwner->mlliName >= 0))
	{
		AppendIdentifier(psz, pcOwner->mlliName);
		psz->Append("__");
	}
	else if (pcScope->IsUnnamedNamespace())
	{
		uiUnnamed = mapcUnnamedNamespaces.Find(pcScope);
		if (uiUnnamed == ARRAY_ELEMENT_NOT_FOUND)
		{
			uiUnnamed = mapcUnnamedNamespaces.NumElements();
			mapcUnnamedNamespaces.Add(pcScope);
		}
		//_Unnamed, as an unnamed class is: namespace Unnamed0 is another namespace.
		psz->Append("_Unnamed");
		psz->Append((int)uiUnnamed);
		psz->Append("__");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function's name: its identifier, op and the operator's name, or
// opLiteral and a literal operator's suffix.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendFunctionName(CChars* psz, int64 lliName)
{

	if (lliName == CPP_CONVERSION_NAME)
	{
		psz->Append("opConvert");
		return;
	}
	if (lliName == CPP_DELETING_NAME)
	{
		psz->Append("opDeleting");
		return;
	}
	if (CPP_IS_LITERAL_NAME(lliName))
	{
		//operator "" _k is opLiteral_k.
		psz->Append("opLiteral");
		AppendIdentifier(psz, CPP_LITERAL_SUFFIX(lliName));
		return;
	}
	if (lliName < 0)
	{
		psz->Append("op");
		psz->Append(GetOperatorLabel(lliName));
		return;
	}
	AppendIdentifier(psz, lliName);
}


//////////////////////////////////////////////////////////////////////////
//
// Types in labels, the Itanium codes: v void, b bool, c char, a signed char, h
// unsigned char, w wchar_t, Ds char16_t, Di char32_t, s short, t unsigned short,
// i int, j unsigned, l long, m unsigned long, x long long, y unsigned long long
// (each its type's, however wide), f float, d double,
// e long double, P pointer, R reference, O rvalue reference (T&&), A count _
// array, F return parameters E function, and C, the length and the label of a class.  A volatile type starts
// with V and a const one with K (VK both): const char* is PKc, const T& RK.
//
//////////////////////////////////////////////////////////////////////////
void CCPPMangler::AppendType(CChars* psz, SCPP65Type* psType)
{
	CChars	szClass;
	size	i;

	if (psType->bVolatile)
	{
		psz->Append('V');
	}
	if (psType->bConst)
	{
		psz->Append('K');
	}
	switch (psType->eKind)
	{
	case CPP65TK_Void:
		psz->Append('v');
		break;
	case CPP65TK_Bool:
		psz->Append('b');
		break;
	case CPP65TK_NullPointer:
		//std::nullptr_t, as the Itanium ABI has it.
		psz->Append("Dn");
		break;
	case CPP65TK_Integer:
		if (psType->pcEnum)
		{
			//An instance's enum is its own, named for its class or function (S<long>::E, an enum local to f<long>), so
			//instances' functions and template arguments differ.  [temp.inst] 1
			szClass.Init();
			if (psType->pcEnumClass)
			{
				AppendClassName(&szClass, psType->pcEnumClass);
				szClass.Append("__");
			}
			else if (psType->pcEnumFunction && psType->pcEnum->mpcDeclaration)
			{
				AppendLocalScope(&szClass, psType->pcEnumFunction, psType->pcEnum->mpcDeclaration, psType->pcEnum->mlliName);
			}
			else
			{
				AppendScopeNames(&szClass, psType->pcEnum->mpcScope);
			}
			AppendEnumName(&szClass, psType);
			psz->Append('N');
			psz->Append((int)szClass.Length());
			psz->Append(&szClass);
			szClass.Kill();
			break;
		}
		switch (psType->eInteger)
		{
		case CPP65IK_Char:				psz->Append('c');		break;
		case CPP65IK_SignedChar:			psz->Append('a');		break;
		case CPP65IK_UnsignedChar:			psz->Append('h');		break;
		case CPP65IK_WChar:				psz->Append('w');		break;
		case CPP65IK_Char16:				psz->Append("Ds");		break;
		case CPP65IK_Char32:				psz->Append("Di");		break;
		case CPP65IK_Short:				psz->Append('s');		break;
		case CPP65IK_UnsignedShort:			psz->Append('t');		break;
		case CPP65IK_Int:				psz->Append('i');		break;
		case CPP65IK_UnsignedInt:			psz->Append('j');		break;
		case CPP65IK_Long:				psz->Append('l');		break;
		case CPP65IK_UnsignedLong:			psz->Append('m');		break;
		case CPP65IK_LongLong:			psz->Append('x');		break;
		case CPP65IK_UnsignedLongLong:		psz->Append('y');		break;
		default:						psz->Append(psType->bSigned ? 'i' : 'j');	break;
		}
		break;
	case CPP65TK_Float:
		psz->Append((psType->iBytes == 4) ? 'f' : (psType->bLongDouble ? 'e' : 'd'));
		break;
	case CPP65TK_Pointer:
		psz->Append('P');
		AppendType(psz, psType->psBase);
		break;
	case CPP65TK_Reference:
		psz->Append(psType->bRvalue ? 'O' : 'R');
		AppendType(psz, psType->psBase);
		break;
	case CPP65TK_Array:
		psz->Append('A');
		psz->Append(psType->iCount);
		psz->Append('_');
		AppendType(psz, psType->psBase);
		break;
	case CPP65TK_Function:
		if (psType->bVolatileFunction)
		{
			psz->Append('V');
		}
		psz->Append(psType->bConstFunction ? "KF" : "F");
		AppendType(psz, psType->psBase);
		for (i = 0; i < psType->papsParameters->NumElements(); i++)
		{
			AppendType(psz, psType->papsParameters->GetPtr(i));
		}
		if (psType->bVariadic)
		{
			psz->Append('z');
		}
		psz->Append('E');
		break;
	case CPP65TK_Class:
		szClass.Init();
		AppendClassName(&szClass, psType->pcClass);
		psz->Append('C');
		psz->Append((int)szClass.Length());
		psz->Append(&szClass);
		szClass.Kill();
		break;
	case CPP65TK_MemberPointer:
		psz->Append('M');
		AppendType(psz, psType->pcClass->mpsType);
		AppendType(psz, psType->psBase);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The operator's part of a label: _Class__opIndex for operator[].
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPMangler::GetOperatorLabel(int64 lliName)
{
	ECppTokens	eToken;
	bool		bArray;

	bArray = lliName <= CPP_ARRAY_OPERATOR_NAME(0);
	eToken = (ECppTokens)((bArray ? CPP_ARRAY_OPERATOR_NAME(0) : CPP_OPERATOR_NAME(0)) - lliName);
	switch (eToken)
	{
	case CT_OpenSquareBracket:			return "Index";
	case CT_OpenRoundBracket:			return "Call";
	case CT_Add:						return "Add";
	case CT_Subtract:					return "Subtract";
	case CT_Multiply:					return "Multiply";
	case CT_Divide:						return "Divide";
	case CT_Modulus:					return "Modulus";
	case CT_BitwiseAnd:					return "And";
	case CT_BitwiseOr:					return "Or";
	case CT_BitwiseXor:					return "Xor";
	case CT_BitwiseNot:					return "Not";
	case CT_LogicalNot:					return "LogicalNot";
	case CT_LogicalAnd:					return "LogicalAnd";
	case CT_LogicalOr:					return "LogicalOr";
	case CT_LeftShift:					return "ShiftLeft";
	case CT_RightShift:					return "ShiftRight";
	case CT_Assignment:					return "Assign";
	case CT_AssignmentAdd:				return "AddAssign";
	case CT_AssignmentSubtract:			return "SubtractAssign";
	case CT_AssignmentMultiply:			return "MultiplyAssign";
	case CT_AssignmentDivide:			return "DivideAssign";
	case CT_AssignmentModulus:			return "ModulusAssign";
	case CT_AssignmentBitwiseAnd:		return "AndAssign";
	case CT_AssignmentBitwiseOr:		return "OrAssign";
	case CT_AssignmentBitwiseXor:		return "XorAssign";
	case CT_AssignmentLeftShift:		return "ShiftLeftAssign";
	case CT_AssignmentRightShift:		return "ShiftRightAssign";
	case CT_EqualTo:					return "Equal";
	case CT_NotEqualTo:					return "NotEqual";
	case CT_LessThan:					return "Less";
	case CT_LessThanEqualTo:			return "LessEqual";
	case CT_GreaterThan:				return "Greater";
	case CT_GreaterThanEqualTo:			return "GreaterEqual";
	case CT_Increment:					return "Increment";
	case CT_Decrement:					return "Decrement";
	case CT_MemberByPointer:			return "Arrow";
	case CT_MemberByPointerFunctionPointerIndirection:	return "ArrowMember";
	case CT_Comma:						return "Comma";
	case CT_new:						return bArray ? "NewArray" : "New";
	case CT_delete:						return bArray ? "DeleteArray" : "Delete";
	default:							return "Operator";		//ParseOperatorName takes no other token.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The length of the name a C or N type code has at uiAt (its digits), and
// where the name starts (*puiName); 0 if there are no digits or the name
// runs past uiLength.
//
//////////////////////////////////////////////////////////////////////////
size CCPPMangler::FindTypeCodeLength(const char* szCodes, size uiLength, size uiAt, size* puiName)
{
	size	uiCount;
	size	i;

	uiCount = 0;
	for (i = uiAt; (i < uiLength) && (szCodes[i] >= '0') && (szCodes[i] <= '9'); i++)
	{
		uiCount = (uiCount * 10) + (size)(szCodes[i] - '0');
	}
	if ((i == uiAt) || (uiCount == 0) || (i + uiCount > uiLength))
	{
		return 0;
	}
	*puiName = i;
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The type AppendType wrote at *puiAt passed over; false, *puiAt anywhere,
// if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::SkipTypeCode(const char* szCodes, size uiLength, size* puiAt)
{
	size	uiName;
	size	uiCount;
	char	c;

	while ((*puiAt < uiLength) && ((szCodes[*puiAt] == 'V') || (szCodes[*puiAt] == 'K')))
	{
		(*puiAt)++;
	}
	if (*puiAt >= uiLength)
	{
		return false;
	}
	c = szCodes[(*puiAt)++];
	switch (c)
	{
	case 'v':	case 'b':	case 'c':	case 'a':	case 'h':	case 'w':	case 's':	case 't':
	case 'i':	case 'j':	case 'l':	case 'm':	case 'x':	case 'y':	case 'f':	case 'd':	case 'e':
		return true;
	case 'D':
		if ((*puiAt < uiLength) && ((szCodes[*puiAt] == 's') || (szCodes[*puiAt] == 'i') || (szCodes[*puiAt] == 'n')))
		{
			(*puiAt)++;
			return true;
		}
		return false;
	case 'P':
	case 'R':
	case 'O':
		return SkipTypeCode(szCodes, uiLength, puiAt);
	case 'A':
		while ((*puiAt < uiLength) && (szCodes[*puiAt] >= '0') && (szCodes[*puiAt] <= '9'))
		{
			(*puiAt)++;
		}
		if ((*puiAt >= uiLength) || (szCodes[*puiAt] != '_'))
		{
			return false;
		}
		(*puiAt)++;
		return SkipTypeCode(szCodes, uiLength, puiAt);
	case 'F':
		//Its return type, its parameters, z if it is variadic, and E.
		if (!SkipTypeCode(szCodes, uiLength, puiAt))
		{
			return false;
		}
		while ((*puiAt < uiLength) && (szCodes[*puiAt] != 'E'))
		{
			if (szCodes[*puiAt] == 'z')
			{
				(*puiAt)++;
			}
			else if (!SkipTypeCode(szCodes, uiLength, puiAt))
			{
				return false;
			}
		}
		if (*puiAt >= uiLength)
		{
			return false;
		}
		(*puiAt)++;
		return true;
	case 'C':
	case 'N':
		uiCount = FindTypeCodeLength(szCodes, uiLength, *puiAt, &uiName);
		if (uiCount == 0)
		{
			return false;
		}
		*puiAt = uiName + uiCount;
		return true;
	case 'M':
		return SkipTypeCode(szCodes, uiLength, puiAt) && SkipTypeCode(szCodes, uiLength, puiAt);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What an X, XA, XM or Y template argument names (a label, a function's
// name, a member's name, a template's scopes and name) and its E, passed
// over: to the first E after which the arguments go on or end (at
// uiLength, or "__"), as a name can have an E in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::SkipArgumentEntity(const char* szArguments, size uiLength, size* puiAt)
{
	size	i;

	for (i = *puiAt; i < uiLength; i++)
	{
		if ((szArguments[i] == 'E') && ((i + 1 == uiLength) || (szArguments[i + 1] == '_')))
		{
			*puiAt = i + 1;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An X, XA, XM or XN template argument at *puiAt and its E passed over: in
// a pack its label or name has its length before it, which no label or name
// starts with.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::SkipNamedArgument(const char* szArguments, size uiLength, size* puiAt)
{
	size	uiName;
	char	c;

	(*puiAt)++;
	c = (*puiAt < uiLength) ? szArguments[*puiAt] : 0;
	if ((c == 'N') && (*puiAt + 1 < uiLength) && (szArguments[*puiAt + 1] == 'E'))
	{
		*puiAt += 2;
		return true;
	}
	*puiAt += ((c == 'A') || (c == 'M')) ? 1 : 0;
	if ((c == 'M') && !SkipTypeCode(szArguments, uiLength, puiAt))
	{
		return false;
	}
	if ((*puiAt >= uiLength) || (szArguments[*puiAt] < '0') || (szArguments[*puiAt] > '9'))
	{
		return SkipArgumentEntity(szArguments, uiLength, puiAt);
	}
	for (uiName = 0; (*puiAt < uiLength) && (szArguments[*puiAt] >= '0') && (szArguments[*puiAt] <= '9') && (uiName < uiLength); (*puiAt)++)
	{
		uiName = uiName * 10 + (szArguments[*puiAt] - '0');
	}
	if ((uiName >= uiLength - *puiAt) || (szArguments[*puiAt + uiName] != 'E'))
	{
		return false;
	}
	*puiAt += uiName + 1;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A template instance's arguments (a class's or a function's mszArguments,
// written after "__T") at *puiAt passed over: each "_" and a type, L and a
// value, X, XA, XM or XN and what it names, Y and a template, or J, a
// pack, and E.  They end at uiLength or the "__" of what follows them.
// False if there are none or they aren't these.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::SkipTemplateArguments(const char* szArguments, size uiLength, size* puiAt)
{
	size	uiStart;
	char	c;

	uiStart = *puiAt;
	while ((*puiAt + 1 < uiLength) && (szArguments[*puiAt] == '_') && (szArguments[*puiAt + 1] != '_'))
	{
		(*puiAt)++;
		c = szArguments[*puiAt];
		if (c == 'L')
		{
			(*puiAt)++;
			if ((*puiAt < uiLength) && (szArguments[*puiAt] == 'n'))
			{
				(*puiAt)++;
			}
			if ((*puiAt >= uiLength) || (szArguments[*puiAt] < '0') || (szArguments[*puiAt] > '9'))
			{
				return false;
			}
			while ((*puiAt < uiLength) && (szArguments[*puiAt] >= '0') && (szArguments[*puiAt] <= '9'))
			{
				(*puiAt)++;
			}
		}
		else if (c == 'X')
		{
			if (!SkipNamedArgument(szArguments, uiLength, puiAt))
			{
				return false;
			}
		}
		else if (c == 'Y')
		{
			(*puiAt)++;
			if (!SkipArgumentEntity(szArguments, uiLength, puiAt))
			{
				return false;
			}
		}
		else if (c == 'J')
		{
			//A pack: types, values each L, the value and E, and X arguments; then E.
			(*puiAt)++;
			while ((*puiAt < uiLength) && (szArguments[*puiAt] != 'E'))
			{
				if (szArguments[*puiAt] == 'L')
				{
					for ((*puiAt)++; (*puiAt < uiLength) && (szArguments[*puiAt] != 'E'); (*puiAt)++)
					{
					}
					(*puiAt)++;
				}
				else if (!((szArguments[*puiAt] == 'X') ? SkipNamedArgument(szArguments, uiLength, puiAt) : SkipTypeCode(szArguments, uiLength, puiAt)))
				{
					return false;
				}
			}
			if (*puiAt >= uiLength)
			{
				return false;
			}
			(*puiAt)++;
		}
		else if (!SkipTypeCode(szArguments, uiLength, puiAt))
		{
			return false;
		}
	}
	return (*puiAt > uiStart) && ((*puiAt == uiLength) || ((*puiAt + 1 < uiLength) && (szArguments[*puiAt] == '_') && (szArguments[*puiAt + 1] == '_')));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a part of a label that starts at uiAt ends: at the next "__" (not
// one at uiAt, so a name that starts with _, _Unnamed3, is one part), or
// at uiLength.
//
//////////////////////////////////////////////////////////////////////////
size CCPPMangler::FindLabelPartEnd(const char* szLabel, size uiLength, size uiAt)
{
	size	i;

	for (i = uiAt + 1; i + 1 < uiLength; i++)
	{
		if ((szLabel[i] == '_') && (szLabel[i + 1] == '_'))
		{
			return i;
		}
	}
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the part at uiAt is a function's parameters, the label's last
// part or the last but a __B: F and their types (z after them for ...),
// or Fv.  *puiEnd is where they end.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::IsParametersPart(const char* szLabel, size uiLength, size uiAt, size* puiEnd, bool* pbVariadic)
{
	size	i;

	if ((uiAt >= uiLength) || (szLabel[uiAt] != 'F'))
	{
		return false;
	}
	*pbVariadic = false;
	i = uiAt + 1;
	if ((i < uiLength) && (szLabel[i] == 'v') && ((i + 1 == uiLength) || ((i + 4 == uiLength) && (memcmp(&szLabel[i + 1], "__B", 3) == 0))))
	{
		*puiEnd = i + 1;
		return true;
	}
	while ((i < uiLength) && (szLabel[i] != 'z') && !((i + 3 == uiLength) && (memcmp(&szLabel[i], "__B", 3) == 0)))
	{
		if (!SkipTypeCode(szLabel, uiLength, &i))
		{
			return false;
		}
	}
	if ((i < uiLength) && (szLabel[i] == 'z'))
	{
		*pbVariadic = true;
		i++;
	}
	if ((i == uiAt + 1) && !*pbVariadic)
	{
		return false;
	}
	*puiEnd = i;
	return (i == uiLength) || ((i + 3 == uiLength) && (memcmp(&szLabel[i], "__B", 3) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A function's label read back into its parts (SCPPFunctionLabel), as
// AppendFunctionLabel writes them: its scopes and its name, then from its
// end back, __B, its parameters, __R or __O, __V, __K and its template
// arguments, those it has.  False if it isn't a function's label.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPMangler::ReadFunctionLabel(const char* szLabel, size uiLength, SCPPFunctionLabel* psDest)
{
	size	auiStarts[64];
	size	auiEnds[64];
	size	uiParts;
	size	uiAt;
	size	uiEnd;
	size	uiParametersEnd;
	size	uiLast;
	bool	bVariadic;
	bool	bParameters;
	char	c;

	memset(psDest, 0, sizeof(SCPPFunctionLabel));
	if ((uiLength < 2) || (szLabel[0] != '_'))
	{
		return false;
	}

	//Its parts: each to the next "__", but template arguments and parameters to where they end (their class names can
	//have "__" in them).
	uiParts = 0;
	bParameters = false;
	bVariadic = false;
	uiParametersEnd = 0;
	for (uiAt = 1; uiAt < uiLength; uiAt = uiEnd + 2)
	{
		if (uiParts == 64)
		{
			return false;
		}
		uiEnd = uiAt + 1;
		if ((uiAt + 1 < uiLength) && (szLabel[uiAt] == 'T') && (szLabel[uiAt + 1] == '_') && SkipTemplateArguments(szLabel, uiLength, &uiEnd))
		{
			//Template arguments, a class's or the function's.
		}
		else if ((uiParts > 0) && IsParametersPart(szLabel, uiLength, uiAt, &uiEnd, &bVariadic))
		{
			bParameters = true;
			uiParametersEnd = uiEnd;
		}
		else
		{
			uiEnd = FindLabelPartEnd(szLabel, uiLength, uiAt);
		}
		auiStarts[uiParts] = uiAt;
		auiEnds[uiParts] = uiEnd;
		uiParts++;
		if (uiEnd >= uiLength)
		{
			break;
		}
	}

	//From the end back.
	uiLast = uiParts;
	if ((uiLast > 1) && (auiEnds[uiLast - 1] - auiStarts[uiLast - 1] == 1) && (szLabel[auiStarts[uiLast - 1]] == 'B'))
	{
		psDest->bBaseVersion = true;
		uiLast--;
	}
	if ((uiLast > 1) && bParameters && (auiEnds[uiLast - 1] == uiParametersEnd))
	{
		psDest->bParameters = true;
		psDest->bVariadic = bVariadic;
		psDest->uiParameters = auiStarts[uiLast - 1] + 1;
		psDest->uiParametersEnd = uiParametersEnd - (bVariadic ? 1 : 0);
		if ((psDest->uiParametersEnd == psDest->uiParameters + 1) && (szLabel[psDest->uiParameters] == 'v'))
		{
			psDest->uiParametersEnd = psDest->uiParameters;
		}
		uiLast--;
	}
	if ((uiLast > 1) && (auiEnds[uiLast - 1] - auiStarts[uiLast - 1] == 1))
	{
		c = szLabel[auiStarts[uiLast - 1]];
		if ((c == 'R') || (c == 'O'))
		{
			psDest->cReference = c;
			uiLast--;
		}
	}
	if ((uiLast > 1) && (auiEnds[uiLast - 1] - auiStarts[uiLast - 1] == 1) && (szLabel[auiStarts[uiLast - 1]] == 'V'))
	{
		psDest->bVolatile = true;
		uiLast--;
	}
	if ((uiLast > 1) && (auiEnds[uiLast - 1] - auiStarts[uiLast - 1] == 1) && (szLabel[auiStarts[uiLast - 1]] == 'K'))
	{
		psDest->bConst = true;
		uiLast--;
	}
	if ((uiLast > 1) && (szLabel[auiStarts[uiLast - 1]] == 'T') && (szLabel[auiStarts[uiLast - 1] + 1] == '_'))
	{
		psDest->uiArguments = auiStarts[uiLast - 1] + 1;
		psDest->uiArgumentsEnd = auiEnds[uiLast - 1];
		uiLast--;
	}
	if (uiLast == 0)
	{
		return false;
	}
	psDest->uiName = auiStarts[uiLast - 1];
	psDest->uiNameEnd = auiEnds[uiLast - 1];
	if (psDest->uiArgumentsEnd == 0)
	{
		psDest->uiArguments = psDest->uiNameEnd;
		psDest->uiArgumentsEnd = psDest->uiNameEnd;
	}
	if (!psDest->bParameters)
	{
		psDest->uiParameters = psDest->uiNameEnd;
		psDest->uiParametersEnd = psDest->uiNameEnd;
	}
	psDest->uiScopes = 1;
	psDest->uiScopesEnd = (uiLast > 1) ? auiEnds[uiLast - 2] : 1;
	return true;
}

