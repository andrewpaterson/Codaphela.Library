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
#ifndef __C_P_P_SYNTAX_TYPE_PARAMETER_H__
#define __C_P_P_SYNTAX_TYPE_PARAMETER_H__
#include "CPPSyntax.h"


class CCPPSyntaxTypeId;
class CCPPSyntaxTemplateDeclaration;


class CCPPSyntaxTypeParameter : public CCPPSyntax
{
public:
	bool					mbTypename;
	bool					mbPack;
	int32					miName;
	CCPPSyntax*				mpcDefault;			//A type-id or, a template template parameter's, what names a template, as a template argument does.
	bool					mbDeclaredDefault;	//mpcDefault was copied from another declaration, as CCPPSyntaxParameter's is (CCPPInstantiator::DeclaredTemplateDefaults).
	CCPPSymbol*				mpcSymbol;
	CCPPSyntaxTemplateDeclaration*	mpcTemplate;	//template<class> class C: C's own parameters (its declaration has none).

	void					Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent) override;
	CPP_SYNTAX_NODE(TypeParameter)
	void					PrettyPrint(CChars* pszDest, int iDepth) override;
	void					VisitFields(CCPPSyntaxFields* pcFields) override;
};


#endif // __C_P_P_SYNTAX_TYPE_PARAMETER_H__

