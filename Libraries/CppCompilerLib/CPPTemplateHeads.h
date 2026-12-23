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
#ifndef __C_P_P_TEMPLATE_HEADS_H__
#define __C_P_P_TEMPLATE_HEADS_H__
#include "CPPSyntaxes.h"
#include "CPPSymbol.h"


class CCPPUnit;
class CCPPDiagnostics;
class CCPPClass;


//Whether a declaration outside a class begins with the template<...> its name needs: one with parameters for each
//class template it is a member of, one that is template<> for each instance whose member it specialises, none for a
//member of an explicit specialisation, and its own if it is a template or an explicit specialisation of one.
//[temp.expl.spec] 5, 16, [temp.mem] 1
class CCPPTemplateHeads
{
protected:
	CCPPUnit*			mpcUnit;
	CCPPDiagnostics*	mpcDiagnostics;

public:
	void	Init(CCPPUnit* pcUnit);

	bool	Check(CCPPSyntax* pcDeclaration);
	size	FirstHeaded(CCPPSyntaxName* pcName);
	bool	NeedsHead(CCPPSyntaxName* pcName, size uiComponent);

protected:
	bool	CheckName(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcHead);
	bool	CheckLast(CCPPSyntaxName* pcName, CCPPSyntaxTemplateDeclaration* pcHead, CCPPSymbol* pcSpecialised);
	bool	IsExplicitlySpecialised(CCPPSyntaxName* pcName, size uiComponent);
	bool	IsSpecialisedMember(CCPPSyntaxName* pcName, size uiComponent);
	bool	IsDefinedForInstance(CCPPSyntaxName* pcName, size uiComponent);
	bool	CheckNoDefaults(CCPPSyntaxTemplateDeclaration* pcHead);

	static CCPPSyntaxTemplateDeclaration*	Head(CCPPSyntax* pcDeclaration);
};


#endif // __C_P_P_TEMPLATE_HEADS_H__

