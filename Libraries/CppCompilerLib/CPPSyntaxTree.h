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
#ifndef __C_P_P_SYNTAX_TREE_H__
#define __C_P_P_SYNTAX_TREE_H__
#include "BaseLib/ArrayChars.h"
#include "CppTokeniser.h"
#include "CPPSyntaxMemory.h"
#include "CPPSymbolTable.h"


class CCPPSyntaxTranslationUnit;
class CCPPSyntaxName;
class CCPPSyntaxClassSpecifier;


//What a token was found to be by the parser.
enum ECPPTokenRole
{
	CPPTR_None,
	CPPTR_Declaration,		//The name being declared.
	CPPTR_Reference,		//A use of a declared name.
	CPPTR_Unresolved,		//A name that was not found (dependent names, names in skimmed code).
};


struct SCPPTokenSymbol
{
	CCPPSymbol*		pcSymbol;
	uint8			uiRole;
};


typedef CArrayTemplate<SCPPTokenSymbol>	CArrayTokenSymbols;


//A name alone that may be a member of a base of a class it is written in, where the base is an instance whose
//specialisation the parser can't tell (CCPPParser::BaseMember).  The unit binds it once the instance is known
//(CCPPNames::BindBaseMembers).  One written in several such classes has an entry for each, the innermost first.
struct SCPPBaseMemberName
{
	CCPPSyntaxName*				pcName;
	CCPPSyntaxClassSpecifier*	pcClass;	//The class whose bases may have it.
	CCPPSymbol*					pcOutside;	//What the name finds if they haven't, or NULL.
	bool						bBound;
};


typedef CArrayTemplate<SCPPBaseMemberName>	CArrayBaseMemberNames;


//Where a syntax tree is allocated (CCPPSyntaxTree::Init): a builder compiling unit after unit on a thread gives it
//allocators that keep their memory for the next unit (CCPP65UnitWorkspace).
//A syntax block's reading's working arrays (CCPPSyntaxBlockReader::Read), each with its own mallocator.
#define CPP_SYNTAX_BLOCK_READING_ARRAYS		10


struct SCPPSyntaxTreeMallocators
{
	CMallocator*	pcSyntaxes;			//The list of nodes.
	CMallocator*	pcTokenSymbols;		//What each token was found to be.
	CMallocator*	pcNodeArrays;		//The nodes' own arrays (their children and the like).
	CMallocator*	pcArena;			//The nodes, scopes and symbols: an arena (they are all freed with the tree).
	CMallocator*	apcBlockReading[CPP_SYNTAX_BLOCK_READING_ARRAYS];	//A block's reading's arrays: grow only, kept from one read to the next.
};


class CCPPSyntaxTree
{
protected:
	CCPPTokeniser*				mpcTokeniser;
	CCPPSyntaxMemory			mcMemory;
	CCPPSymbolTable				mcSymbols;
	CCPPSyntaxTranslationUnit*	mpcRoot;
	CCPPErrors					mcErrors;
	CArrayTokenSymbols			masTokenSymbols;
	CArrayBaseMemberNames		masBaseMemberNames;
	CMallocator*				mpcNodeArrays;
	CMallocator*				mapcBlockReading[CPP_SYNTAX_BLOCK_READING_ARRAYS];

public:
	void						Init(CCPPTokeniser* pcTokeniser, SCPPSyntaxTreeMallocators* psMallocators = NULL);
	void						Kill(void);

	CCPPTokeniser*				GetTokeniser(void) const;
	CCPPSyntaxMemory*			GetMemory(void);
	CMallocator*				GetNodeArrayMallocator(void) const;
	CMallocator*				GetBlockReadingMallocator(size uiArray);
	CCPPSymbolTable*			GetSymbols(void);
	CCPPSyntaxTranslationUnit*	GetRoot(void) const;
	void						SetRoot(CCPPSyntaxTranslationUnit* pcRoot);

	CCPPErrors*					GetErrors(void);
	size						NumErrors(void) const;
	char*						GetError(size iIndex);
	int							GetErrorToken(size iIndex);

	void						SetTokenSymbol(int iToken, CCPPSymbol* pcSymbol, ECPPTokenRole eRole);
	SCPPTokenSymbol*			GetTokenSymbol(int iToken);
	CArrayBaseMemberNames*		GetBaseMemberNames(void);

	void						PrettyPrint(CChars* pszDest);
	void						TypePrint(CChars* pszDest);
};


#endif // __C_P_P_SYNTAX_TREE_H__

