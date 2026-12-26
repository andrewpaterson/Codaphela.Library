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
#ifndef __C_P_P_SYNTAX_DECLARATOR_H__
#define __C_P_P_SYNTAX_DECLARATOR_H__
#include "CPPSyntax.h"


class CCPPSyntaxDeclSpecifiers;
class CCPPSyntaxFunctionSuffix;
class CCPPSyntaxName;
class CCPPSyntaxParameter;
class CCPPSyntaxPointerOperator;


class CCPPSyntaxDeclarator : public CCPPSyntax
{
public:
	CArraySyntax			macpPrefix;		//Pointer operators, and the calling conventions and attributes among them.
	bool					mbPack;
	CCPPSyntaxName*			mpcName;
	CCPPSyntaxDeclarator*	mpcNested;
	CArraySyntax			macpSuffixes;
	CArraySyntax			macpAttributes;

	void					Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent) override;
	void					Kill(void) override;
	CPP_SYNTAX_NODE(Declarator)
	void					PrettyPrint(CChars* pszDest, int iDepth) override;
	void					VisitFields(CCPPSyntaxFields* pcFields) override;
	bool					IsEmpty(void) const;
	bool					IsFunction(void);
	bool					IsFunctionByType(CCPPSyntaxDeclSpecifiers* pcSpecifiers);
	bool					IsParenthesisedName(void) const;
	bool					IsNameAlone(void) const;
	bool					NamesSpecialisation(void) const;
	CCPPSyntaxFunctionSuffix*	GetFunctionSuffix(void);
	CCPPSyntaxParameter*	NextDefaulted(size* puiParameter);
	CCPPSyntaxName*			GetName(void) const;
	size					NumPointers(void);
	bool					IsPack(void) const;
	CCPPSyntaxPointerOperator*	GetPointer(size uiIndex);
};


#endif // __C_P_P_SYNTAX_DECLARATOR_H__

