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
#ifndef __C_P_P_DECLARATORS_H__
#define __C_P_P_DECLARATORS_H__
#include "CPPSyntaxes.h"
#include "CPPSymbol.h"
#include "CPP65Type.h"


class CCPPUnit;
class CCPPDiagnostics;
struct SCPPBinding;


//What a type is, as far as what a declarator may make of it goes.
enum ECPPTypeForm
{
	CPPTF_Object,		//A number, a pointer, an enum or a class; and what isn't known.
	CPPTF_Void,
	CPPTF_Reference,
	CPPTF_Array,
	CPPTF_Function,
};


//Turns what a declaration says into a type: the specifiers give the type it starts from (int, a class, a
//typedef, a template parameter's argument), and the declarator makes pointers, references, arrays and functions
//of it.  It asks the unit what a name is and where the compiler is; it keeps nothing itself.
class CCPPDeclarators
{
protected:
	CCPPUnit*		mpcUnit;
	CCPPDiagnostics*	mpcDiagnostics;	//Where its errors go: the unit's.

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	SCPP65Type*				GetType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser = NULL);
	SCPP65Type*				GetParameterType(CCPPSyntaxParameter* pcParameter);
	SCPP65Type*				GetDeclaratorType(SCPP65Type* psType, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser, CCPPSyntaxFunctionSuffix* pcFunction = NULL);
	SCPP65Type*				CompletedArray(SCPP65Type* psType, CCPPSyntax* pcInitialiser);
	bool					DeclaresNoObject(CCPPSyntaxDeclarator* pcDeclarator);
	SCPP65Type*				GetDeclaredFunctionType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator);
	SCPP65Type*				GetFunctionType(SCPP65Type* psReturn, CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntax* pcNode);
	bool					GetParameterTypes(CCPPSyntaxFunctionSuffix* pcSuffix, CArrayCPP65Types* papsTypes, CArraySyntax* papcDefaults);
	bool					ParameterDeclares(CCPPSyntaxParameter* pcParameter, CArrayCPP65Types* papsTypes);
	bool					IsWholeVoid(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntaxParameter* pcParameter);
	ECPPTypeForm			FormOf(SCPP65Type* psType);
	bool					IsReturnable(ECPPTypeForm eReturn, CCPPSyntax* pcNode);
	bool					CheckPointer(ECPPTypeForm eForm, CCPPSyntaxDeclarator* pcDeclarator, size uiPointer, CCPPSyntax* pcNode);
	bool					CheckElement(ECPPTypeForm eElement, CCPPSyntax* pcNode);
	bool					CheckForm(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, ECPPTypeForm* peForm);
	bool					CheckFunctionForm(CCPPSyntaxFunctionSuffix* pcSuffix, CCPPSyntax* pcNode, ECPPTypeForm* peReturn);
	ECPPTypeForm			BaseForm(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntax* pcNode);
	bool					CheckBounds(CCPPSyntaxDeclarator* pcDeclarator);
	int						GetInitialiserCount(CCPPSyntax* pcInitialiser, SCPP65Type* psElement);
	SCPP65Type*				GetBaseType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntax* pcNode);
	bool					IsAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	bool					IsDecltypeAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	SCPP65Type*				AutoType(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, CCPPSyntax* pcInitialiser);
	SCPP65Type*				DeduceAuto(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcInitialiser, CCPPSyntax* pcNode);
	SCPP65Type*				AliasTemplateType(CCPPSyntaxName* pcName, CCPPSyntax* pcNode, SCPPBinding* psParameter = NULL);
	SCPP65Type*				AliasArgumentsType(CCPPSyntaxNameComponent* pcComponent, CCPPSymbol* pcAliasSymbol, CCPPTemplateArguments* pcOuter, CCPPSyntax* pcNode);
	SCPP65Type*				NamedType(CCPPSyntaxName* pcName, CCPPSyntax* pcNode);
	SCPP65Type*				NamedEnumType(CCPPSyntaxName* pcName, CCPPSymbol* pcSymbol, CCPPSyntax* pcNode);
	SCPP65Type*				UnderlyingType(CCPPSyntax* pcOperand, CCPPSyntax* pcNode);
	SCPP65Type*				DecltypeType(CCPPSyntax* pcOperand);
	SCPP65Type*				OperandType(CCPPSyntax* pcOperand);
	SCPP65Type*				EntityType(CCPPSyntax* pcOperand);
	SCPP65Type*				GetTypeIdType(CCPPSyntaxTypeId* pcTypeId);
	SCPP65Type*				GetSymbolType(CCPPSymbol* pcSymbol, CCPPSyntax* pcNode);
};


#endif // __C_P_P_DECLARATORS_H__
