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
#ifndef __C_P_P_SYMBOL_H__
#define __C_P_P_SYMBOL_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayTemplatePtr.h"


enum ECPPSymbolKind
{
	CPPSK_Namespace,
	CPPSK_Class,
	CPPSK_Enum,
	CPPSK_Typedef,
	CPPSK_ClassTemplate,
	CPPSK_AliasTemplate,
	CPPSK_TypeParameter,
	CPPSK_Function,
	CPPSK_FunctionTemplate,
	CPPSK_Variable,
	CPPSK_Field,
	CPPSK_Parameter,
	CPPSK_ValueParameter,		//A non-type template parameter.
	CPPSK_Enumerator,
	CPPSK_Label,
	CPPSK_BuiltinType,			//Compiler types with identifier names, like __builtin_va_list.
	CPPSK_VariableTemplate,		//template<class T> T pi = T(3);  [temp] 1
	CPPSK_TemplateTemplateParameter,	//template<template<class> class C> ...: C, bound to a class template.  [temp.param] 1
	CPPSK_Macro,				//A preprocessor macro: only the index has these (CCPPIndex::GatherMacros), keyed "#NAME".
};


//Whether a symbol of the kind is a class (or a class template), a class or an enum, a function (or a function
//template), or a variable of any sort (a field or a parameter too; not a template's value parameter): what the IDE and
//its index ask most of a kind.
inline bool IsCPPClassKind(int iKind) { return (iKind == CPPSK_Class) || (iKind == CPPSK_ClassTemplate); }
inline bool IsCPPClassOrEnumKind(int iKind) { return IsCPPClassKind(iKind) || (iKind == CPPSK_Enum); }
inline bool IsCPPFunctionKind(int iKind) { return (iKind == CPPSK_Function) || (iKind == CPPSK_FunctionTemplate); }
inline bool IsCPPVariableKind(int iKind) { return (iKind == CPPSK_Variable) || (iKind == CPPSK_Field) || (iKind == CPPSK_Parameter); }

//Whether a symbol of the kind is a type a program declares: a class, an enum or a typedef, or a template of one
//(IsCPPTypeNameKind); and whether its name alone is a type, with no template arguments to come (IsCPPPlainTypeKind).
inline bool IsCPPTypeNameKind(int iKind) { return IsCPPClassOrEnumKind(iKind) || (iKind == CPPSK_Typedef) || (iKind == CPPSK_AliasTemplate); }
inline bool IsCPPPlainTypeKind(int iKind) { return (iKind == CPPSK_Class) || (iKind == CPPSK_Enum) || (iKind == CPPSK_Typedef); }


class CCPPScope;
class CCPPSyntax;
class CCPPSyntaxDeclSpecifiers;


//A declared name.  Names are resolved while parsing so the parser can tell types from values.  [basic.lookup]
class CCPPSymbol;
class CCPPScope;
class CCPPSyntaxLazyDeclaration;


//Parses a lazy header declaration when one of its names is first looked up (CCPPParser).
class CCPPLazyLoader
{
public:
	virtual void	LoadLazy(CCPPScope* pcScope, int64 lliName) =0;
};


class CCPPSymbol
{
public:
	int64			mlliName;
	ECPPSymbolKind	meKind;
	CCPPSyntax*		mpcDeclaration;		//The first declaration.
	CCPPScope*		mpcScope;			//The scope the name is declared in.
	CCPPScope*		mpcMembers;			//The members of a namespace, class or enum, or of the class a typedef names.
	CCPPSymbol*		mpcNext;			//Another declaration of the name in the same scope, such as an overload.
	CCPPSyntaxLazyDeclaration*	mpcLazy;	//A header declaration not parsed yet: this symbol stands for its name.
	CCPPLazyLoader*	mpcLoader;	//Parses mpcLazy.

	void	Init(int64 lliName, ECPPSymbolKind eKind, CCPPSyntax* pcDeclaration, CCPPScope* pcScope);
	bool	IsType(void) const;
	bool	IsTemplate(void) const;
	bool	IsTemplateParameter(void) const;
	bool	HasTemplate(void);
	bool	IsNamespace(void) const;
	bool	IsClass(void) const;
	bool	IsFunction(void) const;
	CCPPSyntaxDeclSpecifiers*	DeclSpecifiers(void) const;
};


typedef CArrayTemplatePtr<CCPPSymbol>	CArrayCPPSymbols;


#endif // __C_P_P_SYMBOL_H__

