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
#include "BaseLib/FNVHash.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/ArrayTemplate.h"
#include "PreprocessedTokens.h"
#include "SourceFile.h"
#include "CppTokeniser.h"
#include "CPPSyntaxTree.h"
#include "CPPSyntaxTranslationUnit.h"
#include "CPPSymbol.h"
#include "CPPScope.h"
#include "CPPProofDump.h"


//Writes one node's line (its kind, tokens and fields in order) and then, a level deeper, its children in the order
//its fields give them.
class CCPPProofDumpNode : public CCPPSyntaxFields
{
protected:
	CChars*			mpszLine;
	CCPPTokeniser*	mpcTokeniser;
	CArraySyntax	mapcChildren;

public:
	void	Init(CChars* pszLine, CCPPTokeniser* pcTokeniser)
	{
		mpszLine = pszLine;
		mpcTokeniser = pcTokeniser;
		mapcChildren.Init();
	}

	void	Kill(void)
	{
		mapcChildren.Kill();
	}

	CArraySyntax*	GetChildren(void)
	{
		return &mapcChildren;
	}

	void	NodeField(CCPPSyntax** ppcNode) override
	{
		if (*ppcNode)
		{
			mapcChildren.Add(*ppcNode);
		}
		else
		{
			mpszLine->Append(" -");
		}
	}

	void	NodesField(CArraySyntax* papcNodes) override
	{
		size	i;

		mpszLine->Append(" [");
		mpszLine->Append((uint32)papcNodes->NumElements());
		mpszLine->Append(']');
		for (i = 0; i < papcNodes->NumElements(); i++)
		{
			NodeField(papcNodes->Get(i));
		}
	}

	void	LinkField(CCPPSyntax** ppcNode) override
	{
		mpszLine->Append(" ->");
		AppendNode(*ppcNode);
	}

	void	SymbolField(CCPPSymbol** ppcSymbol) override
	{
		mpszLine->Append(" s:");
		AppendSymbol(*ppcSymbol);
	}

	void	ScopeField(CCPPScope** ppcScope, bool bMade) override
	{
		CCPPScope*	pcScope;

		pcScope = *ppcScope;
		mpszLine->Append(bMade ? " S:" : " U:");
		if (pcScope == NULL)
		{
			mpszLine->Append('-');
			return;
		}
		mpszLine->Append((int32)pcScope->meKind);
		mpszLine->Append('/');
		AppendSymbol(pcScope->mpcOwner);
		mpszLine->Append('/');
		mpszLine->Append((uint32)pcScope->mcSymbols.NumElements());
	}

	void	TokenField(int32* piToken) override
	{
		mpszLine->Append(" t:");
		mpszLine->Append(*piToken);
	}

	void	ValueField(void* pvValue, size uiSize) override
	{
		mpszLine->Append(" v:");
		mpszLine->AppendHexLoHi(pvValue, (CChars::Count)uiSize);
	}

	void	AppendNode(CCPPSyntax* pcNode)
	{
		if (pcNode == NULL)
		{
			mpszLine->Append('-');
			return;
		}
		mpszLine->Append(pcNode->GetType());
		mpszLine->Append('@');
		mpszLine->Append(pcNode->miFirstToken);
	}

	void	AppendSymbol(CCPPSymbol* pcSymbol)
	{
		char*	szName;
		int		iLength;

		if (pcSymbol == NULL)
		{
			mpszLine->Append('-');
			return;
		}
		mpszLine->Append((int32)pcSymbol->meKind);
		mpszLine->Append(':');
		iLength = 0;
		szName = mpcTokeniser->GetIdentifier(pcSymbol->mlliName, &iLength);
		if (szName)
		{
			mpszLine->Append(szName, iLength);
		}
		else
		{
			//A name the unit's tokens don't have (one the compiler made): its number.
			mpszLine->Append('#');
			mpszLine->Append(pcSymbol->mlliName);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ProofDumpFile(CSourceFile* pcFile, const char** pszLast, CChars* pszDest)
{
	const char*	szFull;

	//By name: a header the header cache shares can be another CSourceFile from one unit to the next.
	szFull = pcFile ? pcFile->FullName() : "-";
	if ((*pszLast == NULL) || (StringCompare(szFull, *pszLast) != 0))
	{
		pszDest->Append("# ");
		pszDest->Append(pcFile ? pcFile->ShortName() : "-");
		pszDest->AppendNewLine();
		*pszLast = szFull;
	}
}


//Skipped lines of a file, from one or more of the unit's regions (ProofDumpSkipped).
struct SProofDumpSkipped
{
	const char*		szFullName;
	CSourceFile*	pcFile;
	int32			iStartLine;
	int32			iEndLine;
};


typedef CArrayTemplate<SProofDumpSkipped>	CArrayProofDumpSkipped;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CompareProofDumpSkipped(const void* pvLeft, const void* pvRight)
{
	SProofDumpSkipped*	psLeft;
	SProofDumpSkipped*	psRight;
	int					iResult;

	psLeft = (SProofDumpSkipped*)pvLeft;
	psRight = (SProofDumpSkipped*)pvRight;
	iResult = StringCompare(psLeft->szFullName, psRight->szFullName);
	if (iResult != 0)
	{
		return iResult;
	}
	return (psLeft->iStartLine < psRight->iStartLine) ? -1 : ((psLeft->iStartLine > psRight->iStartLine) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The skipped lines (I start end), file by file in order of their names
// and joined where they meet: a header the header cache shares can give
// its skipped lines as other regions from one unit to the next.
//
//////////////////////////////////////////////////////////////////////////
void ProofDumpSkipped(CPreprocessedTokens* pcTokens, CChars* pszDest)
{
	CArrayProofDumpSkipped	asSkipped;
	SProofDumpSkipped*		psSkipped;
	SProofDumpSkipped*		psJoined;
	SInactiveRegion*		psRegion;
	const char*				szLast;
	size					i;

	asSkipped.Init();
	for (i = 0; i < pcTokens->NumInactiveRegions(); i++)
	{
		psRegion = pcTokens->GetInactiveRegion(i);
		psSkipped = asSkipped.Add();
		psSkipped->pcFile = psRegion->pcFile;
		psSkipped->szFullName = psRegion->pcFile ? psRegion->pcFile->FullName() : "-";
		psSkipped->iStartLine = psRegion->iStartLine;
		psSkipped->iEndLine = psRegion->iEndLine;
	}
	asSkipped.QuickSort(CompareProofDumpSkipped);

	szLast = NULL;
	psJoined = NULL;
	for (i = 0; i <= asSkipped.NumElements(); i++)
	{
		psSkipped = asSkipped.SafeGet(i);
		if ((psJoined != NULL) && (psSkipped != NULL) && (StringCompare(psSkipped->szFullName, psJoined->szFullName) == 0) && (psSkipped->iStartLine <= psJoined->iEndLine + 1))
		{
			if (psSkipped->iEndLine > psJoined->iEndLine)
			{
				psJoined->iEndLine = psSkipped->iEndLine;
			}
			continue;
		}
		if (psJoined != NULL)
		{
			ProofDumpFile(psJoined->pcFile, &szLast, pszDest);
			pszDest->Append("I ");
			pszDest->Append(psJoined->iStartLine);
			pszDest->Append(' ');
			pszDest->Append(psJoined->iEndLine);
			pszDest->AppendNewLine();
		}
		psJoined = psSkipped;
	}
	asSkipped.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each token on a line (line:column kind flags parameter expansion text),
// under a "# file" line wherever its file changes; then each expansion
// (E), skipped lines (I, ProofDumpSkipped), directive line (D) and
// #line (L).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProofDump::WriteTokens(CPreprocessedTokens* pcTokens, CChars* pszDest)
{
	size				i;
	SPreprocessedToken*	psToken;
	SMacroExpansion*	psExpansion;
	SDirectiveLine*		psDirective;
	SLineDirective*		psLine;
	const char*			szLast;

	szLast = NULL;
	for (i = 0; i < pcTokens->NumTokens(); i++)
	{
		psToken = pcTokens->Get(i);
		ProofDumpFile(psToken->pcFile, &szLast, pszDest);
		pszDest->Append(psToken->iLine);
		pszDest->Append(':');
		pszDest->Append(psToken->iColumn);
		pszDest->Append(' ');
		pszDest->Append((uint32)psToken->uiKind);
		pszDest->Append(' ');
		pszDest->Append((uint32)psToken->uiFlags);
		pszDest->Append(' ');
		pszDest->Append((int32)psToken->iParameter);
		pszDest->Append(' ');
		pszDest->Append(psToken->iExpansion);
		pszDest->Append(' ');
		pszDest->Append(psToken->szText, (CChars::Count)psToken->uiLength);
		pszDest->AppendNewLine();
	}

	szLast = NULL;
	for (i = 0; i < pcTokens->NumExpansions(); i++)
	{
		psExpansion = pcTokens->GetExpansion(i);
		ProofDumpFile(psExpansion->pcFile, &szLast, pszDest);
		pszDest->Append("E ");
		pszDest->Append(psExpansion->szName, (CChars::Count)psExpansion->uiNameLength);
		pszDest->Append(' ');
		pszDest->Append(psExpansion->iLine);
		pszDest->Append(':');
		pszDest->Append(psExpansion->iColumn);
		pszDest->Append(' ');
		pszDest->Append(psExpansion->iParent);
		pszDest->AppendNewLine();
	}

	ProofDumpSkipped(pcTokens, pszDest);

	szLast = NULL;
	for (i = 0; i < pcTokens->NumDirectiveLines(); i++)
	{
		psDirective = pcTokens->GetDirectiveLine(i);
		ProofDumpFile(psDirective->pcFile, &szLast, pszDest);
		pszDest->Append("D ");
		pszDest->Append(psDirective->iLine);
		pszDest->Append(psDirective->bActive ? " active" : " skipped");
		pszDest->AppendNewLine();
	}

	szLast = NULL;
	for (i = 0; i < pcTokens->NumLineDirectives(); i++)
	{
		psLine = pcTokens->GetLineDirective(i);
		ProofDumpFile(psLine->pcFile, &szLast, pszDest);
		pszDest->Append("L ");
		pszDest->Append(psLine->iLine);
		pszDest->Append(' ');
		pszDest->Append(psLine->iOffset);
		pszDest->Append(' ');
		pszDest->Append(psLine->szName ? psLine->szName : "-");
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ProofDumpNode(CCPPSyntax* pcNode, int iDepth, CCPPTokeniser* pcTokeniser, CChars* pszDest)
{
	CCPPProofDumpNode	cFields;
	CArraySyntax*		papcChildren;
	size				i;

	pszDest->Append('\t', iDepth);
	pszDest->Append(pcNode->GetType());
	pszDest->Append(' ');
	pszDest->Append(pcNode->miFirstToken);
	pszDest->Append("..");
	pszDest->Append(pcNode->miLastToken);
	cFields.Init(pszDest, pcTokeniser);
	pcNode->VisitFields(&cFields);
	pszDest->AppendNewLine();

	papcChildren = cFields.GetChildren();
	for (i = 0; i < papcChildren->NumElements(); i++)
	{
		ProofDumpNode(papcChildren->GetPtr(i), iDepth + 1, pcTokeniser, pszDest);
	}
	cFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPProofDump::WriteTree(CCPPSyntaxTree* pcTree, CChars* pszDest)
{
	if (pcTree->GetRoot())
	{
		ProofDumpNode(pcTree->GetRoot(), 0, pcTree->GetTokeniser(), pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// <szFolder>/<szUnit without its extension>.dump: the tokens' and the
// tree's lines and hashes (FNV-1a, 64 bits), and both texts after them if
// bFull.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProofDump::WriteUnit(const char* szFolder, const char* szUnit, CPreprocessedTokens* pcTokens, CCPPSyntaxTree* pcTree, bool bFull, CChars* pszErrors)
{
	CChars		szTokens;
	CChars		szTree;
	CChars		szText;
	CChars		szName;
	CChars		szPath;
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	bool		bResult;

	szTokens.Init();
	WriteTokens(pcTokens, &szTokens);
	szTree.Init();
	WriteTree(pcTree, &szTree);

	szText.Init("tokens ");
	szText.Append((uint32)pcTokens->NumTokens());
	szText.Append(" expansions ");
	szText.Append((uint32)pcTokens->NumExpansions());
	szText.Append(" directives ");
	szText.Append((uint32)pcTokens->NumDirectiveLines());
	szText.Append(" #lines ");
	szText.Append((uint32)pcTokens->NumLineDirectives());
	szText.Append(" lines ");
	szText.Append((uint32)szTokens.CountNewLines());
	szText.Append(" hash ");
	szText.Append(FNVHash64(szTokens.Text(), szTokens.Length()));
	szText.AppendNewLine();
	szText.Append("tree lines ");
	szText.Append((uint32)szTree.CountNewLines());
	szText.Append(" hash ");
	szText.Append(FNVHash64(szTree.Text(), szTree.Length()));
	szText.AppendNewLine();
	if (bFull)
	{
		szText.Append("--- tokens");
		szText.AppendNewLine();
		szText.Append(szTokens);
		szText.Append("--- tree");
		szText.AppendNewLine();
		szText.Append(szTree);
	}
	szTokens.Kill();
	szTree.Kill();

	szName.Init(szUnit);
	cFileUtil.RemoveExtension(&szName);
	szName.Append(".dump");
	szPath.Init(szFolder);
	cFileUtil.AppendToPath(&szPath, szName.Text());
	szName.Kill();
	cFileUtil.TouchDir(szFolder);
	cFile.Init(szText.Text());
	bResult = cFile.Write(szPath.Text());
	cFile.Kill();
	szText.Kill();
	if (!bResult)
	{
		pszErrors->Append("Can't write the dump ");
		pszErrors->Append(szPath);
		pszErrors->AppendNewLine();
	}
	szPath.Kill();
	return bResult;
}

