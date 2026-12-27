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
#ifndef __C_P_P_TEMPLATE_ENTITIES_H__
#define __C_P_P_TEMPLATE_ENTITIES_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "CPPSyntaxes.h"
#include "CPPTemplate.h"


class CCPPUnit;
class CCPPDiagnostics;


//The entities template arguments name (CCPPUnit::GetTemplateEntities): the global, the function or the member whose
//address a pointer, a reference or a pointer to a member parameter is given, each made once for a parameter's type
//(SCPPTemplateEntity), so that an argument passed on, defaulted, deduced or in a pack is the one it was written as.
//[temp.arg.nontype] 1, [temp.type] 1
class CCPPTemplateEntities
{
protected:
	CCPPUnit*									mpcUnit;
	CCPPDiagnostics*							mpcDiagnostics;
	CArrayTemplatePtr<SCPPTemplateEntity>		mapsEntities;
	CHashMapLongTemplate<SCPPTemplateEntity*>	mcByNamed;		//The last entity made of what is named, by its address; the others follow it (psNext).

public:
	void	Init(CCPPUnit* pcUnit);
	void	Kill(void);

	bool	Name(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed);
	bool	NameQuietly(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed);
	bool	Convert(SCPPNamedEntity* psNamed, SCPP65Type* psWanted, SCPPTemplateValue* psValue, CCPPSyntax* pcNode);
	bool	Value(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPTemplateValue* psValue);
	bool	Matches(CCPPSyntax* pcArgument, SCPPTemplateValue* psValue);
	bool	ItselfOf(CCPPSyntax* pcArgument, SCPPTemplateValue* psValue);
	void	Itself(CCPPSymbol* pcParameter, SCPPTemplateValue* psValue);
	void	Template(const SCPPBinding* psTemplate, SCPPTemplateValue* psValue);
	void	AppendMangled(CChars* psz, SCPPTemplateEntity* psEntity, bool bElement);

protected:
	SCPPTemplateEntity*	Entity(SCPPNamedEntity* psNamed, SCPP65Type* psType);
	SCPPTemplateEntity*	NewEntity(ECPPTemplateEntity eKind, int64 lliKey, SCPPTemplateEntity* psNext);
	SCPPBinding*		ParameterNamed(CCPPSyntax* pcArgument);
	bool				NameParameter(SCPPTemplateValue* psValue, bool bAddress, SCPPNamedEntity* psNamed, CCPPSyntax* pcArgument);
	bool				NameMember(CCPPSyntaxIdExpression* pcId, SCPP65Type* psWanted, SCPPNamedEntity* psNamed, bool* pbMember);
	bool				NameFunction(CCPPSyntaxIdExpression* pcId, SCPP65Type* psWanted, bool bAddress, SCPPNamedEntity* psNamed, CCPPSyntax* pcArgument);
	bool				NameNull(CCPPSyntax* pcArgument, SCPP65Type* psWanted, SCPPNamedEntity* psNamed);
	SCPP65Type*			FunctionWanted(SCPP65Type* psType);
};


#endif // __C_P_P_TEMPLATE_ENTITIES_H__

