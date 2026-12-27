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
#include <string.h>
#include "SourceFile.h"
#include "PreprocessedTokens.h"
#include "CppTokeniser.h"
#include "CPPSyntaxKind.h"
#include "CPPSyntaxTree.h"
#include "CPPSyntaxName.h"
#include "CPPSyntaxNameComponent.h"
#include "CPPSyntaxTranslationUnit.h"
#include "CPPSyntaxDeclarator.h"
#include "CPPSyntaxFunctionDefinition.h"
#include "CPPSyntaxClassSpecifier.h"
#include "CPPSyntaxCompoundStatement.h"
#include "CPPSyntaxForStatement.h"
#include "CPPSyntaxExpressionStatement.h"
#include "CPPSyntaxDeclarationStatement.h"
#include "CPPSyntaxSimpleDeclaration.h"
#include "CPPSyntaxInitDeclarator.h"
#include "CPPIndex.h"
#include "CPPIndexBodies.h"
#include "CPPSyntaxEnums.h"


//Counts the statements under a node, CountCPPStatements's.  With a tokeniser, a statement a macro wrote is one
//whatever the macro put inside it, and an empty statement, the ; written after such a macro's use, is none.
class CCPPStatementCounter : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*	mpcTokeniser;
	size			muiStatements;

	void	Visit(CCPPSyntax* pcChild) override
	{
		Count(pcChild);
	}

	void	Count(CCPPSyntax* pcNode)
	{
		bool	bInitialiser;

		//A block a macro wrote, ReturnOnError(x)'s, is the one statement its use is.
		if (mpcTokeniser && (pcNode->GetKind() == CPPS_CompoundStatement) && IsCPPMacroStatement(mpcTokeniser, pcNode))
		{
			muiStatements++;
			return;
		}
		bInitialiser = pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcNode->mpcParent)->mpcInitialiser == pcNode);
		if ((pcNode->GetKind() > CPPS_CompoundStatement) && (pcNode->GetKind() <= CPPS_SkippedStatement) && !bInitialiser)
		{
			if (mpcTokeniser && IsCPPEmptyStatement(pcNode))
			{
				return;
			}
			muiStatements++;
			if (mpcTokeniser && IsCPPMacroStatement(mpcTokeniser, pcNode))
			{
				return;
			}
		}
		pcNode->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// How many statements pcNode is and has inside it, a block's braces and
// a for's first part not counted: "if (a) { b; c; }" is three.  How big
// a run of statements is.
//
//////////////////////////////////////////////////////////////////////////
size CountCPPStatements(CCPPSyntax* pcNode)
{
	return CountCPPStatements(pcNode, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The same as the code is written: a statement a macro wrote
// (IsCPPMacroStatement), SafeKill(p)'s if and the three statements in it,
// is one statement, and an empty statement, the ; after it, is none.
//
//////////////////////////////////////////////////////////////////////////
size CountCPPStatements(CCPPSyntax* pcNode, CCPPTokeniser* pcTokeniser)
{
	CCPPStatementCounter	cCounter;

	cCounter.mpcTokeniser = pcTokeniser;
	cCounter.muiStatements = 0;
	cCounter.Count(pcNode);
	return cCounter.muiStatements;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a statement's last token, its ; or }, is one a macro made: the
// macro wrote the statement, though its use may have given it names.  A
// statement whose own ; follows a macro's use, Assert(x);, isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool IsCPPMacroStatement(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcStatement)
{
	if ((pcStatement->miLastToken < 0) || ((size)pcStatement->miLastToken >= pcTokeniser->NumTokens()))
	{
		return false;
	}
	return pcTokeniser->GetSource(pcTokeniser->Get((size)pcStatement->miLastToken))->iExpansion != -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a statement is a ; alone.
//
//////////////////////////////////////////////////////////////////////////
bool IsCPPEmptyStatement(CCPPSyntax* pcStatement)
{
	return (pcStatement->GetKind() == CPPS_ExpressionStatement) && (((CCPPSyntaxExpressionStatement*)pcStatement)->mpcExpression == NULL);
}


//Collects the names a function declares for itself: its parameters, and the variables its body declares (a class
//defined in it is not looked in).
class CCPPBodyLocalsFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*	mpcTokeniser;
	CArrayChars*	mpaszDest;

	void	Visit(CCPPSyntax* pcChild) override
	{
		CCPPSyntaxName*		pcName;
		SPreprocessedToken*	psName;
		ECPPSyntax			eParent;

		if ((pcChild->GetKind() == CPPS_Declarator) && pcChild->mpcParent)
		{
			eParent = pcChild->mpcParent->GetKind();
			if ((eParent == CPPS_InitDeclarator) || (eParent == CPPS_Parameter) || (eParent == CPPS_RangeForStatement))
			{
				pcName = ((CCPPSyntaxDeclarator*)pcChild)->GetName();
				if (pcName && pcName->IsSimple() && pcName->GetLast() && (pcName->GetLast()->miName >= 0))
				{
					psName = mpcTokeniser->GetSource(mpcTokeniser->Get((size)pcName->GetLast()->miName));
					if (psName && (mpaszDest->GetIndex(psName->szText, psName->uiLength) == ARRAY_ELEMENT_NOT_FOUND))
					{
						mpaszDest->Add(psName->szText, 0, psName->uiLength);
					}
				}
			}
		}
		if (pcChild->GetKind() != CPPS_ClassSpecifier)
		{
			pcChild->VisitFields(this);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The names pcFunction declares for itself, added to paszDest once each:
// its parameters' and its body's variables' (a class defined in it is
// not looked in).  In a copy of its code these may be other names.
//
//////////////////////////////////////////////////////////////////////////
void FindCPPFunctionLocals(CCPPTokeniser* pcTokeniser, CCPPSyntaxFunctionDefinition* pcFunction, CArrayChars* paszDest)
{
	CCPPBodyLocalsFinder	cFinder;

	cFinder.mpcTokeniser = pcTokeniser;
	cFinder.mpaszDest = paszDest;
	pcFunction->VisitFields(&cFinder);
}


//Numbers a body's blocks in the order they are met and adds their statements, a block's in order.
class CCPPBodyBlocksFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*	mpcTokeniser;
	SCPPIndexBody*	mpsBody;
	int32			miFirstToken;	//The body's {.
	int32			miBlocks;

	void	Visit(CCPPSyntax* pcChild) override
	{
		CCPPSyntaxCompoundStatement*	pcBlock;
		CCPPSyntax*						pcStatement;
		SCPPIndexStatement*				psStatement;
		size							i;
		int32							iBlock;
		bool							bMacroBlock;

		if (pcChild->GetKind() == CPPS_ClassSpecifier)
		{
			return;
		}
		if (pcChild->GetKind() == CPPS_CompoundStatement)
		{
			pcBlock = (CCPPSyntaxCompoundStatement*)pcChild;
			iBlock = miBlocks;
			miBlocks++;
			//A block a macro wrote is inside a statement counted once, where the macro is used: its own count none.
			bMacroBlock = IsCPPMacroStatement(mpcTokeniser, pcBlock);
			for (i = 0; i < pcBlock->macpStatements.NumElements(); i++)
			{
				pcStatement = pcBlock->macpStatements.GetPtr(i);
				if ((pcStatement->miFirstToken < miFirstToken) || (pcStatement->miLastToken < pcStatement->miFirstToken))
				{
					continue;
				}
				psStatement = mpsBody->masStatements.Add();
				psStatement->iBlock = iBlock;
				psStatement->iFirst = pcStatement->miFirstToken - miFirstToken;
				psStatement->iLast = pcStatement->miLastToken - miFirstToken;
				psStatement->iSize = bMacroBlock ? 0 : (int32)CountCPPStatements(pcStatement, mpcTokeniser);
				GetPlace(pcStatement->miFirstToken, &psStatement->iLine, &psStatement->iColumn);
				GetPlace(pcStatement->miLastToken, &psStatement->iLastLine, &psStatement->iLastColumn);
				psStatement->iFlags = DeclaresOnly(pcStatement) ? CPPIS_DECLARES_ONLY : 0;
				psStatement->iFlags |= IsCPPMacroStatement(mpcTokeniser, pcStatement) ? CPPIS_MACRO : 0;
			}
		}
		pcChild->VisitFields(this);
	}

	//Whether a statement declares variables and initialises none.
	bool	DeclaresOnly(CCPPSyntax* pcStatement)
	{
		CCPPSyntaxDeclaration*			pcDeclaration;
		CCPPSyntaxSimpleDeclaration*	pcSimple;
		CCPPSyntax*						pcDeclarator;
		size							i;

		if (pcStatement->GetKind() != CPPS_DeclarationStatement)
		{
			return false;
		}
		pcDeclaration = ((CCPPSyntaxDeclarationStatement*)pcStatement)->mpcDeclaration;
		if ((pcDeclaration == NULL) || (pcDeclaration->GetKind() != CPPS_SimpleDeclaration))
		{
			return false;
		}
		pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
		if (pcSimple->macpDeclarators.NumElements() == 0)
		{
			return false;
		}
		for (i = 0; i < pcSimple->macpDeclarators.NumElements(); i++)
		{
			pcDeclarator = pcSimple->macpDeclarators.GetPtr(i);
			if ((pcDeclarator->GetKind() != CPPS_InitDeclarator) || (((CCPPSyntaxInitDeclarator*)pcDeclarator)->mpcInitializer != NULL))
			{
				return false;
			}
		}
		return true;
	}

	void	GetPlace(int32 iToken, int32* piLine, int32* piColumn)
	{
		SPreprocessedToken*	psSource;
		SPreprocessedToken	sUse;

		psSource = mpcTokeniser->GetSource(mpcTokeniser->Get((size)iToken));
		if ((psSource->iExpansion != -1) && CCPPIndex::GetMacroUse(mpcTokeniser, psSource, &sUse))
		{
			psSource = &sUse;
		}
		*piLine = psSource->iLine;
		*piColumn = psSource->iColumn;
	}
};


//Finds the function definitions with bodies, not looking inside one (a lambda's body is its function's).
class CCPPBodiesFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*		mpcTokeniser;
	CCPPIndexUnit*		mpcDest;
	CCPPIndexedFiles*	mpcIndexed;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_FunctionDefinition)
		{
			Add((CCPPSyntaxFunctionDefinition*)pcChild);
			return;
		}
		pcChild->VisitFields(this);
	}

	void	Add(CCPPSyntaxFunctionDefinition* pcFunction);
	void	AppendName(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszDest);
	void	AppendTokens(int32 iFirst, int32 iLast, CChars* pszDest);
};


//////////////////////////////////////////////////////////////////////////
//
// A function definition's body, unless its file is another unit's or a
// macro wrote it: its tokens (locals and literals marked), its
// statements, its name and place.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBodiesFinder::Add(CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntax*				pcBody;
	SPreprocessedToken*		psFirst;
	SPreprocessedToken*		psSource;
	CCPPToken*				pcToken;
	CArrayChars				aszLocals;
	SPreprocessedToken*		psBefore;
	CChars					szName;
	SCPPIndexBody*			psBody;
	CCPPIndexBodies*		pcBodies;
	CCPPBodyBlocksFinder	cBlocks;
	int32					i;
	int32					iText;
	ECPPBodyToken			eKind;
	bool					bAlone;

	pcBody = pcFunction->mpcBody;
	if ((pcFunction->meBody != CPPFB_Body) || (pcBody == NULL) || (pcBody->GetKind() != CPPS_CompoundStatement) || (pcFunction->miFirstToken < 0) || (pcBody->miFirstToken < 0))
	{
		return;
	}
	psFirst = mpcTokeniser->GetSource(mpcTokeniser->Get((size)pcFunction->miFirstToken));
	psSource = mpcTokeniser->GetSource(mpcTokeniser->Get((size)pcBody->miFirstToken));
	if ((psFirst->pcFile == NULL) || (psFirst->iExpansion != -1) || (psSource->pcFile != psFirst->pcFile) || (psSource->iExpansion != -1))
	{
		return;
	}
	if (mpcIndexed && mpcIndexed->IsIndexed(psFirst->pcFile))
	{
		return;
	}

	aszLocals.Init();
	FindCPPFunctionLocals(mpcTokeniser, pcFunction, &aszLocals);

	szName.Init();
	AppendName(pcFunction, &szName);
	pcBodies = &mpcDest->mcBodies;
	psBody = pcBodies->AddBody((uint32)mpcDest->AddFile(psFirst->pcFile), szName.Text(), psFirst->iLine, psFirst->iColumn);
	szName.Kill();

	psBefore = NULL;
	for (i = pcBody->miFirstToken; i <= pcBody->miLastToken; i++)
	{
		pcToken = mpcTokeniser->Get((size)i);
		psSource = mpcTokeniser->GetSource(pcToken);
		iText = pcBodies->AddText(psSource->szText, psSource->uiLength);
		if (pcToken->IsNumber())
		{
			eKind = CPPBT_Number;
		}
		else if (pcToken->IsString())
		{
			eKind = CPPBT_String;
		}
		else if (pcToken->IsChar())
		{
			eKind = CPPBT_Character;
		}
		else
		{
			eKind = CPPBT_Fixed;
			if (pcToken->IsIdentifier())
			{
				bAlone = (psBefore == NULL) || !(((psBefore->uiLength == 1) && (psBefore->szText[0] == '.')) ||
												 ((psBefore->uiLength == 2) && ((memcmp(psBefore->szText, "->", 2) == 0) || (memcmp(psBefore->szText, "::", 2) == 0))));
				if (bAlone && (aszLocals.GetIndex(psSource->szText, psSource->uiLength) != ARRAY_ELEMENT_NOT_FOUND))
				{
					eKind = CPPBT_Local;
				}
			}
		}
		psBody->maiTokens.Add((iText << CPP_BODY_TOKEN_KIND_BITS) | (int32)eKind);
		psBefore = psSource;
	}
	aszLocals.Kill();

	cBlocks.mpcTokeniser = mpcTokeniser;
	cBlocks.mpsBody = psBody;
	cBlocks.miFirstToken = pcBody->miFirstToken;
	cBlocks.miBlocks = 0;
	cBlocks.Visit(pcBody);
}


//////////////////////////////////////////////////////////////////////////
//
// The function's name as written, after the names of the classes it is
// defined in: "CShape::Draw", "operator==".
//
//////////////////////////////////////////////////////////////////////////
void CCPPBodiesFinder::AppendName(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszDest)
{
	CCPPSyntax*					pcParent;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxClassSpecifier*	pcClass;
	CChars						szClasses;
	CChars						szClass;

	szClasses.Init();
	for (pcParent = pcFunction->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_ClassSpecifier)
		{
			pcClass = (CCPPSyntaxClassSpecifier*)pcParent;
			if (pcClass->mpcName && (pcClass->mpcName->miFirstToken >= 0))
			{
				szClass.Init();
				AppendTokens(pcClass->mpcName->miFirstToken, pcClass->mpcName->miLastToken, &szClass);
				szClass.Append("::");
				szClasses.Insert(0, szClass.Text());
				szClass.Kill();
			}
		}
	}
	pszDest->Append(szClasses);
	szClasses.Kill();

	pcName = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetName() : NULL;
	if (pcName && (pcName->miFirstToken >= 0))
	{
		AppendTokens(pcName->miFirstToken, pcName->miLastToken, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens' text, a space only between two words.
//
//////////////////////////////////////////////////////////////////////////
void CCPPBodiesFinder::AppendTokens(int32 iFirst, int32 iLast, CChars* pszDest)
{
	int32				i;
	CCPPToken*			pcToken;
	SPreprocessedToken*	psSource;
	bool				bLastWord;
	bool				bWord;

	bLastWord = false;
	for (i = iFirst; i <= iLast; i++)
	{
		pcToken = mpcTokeniser->Get((size)i);
		psSource = mpcTokeniser->GetSource(pcToken);
		bWord = (psSource->uiLength > 0) && IsAsciiNameStart(psSource->szText[0]);
		if (bWord && bLastWord)
		{
			pszDest->Append(' ');
		}
		pszDest->Append(psSource->szText, psSource->uiLength);
		bLastWord = bWord;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIndexBody(SCPPIndexBody* psBody)
{
	psBody->masStatements.Kill();
	psBody->maiTokens.Kill();
	psBody->szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexBodies::Init(void)
{
	masBodies.Init();
	mcTexts.Init();
	mcPlaces.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexBodies::Kill(void)
{
	size	i;

	mcPlaces.Kill();
	mcTexts.Kill();
	for (i = 0; i < masBodies.NumElements(); i++)
	{
		KillIndexBody(masBodies.Get(i));
	}
	masBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies of the function definitions of a parsed unit's files, into
// pcDest's mcBodies (those of files another unit indexed left out).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexBodies::Gather(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CCPPBodiesFinder	cFinder;

	if (pcTree->GetRoot() == NULL)
	{
		return;
	}
	cFinder.mpcTokeniser = pcTokeniser;
	cFinder.mpcDest = pcDest;
	cFinder.mpcIndexed = pcIndexed;
	pcTree->GetRoot()->VisitFields(&cFinder);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit's bodies, their files' indices mapped by paiFiles (unit's to
// the index's) and their texts made this one's.  A body already here (two
// units that include a header without a CCPPIndexedFiles both gather
// it) is kept once.  One in a file paiSkipped says (nonzero) is left out,
// and then only the texts the bodies kept have are made this one's, as
// they first have them, whichever of its files the unit gathered
// (CCPPIndex::Merge).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexBodies::Merge(CCPPIndexBodies* pcUnit, CArrayInt* paiFiles, CArrayInt* paiSkipped)
{
	CArrayInt		aiTexts;
	size			i;
	size			j;
	SCPPIndexBody*	psUnitBody;
	SCPPIndexBody*	psBody;
	uint32			uiFile;
	int32			iToken;
	size			uiText;

	if (pcUnit->masBodies.NumElements() == 0)
	{
		return;
	}
	aiTexts.Init();
	for (i = 0; i < pcUnit->mcTexts.NumElements(); i++)
	{
		aiTexts.Add((paiSkipped != NULL) ? -1 : (int)mcTexts.FindOrAddIndex(pcUnit->mcTexts.GetKey(i)));
	}
	if (paiSkipped != NULL)
	{
		for (i = 0; i < pcUnit->masBodies.NumElements(); i++)
		{
			psUnitBody = pcUnit->masBodies.Get(i);
			if (IsMergeKept(psUnitBody, paiFiles, paiSkipped))
			{
				for (j = 0; j < psUnitBody->maiTokens.NumElements(); j++)
				{
					uiText = (size)(psUnitBody->maiTokens.GetValue(j) >> CPP_BODY_TOKEN_KIND_BITS);
					if (aiTexts.GetValue(uiText) < 0)
					{
						aiTexts.SetValue(uiText, (int)mcTexts.FindOrAddIndex(pcUnit->mcTexts.GetKey(uiText)));
					}
				}
			}
		}
	}
	for (i = 0; i < pcUnit->masBodies.NumElements(); i++)
	{
		psUnitBody = pcUnit->masBodies.Get(i);
		if (!IsMergeKept(psUnitBody, paiFiles, paiSkipped))
		{
			continue;
		}
		uiFile = (uint32)paiFiles->GetValue(psUnitBody->uiFile);
		psBody = AddBody(uiFile, psUnitBody->szName.Text(), psUnitBody->iLine, psUnitBody->iColumn);
		psBody->maiTokens.GrowToAtLeastNumElements(psUnitBody->maiTokens.NumElements(), false);
		for (j = 0; j < psUnitBody->maiTokens.NumElements(); j++)
		{
			iToken = psUnitBody->maiTokens.GetValue(j);
			psBody->maiTokens.SetValue(j, (aiTexts.GetValue((size)(iToken >> CPP_BODY_TOKEN_KIND_BITS)) << CPP_BODY_TOKEN_KIND_BITS) | (iToken & CPP_BODY_TOKEN_KIND_MASK));
		}
		psBody->masStatements.Copy(&psUnitBody->masStatements);
	}
	aiTexts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Merge adds a unit's body: not one already here, nor one in a
// file paiSkipped (NULL for none) says another unit gave.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndexBodies::IsMergeKept(SCPPIndexBody* psUnitBody, CArrayInt* paiFiles, CArrayInt* paiSkipped)
{
	uint32	uiFile;

	if ((paiSkipped != NULL) && (paiSkipped->GetValue(psUnitBody->uiFile) != 0))
	{
		return false;
	}
	uiFile = (uint32)paiFiles->GetValue(psUnitBody->uiFile);
	return mcPlaces.Get(GetPlaceKey(uiFile, psUnitBody->iLine, psUnitBody->iColumn)) == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets the bodies of a file (by its index), as it is indexed again.
// The texts are kept: another body may have them.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexBodies::RemoveFile(uint32 uiFile)
{
	size			i;
	size			uiKept;
	SCPPIndexBody*	psBody;

	uiKept = 0;
	for (i = 0; i < masBodies.NumElements(); i++)
	{
		psBody = masBodies.Get(i);
		if (psBody->uiFile == uiFile)
		{
			mcPlaces.Remove(GetPlaceKey(psBody->uiFile, psBody->iLine, psBody->iColumn));
			KillIndexBody(psBody);
		}
		else
		{
			if (uiKept != i)
			{
				memcpy(masBodies.Get(uiKept), psBody, sizeof(SCPPIndexBody));
			}
			uiKept++;
		}
	}
	masBodies.SetUsedElements(uiKept);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CCPPIndexBodies::GetPlaceKey(uint32 uiFile, int32 iLine, int32 iColumn)
{
	return ((int64)uiFile << 40) | ((int64)(iLine & 0xFFFFF) << 20) | (int64)(iColumn & 0xFFFFF);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexBody* CCPPIndexBodies::AddBody(uint32 uiFile, const char* szName, int32 iLine, int32 iColumn)
{
	SCPPIndexBody*	psBody;
	int32			iOne;

	iOne = 1;
	mcPlaces.Put(GetPlaceKey(uiFile, iLine, iColumn), &iOne);
	psBody = masBodies.Add();
	psBody->uiFile = uiFile;
	psBody->szName.Init(szName);
	psBody->iLine = iLine;
	psBody->iColumn = iColumn;
	psBody->maiTokens.Init();
	psBody->masStatements.Init();
	return psBody;
}


//////////////////////////////////////////////////////////////////////////
//
// A token's text's index, kept once.
//
//////////////////////////////////////////////////////////////////////////
int32 CCPPIndexBodies::AddText(const char* szText, size uiLength)
{
	char	szShort[64];
	CChars	szLong;
	int32	iText;

	if (uiLength < sizeof(szShort))
	{
		memcpy(szShort, szText, uiLength);
		szShort[uiLength] = '\0';
		return (int32)mcTexts.FindOrAddIndex(szShort);
	}
	szLong.Init();
	szLong.Append(szText, uiLength);
	iText = (int32)mcTexts.FindOrAddIndex(szLong.Text());
	szLong.Kill();
	return iText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndexBodies::NumBodies(void) const
{
	return masBodies.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexBody* CCPPIndexBodies::GetBody(size uiIndex)
{
	return masBodies.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A body token's text, from its value.
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPIndexBodies::GetText(int32 iToken)
{
	return mcTexts.GetKey((size)(iToken >> CPP_BODY_TOKEN_KIND_BITS));
}


//////////////////////////////////////////////////////////////////////////
//
// The text of psBody's token iToken (an index in its tokens), "" for one
// outside them.
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPIndexBodies::GetTokenText(SCPPIndexBody* psBody, int32 iToken)
{
	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return "";
	}
	return GetText(psBody->maiTokens.GetValue((size)iToken));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody's token iToken (which may be outside its tokens) is the
// name, keyword or punctuation szText: a fixed token, not a local or a
// literal written so.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndexBodies::IsFixedToken(SCPPIndexBody* psBody, int32 iToken, const char* szText)
{
	int32	iValue;

	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return false;
	}
	iValue = psBody->maiTokens.GetValue((size)iToken);
	if ((iValue & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
	{
		return false;
	}
	return StringCompare(GetText(iValue), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndexBodies::NumTexts(void) const
{
	return mcTexts.NumElements();
}
