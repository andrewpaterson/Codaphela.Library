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
#ifndef __C_P_P_INDEX_BODIES_H__
#define __C_P_P_INDEX_BODIES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"


class CCPPTokeniser;
class CCPPSyntax;
class CCPPSyntaxTree;
class CCPPSyntaxFunctionDefinition;
class CCPPIndexUnit;
class CCPPIndexedFiles;
class CSourceFile;
struct SPreprocessedToken;


//What a token of a body is, in its value's low bits (CPP_BODY_TOKEN_KIND_BITS): the rest is its text's index in
//the bodies' texts (CCPPIndexBodies::GetText).  A local is a name the function declares for itself (a parameter or a
//variable of its body) written alone, not after ., -> or ::; it may be another name in a copy.  A literal may be
//another of its kind, when literals are compared by kind.
enum ECPPBodyToken
{
	CPPBT_Fixed,
	CPPBT_Local,
	CPPBT_Number,
	CPPBT_String,
	CPPBT_Character,
};


#define CPP_BODY_TOKEN_KIND_BITS	3
#define CPP_BODY_TOKEN_KIND_MASK	7


//Whether a token's kind (iToken & CPP_BODY_TOKEN_KIND_MASK) is a literal's: a number, a string or a character.
inline bool	IsCPPBodyLiteral(int32 iKind) { return (iKind == CPPBT_Number) || (iKind == CPPBT_String) || (iKind == CPPBT_Character); }


#define CPPIS_DECLARES_ONLY	0x01	//A declaration of variables none of which is initialised: "CChars sz; size i;".
#define CPPIS_MACRO			0x02	//A statement a macro wrote (IsCPPMacroStatement): "SafeKill(p)".


//A statement of one of a body's blocks: its block (numbered in the body from 0, the body's own), its tokens in the
//body's, how many statements it is (it and those inside it, CountCPPStatements: one if a macro wrote it, none in a
//block a macro wrote, none if it is empty), its first and last tokens' places,
//lines and columns from 0 (a statement a macro wrote is at the macro's name), and CPPIS_ flags.
struct SCPPIndexStatement
{
	int32	iBlock;
	int32	iFirst;
	int32	iLast;
	int32	iSize;
	int32	iLine;
	int32	iColumn;
	int32	iLastLine;
	int32	iLastColumn;
	int32	iFlags;
};


typedef CArrayTemplate<SCPPIndexStatement>	CArrayIndexStatements;


//A function definition's body, as the Analyse command's DuplicatedCode check compares them (HCP65-IDE's
//InspectionLib): its file, the function's name, the definition's place, the body's tokens (from its { to its }), as
//ECPPBodyToken values, and the statements of its blocks, each block's in order.
struct SCPPIndexBody
{
	uint32					uiFile;
	CChars					szName;
	int32					iLine;
	int32					iColumn;
	CArrayInt				maiTokens;
	CArrayIndexStatements	masStatements;
};


typedef CArrayTemplate<SCPPIndexBody>	CArrayIndexBodies;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The function bodies of an index or a unit, and their tokens' texts, each kept once.
class CCPPIndexBodies
{
protected:
	CArrayIndexBodies			masBodies;
	CHashSetString<>			mcTexts;
	CHashMapLongTemplate<int32>	mcPlaces;		//Each body's file and place (GetPlaceKey), so it is kept once.

public:
	void			Init(void);
	void			Kill(void);

	static void		Gather(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
	void			Merge(CCPPIndexBodies* pcUnit, CArrayInt* paiFiles, CArrayInt* paiSkipped = NULL);
	bool			IsMergeKept(SCPPIndexBody* psUnitBody, CArrayInt* paiFiles, CArrayInt* paiSkipped);
	void			RemoveFile(uint32 uiFile);

	size			NumBodies(void) const;
	SCPPIndexBody*	GetBody(size uiIndex);
	const char*		GetText(int32 iToken);
	const char*		GetTokenText(SCPPIndexBody* psBody, int32 iToken);
	bool			IsFixedToken(SCPPIndexBody* psBody, int32 iToken, const char* szText);
	size			NumTexts(void) const;
	SCPPIndexBody*	AddBody(uint32 uiFile, const char* szName, int32 iLine, int32 iColumn);
	int32			AddText(const char* szText, size uiLength);

	static int64	GetPlaceKey(uint32 uiFile, int32 iLine, int32 iColumn);
};


void	KillIndexBody(SCPPIndexBody* psBody);
size	CountCPPStatements(CCPPSyntax* pcNode);
size	CountCPPStatements(CCPPSyntax* pcNode, CCPPTokeniser* pcTokeniser);
bool	IsCPPMacroStatement(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcStatement);
bool	IsCPPEmptyStatement(CCPPSyntax* pcStatement);
void	FindCPPFunctionLocals(CCPPTokeniser* pcTokeniser, CCPPSyntaxFunctionDefinition* pcFunction, CArrayChars* paszDest);


#endif // __C_P_P_INDEX_BODIES_H__
