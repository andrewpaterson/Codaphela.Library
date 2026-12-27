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
#ifndef __C_P_P_SYNTAX_DECL_SPECIFIERS_H__
#define __C_P_P_SYNTAX_DECL_SPECIFIERS_H__
#include "CPPSyntax.h"


class CCPPSyntaxTypeSpecifier;
class CCPPSyntaxName;


class CCPPSyntaxDeclSpecifiers : public CCPPSyntax
{
public:
	CArraySyntax				macpSpecifiers;
	uint32						muiFlags;
	uint32						muiTypeKeywords;
	int32						miLongs;
	CCPPSyntaxTypeSpecifier*	mpcType;

	void						Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent) override;
	void						Kill(void) override;
	void						CountTypeKeyword(ECppTokens eToken);
	bool						NamesType(void);
	CCPPSyntaxName*				GetTypeName(void);
	bool						DefinesType(void);
	CCPPSyntaxDeclarator*		TypedefDeclarator(CCPPSyntaxDeclSpecifiers** ppcSpecifiers);
	bool						NamesFunctionType(CCPPSyntaxDeclSpecifiers** ppcSpecifiers, CCPPSyntaxDeclarator** ppcDeclarator);
	bool						NamesArrayOrFunctionType(void);
	size						NumTypeKeywords(void) const;
	static CCPPSyntaxDeclSpecifiers*	Of(CCPPSyntax* pcDeclaration);
	CPP_SYNTAX_NODE(DeclSpecifiers)
	void						PrettyPrint(CChars* pszDest, int iDepth) override;
	void						VisitFields(CCPPSyntaxFields* pcFields) override;
};


#endif // __C_P_P_SYNTAX_DECL_SPECIFIERS_H__

