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
#ifndef __C_P_P_SYNTAX_SIMPLE_DECLARATION_H__
#define __C_P_P_SYNTAX_SIMPLE_DECLARATION_H__
#include "CPPSyntaxDeclaration.h"


class CCPPSyntaxDeclSpecifiers;
class CCPPSyntaxTypeSpecifier;


class CCPPSyntaxSimpleDeclaration : public CCPPSyntaxDeclaration
{
public:
	CCPPSyntaxDeclSpecifiers*	mpcSpecifiers;
	CArraySyntax				macpDeclarators;
	bool						mbNoSemicolon;

	void						Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent) override;
	void						Kill(void) override;
	CPP_SYNTAX_NODE(SimpleDeclaration)
	void						PrettyPrint(CChars* pszDest, int iDepth) override;
	void						VisitFields(CCPPSyntaxFields* pcFields) override;
	bool						IsExternVariable(void);

	static CCPPSyntaxSimpleDeclaration*	Of(CCPPSyntax* pcNode);
	static CCPPSymbol*		NamingTypedef(CCPPSyntaxTypeSpecifier* pcType);
};


#endif // __C_P_P_SYNTAX_SIMPLE_DECLARATION_H__

