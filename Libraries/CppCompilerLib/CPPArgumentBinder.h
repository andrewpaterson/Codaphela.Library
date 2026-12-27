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
#ifndef __C_P_P_ARGUMENT_BINDER_H__
#define __C_P_P_ARGUMENT_BINDER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "CPPSyntaxes.h"
#include "CPPTemplate.h"


class CCPPUnit;
class CCPPPacks;
class CCPPDiagnostics;
class CCPPContext;
class CCPPMangler;
class CCPPDeclarators;
class CCPPTokeniser;
class CCPPConstantFolder;
class CCPPFunction;
class CCPPSymbol;
struct SCPP65Type;
struct SCPPBinding;


//What a template's arguments that aren't written come from, and where the arguments go (CCPPArgumentBinder::BindParameters).
struct SCPPArgumentSources
{
	CCPPTemplate*			pcTemplate;		//The template, whose class template's parameters its default arguments may name; NULL for an alias template.
	CArrayCPP65Types*		papsDeduced;	//The type deduced for each parameter, NULL for one that wasn't; or NULL.
	CArrayCPPTemplateValues*	pasDeduced;	//The values of the non-type parameters among them; or NULL.
	CArrayCPPDeducedPacks*	pasPacks;		//The packs deduced whole; or NULL.
	CChars*					pszArguments;	//The arguments, mangled, are appended here.
	CCPPSyntax*				pcNode;			//What an error is about.

	SCPP65Type*	Deduced(size uiParameter) const;
};


//The arguments of a template (CCPPUnit::GetArgumentBinder): each written, deduced or default one checked against its
//parameter and bound to it.  [temp.arg]
class CCPPArgumentBinder
{
protected:
	CCPPUnit*			mpcUnit;
	CCPPPacks*			mpcPacks;
	CCPPDiagnostics*	mpcDiagnostics;
	CCPPContext*		mpcContext;
	CCPPMangler*		mpcMangler;
	CCPPDeclarators*	mpcDeclarators;
	CCPPTokeniser*		mpcTokeniser;
	CCPPConstantFolder*	mpcFolder;
	size				muiRefusedArguments;	//Lists of template arguments that couldn't be a template's (BindParameters), all told.

public:
	void					Init(CCPPUnit* pcUnit);
	void					Kill(void);

	size					NumRefusedArguments(void) const;
	CCPPTemplateArguments*	BindArguments(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayCPPTemplateValues* pasDeduced = NULL, CArrayCPPDeducedPacks* pasPacks = NULL);
	CCPPTemplateArguments*	BindArguments(CCPPTemplate* pcTemplate, CArraySyntax* papcArguments, CArrayCPP65Types* papsDeduced, CChars* pszArguments, CCPPSyntax* pcNode, CArrayCPPTemplateValues* pasDeduced = NULL, CArrayCPPDeducedPacks* pasPacks = NULL);
	bool					ConstantFits(SCPP65Type* psType, int64 lliValue);
	SCPP65Type*				ValueParameterType(CCPPSymbol* pcParameter, SCPP65Type* psOtherwise);
	bool					TakesTemplate(CCPPSyntaxTypeParameter* pcParameter, SCPPBinding* psArgument, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate);
	bool					IsPackParameter(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiIndex);
	bool					NamedTemplate(SCPPBinding* psBinding, CCPPSyntaxName* pcName);
	bool					ArgumentTemplate(CCPPSyntax* pcArgument, SCPPBinding* psBinding);

protected:
	CCPPTemplateArguments*	BindParameters(CCPPSyntaxTemplateDeclaration* pcTemplate, CArraySyntax* papcArguments, SCPPArgumentSources* psSources);
	bool					BindPack(CCPPSyntaxTemplateDeclaration* pcTemplate, size uiParameter, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size* puiExplicit, SCPPArgumentSources* psSources);
	bool					BindParameter(CCPPSyntax* pcParameter, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	bool					BindTemplateParameter(CCPPSyntaxTypeParameter* pcType, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	bool					BindTypeParameter(CCPPSyntaxTypeParameter* pcType, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	bool					BindValueParameter(CCPPSyntaxParameter* pcValue, size uiParameter, CCPPTemplateArguments* pcBindings, SCPPExpandedArgument* psArgument, SCPPArgumentSources* psSources);
	void					EnterDefault(CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate);
	void					LeaveDefault(CCPPTemplateArguments* pcBindings);
	bool					ValueArgumentFits(CCPPSyntaxParameter* pcParameter, SCPPExpandedArgument* psArgument, int64 lliValue, CCPPTemplateArguments* pcBindings);
	bool					IsEntityParameter(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate);
	SCPP65Type*				BoundParameterType(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings, CCPPTemplate* pcTemplate);
	bool					BindEntity(SCPPTemplateValue* psValue, SCPPExpandedArgument* psArgument, SCPP65Type* psWanted);
	bool					BindDeduced(SCPPTemplateValue* psValue, SCPPTemplateValue* psDeduced, SCPP65Type* psWanted, CCPPSyntax* pcNode);
	void					MemberTemplate(SCPPBinding* psBinding, CCPPSyntaxName* pcName);
	CCPPSyntaxName*			ArgumentName(CCPPSyntax* pcArgument);
	bool					BindTemplate(SCPPBinding* psBinding, CCPPSyntax* pcArgument, const SCPPBinding* psKnown, CCPPSyntax* pcNode, CChars* pszArguments);
	bool					BindTemplateArgument(CCPPSyntaxTypeParameter* pcType, CCPPTemplateArguments* pcBindings, SCPPBinding* psBinding, SCPPExpandedArgument* psArgument, const SCPPBinding* psKnown, SCPPArgumentSources* psSources);
	bool					BindTemplatePack(CCPPSyntaxTypeParameter* pcType, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources);
	bool					BindTypePack(SCPPBinding* psBinding, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources);
	SCPPDeducedPack*		DeducedPack(CArrayCPPDeducedPacks* pasPacks, size uiParameter);
	bool					BindValuePack(CCPPSyntaxParameter* pcValue, CCPPTemplateArguments* pcBindings, CArrayCPPExpandedArguments* pasArguments, size uiFirst, SCPPDeducedPack* psDeduced, SCPPArgumentSources* psSources);
	bool					ParametersMatch(CCPPSyntaxTemplateDeclaration* pcParameter, CCPPSyntaxTemplateDeclaration* pcArgument, CCPPTemplateArguments* pcBindings, CCPPTemplateArguments* pcArgumentBindings);
	bool					ParameterMatches(CCPPSyntax* pcParameter, CCPPSyntax* pcArgument, CCPPTemplateArguments* pcBindings, CCPPTemplateArguments* pcArgumentBindings);
	SCPP65Type*				TypeInBindings(CCPPSyntaxParameter* pcParameter, CCPPTemplateArguments* pcBindings);
	void					AppendMangledValue(CChars* pszArguments, SCPPTemplateValue* psValue, bool bElement);
};


#endif // __C_P_P_ARGUMENT_BINDER_H__

