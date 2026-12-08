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
#ifndef __C_P_P_SYNTAX_FUNCTION_DEFINITION_H__
#define __C_P_P_SYNTAX_FUNCTION_DEFINITION_H__
#include "CPPSyntaxDeclaration.h"
#include "CPPSyntaxEnums.h"


class CCPPSyntaxDeclSpecifiers;
class CCPPSyntaxDeclarator;
class CCPPSyntaxStatement;


class CCPPSyntaxFunctionDefinition : public CCPPSyntaxDeclaration
{
public:
	CCPPSyntaxDeclSpecifiers*	mpcSpecifiers;
	CCPPSyntaxDeclarator*		mpcDeclarator;
	CArraySyntax				macpMemberInitializers;
	CCPPSyntaxStatement*		mpcBody;
	ECPPFunctionBody			meBody;
	int32						miBodyStart;
	int32						miBodyEnd;
	CCPPScope*					mpcScope;

	void						Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent) override;
	void						Kill(void) override;
	CPP_SYNTAX_NODE(FunctionDefinition)
	void						PrettyPrint(CChars* pszDest, int iDepth) override;
	void						VisitFields(CCPPSyntaxFields* pcFields) override;
};


#endif // __C_P_P_SYNTAX_FUNCTION_DEFINITION_H__

