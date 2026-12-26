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
#ifndef __C_P_P_MANGLER_H__
#define __C_P_P_MANGLER_H__
#include "BaseLib/Chars.h"
#include "CppTokeniser.h"
#include "CPPScope.h"
#include "CPP65Type.h"
#include "CPPVariable.h"
#include "CPPFunction.h"
#include "CPPClass.h"


//A function's label (CCPPMangler::AppendFunctionLabel) read back into its parts by CCPPMangler::ReadFunctionLabel, each
//a range of the label's text: "_", its scopes each followed by "__", its name, then what follows it, each part after
//"__": a function template instance's arguments (T_...), K, V, R or O, its parameters (F and their types, or Fv), and
//B for a base version.  Where the writer writes two things the same, parameters are taken over a name: _CFoo__Fi is
//CFoo(int), not a member Fi of CFoo, and _CBox__T_i__Fill a function template's CBox<int>(int, long, long).
struct SCPPFunctionLabel
{
	size	uiScopes;			//Its scopes, from here (after the "_") to uiScopesEnd (before the "__" ending the last), as
	size	uiScopesEnd;		//written: N__CBox__T_i; uiScopes == uiScopesEnd if it has none.
	size	uiName;				//Its name ("Fill", "opIndex", "opConvert_PKc"), to uiNameEnd.
	size	uiNameEnd;
	size	uiArguments;		//A function template instance's arguments, after its "__T" ("_i_C4CBox"), to uiArgumentsEnd;
	size	uiArgumentsEnd;		//both uiNameEnd if it has none.
	bool	bConst;				//__K.
	bool	bVolatile;			//__V.
	char	cReference;			//'R' for __R (&), 'O' for __O (&&), else 0.
	bool	bParameters;		//__F: its parameters' types from uiParameters to uiParametersEnd (none for __Fv), each one
	size	uiParameters;		//CCPPMangler::SkipTypeCode passes over.
	size	uiParametersEnd;
	bool	bVariadic;			//Its parameters end in z: ...
	bool	bBaseVersion;		//__B.
};


//Makes the labels of a unit's functions, classes and variables: their names in the assembly, which every
//unit that names the same thing must make the same (hand-written assembly calls them too).  What it needs of
//the unit is its tokeniser (the identifiers), its classes (a class without a name is numbered by its place)
//and its functions by name (an overloaded member's label has its parameters).
class CCPPMangler
{
protected:
	CCPPTokeniser*				mpcTokeniser;
	CArrayCPPClasses*			mpapcClasses;
	CMapCPPFunctionsOfNames*	mpcFunctionsOfNames;
	CArrayScopes				mapcUnnamedNamespaces;	//Their places are the numbers in the labels of what they declare.

public:
	void				Init(CCPPTokeniser* pcTokeniser, CArrayCPPClasses* papcClasses, CMapCPPFunctionsOfNames* pcFunctionsOfNames);
	void				Kill(void);

	void				AppendFunctionLabel(CChars* psz, CCPPFunction* pcFunction, bool bBaseVersion = false);
	void				AppendGlobalLabel(CChars* psz, CCPPVariable* pcVariable);
	void				AppendClassLabel(CChars* psz, CCPPClass* pcClass, const char* szPart);
	void				AppendVtableLabel(CChars* psz, CCPPClass* pcClass);
	void				AppendTypeInfoLabel(CChars* psz, CCPPClass* pcClass);
	void				AppendVTTLabel(CChars* psz, CCPPClass* pcClass);
	void				AppendConstructionVtableLabel(CChars* psz, CCPPClass* pcComplete, CCPPClass* pcClass, int iOffset);
	void				AppendVtableEntryLabel(CChars* psz, CCPPFunction* pcFunction, int iAdjust);
	void				AppendVariableLabel(CChars* psz, CCPPVariable* pcVariable);
	void				AppendGuardLabel(CChars* psz, CCPPVariable* pcVariable);
	void				AppendStartUpLabel(CChars* psz, bool bFinalise, const char* szOf);
	void				AppendStartUpLabel(CChars* psz, bool bFinalise, int iNumber);
	void				AppendExitNodeLabel(CChars* psz, const char* szOf);
	void				AppendBoundLabel(CChars* psz, const char* szOf, int iNumber = 0);
	void				AppendTypeInfoLabel(CChars* psz, SCPP65Type* psType);
	void				AppendTypeNameLabel(CChars* psz, const char* szInfo);
	void				AppendVirtualCallLabel(CChars* psz, int iPointerOffset, int iSlot);
	void				AppendThrownDestroyerLabel(CChars* psz, SCPP65Type* psType);
protected:
	void				AppendStaticLocalLabel(CChars* psz, CCPPVariable* pcVariable, char cKind);
public:
	void				AppendClassName(CChars* psz, CCPPClass* pcClass);
	void				AppendIdentifier(CChars* psz, int64 lliName);
	void				AppendScopeNames(CChars* psz, CCPPScope* pcScope);
	void				AppendLocalScope(CChars* psz, CCPPFunction* pcFunction, CCPPSyntax* pcDeclaration, int64 lliName);
	void				AppendEnumName(CChars* psz, SCPP65Type* psEnum);
	bool				LocalTypeNumber(CCPPSyntax* pcNode, CCPPSyntax* pcDeclaration, int64 lliName, size* puiNumber);
	void				AppendFunctionName(CChars* psz, int64 lliName);
	void				AppendType(CChars* psz, SCPP65Type* psType);

	static bool			ReadFunctionLabel(const char* szLabel, size uiLength, SCPPFunctionLabel* psDest);
	static bool			SkipTypeCode(const char* szCodes, size uiLength, size* puiAt);
	static bool			SkipTemplateArguments(const char* szArguments, size uiLength, size* puiAt);
	static size			FindTypeCodeLength(const char* szCodes, size uiLength, size uiAt, size* puiName);

protected:
	bool				IsOverloaded(CCPPFunction* pcFunction);
	CCPPFunction*		FirstOfName(int64 lliName);
	static const char*	GetOperatorLabel(int64 lliName);
	static size			FindLabelPartEnd(const char* szLabel, size uiLength, size uiAt);
	static bool			IsParametersPart(const char* szLabel, size uiLength, size uiAt, size* puiEnd, bool* pbVariadic);
	static bool			SkipArgumentEntity(const char* szArguments, size uiLength, size* puiAt);
	static bool			SkipNamedArgument(const char* szArguments, size uiLength, size* puiAt);
};


#endif // __C_P_P_MANGLER_H__
