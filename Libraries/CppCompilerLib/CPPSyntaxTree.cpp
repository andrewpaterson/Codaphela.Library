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
#include "BaseLib/SystemAllocator.h"
#include "CPPSyntaxes.h"


//////////////////////////////////////////////////////////////////////////
//
// psMallocators' allocators make the tree (NULL, or a NULL member, for the
// system allocator).
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::Init(CCPPTokeniser* pcTokeniser, SCPPSyntaxTreeMallocators* psMallocators)
{
	SCPPTokenSymbol*	psTokenSymbols;
	size				uiNumTokens;
	size				i;

	mpcTokeniser = pcTokeniser;
	mcMemory.Init(this, psMallocators ? psMallocators->pcSyntaxes : NULL, psMallocators ? psMallocators->pcArena : NULL);
	mcSymbols.Init(psMallocators ? psMallocators->pcArena : NULL);
	mpcRoot = NULL;
	masBaseMemberNames.Init();
	mcErrors.Init();
	mpcNodeArrays = (psMallocators && psMallocators->pcNodeArrays) ? psMallocators->pcNodeArrays : &gcSystemAllocator;
	for (i = 0; i < CPP_SYNTAX_BLOCK_READING_ARRAYS; i++)
	{
		mapcBlockReading[i] = (psMallocators && psMallocators->apcBlockReading[i]) ? psMallocators->apcBlockReading[i] : &gcSystemAllocator;
	}

	if (psMallocators && psMallocators->pcTokenSymbols)
	{
		masTokenSymbols.Init(psMallocators->pcTokenSymbols);
	}
	else
	{
		masTokenSymbols.Init();
	}
	uiNumTokens = pcTokeniser->NumTokens();
	if (uiNumTokens > 0)
	{
		psTokenSymbols = masTokenSymbols.InsertNumAt(uiNumTokens, 0);
		memset(psTokenSymbols, 0, uiNumTokens * sizeof(SCPPTokenSymbol));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::Kill(void)
{
	masBaseMemberNames.Kill();
	masTokenSymbols.Kill();
	mcErrors.Kill();
	mpcRoot = NULL;
	mcSymbols.Kill();
	mcMemory.Kill();
	mpcTokeniser = NULL;
	mpcNodeArrays = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the nodes' own arrays are allocated by (CCPPSyntax::
// NodeArrayMallocator).
//
//////////////////////////////////////////////////////////////////////////
CMallocator* CCPPSyntaxTree::GetNodeArrayMallocator(void) const
{
	return mpcNodeArrays;
}


//////////////////////////////////////////////////////////////////////////
//
// The mallocator of a syntax block's reading's working array uiArray (of
// CPP_SYNTAX_BLOCK_READING_ARRAYS), the system allocator if none was given.
//
//////////////////////////////////////////////////////////////////////////
CMallocator* CCPPSyntaxTree::GetBlockReadingMallocator(size uiArray)
{
	return mapcBlockReading[uiArray];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPTokeniser* CCPPSyntaxTree::GetTokeniser(void) const
{
	return mpcTokeniser;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxMemory* CCPPSyntaxTree::GetMemory(void)
{
	return &mcMemory;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbolTable* CCPPSyntaxTree::GetSymbols(void)
{
	return &mcSymbols;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxTranslationUnit* CCPPSyntaxTree::GetRoot(void) const
{
	return mpcRoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::SetRoot(CCPPSyntaxTranslationUnit* pcRoot)
{
	mpcRoot = pcRoot;
}


//////////////////////////////////////////////////////////////////////////
//
// The parser's errors.  Their tokens are C++ token indices.
//
//////////////////////////////////////////////////////////////////////////
CCPPErrors* CCPPSyntaxTree::GetErrors(void)
{
	return &mcErrors;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPSyntaxTree::NumErrors(void) const
{
	return mcErrors.NumErrors();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CCPPSyntaxTree::GetError(size iIndex)
{
	return mcErrors.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CCPPSyntaxTree::GetErrorToken(size iIndex)
{
	return mcErrors.GetToken(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::SetTokenSymbol(int iToken, CCPPSymbol* pcSymbol, ECPPTokenRole eRole)
{
	SCPPTokenSymbol*	psTokenSymbol;

	psTokenSymbol = masTokenSymbols.SafeGet(iToken);
	if (psTokenSymbol)
	{
		psTokenSymbol->pcSymbol = pcSymbol;
		psTokenSymbol->uiRole = (uint8)eRole;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPTokenSymbol* CCPPSyntaxTree::GetTokenSymbol(int iToken)
{
	return masTokenSymbols.SafeGet(iToken);
}


//////////////////////////////////////////////////////////////////////////
//
// The names whose meaning waits for the instances that are their classes'
// bases.
//
//////////////////////////////////////////////////////////////////////////
CArrayBaseMemberNames* CCPPSyntaxTree::GetBaseMemberNames(void)
{
	return &masBaseMemberNames;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::PrettyPrint(CChars* pszDest)
{
	if (mpcRoot)
	{
		((CCPPSyntax*)mpcRoot)->PrettyPrint(pszDest, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntaxTree::TypePrint(CChars* pszDest)
{
	if (mpcRoot)
	{
		((CCPPSyntax*)mpcRoot)->TypePrint(pszDest, 0);
	}
}

