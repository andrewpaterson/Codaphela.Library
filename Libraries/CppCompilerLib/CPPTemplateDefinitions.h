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
#ifndef __C_P_P_TEMPLATE_DEFINITIONS_H__
#define __C_P_P_TEMPLATE_DEFINITIONS_H__
#include "BaseLib/HashMapString.h"
#include "CPPSyntaxes.h"
#include "CPPSymbolKey.h"


class CCPPUnit;
class CCPPDiagnostics;
class CCPPInstantiator;
class CCPPTemplate;


//The unit's definitions that begin with template<...>, each by what it defines, so that a second one is an error: a
//specialisation, a member of a class template, and a member template.  What a definition is of is written the same
//whatever it calls its template parameters.  [basic.def.odr] 1, [temp.expl.spec] 5
class CCPPTemplateDefinitions
{
protected:
	CCPPUnit*					mpcUnit;
	CCPPDiagnostics*			mpcDiagnostics;
	CCPPInstantiator*			mpcInstantiator;
	CCPPSymbolKey				mcKeys;
	CHashMapString<CCPPSyntax*>	mcDefined;	//Each definition by its key (AppendKey).

public:
	void	Init(CCPPUnit* pcUnit);
	void	Kill(void);

	bool	Check(CCPPSyntax* pcDeclaration);
	bool	IsDefinitionOf(CCPPTemplate* pcDeclared, CCPPSyntaxFunctionDefinition* pcFunction);
	bool	CheckExceptions(CCPPSyntaxDeclarator* pcDeclared, CCPPSyntaxDeclarator* pcAgain);
	bool	CheckSpecialisedExceptions(CCPPTemplate* pcSpecialisation);

protected:
	bool	AppendExceptions(CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest);
	bool	CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction);
	bool	CheckMembers(CCPPSyntax* pcDeclaration);
	bool	CheckOnce(CCPPSyntaxName* pcName, CChars* pszKey, const char* szError);
	void	AppendKey(CCPPSyntaxName* pcName, CChars* pszDest);
	void	AppendComponent(CCPPSyntaxName* pcName, size uiComponent, CChars* pszDest);
	bool	AppendInstance(CCPPSyntaxNameComponent* pcComponent, CCPPTemplate* pcTemplate, CChars* pszDest);
	void	AppendMember(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest);
	void	AppendParameters(CCPPSyntaxTemplateDeclaration* pcTemplate, CChars* pszDest);
	void	NameParametersByPlace(CCPPSyntax* pcNode, CChars* pszDest);
	bool	IsDefinedInClass(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszMember);

	CCPPSyntaxClassSpecifier*		OwnerSpecifier(CCPPSyntaxFunctionDefinition* pcFunction);
	CCPPSyntax*						Definition(CCPPSyntaxNameComponent* pcComponent, CCPPTemplate* pcTemplate);
	bool							NamesPrimary(CCPPSyntaxNameComponent* pcComponent, CCPPSyntaxTemplateDeclaration* pcHead);
	CCPPSyntaxTemplateDeclaration*	Head(CCPPSyntax* pcNode);
	CCPPSyntaxTemplateDeclaration*	OwnHead(CCPPSyntaxDeclarator* pcDeclarator);
};


#endif // __C_P_P_TEMPLATE_DEFINITIONS_H__

