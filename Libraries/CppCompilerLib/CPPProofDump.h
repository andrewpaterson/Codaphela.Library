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
#ifndef __C_P_P_PROOF_DUMP_H__
#define __C_P_P_PROOF_DUMP_H__
#include "BaseLib/Chars.h"


class CPreprocessedTokens;
class CCPPSyntaxTree;


//What a unit's preprocessor and parser made, as text, to prove that a change to them changed nothing
//(ConsolidationPlan.txt step 10-0).  The tokens: each preprocessed token with its kind, flags, parameter, place
//and expansion, then the macro expansions, the skipped regions, the directive lines and the #lines.  The tree: a
//node to a line, indented by its depth, with its kind, its tokens and each of its fields in order (VisitFields):
//values as bytes, tokens, links by the kind and first token of the node they reach, symbols and scopes by kind
//and name.  Nothing written is a pointer, so two runs over the same source write the same text.  WriteUnit writes
//a unit's two counts and two hashes to <unit>.dump in a folder, and both texts too when bFull.
class CCPPProofDump
{
public:
	static void	WriteTokens(CPreprocessedTokens* pcTokens, CChars* pszDest);
	static void	WriteTree(CCPPSyntaxTree* pcTree, CChars* pszDest);
	static bool	WriteUnit(const char* szFolder, const char* szUnit, CPreprocessedTokens* pcTokens, CCPPSyntaxTree* pcTree, bool bFull, CChars* pszErrors);
};


#endif // __C_P_P_PROOF_DUMP_H__

