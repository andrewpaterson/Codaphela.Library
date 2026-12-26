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
#ifndef __C_P_P_PACKS_H__
#define __C_P_P_PACKS_H__
#include "BaseLib/ArraySize.h"
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "CPPSyntaxes.h"
#include "CPPTemplate.h"


class CCPPUnit;
class CCPPDiagnostics;
class CCPPContext;
class CCPPDeclarators;
class CCPPSyntaxTree;
class CCPPConstantFolder;
class CCPPFunction;
class CCPPSymbol;
struct SCPP65Type;
struct SCPPBinding;


typedef CArrayTemplatePtr<CArrayCPP65Types>	CArrayCPPPacks;
typedef CArrayTemplatePtr<CArrayCPPTemplateValues>	CArrayCPPValuePacks;


//A template parameter pack's element as a parameter of its own (CCPPPacks::PackElement), in the bindings it is bound
//in; or a function parameter pack's as a variable of its own (FunctionPackElement), in the function it is of.
struct SCPPPackElement
{
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcFunction;
	CCPPSymbol*				pcPack;
	size					uiIndex;
	CCPPSymbol*				pcElement;
};


typedef CArrayTemplate<SCPPPackElement>	CArrayCPPPackElements;


//An argument list with its pack expansions expanded, for the bindings and function it was expanded in
//(CCPPPacks::ExpandArguments).  papcExpanded is NULL if it couldn't be.
struct SCPPExpandedArguments
{
	CArraySyntax*			papcArguments;
	CCPPTemplateArguments*	pcBindings;
	CCPPFunction*			pcIn;
	CArraySyntax*			papcExpanded;
};


typedef CArrayTemplate<SCPPExpandedArguments>	CArrayCPPExpandedArgumentLists;


//Parameter packs (CCPPUnit::GetPacks): the lists bound to them, their elements as parameters and variables of their own,
//and the patterns, argument lists and template argument lists that expand them.  [temp.variadic]
class CCPPPacks
{
protected:
	CCPPUnit*						mpcUnit;
	CCPPDiagnostics*				mpcDiagnostics;
	CCPPContext*					mpcContext;
	CCPPDeclarators*				mpcDeclarators;
	CCPPSyntaxTree*					mpcTree;
	CCPPConstantFolder*				mpcFolder;
	CArrayCPPPacks					mapapsPacks;			//The packs' types (NewPack).
	CArrayCPPValuePacks				mapasPacks;				//The non-type packs' values (NewValuePack).
	CArrayCPPSymbols				mapcPackSymbols;		//The symbols made for function and template parameter packs' elements.
	CArrayCPPPackElements			masPackElements;		//Template parameter packs' elements in each bindings (PackElement), and function ones' in each function.
	CArrayCPPExpandedArgumentLists	masExpandedArguments;	//Argument lists with their packs expanded (ExpandArguments).

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	CArrayCPP65Types*		NewPack(void);
	CArrayCPPTemplateValues*	NewValuePack(void);
	void					FindPacks(CCPPSyntax* pcPattern, CArrayCPPBindingPtrs* papsPacks, CArrayCPPSymbols* papcFunctionPacks);
	void					FindParameterPacks(CCPPSyntaxParameter* pcParameter, CArrayCPPBindingPtrs* papsPacks);
	void					FindTemplatePacks(CCPPSyntax* pcPattern, CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySize* pauiPacks);
	bool					ParameterPackSize(CCPPSyntaxParameter* pcParameter, size* puiSize);
	bool					PackExpansionLength(CArrayCPPBindingPtrs* papsPacks, CArrayCPPSymbols* papcFunctionPacks, CCPPSyntax* pcNode, size* puiElements);
	SCPPFunctionPack*		FindFunctionPack(CCPPSymbol* pcSymbol);
	bool					ExpandPattern(CCPPSyntax* pcPattern, CCPPSyntax* pcParent, CArraySyntax* papcExpanded);
	CArraySyntax*			ExpandArguments(CArraySyntax* papcArguments);
	CArraySyntax*			ListElements(CCPPSyntax* pcList);
	CCPPSyntax*				OnlyElement(CCPPSyntax* pcInitialiser);
	CCPPSyntax*				WithoutBraces(CCPPSyntax* pcInitialiser);
	bool					ExpandTemplateArguments(CArraySyntax* papcArguments, CArrayCPPExpandedArguments* pasExpanded);
	SCPP65Type*				ExpandedArgumentType(SCPPExpandedArgument* psArgument);
	bool					ExpandedArgumentValue(SCPPExpandedArgument* psArgument, SCPPTemplateValue* psValue);
	bool					PackSize(CCPPSymbol* pcPack, int64* plliValue);
	CCPPSymbol*				FunctionPackElement(CCPPFunction* pcFunction, CCPPSymbol* pcPack, size k);

protected:
	CCPPSymbol*				PackElement(SCPPBinding* psPack, size k);
	SCPPBinding*			PackBinding(CCPPSyntaxParameter* pcParameter);
	bool					HasPackExpansion(CArraySyntax* papcArguments);
	CCPPSyntax*				ExpansionPattern(CCPPSyntax* pcNode);
};


#endif // __C_P_P_PACKS_H__

